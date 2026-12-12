#!/usr/bin/env python
"""aliasfield.py - dump c2's per-base alias FIELD triples for one function and flag field-31 collisions (xr34/xr35).

usage:
  python tools/aliasfield.py UNIT.cpp --fn 0xADDR [--variant SPEC.py NAME] [--pair IDX IDX] [--all]
  (UNIT may be a scratch copy of the unit, e.g. build/scratch-<tag>/p1.cpp: the FUNCTION annotation names the fn)

What it dumps:
  c2's indirect alias test FUN_107026f4 (fastcall ecx/edx = two alias indices) answers, for indices >= DAT_1079d670,
  from a table of triples at DAT_1079d6bc (12 bytes each, index - DAT_1079d670): (base, field#, mask).  Two accesses
  with the same base (DAT_107adff0 == 1) alias iff (1 << field_B) & mask_A.  c2 numbers the distinct fields of one base
  0, 1, 2, ... in roughly REVERSE source order (fields used late in the function get the low numbers) and SATURATES at
  31: every field from the 32nd distinct one on gets field 31 / mask 0x80000000, so all of them alias each other.  A
  store and a load in that overflow bucket get a memory edge the original may lack (schedwhy ALIAS-OURS).
  The tool compiles the unit once under the tiepredict breakpoint logger, dumps the triple table at the function's last
  alias query, and names each index by the operands that carry it in the scheduler log (SCHEDLOG alias index of kind-6
  operands, e.g. `[esi+0x4a58]`).

How to read it:
  one line per triple: `#idx base=B field=F mask=M  operands`.  `SAT` marks field 31.  The summary gives per base the
  number of triples and saturated triples.  A residue pair is explained by this mechanism when BOTH its indices are SAT
  on the same base.  Lever: the original has fewer distinct fields on that base among the triples numbered BEFORE the
  pair (= code AFTER the pair in source): find a member the original spells through a local / pointer / shared struct
  field, or that it does not touch.  Success signal: the store's triple gets field <= 30.  --pair A B prints the verdict
  for two indices from the table (ALIAS / no).  Without --all, triples with no operand in the log are still printed.

example:
  python tools/aliasfield.py src/terrain2.cpp --fn 0x4c84c0 --pair cf d0
  (0x4c84c0: `this` has 37 fields; #cf = +0x4a58 store and #d0 = +0x134 loop guard both SAT -> spurious edge)
"""
import argparse
import collections
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import schedlog as sl      # noqa: E402
import tiepredict as tp    # noqa: E402

ALIAS_TEST = 0x107026f4
CHUNKS = 8                 # 8 x 20 triples dumped (160 triples)


def run(unit, fn, variant=None, keep=False):
    bps = '%x 400000 abs+0x1079d670:1 %s\n' % (ALIAS_TEST, ' '.join('[abs+0x1079d6bc]+0x%x:60' % (k * 240)
                                                                     for k in range(CHUNKS)))
    tmp = sl.compile_unit(unit, variant, bps)
    filt = tp.fn_filter(os.path.abspath(unit), fn)
    last = None
    cur = None
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        if not line.startswith('BP '):
            continue
        parts = line.rstrip('\n').split(' |')
        a = int(parts[0].split()[1], 16)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if a == tp.FN_START:
            cur = tp.dstr(ds[0]) if ds else '?'
            continue
        if a == ALIAS_TEST and cur and tp.fn_match(filt, cur):
            last = ds
    name, wins = sl.parse_log(tmp, filt)
    if keep:
        print('# kept ' + tmp)
    else:
        shutil.rmtree(tmp, ignore_errors=True)
    if last is None:
        sys.exit('no alias query (FUN_107026f4) logged in %s' % fn)
    first = last[0][0]
    tab = sum(last[1:], [])
    trip = []
    for k in range(len(tab) // 3):
        b, f, m = tab[3 * k:3 * k + 3]
        if f > 31 or m == 0 or b == 0 or b > 0xffff:     # end of the live table (stale heap words follow)
            break
        trip.append((first + k, b, f, m))
    ops = collections.defaultdict(collections.Counter)
    for w in wins:
        for n in w['nodes'].values():
            for o, rw in [(o, 'R') for o in n['srcs']] + [(o, 'W') for o in n['dsts']]:
                if o['kind'] == 6 and o['mem']:
                    _, b, i, disp = o['mem']
                    t = '%s[%s%s]' % (rw, '+'.join(sl.regname(r) for r in (b, i) if r), ('%+#x' % disp) if disp else '')
                    ops[o['alias']][t] += 1
    return name, first, trip, ops


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('--fn', required=True)
    ap.add_argument('--variant', nargs=2)
    ap.add_argument('--pair', nargs=2)
    ap.add_argument('--sat', action='store_true', help='print only SAT triples')
    ap.add_argument('--keep', action='store_true')
    a = ap.parse_args()
    name, first, trip, ops = run(a.unit, a.fn, a.variant, a.keep)
    print('# %s: first triple index #%x, %d triples' % (name, first, len(trip)))
    per = collections.defaultdict(lambda: [0, 0])
    byidx = {}
    for idx, b, f, m in trip:
        byidx[idx] = (b, f, m)
        per[b][0] += 1
        per[b][1] += f == 31
        if a.sat and f != 31:
            continue
        o = ' '.join('%s%s' % (t, ('x%d' % c) if c > 1 else '') for t, c in sorted(ops.get(idx, {}).items()))
        print('#%x base=%x field=%2d mask=%08x %s %s' % (idx, b, f, m, 'SAT' if f == 31 else '   ', o))
    for b, (n, s) in sorted(per.items()):
        print('# base %x: %d triples, %d SAT%s' % (b, n, s, '  <-- field-31 overflow' if s >= 2 else ''))
    if a.pair:
        x, y = (int(v, 16) for v in a.pair)
        if x not in byidx or y not in byidx:
            print('# pair: index not in table')
            return
        (bx, fx, mx), (by, fy, my) = byidx[x], byidx[y]
        al = bx == by and bool(((1 << fy) & mx) or ((1 << fx) & my))
        print('# pair #%x/#%x: %s%s' % (x, y, 'ALIAS' if al else 'no', ' (both SAT)' if fx == fy == 31 else ''))


if __name__ == '__main__':
    main()
