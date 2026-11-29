#!/usr/bin/env python3
"""Re-compute vs reuse scanner (fx10): pointer-based memory READS the original performs more often than ours
(the original evaluates a value again where c2 reuses ours), or the reverse.

Why it matters (fx10 rules CSE-1 .. CSE-4, notes/state_of_the_art.md "Re-compute vs reuse"):
  c2 reuses an expression across statements and blocks when the two trees are IDENTICAL and nothing between them can
  write the memory they read. It evaluates again when
    * a store to a global, a store through ANY pointer (any type), a store to an address-taken local whose address
      reaches an out-of-line call / a global (also from dead code), or any call sits between the two evaluations
      (a store to a plain local, or through the same base at another offset, does not end it);
    * the second evaluation reaches the same object through ANOTHER spelling of the pointer (the defining expression
      written again, an index copy: `best = i; .. State(best)->..`): c2 folds the pointer chain into the first
      one's register but does not look at the expression above it a second time.
  So RECOMP-ORIG rows want the second read spelled through the other path (or the store / call order of the
  original); REUSE-ORIG rows want ONE named value (or both reads through one spelling).

For every function below 100 in build/reccmp.json: multiset of memory reads `op .., [reg + K]` (base register
normalised, esp / absolute operands skipped), original against ours.
  RECOMP-ORIG  the original reads [r + K] more often than ours, and ours reads it at least once
  REUSE-ORIG   ours reads it more often than the original, and the original reads it at least once
Rows where the two instruction counts differ by more than --slack (default 12) are skipped: they are shape
differences, not reuse. x87: the original's `fcomp` against our `fcom` + later `fstp` is the float form (column X).

  python tools/recompute.py [--all] [--top N] [--fn 0xADDR] [--slack N] [--reverse]

Needs a current build (tools/cmp.sh). CLAIM as in tools/constreg.py.
"""
import argparse
import collections
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import firstdiff as fd  # noqa: E402
import constreg  # noqa: E402

REG = re.compile(r'\be(?:[abcd]x|[sd]i|bp)\b')
STORE_X87 = ('fst', 'fstp', 'fist', 'fistp', 'fnstsw', 'fnstcw', 'fstcw')
NOREAD = ('lea', 'pop', 'set')


def reads(inss):
    c = collections.Counter()
    x = collections.Counter()
    for ins in inss:
        mn = ins.mn
        if mn in ('fcom', 'fcomp', 'fcompp'):
            x[mn] += 1
        if mn.startswith(NOREAD) or mn in STORE_X87:
            continue
        o = constreg.ops_split(ins.ops)
        for i, op in enumerate(o):
            if '[' not in op or 'esp' in op:
                continue
            if i == 0 and len(o) == 2 and mn in ('mov', 'movsx', 'movzx'):
                continue                      # plain store
            if not REG.search(op):
                continue                      # absolute operand: addresses differ between the two images
            key = REG.sub('r', op[op.index('['):])
            if key == '[r]':
                continue
            c[key] += 1
    return c, x


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--fn', help='one function address')
    ap.add_argument('--top', type=int, default=60)
    ap.add_argument('--slack', type=int, default=12)
    ap.add_argument('--all', action='store_true', help='include claimed functions')
    ap.add_argument('--reverse', action='store_true', help='rank REUSE-ORIG rows')
    a = ap.parse_args()

    rj = json.load(open(os.path.join(fd.BUILD, 'reccmp.json')))['data']
    po, do = fd.load_pe(fd.ORIG_EXE)
    pr, dr = fd.load_pe(os.path.join(fd.BUILD, 'LEGORacers2.exe'))
    cl = constreg.claimed()
    want = int(a.fn, 16) if a.fn else None
    rows = []
    for e in rj:
        if not e.get('recomp') or e.get('matching', 1) >= 1:
            continue
        addr = int(e['address'], 16)
        if want is not None and addr != want:
            continue
        size = fd.load_sizes(addr)
        if not size:
            continue
        rec = int(e['recomp'], 16)
        try:
            lo = fd.disasm_func(po, do, addr, addr + size)
            lr = fd.disasm_func(pr, dr, rec, fd.our_end(rec))
        except Exception as ex:  # noqa
            if want:
                print('disasm failed', ex)
            continue
        co, xo = reads(lo)
        cr, xr = reads(lr)
        more = [(k, n) for k, n in (co - cr).items() if cr[k] >= 1]
        less = [(k, n) for k, n in (cr - co).items() if co[k] >= 1]
        xf = ''
        if xo['fcomp'] > xr['fcomp'] and xr['fcom'] > xo['fcom']:
            xf = 'X'
        elif xr['fcomp'] > xo['fcomp'] and xo['fcom'] > xr['fcom']:
            xf = 'x'
        if want is not None:
            print('%s %s score %.2f size %d insns %d / %d' % (e['address'], e['name'], 100 * e['matching'], size,
                                                              len(lo), len(lr)))
            print('  RECOMP-ORIG', more, ' REUSE-ORIG', less, ' x87', dict(xo), dict(xr))
        if abs(len(lo) - len(lr)) > a.slack and want is None:
            continue
        kind, hits = ('REUSE-ORIG', less) if a.reverse else ('RECOMP-ORIG', more)
        other = more if a.reverse else less
        if not hits and not (xf == ('x' if a.reverse else 'X')):
            continue
        # a pure trade (as many extra reads one way as the other) is register / addressing noise
        net = sum(n for _, n in hits) - sum(n for _, n in other)
        if net <= 0 and not xf:
            continue
        c = addr in cl
        if c and not a.all and want is None:
            continue
        rows.append(((1 - e['matching']) * size, addr, e['name'], 100 * e['matching'], size, net, xf,
                     ' '.join('%s x%d' % (k.replace(' ', ''), n) for k, n in sorted(hits, key=lambda h: -h[1])), c))
    rows.sort(key=lambda r: -r[0])
    print('%s rows (net = extra reads on that side minus extra reads on the other)' % ('REUSE-ORIG' if a.reverse else 'RECOMP-ORIG'))
    print('%-9s %6s %5s %5s %3s %1s %-5s %-44s %s' % ('addr', 'score', 'size', 'dbyt', 'net', 'X', 'CLAIM', 'reads', 'name'))
    for db, addr, name, sc, size, net, xf, sites, c in rows[:a.top or None]:
        print('0x%06x %6.2f %5d %5d %3d %1s %-5s %-44s %s' % (addr, sc, size, db, net, xf, 'C' if c else '', sites[:44], name[:40]))
    print('%d hits' % len(rows))


if __name__ == '__main__':
    main()
