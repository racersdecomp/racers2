#!/usr/bin/env python
"""fixledger.py - structured dataset of matching fixes (by-product of landing) + lookup of similar past fixes.

  fixledger.py --land BASE HEAD [--tag w/x] [--json-base F] [--json-head F] [--wt DIR]   append the records of one land
  fixledger.py --backfill [--dry]      walk notes/landq/ledger.md + cached commits (notes/reccmp_cache), add worker-note negatives
  fixledger.py --stats [--readme]      counts by category x outcome, edit shapes per category, thin categories, hold-out
  fixledger.py --reshape               recompute edit_shapes of all stored records from their hunks
  fixledger.py --holdout [-n 40]       leave-one-out test of --similar-fixes against triage's own rule list
  (lookup: tools/triage.sh --similar-fixes 0xADDR [-k 5], implemented here as similar_main())

Records go to $LR2_SHARED/notes/fixledger/fixes.jsonl (one JSON object per line, schema in notes/fixledger/README.md).
Everything in a record is our own source text, scores and instruction-category labels / normalised mnemonic patterns;
no bytes or addresses of the original binary beyond the function address.
"""
import collections
import difflib
import glob
import importlib.util
import json
import os
import random
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def shared_root():
    v = os.environ.get('LR2_SHARED')
    if v:
        return v
    try:
        c = subprocess.check_output(['git', '-C', ROOT, 'rev-parse', '--path-format=absolute', '--git-common-dir'],
                                    text=True).strip()
        return os.path.dirname(c)
    except Exception:
        return ROOT


SHARED = shared_root()
FDIR = os.path.join(SHARED, 'notes', 'fixledger')
FIXES = os.path.join(FDIR, 'fixes.jsonl')
CACHE = os.path.join(SHARED, 'notes', 'reccmp_cache')
SCHEMA = 1
GENERIC_SHAPES = {'replace', 'add-lines', 'remove-lines', 'whitespace', 'comment-only'}
MAX_EXAMPLE_LINES = 24   # worked examples: at most this many added+removed code lines
HOLDOUT_MAX_LINES = 8    # hold-out targets: small focused edits with at most 2 non-generic shapes
MIN_EXAMPLES = 5   # categories with fewer successful examples than this are "too few to say anything"

_triage = None


def triage():
    global _triage
    if _triage is None:
        spec = importlib.util.spec_from_file_location('triage_lib', os.path.join(HERE, 'triage.py'))
        m = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(m)
        _triage = m
    return _triage


def log(msg):
    try:
        os.makedirs(FDIR, exist_ok=True)
        with open(os.path.join(FDIR, 'log.txt'), 'a', encoding='utf-8') as fh:
            fh.write('%s %s\n' % (time.strftime('%Y-%m-%d %H:%M:%S'), msg))
    except OSError:
        pass


def git(wt, *a):
    p = subprocess.run(['git', '-C', wt] + list(a), capture_output=True, text=True, errors='replace')
    return p.stdout


# ---------------------------------------------------------------------------------------------- source blocks
ANN_RE = re.compile(r'^\s*//\s*(FUNCTION|STUB):\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)')
ANYANN_RE = re.compile(r'^\s*//\s*(FUNCTION|STUB|SYNTHETIC|GLOBAL|VTABLE|LIBRARY|TEMPLATE):')


def _strip_code(line):
    line = re.sub(r'"(\\.|[^"\\])*"', '""', line)
    line = re.sub(r"'(\\.|[^'\\])*'", "''", line)
    return re.sub(r'//.*$', '', line)


def blocks_of(text):
    """{address: [lines]} for every FUNCTION/STUB annotated function (annotation lines to the closing brace / semicolon)"""
    L = text.splitlines()
    out = {}
    i = 0
    while i < len(L):
        m = ANN_RE.match(L[i])
        if not m:
            i += 1
            continue
        addrs = []
        j = i
        while j < len(L) and ANYANN_RE.match(L[j]):
            mm = ANN_RE.match(L[j])
            if mm:
                addrs.append(mm.group(2).lower())
            j += 1
        depth, started, k = 0, False, j
        while k < len(L) and k < j + 600:
            c = _strip_code(L[k])
            depth += c.count('{') - c.count('}')
            if '{' in c:
                started = True
            if started and depth <= 0:
                k += 1
                break
            if not started and c.rstrip().endswith(';'):
                k += 1
                break
            k += 1
        blk = L[i:k]
        for a in addrs:
            out[a] = blk
        i = max(k, i + 1)
    return out


def code_lines(lines):
    out = []
    for x in lines:
        x = _strip_code(x).strip()
        if x:
            out.append(re.sub(r'\s+', ' ', x))
    return out


DECL_RE = re.compile(r'^(const |static |unsigned |signed )*[A-Za-z_][\w:<>\*&]*(\s+|\s*[\*&]+\s*)[A-Za-z_]\w*(\[\w*\])?\s*(=[^;]*)?;$')
NOT_DECL = ('return', 'delete', 'goto', 'else', 'case', 'break', 'continue', 'new', 'throw')
TYPE_RE = re.compile(r'\b(int|float|double|char|short|long|unsigned|signed|bool|void|[sc][A-Z]\w+)\b')
CMP_RE = re.compile(r'<=|>=|==|!=|<|>')


