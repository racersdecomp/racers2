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

import rename_scope

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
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
    """the committed record of renames already in src (tools/rename_applied.tsv): {old: new} for tokens,
    {unit:0xaddr:old: new} for function-scoped statics and {header.h:Class::old: new} for member renames.
    Lines: `label<TAB>old<TAB>new`, `#` comments."""
    tok, scoped, members = {}, {}, {}
    if path and os.path.exists(path):
        for ln in open(path, encoding='utf-8'):
            ln = ln.rstrip('\n')
            if not ln or ln.startswith('#'):
                continue
            f = ln.split('\t')
            if len(f) < 3:
                continue
            if ':0x' in f[1]:
                scoped[f[1]] = f[2]
            elif '::' in f[1]:
                members[f[1]] = f[2]
            else:
                tok[f[1]] = f[2]
    return tok, scoped, members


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
    ap.add_argument('table', nargs='?')
    ap.add_argument('--stages')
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
    ap.add_argument('--members', metavar='MANIFEST',
                    help='member-rename mode: apply the class-scoped member manifest (sav35) instead of a token table '
                         '(rows: header, class, current_member, new_member, basis, flags, evidence)')
    ap.add_argument('--fix-log', metavar='BUILD_LOG',
                    help='with --members: rename the remaining member sites a VC6 build log reports '
                         '(C2039/C2065/C2614), using the manifest for the class each site binds to')
    ap.add_argument('--record-complete', action='store_true',
                    help='with --members --applied: append every manifest row that is fully applied in the tree (the '
                         'class body no longer declares the old name and declares the new one) under --record')
    a = ap.parse_args(argv)
    rows = load(a.table) if a.table else []
    held = {}
    if a.hold:
        for ln in open(a.hold, encoding='utf-8'):
            t = ln.split('#')[0].strip()
            if t:
                held[t] = ln.partition('#')[2].strip()
    applied, applied_scoped, applied_members = load_applied(a.applied)
    if a.members:
        return member_mode(a, applied_members)
    if not a.stages:
        ap.error('--stages is required outside --members mode')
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


# ---------------------------------------------------------------------------------------------
# member renames (sav36): the sav35 manifest, applied class-scoped. A bare member token is not
# unique (m_active is in dozens of classes), so every edit is decided by the class it binds to:
#   - the declaration and everything inside that class's own body in the manifest header
#     (inline bodies, init lists, default arguments, member initialisers);
#   - unqualified uses inside member-function bodies of the class and its subclasses (a local or
#     parameter with the member's name is renamed with it, which keeps every binding);
#   - `Class::old` for the class and its subclasses;
#   - `obj.old` / `obj->old` when obj's declared type (a local, a parameter) is that class or a
#     subclass; what these heuristics miss is renamed from the compiler's own errors (--fix-log:
#     VC6 C2039 names the class a member access failed in, C2065 the enclosing member body).
# Rows whose new name collides in scope (member / method / type / macro / local / parameter) are
# skipped. Applied rows are recorded in tools/rename_applied.tsv as `header.h:Class::old<TAB>new`,
# so a re-run on another branch skips them and repairs the remaining sites from its build log.
# ---------------------------------------------------------------------------------------------

def load_manifest(path):
    rows, cols = [], None
    for ln in open(path, encoding='utf-8'):
        ln = ln.rstrip('\r\n')
        if not ln:
            continue
        if cols is None:
            cols = ln.split('\t')
            continue
        r = dict(zip(cols, ln.split('\t')))
        r.setdefault('flags', '')
        rows.append(r)
    return rows


def member_key(r):
    return '%s:%s::%s' % (r['header'], r['class'], r['current_member'])


def tok_in_spans(ctx, header, cls, tok):
    """the class body of cls in `header` contains the whole-word token tok"""
    rx = re.compile(r'\b%s\b' % re.escape(tok))
    for p, lo, hi in ctx.model.spans.get(cls, ()):
        if os.path.basename(p) == header and rx.search(ctx.masked[p][lo:hi]):
            return True
    return False


