"""ps2dis.py - PS2 (Metrowerks MIPS) disassembly + SOURCE-STRUCTURE summary of one function (ps2x2, from resid1).

  python tools/ps2/ps2dis.py 0xPCADDR          # the PS2 pair of a PC original function (build/ps1/matches.json)
  python tools/ps2/ps2dis.py NAME              # every PS2 function whose demangled name contains NAME
  options: --struct (summary only, no listing)  --pc (also the PC original's and our build's summary)

WHY (resid1, notes/vc6_layout.md J, rule REDUNDANT-RETEST): MW does not thread / merge redundant tests, so the PS2
code keeps the source's control structure - a test written twice (guard section + work section, `if (!b && X) ..
else if (b && Y)`), early-return guards, else-if chains - that VC6 deletes late (after layout / frame homes, where
it already shaped the PC code). The summary makes that visible:
  cond    forward conditional branches          loops  backward branches (loop tests)
  exits   branches into the epilogue (early returns; MW has one epilogue per function)
  jtab    switch jump tables                    calls  direct calls in order (PS2 names)
  RETEST  the same condition tested at >= 2 forward branch sites. Values are tracked symbolically through
          loads (`mem[base+off]`), moves, `andi/ori/slti`, call results (`call#k`), so `b = Read() & 0x202`
          tested twice shows as one key with 2 sites. A key that is also a loop back-edge test is marked (loop):
          MW rotates some loops (entry test + bottom test), that repeat is NOT source evidence.
Caveats: the scan is linear (no join analysis), so a register redefined on another path can alias; MW tail-
duplicates small tails (a duplicated tail repeats its tests) - check the listing before calling a RETEST source.
The listing decodes the R5900-only encodings capstone misses (ee_decode, op82): FPU accumulator ops shown as
`mula.s ACC, fs, ft` / `msub.s fd = ACC - fs*ft` (operand order = MW's source operand order), MMI register moves
(`move`), and lq/sq (the prologue/epilogue saves). Before, these printed as .byte or as MSA/DSP mnemonics.
Derived facts only: the PS2 bytes stay outside the repository; never paste listings into notes/ or docs/.
"""
import argparse
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, 'tools'))

import dossier  # noqa: E402  (Db, find_db, pe_read, x86_insns)

R = dossier.MIPS_REGS
CALLER_SAVED = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25}
LOADS = {0x20: 'lb', 0x21: 'lh', 0x23: 'lw', 0x24: 'lbu', 0x25: 'lhu', 0x27: 'lwu', 0x37: 'ld', 0x1e: 'lq',
         0x31: 'lwc1', 0x35: 'ldc1'}
STORES = {0x28, 0x29, 0x2b, 0x3f, 0x1f, 0x39, 0x3d}
SPECIAL = {0x21: 'addu', 0x2d: 'daddu', 0x25: 'or', 0x24: 'and', 0x26: 'xor', 0x27: 'nor', 0x23: 'subu',
           0x2f: 'dsubu', 0x2a: 'slt', 0x2b: 'sltu', 0x00: 'sll', 0x02: 'srl', 0x03: 'sra', 0x04: 'sllv',
           0x06: 'srlv', 0x07: 'srav', 0x18: 'mult', 0x1a: 'div', 0x1b: 'divu', 0x10: 'mfhi', 0x12: 'mflo',
           0x0a: 'movz', 0x0b: 'movn', 0x38: 'dsll', 0x3a: 'dsrl', 0x3c: 'dsll32', 0x3e: 'dsrl32', 0x3f: 'dsra32',
           0x3b: 'dsra'}
FCMP = {0x30: 'f', 0x32: 'eq', 0x34: 'lt', 0x36: 'le', 0x3c: 'lt', 0x3e: 'le', 0x3a: 'seq', 0x38: 'sf'}


def s16(x):
    return x - 0x10000 if x & 0x8000 else x


def _cap(s, a):
    return s if len(s) < 160 else 'v@%x' % a


