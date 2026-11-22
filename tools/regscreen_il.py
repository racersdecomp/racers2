#!/usr/bin/env python
"""regscreen_il.py - inverse search on the back end's INPUT: is there ANY edit of one function's IL, of a kind a
source change could produce, that makes c2 emit the original's bytes? (cx20; builds on tools/c2replay.py)

  python tools/regscreen_il.py UNIT.cpp:0xADDR [...] [--out F.tsv] [--jobs N] [--pairs] [--max N] [--kinds a,b] [--set-root DIR]

For each function: the unit is captured once (c2replay capture), the function's postfix IL is decoded, and every
edit below is applied ONE AT A TIME (`--pairs`: also every pair of commute edits when there are <= 14 sites), c2 is run
alone on the edited files, and the function is scored against the original with the build's scorer.
Edit kinds (all keep the byte length of the function's IL, so no offset is touched):
  commute   the two operand subtrees of one commutative node change places (add, mul, and, xor, or, and opcode 0x27
            which is the address add of pointer + offset)
  reassoc   (A op B) op C <-> A op (B op C) for one pair of equal commutative nodes (the inner operator token moves)
  ptrint    the type byte of one node flips between 4-byte integer (65) and pointer (67)   [type of a temporary]
  swapstmt  two neighbouring assignment statements change places (c2replay mutate swapstmt)   [definition order]
  movestmt  one plain assignment moved past up to --dist straight-line statements of its block (cx21)
  movexblk  the same move across up to --cross control statements (label, jump, block): into / out of an if or
            loop body, before / after a loop head; mostly illegal, kept because a 100 validates itself (cx21)
  cmpswap   the operands of the node feeding a conditional jump exchanged (cx21; legal for == and != only)
  null      control: the files rewritten with no edit must give the reference object's function
The HIT / GAIN lines of movestmt / movexblk name the unit's source lines as the front end numbered them.
A subtree is found with an arity table for the opcodes whose shape is known (leaf: sym symaddr const; unary: load
cast neg not 0x5a 0x2c; binary: the arithmetic set and 0x27); a node whose operands contain any other opcode is
skipped and counted under `skipped`. An edit may be illegal (c2 does not check): only a 100 against the original
says anything, exactly as for c2replay force.
One TSV row per run: unit fn kind site rc changed score desc. Summary per function on stdout.
"""
import argparse
import itertools
import os
import shutil
import sys
import threading
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
import c2replay as C  # noqa: E402
import c2replay_il as IL  # noqa: E402
import c2replay_mut as M  # noqa: E402

LEAF = {0x26, 0x28, 0x33}
UNARY = {0x30, 0x39, 0x08, 0x0e, 0x5a, 0x2c}
BINARY = {0x02, 0x03, 0x04, 0x05, 0x06, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x27}
COMM = {0x02, 0x04, 0x09, 0x0a, 0x0b, 0x27}


def sub_start(toks, i):
    """index of the first token of the subtree whose root is toks[i], or None"""
    op = toks[i].op
    if op in LEAF:
        return i
    if op in UNARY:
        return sub_start(toks, i - 1) if i > 0 else None
    if op in BINARY:
        r = sub_start(toks, i - 1) if i > 0 else None
        if r is None or r == 0:
            return None
        return sub_start(toks, r - 1)
    return None


