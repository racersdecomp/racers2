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
  --applied tools/rename_applied.tsv [--record LABEL]   INCREMENTAL mode on an already renamed tree (names4): rows
           already recorded are skipped; a row whose old name is the new name of a recorded rename (chain: cAIAgent ->
           cAIObject -> cLegoRacer) or whose new name is a retired old name is refused (CHAIN / REVIVE); --record
           appends this run's tokens and scoped statics under LABEL (e.g. B:a). Cumulative --stages are then safe.
  --selftest  (alone) runs the chain-case self test on a temporary tree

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
DECOR_LINE = re.compile(r'^\s*//\s*\?\S*@\S*\s*$')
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
        if t not in mapping and t[:1].isupper():
            # names2: a decorated name quoted in a comment (`// ?s_x@?1??f@@YAPAVcFoo@@XZ@4V2@A`, the key reccmp pairs a
            # function-local static by) glues type codes to the class name: rename the name behind the codes
            ls = text.rfind('\n', 0, m.start()) + 1
            le = text.find('\n', m.start())
            if DECOR_LINE.match(text[ls:le if le >= 0 else len(text)]):
                for k in range(1, min(len(t), 17)):
                    if t[k:] in mapping and re.match(r'[0-9A-Z_]+$', t[:k]):
                        out.append(text[pos:m.start()])
                        out.append(t[:k] + mapping[t[k:]])
                        pos = m.end()
                        n += 1
                        break
            continue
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


def load_applied(path):
    """the committed record of renames already in src (tools/rename_applied.tsv): {old: new} for tokens and
    {unit:0xaddr:old: new} for function-scoped statics. Lines: `label<TAB>old<TAB>new`, `#` comments."""
    tok, scoped = {}, {}
    if path and os.path.exists(path):
        for ln in open(path, encoding='utf-8'):
            ln = ln.rstrip('\n')
            if not ln or ln.startswith('#'):
                continue
            f = ln.split('\t')
            if len(f) != 3:
                continue
            (scoped if ':0x' in f[1] else tok)[f[1]] = f[2]
    return tok, scoped