def mips_struct(code, lo, names=None):
    """structure summary of MIPS code at address lo. names: {addr: name} for jal targets."""
    names = names or {}
    n = len(code) // 4
    words = struct.unpack('<%dI' % n, code[:n * 4])
    val = {0: '0', 29: 'sp', 28: 'gp'}
    fval = {}
    st = dict(cond=0, loops=0, jtab=0, exits=0, calls=[], ctgt=[], tests=[], frame=0, size=n * 4)
    fc = [None]
    ncall = [0]
    pend = [None]  # deferred call clobber (after the delay slot)

    def v(r):
        return val.get(r, R[r] + '?')

    def fv(r):
        return fval.get(r, 'f%d?' % r)

    def setr(r, s):
        if r and r != 29:
            val[r] = s

    # epilogue: the last `jr ra`, walking back over sp loads / sp adjust / nops / moves into v0
    rets = [i for i, w in enumerate(words) if w == 0x03e00008]
    epi = None
    if rets:
        j = rets[-1]
        e = j
        while e > 0:
            w = words[e - 1]
            op, rs = w >> 26, (w >> 21) & 31
            if w == 0 or (op in LOADS and rs == 29) or (op in (0x09, 0x19) and rs == 29 and ((w >> 16) & 31) == 29):
                e -= 1
            else:
                break
        epi = lo + e * 4
    st['lguard'] = loop_guards(words, lo)
    entries = loop_entries(words, lo)
    for i, w in enumerate(words):
        a = lo + i * 4
        op, rs, rt, rd = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
        imm = w & 0xffff
        tgt = a + 4 + s16(imm) * 4
        key = None
        branch = False
        if op in (4, 5, 0x14, 0x15):
            branch = True
            if not (op == 4 and rs == 0 and rt == 0):
                key = ('eq',) + tuple(sorted((v(rs), v(rt))))
        elif op in (6, 7, 0x16, 0x17):
            branch, key = True, ('gt0', v(rs))
        elif op == 1 and rt in (0, 1, 2, 3, 16, 17, 18, 19):
            branch, key = True, ('lt0', v(rs))
        elif op == 17 and rs == 8:
            branch, key = True, fc[0] or ('fc?',)
        if branch:
            uncond = key is None
            if tgt <= a:
                st['loops'] += 1
                if key:
                    st['tests'].append((a, key, 'loop'))
            else:
                if not uncond:
                    st['cond'] += 1
                    st['tests'].append((a, key, 'entry' if a in entries else 'fwd'))
                if epi is not None and tgt >= epi and a < epi:
                    st['exits'] += 1
        elif op == 2 and epi is not None:  # j
            t = ((a + 4) & 0xf0000000) | ((w & 0x3ffffff) << 2)
            if t >= epi and a < epi:
                st['exits'] += 1
        elif op == 3:
            t = ((a + 4) & 0xf0000000) | ((w & 0x3ffffff) << 2)
            st['calls'].append(names.get(t, '%#x' % t))
            st['ctgt'].append(t)
            pend[0] = ('call', names.get(t, '%#x' % t))
        elif op == 0 and (w & 0x3f) == 8:
            if rs != 31:
                st['jtab'] += 1
        elif op == 0 and (w & 0x3f) == 9:
            st['calls'].append('(indirect)')
            pend[0] = ('call', 'ind')
        elif op in LOADS:
            nm = LOADS[op]
            s = _cap('%s[%s+%d]' % (nm, v(rs), s16(imm)), a)
            if op in (0x31, 0x35):
                fval[rt] = s
            else:
                setr(rt, s)
        elif op in STORES:
            pass
        elif op in (0x09, 0x19):
            if rs == 29 and rt == 29 and s16(imm) < 0:
                st['frame'] = -s16(imm)
            setr(rt, str(s16(imm)) if rs == 0 else _cap('(%s+%d)' % (v(rs), s16(imm)), a))
        elif op in (0x0c, 0x0d, 0x0e):
            setr(rt, _cap('(%s%s%#x)' % (v(rs), {0x0c: '&', 0x0d: '|', 0x0e: '^'}[op], imm), a))
        elif op in (0x0a, 0x0b):
            setr(rt, _cap('slt(%s,%d)' % (v(rs), s16(imm)), a))
        elif op == 0x0f:
            setr(rt, 'hi%#x' % imm)
        elif op == 0:
            f = w & 0x3f
            if w == 0:
                pass
            elif f in (0x21, 0x2d, 0x25) and rt == 0:
                setr(rd, v(rs))
            elif f in (0x21, 0x2d, 0x25) and rs == 0:
                setr(rd, v(rt))
            elif f in (0x00, 0x02, 0x03, 0x38, 0x3a, 0x3b, 0x3c, 0x3e, 0x3f):
                setr(rd, _cap('%s(%s,%d)' % (SPECIAL[f], v(rt), (w >> 6) & 31), a))
            elif f in SPECIAL and f not in (0x18, 0x1a, 0x1b):
                setr(rd, _cap('%s(%s,%s)' % (SPECIAL[f], v(rs), v(rt)), a))
            elif f not in (0x18, 0x1a, 0x1b, 0x08, 0x09, 0x0c, 0x0d, 0x0f):
                setr(rd, 'v@%x' % a)
        elif op == 17:
            fmt, ft, fs, fd = rs, rt, rd, (w >> 6) & 31
            f = w & 0x3f
            if fmt == 4:      # mtc1 rt -> fs
                fval[fs] = v(rt)
            elif fmt == 0:    # mfc1 fs -> rt
                setr(rt, fv(fs))
            elif fmt == 16 and f >= 0x30:
                fc[0] = ('fc', FCMP.get(f, '%#x' % f), fv(fs), fv(ft))
            elif fmt == 16 and f == 6:   # mov.s
                fval[fd] = fv(fs)
            elif fmt in (16, 20):
                fval[fd] = 'fv@%x' % a
        elif op == 0x1c and rt == 0 and (w & 0x3f) in (0x28, 0x29):   # MMI por/padd with $zero = move
            setr(rd, v(rs))
        elif op == 0x1c or op == 0x1a or op == 0x1b:   # other MMI / ldl / ldr: fresh
            setr(rd if op == 0x1c else rt, 'v@%x' % a)
        # call clobber after its delay slot
        if pend[0] and not (op == 3 or (op == 0 and (w & 0x3f) == 9)):
            ncall[0] += 1
            for r in CALLER_SAVED:
                val.pop(r, None)
            for r in range(20):
                fval.pop(r, None)
            val[2] = 'call%d:%s' % (ncall[0], pend[0][1])
            fval[0] = 'fcall%d' % ncall[0]
            pend[0] = None
    return finish(st)


