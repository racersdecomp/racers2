"""x87 expression audit: does our compiled function compute the same floating-point expressions, in the same
ASSOCIATION, as the original? (rt5)

The game runs with the x87 in 24-bit precision (D3D8 without FPU_PRESERVE; control word 0x007f), so spills and
operand order of a commutative op never change a result; what does is the grouping of sums/products, an operation
the other side does not have, another constant, sqrt via a call instead of fsqrt, etc. Both sides are interpreted
symbolically (x87 stack + general registers + stack slots, straight-line in address order, jump targets restore the
state at the jump), every float store / compare / fistp becomes an event with a canonical expression string
(commutative children sorted, associativity kept), and the multisets are compared.

usage:
  python tools/fporder.py 0x44b3d0 [0x...]      # report events only in the original / only in ours
  python tools/fporder.py --all [--min-sim 0] [--list FILE]   # every non-100% function of build/reccmp.json
  options: --show (print every event of both sides), --build DIR (default build)
Leaves: m(BASE+off) memory (BASE = this/argN/ld(...)), c(value) constant from read-only data, g global,
call (a call's st0 result), out (a stack slot a call may have written), arg-N, ?  (unknown).

Leaf identity (chk1): every function is interpreted twice. The first pass keeps the old loose labels (m(0x4): offset
only); the second keeps the whole base (m(arg1+0x4), m(m(this+0x8)+0x4), g(0x6e0f30) = the global's ORIGINAL address,
ours mapped through the .map file's g_unk0x<addr> names) and, per event, is paired with the first by position. An event
whose TREE SHAPE the other side also computes is "label noise" only when a relabelling exists that keeps constants,
globals, parameters and register-relative leaves with a resolvable base (this / argN / global, also through loaded
pointers) IDENTICAL; leaves with an unresolvable base (call results, merges, unknown registers) still match by offset
order as before. That catches e.g. (cy*s1 + cz*s2) + cx*s0 vs (cz*s2 + cx*s0) + cy*s1 when cx, s0 and v0.x are all
"offset 0" of different objects. --noleaves turns it off (old behaviour).
"""
import sys, os, re, json, struct, argparse, functools
import builddir
from collections import Counter
import capstone
import pefile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


class Image:
    def __init__(self, path):
        self.pe = pefile.PE(path, fast_load=True)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.data = self.pe.__data__
        self.secs = []
        for s in self.pe.sections:
            name = s.Name.rstrip(b'\0').decode(errors='replace')
            self.secs.append((self.base + s.VirtualAddress, max(s.Misc_VirtualSize, s.SizeOfRawData),
                              s.PointerToRawData, s.SizeOfRawData, name, s.Characteristics))

    def sec(self, va):
        for s in self.secs:
            if s[0] <= va < s[0] + s[1]:
                return s
        return None

    def read(self, va, n):
        s = self.sec(va)
        if not s:
            return None
        off = va - s[0]
        if off + n > s[3]:
            return None
        return bytes(self.data[s[2] + off:s[2] + off + n])

    def readonly(self, va):
        s = self.sec(va)
        return s is not None and not (s[5] & 0x80000000) and not (s[5] & 0x20000000)  # not writable, not code


class ObjImage:
    """One COFF .obj laid out at fake addresses (section i at 0x10000000 + i * 0x100000), DIR32 relocations
    applied, so a function can be interpreted like one in an exe. Externals are unmapped (leaf g)."""
    def __init__(self, path):
        d = open(path, 'rb').read()
        machine, nsect, _ts, symptr, nsym, optsize, _ch = struct.unpack_from('<HHIIIHH', d, 0)
        strtab = symptr + nsym * 18
        def sname(raw):
            if raw[:4] == b'\0\0\0\0':
                off = struct.unpack_from('<I', raw, 4)[0]
                return d[strtab + off:d.index(b'\0', strtab + off)].decode('latin-1')
            return raw.rstrip(b'\0').decode('latin-1')
        self.secs = []
        for i in range(nsect):
            o = 20 + optsize + i * 40
            name = d[o:o + 8]
            vsize, va, rsize, rptr, relptr, _ln, nrel, _nl, ch = struct.unpack_from('<IIIIIIHHI', d, o + 8)
            self.secs.append({'name': name.rstrip(b'\0').decode('latin-1'), 'data': bytearray(d[rptr:rptr + rsize])
                              if rptr else bytearray(rsize), 'relptr': relptr, 'nrel': nrel, 'ch': ch,
                              'base': 0x10000000 + i * 0x100000})
        self.syms = []
        i = 0
        while i < nsym:
            o = symptr + i * 18
            name = sname(d[o:o + 8])
            value, secno, typ, cls, naux = struct.unpack_from('<IhHBB', d, o + 8)
            self.syms.append((name, value, secno, cls))
            for _ in range(naux):
                self.syms.append(None)
            i += 1 + naux
        for sec in self.secs:
            for k in range(sec['nrel']):
                o = sec['relptr'] + k * 10
                roff, symi, rtype = struct.unpack_from('<IIH', d, o)
                sym = self.syms[symi]
                if rtype == 6 and sym:  # DIR32
                    tgt = (self.secs[sym[2] - 1]['base'] + sym[1]) if sym[2] > 0 else 0x0f000000 + symi * 16
                    add = struct.unpack_from('<I', sec['data'], roff)[0]
                    struct.pack_into('<I', sec['data'], roff, (tgt + add) & 0xffffffff)
        self.base = 0

    def find(self, sub):
        for sy in self.syms:
            if sy and sy[2] > 0 and sub in sy[0] and self.secs[sy[2] - 1]['ch'] & 0x20:
                sec = self.secs[sy[2] - 1]
                return sec['base'] + sy[1], len(sec['data']) - sy[1], sy[0]
        return None

    def sec(self, va):
        for s in self.secs:
            if s['base'] <= va < s['base'] + len(s['data']):
                return s
        return None

    def read(self, va, n):
        s = self.sec(va)
        if not s:
            return None
        off = va - s['base']
        return bytes(s['data'][off:off + n]) if off + n <= len(s['data']) else bytes(s['data'][off:])

    def readonly(self, va):
        s = self.sec(va)
        return s is not None and not (s['ch'] & 0x80000000) and not (s['ch'] & 0x20)


MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
MD.detail = True


def disasm_func(img, va, limit=0x8000):
    """From the function start to the ret that follows the furthest forward jump target."""
    raw = img.read(va, limit) or b''
    out = []
    maxt = va
    for ins in MD.disasm(raw, va):
        out.append(ins)
        if ins.mnemonic.startswith('j') and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
            maxt = max(maxt, ins.operands[0].imm)
        if ins.mnemonic in ('ret', 'retn') and ins.address >= maxt:
            break
        if ins.mnemonic == 'jmp' and ins.address >= maxt and ins.operands and                 ins.operands[0].type != capstone.x86.X86_OP_IMM:
            break  # tail jump through a table / register at the end
    return out