def _is_decl(x):
    return bool(DECL_RE.match(x)) and not x.startswith(NOT_DECL)


def edit_shapes(removed, added):
    """deterministic edit-shape tags of a source change (lists of source lines, comments stripped)"""
    r, a = code_lines(removed), code_lines(added)
    if not r and not a:
        return ['comment-only']
    if r == a:
        return ['whitespace']
    if sorted(r) == sorted(a):
        return ['reorder-lines']
    sh = []
    tok = lambda L: sorted(re.findall(r'\w+|[^\s\w]', ' '.join(L)))
    jr, ja = ' '.join(r), ' '.join(a)
    if r and a and tok(r) == tok(a):
        sh.append('reorder-tokens')
    num = lambda s: re.findall(r'\b\d+\.?\d*f?\b|\b0x[0-9a-f]+\b', s)
    if r and a and re.sub(r'\b\d+\.?\d*f?\b|\b0x[0-9a-f]+\b', 'N', jr) == re.sub(r'\b\d+\.?\d*f?\b|\b0x[0-9a-f]+\b', 'N', ja):
        sh.append('literal')
    elif len(num(jr)) != len(num(ja)) and (r and a):
        sh.append('literal')
    dr = {x for x in r if _is_decl(x)}
    da = {x for x in a if _is_decl(x)}
    if da - dr:
        sh.append('add-local')
    if dr - da:
        sh.append('remove-local')
    if re.search(r'\binline\b', ja) and not re.search(r'\binline\b', jr):
        sh.append('add-inline')
    cnt = lambda pat, s: len(re.findall(pat, s))
    if cnt(r'\b(for|while|do)\b', jr) != cnt(r'\b(for|while|do)\b', ja) or (
            ('for' in jr) != ('for' in ja)) or (('while' in jr) != ('while' in ja)):
        sh.append('loop-form')
    if cnt(r'\bswitch\b', jr) != cnt(r'\bswitch\b', ja):
        sh.append('switch')
    if cnt(r'\?', jr) != cnt(r'\?', ja):
        sh.append('ternary')
    if cnt(r'\b(if|else)\b', jr) != cnt(r'\b(if|else)\b', ja):
        sh.append('branch-form')
    cmpx = lambda t: CMP_RE.findall(t.replace('->', '.').replace('<<', ' ').replace('>>', ' '))
    if collections.Counter(cmpx(jr)) != collections.Counter(cmpx(ja)):
        sh.append('compare-form')
    tys = lambda L: collections.Counter(t for x in L for t in
                                        re.findall(r'^(?:const |static |unsigned |signed )*(%s)\b' % TYPE_RE.pattern[3:-3], x) +
                                        re.findall(r'\((%s)\s*\**\)' % TYPE_RE.pattern[3:-3], x))
    if tys(r) != tys(a):
        sh.append('type-change')
    if not sh:
        sh.append('add-lines' if not r else 'remove-lines' if not a else 'replace')
    return sh


# rule tag of triage -> edit shapes that a fix of that rule normally has (used for the baseline of the hold-out only)
RULE_SHAPES = {
    'R1': ['reorder-lines'], 'R2': ['reorder-lines', 'type-change'], 'R3': ['loop-form'], 'R4': ['type-change', 'reorder-lines'],
    'R5a': ['reorder-tokens'], 'R5b': ['literal', 'type-change'], 'R5c': ['add-local'], 'R6': ['add-local', 'remove-local', 'ternary'],
    'R7': ['reorder-lines'], 'R8': ['add-local', 'reorder-tokens'], 'R9': ['add-inline', 'type-change'],
    'R10': ['add-local', 'remove-local', 'reorder-lines'], 'R11': ['reorder-lines', 'add-local'], 'R12': ['loop-form', 'reorder-lines'],
    'R13': ['loop-form', 'branch-form'], 'R14': ['reorder-tokens'], 'R15': ['reorder-tokens'], 'R16': ['literal'],
    'C1': ['compare-form'], 'K1': ['loop-form'], 'K2': ['switch'], 'K3': ['add-inline'], 'K4': ['add-local', 'type-change'],
    'K5': ['type-change'], 'K6': ['type-change'], 'K7': ['branch-form', 'ternary', 'compare-form'], 'K8': ['type-change'],
    'K9': ['type-change'], 'K10': ['type-change'], 'K11': ['type-change'], 'K12': ['literal', 'type-change'],
}


# ---------------------------------------------------------------------------------------------- scores / triage
def band(s):
    if s is None:
        return None
    if s >= 1.0:
        return '100'
    return triage().band(s)


def load_entries(path):
    d = json.load(open(path, encoding='utf-8'))
    return {e['address'].lower(): e for e in d['data'] if e.get('type') == 1}


class NoLines:
    """stand-in for triage.Lines when no PDB belongs to the cached JSON (source lines / unit unknown)"""
    def lookup(self, addr):
        return None

    def func_extent(self, addr):
        return None


