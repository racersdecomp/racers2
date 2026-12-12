#!/usr/bin/env python
"""ivorder.py - flag loops whose PREHEADER setup order differs between the original and our build (rule IVP, iv1 2026-12-05).

  python tools/ivorder.py 0xADDR [0xADDR ...]
  python tools/ivorder.py --tally notes/residue_tally.tsv [--min 0.9] [--classes scheduling]

Rule IVP (notes/matching_rules.md): before list scheduling, c2 orders the preheader as follows.
  * Defs of source-level locals assigned before the loop (pointer walkers `p = base; ... p++`, index bases
    `T* p = base; ... p[i]`, counters `i = 0`) sit at their source position.
  * Address IVs that strength reduction creates from `base[i]` / `m_arr[i].f` are appended at the END of the preheader.
The scheduler breaks equal-height ties by that order. So when the original's `lea r,[..]` IV setup comes BEFORE a
counter or home store that ours puts first, the original most likely had an explicit pointer local assigned before
the loop at that point, instead of indexing. Fixed this way: 0x477170 (entry[i] through `entry = m_entries`) and
0x40e490 (walker `slot++`).

The tool compares the straight-line block right before each innermost back-edge loop head. It flags a loop when
both listings hold the same instructions (after address normalisation) in a different order, and prints the first
moved `lea`. The first diverging position is the place to try a source pointer local.
Read ours from build/LEGORacers2.exe, so run tools/cmp.sh first.
"""
import argparse
import csv
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import firstdiff as fd  # noqa: E402
from ivanchor import loops_of, listing  # noqa: E402

ADDR = re.compile(r'0x[0-9a-f]{5,}')


def norm(i):
    return ADDR.sub('A', i.text)


def preheader(ins, h, cap=30):
    targets = {i.tgt for i in ins if i.tgt is not None}
    out = []
    n = h - 1
    while n >= 0 and len(out) < cap:
        i = ins[n]
        if i.mn.startswith('j') or i.mn in ('ret', 'call'):
            break
        out.append(i)
        if i.va in targets:
            break
        n -= 1
    return out[::-1]


def loops(path, start, end):
    ins = listing(path, start, end)
    return [(ins[h].va, preheader(ins, h)) for h, t in loops_of(ins)]


def compare(addr, ours):
    osz = fd.load_sizes(addr) or 0x1000
    lo = loops(fd.ORIG_EXE, addr, addr + osz)
    lr = loops(os.path.join(fd.BUILD, 'LEGORacers2.exe'), ours, fd.our_end(ours))
    hits = []
    for (ho, po), (hr, pr) in zip(lo, lr):
        a, b = [norm(i) for i in po], [norm(i) for i in pr]
        if a == b or sorted(a) != sorted(b):
            continue
        k = next(n for n in range(len(a)) if a[n] != b[n])
        moved = [x for x in a[k:] if x.startswith('lea') and b.index(x) != a.index(x)]
        if not moved:
            continue
        hits.append((ho, hr, k, a, b, moved[0]))
    return hits


def our_addr_map():
    data = json.load(open(os.path.join(fd.BUILD, 'reccmp.json')))['data']
    return {int(e['address'], 16): int(e['recomp'], 16) for e in data
            if e.get('type') == 1 and e.get('recomp')}


def show(addr, hits, name=''):
    for ho, hr, k, a, b, lea in hits:
        early = a.index(lea) < b.index(lea)
        print('0x%x %s loop@0x%x: orig puts `%s` %s (diverge at preheader slot %d)' % (
            addr, name, ho, lea, 'EARLIER' if early else 'later', k))
        print('    orig: ' + ' | '.join(a[k:]))
        print('    ours: ' + ' | '.join(b[k:]))
        if early:
            print('    try: a source pointer local for that base, assigned before the loop at this point (walker p++ or p[i])')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--tally')
    ap.add_argument('--min', type=float, default=0.0)
    ap.add_argument('--classes', default='')
    a = ap.parse_args()
    m = our_addr_map()
    todo = [(int(x, 16), '') for x in a.addrs]
    if a.tally:
        for r in csv.DictReader(open(a.tally), delimiter='\t'):
            if float(r['score'] or 0) >= a.min and a.classes in r['classes']:
                todo.append((int(r['address'], 16), r['name']))
    n = 0
    for addr, name in todo:
        if addr not in m:
            continue
        try:
            hits = compare(addr, m[addr])
        except Exception as e:  # a listing that does not disassemble cleanly
            print('0x%x skipped: %s' % (addr, e), file=sys.stderr)
            continue
        if hits:
            n += 1
            show(addr, hits, name)
    print('ivorder: %d of %d functions with a moved preheader lea' % (n, len(todo)), file=sys.stderr)


if __name__ == '__main__':
    main()
