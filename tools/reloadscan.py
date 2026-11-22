#!/usr/bin/env python
"""reloadscan.py - which functions below 100% differ by a RE-READ (worker cx15).

usage: python tools/reloadscan.py [--json build/reccmp.json] [--exe build/LEGORacers2.exe] [--orig EXE]
                                  [--fn 0xADDR [-v]] [--out FILE.tsv]

For every function below 100% both listings are disassembled whole (original exe / our exe) and an
available-value analysis runs over each control-flow graph: after `mov r, [m]` or `mov [m], r` the register r
"holds" m until r is written, a register of m's address is written, or something may store to m (a store through
any pointer or a call for members / globals; a store to the same slot for stack slots; address-taken slots are
treated like members). A RE-READ is a 32-bit read of m (a load or a folded memory operand) at a point where some
register holds m on EVERY path (with --avail: also when m was read earlier and no register holds it any more).
Events are keyed without register names (param+N / local / m+OFF / glob / idx). A function is listed only when
the event's instruction, with registers normalised, is surplus on that side of the diff. A second section lists
register-only rows whose stack-slot reference counts differ without any re-read event.
`regonly` = apart from mov loads / stores / reg copies / push-pop the normalised listings are equal.
Stack keys need esp tracking (callee `ret N` read from the callee, indirect calls guessed); a side whose rets do
not balance drops its stack events (column stk = '?').
"""
import argparse
import collections
import csv
import json
import os
import builddir
import struct
import sys

import capstone
from capstone import x86_const as X

HERE = os.path.dirname(os.path.abspath(__file__))
BASE = 0x400000
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True

FULL = {}
for names, top in ((('eax', 'ax', 'al', 'ah'), 'eax'), (('ebx', 'bx', 'bl', 'bh'), 'ebx'), (('ecx', 'cx', 'cl', 'ch'), 'ecx'),
                   (('edx', 'dx', 'dl', 'dh'), 'edx'), (('esi', 'si'), 'esi'), (('edi', 'di'), 'edi'), (('ebp', 'bp'), 'ebp'),
                   (('esp', 'sp'), 'esp')):
    for n in names:
        FULL[n] = top
GP = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp')


class Exe:
    def __init__(self, path):
        self.d = open(path, 'rb').read()
        pe = struct.unpack_from('<I', self.d, 0x3c)[0]
        n = struct.unpack_from('<H', self.d, pe + 6)[0]
        opt = struct.unpack_from('<H', self.d, pe + 20)[0]
        self.base = struct.unpack_from('<I', self.d, pe + 24 + 28)[0]
        self.secs = []
        o = pe + 24 + opt
        for i in range(n):
            vs, va, rs, ro = struct.unpack_from('<IIII', self.d, o + 8)
            self.secs.append((self.base + va, max(vs, rs), ro, rs))
            o += 40
        self.retcache = {}

    def off(self, va):
        for a, vs, ro, rs in self.secs:
            if a <= va < a + vs:
                if va - a < rs:
                    return ro + va - a
                return None
        return None

    def bytes(self, va, n):
        o = self.off(va)
        return self.d[o:o + n] if o is not None else b''

    def u32(self, va):
        b = self.bytes(va, 4)
        return struct.unpack('<I', b)[0] if len(b) == 4 else None

    def func(self, start, cap=0x8000):
        """linear decode from start; stop at a ret / jmp that no pending forward target passes"""
        out = []
        maxt = start
        code = self.bytes(start, cap)
        for ins in md.disasm(code, start):
            out.append(ins)
            if ins.mnemonic.startswith('j') or ins.mnemonic.startswith('loop'):
                op = ins.operands[0]
                if op.type == X.X86_OP_IMM:
                    t = op.imm & 0xffffffff
                    if start <= t < start + cap and ins.mnemonic != 'jmp':
                        maxt = max(maxt, t)
                    elif ins.mnemonic == 'jmp' and start <= t < start + cap and t > ins.address and t - ins.address < 0x2000:
                        maxt = max(maxt, t)
                elif op.type == X.X86_OP_MEM and op.mem.scale == 4 and op.mem.disp:
                    for t in self.table(op.mem.disp & 0xffffffff, start, cap):
                        maxt = max(maxt, t)
            if ins.mnemonic in ('ret', 'jmp', 'retn') and ins.address + ins.size > maxt:
                break
            if ins.mnemonic == 'int3':
                out.pop()
                break
        return out

    def table(self, tva, start, cap):
        out = []
        for i in range(512):
            t = self.u32(tva + 4 * i)
            if t is None or not (start <= t < start + cap):
                break
            out.append(t)
        return out

    def retn(self, va, depth=0):
        """bytes the callee at va pops (ret N), None if unknown"""
        if va in self.retcache:
            return self.retcache[va]
        r = None
        code = self.bytes(va, 0x3000)
        for ins in md.disasm(code, va):
            if ins.mnemonic == 'ret':
                r = ins.operands[0].imm if ins.operands else 0
                break
            if ins.mnemonic == 'jmp':
                op = ins.operands[0]
                if ins.address == va and op.type == X.X86_OP_IMM and depth < 3:
                    r = self.retn(op.imm & 0xffffffff, depth + 1)
                    break
                if op.type != X.X86_OP_IMM:
                    break
            if ins.mnemonic == 'int3':
                break
        self.retcache[va] = r
        return r


