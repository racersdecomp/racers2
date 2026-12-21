#!/usr/bin/env python
"""vtrename.py - class-aware renamer for virtual-slot placeholders (worker nm1, notes/naming_pass.md section 9c).

names1-4 (tools/rename_apply.py) renamed a virtual token only tree-wide, so the 153 `VTable0xNN` tokens shared by
unrelated hierarchies (and the virtual FUN_xxxxxxxx overloads) stayed placeholders. This tool renames per FAMILY:
(root class, token), where the root is a class that declares the token while none of its ancestors does, and the
family is the root plus every descendant that redeclares (overrides) it. One family = one vtable slot of one
hierarchy, so every override gets the same name.

usage: python tools/ps2/vtrename.py plan  [--tier A|AB] [--only HEADER[,HEADER]] [--src src] [-v]
       python tools/ps2/vtrename.py apply [--tier A|AB] [--only HEADER[,HEADER]] [--src src] [--map-out FILE]
       python tools/ps2/vtrename.py fixerr BUILDLOG MAPFILE [--src src]    (member-access sites the compiler names)

Evidence: notes/ps2_names.md table (d) (PC addr -> PS2 name, band, evidence; LR2_SHARED or the main checkout).
  A  = band HIGH;  AB = also MEDIUM when the evidence has the vtable-slot code V.
  A proposal counts only when the PS2 class is the defining class (or its PS2 name from table (a)); a class
  mismatch (cApplication::GetVersionNumber on cLegoWeapon::VTable0x54) is listed and ignored.
  A family is renamed when its accepted proposals are unanimous. Dissent below the tier is listed, not a veto.
Skips (listed by `plan`): SPLIT (proposals disagree), MULTIROOT (a class inherits the token from two roots),
  HIDE (the new name is already declared in the root's ancestors or anywhere in its subtree), MERGE (two families
  of one class get the same name), LOCAL (the new name is used unqualified in a body of a subtree class without
  being declared in its chain: it would rebind), HOLD (tools/rename_hold.txt), APPLIED (already in tools/rename_applied.tsv).
Apply: declarations in family class bodies (old name kept as a `// VTable0xNN` comment), `X::tok` for X in the
  subtree, unqualified uses inside subtree member bodies, `this->tok`, member accesses of tokens that only this
  family declares, decorated names `??tok@X@@` in comments. Other member accesses (`p->VTable0x18()` with p of an
  unknown type) are left for the compiler: build, then `fixerr` renames the token on each line where cl reports
  C2039 "'tok' : is not a member of 'X'" with X in a renamed family's subtree. Repeat until the build is clean.
"""
import collections
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.dirname(HERE))
import rename_scope as rs  # noqa: E402