class MemberCtx:
    """the tree's class scopes, function bodies and local types, indexed once for the manifest."""

    IDENT = re.compile(r'[A-Za-z_]\w*')
    DECL = re.compile(r'\b([A-Za-z_]\w*)\s*(?:\*+|&)*\s*([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*(?=[;=,()])')

    def __init__(self, texts):
        self.texts = texts
        self.rename_lookup = {}                            # (class, stale old) -> new, set by the fix-log mode
        self.paths = sorted(p for p in texts if p.endswith(('.h', '.cpp', '.inl')))
        self.masked = {p: rename_scope.blank(texts[p]) for p in self.paths}
        self.model = rename_scope.Model(texts)
        self.alias = {}
        for m in self.masked.values():
            for mo in re.finditer(r'\btypedef\s+(?:class\s+|struct\s+)?([A-Za-z_]\w*)\s*(?:<[^;>]*>)?\s+([A-Za-z_]\w*)\s*;', m):
                self.alias[mo.group(2)] = mo.group(1)
        if self.alias:                              # resolve typedef'd bases (sSaveData = sSaveDataT<sSaveRecord>)
            for c in list(self.model.bases):
                self.model.bases[c] = [self.alias.get(b, b) for b in self.model.bases[c]]
        self.macros = set()
        for m in self.masked.values():
            self.macros |= set(re.findall(r'^\s*#\s*define\s+([A-Za-z_]\w*)', m, re.M))
        self.macro_defs = {}                              # macro -> (path, body lo, body hi)
        for p, m in self.masked.items():
            for mo in re.finditer(r'^\s*#\s*define\s+([A-Za-z_]\w*)(.*)$', m, re.M):
                self.macro_defs[mo.group(1)] = (p, mo.start(2), mo.end(2))
        self.classes = set(self.model.spans)
        self.desc = collections.defaultdict(set)   # class -> every subclass
        for c in self.classes:
            for anc in self.model.chain(c)[1:]:
                self.desc[anc].add(c)
        self.fn_uses = []                          # per body: ({unq tok: [pos]}, [(var, tok, pos)])
        self.fn_types = []                         # per body: {var: {type}}
        self.access_index = collections.defaultdict(list)   # tok -> [(body i, var, pos)]
        for i, (p, owner, lo, hi) in enumerate(self.model.body_spans):
            unq, acc = self._scan_body(p, lo, hi)
            self.fn_uses.append((unq, acc))
            self.fn_types.append(self._scan_types(p, lo, hi))
            for var, tok_, pos in acc:
                self.access_index[tok_].append((i, var, pos))
        self.owner_bodies = collections.defaultdict(list)    # class -> [body i]
        for i, (p, owner, lo, hi) in enumerate(self.model.body_spans):
            self.owner_bodies[owner].append(i)
        self._bodies_cache = {}
        self._nearest_cache = {}
        self.qual_index = collections.defaultdict(list)      # (class, tok) -> [(path, pos)]
        for p, m in self.masked.items():
            for mo in re.finditer(r'\b([A-Za-z_]\w*)\s*::\s*([A-Za-z_]\w*)\b', m):
                self.qual_index[(mo.group(1), mo.group(2))].append((p, mo.start(2)))
        # scope tree per file: a token belongs to the innermost class / function span around it
        ents = collections.defaultdict(list)
        for name, lst in self.model.spans.items():
            for (p, lo, hi) in lst:
                ents[p].append((lo, hi, ('c', name, p, lo)))
        for i, (p, owner, lo, hi) in enumerate(self.model.body_spans):
            ents[p].append((lo, hi, ('f', i)))
        self.children = collections.defaultdict(list)
        for p, lst in ents.items():
            lst.sort(key=lambda x: (x[0], -x[1]))
            stack = []
            for lo, hi, key in lst:
                while stack and (stack[-1][1] < lo or (stack[-1][0] == lo and stack[-1][1] == hi)):
                    stack.pop()
                if stack:
                    self.children[stack[-1][2]].append((lo, hi))
                stack.append((lo, hi, key))
        for k in self.children:
            self.children[k].sort()
        self._mt_cache = {}
        self._macro_type_cache = {}
        self.member_types = collections.defaultdict(dict)   # class -> {member: declared type}
        for name, lst in self.model.spans.items():
            for p, lo, hi in lst:
                self._collect_member_types(name, self.masked[p], lo, hi)
        self.fn_returns = collections.defaultdict(set)      # function name -> {return type}
        for p, owner, lo, hi in self.model.body_spans:
            m = self.masked[p]
            nm = re.match(r'(~?\w+)', m[lo:])
            if not nm:
                continue
            mm = re.search(r'([A-Za-z_]\w*)\s*(?:\*+|&)*\s*$', m[max(0, lo - 160):lo])
            if mm:
                t = self.alias.get(mm.group(1), mm.group(1))
                if t in self.classes:
                    self.fn_returns[nm.group(1)].add(t)
        self.global_types = collections.defaultdict(set)  # file-scope variable -> {type}
        for p, m in self.masked.items():
            depth = 0
            for mo in re.finditer(r'[{};]|\b(?:extern\s+)?([A-Za-z_]\w*)\s*(?:\*+|&)*\s*([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*(?=[;=(])', m):
                s = mo.group(0)
                if s == '{':
                    depth += 1
                elif s == '}':
                    depth = max(0, depth - 1)
                elif depth == 0 and mo.group(1):
                    t = self.alias.get(mo.group(1), mo.group(1))
                    if t in self.classes:
                        self.global_types[mo.group(2)].add(t)
            # function declarations / prototypes: return type -> the callee's type
            for mo in re.finditer(r'\b([A-Za-z_]\w*)\s*(?:\*+|&)*\s+(\w+)\s*\([^;{}]*\)\s*;', m):
                t = self.alias.get(mo.group(1), mo.group(1))
                if t in self.classes:
                    self.fn_returns[mo.group(2)].add(t)

    def _collect_member_types(self, name, t, lo, hi):
        i, last = lo, lo
        while i < hi:
            c = t[i]
            if c == '{':
                end = rename_scope.match_brace(t, i)
                head = t[last:i]
                if re.search(r'\b(?:union|struct|class)\s*$', head.strip()):
                    self._collect_member_types(name, t, i + 1, end - 1)   # anonymous aggregate: same class
                i = end
                last = end
                continue
            if c == ';':
                s = re.sub(r'\b(?:public|protected|private)\s*:', ' ', t[last:i])
                if '(' not in s or re.search(r'\(\s*\*', s):        # data member (or function pointer)
                    s = re.sub(r'\[[^\]]*\]|:\s*\d+|=[^,;]*', ' ', s)
                    for part in s.split(','):
                        ids = [x for x in self.IDENT.findall(part) if x not in rename_scope.KEYWORDS]
                        if len(ids) >= 2:
                            self.member_types[name][ids[-1]] = ids[-2]
                last = i + 1
            i += 1

    def member_type(self, cls, tok):
        """declared type of member tok of cls (nearest declaration in the chain), or None"""
        if not cls:
            return None
        k = (cls, tok)
        if k not in self._mt_cache:
            r = None
            for c in self.model.chain(cls):
                if tok in self.member_types.get(c, {}):
                    r = self.alias.get(self.member_types[c][tok], self.member_types[c][tok])
                    break
            self._mt_cache[k] = r
        return self._mt_cache[k]

    def line_accesses(self, p, line_lo, line_hi, owner, local_types=None, ret_cur=False):
        """[(pos, ident, receiver type or None)] for every `x.ident` / `x->ident` on the line"""
        m = self.masked[p]
        local_types = local_types or {}
        out = []
        cur = owner
        prev = None
        br_stack = []
        stack = []                     # (type before the '(', position of the '(')
        cast_lock = False
        tok_re = re.compile(r'[A-Za-z_]\w*|\d+|->|::|[.\[\]()=,;{}*&]')
        for mo in tok_re.finditer(m, line_lo, line_hi):
            tok = mo.group(0)
            pos = mo.start()
            if tok in ('.', '->', '::'):
                prev = tok
                continue
            if tok == '[':
                br_stack.append(cur)
                continue
            if tok == ']':
                if br_stack:
                    cur = br_stack.pop()
                continue
            if tok == '(':
                if prev and prev not in ('.', '->', '::', ')', ']', '('):
                    rt = self.fn_returns.get(prev)
                    t = next(iter(rt)) if rt and len(rt) == 1 else None
                    stack.append((t, pos, 'call'))
                    cur = t
                else:
                    stack.append((cur, pos, 'group'))
                prev = '('
                continue
            if tok == ')':
                if stack:
                    t, opos, kind = stack.pop()
                    seg = m[opos + 1:pos]
                    cm = re.match(r'\s*([A-Za-z_]\w*)\s*(?:\*+|&)+\s*$', seg)
                    if cm:
                        cur = self.alias.get(cm.group(1), cm.group(1))     # cast
                        cast_lock = True
                    elif kind == 'call':
                        cur = t
                    # grouping keeps the expression's value
                prev = ')'
                continue
            if tok in ('=', ',', ';', '{', '}'):
                cur, prev, cast_lock = owner, None, False
                continue
            if not (tok[0].isalpha() or tok[0] == '_'):
                prev = tok
                continue
            if cast_lock and prev == ')':
                prev = tok                     # `(Type*) expr` keeps Type
                continue
            if prev in ('.', '->'):
                out.append((pos, tok, cur))
                nt = self.member_type(cur, tok)
                if nt is None and cur:
                    for c in self.model.chain(cur):
                        nn = self.rename_lookup.get((c, tok))
                        if nn:
                            nt = self.member_type(cur, nn)
                            break
                cur = nt
            elif prev == '::':
                cur = tok if tok in self.classes else None
            else:
                t = self.local_type(local_types, tok, pos)
                if t is None:
                    t = self.macro_type(tok)
                if t is None:
                    g = self.global_types.get(tok)
                    t = next(iter(g)) if g and len(g) == 1 else None
                if t is None and owner:
                    t = self.member_type(owner, tok)
                if t is None and tok in self.classes:
                    t = tok
                cur = self.alias.get(t, t) if t else None
            prev = tok
        return (out, cur) if ret_cur else out

    def macro_type(self, name):
        """the type an object-like macro's body evaluates to (#define FE_NET gTheGameManager.pNetControl)"""
        if name in self._macro_type_cache:
            return self._macro_type_cache[name]
        self._macro_type_cache[name] = None           # recursion guard
        r = None
        md = self.macro_defs.get(name)
        if md and md[2] - md[1] < 400:
            _, r = self.line_accesses(md[0], md[1], md[2], None, None, ret_cur=True)
        self._macro_type_cache[name] = r
        return r

    def innermost(self, key, pos):
        """True when pos lies in span `key` and in none of its direct children"""
        ch = self.children.get(key)
        if not ch:
            return True
        import bisect
        i = bisect.bisect_right(ch, (pos, float('inf'))) - 1
        return not (i >= 0 and ch[i][0] <= pos < ch[i][1])

    def bodies_for(self, C):
        """body indices of C and every subclass"""
        r = self._bodies_cache.get(C)
        if r is None:
            idx = set(self.owner_bodies.get(C, ()))
            for d in self.desc.get(C, ()):
                idx.update(self.owner_bodies.get(d, ()))
            r = self._bodies_cache[C] = tuple(sorted(idx))
        return r

    def nearest(self, cls, tok):
        """the class in cls's chain (cls first) that declares tok; a use `obj.tok` binds to it"""
        k = (cls, tok)
        if k not in self._nearest_cache:
            r = None
            for c in self.model.chain(cls):
                if tok in self.model.decl.get(c, ()):
                    r = c
                    break
            self._nearest_cache[k] = r
        return self._nearest_cache[k]

    def _scan_body(self, p, lo, hi):
        m = self.masked[p]
        unq, acc = collections.defaultdict(list), []
        for mo in self.IDENT.finditer(m, lo, hi):
            s = mo.group(0)
            if s in rename_scope.KEYWORDS:
                continue
            j = mo.start() - 1
            while j >= lo and m[j] in ' \t\r\n':
                j -= 1
            var = None
            if j >= lo and m[j] == '.':
                var = self._prev_ident(m, j - 1, lo)
            elif j >= lo and m[j] == '>' and j > lo and m[j - 1] == '-':
                var = self._prev_ident(m, j - 2, lo)
            elif j >= lo and m[j] == ':' and j > lo and m[j - 1] == ':':
                continue                     # X::name: qualified, handled by the Class::old pass
            if var is not None:
                acc.append((var, s, mo.start()))
            else:
                unq[s].append(mo.start())
        return unq, acc

    @staticmethod
    def _prev_ident(m, j, lo):
        while j >= lo and m[j] in ' \t\r\n':
            j -= 1
        k = j
        while k >= lo and (m[k].isalnum() or m[k] == '_'):
            k -= 1
        return m[k + 1:j + 1]

    def _scan_types(self, p, lo, hi):
        out = collections.defaultdict(list)
        m = self.masked[p]
        for mo in self.DECL.finditer(m, lo, hi):
            t, name = mo.group(1), mo.group(2)
            t = self.alias.get(t, t)
            if t not in self.classes:
                continue
            out[name].append((mo.start(2), t))
            # `sPoint pos, size;` - further declarators share the type
            pos = mo.end()
            while pos < hi and m[pos] == ',':
                mo2 = re.match(r',\s*([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*(?=[,;)])', m[pos:hi])
                if not mo2:
                    break
                out[mo2.group(1)].append((pos + 1, t))
                pos += mo2.end()
        return dict(out)

    @staticmethod
    def local_type(local_types, var, pos):
        """the type of var in scope at pos: the last declaration before it"""
        best = None
        for dpos, t in (local_types or {}).get(var, ()):
            if dpos <= pos:
                best = t
        return best