def edits(toks, ex):
    """-> ([(kind, site, description, new ex bytes)], skipped nodes)"""
    out = []
    skipped = 0
    nm = lambda t: IL.OPN.get(t.op, 'op_%02x' % t.op)   # noqa: E731
    k = 0
    for i, t in enumerate(toks):
        if t.op not in COMM:
            continue
        rs = sub_start(toks, i - 1)
        ls = sub_start(toks, rs - 1) if rs else None
        if rs is None or ls is None:
            skipped += 1
            continue
        a0, a1, b0, b1 = toks[ls].off, toks[rs].off, toks[rs].off, toks[i].off
        if ex[a0:a1] != ex[b0:b1]:
            out.append(('commute', k, 'token %d %s: operands [%d..%d] and [%d..%d] swapped' % (i, nm(t), ls, rs - 1, rs, i - 1),
                        ex[:a0] + ex[b0:b1] + ex[a0:a1] + ex[b1:]))
            k += 1
    k = 0
    for i, t in enumerate(toks):
        if t.op not in COMM:
            continue
        rs = sub_start(toks, i - 1)
        if rs is None or rs == 0:
            continue
        # left child root = toks[rs-1]; (A B op) C op -> A B C op op
        l = toks[rs - 1]
        if l.op == t.op and ex[l.off:l.end] == ex[t.off:t.end]:
            new = ex[:l.off] + ex[l.end:t.off] + ex[l.off:l.end] + ex[t.off:]
            out.append(('reassoc', k, 'token %d %s: left-nested -> right-nested' % (i, nm(t)), new))
            k += 1
        r = toks[i - 1]
        if r.op == t.op and ex[r.off:r.end] == ex[t.off:t.end]:
            rr = sub_start(toks, i - 2)          # C start, inside the right child (B C op)
            if rr:
                # A B C op op -> A B op C op : move the inner op before C
                c0 = toks[rr].off
                new = ex[:c0] + ex[r.off:r.end] + ex[c0:r.off] + ex[r.end:]
                out.append(('reassoc', k, 'token %d %s: right-nested -> left-nested' % (i, nm(t)), new))
                k += 1
    k = 0
    for i, t in enumerate(toks):
        if t.op in (0x4f, 0x53, 0x54, 0x29, 0x3a):
            continue
        bs = [p for p in t.prims if p[0] == 'B']
        if len(bs) >= 2 and bs[1][2] in (65, 67) and bs[0][2] in (134, 166):
            o = bs[1][1]
            if ex[o] == bs[1][2]:
                new = ex[:o] + bytes([65 if bs[1][2] == 67 else 67]) + ex[o + 1:]
                out.append(('ptrint', k, 'token %d %s: type %d -> %d' % (i, nm(t), bs[1][2], ex[o] ^ 2), new))
                k += 1
    return out, skipped


CTRL = {0x29, 0x38, 0x3a, 0x3b, 0x53, 0x54, 0x4d}


def stmt_segments(toks):
    """statements of the postfix IL: a new one at every pragma (line) token; a label / block token stands alone"""
    segs, cur = [], []
    for t in toks:
        if t.op == 0x4f:
            if cur:
                segs.append(cur)
            cur = [t]
        elif t.op in (0x29, 0x53, 0x54):
            if cur:
                segs.append(cur)
            segs.append([t])
            cur = []
        else:
            cur.append(t)
    if cur:
        segs.append(cur)
    return segs


def seg_line(s):
    t = s[0]
    if t.op == 0x4f and getattr(t, 'sub', None) == 1:
        for kind, _, v in t.prims[1:]:
            if isinstance(v, int):
                return v
    return 0


def move_edits(toks, ex, labels, dist, cross):
    """every move of one plain assignment statement to another place: `movestmt` past up to `dist` straight-line
    statements (assignments, calls, expression statements), `movexblk` when the way crosses up to `cross` control
    statements (label, jump, conditional jump, block token): out of / into an if or loop body, past a loop head.
    Nothing checks that the move keeps the meaning: only a 100 against the original says anything."""
    segs = stmt_segments(toks)

    def marker(s):
        return len(s) == 1 and s[0].op == 0x4f

    def haskey(s):
        return any(p[2] in labels for t in s for p in t.keys())

    def simple(s):
        return (len(s) > 1 and s[-1].op == 0x4b and s[0].op == 0x4f and getattr(s[0], 'sub', None) == 1
                and not any(t.op in CTRL or t.op in (0x4c, 0x4e) for t in s) and not haskey(s))

    def control(s):
        return any(t.op in CTRL for t in s) or haskey(s) or s[0].op != 0x4f

    out = []
    n = 0
    cand = []
    for i, s in enumerate(segs):
        if not simple(s):
            continue
        a0, a1 = s[0].off, s[-1].end
        for step in (1, -1):
            d = x = 0
            j = i + step
            while 0 <= j < len(segs):
                t = segs[j]
                if marker(t):
                    j += step
                    continue
                if control(t):
                    x += 1
                    if x > cross:
                        break
                d += 1
                if d > dist:
                    break
                if step == 1:
                    j1 = t[-1].end
                    new = ex[:a0] + ex[a1:j1] + ex[a0:a1] + ex[j1:]
                else:
                    j0 = t[0].off
                    new = ex[:j0] + ex[a0:a1] + ex[j0:a0] + ex[a1:]
                kind = 'movexblk' if x else 'movestmt'
                cand.append((d + 3 * x, kind, 'line %d moved %s %d statement(s)%s to %s line %d' % (
                    seg_line(s), 'down' if step == 1 else 'up', d, (' across %d control' % x) if x else '',
                    'after' if step == 1 else 'before', seg_line(t)), new))
                j += step
    cand.sort(key=lambda c: c[0])
    for _, kind, desc, new in cand:
        out.append((kind, n, desc, {'ex': new}))
        n += 1
    return out