SHARED = (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..')))
TOKEN = re.compile(r'^(?:VTable0x[0-9a-fA-F]+|FUN_[0-9a-fA-F]{8})$')
ANN = re.compile(r'//\s*(?:FUNCTION|STUB):\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)')


def read_tree(src):
    texts = {}
    for d, _, fs in os.walk(src):
        for f in fs:
            if f.endswith(('.h', '.cpp', '.inl')):
                p = os.path.join(d, f)
                texts[p] = open(p, encoding='latin-1', newline='').read()
    return texts


def load_ps2():
    p = os.path.join(SHARED, 'notes', 'ps2_names.md')
    fn, cls = {}, {}
    sec = None
    for ln in open(p, encoding='utf-8'):
        if ln.startswith('## '):
            sec = ln[3:6]
            continue
        if not ln.startswith('| ') or ln.startswith('|---'):
            continue
        c = [x.strip() for x in ln.strip().strip('|').split('|')]
        if sec == '(a)' and len(c) >= 5 and c[0] != 'our class':
            cls[c[0]] = c[1]
        elif sec == '(d)' and len(c) >= 6 and c[0].startswith('0x'):
            m = re.match(r'(?:(\w+)::)?(~?\w+)\s*\(', c[2])
            if m:
                fn[int(c[0], 16)] = dict(pcls=m.group(1), meth=m.group(2), full=c[2], band=c[4],
                                         ev=c[5].split(), ours=c[1])
    return fn, cls


def class_spans(t):
    """[(start, end, name)] of class bodies in blanked text t (nested included)"""
    out = []
    for m in re.finditer(r'\b(?:class|struct)\s+([A-Za-z_]\w*)\s*(?::[^{;()]*)?\{', t):
        b = m.end() - 1
        out.append((b + 1, rs.match_brace(t, b) - 1, m.group(1)))
    return out


def enclosing(spans, pos):
    best = None
    for s, e, n in spans:
        if s <= pos < e and (best is None or s > best[0]):
            best = (s, e, n)
    return best


def defs_by_class(texts):
    """(class, token) -> [addr] from annotated definitions (out-of-line `X::tok(` or inline in a class body)"""
    out = collections.defaultdict(list)
    for p, raw in texts.items():
        bl = rs.blank(raw)
        spans = None
        for m in ANN.finditer(raw):
            addr = int(m.group(1), 16)
            seg = bl[m.end():m.end() + 400]
            fm = re.search(r'(?:([A-Za-z_]\w*)\s*::\s*)?(~?[A-Za-z_]\w*)\s*\(', seg)
            if not fm or not TOKEN.match(fm.group(2)):
                continue
            c = fm.group(1)
            if not c:
                spans = spans if spans is not None else class_spans(bl)
                e = enclosing(spans, m.start())
                c = e[2] if e else None
            if c:
                out[(c, fm.group(2))].append(addr)
    return out


VTANN = re.compile(r'//\s*VTABLE:\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)[ \t]*([A-Za-z_]\w*)?')


def load_vtables(texts):
    """class -> [(slots, label)] from `// VTABLE: LEGORACERS2 0xADDR [base]` annotations and vtables.csv"""
    slots = {}
    path = os.path.join(SHARED, 'ghidra_out2', 'vtables.csv')
    if os.path.exists(path):
        for ln in open(path).read().splitlines()[1:]:
            a, _, fs = ln.split(',')
            slots[int(a, 16)] = [int(x, 16) for x in fs.split(';') if x]
    out = collections.defaultdict(list)
    for raw in texts.values():
        for m in VTANN.finditer(raw):
            cm = re.search(r'\b(?:class|struct)\s+([A-Za-z_]\w*)\s*[:{]', raw[m.end():m.end() + 2000])
            if cm and int(m.group(1), 16) in slots:
                out[cm.group(1)].append((slots[int(m.group(1), 16)], m.group(2)))
    return out


def slot_roots(model, vts, defs, c, tok, roots):
    """multiple inheritance by vtable slot: the root whose vtable (c's binary vtable for that base) holds c's own
    definition of tok at slot offset 0xNN. None when tok is not VTable0xNN or the vtables do not decide."""
    if not tok.startswith('VTable0x') or not defs.get((c, tok)) or not vts.get(c):
        return None
    i, mine = int(tok[8:], 16) // 4, set(defs[(c, tok)])
    hit = set()
    for fs, label in vts[c]:
        if i >= len(fs) or fs[i] not in mine:
            continue
        for r in roots:
            if label == r or (label and r in model.chain(label)):
                hit.add(r)
    return sorted(hit) if len(hit) == 1 else None


BUILTIN = {'int', 'float', 'char', 'void', 'long', 'short', 'double', 'const', 'unsigned', 'signed', 'bool'}


def _norm_params(ps):
    out = []
    for a in ps.split(','):
        a = re.sub(r'\b(?:struct|class|enum)\s+', '', re.sub(r'=.*', '', a)).strip()
        a = re.sub(r'\s*([*&])\s*', r' \1 ', a).split()
        if len(a) > 1 and re.match(r'^[A-Za-z_]\w*$', a[-1]) and a[-1] not in BUILTIN:
            a = a[:-1]
        out.append(' '.join(a))
    return ','.join(x for x in out if x not in ('', 'void'))


def decl_sigs(texts):
    """(class, token) -> normalised parameter types of the in-class declaration"""
    out = {}
    pat = re.compile(r'\b([A-Za-z_]\w*)\s*\(([^()]*)\)')
    for p, raw in texts.items():
        bl = rs.blank(raw)
        for s, e, n in class_spans(bl):
            for m in pat.finditer(bl, s, e):
                if _at_class_scope(bl, (s, e, n), m.start()):
                    out.setdefault((n, m.group(1)), _norm_params(m.group(2)))
    return out


def load_skip_lists():
    held, applied = set(), set()
    hp = os.path.join(ROOT, 'tools', 'rename_hold.txt')
    if os.path.exists(hp):
        for ln in open(hp):
            ln = ln.split('#')[0].strip()
            if ln:
                held.add(ln.split()[0])
    return held, applied


def plan(texts, tier, only=None, verbose=False):
    model = rs.Model(texts)
    # typedef aliases (`typedef cLegoWeapon cWeapon;`): bases written with the alias name resolve to the class
    alias = {}
    for raw in texts.values():
        for m in re.finditer(r'\btypedef\s+(?:class\s+|struct\s+)?([A-Za-z_]\w*)\s+([A-Za-z_]\w*)\s*;', rs.blank(raw)):
            alias[m.group(2)] = m.group(1)
    for c, bs in list(model.bases.items()):
        model.bases[c] = [alias.get(b, b) for b in bs]
    model.alias = alias
    fn, cmap = load_ps2()
    defs = defs_by_class(texts)
    vts = load_vtables(texts)
    held, _ = load_skip_lists()
    classes = set(model.decl) | set(model.bases)
    children = collections.defaultdict(set)
    for c, bs in model.bases.items():
        for b in bs:
            children[b].add(c)

    def subtree(r, tok=None, mem=()):
        # with tok: stop at a class that declares tok without being a family member; its declaration overrides
        # another root's slot (cWheel::VTable0x0c() is cObject's, not cUnk0x54::VTable0x0c(sSurface*, int, int))
        out, q = set(), [r]
        while q:
            c = q.pop()
            if c in out or (tok and c != r and tok in model.decl.get(c, ()) and c not in mem):
                continue
            out.add(c)
            q.extend(children.get(c, ()))
        return out | {a for a, b in alias.items() if b in out}

    # where each class is declared (header path), for --only
    where = {}
    for p, raw in texts.items():
        for s, e, n in class_spans(rs.blank(raw)):
            where.setdefault(n, os.path.basename(p))

    sig = decl_sigs(texts)
    fams = {}          # (root, tok) -> dict
    multiroot, sigskip = [], []
    blocked = set()
    for c in sorted(classes):
        for tok in sorted(model.decl.get(c, ())):
            if not TOKEN.match(tok):
                continue
            ch = model.chain(c)
            roots = [a for a in ch if tok in model.decl.get(a, ()) and
                     not any(tok in model.decl.get(x, ()) for x in model.chain(a)[1:])]
            if len(roots) > 1:
                # multiple inheritance: the declaration overrides the root(s) whose parameter list it repeats
                mine = sig.get((c, tok))
                hit = [r for r in roots if mine is not None and sig.get((r, tok)) == mine]
                if len(hit) != 1:
                    hit = slot_roots(model, vts, defs, c, tok, roots) or hit
                if len(hit) == 1:
                    roots = hit
                else:
                    multiroot.append((c, tok, roots))
                    blocked.update((r, tok) for r in roots)
                    continue
            if len(roots) != 1:
                multiroot.append((c, tok, roots))
                continue
            # a different parameter list from the root's is not an override of it: the declaration overrides a
            # base the model missed (cWheel::VTable0x0c() overrides cObject's inline VTable0x0c() {}, not
            # cUnk0x54::VTable0x0c(sSurface*, int, int)) or starts a new virtual. Leave it out of the family.
            mine, rsig = sig.get((c, tok)), sig.get((roots[0], tok))
            if c != roots[0] and mine is not None and rsig is not None and mine != rsig:
                sigskip.append((c, tok, roots[0]))
                continue
            f = fams.setdefault((roots[0], tok), dict(root=roots[0], tok=tok, members=[], props=[], ignored=[]))
            f['members'].append(c)
    for (r, tok), f in fams.items():
        virtual = any(tok in model.virt.get(m, ()) for m in f['members'])
        f['virtual'] = virtual
        for m in f['members']:
            for a in defs.get((m, tok), ()):
                row = fn.get(a)
                if not row:
                    continue
                okcls = row['pcls'] in (m, cmap.get(m))
                acc = row['band'] == 'HIGH' or (tier == 'AB' and row['band'] == 'MEDIUM' and 'V' in row['ev'])
                rec = (m, a, row['meth'], row['band'], ' '.join(row['ev']), row['full'])
                if not okcls:
                    f['ignored'].append(('CLASS', rec))
                elif acc:
                    f['props'].append(rec)
                else:
                    f['ignored'].append(('TIER', rec))
    decided, skipped = {}, []
    for key, f in sorted(fams.items()):
        names = sorted({p[2] for p in f['props']})
        if not names:
            continue
        if not f['virtual'] and f['tok'].startswith('FUN_'):
            continue            # non-virtual FUN_ members: stage c of rename_apply
        sub = subtree(f['root'], f['tok'], set(f['members']))
        f['subtree'] = sub
        if only and not any(where.get(m) in only for m in f['members']):
            continue
        if key in blocked:
            skipped.append(('MULTI', key, names, f))
            continue
        if len(names) > 1:
            skipped.append(('SPLIT', key, names, f))
            continue
        new = names[0]
        f['new'] = new
        if f['tok'] in held or new in held:
            skipped.append(('HOLD', key, [new], f))
            continue
        anc = model.chain(f['root'])[1:]
        # an existing declaration of the new name with a different parameter list is an overload, not a clash
        # (cCinematicDirector::UpdateObject(int) beside the slot's UpdateObject(float)); the same list would
        # make it an override (or a redefinition), so it blocks
        tsig = sig.get((f['root'], f['tok']))
        hide = [c for c in list(sub) + anc if new in model.decl.get(c, ()) and
                (tsig is None or sig.get((c, new)) in (None, tsig) or new in model.virt.get(c, ()))]
        f['overload'] = [c for c in list(sub) + anc if new in model.decl.get(c, ()) and c not in hide]
        if hide:
            skipped.append(('HIDE', key, [new, ','.join(sorted(hide)[:4])], f))
            continue
        loc = []
        for owner, unq, us in model.bodies:
            if owner in sub and new in us and not any(new in model.decl.get(x, ()) for x in model.chain(owner)):
                loc.append(owner)
        if loc:
            skipped.append(('LOCAL', key, [new, ','.join(sorted(set(loc))[:4])], f))
            continue
        decided[key] = f
    # MERGE: two families visible in one class with the same new name
    bycls = collections.defaultdict(list)
    for key, f in decided.items():
        for c in f['subtree']:
            bycls[(c, f['new'])].append(key)
    bad = set()
    for (c, n), ks in bycls.items():
        if len(set(ks)) > 1:
            bad.update(ks)
    for k in sorted(bad):
        skipped.append(('MERGE', k, [decided[k]['new']], decided[k]))
        del decided[k]
    multiroot += [(c, tok, ["SIGDIFF:" + r]) for c, tok, r in sigskip]
    return decided, skipped, multiroot, model


def apply(texts, decided, model):
    # token -> list of families; member access of a token unique to one family is renamed everywhere
    tokfams = collections.defaultdict(list)
    for c, ds in model.decl.items():
        for tok in ds:
            if TOKEN.match(tok):
                tokfams[tok].append(c)
    changed = {}
    nrep = collections.Counter()
    for p, raw in texts.items():
        bl = rs.blank(raw)
        spans = class_spans(bl)
        edits = {}          # position -> (old, new, kind)
        for key, f in decided.items():
            tok, new, sub, mem = f['tok'], f['new'], f['subtree'], set(f['members'])
            sole = all(c in sub for c in tokfams[tok])
            for m in re.finditer(r'\b%s\b' % re.escape(tok), bl):
                i = m.start()
                pre = bl[max(0, i - 80):i]
                q = re.search(r'([A-Za-z_]\w*)\s*::\s*$', pre)
                acc = re.search(r'(->|\.)\s*$', pre)
                if q:
                    if q.group(1) in sub:
                        edits[i] = (tok, new, 'qual')
                    continue
                if acc:
                    if sole or re.search(r'\bthis\s*->\s*$', pre) and _owner(bl, spans, i) in sub:
                        edits[i] = (tok, new, 'access')
                    continue
                own = _owner(bl, spans, i)
                if own in sub:
                    e = enclosing(spans, i)
                    kind = 'decl' if e and e[2] in mem and _at_class_scope(bl, e, i) else 'use'
                    edits[i] = (tok, new, kind)
        # decorated names in comments: ??tok@Class@@
        for key, f in decided.items():
            for m in re.finditer(r'\?\?%s@([A-Za-z_]\w*)@@' % re.escape(f['tok']), raw):
                if m.group(1) in f['subtree']:
                    edits[m.start() + 2] = (f['tok'], f['new'], 'decor')
        if not edits:
            continue
        out, pos = [], 0
        for i in sorted(edits):
            old, new, kind = edits[i]
            out.append(raw[pos:i])
            out.append(new)
            pos = i + len(old)
            nrep[kind] += 1
            if kind == 'decl':
                le = raw.find('\n', pos)
                le = len(raw) if le < 0 else le
                line = raw[pos:le]
                if '\r' in line:
                    le -= 1
                    line = raw[pos:le]
                ci = rs.blank(line).rstrip()
                cpos = line.find('//', len(ci)) if '//' in line[len(ci):] else -1
                if cpos >= 0:
                    out.append(line[:cpos] + '// ' + old + ': ' + line[cpos + 2:].lstrip())
                else:
                    out.append(line.rstrip() + ' // ' + old)
                pos = le
        out.append(raw[pos:])
        changed[p] = ''.join(out)
    return changed, nrep


def _at_class_scope(bl, e, i):
    depth = 0
    for ch in bl[e[0]:i]:
        if ch == '{':
            depth += 1
        elif ch == '}':
            depth -= 1
    return depth == 0


def _owner(bl, spans, i):
    """class whose member function (or class body) contains position i, else None"""
    e = enclosing(spans, i)
    if e:
        return e[2]
    # out-of-line body: find the head of the enclosing top-level brace block
    depth, j = 0, i
    while j > 0:
        j -= 1
        ch = bl[j]
        if ch == '}':
            depth += 1
        elif ch == '{':
            if depth == 0:
                break
            depth -= 1
    if j <= 0:
        # i itself may be in a definition head `X::tok(` (handled as qual) or a free declaration
        return None
    k = j
    while True:
        k2 = bl.rfind('{', 0, k)
        # walk up to the outermost block
        dd, jj = 0, j
        up = None
        while jj > 0:
            jj -= 1
            c = bl[jj]
            if c == '}':
                dd += 1
            elif c == '{':
                if dd == 0:
                    up = jj
                    break
                dd -= 1
        if up is None:
            break
        j = up
        k = j
        if k2 < 0:
            break
    head = bl[max(0, bl.rfind(';', 0, j), bl.rfind('}', 0, j)) + 1:j]
    m = re.search(r'([A-Za-z_]\w*)\s*::\s*~?[A-Za-z_]\w*\s*\([^{]*$', head, re.S)
    return m.group(1) if m else None


def fixerr(log, mapfile, src):
    fam = collections.defaultdict(list)     # tok -> [(new, subtree set)]
    for ln in open(mapfile):
        root, tok, new, sub = ln.rstrip('\n').split('\t')
        fam[tok].append((new, set(sub.split(','))))
    hits = collections.defaultdict(list)
    for ln in open(log, encoding='latin-1'):
        m = re.search(r'([^\s(]+\.(?:cpp|h))\((\d+)\)\s*:\s*error C2039:\s*\'(\w+)\'\s*:\s*is not a member of \'(\w+)\'', ln)
        if not m:
            continue
        f, line, tok, cls = m.group(1), int(m.group(2)), m.group(3), m.group(4)
        for new, sub in fam.get(tok, ()):
            if cls in sub:
                hits[os.path.basename(f)].append((line, tok, new))
    n = 0
    for d, _, fs in os.walk(src):
        for f in fs:
            if f not in hits:
                continue
            p = os.path.join(d, f)
            lines = open(p, encoding='latin-1', newline='').read().split('\n')
            for line, tok, new in sorted(set(hits[f])):
                s = lines[line - 1]
                s2 = re.sub(r'(->|\.)(\s*)%s\b' % re.escape(tok), r'\1\2' + new, s, count=1)
                if s2 != s:
                    lines[line - 1] = s2
                    n += 1
                    print('FIX %s:%d %s -> %s' % (f, line, tok, new))
            open(p, 'w', encoding='latin-1', newline='').write('\n'.join(lines))
    print('fixerr: %d lines' % n)


def main(argv):
    if argv and argv[0] == 'fixerr':
        src = argv[argv.index('--src') + 1] if '--src' in argv else os.path.join(ROOT, 'src')
        return fixerr(argv[1], argv[2], src)
    mode = argv[0] if argv else 'plan'
    tier = argv[argv.index('--tier') + 1] if '--tier' in argv else 'A'
    src = argv[argv.index('--src') + 1] if '--src' in argv else os.path.join(ROOT, 'src')
    only = set(argv[argv.index('--only') + 1].split(',')) if '--only' in argv else None
    texts = read_tree(src)
    decided, skipped, multiroot, model = plan(texts, tier, only)
    v = '-v' in argv
    for key, f in sorted(decided.items()):
        print('RENAME %-28s %-12s -> %-28s members=%d props=%d%s' % (key[0], key[1], f['new'], len(f['members']),
              len(f['props']), '' if not f['ignored'] else ' ignored=%d' % len(f['ignored'])))
        if v:
            for kind, r in f['ignored']:
                print('   ignored %s %s 0x%x %s %s %s' % (kind, r[0], r[1], r[2], r[3], r[4]))
    for why, key, info, f in skipped:
        print('SKIP %-6s %-28s %-12s %s' % (why, key[0], key[1], ' '.join(info)))
        if v and why == 'SPLIT':
            for r in f['props']:
                print('   prop %s 0x%x %s %s %s' % (r[0], r[1], r[2], r[3], r[4]))
    for c, tok, roots in multiroot:
        print('SKIP MULTIROOT %s %s %s' % (c, tok, roots))
    print('families renamed %d (tokens %d), skipped %s' % (
        len(decided), sum(len(f['members']) for f in decided.values()),
        dict(collections.Counter(s[0] for s in skipped))))
    if mode == 'apply':
        changed, nrep = apply(texts, decided, model)
        for p, t in changed.items():
            open(p, 'w', encoding='latin-1', newline='').write(t)
        print('apply: %d files, %s' % (len(changed), dict(nrep)))
        if '--map-out' in argv:
            with open(argv[argv.index('--map-out') + 1], 'a') as fo:
                for key, f in sorted(decided.items()):
                    fo.write('%s\t%s\t%s\t%s\n' % (key[0], key[1], f['new'], ','.join(sorted(f['subtree']))))


if __name__ == '__main__':
    main(sys.argv[1:])