def member_collisions(ctx, r, cmap):
    h, C, old, new = r['header'], r['class'], r['current_member'], r['new_member']
    why = []
    chain = ctx.model.chain(C)
    near = set(chain) | ctx.desc.get(C, set())
    decl = ctx.model.decl
    for X in sorted(near):
        if new in decl.get(X, ()):
            other = cmap.get((X, new))
            if other is None:
                why.append('COLL-MEMBER %s::%s already declared' % (X, new))
            elif other == new and X != C:
                why.append('COLL-MEMBER %s::%s is another row to the same name' % (X, new))
    if new in ctx.macros:
        why.append('COLL-MACRO %s is a #define' % new)
    if new in ctx.classes:
        why.append('COLL-TYPE %s is a class name' % new)
    for i in ctx.bodies_for(C):
        owner = ctx.model.body_spans[i][1]
        unq = ctx.fn_uses[i][0]
        if old in unq and new in unq:
            why.append('COLL-LOCAL %s body uses %s and %s' % (owner, old, new))
            break
    return why


def member_plan(ctx, rows, applied):
    """-> (rows to apply, [(row, reason)]) ; a fixed point: a row dropped for a collision can free another"""
    skips, pend = [], []
    for r in rows:
        old, new = r['current_member'], r['new_member']
        if r['flags']:
            skips.append((r, 'FLAG ' + r['flags']))
            continue
        if r['basis'] == 'KEEP-PLACEHOLDER':
            skips.append((r, 'PLACEHOLDER'))
            continue
        if old == new:
            skips.append((r, 'NOCHANGE'))
            continue
        po, pn = tok_in_spans(ctx, r['header'], r['class'], old), tok_in_spans(ctx, r['header'], r['class'], new)
        if not po:
            skips.append((r, 'ALREADY in tree' if pn else 'NOTFOUND in header'))
            continue
        if member_key(r) in applied and applied[member_key(r)] != new:
            skips.append((r, 'CHAIN record has %s -> %s' % (member_key(r), applied[member_key(r)])))
            continue
        pend.append(r)
    for _ in range(20):
        cmap = {}
        split = set()
        seen_new = collections.Counter()
        for r in pend:
            k = (r['class'], r['current_member'])
            if k in cmap and cmap[k] != r['new_member']:
                split.add(k)
            cmap.setdefault(k, r['new_member'])
            seen_new[(r['class'], r['new_member'])] += 1
        for k in split:
            cmap[k] = None
        dropped = []
        for r in pend:
            why = member_collisions(ctx, r, cmap)
            if cmap.get((r['class'], r['current_member']), 0) is None:
                why.append('COLL-SPLIT two rows rename %s::%s differently' % (r['class'], r['current_member']))
            if seen_new[(r['class'], r['new_member'])] > 1:
                why.append('COLL-DUP two rows -> %s::%s' % (r['class'], r['new_member']))
            if why:
                dropped.append((r, '; '.join(why)))
        if not dropped:
            return pend, skips, cmap
        for r, why in dropped:
            skips.append((r, why))
            pend.remove(r)
    return pend, skips, cmap


