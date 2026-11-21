"""String-pool order: the original image vs our build (cx12, notes/vc6_data_order.md).

Pooled string literals (/Gf) are COMDAT .data sections: the linker keeps one copy, in the FIRST .obj (link order)
that uses the string, at that obj's position; inside an obj the strings follow the obj's initialised variables,
function by function in source order, each function's new strings in REVERSE order of first use. So the order of the
strings in the image is a fingerprint of (link order, function order in the unit, first-use order in the function).

  python tools/strorder.py [--build build]            summary: adjacent pairs kept, per our .obj
  python tools/strorder.py --unit gamemgr.cpp          that unit's strings: original order vs ours, breaks marked
  python tools/strorder.py --breaks [N]                first N adjacent original pairs that are not adjacent in ours
"""
import argparse
import os
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SHARED = Path(os.environ.get('LR2_SHARED', ROOT))


def pe_data(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    for i in range(nsec):
        o = pe + 24 + opt + 40 * i
        if d[o:o + 8].rstrip(b'\0') == b'.data':
            vs, va, rs, rp = struct.unpack_from('<IIII', d, o + 8)
            return base + va, d[rp:rp + rs]
    raise SystemExit('no .data in ' + str(path))


def strings(path):
    """[(va, text)] for NUL-terminated printable runs (>= 4 chars) that start on a 4-byte boundary after a NUL."""
    va, b = pe_data(path)
    out = []
    p = 0
    n = len(b)
    while p < n:
        e = b.find(b'\0', p)
        if e < 0:
            break
        t = b[p:e]
        if len(t) >= 4 and all(32 <= c < 127 for c in t) and (p == 0 or b[p - 1] == 0):
            out.append((va + p, t.decode()))
            p = (e + 4) & ~3
        else:
            p += 4
    return out


def our_objs(build):
    objs = {}
    for l in open(ROOT / build / 'LEGORacers2.map', errors='replace'):
        m = re.match(r'\s*0003:[0-9a-f]{8}\s+\?\?_C@\S+\s+([0-9a-f]{8})\s+(\S+)\s*$', l)
        if m:
            objs[int(m.group(1), 16)] = m.group(2).replace('.obj', '')
    return objs


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', default='build')
    ap.add_argument('--unit')
    ap.add_argument('--breaks', nargs='?', type=int, const=40)
    a = ap.parse_args()
    orig = strings(SHARED / 'iso' / 'install' / 'LEGO Racers 2.exe')
    ours = strings(ROOT / a.build / 'LEGORacers2.exe')
    objs = our_objs(a.build)
    # only strings that occur exactly once on each side
    from collections import Counter
    co = Counter(t for _, t in orig)
    cu = Counter(t for _, t in ours)
    oseq = [(va, t) for va, t in orig if co[t] == 1 and cu.get(t) == 1]
    useq = [(va, t) for va, t in ours if cu[t] == 1 and co.get(t) == 1]
    upos = {t: i for i, (va, t) in enumerate(useq)}
    uva = {t: va for va, t in useq}
    kept = 0
    breaks = []
    per = {}
    for i in range(len(oseq) - 1):
        t0, t1 = oseq[i][1], oseq[i + 1][1]
        obj = objs.get(uva[t0], '?')
        st = per.setdefault(obj, [0, 0])
        st[1] += 1
        if upos[t1] == upos[t0] + 1:
            kept += 1
            st[0] += 1
        else:
            breaks.append((oseq[i][0], t0, t1, obj, objs.get(uva[t1], '?')))
    if a.unit:
        for va, t in oseq:
            if objs.get(uva[t], '?') == a.unit:
                i = upos[t]
                prev_ok = any(b[2] == t for b in breaks)
                print('%s 0x%x ours 0x%x #%d  "%s"' % ('!' if prev_ok else ' ', va, uva[t], i, t[:60]))
        return
    if a.breaks:
        for va, t0, t1, o0, o1 in breaks[:a.breaks]:
            print('0x%x "%s" (%s) -> "%s" (%s)' % (va, t0[:30], o0, t1[:30], o1))
        return
    print('strings: original %d, ours %d, unique on both sides %d' % (len(orig), len(ours), len(oseq)))
    print('adjacent original pairs also adjacent in ours: %d / %d (%.1f%%)' % (kept, len(oseq) - 1, 100.0 * kept / max(1, len(oseq) - 1)))
    cross = sum(1 for b in breaks if b[3] != b[4])
    print('breaks: %d (%d between two of our objs, %d inside one obj)' % (len(breaks), cross, len(breaks) - cross))
    worst = sorted(per.items(), key=lambda kv: kv[1][0] - kv[1][1])[:15]
    print('most breaks by obj (kept/pairs): ' + ', '.join('%s %d/%d' % (k, v[0], v[1]) for k, v in worst))


if __name__ == '__main__':
    main()
