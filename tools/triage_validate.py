#!/usr/bin/env python
"""triage_validate.py - measure tools/triage.py against functions that workers actually fixed.

  triage_validate.py --before-build DIR --now-build DIR --base COMMIT [--rows rows.json] [--out F.json]

DIR = a worktree build dir (build/) holding reccmp.json + LEGORacers2.pdb.  The BEFORE build is a tree at COMMIT (before the
fixes); the NOW build is the current tree.  A function is "fixed" when it is below 100% before and 100% (or effective) now.
Fix labels come from the worker tables (rows.json: tag/addr/text, scraped from notes/workers/*.md); text -> rule ids by keyword.
Localisation: lines the triage points at (our source lines of each differing cluster, in the BEFORE numbering) versus the lines
that git diff COMMIT..HEAD changed in the same function (old-side hunks, +-2 lines).
"""
import collections
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import triage  # noqa: E402

SYN = [{'R3', 'K1', 'R19'}, {'R10', 'R11', 'R17'}, {'R1', 'R18'}, {'R5a', 'R5c', 'R14', 'R20', 'R15'}, {'R8', 'K4', 'K5', 'R9'},
       {'R16', 'R5b'}, {'C1', 'R13', 'K7'}]


def label_rules(text):
    t = text
    L = []
    for m in re.finditer(r'\bR(\d+)([abc]?)\b', t):
        L.append('R' + m.group(1) + m.group(2))
    low = t.lower()
    kw = [
        (r'statement order|moved (down|up)|store order|decl.* up|declared (after|before)|hoist', 'R1'),
        (r'init list|init-list|initialiser list|ctor body', 'R2'),
        (r'indexed loop|natural .*loop|pointer walk|walking pointer|pointer.*loop|countdown|`int i ?= ?0;` declared|p\+\+|i\+\+, p', 'R3'),
        (r'struct copy|\*\(sVec3\*\) o|m_rot = \*q|copy through', 'R4'),
        (r'operand order|swap', 'R5a'),
        (r'float temp|float local|float o =|float w|float t|float s =|temp for the fadd|\btmp\b', 'R5c'),
        (r'named const', 'R5b'),
        (r'literal|0\.0f|1\.0f|0\.5f|0\.25f|3\.1415927f', 'R16'),
        (r'temporar|&sVec|sVec3C|sVec2\(|sVec2 temps|sVec4c', 'K4'),
        (r'pod |plain struct|member type|typed as', 'K5'),
        (r'getinstance|mm = |pointer local before|object before|callee evaluated|local `sfxpool|local pointer|temp for', 'R10'),
        (r'zero stores|loop,? not|as a loop|for \(.*\) .*= (0|-1)|vs a loop', 'R12'),
        (r'do-while|do \{|while \(i|for loop', 'R13'),
        (r'switch|case ', 'K2'),
        (r'inline .*(helper|find)|helper|inlined', 'K3'),
        (r'polarity|if/else|else swapped|branch order|return structure|early return|return `|ternary|first\b.*branch|create-first|kill block first|\^', 'K7'),
        (r'compare|`<`|`>`|>= ?\d|<= ?\d|flip|-1` ->|== other|`!\(|> -1', 'C1'),
        (r'signature|thiscall|stdcall|return this|returns float', 'K6'),
        (r'base is|class-level|base members|~c.*\(\) \{\}|header ctor|vptr', 'R2'),
    ]
    for pat, rid in kw:
        if re.search(pat, low):
            L.append(rid)
    out = []
    for x in L:
        if x not in out:
            out.append(x)
    return out


def syn_match(label, cands):
    if label in cands:
        return True
    for g in SYN:
        if label in g and any(c in g for c in cands):
            return True
    return False


def old_ranges(base):
    """git diff -U0 base..HEAD over src: {basename: [(lo, hi)]} in OLD numbering"""
    out = subprocess.run(['git', '-C', triage.ROOT, 'diff', '-U0', '--no-renames', base, 'HEAD', '--', 'src'],
                         capture_output=True, text=True, errors='replace').stdout
    cur = None
    res = collections.defaultdict(list)
    for ln in out.splitlines():
        if ln.startswith('--- '):
            cur = os.path.basename(ln[4:].strip()).lower() if not ln.endswith('/dev/null') else None
        elif ln.startswith('@@') and cur:
            m = re.match(r'@@ -(\d+)(?:,(\d+))? ', ln)
            a = int(m.group(1))
            n = int(m.group(2)) if m.group(2) is not None else 1
            if n == 0:
                res[cur].append((a, a + 1))
            else:
                res[cur].append((a, a + n - 1))
    return res