def norm_ins(t):
    T = triage()
    try:
        return T.n_reg(T.n_sym(T.clean(t)))
    except Exception:
        return t


def compact_triage(res):
    cl = []
    for c in res['clusters']:
        cl.append({'category': c['category'], 'rules': c['rules'][:6], 'detail': c.get('detail', '')[:200],
                   'o': [norm_ins(t) for t in c['orig'][:30]], 'r': [norm_ins(t) for t in c['ours'][:30]],
                   'callees_extra': c.get('callees_extra', [])[:4], 'callees_missing': c.get('callees_missing', [])[:4]})
    return {'dominant': res['dominant'], 'categories': res['categories'], 'rules': res['rules'], 'ndiff': res['ndiff'],
            'nO': res['nO'], 'nR': res['nR'], 'regions': res['regions'], 'not_fixable': res['not_fixable'], 'clusters': cl[:12]}


def triage_of_entry(e):
    if not e or not e.get('diff'):
        return None
    try:
        return compact_triage(triage().analyze_entry(e, NoLines()))
    except Exception as ex:
        log('triage failed for %s: %r' % (e.get('address'), ex))
        return None


# ---------------------------------------------------------------------------------------------- one commit pair
def pair_blocks(wt, base, head):
    files = [f for f in git(wt, 'diff', '--name-only', base, head, '--', 'src').split()
             if f.endswith(('.cpp', '.h', '.inl', '.c')) and not f.endswith('stubs_auto.cpp')]
    bb, hb, fof = {}, {}, {}
    for f in files:
        for tag, rev, dst in (('b', base, bb), ('h', head, hb)):
            txt = git(wt, 'show', '%s:%s' % (rev, f))
            for a, blk in blocks_of(txt).items():
                dst[a] = blk
                fof.setdefault(a, os.path.basename(f))
    return files, bb, hb, fof


def commit_subjects(wt, base, head, files):
    out = []
    seen = set()
    txt = git(wt, 'log', '--no-merges', '--format=%h\t%an\t%s', '%s..%s' % (base, head), '--', *files) if files else ''
    for ln in txt.splitlines():
        p = ln.split('\t', 2)
        if len(p) == 3 and p[0] not in seen:
            seen.add(p[0])
            out.append(p)
    return out


def merge_tags(wt, base, head):
    tags = []
    for s in git(wt, 'log', '--first-parent', '--format=%s', '%s..%s' % (base, head)).splitlines():
        m = re.match(r"Merge branch '(?:w/)?([\w.-]+)'", s)
        if m:
            tags.append(m.group(1))
    return tags


def make_records(wt, base, head, bj, hj, tag=None, source='land', when=None):
    base_e, head_e = load_entries(bj), load_entries(hj)
    files, bb, hb, fof = pair_blocks(wt, base, head)
    subj = commit_subjects(wt, base, head, files)
    tag = (tag or '').replace('w/', '') or '+'.join(merge_tags(wt, base, head))[:60]
    changed_src = {}
    for a in set(bb) | set(hb):
        ob, nb = bb.get(a, []), hb.get(a, [])
        if ob != nb:
            changed_src[a] = (ob, nb)
    addrs = set(changed_src)
    for a, h in head_e.items():
        b = base_e.get(a)
        if b is not None and abs(float(h.get('matching', 0)) - float(b.get('matching', 0))) > 1e-9:
            addrs.add(a)
    recs = []
    for a in sorted(addrs):
        b, h = base_e.get(a), head_e.get(a)
        sb = float(b['matching']) if b else None
        sa = float(h['matching']) if h else None
        if a not in changed_src and (sb is None or sa is None):
            continue
        gain = (sa - sb) if (sa is not None and sb is not None) else None
        outcome = 'new' if sb is None else 'removed' if sa is None else \
            'reached_100' if (sa >= 1.0 and sb < 1.0) else 'regressed' if gain < -1e-6 else 'improved' if gain > 1e-6 else 'unchanged'
        hunks, added, removed = [], [], []
        if a in changed_src:
            ob, nb = changed_src[a]
            sm = difflib.SequenceMatcher(None, ob, nb, autojunk=False)
            for grp in sm.get_grouped_opcodes(2):
                hl = []
                for op, i1, i2, j1, j2 in grp:
                    if op == 'equal':
                        hl += ['  ' + x for x in ob[i1:i2]]
                    else:
                        hl += ['- ' + x for x in ob[i1:i2]] + ['+ ' + x for x in nb[j1:j2]]
                        removed += ob[i1:i2]
                        added += nb[j1:j2]
                hunks.append('\n'.join(hl)[:3000])
            hunks = hunks[:6]
        name = (h or b or {}).get('name', '')
        pick = None
        for s in subj:
            if a[2:] in s[2].lower() or a in s[2].lower():
                pick = s
                break
        if pick is None and subj:
            pick = subj[0] if len(subj) == 1 else subj[0]
        tb = triage_of_entry(b) if b is not None else None
        rec = {
            'schema': SCHEMA, 'kind': 'fix', 'source': source, 'when': when or time.strftime('%Y-%m-%d %H:%M:%S'),
            'base': base[:10], 'head': head[:10], 'agent': tag or None,
            'address': a, 'name': name, 'unit': fof.get(a),
            'band_before': band(sb), 'band_after': band(sa), 'score_before': sb, 'score_after': sa,
            'reached_100': outcome == 'reached_100', 'regressed': outcome == 'regressed', 'outcome': outcome,
            'source_changed': a in changed_src, 'via': 'function-source' if a in changed_src else 'indirect',
            'triage_before': tb,
            'triage_note': None if tb else ('no diff in the base JSON (function was 100%, absent or a stub)' if (b is None or not b.get('diff')) else 'triage failed'),
            'hunks': hunks, 'lines_added': len(code_lines(added)) if a in changed_src else None,
            'lines_removed': len(code_lines(removed)) if a in changed_src else None,
            'edit_shapes': edit_shapes(removed, added) if a in changed_src else [],
            'commit': pick[0] if pick else None, 'author_agent': pick[1] if pick else None, 'subject': pick[2] if pick else None,
            'changed_files': [os.path.basename(f) for f in files[:5]] if a not in changed_src else None,
        }
        recs.append(rec)
    return recs