def member_edits(ctx, r, cmap):
    h, C, old, new = r['header'], r['class'], r['current_member'], r['new_member']

    def target(cls):
        """the new name for an `old` use binding in cls's scope (None: that declaration has no row)"""
        return cmap.get((ctx.nearest(cls, old), old))

    out = []
    # A) the class body in the manifest header: tokens at class scope or directly in it
    #    (inline bodies are handled by the C pass; a nested class by its own row)
    for p, lo, hi in ctx.model.spans.get(C, ()):
        if os.path.basename(p) != h:
            continue
        tgt = target(C)
        if tgt is None:
            continue
        key = ('c', C, p, lo)
        for mo in re.finditer(r'\b%s\b' % re.escape(old), ctx.masked[p][lo:hi]):
            s, e = lo + mo.start(), lo + mo.end()
            if not ctx.innermost(key, s):
                continue
            j = s - 1
            while j >= 0 and ctx.masked[p][j] in ' \t':
                j -= 1
            if j >= 0 and ctx.masked[p][j] in '.:':
                continue                     # obj.old / X::old at class scope: the other passes decide
            out.append((p, s, e, tgt))
    # B) Class::old: qualified lookup starts at the named class
    for X in [C] + sorted(ctx.desc.get(C, ())):
        for p, pos in ctx.qual_index.get((X, old), ()):
            tgt = target(X)
            if tgt is not None:
                out.append((p, pos, pos + len(old), tgt))
    # C) unqualified / this-> uses in member bodies of the class and its subclasses
    for i in ctx.bodies_for(C):
        p, owner, lo, hi = ctx.model.body_spans[i]
        tgt = target(owner)
        if tgt is None:
            continue
        unq, acc = ctx.fn_uses[i]
        for pos in unq.get(old, ()):
            if ctx.innermost(('f', i), pos):
                out.append((p, pos, pos + len(old), tgt))
        for var, tok, pos in acc:
            if tok == old and var == 'this' and ctx.innermost(('f', i), pos):
                out.append((p, pos, pos + len(old), tgt))
    # D) typed member accesses anywhere: obj.old / obj->old with obj's declared type
    for i, var, pos in ctx.access_index.get(old, ()):
        p, owner, lo, hi = ctx.model.body_spans[i]
        t = MemberCtx.local_type(ctx.fn_types[i], var, pos)
        tgt = target(t) if t else None
        if tgt is not None:
            out.append((p, pos, pos + len(old), tgt))
    return out


