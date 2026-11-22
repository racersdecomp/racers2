"""Does tools/link_order.txt agree with the ORIGINAL image's data? (cx12, notes/vc6_data_order.md)

The linker lays every section out in .obj order, so the original's unit order can be read four independent ways:
from the code (annotated functions), the initialised data (.data GLOBALs and the unit's pooled strings), the
.bss GLOBALs and the .rdata GLOBALs. For each kind the units are put in link_order.txt order and the longest
increasing run of their median original address is taken; the units outside that run are listed (a unit that is
out of place, or a .cpp of ours that mixes several original units, e.g. stubs_*.cpp).

  python tools/linkcheck.py [--build build] [-v]
"""
import argparse
import bisect
import os
import builddir
import re
import statistics
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import strorder  # noqa: E402

ANN = re.compile(r'//\s*(FUNCTION|GLOBAL):\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)')


def lis(seq):
    """indices of one longest strictly increasing subsequence"""
    tails, idx, prev = [], [], [None] * len(seq)
    for i, v in enumerate(seq):
        j = bisect.bisect_left(tails, v)
        if j == len(tails):
            tails.append(v)
            idx.append(i)
        else:
            tails[j] = v
            idx[j] = i
        prev[i] = idx[j - 1] if j else None
    out = []
    i = idx[-1] if idx else None
    while i is not None:
        out.append(i)
        i = prev[i]
    return set(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', default=builddir.default())
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    order = [l.strip() for l in open(ROOT / 'tools' / 'link_order.txt') if l.strip() and not l.startswith('#')]
    exe = strorder.SHARED / 'iso' / 'install' / 'LEGO Racers 2.exe'
    d = open(exe, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    bounds = {}
    for i in range(nsec):
        o = pe + 24 + opt + 40 * i
        name = d[o:o + 8].rstrip(b'\0').decode()
        vs, va, rs, rp = struct.unpack_from('<IIII', d, o + 8)
        bounds[name] = (base + va, base + va + vs, base + va + min(vs, rs))
    keys = {k: {} for k in ('code', 'rdata', 'data', 'bss', 'strings')}
    for f in sorted((ROOT / 'src').glob('*.c*')):
        for m in ANN.finditer(f.read_text(errors='replace')):
            v = int(m.group(2), 16)
            if m.group(1) == 'FUNCTION':
                k = 'code'
            elif bounds['.rdata'][0] <= v < bounds['.rdata'][1]:
                k = 'rdata'
            elif bounds['.data'][0] <= v < bounds['.data'][2]:
                k = 'data'
            elif bounds['.data'][2] <= v < bounds['.data'][1]:
                k = 'bss'
            else:
                continue
            keys[k].setdefault(f.name, []).append(v)
    orig = strorder.strings(exe)
    ours = strorder.strings(ROOT / a.build / 'LEGORacers2.exe')
    objs = strorder.our_objs(a.build)
    from collections import Counter
    co, cu = Counter(t for _, t in orig), Counter(t for _, t in ours)
    uva = {t: va for va, t in ours if cu[t] == 1}
    for va, t in orig:
        if co[t] == 1 and t in uva and uva[t] in objs:
            keys['strings'].setdefault(objs[uva[t]], []).append(va)
    for k in ('code', 'data', 'strings', 'bss', 'rdata'):
        units = [u for u in order if u in keys[k]]
        med = [statistics.median_low(keys[k][u]) for u in units]
        keep = lis(med)
        out = [units[i] for i in range(len(units)) if i not in keep]
        print('%-8s %3d units with evidence, %3d outside the increasing run%s' % (
            k, len(units), len(out), (': ' + ' '.join(out)) if (a.v or len(out) <= 14) else ' (-v lists them)'))
        # units whose own range overlaps the next unit's (mixed .cpp or interleaved hash order across units)


if __name__ == '__main__':
    main()