def rname(ins, r):
    return FULL.get(ins.reg_name(r)) if r else None


def analyse(exe, start, cap=None):
    insns = exe.func(start, cap or 0x8000)
    if not insns:
        return None
    addr = {i.address: n for n, i in enumerate(insns)}
    end = insns[-1].address + insns[-1].size
    frame = len(insns) > 2 and insns[0].mnemonic == 'push' and insns[0].op_str == 'ebp' and insns[1].mnemonic == 'mov' and insns[1].op_str == 'ebp, esp'
    # successors
    succ = collections.defaultdict(list)
    leaders = {start}
    for n, ins in enumerate(insns):
        m = ins.mnemonic
        nxt = ins.address + ins.size
        if m.startswith('j') or m.startswith('loop'):
            op = ins.operands[0]
            if op.type == X.X86_OP_IMM:
                t = op.imm & 0xffffffff
                if t in addr:
                    succ[n].append(addr[t])
                    leaders.add(t)
            elif op.type == X.X86_OP_MEM and op.mem.scale == 4 and op.mem.disp:
                for t in exe.table(op.mem.disp & 0xffffffff, start, end - start):
                    if t in addr:
                        succ[n].append(addr[t])
                        leaders.add(t)
            if m != 'jmp' and nxt in addr:
                succ[n].append(addr[nxt])
            leaders.add(nxt)
        elif m == 'ret':
            leaders.add(nxt)
        elif nxt in addr:
            succ[n].append(addr[nxt])
    # ---- esp delta per instruction (before it executes)
    delta = {0: 0}
    pend = {0: 0}
    bal = True
    work = [0]
    while work:
        n = work.pop()
        d, p = delta[n], pend[n]
        ins = insns[n]
        m = ins.mnemonic
        if d is not None:
            if m == 'push':
                d -= 4
                p += 1
            elif m == 'pop':
                d += 4
            elif m in ('add', 'sub') and ins.op_str.startswith('esp,') and ins.operands[1].type == X.X86_OP_IMM:
                d += ins.operands[1].imm if m == 'add' else -ins.operands[1].imm
            elif m == 'call':
                op = ins.operands[0]
                r = None
                if op.type == X.X86_OP_IMM:
                    r = exe.retn(op.imm & 0xffffffff)
                if r is None:
                    nx = insns[n + 1] if n + 1 < len(insns) else None
                    r = 0 if (nx is not None and nx.mnemonic == 'add' and nx.op_str.startswith('esp,')) else 4 * p
                d += r
                p = 0
            elif m == 'ret':
                if d != 0 and not frame:
                    bal = False
            elif m == 'leave' or (m == 'mov' and ins.op_str == 'esp, ebp'):
                d = None
            elif m in ('pushal', 'popal', 'pushfd', 'popfd', 'enter'):
                d = None
        for s in succ[n]:
            if s not in delta:
                delta[s] = d
                pend[s] = p if insns[s].address not in leaders else 0
                work.append(s)
    # address-taken stack slots
    taken = set()

    def memkey(ins, op, n):
        b, i = rname(ins, op.mem.base), rname(ins, op.mem.index)
        if op.mem.segment:
            return None
        if b == 'esp' and not i:
            d = delta.get(n)
            if d is None:
                return None
            return ('stk', op.mem.disp + d)
        if b == 'ebp' and not i and frame:
            return ('stk', op.mem.disp - 4)   # entry-relative: ebp = entry esp - 4
        return ('mem', b, i, op.mem.scale if i else 0, op.mem.disp & 0xffffffff)

    for n, ins in enumerate(insns):
        if ins.mnemonic == 'lea':
            k = memkey(ins, ins.operands[1], n)
            if k and k[0] == 'stk':
                taken.add(k[1])

    def is_taken(k):
        # an address-taken aggregate: any slot at or above a taken address within 64 bytes
        return any(0 <= k[1] - t < 64 for t in taken)

    def kreg(k):
        return (k[1], k[2]) if k[0] == 'mem' else ()

    def transfer(n, st, events=None):
        ins = insns[n]
        m = ins.mnemonic
        st = set(st)
        try:
            rr, rw = ins.regs_access()
        except capstone.CsError:
            rr, rw = [], []
        wr = {FULL.get(ins.reg_name(r)) for r in rw} - {None, 'esp'}
        ops = ins.operands
        # reads of memory
        if m != 'lea' and m != 'nop':
            for op in ops:
                if op.type == X.X86_OP_MEM and (op.access & capstone.CS_AC_READ) and op.size == 4 and not m.startswith('f') and m not in ('call', 'jmp'):
                    k = memkey(ins, op, n)
                    if k is None:
                        continue
                    holders = sorted(r for r, kk in st if kk == k)
                    if len(holders) > 1 and '*' in holders:
                        holders.remove('*')
                    if holders and events is not None:
                        events.append((ins.address, k, holders, '%s %s' % (m, ins.op_str)))
        memw = [op for op in ops if op.type == X.X86_OP_MEM and (op.access & capstone.CS_AC_WRITE)]
        if not memw and m.startswith(('fst', 'fist', 'fnst', 'fsave', 'fbstp', 'set')):
            memw = [op for op in ops if op.type == X.X86_OP_MEM]
        if m == 'call':
            st = {(r, k) for r, k in st if r not in ('eax', 'ecx', 'edx') and k[0] == 'stk' and not is_taken(k)}
            return st
        if m.startswith('rep') or m in ('movsd', 'movsb', 'movsw', 'stosd', 'stosb', 'stosw'):
            st = {(r, k) for r, k in st if k[0] == 'stk' and not is_taken(k)}
        for op in memw:
            k = memkey(ins, op, n)
            if k is not None and k[0] == 'stk' and not is_taken(k):
                st = {(r, kk) for r, kk in st if not (kk[0] == 'stk' and abs(kk[1] - k[1]) < max(op.size, 4))}
            else:
                st = {(r, kk) for r, kk in st if kk[0] == 'stk' and not is_taken(kk)}
        if m == 'push':
            # the pushed word lands in a new slot: nothing held refers to it
            d = delta.get(n)
            if d is not None:
                st = {(r, kk) for r, kk in st if not (kk[0] == 'stk' and kk[1] == d - 4)}
        # register writes
        if wr:
            st = {(r, k) for r, k in st if r not in wr and not (set(kreg(k)) & wr)}
        if m == 'mov' and len(ops) == 2 and ops[0].size == 4:
            if ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_MEM:
                r = rname(ins, ops[0].reg)
                k = memkey(ins, ops[1], n)
                if k is not None and r in GP and r not in kreg(k):
                    st.add((r, k))
                if k is not None:
                    st.add(('*', k))
            elif ops[0].type == X.X86_OP_MEM and ops[1].type == X.X86_OP_REG:
                r = rname(ins, ops[1].reg)
                k = memkey(ins, ops[0], n)
                if k is not None and r in GP:
                    st.add((r, k))
                    st.add(('*', k))
            elif ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG:
                a, b = rname(ins, ops[0].reg), rname(ins, ops[1].reg)
                if a in GP and b in GP:
                    st |= {(a, k) for r, k in st if r == b and a not in kreg(k)}
        return st

    # ---- forward must-dataflow
    pred = collections.defaultdict(list)
    for n, ss in succ.items():
        for s in ss:
            pred[s].append(n)
    IN = {0: frozenset()}
    OUT = {}
    work = collections.deque([0])
    seen = set()
    it = 0
    while work and it < 200000:
        it += 1
        n = work.popleft()
        o = frozenset(transfer(n, IN[n]))
        if OUT.get(n) == o and n in seen:
            continue
        seen.add(n)
        OUT[n] = o
        for s in succ[n]:
            ps = [OUT[p] for p in pred[s] if p in OUT]
            new = frozenset.intersection(*ps) if ps else frozenset()
            if s == 0:
                new = frozenset()
            if IN.get(s) != new or s not in seen:
                IN[s] = new
                work.append(s)
    events = []
    for n in sorted(IN):
        transfer(n, IN[n], events)
    slots = collections.Counter()
    for n, ins in enumerate(insns):
        if ins.mnemonic == 'lea':
            continue
        for op in ins.operands:
            if op.type == X.X86_OP_MEM:
                k = memkey(ins, op, n)
                if k and k[0] == 'stk':
                    slots[k[1]] += 1
    return {'insns': insns, 'events': events, 'bal': bal, 'frame': frame, 'delta': delta, 'slots': slots}


