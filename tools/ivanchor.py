#!/usr/bin/env python
"""ivanchor.py - show which induction pointer c2 keeps in each loop of a function (rule IVM, ivb1 2026-12-02).

  python tools/ivanchor.py SRC.cpp --fn NAME [--against OTHER.cpp]

c2's IV-merge pass FUN_10746a2f (c2.dll) walks the loop's derived induction variables (one per strength-reduced
address `p + K`, plus the pointer itself) and merges every pair with a constant difference: it pops the first IV P
of its list and scans the rest; for each compatible Q, if uses(Q) < uses(P) then Q is rewritten as P + d, else P is
rewritten as Q - d and P is dropped (so on a TIE the LATER one survives). The survivor absorbs the uses and wins
the remaining merges. Uses = length of the IV symbol's list at +0x50 (FUN_10748e8b): the loads through that field
address + 1. The list order is the order of the IV increment tuples in the loop body = the order of each field's
LAST use in the loop body (IL order, after operand canonicalisation).

Output per loop (c2 loop record): every merge `elim = kept + d` in order, with the use counts of the pair at the
time, so `d` says where the eliminated field sits relative to the kept one. The final survivor is the anchor:
the field the loop's stepped register points at (`lea r,[p+K]` before the loop).
Logged with tools/c2hits.py (breakpoint logger, no single-stepping, ~5 s per compile).
"""
import argparse
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import c2hits  # noqa: E402

BPS = ['10746ad7 edi+0:1',      # P popped; eax = uses(P)
       '10746b5b esi+0:1',      # Q scanned; eax = uses(Q)
       '10754627 [esp+8]+0x18:1']  # merge: ecx = loop, edx = eliminated, [esp+4] = kept, diff = elim - kept


def merges(src, fn):
    _, lines, _ = c2hits.run(src, [], BPS, fn)
    out, p, q = {}, None, None
    for l in lines:
        m = re.match(r'BP ([0-9a-f]+) \d+ eax=([0-9a-f]+) .*?ecx=([0-9a-f]+) edx=([0-9a-f]+)', l)
        if not m:
            continue
        a, eax, ecx, edx = m.group(1), int(m.group(2), 16), m.group(3), m.group(4)
        if a == '10746ad7':
            p, q = eax, None
        elif a == '10746b5b':
            q = eax
        else:
            d = int(l.rsplit(' ', 1)[1], 16)
            d = d - (1 << 32) if d >= 1 << 31 else d
            out.setdefault(ecx, []).append((p, q, d))
    return list(out.values())


def show(src, fn):
    print('== %s' % src)
    for i, ms in enumerate(merges(src, fn)):
        print('  loop %d: %s' % (i, '  '.join('[%s/%s] %+d' % (pp, qq, d) for pp, qq, d in ms)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('src')
    ap.add_argument('--fn', required=True)
    ap.add_argument('--against')
    o = ap.parse_args()
    show(o.src, o.fn)
    if o.against:
        show(o.against, o.fn)


if __name__ == '__main__':
    main()
