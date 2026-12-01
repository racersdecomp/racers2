"""addrremat (xad1): ADDR-REMAT scanner. Lists functions below 100 where one side evaluates the same member address
`lea r, [base + K]` (no index register, K != 0) more often than the other.

  REMAT-OURS  ours emits `lea r,[base+K]` more often than the original (ours rematerialises the address at each use,
              the original holds it in one register piece across blocks: 0x4ce7a0 line 274-284). Rule ADDR-REMAT
              (notes/state_of_the_art.md): the address is a split piece of a pointer local (or a CSE temp) whose piece
              LOST the colour race; raise its priority / lower the competitor's (N_b of blocks only one of them
              references: a named one-use local in a block adds 1 to its N_b).
  REMAT-ORIG  the original emits it more often (the original's piece has no register, or no cross-block temp).

usage: python tools/addrremat.py [--fn ADDR] [--top N] [--reverse] [--all]
Needs one finished tools/cmp.sh (build/reccmp.json). Base registers are normalised; esp/ebp-frame leas are skipped.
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

LEA = re.compile(r'^\s*e\w\w\s*,\s*(?:dword ptr\s*)?\[(e(?:[abcd]x|[sd]i))\s*([+-])\s*(0x[0-9a-f]+|\d+)\]$')


def leas(inss):
    c = collections.Counter()
    for ins in inss:
        if ins.mn != 'lea':
            continue
        m = LEA.match(ins.ops)
        if m:
            c['[r%s%s]' % (m.group(2), m.group(3))] += 1
    return c


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--fn')
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--reverse', action='store_true', help='rank REMAT-ORIG rows')
    ap.add_argument('--all', action='store_true', help='include claimed functions')
    a = ap.parse_args()
    rj = json.load(open(os.path.join(fd.BUILD, 'reccmp.json')))['data']
    po, do = fd.load_pe(fd.ORIG_EXE)
    pr, dr = fd.load_pe(os.path.join(fd.BUILD, 'LEGORacers2.exe'))
    cl = constreg.claimed() if not a.all else set()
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
        try:
            lo = fd.disasm_func(po, do, addr, addr + size)
            lr = fd.disasm_func(pr, dr, int(e['recomp'], 16), fd.our_end(int(e['recomp'], 16)))
        except Exception:  # noqa
            continue
        co, cr = leas(lo), leas(lr)
        d = (co - cr) if a.reverse else (cr - co)
        other = cr if a.reverse else co
        hit = [(k, n) for k, n in d.items() if other[k] >= 1]
        if not hit:
            continue
        tag = 'REMAT-ORIG' if a.reverse else 'REMAT-OURS'
        claimed = 'claimed' if addr in cl else ''
        rows.append((sum(n for _, n in hit), e['address'], 100 * e['matching'], e.get('name', ''), hit, claimed, tag))
    rows.sort(key=lambda r: (-r[0], r[2]))
    for n, ad, sc, name, hit, claimed, tag in rows[:a.top]:
        print('%s %-10s %6.2f %-45s %s %s' % (tag, ad, sc, name[:45], ' '.join('%s+%d' % h for h in hit), claimed))
    print('# %d rows' % len(rows))


if __name__ == '__main__':
    main()
