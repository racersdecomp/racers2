#!/usr/bin/env python
"""deadfst.py (x87m1, 2026-12-02) - rule X61 scanner: x87 stores to a stack slot that nothing reads afterwards.

  python tools/deadfst.py [--all] [--reverse] [--fn 0xADDR] [--matched]
  (--matched, x87v1: 100% rows whose original has a dead `fst` right after fsub/fmul/fadd/fdiv = matched sources
   of the aggregate-piece store, rule X62)     (--reverse: rows where OURS has more; addresses are ours)

VC6 keeps a store it cannot see as dead when a `(float)` cast rounds a DOUBLE value (sqrt(), a double literal, a
double variable) INSIDE a larger expression: c2 writes `fst [temp]` (the rounding) and carries on with the unrounded
register (lab tools/ilab/t50_x87mem.cpp s_callin2). Assigning the cast straight to a float variable does not store.
For every function below 100% in build/reccmp.json, count `fst/fstp dword ptr [esp+N]` whose frame slot is not
read later in the listing (frame offsets corrected for push/pop/sub/add esp), in the original and in ours, and print
the rows where the original has MORE such stores, with the instruction before each (fsqrt = the X61 signature).
"""
import json, os, re, sys
import capstone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join((os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))), 'iso', 'install', 'LEGO Racers 2.exe')
OURS = os.path.join(ROOT, 'build', 'LEGORacers2.exe')
BASE = 0x400000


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


def code(img, va, n=0x4000):
    d, secs = img
    for sva, rs, ro in secs:
        if sva <= va < sva + rs:
            o = ro + va - sva
            return d[o:o + n]
    return b''


MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def listing(img, va):
    out, esp, maxt = [], 0, va
    for ins in MD.disasm(code(img, va), va):
        out.append((ins.address, ins.mnemonic, ins.op_str, esp))
        m, op = ins.mnemonic, ins.op_str
        if m == 'push':
            esp += 4
        elif m == 'pop':
            esp -= 4
        elif m == 'sub' and re.match(r'esp, (0x)?[0-9a-f]+$', op):
            esp += int(op[5:], 0)
        elif m == 'add' and re.match(r'esp, (0x)?[0-9a-f]+$', op):
            esp -= int(op[5:], 0)
        if m.startswith('j') and op.startswith('0x'):
            maxt = max(maxt, int(op, 16))
        if m in ('ret', 'retn') and ins.address >= maxt:
            break
        if m in ('ret', 'retn'):
            esp = 0    # the next block is another exit path; frame offsets restart (approximate)
    return out


SLOT = re.compile(r'\[esp(?: \+ (0x[0-9a-f]+|\d+))?\]')


def dead_stores(lst):
    res = []
    for i, (a, m, op, esp) in enumerate(lst):
        if m not in ('fst', 'fstp') or not op.startswith('dword ptr [esp'):
            continue
        s = SLOT.search(op)
        if not s:
            continue
        off = int(s.group(1) or '0', 0) - esp
        read = False
        for a2, m2, op2, esp2 in lst[i + 1:]:
            for s2 in SLOT.finditer(op2):
                if int(s2.group(1) or '0', 0) - esp2 == off:
                    w = m2 in ('fstp', 'fst') or (m2 == 'mov' and op2.startswith('dword ptr [esp'))
                    read = not w or op2.index('[') > op2.find(',') > -1
                    break
            else:
                continue
            break
        if not read:
            prev = next((x[1] for x in reversed(lst[:i]) if x[1].startswith('f')), '')
            res.append((a, m, off, prev))
    return res


def main():
    args = sys.argv[1:]
    rows = json.load(open(os.path.join(ROOT, 'build', 'reccmp.json')))['data']
    orig, ours = pe_map(ORIG), pe_map(OURS)
    want = args[args.index('--fn') + 1] if '--fn' in args else None
    for r in rows:
        if want and r['address'] != want:
            continue
        if not r.get('recomp'):
            continue
        if not want and '--matched' in args and r.get('matching', 0) < 1:
            continue
        if not want and '--matched' not in args and r.get('matching', 1) >= 1:
            continue
        o = dead_stores(listing(orig, int(r['address'], 16)))
        u = dead_stores(listing(ours, int(r['recomp'], 16)))
        if '--matched' in args:
            o = [x for x in o if x[1] == 'fst' and x[3] in ('fsub', 'fsubr', 'fmul', 'fadd', 'fdiv', 'fdivr')]
            if not o:
                continue
        if (len(u) > len(o) if '--reverse' in args else len(o) > len(u)) or want or '--all' in args or '--matched' in args:
            sig = ' '.join('%x:%s(%s)' % (a, m, p) for a, m, off, p in (u if '--reverse' in args else o))
            print('%s %6.2f %-40s orig %d ours %d  %s' % (r['address'], 100 * r['matching'], r['name'][:40],
                                                         len(o), len(u), sig))


main()