def member_record(a, ctx, rows, applied_members):
    """--record-complete: append every row whose declaration is already at the new name in the tree"""
    if not a.applied or not a.record:
        print('record-complete needs --applied FILE and --record LABEL')
        return 1
    done, skip = [], collections.Counter()
    for r in rows:
        if r['flags'] or r['basis'] == 'KEEP-PLACEHOLDER' or r['current_member'] == r['new_member']:
            skip['not a rename'] += 1
            continue
        if r['new_member'] in ctx.model.decl.get(r['class'], ()) and \
                r['current_member'] not in ctx.model.decl.get(r['class'], ()):
            if applied_members.get(member_key(r)) == r['new_member']:
                skip['already recorded'] += 1
                continue
            done.append(r)
        else:
            skip['not complete'] += 1
    if not a.dry_run:
        with open(a.applied, 'a', encoding='utf-8', newline='\n') as fo:
            for r in done:
                fo.write('%s\t%s\t%s\n' % (a.record, member_key(r), r['new_member']))
    print('record-complete: %d rows recorded under %s, %d skipped %s' % (len(done), a.record, sum(skip.values()), dict(skip)))
    return 0


ERR = re.compile(r"^(?P<file>[^(\n]+)\((?P<line>\d+)\)\s*:\s*(?:fatal\s+)?error\s+(?P<code>C\d+)\s*:\s*"
                 r"'(?P<a>[^']*)'\s*(?::\s*(?P<rest>.*))?$")


