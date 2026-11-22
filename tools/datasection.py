"""Annotated globals that live in a different KIND of storage than in the original (cx12, notes/vc6_data_order.md).

Kinds: rdata (const, constant initialiser), data (non-zero constant initialiser), bss (no initialiser, zero
initialiser or a dynamic initialiser). A mismatch is a source error that also moves every neighbour:
  orig data, ours rdata -> drop `const`            orig rdata, ours data -> add `const`
  orig bss, ours data   -> the original sets it at run time (dynamic initialiser / zero)
  orig data, ours bss   -> the original has a constant initialiser
Only symbols present in the linker map are checked (file-scope statics have no map entry).

  python tools/datasection.py [--build build]
"""
import argparse
import os
import builddir
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SHARED = Path(os.environ.get('LR2_SHARED', ROOT))
ANN = re.compile(r'//\s*GLOBAL:\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)')


def kinds(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    out = []
    for i in range(nsec):
        o = pe + 24 + opt + 40 * i
        name = d[o:o + 8].rstrip(b'\0').decode()
        vs, va, rs, rp = struct.unpack_from('<IIII', d, o + 8)
        if name == '.rdata':
            out.append((base + va, base + va + vs, 'rdata'))
        elif name == '.data':
            out.append((base + va, base + va + min(rs, vs), 'data'))
            out.append((base + va + min(rs, vs), base + va + vs, 'bss'))
    return out


def kind(tab, a):
    for lo, hi, k in tab:
        if lo <= a < hi:
            return k
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', default=builddir.default())
    a = ap.parse_args()
    ko = kinds(SHARED / 'iso' / 'install' / 'LEGO Racers 2.exe')
    ku = kinds(ROOT / a.build / 'LEGORacers2.exe')
    ours = {}
    for l in open(ROOT / a.build / 'LEGORacers2.map', errors='replace'):
        m = re.match(r'\s*000[23]:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(\S+)\s*$', l)
        if m:
            n = re.match(r'\?([A-Za-z0-9_]+)@@', m.group(1))
            name = n.group(1) if n else m.group(1).lstrip('_')
            ours.setdefault(name, int(m.group(2), 16))
    bad = 0
    seen = 0
    for f in sorted((ROOT / 'src').glob('*.cpp')):
        lines = f.read_text(errors='replace').splitlines()
        for i, l in enumerate(lines):
            m = ANN.search(l)
            if not m or i + 1 >= len(lines):
                continue
            decl = lines[i + 1].split('//')[0].split('=')[0].split('(')[0]
            ids = re.findall(r'[A-Za-z_][A-Za-z0-9_]*', re.sub(r'\[[^\]]*\]', '', decl))
            if not ids or ids[-1] not in ours:
                continue
            oa = int(m.group(1), 16)
            k1, k2 = kind(ko, oa), kind(ku, ours[ids[-1]])
            seen += 1
            if k1 and k2 and k1 != k2:
                bad += 1
                print('%-26s 0x%x %-22s orig %-5s ours %-5s' % (f.name, oa, ids[-1], k1, k2))
    print('%d annotated globals checked, %d in a different kind of storage' % (seen, bad))


if __name__ == '__main__':
    main()