def _branches(words, lo):
    out = []
    for i, w in enumerate(words):
        a = lo + i * 4
        op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
        tgt = a + 4 + s16(w & 0xffff) * 4
        if op in (4, 5, 0x14, 0x15, 6, 7, 0x16, 0x17) or (op == 1 and rt in (0, 1, 2, 3, 16, 17, 18, 19)) or \
                (op == 17 and rs == 8):
            out.append((a, tgt, not (op == 4 and rs == 0 and rt == 0)))
    return out


def loop_entries(words, lo):
    """MW's own entry test of a rotated loop: a forward conditional branch to just past a backward conditional
    branch whose target lies shortly after it. Not source evidence (each loop has one), so RETEST skips them."""
    br = _branches(words, lo)
    out = set()
    for g, t, c in br:
        if c and t > g and any(c2 and x + 8 == t and g < xt <= g + 0x40 for x, xt, c2 in br):
            out.add(g)
    return out


def loop_guards(words, lo):
    """PS2-LOOP-GUARD (ps2x2): MW emits a loop either rotated with its own entry test (cond branch past the loop,
    body, bottom test) or as `b bottom-test` + body + bottom test. A forward conditional branch that skips the
    loop AND is followed by the `b bottom-test` form duplicates the test MW itself would not emit: the source
    wrote `if (n > 0) { for (...) }` (0x4d4f40). Returns [(guard addr, loop body addr)]."""
    br = _branches(words, lo)
    out = []
    for b, t, cond in br:
        if cond or t <= b:
            continue
        body = b + 8
        back = [x for x, xt, c in br if c and xt == body and t <= x <= t + 0x40]
        if not back:
            continue
        end = back[0] + 8
        g = [x for x, xt, c in br if c and b - 0x30 <= x < b and xt >= end and xt <= end + 0x10]
        if g:
            out.append((g[-1], body))
    return out