def member_binding(ctx, by_class, rt, ident):
    """(class the use binds to, its new name or None) for `rt.ident`; stale (already renamed) names map back
    through the row that produced them."""
    if not rt:
        return None, None
    for c in ctx.model.chain(rt):
        rows = by_class.get(c, {})
        if ident in rows:
            return c, rows[ident]['new_member']
        if ident in ctx.model.decl.get(c, ()):
            return c, None                      # declared here and not renamed: leave it
    olds = {r['current_member'] for rr in by_class.values() for r in rr.values() if r['new_member'] == ident}
    for c in ctx.model.chain(rt):
        rows = by_class.get(c, {})
        hit = [o for o in olds if o in rows]
        if len(hit) == 1:
            return c, rows[hit[0]]['new_member']
    # last resort: a stale name from an older bare-token rename, matched case- and m_-insensitively
    low = ident.lower()
    if low.startswith('m_'):
        low = low[2:]
    low = low.replace('_', '')
    hits = []
    for c in ctx.model.chain(rt):
        for d in ctx.model.decl.get(c, ()):
            dl = d.lower()[2:] if d.lower().startswith('m_') else d.lower()
            if dl.replace('_', '') == low:
                hits.append((c, d))
        if hits:
            break
    if len(hits) == 1:
        return hits[0]
    return None, None