def existing_keys():
    keys = set()
    if os.path.exists(FIXES):
        for ln in open(FIXES, encoding='utf-8'):
            try:
                r = json.loads(ln)
            except ValueError:
                continue
            keys.add((r.get('kind'), r.get('head'), r.get('address'), r.get('agent') if r.get('kind') != 'fix' else None))
    return keys


def append_records(recs):
    os.makedirs(FDIR, exist_ok=True)
    keys = existing_keys()
    n = 0
    with open(FIXES, 'a', encoding='utf-8') as fh:
        for r in recs:
            k = (r.get('kind'), r.get('head'), r.get('address'), r.get('agent') if r.get('kind') != 'fix' else None)
            if k in keys:
                continue
            keys.add(k)
            fh.write(json.dumps(r, separators=(',', ':'), default=str) + '\n')
            n += 1
    return n


def cmd_land(a):
    def opt(n, d=None):
        return a[a.index(n) + 1] if n in a else d
    pos = [x for i, x in enumerate(a) if not x.startswith('--') and (i == 0 or a[i - 1] not in ('--tag', '--json-base', '--json-head', '--wt'))]
    base, head = pos[0], pos[1]
    wt = opt('--wt', ROOT)
    bfull, hfull = git(wt, 'rev-parse', base).strip(), git(wt, 'rev-parse', head).strip()
    bj = opt('--json-base', os.path.join(CACHE, bfull + '.json'))
    hj = opt('--json-head', os.path.join(CACHE, hfull + '.json'))
    for p in (bj, hj):
        if not os.path.exists(p):
            log('land %s..%s: skipped, missing %s' % (base[:7], head[:7], p))
            print('fixledger: skipped (missing %s)' % p)
            return 0
    recs = make_records(wt, bfull, hfull, bj, hj, opt('--tag'))
    n = append_records(recs)
    log('land %s..%s tag %s: %d records (%d new)' % (bfull[:7], hfull[:7], opt('--tag'), len(recs), n))
    print('fixledger: %d records appended' % n)
    return 0


# ---------------------------------------------------------------------------------------------- backfill
NEG_RE = re.compile(r'worse|no gain|no change|no effect|reverted|no luck|abandoned|did not help|no improvement', re.I)
ADDR_RE = re.compile(r'0x[0-9a-fA-F]{5,6}')


def notes_negatives():
    recs = []
    for f in sorted(glob.glob(os.path.join(SHARED, 'notes', 'workers', '*.md'))):
        agent = os.path.splitext(os.path.basename(f))[0]
        for ln in open(f, encoding='utf-8', errors='replace'):
            if not ln.startswith('|'):
                continue
            cells = [c.strip() for c in ln.strip().strip('|').split('|')]
            if len(cells) < 2:
                continue
            addrs = ADDR_RE.findall(cells[0])
            rest = ' | '.join(cells[1:])
            if not addrs or not NEG_RE.search(rest):
                continue
            nums = []
            for c in cells[1:3]:
                m = re.match(r'^(\d+(?:\.\d+)?)\s*%?$', c)
                nums.append(float(m.group(1)) / 100 if m else None)
            nums += [None] * (2 - len(nums))
            text = re.sub(r'\s+', ' ', rest)[:300]
            for a in dict.fromkeys(x.lower() for x in addrs):
                recs.append({'schema': SCHEMA, 'kind': 'note-negative', 'source': 'workers/%s.md' % agent, 'agent': agent, 'address': a,
                             'head': None, 'outcome': 'worse' if re.search('worse', text, re.I) else 'tried-no-gain',
                             'score_before': nums[0], 'score_after': nums[1], 'reached_100': False,
                             'regressed': bool(re.search('worse', text, re.I)), 'text': text, 'triage_before': None,
                             'hunks': [], 'edit_shapes': [], 'triage_note': 'worker table row; no commit pair'})
    return recs


