"""richid.py - which tool builds produced a PE file / the members of a library (notes/library_versions.md).

  python tools/richid.py exe  [path]        the PE "Rich" header: one row per (product id, build) with the number of
                                            objects linked from it (default: the original exe under $LR2_SHARED)
  python tools/richid.py libs [-v] a.lib b.obj ...
                                            tally the @comp.id of every member of COFF archives / objects
                                            (-v lists the member names per id)

Use: a candidate SDK / CRT / library build is the one the game was linked against only if its members carry the
(product, build) pairs the exe's Rich header lists.  E.g. a Platform SDK whose Lib/Kernel32.Lib says (19, 9049),
a LIBCMT.LIB whose C objects say (10, 8047).  Product ids of the VC6 era: 1 import record, 6 cvtres, 10 C compiler
(cl 12.00), 11 C++ compiler (cl 12.00), 12 alias object, 14 MASM 6.13, 19 LINK 5.12 (import-library members),
28 / 29 C / C++ compiler 13.00 (VC7 beta: the DX8 SDK static libs), 37 LINK 6.20 (DX8 SDK import libs), 48 unknown.
cl builds: 8168 = VC6 RTM (banner 12.00.8168), 8966 = VC6 SP5 (banner 12.00.8804), 8047 = the compiler the SP5
LIBCMT / LIBCP objects were built with.

Reads local files only; prints ids and counts, never library contents.
"""
import collections
import os
import struct
import sys
import time

NAMES = {0: '(no id)', 1: 'import record', 6: 'cvtres', 10: 'C (cl 12.00)', 11: 'C++ (cl 12.00)', 12: 'alias obj',
         14: 'MASM 6.13', 19: 'LINK 5.12 (import lib)', 28: 'C (cl 13.00 beta)', 29: 'C++ (cl 13.00 beta)',
         37: 'LINK 6.20 (import lib)', 48: 'unknown (0x30)'}


def rich(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    r = d.find(b'Rich', 0x80, pe)
    if r < 0:
        print('no Rich header')
        return
    key = struct.unpack_from('<I', d, r + 4)[0]
    i = r - 4
    while i >= 0x80 and struct.unpack_from('<I', d, i)[0] ^ key != 0x536e6144:   # 'DanS'
        i -= 4
    vals = [struct.unpack_from('<I', d, j)[0] ^ key for j in range(i + 16, r, 4)]
    ts = struct.unpack_from('<I', d, pe + 8)[0]
    print('%s\nlink time %s UTC, linker %d.%d' % (path, time.strftime('%Y-%m-%d %H:%M:%S', time.gmtime(ts)), d[pe + 26], d[pe + 27]))
    print('prod  build  objects  tool')
    for a, b in zip(vals[0::2], vals[1::2]):
        print('%4d  %5d  %7d  %s' % (a >> 16, a & 0xffff, b, NAMES.get(a >> 16, '?')))


def compid(obj):
    if len(obj) < 20:
        return None
    mach, nsec, _, symp, nsym = struct.unpack_from('<HHIII', obj, 0)
    if mach == 0 and nsec == 0xffff:
        return 'short import'
    if mach != 0x14c or symp == 0 or symp + nsym * 18 > len(obj):
        return None
    i = 0
    while i < nsym:
        e = obj[symp + i * 18: symp + i * 18 + 18]
        if e[:8] == b'@comp.id':
            v = struct.unpack_from('<I', e, 8)[0]
            return (v >> 16, v & 0xffff)
        i += 1 + e[17]
    return 'no @comp.id'


def members(d):
    if d[:8] != b'!<arch>\n':
        yield ('', d)
        return
    o = 8
    longn = b''
    while o + 60 <= len(d):
        name = d[o:o + 16].rstrip()
        size = int(d[o + 48:o + 58])
        body = d[o + 60:o + 60 + size]
        if name == b'//':
            longn = body
        elif name not in (b'/', b''):
            if name.startswith(b'/') and name[1:].isdigit():
                k = int(name[1:])
                name = longn[k:longn.index(b'\0', k)]
            yield (name.decode('latin1').rstrip('/'), body)
        o += 60 + size + (size & 1)


def libs(paths, verbose):
    for p in paths:
        c = collections.Counter()
        names = collections.defaultdict(list)
        for n, b in members(open(p, 'rb').read()):
            k = compid(b)
            c[k] += 1
            names[k].append(n.replace('\\', '/').split('/')[-1])
        print(p)
        for k, v in sorted(c.items(), key=str):
            print('    %-16s %5d  %s' % (k, v, ' '.join(names[k][:300]) if verbose else ''))


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['exe']:
        shared = os.environ.get('LR2_SHARED') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        rich(a[1] if len(a) > 1 else os.path.join(shared, 'iso', 'install', 'LEGO Racers 2.exe'))
    elif a[:1] == ['libs'] and len(a) > 1:
        libs([x for x in a[1:] if x != '-v'], '-v' in a)
    else:
        print(__doc__)