def plan(rows, stages, tier, held=None, applied=None, applied_scoped=None):
    """held: {token: reason} left alone (still pending, so local-static keys containing them are not whole).
    applied: {old: new} already in the tree (incremental mode): those rows are skipped, and a row whose OLD name is
    the NEW name of an applied rename (a chain, cAIAgent -> cAIObject -> cLegoRacer) or whose NEW name is an applied
    OLD name (it would revive a retired identifier) is refused: on the renamed tree that token is not the entity the
    table means."""
    kinds = {STAGE_KIND[s] for s in stages}
    token_map, coll = {}, []
    held = held or {}
    applied = applied or {}
    applied_scoped = applied_scoped or {}
    applied_new = set(applied.values())
    for r in rows:
        if r['kind'] in kinds and r.get('decided') and r.get('dtier') in tier and r['old'] != r['decided']:
            if applied.get(r['old']) == r['decided']:
                continue
            if r['old'] in applied:
                coll.append('APPLIED %s -> %s already applied as -> %s (row ignored)' % (r['old'], r['decided'], applied[r['old']]))
                continue
            if r['old'] in applied_new:
                coll.append('CHAIN %s -> %s refused: %s is the new name of an applied rename (%s)' % (
                    r['old'], r['decided'], r['old'], ', '.join(sorted(o for o, n in applied.items() if n == r['old']))))
                continue
            if r['decided'] in applied and r['decided'] not in applied_new:
                coll.append('REVIVE %s -> %s refused: %s is a retired (applied old) name' % (r['old'], r['decided'], r['decided']))
                continue
            if r['old'] in held:
                if not any(c.startswith('HOLD %s ' % r['old']) for c in coll):
                    coll.append('HOLD %s -> %s: %s' % (r['old'], r['decided'], held[r['old']] or 'held'))
                continue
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
        if tok in applied:
            return not PH.match(applied[tok])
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
        skey = '%s:0x%x:%s' % (r['unit'], int(r['pc_addr'], 16), r['old'])
        if skey in applied_scoped:
            continue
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
    ap.add_argument('--hold', help='file of old tokens to leave alone (one per line, `token  # reason`)')
    ap.add_argument('--map-out', help='write the final old<TAB>new list (tokens, then unit:addr:old scoped statics)')
    ap.add_argument('--no-twin', action='store_true', help='do not demote twin-reference globals')
    ap.add_argument('--keep-overloads', action='store_true',
                    help='keep same-class merges whose declarations all differ in parameter count (no defaults)')
    ap.add_argument('--applied', help='incremental mode: record of renames already in src (tools/rename_applied.tsv); '
                    'applied rows are skipped, chains refused')
    ap.add_argument('--record', metavar='LABEL',
                    help='with --applied and not --dry-run: append this run\'s renames to the record under LABEL')
    a = ap.parse_args(argv)
    rows = load(a.table)
    held = {}
    if a.hold:
        for ln in open(a.hold, encoding='utf-8'):
            t = ln.split('#')[0].strip()
            if t:
                held[t] = ln.partition('#')[2].strip()
    applied, applied_scoped = load_applied(a.applied)
    token_map, scoped, coll, skipped = plan(rows, a.stages, a.tier, held, applied, applied_scoped)
    files = sorted(f for f in os.listdir(a.src) if f.endswith(('.cpp', '.h', '.inl')) and f != 'stubs_auto.cpp')
    paths = [os.path.join(a.src, f) for f in files] + [os.path.join(ROOT, 'tools', 'stub_addresses.txt')]
    texts = {p: open(p, encoding='latin-1', newline='').read() for p in paths}
    # collisions: new names already present in the tree as identifiers (not counting tokens renamed away)
    present = collections.Counter()
    planned = dict(token_map)
    import rename_scope
    for t in texts.values():
        t = rename_scope.blank(t)            # names2: code only (comment mentions are not a clash)
        for m in SCAN.finditer(t):
            s = m.group(0)
            if s[0].isalpha() or s[0] == '_':
                present[s] += 1
    # methods already declared per class (header class bodies): a function renamed to a name its class already
    # declares is an overload / redefinition clash -> token dropped
    methods = collections.defaultdict(set)
    arity = collections.defaultdict(lambda: collections.defaultdict(list))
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
            for mm in re.finditer(r'\b([A-Za-z_]\w*)\s*\(([^()]*)\)', rename_scope.blank(''.join(body))):
                ps = mm.group(2).strip()
                arity[cm.group(1)][mm.group(1)].append(
                    None if '=' in ps or '...' in ps else (0 if ps in ('', 'void') else ps.count(',') + 1))
    tok_classes, tok_kind = collections.defaultdict(set), {}
    for r in rows:
        if r['kind'] in ('func', 'vfunc'):
            c0 = r['our_qualified'].split('(')[0].rpartition('::')[0].split('::')[-1]
            tok_classes[r['old']].add(applied.get(c0, c0))   # the class as it is spelled in the (renamed) tree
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
    kept_ovl = set()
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
                    if gone and a.keep_overloads:
                        ar = [arity[c].get(s_, []) for s_ in sorted(src_)]
                        flat = [x[0] for x in ar if len(x) == 1 and x[0] is not None]
                        if len(flat) == len(src_) and len(set(flat)) == len(flat) and (c, n) not in kept_ovl:
                            kept_ovl.add((c, n))
                            coll.append('OVERLOAD-KEPT %s -> %s inside %s (parameter counts %s)' % (
                                ', '.join(sorted(src_)), n, c, flat))
                            continue
                        if (c, n) in kept_ovl:
                            continue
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
    # names2: twin globals. A tier-A global pair is demoted (dropped unless the run includes tier B) when another
    # variable of the same unit claims the same PS2 name, or when the two are referenced by equal or nested sets of
    # annotated functions in src (adjacent arrays used by the same functions: g_keyMapsTable / AxisLookupTable)
    kind_of_row = {r['old']: r['kind'] for r in rows if r.get('decided')}
    if not a.no_twin:
        gl_rows = [r for r in rows if r['kind'] in ('global', 'cstatic')]
        unit_of = {r['old']: r['unit'] for r in gl_rows}
        dt = {r['old']: r.get('dtier') for r in gl_rows}
        refs = collections.defaultdict(set)
        want = set(unit_of)
        for p, t in texts.items():
            if not p.endswith(('.cpp', '.h')):
                continue
            starts = [m.start() for m in re.finditer(r'//\s*(?:FUNCTION|STUB):\s*LEGORACERS2\s+0x[0-9a-fA-F]+', t)]
            ends = [m.start() for m in re.finditer(r'^\s*//\s*(?:FUNCTION|STUB|SYNTHETIC|GLOBAL|VTABLE):\s*LEGORACERS2', t, re.M)]
            import bisect
            for m in SCAN.finditer(rename_scope.blank(t)):
                s = m.group(0)
                if s in want:
                    i = bisect.bisect_right(starts, m.start()) - 1
                    if i >= 0:
                        e = ends[bisect.bisect_right(ends, starts[i])] if bisect.bisect_right(ends, starts[i]) < len(ends) else len(t)
                        if m.start() < e:
                            refs[s].add((p, starts[i]))
        by_unit = collections.defaultdict(list)
        for o, u in unit_of.items():
            by_unit[u].append(o)
        new_of = {r['old']: r['new'] for r in gl_rows}
        for o in sorted(token_map):
            if kind_of_row.get(o) != 'global' or dt.get(o) != 'A':
                continue
            why = []
            for h in by_unit[unit_of[o]]:
                if h == o:
                    continue
                if new_of.get(h) and new_of[h] == new_of.get(o):
                    why.append('%s claims the same PS2 name' % h)
                elif refs.get(h) and refs.get(o) and refs[h] == refs[o] and not re.match(r'[ck]_', h):
                    # equal sets only (nested sets are common: a constant read by one of the functions); constants
                    # (c_/k_ in .rdata) are not twins of a variable
                    why.append('%s has the same reference set (%d functions)' % (h, len(refs[o])))
            if why:
                # dropped at every tier: references cannot tell the twins apart, so the pair has no evidence
                # (names2 AB run: g_keyMapsTable -> AxisLookupTable kept at AB still broke controlconfig's bucket fix)
                coll.append('TWIN %s -> %s: ambiguous pair, dropped (%s)' % (o, token_map.pop(o), '; '.join(why[:2])))
    # names2: name-lookup check (rename_scope.py): uses that would bind elsewhere, hides, accidental overrides
    model = rename_scope.Model(texts)
    sdrop, notes = rename_scope.resolve(model, token_map)
    for o, n, why in sdrop:
        coll.append('SCOPE %s -> %s dropped: %s' % (o, n, why))
    coll.extend('SCOPE-INFO ' + x for x in notes)
    # tokens dropped after planning: local statics whose key contains them are no longer whole
    gone = {o: 'dropped' for o in planned if o not in token_map}
    if gone:
        _, scoped, _, skipped = plan(rows, a.stages, a.tier, dict(held, **gone), applied, applied_scoped)
    olds = set(token_map)
    by_new = collections.defaultdict(list)
    exists_drop = []
    kind_of = {r['old']: r['kind'] for r in rows if r.get('decided')}
    for o, n in token_map.items():
        by_new[n].append(o)
        if present.get(n) and n not in olds and kind_of.get(o) in ('class', 'global', 'member'):
            coll.append('EXISTS %s -> %s: %s already used %d times in the code%s' % (
                o, n, n, present[n], ' (global: token dropped)' if kind_of.get(o) == 'global' else ''))
            if kind_of.get(o) == 'global':
                exists_drop.append(o)
    for o in exists_drop:
        token_map.pop(o, None)
        by_new[o and planned[o]].remove(o)
    if exists_drop:
        _, scoped, _, skipped = plan(rows, a.stages, a.tier, dict(held, **{o: 'dropped' for o in planned if o not in token_map}),
                                    applied, applied_scoped)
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
    if a.map_out:
        with open(a.map_out, 'w', encoding='utf-8', newline='\n') as fo:
            for o in sorted(token_map):
                fo.write('%s\t%s\n' % (o, token_map[o]))
            for unit, addr, old, new in scoped:
                fo.write('%s:0x%x:%s\t%s\n' % (unit, addr, old, new))
    if not a.dry_run:
        for p in changed:
            with open(p, 'w', encoding='latin-1', newline='') as fo:
                fo.write(new_texts[p])
        if a.applied and a.record:
            with open(a.applied, 'a', encoding='utf-8', newline='\n') as fo:
                for o in sorted(token_map):
                    fo.write('%s\t%s\t%s\n' % (a.record, o, token_map[o]))
                for unit, addr, old, new in scoped:
                    fo.write('%s\t%s:0x%x:%s\t%s\n' % (a.record, unit, addr, old, new))
    return 0