def disasm(img, va, count):
    raw = img.read(va, 16 * count + 16) or b''
    out = []
    for ins in MD.disasm(raw, va):
        out.append(ins)
        if len(out) >= count:
            break
    return out


def fmtnum(v):
    if v != v:
        return 'nan'
    r = repr(float(v))
    return r[:-2] if r.endswith('.0') else r


COMM = {'+', '*'}
FULL = False  # --full: also list events that follow from an inner difference
OUTIDX = True  # out-parameter slots named by element (out0/out1/out2)
SHAPE = True  # compare by tree shape (leaf labels ignored); --labels turns this off
PHI = False  # --phi: joins keep their inputs (see Interp.phi)
LOOSE = True  # memory leaves by offset only (base pointer tracking differs too often between the two sides)


def immval(imm):
    imm &= 0xffffffff
    if imm == 0:
        return 'c(0)'
    if imm > 0x00800000 and (imm & 0x7f800000) not in (0, 0x7f800000):
        f = struct.unpack('<f', struct.pack('<I', imm))[0]
        if 1e-6 < abs(f) < 1e9:
            return 'c(%s)' % fmtnum(f)  # a float literal moved / pushed as an integer
    return 'i%d' % imm


def node(op, *kids):
    if op in COMM:
        kids = tuple(sorted(kids))
    return '%s(%s)' % (op, ','.join(kids))