def evkey(k, bal):
    if k[0] == 'stk':
        if not bal:
            return None
        return 'param+%x' % k[1] if k[1] >= 4 else 'local'
    _, b, i, s, d = k
    if not b and not i:
        return 'glob'
    if i:
        return 'idx'
    return 'm+%x' % d


def normlist(insns, frame=False):
    out = []
    for ins in insns:
        if frame and 'ebp' in ins.op_str and '[ebp' in ins.op_str:
            import re as _re
            t = _re.sub(r'\[ebp( [-+] 0x[0-9a-f]+| [-+] \d+)?\]', '[esp S]', ins.op_str)
            t = _re.sub(r'\b(eax|ebx|ecx|edx|esi|edi|ebp)\b', 'R', t)
            out.append('%s %s' % (ins.mnemonic, t))
            continue
        m = ins.mnemonic
        if m in ('nop', 'int3'):
            continue
        s = ins.op_str
        if m.startswith('j') or m == 'call':
            if ins.operands and ins.operands[0].type == X.X86_OP_IMM:
                s = 'REL'
        import re
        s = re.sub(r'\b(eax|ebx|ecx|edx|esi|edi|ebp)\b', 'R', s)
        s = re.sub(r'\b(al|bl|cl|dl|ah|bh|ch|dh)\b', 'R8', s)
        s = re.sub(r'\b(ax|bx|cx|dx|si|di|bp)\b', 'R16', s)
        s = re.sub(r'\[(esp|R)( [-+] 0x[0-9a-f]+| [-+] \d+)?\]', lambda mm: '[esp S]' if mm.group(1) == 'esp' else mm.group(0), s)
        s = re.sub(r'0x[4-6][0-9a-f]{5}\b', 'SYM', s)
        out.append('%s %s' % (m, s))
    return out