def selftest():
    """chain case: cAIAgent -> cAIObject and cAIObject -> cLegoRacer applied at tier A; a cumulative re-run at AB
    must leave the tree alone (no re-rename of the former cAIAgent), apply only the new tier-B token, and refuse a row
    whose old name is an applied new name"""
    import shutil
    import tempfile
    d = tempfile.mkdtemp(prefix='rename_selftest_')
    try:
        src = os.path.join(d, 'src')
        os.mkdir(src)
        cols = ['kind', 'pc_addr', 'unit', 'our_qualified', 'old', 'new', 'ps2_full', 'tier', 'evidence',
                'placeholder', 'scope', 'decided', 'dtier']
        rows = [('class', 'cAIAgent', 'cAIObject', 'A'), ('class', 'cAIObject', 'cLegoRacer', 'A'),
                ('class', 'cUnkFoo', 'cFoo', 'B'), ('class', 'cLegoRacer', 'cRacer', 'B'),
                ('class', 'cUnkBar', 'cAIAgent', 'B')]
        table = os.path.join(d, 't.tsv')
        with open(table, 'w', encoding='utf-8', newline='\n') as fo:
            fo.write('\t'.join(cols) + '\n')
            for k, o, n, t in rows:
                r = dict.fromkeys(cols, '')
                r.update(kind=k, our_qualified=o, old=o, new=n, tier=t, decided=n, dtier=t, scope='token')
                fo.write('\t'.join(r[c] for c in cols) + '\n')
        h = os.path.join(src, 'x.h')
        with open(h, 'w', encoding='latin-1', newline='') as fo:
            fo.write('class cAIAgent {};\nclass cAIObject {};\nclass cUnkFoo {};\nclass cUnkBar {};\n')
        applied = os.path.join(d, 'applied.tsv')
        open(applied, 'w').close()
        sa = os.path.join(ROOT, 'tools', 'stub_addresses.txt')
        keep = open(sa, encoding='latin-1', newline='').read()
        try:
            rc = main([table, '--stages', 'b', '--tier', 'A', '--src', src, '--applied', applied, '--record', 'A:b'])
            t1 = open(h, encoding='latin-1').read()
            rc |= main([table, '--stages', 'b', '--tier', 'AB', '--src', src, '--applied', applied, '--record', 'B:b'])
            t2 = open(h, encoding='latin-1').read()
        finally:
            with open(sa, 'w', encoding='latin-1', newline='') as fo:
                fo.write(keep)
        rec = open(applied, encoding='utf-8').read()
        ok = (rc == 0 and t1 == 'class cAIObject {};\nclass cLegoRacer {};\nclass cUnkFoo {};\nclass cUnkBar {};\n'
              and t2 == 'class cAIObject {};\nclass cLegoRacer {};\nclass cFoo {};\nclass cUnkBar {};\n'
              and 'B:b\tcUnkFoo\tcFoo' in rec and rec.count('\n') == 3)
        print('selftest %s' % ('PASS' if ok else 'FAIL'))
        if not ok:
            print(repr(t1), repr(t2), repr(rec))
        return 0 if ok else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)


if __name__ == '__main__':
    if sys.argv[1:] == ['--selftest']:
        sys.exit(selftest())
    sys.exit(main(sys.argv[1:]))
