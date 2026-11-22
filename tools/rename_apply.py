#!/usr/bin/env python
"""rename_apply.py - apply the naming pass's renames mechanically across src (worker names1, notes/naming_pass.md).

usage: python tools/rename_apply.py TABLE --stages abcde [--tier A|AB|ABC] [--dry-run] [--src src] [--diff FILE]
  TABLE    nametable.tsv from tools/ps2/nametable.py (kept outside the repository)
  --stages cumulative set of stages to apply in one pass (apply from a clean tree; revert with git checkout -- src):
           a  file-scope globals and file statics (kind global; class-static rows are a declaration change: skipped)
           b  classes / structs / types (kind class)
           c  non-virtual functions and methods (kind func)
           d  virtual methods: one token = the base slot and every override together (kind vfunc)
           e  members (kind member; only tokens declared once in the headers)
           local statics (kind lstatic) are renamed function-scoped and only together with their whole key:
           when the enclosing function's name part and class part are both real after the selected stages
           (already real, or renamed by a selected stage); never a real function name with a placeholder class
  --tier   confidence: A (default), AB, ABC
  --dry-run  print the diffstat, every collision and the header declaration check; write nothing
  --diff   also write a unified diff of the change to FILE

Replacement is token-aware: whole identifiers only, never inside string or character literals (factory class
names and file names in strings are game data), comments included (a comment naming the old identifier follows
it). `// FUNCTION:` / `// GLOBAL:` / `// VTABLE:` annotation lines carry only addresses and stay as they are.
tools/stub_addresses.txt (autostub input keyed by names) is rewritten the same way; notes are never touched.
A token is renamed only when the table DECIDED it (column `decided`, tier `dtier`): nametable.py already dropped
family splits, scope problems and clashes (its collisions.tsv). Collisions found here: a new name that already
exists in the tree as a different identifier, two old tokens of one class mapping to one new name (overload).
"""
import argparse
import collections
import difflib
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STAGE_KIND = {'a': 'global', 'b': 'class', 'c': 'func', 'd': 'vfunc', 'e': 'member'}
PH = re.compile(r'^(FUN_[0-9a-fA-F]{8}|VTable0x[0-9a-fA-F]+|[cs]Unk\w*|cGmObj\w*|sFeObj\w*|g_unk\w*|s_[0-9a-f]{6}'
                r'|m_unk\w*|\w*0x[0-9a-fA-F]+\w*)$')
# code / comment / literal scanner: literals are kept verbatim, identifiers outside them may be replaced
SCAN = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[A-Za-z_]\w*|.', re.S)
ANNOT = re.compile(r'^\s*//\s*(FUNCTION|STUB|SYNTHETIC|LIBRARY|GLOBAL|VTABLE|TEMPLATE):\s*LEGORACERS2')


def load(table):
    rows = []
    lines = open(table, encoding='utf-8').read().split('\n')
    cols = lines[0].split('\t')
    for ln in lines[1:]:
        if ln:
            rows.append(dict(zip(cols, ln.split('\t'))))
    return rows


def replace_tokens(text, mapping, lo=0, hi=None):
    """replace identifiers in text[lo:hi] (not inside literals, not on annotation lines); returns (text, n)"""
    hi = len(text) if hi is None else hi
    out, n, pos = [], 0, 0
    for m in SCAN.finditer(text, lo, hi):
        t = m.group(0)
        if t in mapping:
            ls = text.rfind('\n', 0, m.start()) + 1
            le = text.find('\n', m.start())
            am = ANNOT.match(text[ls:le if le >= 0 else len(text)])
            # annotations stay keyed by address; only a VTABLE line's trailing base-class name (the secondary
            # vtable `{for `cBase'}` reccmp pairs by name) follows a class rename
            if am and not (am.group(1) == 'VTABLE' and re.match(r'\s*0x[0-9a-fA-F]+\s', text[ls + am.end():m.start()])):
                continue
            out.append(text[pos:m.start()])
            out.append(mapping[t])
            pos = m.end()
            n += 1
    out.append(text[pos:])
    return ''.join(out), n


def func_region(text, addr):
    """[start, end) of the function annotated with addr: from its annotation to the next annotation"""
    m = re.search(r'//\s*(?:FUNCTION|STUB):\s*LEGORACERS2\s+0x0*%x\b' % addr, text)
    if not m:
        return None
    nxt = re.search(r'^\s*//\s*(?:FUNCTION|STUB|SYNTHETIC|GLOBAL|VTABLE):\s*LEGORACERS2', text[m.end():], re.M)
    return m.start(), (m.end() + nxt.start()) if nxt else len(text)