def member_fix_log(a, ctx, rows, applied):
    """rename the member sites a VC6 build log still reports (the declaration is already renamed)"""
    by_class = collections.defaultdict(dict)     # class -> old -> row
    for r in rows:
        if r['flags'] or r['current_member'] == r['new_member']:
            continue
        by_class[r['class']].setdefault(r['current_member'], r)
    paths = {os.path.normcase(os.path.abspath(p)): p for p in ctx.paths}
    ctx.rename_lookup = {(c, o): r['new_member'] for c, d in by_class.items() for o, r in d.items()}
    edits = collections.defaultdict(dict)
    unresolved = collections.Counter()
    for ln in open(a.fix_log, encoding='latin-1', errors='replace'):
        mo = ERR.match(ln.rstrip('\r\n'))
        if not mo:
            continue
        code, ident = mo.group('code'), mo.group('a')
        cls = None
        if code == 'C2614':                      # 'cFoo' : illegal member initialization: 'm_x' is not a base or member
            cls = ident
            mm = re.search(r"'([A-Za-z_]\w*)'", mo.group('rest') or '')
            ident = mm.group(1) if mm else None
        elif code == 'C2039':                    # 'm_x' : is not a member of 'cFoo'
            mm = re.search(r"is not a member of '([^']+)'", mo.group('rest') or '')
            cls = re.sub(r'<.*', '', mm.group(1).split('::')[-1]).strip() if mm else None
        elif code not in ('C2065', 'C2411'):
            continue
        if not ident:
            continue
        key = paths.get(os.path.normcase(os.path.abspath(mo.group('file').strip())))
        if not key:
            unresolved['file not in tree: ' + mo.group('file').strip()] += 1
            continue
        off = sum(len(x) + 1 for x in ctx.masked[key].split('\n')[:int(mo.group('line')) - 1])
        line_lo = off
        line_hi = ctx.masked[key].find('\n', off)
        line_hi = len(ctx.masked[key]) if line_hi < 0 else line_hi
        owner, bidx = None, None
        for bi, (p, o, lo, hi) in enumerate(ctx.model.body_spans):
            if p == key and lo <= line_hi and hi >= off:
                owner, bidx = o, bi
                break
        if owner is None:
            q = re.findall(r'([A-Za-z_]\w*)\s*::\s*(?:~?[A-Za-z_]\w*|operator\s*\S+)\s*\(', ctx.masked[key][:off])
            if q:
                owner = q[-1]
            else:
                q = re.findall(r'([A-Za-z_]\w*)\s*::', ctx.masked[key][line_lo:line_hi])
                if q:
                    owner = q[0]
        if owner is None:
            for c, lst in ctx.model.spans.items():
                if any(p == key and lo <= off <= hi for p, lo, hi in lst):
                    owner = c
                    break
        cand = None
        probe = cls or owner
        if probe:
            for c in ctx.model.chain(probe):
                if ident in by_class.get(c, {}):
                    cand = by_class[c][ident]
                    break
        m = ctx.masked[key]
        rx = re.compile(r'\b%s\b' % re.escape(ident))
        epath = key
        region_lo, region_hi = line_lo, line_hi
        if not rx.search(m, line_lo, line_hi):
            if bidx is not None:
                blo, bhi = ctx.model.body_spans[bidx][2], ctx.model.body_spans[bidx][3]
                b = m.find('{', blo)             # ctor error reported at the body brace: search its init list
                if b >= 0 and off <= b:
                    region_lo, region_hi = blo, b
            if region_lo == line_lo:
                # macro expansion: follow the ident into a macro body used on this line
                for mtok in re.findall(r'[A-Za-z_]\w*', m[line_lo:line_hi]):
                    md = ctx.macro_defs.get(mtok)
                    if md and re.search(r'\b%s\b' % re.escape(ident), ctx.masked[md[0]][md[1]:md[2]]):
                        epath, region_lo, region_hi = md
                        m = ctx.masked[epath]
                        owner, bidx = None, None
                        break
        elif bidx is not None:
            # one proven use: every use of the same binding in this function is wrong too
            region_lo, region_hi = ctx.model.body_spans[bidx][2], ctx.model.body_spans[bidx][3]
        # every occurrence in the region with the class it binds to
        occs, seen = [], set()
        for pos, tok, rt in ctx.line_accesses(epath, region_lo, region_hi, owner, ctx.fn_types[bidx] if bidx is not None else None):
            if tok != ident:
                continue
            seen.add(pos)
            B, t = member_binding(ctx, by_class, rt, ident)
            occs.append((pos, B, t))
        for mo2 in rx.finditer(m, region_lo, region_hi):
            pos = mo2.start()
            if pos in seen:
                continue
            j = pos - 1
            while j >= region_lo and m[j] in ' \t':
                j -= 1
            if j >= region_lo and (m[j] == '.' or (m[j] == '>' and m[j - 1] == '-')):
                occs.append((pos, None, None))
                continue
            if j >= line_lo and m[j] == ':':
                q = re.search(r'([A-Za-z_]\w*)\s*$', m[max(region_lo, j - 80):j])
                B, t = member_binding(ctx, by_class, q.group(1) if q else None, ident)
                occs.append((pos, B, t))
                continue
            B, t = member_binding(ctx, by_class, owner or cls, ident)
            occs.append((pos, B, t))
        if cls:
            keep = [o for o in occs if o[1] and o[1] in ctx.model.chain(cls)]
        else:
            keep = occs
        chosen = [(pos, t) for pos, B, t in keep if t]
        if chosen:
            for pos, t in chosen:
                edits[epath][pos] = (pos + len(ident), t)
            continue
        if not cand:
            unresolved['%s:%s (class %s)' % (os.path.basename(key), ident, probe or '?')] += 1
            continue
        new = cand['new_member']
        hits = list(rx.finditer(m, region_lo, region_hi))
        if len(hits) > 1:
            # one old name with exactly one row in the whole manifest: every member-access hit binds to it
            same = [r for r in rows if not r['flags'] and r['current_member'] == ident and r['new_member'] != ident]
            if len(same) == 1 and all(h_.start() > 0 and m[h_.start() - 1] in '.>' for h_ in hits):
                for h_ in hits:
                    edits[epath][h_.start()] = (h_.end(), same[0]['new_member'])
                continue
            unresolved['ambiguous %s:%d %s (%d occurrences on the line)' % (
                os.path.basename(key), int(mo.group('line')), ident, len(hits))] += 1
            continue
        for to in hits:
            pos = to.start()
            j = pos - 1
            while j >= region_lo and m[j] in ' \t':
                j -= 1
            memberish = j >= region_lo and (m[j] == '.' or (m[j] == '>' and m[j - 1] == '-') or
                                            (m[j] == ':' and m[j - 1] == ':'))
            if not memberish:
                # unqualified: only inside a body of a class related to the declaring class
                if not owner:
                    continue
                rel = owner == cand['class'] or cand['class'] in ctx.model.chain(owner) or owner in ctx.desc.get(cand['class'], ())
                if not rel:
                    continue
                # a constructor init list `: old(...)` / `, old(...)` is a member too
                if not (re.search(r'[: ,]\s*$', m[max(region_lo, pos - 3):pos]) and m[pos + len(ident):pos + len(ident) + 1].strip() in '(['):
                    # skip declarations (type before, ; , = [ after)
                    after = m[pos + len(ident):pos + len(ident) + 3]
                    if re.match(r'\s*(?:[;=\[]|\()', after) and re.search(r'\b[A-Za-z_]\w*\s*$', m[max(region_lo, pos - 20):pos]):
                        pre = m[max(region_lo, pos - 20):pos].split()[-1] if m[max(region_lo, pos - 20):pos].split() else ''
                        if pre in ctx.classes or pre in rename_scope.KEYWORDS or pre in ('int', 'float', 'char', 'void', 'unsigned', 'signed', 'long', 'short', 'bool'):
                            continue
            edits[epath][pos] = (pos + len(ident), new)
    n = 0
    for p, d in edits.items():
        text = ctx.texts[p]
        out, pos = [], 0
        for s in sorted(d):
            e, new = d[s]
            if s < pos:
                continue
            out.append(text[pos:s])
            out.append(new)
            pos = e
            n += 1
        out.append(text[pos:])
        if not a.dry_run:
            with open(p, 'w', encoding='latin-1', newline='') as fo:
                fo.write(''.join(out))
        ctx.texts[p] = ''.join(out)
        ctx.masked[p] = rename_scope.blank(ctx.texts[p])
    print('fix-log: %d sites renamed from %s' % (n, a.fix_log))
    for k, v in unresolved.most_common(40):
        print('UNRESOLVED %d %s' % (v, k))
    return 0