def func_linesets(lines, rstart):
    ext = lines.func_extent(rstart)
    if not ext:
        return set()
    out = set()
    for b in lines.blocks:
        if b[0] >= ext[0] and b[0] < ext[1]:
            for _a, ln in b[3]:
                out.add((b[2].lower(), ln))
    return out


def main():
    a = sys.argv[1:]

    def opt(n, d=None):
        return a[a.index(n) + 1] if n in a else d
    bb, nb, base = opt('--before-build'), opt('--now-build'), opt('--base')
    rows = json.load(open(opt('--rows')))
    out = opt('--out', 'validate.json')
    jb = {int(e['address'], 16): e for e in json.load(open(os.path.join(bb, 'reccmp.json')))['data'] if e.get('type') == 1}
    jn = {int(e['address'], 16): e for e in json.load(open(os.path.join(nb, 'reccmp.json')))['data'] if e.get('type') == 1}
    lines_b = triage.Lines(os.path.join(bb, 'LEGORacers2.pdb'), cache_dir=os.path.join(bb, 'tmp'))
    ranges = old_ranges(base)
    byrow = collections.defaultdict(list)
    for r in rows:
        byrow[int(r['addr'], 16)].append(r)
    res = []
    nfixed = 0
    for addr, e in jb.items():
        if not e.get('diff') or e.get('library') or e.get('stub') or e.get('effective'):
            continue
        n = jn.get(addr)
        if not n or not (float(n.get('matching', 0)) >= 1.0 or n.get('effective')):
            continue
        nfixed += 1
        if addr not in byrow:
            continue
        r = triage.analyze_entry(e, lines_b)
        if not triage.is_game(r['unit'], r['name']):
            continue
        text = ' || '.join(x['text'] for x in byrow[addr])
        labels = label_rules(text)
        tl = set()
        for c in r['clusters']:
            for f, ln in c['lines']:
                tl.add((f.lower(), ln))
        fl = func_linesets(lines_b, int(e['recomp'], 16))
        changed = set()
        for (f, ln) in fl:
            for lo, hi in ranges.get(f, []):
                if lo <= ln <= hi:
                    changed.add((f, ln))
        hit = None
        if changed:
            hit = any(f == cf and abs(ln - cl) <= 2 for (f, ln) in tl for (cf, cl) in changed)
        own = {x for x in fl if x[0] == (r['unit'] or '').lower()} or fl
        frac = (len({x for x in tl if x in own}) / float(len(own))) if own else None
        res.append({'tool_frac': frac, 'address': e['address'], 'name': e['name'], 'before': float(e['matching']), 'dominant': r['dominant'],
                    'categories': r['categories'], 'rules': r['rules'], 'ndiff': r['ndiff'], 'labels': labels, 'text': text[:200],
                    'tool_lines': sorted(tl)[:12], 'changed_lines': sorted(changed)[:12], 'loc_hit': hit,
                    'notfix': r['not_fixable'], 'detail': (r['clusters'][0].get('detail', '') if r['clusters'] else '')[:160],
                    'tag': byrow[addr][0]['tag']})
    json.dump(res, open(out, 'w'), indent=1)
    print('fixed functions (before under 100 pct, now 100 pct or effective): %d; with a worker row: %d' % (nfixed, len(res)))
    # stats
    def rate(f, items):
        k = [x for x in items if f(x) is not None]
        return (sum(1 for x in k if f(x)), len(k))
    top3 = lambda x: (syn_match(x['labels'][0], x['rules'][:3]) if x['labels'] else None)
    anyr = lambda x: (any(syn_match(l, x['rules']) for l in x['labels']) if x['labels'] else None)
    allcat = lambda x: (any(syn_match(l, sum((triage.CATEGORY_RULES.get(c, []) for c in x['categories']), [])) for l in x['labels'])
                        if x['labels'] else None)
    tight = lambda x: (None if x['loc_hit'] is None or x['tool_frac'] is None else bool(x['loc_hit'] and x['tool_frac'] <= 0.5))
    print('tight localisation (hit and flagged <= 50%% of the function lines): %d/%d' % rate(tight, res))
    print('overall: rule in top-3 candidates %d/%d, any candidate %d/%d, any category rule %d/%d, localisation %d/%d' % (
        rate(top3, res) + rate(anyr, res) + rate(allcat, res) + rate(lambda x: x['loc_hit'], res)))
    bycat = collections.defaultdict(list)
    for x in res:
        bycat[x['dominant']].append(x)
    for c, v in sorted(bycat.items(), key=lambda kv: -len(kv[1])):
        print('  %-16s n=%2d top3 %d/%d any %d/%d loc %d/%d tight %d/%d' % ((c, len(v)) + rate(top3, v) + rate(anyr, v) + rate(lambda x: x['loc_hit'], v) + rate(tight, v)))


if __name__ == '__main__':
    main()