def finish(st):
    by = {}
    for a, k, kind in st['tests']:
        by.setdefault(k, []).append((a, kind))
    rep = []
    for k, sites in by.items():
        fw = [a for a, kind in sites if kind == 'fwd']
        if len(fw) >= 2:
            rep.append((k, fw, any(kind == 'loop' for _, kind in sites)))
    # keys built only from constants / unknown-entry registers are linear-scan artefacts (a value set on another
    # path, a loop counter's start value): not source evidence
    rep = [r for r in rep if not all(_const(x) for x in r[0][1:])]
    rep.sort(key=lambda r: r[1][0])
    st['retest'] = rep
    st['nretest'] = sum(1 for r in rep if not r[2])
    return st


def _const(x):
    x = str(x)
    return bool(re.match(r'^[-+()0-9x,a-fhislt]*$', x)) and not re.search(r'\[|call|\?', x)


# ------------------------------------------------------------------------------------------------------------ x86
X86R = {'eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp', 'esp', 'al', 'ah', 'bl', 'cl', 'dl', 'ax', 'bx', 'cx', 'dx',
        'si', 'di', 'bh', 'ch', 'dh'}
FULL = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'cl': 'ecx', 'ch': 'ecx',
        'cx': 'ecx', 'dl': 'edx', 'dh': 'edx', 'dx': 'edx', 'si': 'esi', 'di': 'edi'}
JCC = {'je', 'jne', 'jz', 'jnz', 'jl', 'jle', 'jg', 'jge', 'jb', 'jbe', 'ja', 'jae', 'js', 'jns', 'jp', 'jnp', 'jo',
       'jno', 'jecxz'}


def x86_struct(insns, names=None):
    names = names or {}
    val = {}
    st = dict(cond=0, loops=0, jtab=0, exits=0, calls=[], ctgt=[], tests=[], frame=0,
              size=(insns[-1].address + insns[-1].size - insns[0].address) if insns else 0)
    flags = [None]
    ncall = [0]
    rets = [i.address for i in insns if i.mnemonic == 'ret']
    lo = insns[0].address if insns else 0

    def rv(o):
        o = o.strip()
        r = FULL.get(o, o)
        if r in X86R:
            return val.get(r, r + '?')
        m = re.search(r'\[([^\]]+)\]', o)
        if m:
            inner = m.group(1)
            for reg in sorted(X86R, key=len, reverse=True):
                inner = re.sub(r'\b%s\b' % reg, lambda _m, reg=reg: val.get(FULL.get(reg, reg), reg) if reg not in ('esp', 'ebp') else reg, inner)
            return 'm[%s]' % inner
        return o

    def wr(o, s):
        r = FULL.get(o.strip(), o.strip())
        if r in X86R:
            val[r] = s if len(s) < 160 else 'v@?'

    for ins in insns:
        mn, ops = ins.mnemonic, ins.op_str
        parts = [p.strip() for p in re.split(r',(?![^\[]*\])', ops)] if ops else []
        if mn in JCC:
            t = int(ops, 16) if re.match(r'0x[0-9a-f]+$', ops) else None
            k = flags[0] or ('flags?',)
            if t is not None and t <= ins.address:
                st['loops'] += 1
                st['tests'].append((ins.address, k, 'loop'))
            else:
                st['cond'] += 1
                st['tests'].append((ins.address, k, 'fwd'))
                if rets and t is not None and t > ins.address and _is_tail(insns, t):
                    st['exits'] += 1
        elif mn == 'jmp':
            t = int(ops, 16) if re.match(r'0x[0-9a-f]+$', ops) else None
            if t is None:
                st['jtab'] += 1
            elif t <= ins.address and t >= lo:
                st['loops'] += 1
            elif _is_tail(insns, t):
                st['exits'] += 1
        elif mn == 'call':
            t = int(ops, 16) if re.match(r'0x[0-9a-f]+$', ops) else None
            st['calls'].append(names.get(t, '%#x' % t) if t is not None else '(indirect)')
            st['ctgt'].append(t)
            ncall[0] += 1
            for r in ('eax', 'ecx', 'edx'):
                val.pop(r, None)
            val['eax'] = 'call%d' % ncall[0]
            flags[0] = None
        elif mn in ('cmp', 'test') and len(parts) == 2:
            a, b = rv(parts[0]), rv(parts[1])
            if mn == 'test' and a == b:
                flags[0] = ('eq', '0', a)
            elif mn == 'test':
                flags[0] = ('and', a, b)
            else:
                flags[0] = ('cmp', a, b)
        elif mn in ('fnstsw',):
            flags[0] = ('fpu', 'fcmp')
        elif mn in ('mov', 'movzx', 'movsx') and len(parts) == 2:
            wr(parts[0], rv(parts[1]))
        elif mn == 'lea' and len(parts) == 2:
            wr(parts[0], '&' + rv(parts[1]))
        elif mn == 'sub' and parts and parts[0] == 'esp':
            try:
                st['frame'] = int(parts[1], 0)
            except ValueError:
                pass
        elif mn == 'xor' and len(parts) == 2 and parts[0] == parts[1]:
            wr(parts[0], '0')
        elif parts:
            if mn in ('and', 'or', 'sub', 'add', 'dec', 'inc', 'neg', 'xor', 'shl', 'shr', 'sar'):
                s = '%s(%s)' % (mn, ','.join(rv(p) for p in parts))
                flags[0] = ('flags', s)
                wr(parts[0], s)
            elif mn not in ('push', 'fld', 'fstp', 'fst', 'fild', 'fistp', 'fmul', 'fadd', 'fsub', 'fdiv', 'fcomp',
                            'fcom', 'fxch', 'fchs', 'fabs', 'sahf'):
                wr(parts[0], 'v@%x' % ins.address)
    return finish(st)


