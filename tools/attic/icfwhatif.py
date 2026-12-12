#!/usr/bin/env python
"""What-if for the /OPT:ICF survivor (lay24): which fold groups change their kept copy when objects are added.

Uses the exact LINK 6.00 survivor model of tools/icfsurv.py (notes/layout_rules.md section 9): every code COMDAT of
the image, kept or discarded by /OPT:REF, is in one list sorted by (size, relocations) with an unstable quicksort,
so adding any function anywhere can move the survivor of unrelated groups. This tool measures that before a build.

usage (from the worktree root, after a build and `source tools/env.sh`):
  icfwhatif.py base                       relink the build with /VERBOSE once; saves <build>/icfsurv/base.pkl
  icfwhatif.py predict OBJ@AFTER ...      offline (no link, ~0.1 s): insert each OBJ after the command-line object
                                          AFTER (basename, '^' = first, '$' = last) and list the fold groups whose
                                          survivor changes against the base. New functions join a base group when
                                          (size, relocations, checksum) equal a member's.
  icfwhatif.py scan OBJ [OBJ2 ...]        offline: every insertion position for OBJ (then OBJ2 ... right after it);
                                          prints the positions with no survivor change
  icfwhatif.py check OBJ@AFTER ...        relink for real with the objects inserted; actual survivor changes vs base
                                          and whether the model predicted that link exactly
  icfwhatif.py nogy OBJ ...              offline: the named command-line objects (basenames) compiled without /Gy
                                          (their extern / static functions leave the COMDAT list); survivor moves
                                          and RIGHT / WRONG counts.  `nogy --scan [OBJ ...]`: each object on its own
  icfwhatif.py units                      per fold group: is our survivor inside the ORIGINAL's unit (the original
                                          address range of the object's other paired functions)? RIGHT / WRONG /
                                          UNPAIRED. `predict` also classifies each move (RIGHT->WRONG ...)
OBJ paths are relative to the build directory or absolute. New COMDAT import thunks (DX8 libs, oleaut32) are
modelled: inside a library's search pass members are pulled in first-reference order (measured, lay24). Other new
library-member pulls (CRT members) are only seen by `check`.

Checked (lay24, notes/workers/lay24.md): the six lay23 variants (6 to 20 discarded COMDATs + up to 1 new dsound
thunk, 5 to 61 survivor moves each): `check` 0 of 95 groups wrong in every relink, offline `predict` equal to
the linker in all six.
What a survivor move costs (measured on 3 scored variants, reccmp 100% list):
  - groups in third_party/strmbase/library_folds.txt (foldpins/foldsyms pins, >= 5 members) re-pair by PDB name
    after any move: no cost for the group itself;
  - a small group paired by a plain `// FUNCTION:` on one member loses that row (and its vtable slots) when the
    survivor becomes a member whose name is not annotated at that address (A: ThunderBall 0x48e510, app 0x49a730);
  - a survivor that enters or leaves a unit moves that unit's other code: an unannotated neighbour can unpair
    (E: bonusmars' pi initialiser $CRT_CPP_Initializer(1413) when cCarCrazeBonusGame::VTable0x60's copy moved in);
  - the kept-apart twin 0x4ab600 / 0x4f2590 swaps whenever display.cpp's copy stops being first (A, F)."""
import os
import pickle
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import icfsurv as I  # noqa: E402

ROOT = I.ROOT


