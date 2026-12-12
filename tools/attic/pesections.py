#!/usr/bin/env python
"""Print name/size/sha1 of each section of PE files (to prove two builds have identical code+data).
usage: pesections.py a.exe [b.exe]  (two files: exit 1 if any section differs)"""
import hashlib
import struct
import sys


def sections(p):
    d = open(p, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    n = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    off = pe + 24 + opt
    out = {}
    for i in range(n):
        name = d[off:off + 8].rstrip(b'\0').decode()
        vsz, va, rsz, rptr = struct.unpack_from('<IIII', d, off + 8)
        out[name] = (rsz, hashlib.sha1(d[rptr:rptr + rsz]).hexdigest()[:12])
        off += 40
    return out


if __name__ == '__main__':
    s = [sections(p) for p in sys.argv[1:]]
    bad = 0
    for k in s[0]:
        row = [x.get(k) for x in s]
        print(k, row)
        if len(set(row)) > 1:
            bad += 1
    sys.exit(1 if bad and len(s) > 1 else 0)
