#!/usr/bin/env python
"""lensqstore.py (dfst2, 2026-12-07) - rule X65 scanner: the LENGTH-SQUARED PIECE STORE (DEAD-FST-STOREBACK).

  python tools/lensqstore.py [--fn 0xADDR] [--all] [--matched]

Signature (original or ours): an x87 `fst dword ptr [esp/ebp+N]` right after the last fsub/fadd/fmul of an
in-place Vector op, immediately followed by the squares of a length (`fld st(k); fmul st(k+1)` or `fmulp`). The
store is dead; c2 keeps it only when (lab build/scratch-dfst2/t90_dfst.cpp in w/dfst2, rule X65):
  (a) the in-place op is the MEMBER operator (`v -= b`, `v += Vector(..)`; per-field `v.m_z += 2` never keeps it), and
  (b) the member `GetLengthSquared()` result is BOUND TO A FLOAT SYMBOL before use: a named float
      (`float sq = v.GetLengthSquared();`), or the by-value float parameter of sqrtf - i.e. `v.GetLength()`.
      Used directly (`(float) sqrt(v.GetLengthSquared())`, `g = v.GetLengthSquared()`, inside a compare) it is gone.
For each function the tool counts these sites in the original and in ours, and the post-sqrt shape
(`fsqrt; fstp st(k)` = GetLength / sqrtf by-value param, X18; `fsqrt; fstp [mem]` = double sqrt) and prints the
rows where the counts differ (default: functions below 100%), with the fix hint.
"""
import json, os, re, sys
import capstone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join((os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))), 'iso', 'install', 'LEGO Racers 2.exe')
OURS = os.path.join(ROOT, 'build', 'LEGORacers2.exe')
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def pe_map(path):
    import struct
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    secs = []
    o = pe + 24 + opt
    for i in range(nsec):
        vs, va, rs, ro = struct.unpack_from('<IIII', d, o + 8 + i * 40)
        secs.append((base + va, rs, ro))
    return d, secs


def listing(img, va, size):
    d, secs = img
    for sva, rs, ro in secs:
        if sva <= va < sva + rs:
            o = ro + va - sva
            return [(i.address, i.mnemonic, i.op_str) for i in MD.disasm(d[o:o + size], va)]
    return []


FRAME = re.compile(r'^dword ptr \[(esp|ebp)')


def sites(lst):
    """(lensq store sites, GetLength-shaped sqrts, mem sqrts)"""
    fp = [x for x in lst if x[1].startswith('f')]
    st, gl, ms = [], 0, 0
    for i, (a, m, op) in enumerate(fp):
        if m == 'fst' and FRAME.match(op) and i + 2 < len(fp) and i > 0:
            prev = fp[i - 1][1]
            n1, n2 = fp[i + 1], fp[i + 2]
            if prev in ('fsub', 'fsubr', 'fadd', 'fmul') and n1[1] == 'fld' and n1[2].startswith('st(') \
                    and n2[1] in ('fmul', 'fmulp'):
                st.append(a)
        if m == 'fsqrt' and i + 1 < len(fp):
            n = fp[i + 1] if fp[i + 1][1] != 'fxch' or i + 2 >= len(fp) else fp[i + 2]
            if n[1] == 'fstp' and n[2].startswith('st('):
                gl += 1
            elif fp[i + 1][1] == 'fxch':
                gl += 1
            else:
                ms += 1
    return st, gl, ms


def main():
    args = sys.argv[1:]
    rows = json.load(open(os.path.join(ROOT, 'build', 'reccmp.json')))['data']
    sizes = {}
    p = os.path.join(ROOT, 'tools', 'orig_sizes.csv')
    if os.path.exists(p):
        for line in open(p):
            f = line.strip().split(',')
            if len(f) >= 2 and f[0].startswith('0x'):
                try:
                    sizes[int(f[0], 16)] = int(f[1], 0)
                except ValueError:
                    pass
    orig, ours = pe_map(ORIG), pe_map(OURS)
    want = args[args.index('--fn') + 1] if '--fn' in args else None
    for r in rows:
        if not r.get('recomp'):
            continue
        if want and r['address'] != want:
            continue
        full = r.get('matching', 0) >= 1
        if not want and full != ('--matched' in args):
            continue
        oa, ua = int(r['address'], 16), int(r['recomp'], 16)
        n = sizes.get(oa, 0x1000)
        o = sites(listing(orig, oa, n))
        u = sites(listing(ours, ua, n))
        if not (want or '--all' in args) and len(o[0]) == len(u[0]) and o[1] == u[1]:
            continue
        hint = ''
        if len(o[0]) > len(u[0]):
            hint = 'orig keeps the store: member op + bind LenSq to a float (named / GetLength())'
        elif len(o[0]) < len(u[0]):
            hint = 'ours keeps an extra store: use LenSq directly / per-field op at that site'
        if o[1] != u[1]:
            hint += ' | sqrt shape: orig %d GetLength-style, ours %d' % (o[1], u[1])
        print('%s %6.2f %-38s lensq-store orig %d ours %d  sqrt(st) orig %d ours %d  %s' % (
            r['address'], 100 * r.get('matching', 0), r['name'][:38], len(o[0]), len(u[0]), o[1], u[1], hint))
        if want:
            print('   orig sites', ' '.join('%x' % a for a in o[0]), '| ours', ' '.join('%x' % a for a in u[0]))


main()