def member_mode(a, applied_members):
    texts = {}
    for f in sorted(os.listdir(a.src)):
        if f.endswith(('.cpp', '.h', '.inl')) and f != 'stubs_auto.cpp':
            p = os.path.join(a.src, f)
            texts[p] = open(p, encoding='latin-1', newline='').read()
    ctx = MemberCtx(texts)
    rows = load_manifest(a.members)
    if a.fix_log:
        return member_fix_log(a, ctx, rows, applied_members)
    if a.record_complete:
        return member_record(a, ctx, rows, applied_members)
    ok, skips, cmap = member_plan(ctx, rows, applied_members)
    edits = collections.defaultdict(dict)
    bad = set()
    for r in ok:
        for p, s, e, new in member_edits(ctx, r, cmap):
            cur = edits[p].get(s)
            if cur and (cur[0] != e or cur[1] != new):
                bad.add(id(cur[2]))
                bad.add(id(r))
            else:
                edits[p][s] = (e, new, r)
    lost = [r for r in ok if id(r) in bad]
    ok = [r for r in ok if id(r) not in bad]
    for r in lost:
        skips.append((r, 'CONFLICT edits overlap another row'))
    for p in list(edits):
        edits[p] = {s: v for s, v in edits[p].items() if id(v[2]) not in bad}
        if not edits[p]:
            del edits[p]
    per_row = collections.Counter()
    new_texts = dict(texts)
    for p, d in edits.items():
        text = texts[p]
        out, pos = [], 0
        for s in sorted(d):
            e, new, r = d[s]
            if s < pos:
                continue
            out.append(text[pos:s])
            out.append(new)
            pos = e
            per_row[(r['header'], r['class'], r['current_member'])] += 1
        out.append(text[pos:])
        new_texts[p] = ''.join(out)
    changed = [p for p in new_texts if new_texts[p] != texts[p]]
    print('members: %d rows applied, %d skipped; %d files, %d replacements' % (
        len(ok), len(skips), len(changed), sum(per_row.values())))
    reasons = collections.Counter(w.split()[0] if w else '?' for _, w in skips)
    print('skips by reason:', dict(reasons))
    for r, why in skips:
        if not why.startswith(('NOCHANGE', 'PLACEHOLDER')):
            print('SKIP %s %s::%s -> %s: %s' % (r['header'], r['class'], r['current_member'], r['new_member'], why))
    if a.diff and changed:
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