def revert_commits(wt):
    recs = []
    txt = git(wt, 'log', '-i', '-E', '--grep=revert', '--no-merges', '--format=%h\t%an\t%s')
    for ln in txt.splitlines():
        h, au, s = ln.split('\t', 2)
        m = re.search(r'revert\b[^;]*?(0x[0-9a-f]{5,6})', s, re.I)
        if not m:
            continue
        recs.append({'schema': SCHEMA, 'kind': 'revert-commit', 'source': 'git', 'agent': s.split(':')[0], 'address': m.group(1).lower(),
                     'head': h, 'commit': h, 'subject': s, 'outcome': 'reverted', 'reached_100': False, 'regressed': False,
                     'score_before': None, 'score_after': None, 'triage_before': None, 'hunks': [], 'edit_shapes': [],
                     'triage_note': 'revert named in a commit subject; no score pair'})
    return recs


def ledger_pairs(wt):
    cached = {os.path.basename(p)[:-5] for p in glob.glob(os.path.join(CACHE, '*.json'))}

    def full(prefix):
        c = [x for x in cached if x.startswith(prefix)]
        return c[0] if len(c) == 1 else None
    pairs, seen_heads = [], set()
    lp = os.path.join(SHARED, 'notes', 'landq', 'ledger.md')
    nl = 0
    if os.path.exists(lp):
        for ln in open(lp, encoding='utf-8'):
            m = re.match(r'- (\S+ \S+) LANDED (\S+) @ \w+ -> (\w+) .*?vs base (\w+):', ln)
            if not m:
                continue
            nl += 1
            h, b = full(m.group(3)), full(m.group(4))
            if h and b and h not in seen_heads:
                seen_heads.add(h)
                pairs.append((b, h, m.group(2), m.group(1), 'ledger'))
    nledger = len(pairs)
    # earlier cached commits: nearest cached first-parent ancestor
    for h in sorted(cached):
        if h in seen_heads:
            continue
        for anc in git(wt, 'rev-list', '--first-parent', '--max-count=400', h).split()[1:]:
            if anc in cached:
                pairs.append((anc, h, None, None, 'ancestry'))
                seen_heads.add(h)
                break
    return pairs, nl, nledger, len(cached)


def cmd_backfill(a, wt):
    dry = '--dry' in a
    pairs, nl, nledger, ncached = ledger_pairs(wt)
    print('ledger LANDED lines %d; pairs with both JSONs cached: %d via ledger, %d via cached-ancestor; cached JSONs %d' % (
        nl, nledger, len(pairs) - nledger, ncached))
    total = 0
    for b, h, tag, when, src in pairs:
        t0 = time.time()
        try:
            recs = make_records(wt, b, h, os.path.join(CACHE, b + '.json'), os.path.join(CACHE, h + '.json'), tag, src, when)
        except Exception as ex:
            print('  %s..%s failed: %r' % (b[:7], h[:7], ex))
            continue
        n = 0 if dry else append_records(recs)
        total += len(recs)
        print('  %s..%s %-8s %-9s %4d records (%d new) %.0fs' % (b[:7], h[:7], tag or '-', src, len(recs), n, time.time() - t0), flush=True)
    neg = notes_negatives() + revert_commits(wt)
    nn = 0 if dry else append_records(neg)
    print('fix records %d; negatives: %d worker-table rows, %d revert commits (%d new)' % (
        total, sum(1 for r in neg if r['kind'] == 'note-negative'), sum(1 for r in neg if r['kind'] == 'revert-commit'), nn))
    return 0


# ---------------------------------------------------------------------------------------------- similarity
def load_records():
    out = []
    if os.path.exists(FIXES):
        for ln in open(FIXES, encoding='utf-8'):
            try:
                out.append(json.loads(ln))
            except ValueError:
                pass
    return out


def feats_of(tb):
    f = set()
    for c in tb['clusters']:
        for seq, p in ((c['o'], 'o'), (c['r'], 'r')):
            for i, x in enumerate(seq):
                f.add(p + ':' + x)
                if i + 1 < len(seq):
                    f.add(p + ':' + x + '|' + seq[i + 1])
        mo = collections.Counter(x.split()[0] for x in c['o'])
        mr = collections.Counter(x.split()[0] for x in c['r'])
        for k in (mo - mr):
            f.add('only-o:' + k)
        for k in (mr - mo):
            f.add('only-r:' + k)
        for n in c.get('callees_extra', []):
            f.add('callee-ours:' + n)
        for n in c.get('callees_missing', []):
            f.add('callee-orig:' + n)
    return f


def jac(a, b):
    a, b = set(a), set(b)
    return len(a & b) / len(a | b) if (a or b) else 0.0


def similarity(q, r):
    """q, r: compact triage dicts -> (dominant equal, mixed overlap score)"""
    return (1 if q['dominant'] == r['dominant'] else 0,
            0.5 * jac(feats_of(q), feats_of(r)) + 0.3 * jac(q['rules'], r['rules']) + 0.2 * jac(q['categories'], r['categories']))


def is_example(r):
    if r.get('kind') != 'fix' or not r.get('triage_before') or not r.get('hunks'):
        return False
    sb, sa = r.get('score_before'), r.get('score_after')
    if (r.get('lines_added') or 0) + (r.get('lines_removed') or 0) > MAX_EXAMPLE_LINES:
        return False   # a focused edit is a worked example; a rewrite of the function is not
    return bool(r.get('reached_100')) or (sb is not None and sa is not None and sa - sb >= 0.10)