def _is_tail(insns, t):
    """target t starts a run of pops / mov-esp / leave / ret (an epilogue)"""
    seen = False
    for ins in insns:
        if ins.address < t:
            continue
        if ins.mnemonic == 'ret':
            return True
        if ins.mnemonic in ('pop', 'leave') or (ins.mnemonic in ('add', 'mov') and ins.op_str.startswith('esp')) \
                or (ins.mnemonic == 'mov' and ins.op_str.startswith('eax')) or (ins.mnemonic == 'xor' and ins.op_str == 'eax, eax'):
            seen = True
            continue
        return False
    return seen


# ------------------------------------------------------------------------------------------------------------ io
def fmt(tag, st):
    rt = ' '.join('%s x%d%s' % (_k(k), len(s), '(loop)' if lp else '') for k, s, lp in st['retest'])
    lg = st.get('lguard')
    return '%-8s size %5d cond %3d loops %2d exits %2d jtab %d calls %3d frame %4d  RETEST %d%s%s' % (
        tag, st['size'], st['cond'], st['loops'], st['exits'], st['jtab'], len(st['calls']), st['frame'],
        st['nretest'], ('  [' + rt + ']') if rt else '',
        ('  LOOPGUARD %d [%s]' % (len(lg), ' '.join('%x' % g for g, _ in lg))) if lg else '')


def _k(k):
    return '%s(%s)' % (k[0], ','.join(str(x) for x in k[1:]))


class Ctx:
    def __init__(self, dbdir=None, build=None):
        self.db = dossier.Db(dossier.find_db(dbdir), build or os.path.join(ROOT, 'build'))
        self.pn = {a: f['name'] for a, f in self.db.P.items()}
        self.cn = {a: (f.get('name') or f.get('gname') or '%#x' % a) for a, f in self.db.C.items()}

    def ps2_code(self, f):
        return self.db.elf.read(f['addr'], f['size'])

    def ps2(self, f):
        return mips_struct(self.ps2_code(f), f['addr'], self.pn)

    def pc_orig(self, a):
        f = self.db.C.get(a)
        size = (f or {}).get('size') or 0x4000
        code = dossier.pe_read(self.db.exe, self.db.secs, a, size)
        ins = dossier.x86_insns(code, a)
        return x86_struct(_cut(ins, f is None), self.cn)

    def ours(self, a):
        r = self.db.our_func(a)
        if not r or not r[1]:
            return None, None
        code = dossier.pe_read(self.db.our_exe, self.db.our_secs, r[0], r[1])
        if not hasattr(self, 'r2o'):   # our address -> the original's name, so call lists compare
            self.r2o = {v[0]: self.cn.get(k, '%#x' % k) for k, v in self.db.ours.items()}
        return x86_struct(dossier.x86_insns(code, r[0]), self.r2o), r[2]