class Interp:
    def __init__(self, img, ins_list, name, gmap=None):
        self.img = img
        self.ins = ins_list
        self.name = name
        self.events = []
        self.gmap = gmap  # (strict pass) callable: this image's address -> original address or None

    def gname(self, va):
        """label of a writable global: 'g' in the loose pass, g(0xORIGINAL) (or g(?) when ours has no pairing) in the strict one"""
        if LOOSE:
            return 'g'
        va &= 0xffffffff
        if self.gmap is not None:
            va = self.gmap(va)
            if va is None:
                return 'g(?)'
        return 'g(%#x)' % va

    # --- symbolic machine state ---
    def fresh(self):
        return {'st': [], 'reg': {'ecx': 'this', 'esp': ('esp', 0)}, 'slot': {}, 'mem': {}, 'taken': set(), 'esp': 0,
                'pending': False}

    @staticmethod
    def copy(s):
        return {'st': list(s['st']), 'reg': dict(s['reg']), 'slot': dict(s['slot']), 'mem': dict(s['mem']), 'taken': set(s['taken']),
                'esp': s['esp'], 'pending': s['pending']}

    @staticmethod
    def merge(s, t):
        """Join of the fall-through state and a jump's state: values that differ become 'phi'."""
        m = Interp.copy(s)
        if len(s['st']) == len(t['st']):
            m['st'] = [x if x == y else Interp.phi(x, y) for x, y in zip(s['st'], t['st'])]
        for k in set(s['slot']) | set(t['slot']):
            if s['slot'].get(k) != t['slot'].get(k):
                m['slot'][k] = Interp.phi(s['slot'].get(k), t['slot'].get(k))
        for k in set(s['mem']) | set(t['mem']):
            if s['mem'].get(k) != t['mem'].get(k):
                m['mem'].pop(k, None)
        for k in set(s['reg']) | set(t['reg']):
            if s['reg'].get(k) != t['reg'].get(k):
                m['reg'][k] = 'phi'
        return m

    @staticmethod
    def phi(x, y):
        """(rt6) --phi: a join keeps its two inputs (short ones), so a sum over loop-carried values (phi leaves)
        still shows its grouping: plain 'phi' made sum.x / sum.y / sum.z indistinguishable (0x443cd0)."""
        if not PHI or x is None or y is None or not isinstance(x, str) or not isinstance(y, str):
            return 'phi'
        if 'phi' in x or 'phi' in y or len(x) + len(y) > 160:
            return 'phi'
        return 'phi{%s}' % '|'.join(sorted((x, y)))

    def regval(self, s, r):
        r = {'cx': 'ecx', 'cl': 'ecx', 'ax': 'eax', 'al': 'eax', 'dx': 'edx', 'dl': 'edx'}.get(r, r)
        if r == 'esp':
            return ('esp', s['esp'])
        return s['reg'].get(r, '?' + r)

    def memkey(self, s, ins, op):
        """Symbolic address of a memory operand: ('stk', off) | ('abs', va) | ('m', basestr, off)"""
        m = op.mem
        base = ins.reg_name(m.base) if m.base else None
        index = ins.reg_name(m.index) if m.index else None
        disp = m.disp
        if base is None and index is None:
            return ('abs', disp & 0xffffffff)
        if index is not None:
            b = self.regval(s, base) if base else ''
            return ('m', 'idx(%s)' % (b if isinstance(b, str) else 'stk'), disp)
        b = self.regval(s, base)
        if isinstance(b, tuple) and b[0] == 'esp':
            return ('stk', b[1] + disp)
        if isinstance(b, tuple) and b[0] == 'ptr':  # pointer = base + const
            return ('m', b[1], b[2] + disp)
        return ('m', b, disp)

    def leaf_of_mem(self, s, key, size=4, isfloat=True):
        if key[0] == 'stk':
            v = s['slot'].get(key[1])
            if v is not None:
                return v
            if key[1] > 0:
                return 'arg%d' % ((key[1] - 4) // 4)
            return 'out' if key[1] in s['taken'] or True else '?'
        if key[0] == 'abs':
            va = key[1]
            if self.img.readonly(va):
                b = self.img.read(va, size)
                if b and isfloat:
                    if size == 4:
                        return 'c(%s)' % fmtnum(struct.unpack('<f', b)[0])
                    if size == 8:
                        return 'c(%s)' % fmtnum(struct.unpack('<d', b)[0])
                    if size == 10:
                        return 'c(x80)'
            return self.gname(va)
        name = 'm(%s+%#x)' % (key[1] if isinstance(key[1], str) else '?', key[2])
        if name in s['mem']:
            return s['mem'][name]  # a member stored earlier in the function (no call in between)
        if LOOSE:
            return 'm(%#x)' % key[2]
        return name

    def operand_val(self, s, ins, op, isfloat=True):
        if op.type == capstone.x86.X86_OP_MEM:
            return self.leaf_of_mem(s, self.memkey(s, ins, op), op.size, isfloat)
        if op.type == capstone.x86.X86_OP_IMM:
            return 'i%d' % op.imm
        if op.type == capstone.x86.X86_OP_REG:
            v = self.regval(s, ins.reg_name(op.reg))
            return v if isinstance(v, str) else '?'
        return '?'

    def st(self, s, i):
        while len(s['st']) <= i:
            # reading below the stack: a call's float result (or state lost at a merge)
            s['st'].append('call' if s['pending'] else '?st')
        return s['st'][-1 - i]

    def setst(self, s, i, v):
        self.st(s, i)
        s['st'][-1 - i] = v

    def push(self, s, v):
        s['st'].append(v)

    def pop(self, s):
        self.st(s, 0)
        return s['st'].pop()

    def store(self, s, ins, op, v, kind):
        key = self.memkey(s, ins, op)
        if key[0] == 'stk':
            s['slot'][key[1]] = v
            # a store into the outgoing-argument area just below esp is an argument
            if key[1] < s['esp'] + 8 and key[1] >= s['esp']:
                self.ev(ins, 'arg', v)
            else:
                self.ev(ins, 'loc', v)
        else:
            name = 'm(%s+%#x)' % (key[1] if isinstance(key[1], str) else '?', key[2]) if key[0] == 'm' else self.gname(key[1])
            self.ev(ins, kind + ':' + ('m(%#x)' % key[2] if LOOSE and key[0] == 'm' else name), v)
            if key[0] == 'm':
                s['mem'][name] = v

    def ev(self, ins, kind, v):
        if v in ('?st', '?') or v.startswith('i') or v.startswith('?'):
            return
        if not any(o in v for o in ('+(', '*(', '-(', '/(', 'sqrt', 'neg', 'abs', 'sin', 'cos', 'atan', 'int(')):
            kind = 'copy'  # a plain copy of a leaf: not interesting
            return
        self.events.append((kind, v, ins.address))

    def run(self):
        targets = {}
        s = self.fresh()
        dead = False
        for n, ins in enumerate(self.ins):
            a = ins.address
            self.next_ins = self.ins[n + 1] if n + 1 < len(self.ins) else None
            if a in targets:
                if dead:
                    s = self.copy(targets[a])
                else:
                    s = self.merge(s, targets[a])
                dead = False
            elif dead:
                s = self.copy(s)  # reached only by a backward jump or a jump table: keep registers / slots
                s['st'] = []
                dead = False
            mn = ins.mnemonic
            ops = ins.operands
            try:
                self.step(s, ins, mn, ops)
            except Exception as e:  # keep going; record nothing for this instruction
                pass
            if mn.startswith('j'):
                if ops and ops[0].type == capstone.x86.X86_OP_IMM:
                    t = ops[0].imm
                    if t > a and t not in targets:
                        targets[t] = self.copy(s)
                if mn == 'jmp':
                    dead = True
            elif mn in ('ret', 'retn'):
                dead = True
        return self.events

    def step(self, s, ins, mn, ops):
        X = capstone.x86
        if mn.startswith('f'):
            s['pending'] = s['pending'] if mn in ('fxch',) else s['pending']
            self.fstep(s, ins, mn, ops)
            if mn not in ('fxch', 'fnstsw', 'fstsw', 'wait'):
                s['pending'] = False
            return
        if mn == 'call':
            # cdecl/thiscall: eax/ecx/edx clobbered; stack slots whose address was taken may have been written.
            # Callee-cleaned (thiscall/stdcall) unless the caller adds to esp right after the call.
            nxt = self.next_ins
            cdecl = nxt is not None and nxt.mnemonic == 'add' and nxt.op_str.startswith('esp,')
            if not cdecl and s.get('argbase') is not None:
                s['esp'] = s['argbase']
            s['argbase'] = None
            for r in ('eax', 'ecx', 'edx'):
                s['reg'][r] = 'callret'
            for k in list(s['slot']):
                bases = [t for t in s['taken'] if 0 <= k - t < 0x30]
                if bases:
                    # the element of the out-parameter (x / y / z ...) keeps the grouping visible
                    s['slot'][k] = 'out%d' % ((k - max(bases)) // 4) if OUTIDX else 'out'
            s['mem'] = {}
            s['st'] = []
            s['pending'] = True
            return
        s['pending'] = s['pending'] and mn in ('mov', 'lea', 'push', 'add', 'pop', 'test', 'cmp')
        if mn == 'push':
            if s.get('argbase') is None:
                s['argbase'] = s['esp']
            s['esp'] -= 4
            v = self.operand_val(s, ins, ops[0], False)
            if ops[0].type == X.X86_OP_IMM:
                v = immval(ops[0].imm)
            if not isinstance(v, str):
                v = '?'
            s['slot'][s['esp']] = v
            return
        if mn == 'pop':
            v = s['slot'].get(s['esp'], '?')
            s['esp'] += 4
            if ops[0].type == X.X86_OP_REG:
                s['reg'][ins.reg_name(ops[0].reg)] = v
            return
        if mn in ('sub', 'add') and ops[0].type == X.X86_OP_REG and ins.reg_name(ops[0].reg) == 'esp':
            if ops[1].type == X.X86_OP_IMM:
                s['esp'] += -ops[1].imm if mn == 'sub' else ops[1].imm
            return
        if mn == 'mov' and len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG                 and ins.reg_name(ops[1].reg) == 'esp':
            s['reg'][ins.reg_name(ops[0].reg)] = ('esp', s['esp'])  # frame pointer
            return
        if mn == 'mov' and len(ops) == 2:
            src = ops[1]
            if src.type == X.X86_OP_MEM:
                key = self.memkey(s, ins, src)
                if key[0] == 'stk':
                    v = s['slot'].get(key[1], 'out' if key[1] < 0 else 'arg%d' % ((key[1] - 4) // 4))
                elif key[0] == 'abs':
                    v = self.leaf_of_mem(s, key, src.size, src.size == 4)
                    if v.startswith('c(') and src.size == 4:
                        pass  # a float constant copied through an integer register
                    else:
                        v = self.gname(key[1])
                else:
                    # pointer loads: name them ld(base+off) so later member accesses are comparable
                    v = self.leaf_of_mem(s, key, 4, False) if src.size == 4 else '?'
            elif src.type == X.X86_OP_IMM:
                v = immval(src.imm) if ops[0].size == 4 else 'i%d' % src.imm
            else:
                v = self.regval(s, ins.reg_name(src.reg))
                if isinstance(v, tuple):
                    pass
            dst = ops[0]
            if dst.type == X.X86_OP_REG:
                s['reg'][ins.reg_name(dst.reg)] = v
            elif dst.type == X.X86_OP_MEM:
                key = self.memkey(s, ins, dst)
                if key[0] == 'stk':
                    s['slot'][key[1]] = v if isinstance(v, str) else '?'
            return
        if mn == 'lea' and ops[0].type == X.X86_OP_REG:
            key = self.memkey(s, ins, ops[1])
            r = ins.reg_name(ops[0].reg)
            if key[0] == 'stk':
                s['reg'][r] = ('esp', key[1])
                s['taken'].add(key[1])
            elif key[0] == 'm':
                s['reg'][r] = ('ptr', key[1] if isinstance(key[1], str) else '?', key[2])
            else:
                s['reg'][r] = self.gname(key[1])
            return
        if mn in ('add', 'sub') and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_IMM:
            r = ins.reg_name(ops[0].reg)
            v = s['reg'].get(r, '?' + r)
            d = ops[1].imm if mn == 'add' else -ops[1].imm
            if isinstance(v, tuple) and v[0] == 'esp':
                s['reg'][r] = ('esp', v[1] + d)
            elif isinstance(v, tuple) and v[0] == 'ptr':
                s['reg'][r] = ('ptr', v[1], v[2] + d)
            elif isinstance(v, str):
                s['reg'][r] = ('ptr', v, d)
            return
        if mn == 'and' and len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_IMM                 and ops[1].imm & 0xffffffff == 0x7fffffff:
            # (rt6) integer fabs of a float moved through a register (FUN_inline_Abs): keep the expression
            r = ins.reg_name(ops[0].reg)
            v = s['reg'].get(r, '?')
            s['reg'][r] = 'abs(%s)' % v if isinstance(v, str) and not v.startswith('?') else '?'
            return
        if mn == 'xor' and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg:
            s['reg'][ins.reg_name(ops[0].reg)] = 'c(0)'
            return
        if mn in ('and', 'xor') and len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_IMM                 and (ops[1].imm & 0xffffffff) in (0x7fffffff, 0x80000000):
            # float sign bit tricks on a value moved through an integer register: fabs / fchs
            r = ins.reg_name(ops[0].reg)
            v = s['reg'].get(r)
            if isinstance(v, str) and any(o in v for o in ('+(', '*(', '-(', '/(', 'sqrt', 'call', 'm(', 'arg', 'out', 'phi')):
                nv = 'abs(%s)' % v if (ops[1].imm & 0xffffffff) == 0x7fffffff and mn == 'and' else (
                    'neg(%s)' % v if mn == 'xor' else None)
                if nv:
                    s['reg'][r] = nv
                    return
        if mn in ('rep movsd',) or mn.startswith('rep'):
            return
        # any other instruction writing a general register: unknown value
        if ops and ops[0].type == X.X86_OP_REG and mn not in ('cmp', 'test', 'push'):
            s['reg'][ins.reg_name(ops[0].reg)] = '?'
        elif ops and ops[0].type == X.X86_OP_MEM and mn not in ('cmp', 'test'):
            key = self.memkey(s, ins, ops[0])
            if key[0] == 'stk':
                s['slot'][key[1]] = '?'

    def fstep(self, s, ins, mn, ops):
        X = capstone.x86
        sti = lambda o: ins.reg_name(o.reg)

        def regidx(o):
            n = ins.reg_name(o.reg)
            m = re.match(r'st\(?(\d)\)?', n)
            return int(m.group(1)) if m else 0

        def memv(o, isint=False):
            v = self.operand_val(s, ins, o, True)
            return 'int(%s)' % v if isint else v

        if mn in ('fld', 'fild'):
            if ops[0].type == X.X86_OP_REG:
                self.push(s, self.st(s, regidx(ops[0])))
            else:
                self.push(s, memv(ops[0], mn == 'fild'))
            return
        if mn == 'fldz':
            return self.push(s, 'c(0)')
        if mn == 'fld1':
            return self.push(s, 'c(1)')
        if mn == 'fldpi':
            return self.push(s, 'c(pi)')
        if mn in ('fst', 'fstp', 'fistp', 'fist'):
            v = self.st(s, 0)
            if mn.startswith('fi'):
                v = 'toint(%s)' % v
            if ops[0].type == X.X86_OP_REG:
                self.setst(s, regidx(ops[0]), v)
            else:
                self.store(s, ins, ops[0], v, 'st')
            if mn.endswith('p'):
                self.pop(s)
            return
        if mn == 'fxch':
            i = regidx(ops[-1]) if ops else 1
            a, b = self.st(s, 0), self.st(s, i)
            self.setst(s, 0, b)
            self.setst(s, i, a)
            return
        if mn in ('fchs', 'fabs', 'fsqrt', 'fsin', 'fcos', 'frndint'):
            f = {'fchs': 'neg', 'fabs': 'abs', 'fsqrt': 'sqrt', 'fsin': 'sin', 'fcos': 'cos', 'frndint': 'rnd'}[mn]
            self.setst(s, 0, '%s(%s)' % (f, self.st(s, 0)))
            return
        if mn == 'fpatan':
            v = 'atan(%s,%s)' % (self.st(s, 1), self.st(s, 0))
            self.pop(s)
            self.setst(s, 0, v)
            return
        if mn in ('fcom', 'fcomp', 'fcompp', 'fucom', 'fucomp', 'fucompp', 'ficom', 'ficomp', 'ftst'):
            a = self.st(s, 0)
            if mn == 'ftst':
                b = 'c(0)'
            elif not ops:
                b = self.st(s, 1)
            elif ops[0].type == X.X86_OP_REG:
                b = self.st(s, regidx(ops[0]))
            else:
                b = memv(ops[0], mn.startswith('fi'))
            if not (a.startswith('?') and b.startswith('?')):
                self.events.append(('cmp', 'cmp(%s)' % ','.join(sorted((a, b))), ins.address))
            n = 2 if mn.endswith('pp') else (1 if mn.endswith('p') else 0)
            for _ in range(n):
                self.pop(s)
            return
        arith = {'fadd': '+', 'fmul': '*', 'fsub': '-', 'fdiv': '/', 'fsubr': '-r', 'fdivr': '/r',
                 'fiadd': '+', 'fimul': '*', 'fisub': '-', 'fidiv': '/', 'fisubr': '-r', 'fidivr': '/r'}
        base = mn[:-1] if mn.endswith('p') and mn[:-1] in arith else mn
        if base in arith:
            op = arith[base]
            popit = mn.endswith('p') and base == mn[:-1]

            def comb(dst, src):
                if op == '-r':
                    return node('-', src, dst)
                if op == '/r':
                    return node('/', src, dst)
                return node(op, dst, src)

            if len(ops) == 1 and ops[0].type == X.X86_OP_MEM:
                self.setst(s, 0, comb(self.st(s, 0), memv(ops[0], base.startswith('fi'))))
                return
            if len(ops) == 0:  # faddp = faddp st(1), st(0)
                d, srci = 1, 0
            elif len(ops) == 1:  # fmul st(i): st0 = st0 op st(i); fmulp st(i): st(i) = st(i) op st0
                if popit:
                    d, srci = regidx(ops[0]), 0
                else:
                    d, srci = 0, regidx(ops[0])
            else:
                d, srci = regidx(ops[0]), regidx(ops[1])
            # capstone prints "fsubp st(1)" for DE E9 = st(1) = st(1) - st(0) (Intel semantics: fsubp st(i), st)
            self.setst(s, d, comb(self.st(s, d), self.st(s, srci)))
            if popit:
                self.pop(s)
            return
        if mn in ('fnstsw', 'fstsw', 'fnstcw', 'fldcw', 'wait', 'fwait', 'fnclex', 'ffree', 'fincstp', 'fdecstp'):
            return
        # unknown x87 instruction: lose the stack
        s['st'] = []


LEAFOPS = ('c', 'm', 'g', 'ld', 'arg', 'out')


def _parse(t, i=0):
    """expression string -> nested tuple; leaves are strings"""
    j = i
    while j < len(t) and t[j] not in '(),':
        j += 1
    name = t[i:j]
    if j < len(t) and t[j] == '(':
        if name in LEAFOPS:  # c(1.5) / m(0x4) / g(...): one atom
            depth, k = 0, j
            while True:
                if t[k] == '(':
                    depth += 1
                elif t[k] == ')':
                    depth -= 1
                    if depth == 0:
                        break
                k += 1
            return t[i:k + 1], k + 1
        kids = []
        j += 1
        while True:
            kid, j = _parse(t, j)
            kids.append(kid)
            if t[j] == ',':
                j += 1
                continue
            return (name, tuple(kids)), j + 1  # t[j] == ')'
    return name, j


_SUMTERMS = {}


def _isp2(v):
    import math
    return v != 0 and v == v and abs(v) != float('inf') and math.frexp(abs(v))[0] == 0.5


def _mat(core, neg, e):
    """(core, sign, power-of-two exponent) back to a string"""
    if core == 'C':
        v = (-1.0 if neg else 1.0) * (2.0 ** e)
        return 'c(%s)' % fmtnum(v)
    if core.startswith('c(') and not core.startswith('c(-'):
        try:
            return 'c(%s)' % fmtnum((-1.0 if neg else 1.0) * float(core[2:-1]) * (2.0 ** e))
        except ValueError:
            pass
    if e:
        core = '^%d(%s)' % (e, core)
    return 'n(%s)' % core if neg else core


@functools.lru_cache(maxsize=None)
def _canon(n):
    """-> (core, neg, e): value = (-1)^neg * 2^e * core. Exact identities only: negation, scaling by a power of two,
    a - b = a + (-b), (-a)*b = -(a*b), 2^k*(a*b) = (2^k*a)*b."""
    if isinstance(n, str):
        if n.startswith('c('):
            try:
                v = float(n[2:-1])
            except ValueError:
                return n, 0, 0
            if _isp2(v):
                import math
                m, ex = math.frexp(abs(v))
                return 'C', 1 if v < 0 else 0, ex - 1
            return 'c(%s)' % fmtnum(abs(v)), 1 if v < 0 else 0, 0
        if n.startswith('out') or n == 'phi':
            return 'o', 0, 0  # a stack slot a call may have written / a merge of branch values: value unknown to the tool
        return ('?' if n.startswith('?') else 'x'), 0, 0
    op, kids = n
    if op == 'neg' and len(kids) == 1:
        c, ng, e = _canon(kids[0])
        if c in _SUMTERMS and e == 0:  # -(a + b) = (-a) + (-b), exact
            terms = [(tc, tn ^ 1 ^ ng, te) for tc, tn, te in _SUMTERMS[c]]
            m = sorted(_mat(*t) for t in terms)
            core = '+(%s)' % ','.join(m)
            _SUMTERMS[core] = terms
            return core, 0, 0
        return c, ng ^ 1, e
    cs = [_canon(k) for k in kids]
    if op in ('+', '-'):
        terms = []
        for i, (c, ng, e) in enumerate(cs):
            terms.append(_mat(c, ng ^ (1 if (op == '-' and i == 1) else 0), e))
        terms.sort()
        core = '+(%s)' % ','.join(terms)
        _SUMTERMS[core] = [(c, ng ^ (1 if (op == '-' and i == 1) else 0), e) for i, (c, ng, e) in enumerate(cs)]
        return core, 0, 0
    if op == '*':
        ng, e, cores = 0, 0, []
        for c, n_, e_ in cs:
            ng ^= n_
            e += e_
            if c != 'C':
                cores.append(c)
        if not cores:
            return 'C', ng, e
        cores.sort()
        return (cores[0] if len(cores) == 1 else '*(%s)' % ','.join(cores)), ng, e
    if op == '/' and len(cs) == 2:
        (ca, na, ea), (cb, nb, eb) = cs
        if cb == 'C':
            return ca, na ^ nb, ea - eb
        return '/(%s,%s)' % (ca, cb), na ^ nb, ea - eb
    if op == 'abs' and len(cs) == 1:
        c, ng, e = cs[0]
        return 'abs(%s)' % c, 0, e
    ms = [_mat(*c) for c in cs]
    if op == 'cmp':
        ms.sort()
        # compare of a signed value against 0 / of two scaled values: scale and sign do not matter for the shape
    return '%s(%s)' % (op, ','.join(ms)), 0, 0


@functools.lru_cache(maxsize=None)
def shape(v):
    """canonical TREE SHAPE of an expression string: every leaf but constants is x; commutative children are
    sorted; negation, powers of two and a - b = a + (-b) are normalised (all exact in IEEE, so they cannot change a
    result); grouping of sums / products is kept. Same shape = same arithmetic whatever the leaves are called (a
    stack slot read as out0 / m(0x0), the same field through another base, a forwarded value)."""
    try:
        tree, _ = _parse(v)
        return _mat(*_canon(tree))
    except Exception:
        return v


@functools.lru_cache(maxsize=None)
def _ptree(sh_):
    return _parse(sh_)[0]


@functools.lru_cache(maxsize=None)
def wmatch(pat, t):
    """does shape t match shape pat, where a leaf o in pat stands for any sub-expression (commutative operators:
    children in any order)"""
    import itertools

    def m(p, x):
        if p == 'o':
            return True
        if isinstance(p, str) or isinstance(x, str):
            return p == x
        if p[0] != x[0] or len(p[1]) != len(x[1]):
            return False
        if p[0] in COMM or p[0] == 'cmp':
            return any(all(m(a, b) for a, b in zip(p[1], perm)) for perm in itertools.permutations(x[1]))
        return all(m(a, b) for a, b in zip(p[1], x[1]))
    try:
        return m(_ptree(pat), _ptree(t))
    except Exception:
        return False


def _rawshape(n):
    if isinstance(n, str):
        return n if n.startswith('c(') else 'x'
    ks = [_rawshape(k) for k in n[1]]
    if n[0] in COMM or n[0] == 'cmp':
        ks.sort()
    return '%s(%s)' % (n[0], ','.join(ks))


def _moff(label):
    m = re.match(r'm\((-?0x[0-9a-f]+|-?[0-9]+)\)$', label)
    return int(m.group(1), 16) if m and 'x' in m.group(1) else (int(m.group(1)) if m else None)


def _gen(a, b, mp):
    """all consistent leaf mappings (orig member label -> our member label) under which tree a equals tree b
    (commutative operators in any order)"""
    import itertools
    if isinstance(a, str) or isinstance(b, str):
        if a != b and (not isinstance(a, str) or not isinstance(b, str)):
            return
        if a.startswith('c('):
            if a == b:
                yield mp
            return
        if _moff(a) is not None and _moff(b) is not None:
            if a in mp:
                if mp[a] == b:
                    yield mp
            elif b not in mp.values():
                m2 = dict(mp)
                m2[a] = b
                yield m2
            return
        yield mp  # stack slots, args, call results: any variable matches any variable
        return
    if a[0] != b[0] or len(a[1]) != len(b[1]):
        return
    perms = itertools.permutations(b[1]) if (a[0] in COMM or a[0] == 'cmp') else [b[1]]

    def go(i, ka, kb, mp):
        if i == len(ka):
            yield mp
            return
        for m2 in _gen(ka[i], kb[i], mp):
            yield from go(i + 1, ka, kb, m2)
    for perm in perms:
        yield from go(0, a[1], perm, mp)


def same_modulo_labels(ea, eb):
    """True when event strings ea / eb are the same expression tree under a relabelling of member leaves that keeps
    the order of the offsets (a vector read through another base: every offset shifted alike). A relabelling that
    swaps components (x <-> y) is a different expression: which term is the lone one of x + (y + z)."""
    try:
        ta, tb = _parse(ea)[0], _parse(eb)[0]
    except Exception:
        return True
    if _rawshape(ta) != _rawshape(tb):
        return True  # the shapes agree only after normalisation (negation / power of two): no pairing to check
    for mp in _gen(ta, tb, {}):
        pairs = sorted((_moff(k), _moff(v)) for k, v in mp.items())
        if all(pairs[i][1] < pairs[i + 1][1] for i in range(len(pairs) - 1)) or len(pairs) <= 1:
            return True
    return False


LEAFID = True   # --noleaves turns the leaf-identity pass off
_STABLE = re.compile(r'^(this|arg(?:\d|1[0-5])|g\(0x[0-9a-f]+\))$')  # argN: N > 15 is stack tracking gone astray


def _mparts(a):
    """'m(BASE+0xOFF)' -> (BASE, OFF) or None"""
    if not (a.startswith('m(') and a.endswith(')')):
        return None
    base, _, off = a[2:-1].rpartition('+')
    try:
        return base, int(off, 16)
    except ValueError:
        return None


def _stable(base):
    """a base that names the same object on both sides: this / a parameter / a global, also through loaded pointers"""
    if _STABLE.match(base):
        return True
    p = _mparts(base)
    return p is not None and _stable(p[0])


def _gen2(a, b, mp):
    """_gen with leaf identity: constants, globals, parameters and member leaves with a stable base must be IDENTICAL;
    member leaves with an unstable base are mapped injectively (checked for offset order by the caller)."""
    import itertools
    if isinstance(a, str) or isinstance(b, str):
        if not (isinstance(a, str) and isinstance(b, str)):
            return
        if a.startswith('c('):
            if a == b:
                yield mp
            return
        if a.startswith('g('):
            if b.startswith('g(') and (a == b or '?' in a or '?' in b):
                yield mp
            return
        pa, pb = _mparts(a), _mparts(b)
        if pa is not None and pb is not None:
            if _stable(pa[0]) and _stable(pb[0]):
                if a == b:
                    yield mp
                return
            if a in mp:
                if mp[a] == b:
                    yield mp
            elif b not in mp.values():
                m2 = dict(mp)
                m2[a] = b
                yield m2
            return
        yield mp  # stack slots, call results, merges: any variable matches any variable
        return
    if a[0] != b[0] or len(a[1]) != len(b[1]):
        return
    perms = itertools.permutations(b[1]) if (a[0] in COMM or a[0] == 'cmp') else [b[1]]

    def go(i, ka, kb, mp):
        if i == len(ka):
            yield mp
            return
        for m2 in _gen2(ka[i], kb[i], mp):
            yield from go(i + 1, ka, kb, m2)
    for perm in perms:
        yield from go(0, a[1], perm, mp)


def same_leaves(sa, sb):
    """strict event strings: is there a relabelling under which the trees are equal AND every leaf with a stable base,
    every global, parameter and constant is identical? (unstable member leaves: offsets keep their order, as before)"""
    try:
        ta, tb = _parse(sa)[0], _parse(sb)[0]
    except Exception:
        return True
    if _rawshape(ta) != _rawshape(tb):
        return True
    for mp in _gen2(ta, tb, {}):
        pairs = sorted((_mparts(k)[1], _mparts(v)[1]) for k, v in mp.items())
        if all(pairs[i][1] < pairs[i + 1][1] for i in range(len(pairs) - 1)) or len(pairs) <= 1:
            return True
    return False


def leaf_pass(oe, oe2, re_, re2):
    """events of equal TREE SHAPE: an original event with NO leaf-identical event of ours (same_leaves against every
    event of that shape; multiplicity is ignored, a CSE'd duplicate is not a difference) is the same arithmetic over
    DIFFERENT operands, or grouped over differently-sourced leaves. Our events of that shape with no counterpart in the
    original are listed with it.
    -> ([(strict event, address)] only in orig, [...] only in ours)"""
    if len(oe) != len(oe2) or len(re_) != len(re2):
        return [], []
    go, gr = {}, {}
    for (k, v, a), (k2, v2, a2) in zip(oe, oe2):
        if a == a2:
            go.setdefault(shape(v), {}).setdefault(v2, a)
    for (k, v, a), (k2, v2, a2) in zip(re_, re2):
        if a == a2:
            gr.setdefault(shape(v), {}).setdefault(v2, a)
    lo, lr = [], []

    def subtrees(t, acc):
        if isinstance(t, str):
            return acc
        acc.append(_unparse(t))
        for k in t[1]:
            subtrees(k, acc)
        return acc

    def inside(v, other):
        # a partial result the other side folds into a larger expression is not a difference
        sh_ = shape(v)
        for w in other:
            for sub in subtrees(_parse(w)[0], []):
                if shape(sub) == sh_ and same_leaves(v, sub):
                    return True
        return False
    allr = [w for g in gr.values() for w in g]
    allo = [w for g in go.values() for w in g]
    for sh_ in set(go) & set(gr):
        ua = [(v, a) for v, a in go[sh_].items() if not any(same_leaves(v, w) for w in gr[sh_]) and not inside(v, allr)]
        if ua:
            lo += ua
            lr += [(w, a) for w, a in gr[sh_].items() if not any(same_leaves(v, w) for v in go[sh_]) and not inside(w, allo)]
    return lo, lr


def _unparse(t):
    if isinstance(t, str):
        return t
    return '%s(%s)' % (t[0], ','.join(_unparse(k) for k in t[1]))


@functools.lru_cache(maxsize=None)
def subshapes(v):
    """shapes of v and of every sub-expression of v"""
    out = set()
    try:
        tree, _ = _parse(v)
    except Exception:
        return {v}

    def walk(n):
        if not isinstance(n, str):
            for k in n[1]:
                walk(k)
        out.add(_mat(*_canon(n)))
    walk(tree)
    return out


def canon_events(evs):
    return Counter((k if k in ('cmp', 'arg', 'loc') else k, v) for k, v, a in evs)


GMAP = None  # our address -> original address for writable globals (from the .map file), set by main


def load_gmap(build):
    """our global address -> original address through the .map's g_unk0x<orig> symbols (exact addresses only)"""
    import bisect
    syms = []
    try:
        txt = open(os.path.join(build, 'LEGORacers2.map'), errors='replace').read()
    except OSError:
        return None
    for m in re.finditer(r'^\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})', txt, re.M):
        n = re.search(r'g_unk0x([0-9a-f]+)', m.group(1))
        if n:
            syms.append((int(m.group(2), 16), int(n.group(1), 16)))
    syms.sort()
    keys = [x[0] for x in syms]

    exact = dict(syms)

    def f(va):
        return exact.get(va)  # only symbols named by their original address: anything else is 'g(?)', which matches any global
    return f


def analyse(orig_img, our_img, entry, show=False, out=sys.stdout, obj=None):
    if not entry.get('recomp'):
        return None
    oa, ra = int(entry['address'], 16), int(entry['recomp'], 16)
    oi = Interp(orig_img, disasm_func(orig_img, oa), 'orig')
    if obj is not None:  # (image, va, size): our function from a scratch .obj
        img, va, size = obj
        ins = []
        for i in MD.disasm(img.read(va, size), va):
            ins.append(i)
        ri = Interp(img, ins, 'ours')
    else:
        ri = Interp(our_img, disasm_func(our_img, ra), 'ours')
    oe, re_ = oi.run(), ri.run()
    leaf_o = leaf_r = []
    if LEAFID:
        global LOOSE
        saved = LOOSE
        LOOSE = False
        try:
            oi2 = Interp(orig_img, oi.ins, 'orig')
            ri2 = Interp(our_img if obj is None else obj[0], ri.ins, 'ours', GMAP)
            oe2, re2 = oi2.run(), ri2.run()
        finally:
            LOOSE = saved
        leaf_o, leaf_r = leaf_pass(oe, oe2, re_, re2)
    # member stores are matched with their target; everything else (locals, args, compares) by value only
    def keyed(evs):
        c = Counter()
        for k, v, a in evs:
            c[(k if k.startswith('st:') else '', v)] += 1
        return c
    ok, rk = keyed(oe), keyed(re_)
    only_o = ok - rk
    only_r = rk - ok
    # a value that appears on the other side under another kind (e.g. a member store vs a local) is not a
    # difference of the computation
    ov = Counter(v for (k, v) in ok.elements())
    rv = Counter(v for (k, v) in rk.elements())
    only_o = Counter({kv: n for kv, n in only_o.items() if kv[1] not in rv})
    only_r = Counter({kv: n for kv, n in only_r.items() if kv[1] not in ov})
    # a spilled partial result that is part of an expression the other side has is not a difference
    allo = ' '.join(ov)
    allr = ' '.join(rv)
    only_o = Counter({kv: n for kv, n in only_o.items() if kv[1] not in allr})
    only_r = Counter({kv: n for kv, n in only_r.items() if kv[1] not in allo})
    if SHAPE:
        # leaf-label noise filter (default): an event whose tree shape the other side also computes is the same
        # arithmetic under another name; use --labels for the old, label-exact comparison
        so = Counter(shape(v) for k, v, a in oe)
        sr = Counter(shape(v) for k, v, a in re_)
        def consts(sh_):
            return tuple(sorted([c for c in re.findall(r'c[(][^)]*[)]', sh_) if c not in ('c(-1)', 'c(1)')]))
        # an event with an unknown operand (?: a float moved through an integer register, e.g. the and-0x7fffffff
        # abs trick) matches any event of the same operator head with the same constants
        wo = {(sh_.split('(')[0], consts(sh_)) for sh_ in so}
        wr = {(sh_.split('(')[0], consts(sh_)) for sh_ in sr}
        # cmp(?, c): a float that went through an integer register (the and-0x7fffffff fabs idiom) compared with a
        # constant: matches any compare with that constant
        PURECMP = re.compile(r'cmp[(](\?,c[(][^)]*[)]|c[(][^)]*[)],\?)[)]$')
        qo = {(sh_.split('(')[0], consts(sh_)) for sh_ in so if PURECMP.match(sh_)}
        qr = {(sh_.split('(')[0], consts(sh_)) for sh_ in sr if PURECMP.match(sh_)}

        subo = set().union(*[subshapes(v) for k, v, a in oe]) if oe else set()
        subr = set().union(*[subshapes(v) for k, v, a in re_]) if re_ else set()

        OLEAF = re.compile(r'(?<![A-Za-z_^])o(?![A-Za-z_(])')

        def has_o(t):
            # a pattern with unknown leaves is only trusted when it keeps as many known leaves as unknown ones
            # (a bare o or +(o,o) would match anything)
            n_o = len(OLEAF.findall(t))
            if not n_o:
                return False
            known = len(re.findall(r'(?<![A-Za-z_^])x(?![A-Za-z_(])|c[(]|[?]', t))
            return known >= n_o
        wildo = [t for t in so if has_o(t)]
        wildr = [t for t in sr if has_o(t)]

        CHAIN = lambda sh_: sh_.count('*(') >= 3 and sh_.count('+(') >= 2
        LEAF = re.compile(r'm[(][^)]*[)]|arg[0-9]+|out[0-9]*|phi|[?]st|callret|call|ld[(][^)]*[)]|\bg\b')

        def leafs(e):
            # member leaves keep their offset; stack slots / args / call results are all just "a variable"
            return tuple(sorted(t if t.startswith('m(') else 'v' for t in LEAF.findall(e)))
        # shape -> labelled leaf multisets of the events on each side
        cando, candr = {}, {}
        for k, v, a in oe:
            cando.setdefault(shape(v), []).append(v)
        for k, v, a in re_:
            candr.setdefault(shape(v), []).append(v)

        def hit(v, other, wild, qwild, osub, owild, cand):
            sh_ = shape(v)
            key = (sh_.split('(')[0], consts(sh_))
            if sh_ in other:
                # same shape on the other side: label noise, UNLESS the same expression tree exists there only under a
                # component-swapping relabelling (which term is the lone one of x + (y + z): a real regrouping)
                cands = cand.get(sh_, [])
                return any(same_modulo_labels(v, e2) for e2 in cands)
            if any(wmatch(t, sh_) for t in owild):
                return True
            if has_o(sh_):
                if any(wmatch(sh_, t) for t in other) or any(wmatch(sh_, t) for t in osub):
                    return True
            # also: a value the other side computes as a sub-expression of a larger one (partial result spilled and
            # reloaded on this side, forwarded on the other)
            return (sh_.startswith('cmp(') and key in qwild) or (PURECMP.match(sh_) is not None and key in wild) or (
                not sh_.startswith('cmp(') and sh_ in osub)
        only_o = Counter({kv: n for kv, n in only_o.items() if not hit(kv[1], sr, wr, qr, subr, wildr, candr)})
        only_r = Counter({kv: n for kv, n in only_r.items() if not hit(kv[1], so, wo, qo, subo, wildo, cando)})
    if not FULL:
        # keep the innermost differences: an event containing another differing event of its side follows from it
        def minimal(c):
            vals = [kv[1] for kv in c]
            return Counter({kv: n for kv, n in c.items()
                            if not any(o != kv[1] and o in kv[1] for o in vals)})
        only_o, only_r = minimal(only_o), minimal(only_r)
    addr_o = {}
    for k, v, a in oe:
        addr_o.setdefault(v, a)
    addr_r = {}
    for k, v, a in re_:
        addr_r.setdefault(v, a)
    res = {'address': entry['address'], 'name': entry.get('name'), 'matching': entry.get('matching'),
           'orig_events': len(oe), 'our_events': len(re_),
           'only_orig': [(k, v, n, addr_o.get(v)) for (k, v), n in only_o.items()],
           'only_ours': [(k, v, n, addr_r.get(v)) for (k, v), n in only_r.items()],
           'leaf_orig': leaf_o, 'leaf_ours': leaf_r,
           'events_orig': oe, 'events_ours': re_}
    if show:
        print('--- orig events', file=out)
        for k, v, a in oe:
            print('  %08x %-14s %s' % (a, k[:14], v), file=out)
        print('--- our events', file=out)
        for k, v, a in re_:
            print('  %08x %-14s %s' % (a, k[:14], v), file=out)
    return res


def short(v, n=160):
    return v if len(v) <= n else v[:n] + '...'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addr', nargs='*')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--list', help='file with addresses (one per line, first token) to restrict --all to')
    ap.add_argument('--show', action='store_true')
    ap.add_argument('--build', default=builddir.default())
    ap.add_argument('--json', help='write results as JSON')
    ap.add_argument('--labels', action='store_true', help='compare leaf labels too (old behaviour, noisy)')
    ap.add_argument('--phi', action='store_true', help='joins keep their two inputs (finds groupings over loop-carried values)')
    ap.add_argument('--strict', action='store_true', help='memory leaves keep their base pointer expression')
    ap.add_argument('--full', action='store_true', help='list every differing event, not only the innermost')
    ap.add_argument('--noleaves', action='store_true', help='skip the leaf-identity pass (labels: offsets only)')
    ap.add_argument('--obj', help='take OUR side from this .obj (scratch compile) instead of the build')
    ap.add_argument('--sym', help='with --obj: substring of the function mangled name')
    a = ap.parse_args()
    global LOOSE, FULL, PHI, SHAPE, LEAFID, GMAP
    LEAFID = not a.noleaves
    builddir.say(a.build)
    GMAP = load_gmap(a.build)
    SHAPE = not a.labels
    LOOSE = not a.strict
    PHI = a.phi
    FULL = a.full
    shared = os.environ.get('LR2_SHARED') or ROOT
    if not os.path.exists(os.path.join(shared, 'iso')):
        shared = os.path.join(os.path.dirname(os.path.dirname(ROOT)), 'lr2')  # worktree: ../../lr2
    orig = Image(os.path.join(shared, 'iso', 'install', 'LEGO Racers 2.exe'))
    ours = Image(os.path.join(a.build, 'LEGORacers2.exe'))
    data = json.load(open(os.path.join(a.build, 'reccmp.json')))['data']
    by = {int(e['address'], 16): e for e in data}
    want = [int(x, 16) for x in a.addr]
    if a.list:
        for line in open(a.list):
            t = line.split()
            if t and re.match(r'(0x)?[0-9a-fA-F]+$', t[0]):
                want.append(int(t[0], 16))
    if a.all and not want:
        want = sorted(k for k, e in by.items() if e.get('matching', 1) < 1.0 and not e.get('library'))
    results = []
    for w in want:
        e = by.get(w)
        if not e:
            print('%#x: not in reccmp.json' % w)
            continue
        if e.get('matching') == 1.0:
            if not a.all:
                print('%#x %s: 100%% match' % (w, e.get('name')))
            continue
        objarg = None
        if a.obj:
            oimg = ObjImage(a.obj)
            f = oimg.find(a.sym)
            if not f:
                sys.exit('symbol %s not found in %s' % (a.sym, a.obj))
            objarg = (oimg, f[0], f[1])
        r = analyse(orig, ours, e, a.show, obj=objarg)
        if r is None:
            continue
        results.append(r)
        if r['only_orig'] or r['only_ours'] or r['leaf_orig'] or r['leaf_ours'] or not a.all:
            print('%s %s (%.1f%%): %d / %d float events, %d only in orig, %d only in ours%s' % (
                r['address'], r['name'], 100 * (r['matching'] or 0), r['orig_events'], r['our_events'],
                sum(x[2] for x in r['only_orig']), sum(x[2] for x in r['only_ours']),
                ', LEAF: %d / %d same-shape events over different operands' % (len(r['leaf_orig']), len(r['leaf_ours']))
                if r['leaf_orig'] or r['leaf_ours'] else ''))
            for v, ad in r['leaf_orig']:
                print('   orig %08x leaf %s' % (ad or 0, short(v, 220)))
            for v, ad in r['leaf_ours']:
                print('   ours %08x leaf %s' % (ad or 0, short(v, 220)))
            for k, v, n, ad in r['only_orig']:
                print('   orig %08x %s %s%s' % (ad or 0, k, short(v), ' x%d' % n if n > 1 else ''))
            for k, v, n, ad in r['only_ours']:
                print('   ours %08x %s %s%s' % (ad or 0, k, short(v), ' x%d' % n if n > 1 else ''))
    if a.json:
        json.dump(results, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