def rank_similar(tb, recs, k=5, exclude=lambda r: False):
    qf = feats_of(tb)
    scored = []
    for r in recs:
        if not is_example(r) or exclude(r):
            continue
        t = r['triage_before']
        s = 0.5 * jac(qf, feats_of(t)) + 0.3 * jac(tb['rules'], t['rules']) + 0.2 * jac(tb['categories'], t['categories'])
        scored.append(((1 if tb['dominant'] == t['dominant'] else 0, s), r))
    scored.sort(key=lambda x: (-x[0][0], -x[0][1]))
    return scored[:k]


def fmt_score(x):
    return '-' if x is None else '%.1f%%' % (x * 100)


def similar_main(args, entries_json, lines_obj):
    """called by triage.py for --similar-fixes 0xADDR [-k N]"""
    addrs = [a for a in args if re.fullmatch(r'0x[0-9a-fA-F]+', a)]
    k = int(args[args.index('-k') + 1]) if '-k' in args else 5
    recs = load_records()
    npos = sum(1 for r in recs if is_example(r))
    if not npos:
        print('fixledger: no worked examples in %s (run tools/fixledger.py --backfill)' % FIXES)
        return 1
    byaddr = {e['address'].lower(): e for e in entries_json if e.get('type') == 1}
    for a in addrs:
        e = byaddr.get(a.lower())
        if e is None or not e.get('diff'):
            print('%s: no diff (100%% or unknown)' % a)
            continue
        res = triage().analyze_entry(e, lines_obj)
        tb = compact_triage(res)
        print('%s %s  score %.1f%%  dominant %s  rules %s   [%d worked examples in the ledger]' % (
            a, e['name'], float(e['matching']) * 100, tb['dominant'], ','.join(tb['rules'][:6]), npos))
        for i, (sc, r) in enumerate(rank_similar(tb, recs, k, lambda r: r['address'] == a.lower() and False), 1):
            print('\n#%d  %s %s  %s -> %s  [%s]  sim %s%.2f  shapes %s' % (
                i, r['address'], r['name'][:50], fmt_score(r['score_before']), fmt_score(r['score_after']), r.get('unit') or '?',
                'dom+' if sc[0] else '', sc[1], ','.join(r['edit_shapes'])))
            print('    land by %s; commit subject (best guess): %s' % (r.get('agent') or '?', (r.get('subject') or '')[:110]))
            for h in r['hunks'][:2]:
                for ln in h.splitlines()[:24]:
                    print('    | ' + ln)
                print('    |  ...')
    return 0


# ---------------------------------------------------------------------------------------------- hold-out
def holdout(n=40, seed=7, recs=None):
    recs = recs or load_records()
    pool = [r for r in recs if is_example(r) and r.get('reached_100')]
    cand = [r for r in pool if set(r['edit_shapes']) - GENERIC_SHAPES and len(set(r['edit_shapes']) - GENERIC_SHAPES) <= 2
            and (r['lines_added'] or 0) + (r['lines_removed'] or 0) <= HOLDOUT_MAX_LINES]
    random.Random(seed).shuffle(cand)
    sample = cand[:n]
    res = {'n': len(sample), 'pool': len(pool), 'eligible': len(cand)}
    modes = {'strict (hide the whole land)': lambda r, s: r['head'] == s['head'] and r['agent'] == s['agent'],
             'lenient (hide only the record)': lambda r, s: r is s}
    allex = [r for r in recs if is_example(r)]
    for name, ex in modes.items():
        hit_sim = hit_base = hit_base_all = hit_rand = hit_sim_dom = hit_exact = hit_rand_exact = 0
        rng = random.Random(seed)
        for s in sample:
            want = set(s['edit_shapes']) - GENERIC_SHAPES
            tb = s['triage_before']
            top = rank_similar(tb, allex, 5, lambda r: ex(r, s))
            if any(want & (set(r['edit_shapes']) - GENERIC_SHAPES) for _, r in top):
                hit_sim += 1
            if any(sc[0] and want & (set(r['edit_shapes']) - GENERIC_SHAPES) for sc, r in top):
                hit_sim_dom += 1
            for lim, key in ((5, 'b5'), (99, 'ball')):
                shp = set()
                for rule in tb['rules'][:lim]:
                    shp |= set(RULE_SHAPES.get(rule, []))
                if want & shp:
                    if lim == 5:
                        hit_base += 1
                    else:
                        hit_base_all += 1
            if any(want == (set(r['edit_shapes']) - GENERIC_SHAPES) for _, r in top):
                hit_exact += 1
            others = [r for r in allex if not ex(r, s)]
            pick = rng.sample(others, min(5, len(others)))
            if any(want & (set(r['edit_shapes']) - GENERIC_SHAPES) for r in pick):
                hit_rand += 1
            if any(want == (set(r['edit_shapes']) - GENERIC_SHAPES) for r in pick):
                hit_rand_exact += 1
        res[name] = {'similar-fixes top5': hit_sim, 'similar-fixes top5, same dominant only': hit_sim_dom,
                     'triage rule list top5 (via RULE_SHAPES)': hit_base, 'triage rule list all (<=8)': hit_base_all,
                     'random 5 examples': hit_rand,
                     'similar-fixes top5, EXACT same shape set': hit_exact, 'random 5 examples, EXACT same shape set': hit_rand_exact}
    return res