HELD_ONLY = True
LOADISH = ('mov R, dword ptr [', 'mov dword ptr [esp S], R', 'mov R, R', 'push R', 'pop R', 'sub esp', 'add esp')


def norm1(ins, frame):
    return normlist([ins], frame)[0]


def compare(orig, ours, e):
    oa, ra = int(e['address'], 16), int(e['recomp'], 16)
    A = analyse(orig, oa)
    B = analyse(ours, ra)
    if not A or not B:
        return None
    bal = A['bal'] and B['bal']
    na, nb = collections.Counter(normlist(A['insns'], A['frame'])), collections.Counter(normlist(B['insns'], B['frame']))
    do, dr = na - nb, nb - na
    byaddr = lambda S: {i.address: i for i in S['insns']}

    def unmatched(S, only):
        """events whose instruction has no counterpart on the other side (register / slot names ignored)"""
        left = collections.Counter(only)
        ia = byaddr(S)
        out = []
        for ad, k, h, t in S['events']:
            if HELD_ONLY and h == ['*']:
                continue
            if k[0] == 'stk' and not bal:
                continue
            nt = norm1(ia[ad], S['frame'])
            if left[nt] > 0:
                left[nt] -= 1
                out.append((ad, k, h, t))
        return out
    uo, ur = unmatched(A, do), unmatched(B, dr)
    xo = collections.Counter(evkey(k, True) for _, k, _, _ in uo)
    xr = collections.Counter(evkey(k, True) for _, k, _, _ in ur)
    rest = [x for x in list(do.elements()) + list(dr.elements()) if not x.startswith(LOADISH)]
    # stack-slot reference counts, slot identity ignored (params keep theirs)
    sc = lambda S: collections.Counter(('p%x' % o if o >= 4 else 'l', c) for o, c in S['slots'].items())
    sa, sb = sc(A), sc(B)
    slotdiff = (sorted((sa - sb).elements()), sorted((sb - sa).elements())) if bal else None
    return {'A': A, 'B': B, 'xo': xo, 'xr': xr, 'uo': uo, 'ur': ur, 'bal': bal, 'rest': rest, 'do': do, 'dr': dr,
            'slotdiff': slotdiff}