def cmp_edits(toks, ex):
    """the two operand subtrees of the node feeding a conditional jump change places (legal for == and != only)"""
    out = []
    k = 0
    for i, t in enumerate(toks):
        if i == 0 or t.op not in (0x38, 0x3b):
            continue
        c = toks[i - 1]
        if c.op in LEAF or c.op in UNARY or c.op in BINARY:
            continue
        rs = sub_start(toks, i - 2) if i >= 2 else None
        ls = sub_start(toks, rs - 1) if rs else None
        if rs is None or ls is None:
            continue
        a0, b0, b1 = toks[ls].off, toks[rs].off, c.off
        if ex[a0:b0] != ex[b0:b1]:
            out.append(('cmpswap', k, 'token %d op_%02x before a conditional jump: operands exchanged' % (i - 1, c.op),
                        {'ex': ex[:a0] + ex[b0:b1] + ex[a0:b0] + ex[b1:]}))
            k += 1
    return out


def search(spec, a, sc, outf, lock):
    unit, fn = spec.split(':')
    addr = int(fn, 16)
    d = os.path.join(a.set_root, os.path.basename(unit))
    if not os.path.exists(os.path.join(d, 'meta.json')):
        C.capture(unit, out=d, quiet=True)
    u = IL.Unit(d)
    f = u.find(fn)
    toks, syms = u.body(f)
    ex = u.data['ex']
    eds, skipped = edits(toks, ex)
    jobs = [('null', 0, 'no edit', {'ex': ex})] + [(k, s, ds, {'ex': b}) for k, s, ds, b in eds]
    com = [e for e in eds if e[0] == 'commute']
    if a.pairs and 2 <= len(com) <= 14:
        # two commutes at once: apply by token positions again on fresh bytes is not length-safe in general,
        # so pair only edits whose byte ranges are disjoint (checked by comparing the changed spans)
        def span(b):
            lo = next(i for i in range(len(ex)) if ex[i] != b[i])
            hi = next(i for i in range(len(ex) - 1, -1, -1) if ex[i] != b[i]) + 1
            return lo, hi
        sp = [span(e[3]) for e in com]
        for (i, x), (j, y) in itertools.combinations(list(enumerate(com)), 2):
            if sp[i][1] <= sp[j][0] or sp[j][1] <= sp[i][0]:
                lo, hi = sp[j]
                b = x[3][:lo] + y[3][lo:hi] + x[3][hi:]
                jobs.append(('commute2', i * 100 + j, x[2] + ' + ' + y[2], {'ex': b}))
    # swapstmt: two neighbouring simple assignment statements change places. A statement = the tokens from one
    # 0x4f/1 marker to the next; a simple one ends in an assign (0x4b), holds no block / jump / label token and no
    # label key. Marker-only segments between the two stay where they are. (c2replay_mut's swapstmt wants the two
    # statements byte-adjacent, which the marker in between prevents: 0 pairs on the positive control.)
    labels = set(r.f['key'] for r in syms if r.kind == 3)
    segs, cur = [], []
    for t in toks:
        if t.op == 0x4f:
            if cur:
                segs.append(cur)
            cur = [t]
        elif cur:
            cur.append(t)
    if cur:
        segs.append(cur)

    def simple(s):
        return (len(s) > 1 and s[-1].op == 0x4b and getattr(s[0], 'sub', None) == 1
                and not any(t.op in (0x53, 0x54, 0x4d, 0x4c, 0x4e) for t in s)
                and not any(p[2] in labels for t in s for p in t.keys()))
    at = 0
    i = 0
    while i < len(segs):
        if simple(segs[i]):
            j = i + 1
            while j < len(segs) and len(segs[j]) == 1:
                j += 1
            if j < len(segs) and simple(segs[j]):
                a0, a1, b0, b1 = segs[i][0].off, segs[i][-1].end, segs[j][0].off, segs[j][-1].end
                new = ex[:a0] + ex[b0:b1] + ex[a1:b0] + ex[a0:a1] + ex[b1:]
                jobs.append(('swapstmt', at, 'statements %d and %d (tokens at %d, %d) exchanged' % (i, j, a0, b0),
                             {'ex': new}))
                at += 1
        i += 1
    jobs += move_edits(toks, ex, labels, a.dist, a.cross)
    jobs += cmp_edits(toks, ex)
    if a.kinds:
        jobs = [j for j in jobs if j[0] in a.kinds.split(',') or j[0] == 'null']
    seen, uniq = set(), []
    for j in jobs:                      # the same edited bytes reached twice (i after j == j before i): run once
        h = hash(j[3]['ex'])
        if j[0] != 'null' and (h in seen or j[3]['ex'] == ex):
            continue
        seen.add(h)
        uniq.append(j)
    jobs = uniq
    if a.cap and len(jobs) > a.cap + 1:
        jobs = jobs[:a.cap + 1]
    if a.dry:
        c = {}
        for j in jobs:
            c[j[0]] = c.get(j[0], 0) + 1
        print('%s %s: %s' % (unit, fn, ' '.join('%s %d' % kv for kv in sorted(c.items()))))
        return
    if a.max:
        jobs = jobs[:a.max]
    name = f.f['name']
    from permuter import coff
    ref = M.fn_sig(coff.Obj(os.path.join(u.dir, 'ref.obj')), name)
    base = sc.score(addr, u.meta['unit'], os.path.join(u.dir, 'ref.obj'))
    res = []

    def one(j):
        kind, site, desc, files = j
        tag = 'il-%x-%s-%d' % (addr, kind, site)
        rc, obj, log, w = C.run(u.dir, files=files, tag=tag, objname='%s.obj' % tag, timeout=120)
        r = {'kind': kind, 'site': site, 'desc': desc, 'rc': rc, 'changed': None, 'score': None}
        if rc == 0 and obj:
            try:
                r['changed'] = M.fn_sig(coff.Obj(obj), name) != ref
                with lock:
                    r['score'] = sc.score(addr, u.meta['unit'], obj)
            except Exception as e:  # pylint: disable=broad-except
                r['desc'] += ' [score error %r]' % e
        shutil.rmtree(w, ignore_errors=True)
        if obj and os.path.exists(obj):
            try:
                os.remove(obj)
            except OSError:
                pass
        return r
    with ThreadPoolExecutor(a.jobs) as exr:
        for r in exr.map(one, jobs):
            res.append(r)
            outf.write('%s\t%s\t%s\t%d\t%s\t%s\t%s\t%s\n' % (
                unit, fn, r['kind'], r['site'], r['rc'], r['changed'], '' if r['score'] is None else '%.2f' % r['score'], r['desc']))
    outf.flush()
    ok = [r for r in res if r['score'] is not None]
    by = {}
    for r in res:
        b = by.setdefault(r['kind'], [0, 0, 0, 0, None])
        b[0] += 1
        b[1] += 1 if r['rc'] != 0 else 0
        b[2] += 1 if r['changed'] else 0
        if r['score'] is not None:
            b[3] += 1 if r['score'] >= 100.0 else 0
            b[4] = r['score'] if b[4] is None else max(b[4], r['score'])
    best = max(ok, key=lambda r: r['score']) if ok else None
    print('%s %s base %.2f: %d edits (%d nodes skipped: unknown operand shape); 100 in %d; best %s' % (
        unit, fn, base if base is not None else -1, len(res) - 1, skipped, sum(1 for r in ok if r['score'] >= 100.0),
        '%.2f %s %d (%s)' % (best['score'], best['kind'], best['site'], best['desc']) if best else '-'))
    for k, (n, fail, ch, hit, mx) in by.items():
        print('    %-9s tried %3d  c2 failed %3d  code changed %3d  at 100: %d  best %s' % (
            k, n, fail, ch, hit, '-' if mx is None else '%.2f' % mx))
    for r in ok:
        if r['score'] >= 100.0 and r['kind'] != 'null':
            print('    HIT %s %d: %s' % (r['kind'], r['site'], r['desc']))
        elif base is not None and r['score'] >= base + 1.0 and r['kind'] != 'null':
            print('    GAIN %.2f %s %d: %s' % (r['score'], r['kind'], r['site'], r['desc']))
    sys.stdout.flush()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('specs', nargs='+')
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'scratch-regscreen-il.tsv'))
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--pairs', action='store_true')
    ap.add_argument('--max', type=int, default=0)
    ap.add_argument('--kinds', default='', help='comma list of edit kinds to run (default all)')
    ap.add_argument('--dist', type=int, default=8, help='movestmt / movexblk: how many statements a move may pass')
    ap.add_argument('--cross', type=int, default=1, help='movexblk: how many control statements a move may cross')
    ap.add_argument('--cap', type=int, default=0, help='at most this many edits per function (nearest moves first)')
    ap.add_argument('--dry', action='store_true', help='print the number of edits per kind and stop')
    ap.add_argument('--set-root', default=os.path.join(ROOT, 'build', 'c2replay', 'regscreen-il'))
    a = ap.parse_args()
    os.makedirs(a.set_root, exist_ok=True)
    sc = C.Score()
    lock = threading.Lock()
    import slots
    with slots.hold(cpu=a.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        with open(a.out, 'a') as outf:
            for spec in a.specs:
                try:
                    search(spec, a, sc, outf, lock)
                except Exception as e:  # pylint: disable=broad-except
                    print('%s: FAILED %r' % (spec, e))
    return 0


if __name__ == '__main__':
    sys.exit(main())