def fmt_holdout(res):
    L = ['Hold-out: %d positive ledger records (reached 100%%, small focused edit: <= %d changed lines and 1-2 non-generic shapes; pool %d, eligible %d), fixed seed.' % (
        res['n'], HOLDOUT_MAX_LINES, res['pool'], res['eligible'])]
    L.append('Hit = the top-5 contains a fix sharing at least one non-generic edit shape (reorder-lines, reorder-tokens, literal, add-local, ...)')
    L.append('with the held-out fix. Baseline = the triage tool\'s candidate-rule list for the same before-state, each rule mapped to the shapes')
    L.append('its fix normally has (RULE_SHAPES in tools/fixledger.py); that mapping is hand-made, so the baseline is only indicative.')
    for k, v in res.items():
        if isinstance(v, dict):
            L.append('- %s:' % k)
            for kk, vv in v.items():
                L.append('    %-44s %2d/%d = %.0f%%' % (kk, vv, res['n'], 100.0 * vv / max(1, res['n'])))
    return '\n'.join(L)


# ---------------------------------------------------------------------------------------------- stats
SCHEMA_DOC = """\
## Record schema (one JSON object per line of fixes.jsonl; schema %d)
Common: `kind` (`fix` | `note-negative` | `revert-commit`), `source` (`land` | `ancestry` | `workers/<x>.md` | `git`), `agent` (worker tag from the
branch name, e.g. rt4), `address` (original function address), `outcome`, `score_before`, `score_after` (reccmp matching 0..1), `reached_100`,
`regressed`, `edit_shapes`, `hunks`, `triage_before`.
`kind=fix` (one per function whose score or whose source changed between two landed commits):
- `base`, `head`: first 10 hex of the two commits; `when`; `name`, `unit` (source file of the function)
- `band_before` / `band_after`: 0-30, 30-60, 60-80, 80-90, 90-99.9, 100 (or null: function absent)
- `outcome`: reached_100 | improved | regressed | unchanged (source changed, score same) | new | removed
- `via`: `function-source` (our FUNCTION-annotated block changed; `hunks` valid) | `indirect` (score moved by a header/global/layout change,
  `changed_files` lists up to 5 files of the land)
- `hunks`: unified diff hunks (2 lines context) of that function's source block only; `lines_added`, `lines_removed` (code lines, comments stripped)
- `edit_shapes`: deterministic tags of the edit: reorder-lines, reorder-tokens, literal, add-local, remove-local, add-inline, loop-form, switch,
  ternary, branch-form, compare-form, type-change; generic fallbacks replace, add-lines, remove-lines, whitespace, comment-only
- `triage_before`: tools/triage.py analysis of the function in the BASE reccmp JSON (null with `triage_note` when the function had no diff there):
  `dominant`, `categories`, `rules` (candidate rule tags R*/K*/C*/S*), `ndiff`, `nO`, `nR`, `regions`, `not_fixable`, and per cluster `category`,
  `rules`, `detail`, `o` / `r` (differing instructions orig-only / ours-only, registers->R and operands->N/SYM normalised, nothing else of the
  original), `callees_extra/missing`
- `commit`, `author_agent` (git author), `subject`: best-guess commit of the land that touched the function's file (an address in the subject wins)
`kind=note-negative`: one row of a notes/workers table whose text says worse / no gain / reverted / no change; `text`, `score_before/after` when the
cells were plain percentages. `kind=revert-commit`: commit subject naming a revert and an address.
Not labelled by hand anywhere; negatives inside `kind=fix` are the records with outcome unchanged / regressed (a source edit that did not help).
""" % SCHEMA


