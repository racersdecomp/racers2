#!/usr/bin/env python3
"""BIT-MERGE scanner (fx5): multi-bit `test` immediates that differ between the original and our build.

The mechanism (fx5, 0x4dc000 67.40 -> 100): c2 merges two single-bit tests of the same byte in one `&&` / `||`
chain (`!f.m_bit2 && !f.m_bit0`, or `!(x & 4) && !(x & 1)`) into ONE `test [m], 5` AFTER register allocation, so the
mask 5 is never a register candidate. A mask written in the source (`(x & 5) == 0`) is an ordinary IL constant: a
byte-accessed constant that is live across calls can only take ebx, the preference rescue gives it ebx
(`mov bl, 5` + `test [m], bl`), and every range that wanted ebx is recoloured (in 0x4dc000: both kept dead counters
went to memory and `this` took a callee-saved register).

For every function below 100 in build/reccmp.json the tool disassembles the original and our build and compares:
  IMM   multi-bit immediates of `test X, imm` (X = memory or register), as a multiset per function;
  REG8  `test [mem], r8` in ours where the original has no such instruction (a mask held in a byte register).
Hit kinds:
  MASK-REG   the original tests a multi-bit immediate that ours tests less often AND ours has more `test [m], r8`
             (the source spells the mask; try the single-bit tests);
  SPLIT      the original has a multi-bit immediate test that ours lacks, ours has more single-bit tests
             (same lever: write the bits as separate tests of one chain, or as one mask if the original is two);
  UNMERGE    ours has a multi-bit immediate test the original lacks (the original's source tested differently:
             different bytes, an else chain, or a mask variable).

  python tools/bitmerge.py                  # ranked table
  python tools/bitmerge.py --all            # including claimed functions
  python tools/bitmerge.py --fn 0x4dc000    # one function: both lists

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

R8 = {'al', 'bl', 'cl', 'dl', 'ah', 'bh', 'ch', 'dh'}
IMM = re.compile(r'-?(0x[0-9a-f]+|\d+)')


def tests(inss):
    """(Counter of multi-bit immediates, Counter of single-bit immediates, count of `test [mem], r8`)."""
    multi, single, reg8 = collections.Counter(), collections.Counter(), 0
    for ins in inss:
        if ins.mn != 'test':
            continue
        o = constreg.ops_split(ins.ops)
        if len(o) != 2:
            continue
        if IMM.fullmatch(o[1]):
            v = int(o[1], 0) & 0xffffffff
            if v in (0xff, 0xffff, 0xffffffff):
                continue
            (multi if bin(v).count('1') >= 2 else single)[v] += 1
        elif o[1] in R8 and '[' in o[0]:
            reg8 += 1
    return multi, single, reg8


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--fn', help='one function address')
    ap.add_argument('--top', type=int, default=60)
    ap.add_argument('--all', action='store_true', help='include claimed functions')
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
        mo, so, ro = tests(lo)
        mr, sr, rr = tests(lr)
        if want is not None:
            print('%s %s score %.2f size %d' % (e['address'], e['name'], 100 * e['matching'], size))
            print('  orig multi-bit %s single-bit %d test[m],r8 %d' % (dict(mo), sum(so.values()), ro))
            print('  ours multi-bit %s single-bit %d test[m],r8 %d' % (dict(mr), sum(sr.values()), rr))
        miss = mo - mr          # the original has them, ours does not
        extra = mr - mo         # ours has them, the original does not
        kind = None
        if miss and rr > ro:
            kind = 'MASK-REG'
        elif miss and sum(sr.values()) > sum(so.values()):
            kind = 'SPLIT'
        elif extra and not miss:
            kind = 'UNMERGE'
        elif miss:
            kind = 'SPLIT?'
        if not kind:
            continue
        c = addr in cl
        if c and not a.all and want is None:
            continue
        vals = ' '.join('0x%x' % v for v in sorted(miss or extra))
        rows.append(((1 - e['matching']) * size, addr, e['name'], 100 * e['matching'], size, kind, vals, c))
    rows.sort(key=lambda r: -r[0])
    print('%-9s %6s %5s %5s  %-8s %-5s %-18s %s' % ('addr', 'score', 'size', 'dbyt', 'kind', 'CLAIM', 'masks', 'name'))
    for db, addr, name, sc, size, kind, vals, c in rows[:a.top or None]:
        print('0x%06x %6.2f %5d %5d  %-8s %-5s %-18s %s' % (addr, sc, size, db, kind, 'C' if c else '', vals[:18],
                                                            name[:50]))
    print('%d hits' % len(rows))


if __name__ == '__main__':
    main()
