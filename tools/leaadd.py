#!/usr/bin/env python3
"""LEA-vs-ADD scanner (fx5): `lea rA, [rB + K]` in the original where ours has `mov` + `add r, K` (or the reverse).

Why it matters (fx5 rule AM2, res11 rule AM1): c2 emits `x = y + K` as a copy + add; the copy gives the SOURCE range
a preference for the result's register. If the source range can take that register (it dies at the add) the pair
collapses to an in-place `add r, K`. A three-operand `lea rA, [rB + K]` therefore means the source value was still
LIVE after the add (another read of it follows in the same block), or it is a named symbol (AM1). The typical source
difference is the ORDER of two statements that read the same global / member / call result:
    T* buf = g;  int* n = &g->m_n;     ->  mov r, [g]; mov [buf], r; add r, K        (g's value dies at the add)
    int* n = &g->m_n;  T* buf = g;     ->  mov s, [g]; lea r, [s + K]; mov [buf], s  (g's value is read after it)
(hullgeom 0x4f97f0 / 0x4f9d50: forced global pick `ebp -> ecx` = +1.4, then the source order).

For every function below 100 in build/reccmp.json: multiset of displacements K of plain two-register `lea rA, [rB + K]`
(rA != rB, no index, rB not esp / ebp-frame) in the original and in ours, and of `add r, K`.
  LEA-ORIG  the original has a lea K that ours lacks, and ours has more `add r, K` (make the source value live past
            the add: read it again after, swap the two statements, or bind it to a symbol)
  ADD-ORIG  ours has a lea K the original lacks, and the original has more `add r, K` (the reverse: let it die there)

  python tools/leaadd.py [--all] [--top N] [--fn 0xADDR]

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

LEA = re.compile(r'\[(e[abcd]x|e[sd]i|ebp) \+ (0x[0-9a-f]+|\d+)\]')
REG = re.compile(r'e[abcd]x|e[sd]i|ebp')
IMM = re.compile(r'0x[0-9a-f]+|\d+')


def forms(inss):
    lea, add = collections.Counter(), collections.Counter()
    for ins in inss:
        o = constreg.ops_split(ins.ops)
        if len(o) != 2:
            continue
        if ins.mn == 'lea' and REG.fullmatch(o[0]):
            m = LEA.fullmatch(o[1])
            if m and m.group(1) != o[0]:
                lea[int(m.group(2), 0)] += 1
        elif ins.mn == 'add' and REG.fullmatch(o[0]) and IMM.fullmatch(o[1]):
            add[int(o[1], 0)] += 1
    return lea, add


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
        leo, ado = forms(lo)
        ler, adr = forms(lr)
        hits = []
        for k in sorted((leo - ler).keys()):
            if adr[k] > ado[k]:
                hits.append(('LEA-ORIG', k))
        for k in sorted((ler - leo).keys()):
            if ado[k] > adr[k]:
                hits.append(('ADD-ORIG', k))
        if want is not None:
            print('%s %s score %.2f size %d' % (e['address'], e['name'], 100 * e['matching'], size))
            print('  orig lea %s add %s' % (dict(leo), dict(ado)))
            print('  ours lea %s add %s' % (dict(ler), dict(adr)))
        if not hits:
            continue
        c = addr in cl
        if c and not a.all and want is None:
            continue
        rows.append(((1 - e['matching']) * size, addr, e['name'], 100 * e['matching'], size,
                     ' '.join('%s:0x%x' % h for h in hits), c))
    rows.sort(key=lambda r: -r[0])
    print('%-9s %6s %5s %5s  %-5s %-34s %s' % ('addr', 'score', 'size', 'dbyt', 'CLAIM', 'sites', 'name'))
    for db, addr, name, sc, size, sites, c in rows[:a.top or None]:
        print('0x%06x %6.2f %5d %5d  %-5s %-34s %s' % (addr, sc, size, db, 'C' if c else '', sites[:34], name[:44]))
    print('%d hits' % len(rows))


if __name__ == '__main__':
    main()