def _cut(ins, unknown_size):
    if not unknown_size:
        return ins
    out = []
    for i in ins:
        out.append(i)
        if i.mnemonic in ('ret', 'int3'):
            break
    return out


_EE_FPU = {0x18: 'adda.s', 0x19: 'suba.s', 0x1a: 'mula.s', 0x1c: 'madd.s', 0x1d: 'msub.s', 0x1e: 'madda.s',
           0x1f: 'msuba.s', 0x16: 'rsqrt.s', 0x28: 'max.s', 0x29: 'min.s'}
_GPR = ['zero', 'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7',
        's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 't8', 't9', 'k0', 'k1', 'gp', 'sp', 'fp', 'ra']


def ee_decode(w):
    """R5900-only encodings capstone (MIPS64) prints as .byte or as MSA/DSP noise (op82, 2026-12-14): the FPU
    accumulator ops (ACC = fs*ft; fd = ACC +- fs*ft), MMI `por` register moves, lq / sq. None = not EE-specific."""
    op = w >> 26
    rs, rt, rd, sa, fn = (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31, w & 63
    if op == 0x11 and rs == 0x10 and fn in _EE_FPU:
        name = _EE_FPU[fn]
        if name in ('madd.s', 'msub.s'):
            return name, '$f%d = ACC %s $f%d*$f%d' % (sa, '+' if name == 'madd.s' else '-', rd, rt)
        if name.endswith('a.s'):
            return name, 'ACC, $f%d, $f%d' % (rd, rt)
        return name, '$f%d, $f%d, $f%d' % (sa, rd, rt)
    if op == 0x1c and (fn, sa) in ((0x29, 0x12), (0x28, 0x18)):   # por / paddu.w with $zero = MW register move
        name = 'por' if fn == 0x29 else 'paddu.w'
        return ('move', '$%s, $%s' % (_GPR[rd], _GPR[rs])) if rt == 0 else (name, '$%s, $%s, $%s' % (_GPR[rd], _GPR[rs], _GPR[rt]))
    if op in (0x1e, 0x1f):
        return ('lq' if op == 0x1e else 'sq'), '$%s, %d($%s)' % (_GPR[rt], s16(w & 0xffff), _GPR[rs])
    return None


def listing(ctx, f):
    import capstone as cs
    md = cs.Cs(cs.CS_ARCH_MIPS, cs.CS_MODE_MIPS64 | cs.CS_MODE_LITTLE_ENDIAN)
    md.skipdata = True
    for ins in md.disasm(ctx.ps2_code(f), f['addr']):
        t = ''
        mn, ops = ins.mnemonic, ins.op_str
        if ins.size == 4:
            ee = ee_decode(int.from_bytes(bytes(ins.bytes), 'little'))
            if ee:
                mn, ops = ee
        if mn == 'jal':
            try:
                t = ctx.pn.get(int(ops, 0), '')
            except ValueError:
                pass
        print('  %x %-8s %s %s' % (ins.address, mn, ops, t))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('q')
    ap.add_argument('--struct', action='store_true')
    ap.add_argument('--pc', action='store_true')
    ap.add_argument('--db')
    a = ap.parse_args()
    ctx = Ctx(a.db)
    fs, pcaddr = [], None
    if re.match(r'0x[0-9a-fA-F]+$', a.q):
        pcaddr = int(a.q, 16)
        p = ctx.db.pc2ps.get(pcaddr)
        if not p:
            sys.exit('no PS2 pair for %#x' % pcaddr)
        fs = [ctx.db.P[p['ps2']]]
        print('%#x %s <-> PS2 (%s %s)' % (pcaddr, ctx.cn.get(pcaddr, ''), p['band'], p.get('ev', '')))
    else:
        fs = [f for f in ctx.db.P.values() if a.q in f['name']]
    for f in fs:
        print('== %#x %d %s  [%s]' % (f['addr'], f['size'], f['name'], f.get('file', '')))
        if not a.struct:
            listing(ctx, f)
        print(fmt('PS2', ctx.ps2(f)))
    if pcaddr and a.pc:
        print(fmt('PC orig', ctx.pc_orig(pcaddr)))
        s, sc = ctx.ours(pcaddr)
        if s:
            print(fmt('ours', s) + '  (%.2f%%)' % (100 * (sc or 0)))


if __name__ == '__main__':
    main()