def context(S, ad, n=3):
    ins = S['insns']
    i = [x.address for x in ins].index(ad)
    return ['   %s0x%x  %s %s' % ('>' if j == i else ' ', ins[j].address, ins[j].mnemonic, ins[j].op_str)
            for j in range(max(0, i - n), min(len(ins), i + n + 1))]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=os.path.join(builddir.default(), 'reccmp.json'))
    ap.add_argument('--exe', default=os.path.join(builddir.default(), 'LEGORacers2.exe'))
    ap.add_argument('--orig', default=None)
    ap.add_argument('--fn', action='append')
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--out')
    ap.add_argument('--avail', action='store_true', help='also count re-reads of a value no register holds any more')
    a = ap.parse_args()
    global HELD_ONLY
    HELD_ONLY = not a.avail
    shared = os.environ.get('LR2_SHARED') or os.path.dirname(HERE)
    orig = Exe(a.orig or os.path.join(shared, 'iso', 'install', 'LEGO Racers 2.exe'))
    ours = Exe(a.exe)
    data = json.load(open(a.json))['data']
    lib = set()
    for f in ('library_functions.csv', 'library_functions_strmbase.csv', 'library_functions_xiph.csv'):
        p = os.path.join(shared, 'notes', f)
        if os.path.exists(p):
            for row in csv.reader(open(p, encoding='utf-8', errors='replace')):
                if row and row[0].startswith('0x'):
                    lib.add(int(row[0], 16))
    want = {int(x, 16) for x in a.fn} if a.fn else None
    rows = []
    for e in data:
        oa = int(e['address'], 16)
        if e.get('type') != 1 or not e.get('recomp'):
            continue
        if want is None and (e.get('matching', 1) >= 1 or e.get('effective_match') or oa in lib or not (0x401000 <= oa < 0x519e90)):
            continue
        if want is not None and oa not in want:
            continue
        try:
            r = compare(orig, ours, e)
        except Exception as ex:  # noqa
            print('ERR', e['address'], ex, file=sys.stderr)
            continue
        if r is None:
            continue
        rows.append((e, r))
        if a.v:
            print('== %s %.2f %s' % (e['address'], 100 * e['matching'], e['name']))
            for side, S, U in (('ORIG', r['A'], r['uo']), ('OURS', r['B'], r['ur'])):
                for ad, k, h, t in U:
                    print(' %s-only re-read of %s (held in %s)' % (side, evkey(k, True), ','.join(h)))
                    for line in context(S, ad):
                        print(line)
            print(' norm diff orig-only', dict(r['do']))
            print(' norm diff ours-only', dict(r['dr']))
            print(' slot count diff (orig-only, ours-only)', r['slotdiff'])
    no = nr = nb_ = 0
    nslot = 0
    slotrows = []
    ro = rr_ = 0
    out = []
    for e, r in rows:
        sd = r['slotdiff']
        slotcol = ''
        if not r['rest'] and sd and (sd[0] or sd[1]):
            slotcol = '%s | %s' % (' '.join('%s:%d' % x for x in sd[0]), ' '.join('%s:%d' % x for x in sd[1]))
            nslot += 1
        if not r['xo'] and not r['xr']:
            if slotcol:
                slotrows.append((e['address'], '%.2f' % (100 * e['matching']), slotcol, e['name']))
            continue
        d = 'orig' if r['xo'] and not r['xr'] else 'ours' if r['xr'] and not r['xo'] else 'both'
        regonly = not r['rest']
        if d == 'orig':
            no += 1
            ro += regonly
        elif d == 'ours':
            nr += 1
            rr_ += regonly
        else:
            nb_ += 1
        out.append((e['address'], '%.2f' % (100 * e['matching']), d, 'regonly' if regonly else 'rest%d' % len(r['rest']),
                    '' if r['bal'] else '?', ' '.join('%s*%d' % kv for kv in sorted(r['xo'].items())),
                    ' '.join('%s*%d' % kv for kv in sorted(r['xr'].items())), slotcol, e['name']))
    hdr = ('address', 'score', 'extra_reread_side', 'otherwise', 'stk', 'orig_only_rereads', 'ours_only_rereads', 'slotcounts_if_regonly', 'name')
    lines = ['\t'.join(hdr)] + ['\t'.join(x) for x in out]
    lines += ['', '# otherwise load/copy/register-only functions whose stack-slot reference counts differ (no re-read event)']
    lines += [chr(9).join(x) for x in slotrows]
    if a.out:
        open(a.out, 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
    elif not a.v:
        print('\n'.join(lines))
    print('scanned %d below-100 functions; re-read differs in %d: original re-reads %d (%d otherwise load/copy/register only), '
          'ours re-reads %d (%d), mixed %d; slot-count-only rows %d' % (len(rows), len(out), no, ro, nr, rr_, nb_, len(slotrows)), file=sys.stderr)


if __name__ == '__main__':
    main()