def bdir():
    return os.path.abspath(os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build')))


def norm(p):
    return os.path.normcase(os.path.normpath(os.path.join(bdir(), p)))


def survivors(rows):
    """rows of analyze -> {frozenset(member symbols): survivor (sym, tag)} from the linker's actual order"""
    return {frozenset(k[0] for k in act): act[0] for gi, pred, act, sc in rows}


def fixthunks(items, thunks):
    return [((it[0][0], it[0][1].split('#')[0]) + it[0][2:],) + it[1:] if it[0][1] in thunks else it
            for it in items]


def undefs(path):
    """external symbols an object references but does not define"""
    r = I.subprocess.run(['dumpbin', '/symbols', path], capture_output=True, text=True, env=I.ENV, errors='replace')
    return [m.group(1) for m in I.re.finditer(r'UNDEF\s+\S+(?:\s+\(\))?\s+External\s+\|\s+(\S+)', r.stdout)]


_VB = {}


def base_refs(bd):
    """base /VERBOSE: lib search paths, and 'Found' symbol -> objects named in its 'Referenced in' lines"""
    if not _VB:
        libs, refs, cur = {}, {}, None
        for line in open(os.path.join(bd, 'icfsurv', 'verbose.txt'), errors='replace'):
            m = I.re.match(r'\s+Searching (.+\.lib):', line)
            if m:
                libs.setdefault(os.path.basename(m.group(1).replace('\\', '/')).lower(), m.group(1))
            m = I.re.match(r'\s+Found (\S+)', line)
            if m:
                cur = m.group(1)
                refs.setdefault(cur, [])
            m = I.re.match(r'\s+Referenced in (\S+)', line)
            if m and cur:
                refs[cur].append(m.group(1).lower())
        _VB['libs'], _VB['refs'] = libs, refs
    return _VB['libs'], _VB['refs']


def add_thunks(B, order, ncmd, thunks, path):
    """Import thunks that are COMDATs (DX8 libs, oleaut32): a function an inserted object newly imports adds a
    (6, 1) item. Position (measured, lay24): inside the library's pass, members are pulled in FIRST-REFERENCE order
    of the unresolved symbols, so the new thunk goes before the first base thunk of that library whose earliest
    referencing object comes later in the link line."""
    libs, refs = base_refs(bdir())
    have = {v[0] for v in thunks.values()}
    cmdpos = {t: k for k, (_, t) in enumerate(order[:ncmd])}
    me = cmdpos[os.path.basename(path).lower()]
    for sym in undefs(path):
        if sym in have:
            continue
        for lname, lpath in libs.items():
            t = I.comdat_thunks(lpath).get(sym)
            if not t:
                continue
            same = [(k, tt) for k, (pp, tt) in enumerate(order) if pp is None and tt.startswith(lname + '(')]
            if not same:
                break      # library not pulled from in the base: position unknown, use `check`
            pos = same[-1][0] + 1
            for k, tt in same:
                first = min([cmdpos.get(o, 10 ** 6) for o in refs.get(thunks[tt][0], [])] or [10 ** 6])
                if first > me:
                    pos = k
                    break
            tag = same[0][1].split('#')[0] + '#new%d' % len(thunks)
            thunks[tag] = (sym, t[0], t[1])
            order.insert(pos, (None, tag))
            have.add(sym)
            break
    return order


def offline(B, inserts):
    """B: base analyze dict; inserts: [(path, after_tag)] -> {frozenset(base members): predicted survivor}"""
    order = list(B['order'])
    cd = dict(B['cd'])
    new = I.comdats_of([norm(p) for p, _ in inserts], bdir())
    cd.update(new)
    ncmd = len(B['objpaths'])
    for p, after in inserts:
        tag = os.path.basename(p).lower()
        if after == '^':
            pos = 0
        elif after == '$':
            pos = ncmd
        else:
            pos = [t for _, t in order[:ncmd]].index(after.lower()) + 1
        order.insert(pos, (norm(p), tag))
        ncmd += 1
    thunks = dict(B['thunks'])
    for p, _ in inserts:
        order = add_thunks(B, order, ncmd, thunks, norm(p))
    items = fixthunks(I.population([(t, cd.get(p, []) if p else []) for p, t in order], thunks), thunks)
    # identity classes: base groups; a new item joins when (size, nrel, checksum) equals a member's
    cks = {}
    for p, t in order:
        for sym, sec, size, sel, sn, ext, nrel, ck in cd.get(p, []) if p else []:
            cks.setdefault((sym, t), (size, nrel, ck))
    ident = {}
    sig = {}
    for gi, pred, act, sc in B['rows']:
        g = frozenset(k[0] for k in act)
        for k in act:
            ident[k] = g
            if k in cks:
                sig[cks[k]] = g
    newtags = {os.path.basename(p).lower() for p, _ in inserts}
    for it in items:
        if it[0][1] in newtags and it[0][:2] in cks and cks[it[0][:2]] in sig:
            ident[it[0]] = sig[cks[it[0][:2]]]
    r = I.rank(items)
    by = {}
    for it in items:
        g = ident.get(it[0])
        if g is not None:
            by.setdefault(g, []).append(it[0])
    return {g: min(m, key=lambda x: r[x]) for g, m in by.items() if len(m) > 1}, items


def offline_nogy(B, tags):
    """What-if: the objects `tags` (basenames) compiled WITHOUT /Gy. Their out-of-line extern and static functions
    then sit in one plain .text: they leave the linker's COMDAT list and can neither fold nor be a survivor; their
    pick-any COMDATs (inline functions, compiler helpers) stay. -> ({group: survivor}, items, [(group, lost member)])"""
    tags = {t.lower() for t in tags}
    cd = dict(B['cd'])
    gone = set()
    for p, t in B['order']:
        if t in tags and p in cd:
            keep = []
            for rec in cd[p]:
                sym, sec, size, sel, sn, ext, nrel, ck = rec
                if sec.startswith('.text') and sel in (1, 5) and not sym.startswith('_$E'):
                    gone.add((sym, t))
                    continue
                keep.append(rec)
            cd[p] = keep
    thunks = dict(B['thunks'])
    items = fixthunks(I.population([(t, cd.get(p, []) if p else []) for p, t in B['order']], thunks), thunks)
    ident = {}
    lost = []
    for gi, pred, act, sc in B['rows']:
        g = frozenset(k[0] for k in act)
        for k in act:
            if k[:2] in gone:
                lost.append((g, k))
            else:
                ident[k] = g
    r = I.rank(items)
    by = {}
    for it in items:
        g = ident.get(it[0])
        if g is not None:
            by.setdefault(g, []).append(it[0])
    return {g: min(m, key=lambda x: r[x]) for g, m in by.items() if len(m) > 1}, items, lost


def score(B, base, pred):
    """-> (RIGHT, WRONG) of the survivors `pred` by the original's unit (unit_table of the base link)"""
    t = {x[0]: x for x in unit_table(B, base)}
    right = wrong = 0
    for g, sv in pred.items():
        b = t.get(g)
        if not b or b[2] is None or sv is None:
            continue
        lo, hi = RNG.get(sv[1], (None, None))
        if lo is not None and lo <= b[2] <= hi:
            right += 1
        else:
            wrong += 1
    return right, wrong


def diff(base, other):
    out = []
    for g, s in base.items():
        o = other.get(g)
        if o != s:
            out.append((g, s, o))
    return out


def show(changes):
    for g, s, o in changes:
        names = sorted(g)[:3]
        print('  CHANGED %-60s %s -> %s' % (' '.join(names)[:60], s[1] if s else None, o[1] if o else None))


RNG = {}


def unit_table(B, surv):
    """For each fold group: is OUR survivor in the object whose source annotates the original's (folded) address?
    The original keeps one copy at one address; the file that annotates that address is the original's survivor
    unit. A survivor in another object moves code between units (and unpairs neighbours / vtable slots)."""
    import json
    bd = bdir()
    addr = {}
    for line in open(os.path.join(bd, 'LEGORacers2.map'), errors='replace'):
        m = I.re.match(r'\s*0001:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8}) f\s+(?:i\s+)?(\S+)', line)
        if m:
            addr[(m.group(1), m.group(3).lower())] = int(m.group(2), 16)
            addr.setdefault((m.group(1), None), int(m.group(2), 16))
    rows = json.load(open(os.path.join(bd, 'reccmp.json')))['data']
    byrec = {}
    for r in rows:
        if r.get('recomp'):
            byrec.setdefault(int(r['recomp'], 16), []).append(r)
    # each object's range in the ORIGINAL: min..max original address of the paired functions our map puts in it
    objof = {}
    for (sym, obj), ad in addr.items():
        if obj:
            objof.setdefault(ad, set()).add(obj)
    folded = set()
    for g, sv in surv.items():
        x = addr.get(sv) or addr.get((sv[0], None))
        if x:
            folded.add(x)
    rng = {}
    for ad, rs in byrec.items():
        if ad in folded or len(objof.get(ad, ())) != 1:
            continue
        o = next(iter(objof[ad]))
        for r in rs:
            if r.get('type') == 1:
                v = int(r['address'], 16)
                lo, hi = rng.get(o, (v, v))
                rng[o] = (min(lo, v), max(hi, v))
    out = []
    for g, sv in surv.items():
        a = addr.get(sv) or addr.get((sv[0], None))
        rr = [r for r in byrec.get(a, []) if r.get('type') == 1] if a else []
        if not rr:
            out.append((g, sv, None, None, 'UNPAIRED'))
            continue
        o = int(rr[0]['address'], 16)
        home = [ob for ob, (lo, hi) in rng.items() if lo <= o <= hi]
        lo, hi = rng.get(sv[1], (None, None))
        v = 'RIGHT' if lo is not None and lo <= o <= hi else 'WRONG'
        out.append((g, sv, o, ','.join(home) or '-', v))
    RNG.clear()
    RNG.update(rng)
    return out


def impact(B, base, ch):
    """classify survivor moves by the original's unit: RIGHT->WRONG costs functions (measured), WRONG->RIGHT may gain"""
    t = {x[0]: x for x in unit_table(B, base)}
    from collections import Counter
    c = Counter()
    for g, s, o in ch:
        b = t.get(g)
        if not b or b[2] is None or o is None:
            k = 'unpaired'
        else:
            lo, hi = RNG.get(o[1], (None, None))
            now = 'RIGHT' if lo is not None and lo <= b[2] <= hi else 'WRONG'
            k = '%s->%s' % (b[4], now)
        c[k] += 1
        if k in ('RIGHT->WRONG', 'WRONG->RIGHT'):
            print('  %s orig %s %s -> %s  %s' % (k, hex(b[2]), s[1], o[1], ' '.join(sorted(g))[:80]))
    print('  impact: ' + ', '.join('%s %d' % kv for kv in sorted(c.items())))


def parse_ins(args):
    out = []
    for a in args:
        p, _, after = a.rpartition('@')
        out.append((p, after))
    return out


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    cmd, args = sys.argv[1], sys.argv[2:]
    bd = bdir()
    pk = os.path.join(bd, 'icfsurv', 'base.pkl')
    if cmd == 'base':
        B = I.analyze(bd, os.path.join(bd, 'icfsurv'))
        pickle.dump(B, open(pk, 'wb'))
        s = survivors(B['rows'])
        pred, _ = offline(B, [])
        d = diff(s, pred)
        print('base: %d fold groups; model vs linker differs in %d' % (len(s), len(d)))
        show(d)
        return 0
    B = pickle.load(open(pk, 'rb'))
    base = survivors(B['rows'])
    if cmd in ('predict', 'scan'):
        base, _ = offline(B, [])     # compare model with model (2 unscorable Xiph static groups)
    if cmd == 'predict':
        pred, items = offline(B, parse_ins(args))
        ch = diff(base, pred)
        print('predicted: %d of %d groups change survivor (population %d)' % (len(ch), len(base), len(items)))
        impact(B, base, ch)
    elif cmd == 'nogy':
        base, _ = offline(B, [])
        r0 = score(B, base, base)
        if args and args[0] == '--scan':
            cmdl = [t for _, t in B['order'][:len(B['objpaths'])]]
            only = [a.lower() for a in args[1:]]
            res = []
            for t in cmdl:
                if only and t not in only:
                    continue
                pred, items, lost = offline_nogy(B, [t])
                ch = diff(base, pred)
                r1 = score(B, base, pred)
                res.append((r1[0] - r0[0], r1[1] - r0[1], t, len(ch), len(lost)))
            print('base RIGHT %d WRONG %d; per object without /Gy: dRIGHT dWRONG moved lostmembers' % r0)
            for dr, dw, t, n, nl in sorted(res, key=lambda x: (-x[0], x[1])):
                print('%+3d %+3d  %-34s moved %3d  members leaving fold groups %d' % (dr, dw, t, n, nl))
        else:
            pred, items, lost = offline_nogy(B, args)
            ch = diff(base, pred)
            r1 = score(B, base, pred)
            print('without /Gy %s: %d of %d groups change survivor (population %d); RIGHT %d -> %d, WRONG %d -> %d'
                  % (' '.join(args), len(ch), len(base), len(items), r0[0], r1[0], r0[1], r1[1]))
            for g, k in lost:
                print('  no longer folded: %s (%s) of group %s' % (k[0], k[1], ' '.join(sorted(g))[:70]))
            impact(B, base, ch)
    elif cmd == 'units':
        t = unit_table(B, base)
        for g, s, o, want, v in sorted(t, key=lambda x: x[4]):
            members = {k for k in g}
            print('%-8s %-24s orig %-9s want %-26s %s' % (v, s[1], hex(o) if o else '-', want or '-',
                                                         ' '.join(sorted(members))[:70]))
        from collections import Counter
        print(Counter(x[4] for x in t))
    elif cmd == 'scan':
        first, rest = args[0], args[1:]
        cmdl = [t for _, t in B['order'][:len(B['objpaths'])]]
        good = []
        for k, after in enumerate(['^'] + cmdl):
            ins = [(first, after)]
            prev = os.path.basename(first).lower()
            for p in rest:
                ins.append((p, prev))
                prev = os.path.basename(p).lower()
            pred, _ = offline(B, ins)
            n = len(diff(base, pred))
            if n == 0:
                good.append(after)
            print('%3d after %-40s %d' % (k, after, n))
        print('zero-change positions: %s' % (' '.join(good) or 'none'))
    elif cmd == 'check':
        ins = parse_ins(args)
        rsp = [o for o in open(os.path.join(bd, 'CMakeFiles', 'lr2.dir', 'objects1.rsp')).read().split()]
        for p, after in ins:
            if after == '^':
                pos = 0
            elif after == '$':
                pos = len(rsp)
            else:
                pos = [os.path.basename(o).lower() for o in rsp].index(after.lower()) + 1
            rsp.insert(pos, p.replace('\\', '/'))
        V = I.analyze(bd, os.path.join(bd, 'icfsurv', 'check'), rsp)
        act = survivors(V['rows'])
        # restrict variant groups to base members so the keys line up
        allb = set().union(*base.keys())
        actb = {frozenset(x for x in g if x in allb): s for g, s in act.items()}
        ch = diff(base, actb)
        pred, _ = offline(B, ins)
        print('actual: %d of %d groups change survivor' % (len(ch), len(base)))
        show(ch)
        pm = diff(pred, actb)
        mis = [x for x in V['rows'] if x[3] and x[1] != x[2]]
        print('model (full repredict of the new link): %d of %d groups wrong; offline predict vs actual: %d differ'
              % (len(mis), sum(1 for x in V['rows'] if x[3]), len(pm)))
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