def cmd_stats(a):
    recs = load_records()
    fixes = [r for r in recs if r['kind'] == 'fix']
    L = []
    L.append('# Fix ledger (generated by `tools/fixledger.py --stats --readme`, %s)' % time.strftime('%Y-%m-%d %H:%M'))
    L.append('')
    L.append('Dataset of matching fixes, produced by tools/land.py on every successful land (and backfilled from the cached reccmp JSONs).')
    L.append('Local only (notes/ is git-ignored): our own source diffs, scores and instruction-category labels.')
    L.append('File: notes/fixledger/fixes.jsonl. Lookup: `tools/triage.sh --similar-fixes 0xADDR [-k 5]`.')
    L.append('')
    L.append(SCHEMA_DOC)
    byk = collections.Counter(r['kind'] for r in recs)
    wh = [r for r in fixes if r['via'] == 'function-source']
    L.append('## Counts')
    L.append('records %d: %s; fix records with function-local source hunks %d, indirect (header/layout) %d; with a before-state triage %d' % (
        len(recs), ', '.join('%s %d' % kv for kv in byk.items()), len(wh), len(fixes) - len(wh), sum(1 for r in fixes if r['triage_before'])))
    L.append('lands covered: %d; outcomes of fix records: %s' % (len({(r['base'], r['head']) for r in fixes}),
                                                                 ', '.join('%s %d' % kv for kv in collections.Counter(r['outcome'] for r in fixes).most_common())))
    L.append('')
    outs = ['reached_100', 'improved', 'unchanged', 'regressed']
    cats = collections.defaultdict(collections.Counter)
    for r in fixes:
        tb = r['triage_before']
        if tb and r['via'] == 'function-source':
            cats[tb['dominant']][r['outcome']] += 1
    L.append('## Category (dominant, before-state) x outcome, records whose own source changed')
    L.append('| category | n | ' + ' | '.join(outs) + ' | success rate (reached_100 or gain >= 10 pts) | ')
    L.append('|---|---|' + '---|' * (len(outs) + 1))
    succ_by_cat = collections.Counter()
    for r in fixes:
        if is_example(r):
            succ_by_cat[r['triage_before']['dominant']] += 1
    for c, cnt in sorted(cats.items(), key=lambda kv: -sum(kv[1].values())):
        n = sum(cnt.values())
        L.append('| %s | %d | %s | %.0f%% |' % (c, n, ' | '.join(str(cnt[o]) for o in outs), 100.0 * succ_by_cat[c] / n))
    L.append('')
    L.append('"unchanged" and "regressed" with a source edit are the natural negative examples (an attempted edit that did not help).')
    L.append('')
    L.append('## Most successful edit shapes per category (successful = reached 100% or +10 points; rate = successful / all edits with that shape in the category)')
    shp = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, 0]))
    for r in fixes:
        tb = r['triage_before']
        if not tb or r['via'] != 'function-source':
            continue
        for s in r['edit_shapes']:
            shp[tb['dominant']][s][1] += 1
            if is_example(r):
                shp[tb['dominant']][s][0] += 1
    for c in sorted(shp, key=lambda c: -succ_by_cat[c]):
        top = sorted(shp[c].items(), key=lambda kv: (-kv[1][0], kv[1][1]))[:4]
        if not succ_by_cat[c]:
            continue
        L.append('- %s (%d successes): ' % (c, succ_by_cat[c]) + '; '.join('%s %d/%d' % (s, v[0], v[1]) for s, v in top))
    L.append('')
    L.append('## Categories with too few examples to say anything (< %d successes)' % MIN_EXAMPLES)
    alltriage = [c for c in triage().CATEGORY_PRIO] + ['jump-offset']
    few = [c for c in alltriage if succ_by_cat[c] < MIN_EXAMPLES]
    L.append(', '.join('%s (%d)' % (c, succ_by_cat[c]) for c in few) or '(none)')
    L.append('')
    neg = [r for r in recs if r['kind'] != 'fix']
    L.append('## Negatives outside the fix records')
    L.append('%d worker-table rows (tried / worse / reverted), %d revert commits; by outcome: %s' % (
        sum(1 for r in neg if r['kind'] == 'note-negative'), sum(1 for r in neg if r['kind'] == 'revert-commit'),
        ', '.join('%s %d' % kv for kv in collections.Counter(r['outcome'] for r in neg).items())))
    L.append('')
    ho = holdout(40, recs=recs)
    L.append('## Hold-out of --similar-fixes')
    L.append(fmt_holdout(ho))
    out = '\n'.join(L) + '\n'
    if '--readme' in a:
        os.makedirs(FDIR, exist_ok=True)
        open(os.path.join(FDIR, 'README.md'), 'w', encoding='utf-8').write(out)
        print('wrote', os.path.join(FDIR, 'README.md'))
    print(out)
    return 0


def cmd_reshape():
    """recompute edit_shapes of every stored record from its hunks (after a change of edit_shapes())"""
    recs = load_records()
    for r in recs:
        if r.get('kind') == 'fix' and r.get('via') == 'function-source':
            lines = [ln for h in r['hunks'] for ln in h.splitlines()]
            rem = [ln[2:] for ln in lines if ln.startswith('- ')]
            add = [ln[2:] for ln in lines if ln.startswith('+ ')]
            r['edit_shapes'] = edit_shapes(rem, add)
    with open(FIXES + '.tmp', 'w', encoding='utf-8') as fh:
        for r in recs:
            fh.write(json.dumps(r, separators=(',', ':'), default=str) + chr(10))
    os.replace(FIXES + '.tmp', FIXES)
    print('reshaped %d records' % len(recs))
    return 0


def main():
    a = sys.argv[1:]
    if not a or a[0] in ('-h', '--help'):
        print(__doc__)
        return 2
    wt = ROOT
    if '--land' in a:
        i = a.index('--land')
        return cmd_land(a[:i] + a[i + 1:])
    if '--backfill' in a:
        return cmd_backfill(a, wt)
    if '--reshape' in a:
        return cmd_reshape()
    if '--stats' in a:
        return cmd_stats(a)
    if '--holdout' in a:
        n = int(a[a.index('-n') + 1]) if '-n' in a else 40
        print(fmt_holdout(holdout(n)))
        return 0
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main())
