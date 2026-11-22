#!/usr/bin/env python
"""c2replay_trace.py - ground truth for the intermediate-file format: which bytes c2 reads as what.

  python tools/c2replay_trace.py DIR [--out FILE]      (DIR = a saved set of tools/c2replay.py)

Runs c2.dll on the saved set under the breakpoint logger (tools/tiepredict_dbg.c) with a breakpoint on the entry of
every primitive reader of the intermediate files, and re-lexes the files with that sequence. Output: one line per
token `file offset kind value caller`, with marker lines for a function start (FUN_1071ba73), a symbol record
(FUN_10741b6d) and an IL token (FUN_107163e9). The static decoder in tools/c2replay_il.py is checked against this
(`c2replay.py dump DIR --check-trace`). Slow (one debug event pair per token): a check tool, not a working path.

Primitive readers [read in c2, build-c2log/ghidra/out/decomp.c]; the current file is the FILE* at 0x107ae274:
  B 0x1074161e  one byte                      S 0x10741642  signed byte, or 0x80 + 16 bits
  K 0x107416cd  16 bits; bit 15 set = 15 low bits + 16 more bits << 15 (symbol keys)
  V 0x107417a8  signed byte, or 0x80 + 32 bits  Q 0x10769d85  signed byte, or 0x80 + 64 bits
  W 0x10757b63  16 bits                       D 0x10757bad  32 bits
  Z 0x1074233f  bytes up to and including a NUL
  R 0x10757310  ecx raw bytes                 L 0x10796cb3  S length, then that many bytes
"""
import argparse
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

PRIM = {0x1074161e: 'B', 0x10741642: 'S', 0x107416cd: 'K', 0x107417a8: 'V', 0x10769d85: 'Q', 0x10757b63: 'W',
        0x10757bad: 'D', 0x1074233f: 'Z', 0x10757310: 'R', 0x10796cb3: 'L'}
M_FUNC, M_SYM, M_TOK = 0x1071ba73, 0x10741b6d, 0x107163e9
FILES = {0: 'ex', 1: 'in', 2: 'sy', 3: 'gl'}     # order of the FILE* globals at 0x107ac364


def read_prim(kind, b, p, n=0):
    """-> (value, new position)"""
    if kind == 'B':
        return b[p], p + 1
    if kind == 'S':
        v = struct.unpack_from('<b', b, p)[0]
        if v != -128:
            return v, p + 1
        return struct.unpack_from('<h', b, p + 1)[0], p + 3
    if kind == 'K':
        v = struct.unpack_from('<H', b, p)[0]
        if v & 0x8000:
            return (v & 0x7fff) | (struct.unpack_from('<H', b, p + 2)[0] << 15), p + 4
        return v, p + 2
    if kind == 'V':
        v = struct.unpack_from('<b', b, p)[0]
        if v != -128:
            return v, p + 1
        return struct.unpack_from('<i', b, p + 1)[0], p + 5
    if kind == 'Q':
        v = struct.unpack_from('<b', b, p)[0]
        if v != -128:
            return v, p + 1
        return struct.unpack_from('<q', b, p + 1)[0], p + 9
    if kind == 'W':
        return struct.unpack_from('<H', b, p)[0], p + 2
    if kind == 'D':
        return struct.unpack_from('<I', b, p)[0], p + 4
    if kind == 'Z':
        e = b.index(b'\0', p)
        return b[p:e].decode('latin-1'), e + 1
    if kind == 'R':
        return b[p:p + n].hex(), p + n
    raise ValueError(kind)


def trace(d):
    """-> list of events: ('T', file, offset, kind, value, caller) | ('F', exoff, syoff, symptr) | ('Y',) | ('X',)"""
    import c2replay as C
    import tiepredict as T
    d, meta = C.load(d)
    dbg = T.build_dbg()
    bp = os.path.join(d, 'trace-bp.txt')
    log = os.path.join(d, 'trace-log.txt')
    with open(bp, 'w') as f:
        for a in PRIM:
            f.write('%x esp+0:1 abs+0x107ae274:1 abs+0x107ac364:4\n' % a)
        f.write('%x ecx+0x4f:2 ecx+0x73:1\n' % M_FUNC)
        f.write('%x esp+0:1\n' % M_SYM)
        f.write('%x esp+0:1\n' % M_TOK)
    rc, obj, out, w = C.run(d, wrap=[dbg, bp], env_extra={'DBG_OUT': log}, tag='trace', timeout=3600)
    if rc or not obj:
        sys.exit('trace run failed rc %d: %s' % (rc, out[-500:]))
    data = {s: open(os.path.join(d, 'il' + s), 'rb').read() for s in meta['files']}
    pos = {s: 0 for s in data}
    ev = []
    pend_l = False
    for line in open(log, encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 3 or head[0] != 'BP':
            continue
        a = int(head[1], 16)
        regs = dict(x.split('=') for x in head[3:])
        ds = [[int(x, 16) for x in p.partition(':')[2].split()] for p in parts[1:]]
        if a == M_FUNC:
            exoff, syoff = ds[0]
            pos['ex'], pos['sy'] = exoff, syoff
            ev.append(('F', exoff, syoff, int(regs['ecx'], 16), ds[1][0]))
            continue
        if a == M_SYM:
            ev.append(('Y',))
            continue
        if a == M_TOK:
            ev.append(('X',))
            continue
        kind = PRIM[a]
        fp = ds[1][0]
        fi = ds[2].index(fp) if fp in ds[2] else None
        if fi is None:
            ev.append(('?', fp, kind))
            continue
        s = FILES[fi]
        if kind == 'L':
            pend_l = True
            continue
        b = data[s]
        p = pos[s]
        try:
            v, q = read_prim(kind, b, p, int(regs['ecx'], 16) if kind == 'R' else 0)
        except (IndexError, ValueError, struct.error):
            ev.append(('E', s, p, kind, '%x' % ds[0][0]))
            continue
        ev.append(('T', s, p, kind, v, ds[0][0]))
        if pend_l:
            pend_l = False
            n = max(v, 0)
            ev.append(('T', s, q, 'R', b[q:q + n].hex(), ds[0][0]))
            q += n
        pos[s] = q
    return ev, data


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('dir')
    ap.add_argument('--out')
    a = ap.parse_args()
    ev, data = trace(a.dir)
    out = open(a.out, 'w') if a.out else sys.stdout
    for e in ev:
        if e[0] == 'T':
            out.write('%s %06x %s %s %x\n' % (e[1], e[2], e[3], e[4], e[5]))
        elif e[0] == 'F':
            out.write('FUNC ex=%x sy=%x sym=%x flags=%x\n' % e[1:])
        else:
            out.write(' '.join(str(x) for x in e) + '\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