def plan(rows, stages, tier):
    kinds = {STAGE_KIND[s] for s in stages}
    token_map, coll = {}, []
    for r in rows:
        if r['kind'] in kinds and r.get('decided') and r.get('dtier') in tier and r['old'] != r['decided']:
            prev = token_map.get(r['old'])
            if prev and prev != r['decided']:
                coll.append('TOKEN %s -> %s and %s (kept the first)' % (r['old'], prev, r['decided']))
                continue
            token_map[r['old']] = r['decided']
    # whole-key rule for local statics
    # a name part is FINAL when it is renamed in this pass, or no rename is pending for it at any tier, and REAL
    # when its final text is not a placeholder
    pending = {r['old'] for r in rows if r['kind'] in ('class', 'func', 'vfunc') and r.get('decided')
               and r['decided'] != r['old']}

    def part_ok(tok):
        if not tok:
            return True
        if tok in token_map:
            return not PH.match(token_map[tok])
        return tok not in pending and not PH.match(tok)

    fnstate = {}
    for r in rows:
        if r['kind'] in ('func', 'vfunc') and r['pc_addr']:
            fnstate[r['pc_addr']] = r
    scoped, skipped = [], collections.Counter()
    for r in rows:
        if r['kind'] != 'lstatic' or not r.get('decided') or r.get('dtier') not in tier:
            continue
        f = fnstate.get(r['pc_addr'])
        if not f:
            skipped['no function row'] += 1
            continue
        qual = f['our_qualified'].split('(')[0]
        cls = qual.rpartition('::')[0].split('::')[-1]
        fn_ok, cls_ok = part_ok(f['old']), part_ok(cls)
        if fn_ok and cls_ok:
            scoped.append((r['unit'], int(r['pc_addr'], 16), r['old'], r['decided']))
        else:
            skipped['key not whole (function %s, class %s)' % ('ok' if fn_ok else 'placeholder', 'ok' if cls_ok else 'not renamed')] += 1
    return token_map, scoped, coll, skipped


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('table')
    ap.add_argument('--stages', required=True)
    ap.add_argument('--tier', default='A')
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--src', default=os.path.join(ROOT, 'src'))
    ap.add_argument('--diff')
    a = ap.parse_args(argv)
    rows = load(a.table)
    token_map, scoped, coll, skipped = plan(rows, a.stages, a.tier)
    files = sorted(f for f in os.listdir(a.src) if f.endswith(('.cpp', '.h', '.inl')) and f != 'stubs_auto.cpp')
    paths = [os.path.join(a.src, f) for f in files] + [os.path.join(ROOT, 'tools', 'stub_addresses.txt')]
    texts = {p: open(p, encoding='latin-1', newline='').read() for p in paths}
    # collisions: new names already present in the tree as identifiers (not counting tokens renamed away)
    present = collections.Counter()
    for t in texts.values():
        for m in SCAN.finditer(t):
            s = m.group(0)
            if s[0].isalpha() or s[0] == '_':
                present[s] += 1
    # methods already declared per class (header class bodies): a function renamed to a name its class already
    # declares is an overload / redefinition clash -> token dropped
    methods = collections.defaultdict(set)
    for p, t in texts.items():
        if not p.endswith('.h'):
            continue
        for cm in re.finditer(r'^(?:class|struct)\s+(\w+)[^;{]*\{', t, re.M):
            depth, i, body = 1, cm.end(), []
            while depth and i < len(t):
                c = t[i]
                depth += (c == '{') - (c == '}')
                if depth == 1:
                    body.append(c)
                i += 1
            methods[cm.group(1)] |= set(re.findall(r'\b([A-Za-z_]\w*)\s*\(', ''.join(body)))
    tok_classes, tok_kind = collections.defaultdict(set), {}
    for r in rows:
        if r['kind'] in ('func', 'vfunc'):
            tok_classes[r['old']].add(r['our_qualified'].split('(')[0].rpartition('::')[0].split('::')[-1])
            if tok_kind.get(r['old']) != 'vfunc':
                tok_kind[r['old']] = r['kind']
    for o in list(token_map):
        n = token_map[o]
        if o in tok_kind:
            hit = sorted(c for c in tok_classes[o] if c and n in methods.get(c, ()) and n not in token_map)
            if hit:
                coll.append('OVERLOAD %s -> %s: %s already declares %s (token dropped)' % (o, n, ', '.join(hit[:3]), n))
                del token_map[o]
    # two tokens renamed into one name inside one class (e.g. FUN_x -> Update and VTable0x.. -> Update): drop both
    changed_any = True
    while changed_any:
        changed_any = False
        for c, ms in methods.items():
            fin = collections.defaultdict(set)
            for m_ in ms:
                fin[token_map.get(m_, m_)].add(m_)
            for n, src_ in fin.items():
                if len(src_) > 1:
                    gone = sorted(s_ for s_ in src_ if s_ in token_map)
                    # keep a virtual family (one slot, many classes) over a single non-virtual rename
                    fam = [s_ for s_ in gone if tok_kind.get(s_) == 'vfunc']
                    if len(fam) == 1 and len(src_) - len(gone) == 0 and len(gone) > 1:
                        gone = [s_ for s_ in gone if s_ not in fam]
                    if gone:
                        coll.append('OVERLOAD %s -> %s inside %s (tokens dropped)' % (', '.join(gone), n, c))
                        for s_ in gone:
                            del token_map[s_]
                        changed_any = True
    # free functions (no class part): one name for two tokens, or a name already in the tree -> dropped
    free_new, all_new = collections.defaultdict(list), collections.Counter(token_map.values())
    for o, n in token_map.items():
        if o in tok_kind and '' in tok_classes[o]:
            free_new[n].append(o)
    for n, os_ in free_new.items():
        if len(os_) > 1 or all_new[n] > 1 or (present.get(n) and n not in token_map):
            coll.append('FREE %s -> %s: %s (tokens dropped)' % (', '.join(sorted(os_)), n,
                        'two free functions' if len(os_) > 1 else 'name already in the tree'))
            for o in os_:
                del token_map[o]
    olds = set(token_map)
    by_new = collections.defaultdict(list)
    kind_of = {r['old']: r['kind'] for r in rows if r.get('decided')}
    for o, n in token_map.items():
        by_new[n].append(o)
        if present.get(n) and n not in olds and kind_of.get(o) in ('class', 'global', 'member'):
            coll.append('EXISTS %s -> %s: %s already used %d times in the tree' % (o, n, n, present[n]))
    for n, os_ in by_new.items():
        if len(os_) > 1 and any(kind_of.get(o) in ('class', 'global') for o in os_):
            coll.append('MERGE %s <- %s' % (n, ', '.join(sorted(os_))))
    # apply
    new_texts, stat = {}, collections.Counter()
    for p, t in texts.items():
        t2, n = replace_tokens(t, token_map) if token_map else (t, 0)
        if n:
            stat[p] += n
        new_texts[p] = t2
    for unit, addr, old, new in scoped:
        p = os.path.join(a.src, unit)
        if p not in new_texts:
            continue
        t = new_texts[p]
        reg = func_region(t, addr)
        if not reg:
            skipped['function annotation not found'] += 1
            continue
        t2, n = replace_tokens(t, {old: new}, reg[0], reg[1])
        if n:
            stat[p] += n
            new_texts[p] = t2
    # header declaration check: a rename must keep every line and the number of declarations
    hdr_bad = []
    for p in paths:
        if p.endswith('.h') and new_texts[p] != texts[p]:
            if texts[p].count('\n') != new_texts[p].count('\n') or texts[p].count(';') != new_texts[p].count(';'):
                hdr_bad.append(os.path.basename(p))
    changed = [p for p in paths if new_texts[p] != texts[p]]
    print('stages %s tier %s: %d tokens, %d function-scoped statics (skipped %s); %d files, %d replacements; '
          'headers changed %d, header declaration count changed: %s' % (
              a.stages, a.tier, len(token_map), len(scoped), dict(skipped) or 0, len(changed), sum(stat.values()),
              sum(1 for p in changed if p.endswith('.h')), ', '.join(hdr_bad) or 'none'))
    for c in coll:
        print('COLLISION', c)
    if a.dry_run:
        for p in sorted(stat, key=stat.get, reverse=True)[:40]:
            print('  %5d  %s' % (stat[p], os.path.relpath(p, ROOT)))
    if a.diff:
        with open(a.diff, 'w', encoding='utf-8', newline='') as fo:
            for p in changed:
                rel = os.path.relpath(p, ROOT).replace('\\', '/')
                fo.writelines(difflib.unified_diff(texts[p].splitlines(True), new_texts[p].splitlines(True),
                                                   'a/' + rel, 'b/' + rel, n=1))
    if not a.dry_run:
        for p in changed:
            with open(p, 'w', encoding='latin-1', newline='') as fo:
                fo.write(new_texts[p])
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
