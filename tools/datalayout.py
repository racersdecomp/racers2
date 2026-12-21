"""Side-by-side data layout around one address: the original image vs our build (cx12, notes/vc6_data_order.md).

  python tools/datalayout.py 0xORIG_ADDR [-n 12] [--build build]

Left: what the original has at and after/before the address: `// GLOBAL:` annotations (name, unit) and the C
strings read from the image (strings are /Gf COMDATs in .data: an obj's strings follow its initialised variables,
functions in source order, each function's strings in REVERSE order of first use).
Right: our map symbols around the same annotated global (or the same string), with the owning .obj.
Use it to see which neighbour an end-of-table / one-before address names on each side, and why.
"""
import argparse

import os
import builddir
import re
import struct
import sys
import lr2paths
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SHARED = Path(os.environ.get('LR2_SHARED', ROOT))
ANN = re.compile(r'//\s*GLOBAL:\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)')
NAME = re.compile(r'([A-Za-z_][A-Za-z0-9_:]*)\s*(?:\[[^;=]*\])*\s*(?:=|;|\()')


class Pe:
    def __init__(self, path):
        self.d = d = open(path, 'rb').read()
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        nsec = struct.unpack_from('<H', d, pe + 6)[0]
        opt = struct.unpack_from('<H', d, pe + 20)[0]
        self.base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
        self.secs = []
        for i in range(nsec):
            o = pe + 24 + opt + 40 * i
            name = d[o:o + 8].rstrip(b'\0').decode()
            vs, va, rs, rp = struct.unpack_from('<IIII', d, o + 8)
            self.secs.append((name, self.base + va, vs, rs, rp))

    def sec(self, a):
        for s in self.secs:
            if s[1] <= a < s[1] + max(s[2], s[3]):
                return s
        return None

    def read(self, a, n):
        s = self.sec(a)
        if not s or a - s[1] >= s[3]:
            return b'\0' * n
        o = s[4] + a - s[1]
        return self.d[o:o + n]

    def cstr(self, a):
        b = self.read(a, 200)
        e = b.find(b'\0')
        if e < 3:
            return None
        t = b[:e]
        if all(32 <= c < 127 or c in (9, 10, 13) for c in t):
            return t.decode()
        return None


def annotations():
    out = {}
    for f in map(Path, lr2paths.src_files()):
        lines = f.read_text(errors='replace').splitlines()
        for i, l in enumerate(lines):
            m = ANN.search(l)
            if m and i + 1 < len(lines):
                decl = lines[i + 1].split('//')[0]
                decl = decl.split('=')[0].split('(')[0]
                ids = re.findall(r'[A-Za-z_][A-Za-z0-9_:]*', re.sub(r'\[[^\]]*\]', '', decl))
                out[int(m.group(1), 16)] = (ids[-1] if ids else '?', f.name)
    return out


def load_map(path):
    syms = []
    for l in open(path, errors='replace'):
        m = re.match(r'\s*(\d{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S+)\s*$', l)
        if m and m.group(1) != '0001':
            syms.append((int(m.group(4), 16), m.group(3), m.group(5)))
    syms.sort()
    return syms


def short(sym):
    m = re.match(r'\?\?_C@_', sym)
    if m:
        return None
    m = re.match(r'\?([A-Za-z0-9_$]+)@(?:([A-Za-z0-9_]+)@)?@', sym)
    if m:
        return (m.group(2) + '::' if m.group(2) else '') + m.group(1)
    return sym.lstrip('_')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr')
    ap.add_argument('-n', type=int, default=10)
    ap.add_argument('--span', type=lambda v: int(v, 0), default=0x100, help='bytes shown each side in the original')
    ap.add_argument('--build', default=builddir.default())
    a = ap.parse_args()
    addr = int(a.addr, 16)
    orig = Pe(SHARED / 'iso' / 'install' / 'LEGO Racers 2.exe')
    ann = annotations()
    keys = sorted(ann)
    # original side: annotations, plus strings found in the gaps (scan forward from each item)
    items = {}
    lo = addr - a.span
    hi = addr + a.span
    for k in keys:
        if lo <= k <= hi:
            items[k] = 'GLOBAL %s (%s)' % ann[k]
    p = lo & ~3
    while p <= hi:
        s = orig.cstr(p)
        if s is not None and p not in items and len(s) >= 3:
            items[p] = 'STRING "%s"' % s[:50]
            p = (p + len(s) + 4) & ~3
        else:
            p += 4
    print('== original around 0x%x' % addr)
    for k in sorted(items):
        print('  %s0x%x  %s' % ('>' if k == addr else ' ', k, items[k]))
    # our side: neighbours of the same symbol in the map
    ours = load_map(ROOT / a.build / 'LEGORacers2.map')
    ours_img = Pe(ROOT / a.build / 'LEGORacers2.exe')
    target = None
    near = max((k for k in keys if k <= addr), default=None)
    if near is not None:
        nm = ann[near][0].split('::')[-1]
        for i, (va, sym, obj) in enumerate(ours):
            if re.search(r'(^_?|\?)' + re.escape(nm) + r'(@|$)', sym):
                target = i
                break
    if target is None:
        print('== ours: no map symbol for the annotated global at/below the address')
        return
    print('== ours around %s' % ours[target][1][:60])
    for i in range(max(0, target - a.n), min(len(ours), target + a.n + 1)):
        va, sym, obj = ours[i]
        txt = short(sym)
        if txt is None:
            txt = 'STRING "%s"' % (ours_img.cstr(va) or '?')[:50]
        print('  %s0x%x  %-58s %s' % ('>' if i == target else ' ', va, txt[:58], obj))


if __name__ == '__main__':
    main()
