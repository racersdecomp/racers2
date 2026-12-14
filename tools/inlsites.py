#!/usr/bin/env python
"""tools/inlsites.py - where did the ORIGINAL expand / call small inline helpers? (worker inl1)

    python tools/inlsites.py 0xADDR [0xADDR ...] [--tolerant] [-v]   # one function: orig vs ours, per helper
    python tools/inlsites.py --validate [--tolerant]                 # known cases (b111 b112 b121 b126 b133)
    python tools/inlsites.py --fp [-v] [--tolerant]                  # noise check: 100% functions + fnindex classes
    python tools/inlsites.py --report FILE [--min-bytes N]           # ranked report over all functions < 100%
    python tools/inlsites.py --helper 0xADDR [--tolerant]            # where one helper is expanded / called (orig)
    python tools/inlsites.py --scan [inlinescan args]                # call-site difference report (was inlinescan.py)
    options: --build DIR (default <worktree>/build: needs LEGORacers2.exe/.map + reccmp.json from tools/cmp.sh),
             --rebuild (ignore the catalogue cache), --jobs N (default 6 processes), --stats

VC6 inlines only inline-marked / class-body functions; each caller has an inline budget consumed in source order,
so (a) a helper that was ever refused has an OUT-OF-LINE copy in the exe, and (b) inside one caller it can be
expanded at early sites and called at later ones (rules I1, I2, I6, I10 in notes/matching_rules.md).

1. Catalogue: original functions of 6..400 bytes that are the target of a direct call (call evidence); bodies
   <= 128 bytes below GAME_END that pass a specificity floor are also searched for expansions. Library rows are
   kept (the D3DX vector operators are inline header code); library callees are left out of the comparison.
2. Pattern per helper body: prologue / epilogue / ret / callee-saved push+pop / fxch removed; argument-slot
   operands become wildcards; a register loaded from an argument slot is a variable (Ak); register copies are
   propagated; every pure register write starts a new variable; memory operands bind their base to a target
   (base, delta) so field offsets match relatively, except through a pointer LOADED inside the helper (absolute);
   an index register holding an argument may fold into the displacement (constant argument at the site);
   general registers are renamed (bijection); absolute addresses are compared the same way on both sides:
   read-only data by VALUE (float constants, strings), functions / vtables by original address, other data as
   'UNK'. A trailing `mov eax,reg` (return this) is dropped. Pure data movement without >= 2 distinctive
   literals is CALL-EVIDENCE ONLY (vector set / copy is written raw everywhere). Helpers with identical patterns
   form one class (named after its lowest address; "(+N same-body)").
3. Scan: CALL events (direct call to a catalogue helper) and EXPANDED events. exact = contiguous after fxch
   removal, `fld A; fadd/fmul B` may come swapped (X16 tie). --tolerant = in order with up to 3 foreign
   instructions between tokens, up to half the weak tokens skipped, a memory source may be a register / constant
   at the site, a constant may be held in a register. An expansion inside a longer one of another class is dropped.
4. Ours: the same scan over build/LEGORacers2.exe (bounds from the .map); call targets mapped back to original
   addresses through build/reccmp.json, else FUN_<addr> in our symbol name, else an identical normalised body.
Output per helper: a site string in address order, E = expanded, C = called, e.g. orig `EECC` vs ours `EEEC`.
Call counts are exact facts of both binaries (strong); expansion counts are pattern matches (weak).

Blind spots (by construction, see notes/workers/inl1.md): code written RAW that compiles to the same bytes as a
helper expansion counts as an expansion; helpers that emit no code (empty ctors, I2 "empty sites") and helpers
that were never refused anywhere (no out-of-line copy) are invisible; one-load accessors are below the floor
(call evidence only); expansions with heavy constant folding / loop hoisting need --tolerant.
The catalogue and caches are normalised ORIGINAL code: they stay under build/inlsites/, never commit them.
"""
import argparse
import bisect
import csv
import json
import os
import builddir
import pickle
import re
import struct
import subprocess
import sys
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
VERSION = 17


def _shared():
    v = os.environ.get('LR2_SHARED')
    if v:
        return v.replace('/c/', 'C:/') if v.startswith('/c/') else v
    try:
        c = subprocess.check_output(['git', '-C', ROOT, 'rev-parse', '--path-format=absolute', '--git-common-dir'],
                                    text=True).strip()
        return os.path.dirname(c)
    except Exception:
        return ROOT


SHARED = _shared()
EXE = os.path.join(SHARED, 'iso', 'install', 'LEGO Racers 2.exe')
FUNCS = os.path.join(SHARED, 'ghidra_out2', 'functions.csv')
SIZES = os.path.join(HERE, 'orig_sizes.csv')
GAME_END = 0x519e90
IMGBASE = 0x400000
MAX_HELPER = 128   # bodies up to this size are scanned for expansions
MAX_CALLEE = 400   # up to this size calls are recorded (call evidence)
MIN_HELPER = 6

# --------------------------------------------------------------------------------------------- image / capstone


class Image:
    def __init__(self, path):
        self.d = open(path, 'rb').read()
        pe = struct.unpack_from('<I', self.d, 0x3c)[0]
        nsec = struct.unpack_from('<H', self.d, pe + 6)[0]
        osz = struct.unpack_from('<H', self.d, pe + 20)[0]
        self.base = struct.unpack_from('<I', self.d, pe + 24 + 28)[0]
        self.secs = []
        self.kinds = []
        o = pe + 24 + osz
        for _ in range(nsec):
            vs, va, rs, rp = struct.unpack_from('<IIII', self.d, o + 8)
            ch = struct.unpack_from('<I', self.d, o + 36)[0]
            self.secs.append((va + self.base, max(vs, rs), rp))
            self.kinds.append((va + self.base, va + self.base + max(vs, rs),
                               'code' if ch & 0x20 else ('rw' if ch & 0x80000000 else 'ro')))
            o += 40

    def kind(self, addr):
        for lo, hi, k in self.kinds:
            if lo <= addr < hi:
                return k
        return None

    def norm_abs(self, m, op, lit):
        """absolute addresses, the same way on both sides: read-only data -> its VALUE (float constants, strings),
        lit(addr) -> a paired address (function, vtable) or None, anything else in the image -> 'UNK'"""
        k = op[0]
        if k == 'i':
            v = op[1]
            kd = self.kind(v) if v >= 0x400000 else None
            if kd is None:
                return op
            o = lit(v)
            if o is not None:
                return ('i', o)
            if kd == 'ro':
                return ('i', ('v', self.read(v, 16)))
            return ('i', 'UNK')
        if k == 'm' and op[2] is None and op[3] is None:
            v = op[5]
            kd = self.kind(v)
            if kd is None:
                return op
            o = lit(v)
            if o is not None:
                return op[:5] + (o,)
            if kd == 'ro':
                return op[:5] + (('v', self.read(v, max(op[1], 1))),)
            return op[:5] + ('UNK',)
        return op

    def read(self, addr, n):
        for va, sz, rp in self.secs:
            if va <= addr < va + sz:
                return self.d[rp + addr - va: rp + addr - va + n]
        return b''


_cs = None


def cs():
    global _cs
    if _cs is None:
        import capstone
        _cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        _cs.detail = True
    return _cs


FAM = {}
for _f in ['ax', 'cx', 'dx', 'bx', 'sp', 'bp', 'si', 'di']:
    FAM['e' + _f] = (_f, 4)
    FAM[_f] = (_f, 2)
for _f, _lo, _hi in (('ax', 'al', 'ah'), ('cx', 'cl', 'ch'), ('dx', 'dl', 'dh'), ('bx', 'bl', 'bh')):
    FAM[_lo] = (_f, 1)
    FAM[_hi] = (_f, 1.5)

# a raw instruction: (addr, size, mnem, ops); op = ('r', fam, size) | ('st', i) | ('i', v) | ('t', target)
#   | ('m', size, base_fam|None, index_fam|None, scale, disp) | ('x', name)
JUMPS = None


def decode(img, addr, size):
    out = []
    code = img.read(addr, size)
    for ins in cs().disasm(code, addr):
        m = ins.mnemonic
        ops = []
        for op in ins.operands:
            if op.type == 1:
                n = ins.reg_name(op.reg)
                if n in FAM:
                    ops.append(('r',) + FAM[n])
                elif n.startswith('st'):
                    ops.append(('st', int(n[3]) if '(' in n else 0))
                else:
                    ops.append(('x', n))
            elif op.type == 2:
                if m == 'call' or m.startswith('j') or m.startswith('loop'):
                    ops.append(('t', op.imm & 0xffffffff))
                else:
                    ops.append(('i', op.imm & 0xffffffff))
            elif op.type == 3:
                b = ins.reg_name(op.mem.base) if op.mem.base else None
                x = ins.reg_name(op.mem.index) if op.mem.index else None
                ops.append(('m', op.size, FAM[b][0] if b in FAM else b, FAM[x][0] if x in FAM else x,
                            op.mem.scale if x else 1, op.mem.disp & 0xffffffff if not b and not x else op.mem.disp))
            else:
                ops.append(('x', '?'))
        out.append((ins.address, ins.size, m, tuple(ops)))
    return out


def is_jump(m):
    return m.startswith('j') or m.startswith('loop')


# -------------------------------------------------------------------------------------------------- functions


def load_orig_funcs():
    sizes = {}
    names = {}
    thunks = set()
    for r in csv.DictReader(open(FUNCS)):
        try:
            a = int(r['address'], 16)
        except ValueError:
            continue
        sizes[a] = int(r['size'])
        names[a] = r['name']
        if r.get('thunk') == 'true':
            thunks.add(a)
    if os.path.exists(SIZES):
        for r in csv.reader(open(SIZES)):
            if r and r[0].startswith('0x'):
                sizes[int(r[0], 16)] = int(r[1])
    return sizes, names, thunks


def load_map(path):
    """our build: [(addr, name, obj)] of .text symbols (function flag 'f'), sorted"""
    syms = []
    for ln in open(path, errors='replace'):
        m = re.match(r'\s*0001:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(f\s+)?(?:i\s+)?(\S+)?', ln)
        if m:
            syms.append((int(m.group(2), 16), m.group(1), m.group(4) or '', bool(m.group(3))))
    syms.sort()
    return syms


# --------------------------------------------------------------------------------------------------- patterns

WEAK = {'mov_rr', 'jmp', 'jcc', 'push', 'pop', 'fld_arg', 'nop', 'fxch'}


def tok_kind(m, ops):
    if m == 'mov' and len(ops) == 2 and ops[0][0] == 'r' and ops[1][0] == 'r':
        return 'mov_rr'
    if m == 'jmp':
        return 'jmp'
    if is_jump(m):
        return 'jcc'
    if m in ('push', 'pop', 'nop'):
        return m
    return 'op'


def make_pattern(ins):
    """normalise one helper body (list of raw instructions) -> (tokens, info) or (None, reason).
    token = (mnem, ops, weak) with ops using pattern kinds:
      ('r', fam, size) pattern register (renamed)   ('a',) argument wildcard (matches any operand)
      ('m', size, var, index_fam, scale, disp)      var = pattern register fam / 'FRAME' / None (absolute)
      ('st', i) ('i', v) ('t', target) ('j',)"""
    if not ins:
        return None, 'empty'
    # prologue
    i = 0
    delta = 0  # bytes pushed below the return address
    ebp_frame = False
    while i < len(ins):
        a, s, m, ops = ins[i]
        if m == 'push' and ops and ops[0][0] == 'r' and ops[0][1] in ('si', 'di', 'bx', 'bp'):
            delta += 4
            i += 1
            continue
        if m == 'mov' and len(ops) == 2 and ops[0] == ('r', 'bp', 4) and ops[1] == ('r', 'sp', 4):
            ebp_frame = True
            ebp_delta = delta
            i += 1
            continue
        if m == 'sub' and ops and ops[0] == ('r', 'sp', 4) and ops[1][0] == 'i':
            delta += ops[1][1]
            i += 1
            continue
        break
    pro_delta = delta
    toks = []
    alias = {}  # pattern reg fam -> arg index (register currently holds an argument value)
    written = set()
    saved = []
    vn = {}  # physical fam -> current variable name (a pure write starts a new variable; a copy shares it)
    nver = [0]

    def V(f):
        return vn.get(f, f)
    k = i
    n_ins = len(ins)
    while k < n_ins:
        a, s, m, ops = ins[k]
        if m in ('ret', 'retn'):
            # drop the epilogue already collected: pops / add esp / mov esp,ebp / pop ebp just before
            while toks and toks[-1][3] == 'epi':
                toks.pop()
            delta = pro_delta
            k += 1
            continue
        if m == 'leave':
            k += 1
            continue
        if m == 'int3' or m == 'nop':
            k += 1
            continue
        epi = False
        if m == 'push' and ops and ops[0][0] == 'r' and ops[0][1] in ('si', 'di', 'bx', 'bp')                 and ops[0][1] not in written:
            saved.append(ops[0][1])
            delta += 4
            k += 1
            continue
        if m == 'pop' and ops and ops[0][0] == 'r' and ops[0][1] in saved:
            delta -= 4
            k += 1
            continue
        if m == 'pop' and ops and ops[0][0] == 'r' and ops[0][1] in ('si', 'di', 'bx', 'bp'):
            epi = True
        if m == 'add' and ops and ops[0] == ('r', 'sp', 4):
            epi = True
        if m == 'mov' and len(ops) == 2 and ops[0] == ('r', 'sp', 4):
            epi = True
        if m == 'fxch':
            k += 1
            continue
        # argument / frame classification of memory operands
        nops = []
        argload = None
        for j, op in enumerate(ops):
            if op[0] == 'm':
                _, sz, b, x, sc, d = op
                if b == 'sp' and x is None:
                    off = d - delta
                    if off >= 4:
                        nops.append(('a',))
                        if j == 1:
                            argload = (off - 4) // 4
                        continue
                    nops.append(('m', sz, 'FRAME', None, 1, off))
                    continue
                if b == 'bp' and ebp_frame and x is None:
                    if d >= 8:
                        nops.append(('a',))
                        if j == 1:
                            argload = (d - 8) // 4
                        continue
                    nops.append(('m', sz, 'FRAME', None, 1, d - 4 - ebp_delta))
                    continue
                if x is not None and x in alias:
                    op = ('m', sz, V(b) if b else None, 'ARG', sc, d)
                else:
                    op = ('m', sz, V(b) if b else None, V(x) if x else None, sc, d)
                nops.append(op)
            elif op[0] == 'r' and op[1] in alias and not (j == 0 and m in ('mov', 'lea', 'movsx', 'movzx', 'pop')):
                nops.append(('a',))
            elif op[0] == 't' and is_jump(m):
                nops.append(('j',))
            elif op[0] == 'r':
                nops.append(('r', V(op[1]), op[2]))
            else:
                nops.append(op)
        # register copy: the inlined site uses the source directly
        if m == 'mov' and len(ops) == 2 and ops[0][0] == 'r' and ops[1][0] == 'r' and ops[0][2] == 4                 and ops[1][2] == 4 and ops[0][1] not in ('sp', 'bp') and ops[1][1] not in ('sp', 'bp'):
            written.add(ops[0][1])
            if ops[1][1] in alias:
                alias[ops[0][1]] = alias[ops[1][1]]
            else:
                alias.pop(ops[0][1], None)
                vn[ops[0][1]] = V(ops[1][1])
            k += 1
            continue
        if ops and ops[0][0] == 'r' and m not in ('push', 'cmp', 'test'):
            written.add(ops[0][1])
        # register writes end an alias
        if ops and ops[0][0] == 'r' and m in ('mov', 'lea', 'movsx', 'movzx', 'pop', 'xor', 'sub', 'add', 'and', 'or',
                                               'imul', 'shl', 'shr', 'sar', 'inc', 'dec', 'neg', 'not'):
            alias.pop(ops[0][1], None)
        if m == 'mov' and argload is not None and ops[0][0] == 'r':
            alias[ops[0][1]] = argload
            vn[ops[0][1]] = 'A%d' % argload
            written.add(ops[0][1])
            k += 1
            continue  # inlined code has the argument already in hand
        if m == 'push':
            delta += 4
        elif m == 'pop':
            delta -= 4
        elif m == 'sub' and ops and ops[0] == ('r', 'sp', 4) and ops[1][0] == 'i':
            delta += ops[1][1]
        elif m == 'add' and ops and ops[0] == ('r', 'sp', 4) and ops[1][0] == 'i':
            delta -= ops[1][1]
        pure = m in ('mov', 'lea', 'movsx', 'movzx', 'pop') or (m == 'xor' and len(ops) == 2 and ops[0] == ops[1])
        if pure and ops and ops[0][0] == 'r' and ops[0][1] not in ('sp', 'bp'):
            nver[0] += 1
            vn[ops[0][1]] = '%s#%d' % (ops[0][1], nver[0])
            nops[0] = ('r', vn[ops[0][1]], ops[0][2])
            if m == 'xor':
                nops[1] = nops[0]
        kind = tok_kind(m, nops)
        if m.startswith('fld') and nops and nops[0] == ('a',):
            kind = 'fld_arg'
        toks.append((m, tuple(nops), kind, 'epi' if epi else ''))
        k += 1
    while toks and toks[-1][3] == 'epi':
        toks.pop()
    # trailing return-value move (return this / return arg)
    if toks and toks[-1][0] == 'mov' and toks[-1][2] == 'mov_rr' and toks[-1][1][0] == ('r', 'ax', 4):
        toks.pop()
    if toks and toks[-1][0] == 'mov' and toks[-1][1] and toks[-1][1][0] == ('r', 'ax', 4) and toks[-1][1][1] == ('a',):
        toks.pop()
    # a stray `push`/`pop` pair of the epilogue inside the body is kept (weak)
    toks = [(m, ops, kind) for m, ops, kind, _ in toks]
    return toks, None


MOVES = ('mov', 'movsx', 'movzx', 'lea')
TRIVIAL_IMM = (0, 1, 0xffffffff)


def specificity(toks):
    """(strong token count, distinct field deltas, literal count, non-move strong count)"""
    strong = [t for t in toks if t[2] not in WEAK]
    deltas = set()
    lits = set()
    for m, ops, kind in strong:
        for op in ops:
            if op[0] == 'm':
                if op[2] is None:
                    if op[5] != 'UNK':
                        lits.add(('m', op[5]))
                else:
                    deltas.add((op[2], op[5]))
            elif op[0] == 't':
                lits.add(op)
            elif op[0] == 'i' and m != 'push' and op[1] not in TRIVIAL_IMM and op[1] != 'UNK':
                lits.add(op)
    nonmove = sum(1 for t in strong if t[0] not in MOVES)
    return len(strong), len(deltas), len(lits), nonmove


def scannable(toks):
    """specific enough to be searched for expansions. Pure data movement (field copies, vector set/copy) is
    written raw everywhere and differs between builds by scheduling only: call evidence only, unless it
    carries >= 2 distinctive literals (vtable stores, magic constants: inline ctors)."""
    s, d, nl, nonmove = specificity(toks)
    if nonmove == 0:
        return s >= 3 and nl >= 2
    if s >= 4 and (d >= 2 or nl):
        return True
    if s >= 3 and d >= 3:
        return True
    return False


def canon(toks):
    """canonical key of a pattern: registers renamed by first appearance, bases relative to first displacement"""
    rn = {}
    bn = {}
    out = []
    for m, ops, kind in toks:
        o2 = []
        for op in ops:
            if op[0] == 'r':
                if op[1] not in rn:
                    rn[op[1]] = 'R%d' % len(rn)
                o2.append(('r', rn[op[1]], op[2]))
            elif op[0] == 'm':
                b = op[2]
                if b is None:
                    o2.append(op)
                    continue
                if b not in bn:
                    bn[b] = ('B%d' % len(bn), op[5])
                x = op[3]
                if x is not None:
                    if x not in rn:
                        rn[x] = 'R%d' % len(rn)
                    x = rn[x]
                o2.append(('m', op[1], bn[b][0], x, op[4], op[5] - bn[b][1]))
            else:
                o2.append(op)
        out.append((m, tuple(o2)))
    return tuple(out)


# ---------------------------------------------------------------------------------------------------- matcher


def target_tokens(ins):
    """target function instructions -> list of (addr, mnem, ops), fxch removed"""
    return [(a, m, ops) for a, s, m, ops in ins if m not in ('fxch', 'nop', 'int3')]


class Bind:
    __slots__ = ('reg', 'img', 'base')

    def __init__(self):
        self.reg = {}
        self.img = {}
        self.base = {}

    def copy(self):
        b = Bind()
        b.reg = dict(self.reg)
        b.img = dict(self.img)
        b.base = dict(self.base)
        return b


def bind_reg(bd, pf, tf, write):
    cur = bd.reg.get(pf)
    if cur == tf:
        return True
    if cur is not None and not write:
        return False
    owner = bd.img.get(tf)
    if owner is not None and owner != pf:
        if not write:
            return False
        del bd.reg[owner]
    if cur is not None:
        del bd.img[cur]
    bd.reg[pf] = tf
    bd.img[tf] = pf
    return True


WRITES = ('mov', 'lea', 'movsx', 'movzx', 'pop')


def match_ops(pm, pops, tops, bd, tol):
    if len(pops) != len(tops):
        return False
    clear = []
    ok = _match_ops(pm, pops, tops, bd, tol, clear)
    loaded = pm == 'mov' and len(pops) == 2 and pops[1][0] == 'm'
    for r in clear:
        if loaded:
            bd.base[r] = 'FRESH'  # pointer loaded from memory: its displacements are absolute
        else:
            bd.base.pop(r, None)
    return ok


def _match_ops(pm, pops, tops, bd, tol, clear):
    for j, (p, t) in enumerate(zip(pops, tops)):
        k = p[0]
        if k == 'a':
            if t[0] == 'm' and t[2] in ('sp', 'bp') and False:
                return False
            continue
        if k == 'r':
            if t[0] != 'r' or t[2] != p[2]:
                return False
            if p[1] == 'sp' or t[1] == 'sp':
                if p[1] != t[1]:
                    return False
                continue
            write = (j == 0 and pm in WRITES)
            if not bind_reg(bd, p[1], t[1], write):
                return False
            if write:
                clear.append(p[1])
        elif k == 'm':
            if tol and (j > 0 or pm in ('cmp', 'test')) and t[0] in ('r', 'i') and pm not in ('lea',):
                continue  # value already in a register / folded constant at the inlined site
            if t[0] != 'm' or t[1] != p[1]:
                return False
            _, sz, v, x, sc, d = p
            if v is None:
                if t[2] is not None or t[3] is not None:
                    return False
                if t[5] != d:
                    return False
                continue
            if x == 'ARG':
                # constant argument folded into the displacement at an inlined site: bind the whole operand
                key = ('slot', v, d)
                tv = (t[2], t[3], t[4], t[5])
                cur = bd.base.get(key)
                if cur is None:
                    bd.base[key] = tv
                elif cur != tv:
                    return False
                continue
            if (x is None) != (t[3] is None):
                return False
            if x is not None:
                if t[4] != sc or not bind_reg(bd, x, t[3], False):
                    return False
            tb = t[2]
            if tb is None and t[3] is None:
                key = (None, (t[5] - d) & 0xffffffff) if isinstance(t[5], int) and isinstance(d, int)                     else ('UNK',)
            else:
                key = (tb, t[5] - d)
            cur = bd.base.get(v)
            if cur == 'FRESH':
                if key[0] != 'UNK' and key[1] != 0:
                    return False
                bd.base[v] = key
            elif cur is None:
                bd.base[v] = key
            elif cur != key:
                return False
        elif k == 'st':
            if t[0] != 'st':
                return False
            if not tol and t[1] != p[1]:
                return False
        elif k == 'j':
            if t[0] != 't':
                return False
        else:
            if t != p:
                if tol and k == 'i' and j > 0 and t[0] == 'r':
                    continue  # constant held in a register at the inlined site (hoisted out of a loop)
                return False
    return True


def _tok_ok(tok, t, bd, tol):
    pm, pops, kind = tok
    a, tm, tops = t
    if pm != tm and not (kind == 'jcc' and is_jump(tm) and tm != 'jmp'):
        return False
    return match_ops(pm, pops, tops, bd, tol)


def match_exact(P, T, i, alt=None):
    """contiguous match (after fxch removal); a commutative x87 pair may come swapped"""
    n = len(P)
    if i + n > len(T):
        return None
    if alt is None:
        alt = commute_alts(P)
    bd = Bind()
    j = 0
    while j < n:
        if j in alt:
            for pair in ((P[j], P[j + 1]), alt[j]):
                b2 = bd.copy()
                if _tok_ok(pair[0], T[i + j], b2, False) and _tok_ok(pair[1], T[i + j + 1], b2, False):
                    bd = b2
                    break
            else:
                return None
            j += 2
            continue
        if not _tok_ok(P[j], T[i + j], bd, False):
            return None
        j += 1
    return i + n


def commute_alts(P):
    """x87 `fld A; fadd/fmul B` == `fld B; fadd/fmul A` (operand order is a tie, rule X16): pj -> swapped pair"""
    alt = {}
    for j in range(len(P) - 1):
        a, b = P[j], P[j + 1]
        if a[0] == 'fld' and b[0] in ('fadd', 'fmul') and len(a[1]) == 1 and len(b[1]) == 1                 and a[1][0][0] in ('m', 'a') and b[1][0][0] in ('m', 'a'):
            alt[j] = (('fld', b[1], a[2]), (b[0], a[1], b[2]))
    return alt


def match_tol(P, T, i, maxgap=3, budget=400, alt=None):
    """pattern tokens in order starting at T[i], each within maxgap extra target instructions; weak pattern
    tokens may be skipped (at most half of them); commutative x87 pairs may come swapped. Returns end or None."""
    n = len(P)
    maxskip = max(1, sum(1 for t in P if t[2] in WEAK) // 2)
    cnt = [0]
    if alt is None:
        alt = commute_alts(P)

    def rec(pj, ti, bd, skips, ov):
        cnt[0] += 1
        if cnt[0] > budget:
            return None
        if pj == n:
            return ti
        variants = [(ov or P[pj], None)]
        if ov is None and pj in alt:
            variants.append(alt[pj])
        lim = min(len(T), ti + (1 if pj == 0 else maxgap + 1))
        for tok, nxt in variants:
            pm, pops, kind = tok
            for t in range(ti, lim):
                a, tm, tops = T[t]
                ok = pm == tm or (kind == 'jcc' and is_jump(tm) and tm != 'jmp')
                if not ok:
                    continue
                b2 = bd.copy()
                if match_ops(pm, pops, tops, b2, True):
                    r = rec(pj + 1, t + 1, b2, skips, nxt)
                    if r is not None:
                        return r
        kind = P[pj][2]
        if ov is None and kind in WEAK and skips < maxskip and pj > 0:
            return rec(pj + 1, ti, bd, skips + 1, None)
        return None

    return rec(0, i, Bind(), 0, None)


# --------------------------------------------------------------------------------------------------- the scan


class Catalogue:
    def __init__(self):
        self.helpers = {}  # addr -> dict(size, name, toks, scannable, cls)
        self.classes = {}  # cls (lowest addr) -> dict(members, toks, scannable, first (mnem), mset Counter)
        self.callers = defaultdict(list)  # helper addr -> [(caller func, call addr)]
        self.thunk = {}  # jmp-thunk addr -> target


def orig_functions():
    sizes, names, thunks = load_orig_funcs()
    fl = sorted(sizes)  # library code past GAME_END too: calls into it are call evidence
    return fl, sizes, names, thunks


def build_orig(rebuild=False):
    """catalogue + decoded original functions (cached)"""
    cdir = os.path.join(ROOT, 'build', 'inlsites')
    os.makedirs(cdir, exist_ok=True)
    cp = os.path.join(cdir, 'orig_v%d.pickle' % VERSION)
    key = (os.path.getmtime(EXE), os.path.getmtime(FUNCS), os.path.getmtime(SIZES) if os.path.exists(SIZES) else 0)
    if not rebuild and os.path.exists(cp):
        try:
            d = pickle.load(open(cp, 'rb'))
            if d['key'] == key:
                return d['cat'], d['funcs'], d['names']
        except Exception:
            pass
    img = Image(EXE)
    fl, sizes, names, thunks = orig_functions()
    funcs = {}
    cat = Catalogue()
    vt = set()
    try:
        for r in csv.DictReader(open(os.path.join(SHARED, 'ghidra_out2', 'vtables.csv'))):
            vt.add(int(r['address'], 16))
    except OSError:
        pass
    fset = set(fl)

    def olit(v):
        return v if (v in vt or v in fset) else None

    for a in fl:
        ins = decode(img, a, sizes[a])
        ins = [(x, sz, m, tuple(img.norm_abs(m, op, olit) for op in ops)) for x, sz, m, ops in ins]
        funcs[a] = ins
        if a in thunks and a < 0x402000 and len(ins) == 1 and ins[0][2] == 'jmp' and ins[0][3] and ins[0][3][0][0] == 't':
            cat.thunk[a] = ins[0][3][0][1]
    starts = set(fl)
    for a in fl:
        for ia, s, m, ops in funcs[a]:
            if m == 'call' and ops and ops[0][0] == 't':
                tgt = cat.thunk.get(ops[0][1], ops[0][1])
                if tgt in starts:
                    cat.callers[tgt].append((a, ia))
    for a in fl:
        if a in cat.thunk or a not in cat.callers:
            continue
        if not (MIN_HELPER <= sizes[a] <= MAX_CALLEE):
            continue
        toks, why = make_pattern(funcs[a])
        if toks is None or not toks:
            toks = [('ret', (), 'weak')]
        cat.helpers[a] = dict(size=sizes[a], name=names.get(a, ''), toks=toks,
                              scannable=a < GAME_END and sizes[a] <= MAX_HELPER and scannable(toks))
    byc = defaultdict(list)
    for a, h in cat.helpers.items():
        byc[canon(h['toks'])].append(a)
    for k, mem in byc.items():
        mem.sort()
        c = mem[0]
        h = cat.helpers[c]
        for a in mem:
            cat.helpers[a]['cls'] = c
        cat.classes[c] = dict(members=mem, toks=h['toks'], scannable=h['scannable'], alt=commute_alts(h['toks']),
                              mset=Counter(t[0] for t in h['toks'] if t[2] not in WEAK))
    pickle.dump(dict(key=key, cat=cat, funcs=funcs, names=names), open(cp, 'wb'), protocol=4)
    return cat, funcs, names


def scan_function(cat, ins, call_map, tol, self_cls=None, only=None):
    """events of one function: [(addr, cls, 'E'|'C', end_addr)] in address order.
    call_map(target) -> original helper address or None."""
    T = target_tokens(ins)
    ev = []
    for a, m, ops in T:
        if m == 'call' and ops and ops[0][0] == 't':
            h = call_map(ops[0][1])
            if h is not None and h in cat.helpers:
                ev.append((a, cat.helpers[h]['cls'], 'C', a, h))
    have = Counter(m for _, m, _ in T)
    pos = defaultdict(list)
    for i, (a, m, ops) in enumerate(T):
        pos[m].append(i)
    hits = []
    for c, k in cat.classes.items():
        if not k['scannable'] or c == self_cls or (only is not None and c != only):
            continue
        ms = k['mset']
        if any(have[m] < n for m, n in ms.items()):
            continue
        P = k['toks']
        # anchor: first token (tolerant: first strong token, preceding weak ones are optional there)
        alt = k['alt']
        if tol:
            if 'tolP' not in k:
                j0 = next(j for j, t in enumerate(P) if t[2] not in WEAK)
                k['tolP'] = P[j0:]
                k['tolalt'] = commute_alts(k['tolP'])
            P, alt = k['tolP'], k['tolalt']
        if P[0][2] == 'jcc':
            continue
        i = 0
        cands = pos.get(P[0][0], [])
        last_end = -1
        for i in cands:
            if i < last_end:
                continue
            e = match_tol(P, T, i, alt=alt) if tol else match_exact(P, T, i, alt=alt)
            if e is not None:
                hits.append((i, e, c, len(k['toks'])))
                last_end = e
    # drop expansions fully inside a longer expansion of another class
    keep = []
    for h in hits:
        i, e, c, ln = h
        inner = any(o is not h and o[0] <= i and e <= o[1] and o[3] > ln for o in hits)
        if not inner:
            keep.append(h)
    for i, e, c, ln in keep:
        ev.append((T[i][0], c, 'E', T[e - 1][0], None))
    ev.sort()
    return ev


def site_strings(ev):
    s = defaultdict(str)
    for a, c, k, _, _ in ev:
        s[c] += k
    return dict(s)


# ------------------------------------------------------------------------------------------------------- ours


class Ours:
    def __init__(self, bdir, cat):
        self.bdir = bdir
        self.img = Image(os.path.join(bdir, 'LEGORacers2.exe'))
        self.syms = load_map(os.path.join(bdir, 'LEGORacers2.map'))
        self.addrs = [s[0] for s in self.syms]
        self.symname = {s[0]: s[1] for s in self.syms}
        self.symobj = {s[0]: s[2] for s in self.syms}
        rj = json.load(open(os.path.join(bdir, 'reccmp.json')))['data']
        self.rec = {}
        self.o2r = {}
        self.r2o = {}
        self.d2o = {}  # vtables (the only paired data in reccmp.json)
        for e in rj:
            try:
                oa = int(e['address'], 16)
            except Exception:
                continue
            self.rec[oa] = e
            if e.get('recomp'):
                ra = int(e['recomp'], 16)
                self.o2r[oa] = ra
                if e.get('type', 1) == 1:
                    self.r2o.setdefault(ra, oa)
                else:
                    self.d2o.setdefault(ra, oa)
        self.lo = min(va for va, sz, rp in self.img.secs)
        self.hi = max(va + sz for va, sz, rp in self.img.secs)
        self.cat = cat
        self.canon_map = {}
        for a, h in cat.helpers.items():
            if h['size'] >= 8 or h['scannable']:  # 'ret' / 'return 0' bodies are folded across everything
                self.canon_map.setdefault(canon(h['toks']), a)
        self._cmemo = {}
        self.bodymapped = set()  # original helpers some call of ours was mapped to by body identity only

    def extent(self, ra):
        k = bisect.bisect_right(self.addrs, ra)
        end = self.addrs[k] if k < len(self.addrs) else ra + 0x4000
        return min(end - ra, 0x8000)

    def decode(self, ra):
        return [(a, s, m, tuple(self.tr(m, op) for op in ops)) for a, s, m, ops in decode(self.img, ra, self.extent(ra))]

    def tr(self, m, op):
        """our absolute addresses -> original ones (call targets, vtables); other image addresses -> UNK, which
        matches any literal of a pattern (our data is laid out differently and is not paired in reccmp.json)"""
        k = op[0]
        if k == 't' and m == 'call':
            h = self.call_map(op[1])
            return ('t', h) if h is not None else ('t', ('ours', op[1]))
        return self.img.norm_abs(m, op, self.lit)

    def lit(self, v):
        return self.d2o.get(v) or self.r2o.get(v)

    def call_map(self, t):
        if t in self._cmemo:
            return self._cmemo[t]
        r = self.r2o.get(t)
        if r is None:
            ins = decode(self.img, t, 8)
            if ins and ins[0][2] == 'jmp' and ins[0][3] and ins[0][3][0][0] == 't':
                t2 = ins[0][3][0][1]
                r = self.r2o.get(t2)
                if r is None:
                    t = t2
        if r is None:
            # an unannotated copy named after the original (view-class / file-local twin): FUN_<addr> in the name
            m = re.search(r'FUN_00([0-9a-f]{6})', self.symname.get(t, ''))
            if m and int(m.group(1), 16) in self.cat.helpers:
                r = int(m.group(1), 16)
        if r is None:
            sz = self.extent(t)
            if sz <= MAX_HELPER + 32:
                toks, _ = make_pattern(decode(self.img, t, sz))
                if toks:
                    r = self.canon_map.get(canon(toks))
                    if r is not None:
                        self.bodymapped.add(r)
        self._cmemo[t] = r
        return r

    def name(self, ra):
        k = bisect.bisect_right(self.addrs, ra) - 1
        return self.symname.get(self.addrs[k], '?') if k >= 0 else '?'


def orig_call_map(cat):
    def f(t):
        t = cat.thunk.get(t, t)
        return t if t in cat.helpers else None
    return f


# ------------------------------------------------------------------------------------------------- comparison


def helper_label(cat, ours, c):
    mem = cat.classes[c]['members']
    nm = None
    for a in mem:
        e = ours.rec.get(a) if ours else None
        if e and e.get('name') and not e['name'].startswith('FUN_'):
            nm = e['name']
            break
    if nm is None:
        nm = cat.helpers[c]['name']
    lab = '0x%x %s' % (c, nm)
    if len(mem) > 1:
        lab += ' (+%d same-body)' % (len(mem) - 1)
    if not cat.classes[c]['scannable']:
        lab += ' [call-only]'
    return lab


def compare(cat, funcs, ours, oa, tol, cache=None):
    ins_o = funcs.get(oa)
    if ins_o is None:
        return None
    ra = ours.o2r.get(oa)
    self_cls = cat.helpers[oa]['cls'] if oa in cat.helpers else None
    ev_o = scan_function(cat, ins_o, orig_call_map(cat), tol, self_cls)
    ev_r = scan_function(cat, ours.decode(ra), orig_call_map(cat), tol, self_cls) if ra else []
    so, sr = site_strings(ev_o), site_strings(ev_r)
    rows = []
    for c in sorted(c for c in set(so) | set(sr) if c < GAME_END):  # library callees: CRT pairing is incomplete
        a, b = so.get(c, ''), sr.get(c, '')
        if a == b:
            continue
        body = any(h in ours.bodymapped for x0, c2, k, x1, h in ev_r if c2 == c and k == 'C')
        rows.append(dict(cls=c, orig=a, ours=b, body=body,
                         e_o=a.count('E'), c_o=a.count('C'), e_r=b.count('E'), c_r=b.count('C')))
    # our direct calls to SMALL functions that could not be mapped to an original address: a call-count row of
    # this function may be an artefact of that (suspect)
    unm = []
    if ra:
        for x, sz, m, ops in ours.decode(ra):
            if m == 'call' and ops and ops[0][0] == 't' and isinstance(ops[0][1], tuple):
                t = ops[0][1][1]
                if ours.extent(t) <= MAX_CALLEE:
                    unm.append(ours.symname.get(t, '0x%x' % t))
    return dict(addr=oa, ours=ra, ev_o=ev_o, ev_r=ev_r, so=so, sr=sr, rows=rows, unmapped=unm)


def classify(r, tr=None):
    """reading of a differing helper row. r: exact-mode row; tr: the same helper's tolerant-mode row or None"""
    eo, co, er, cr = r['e_o'], r['c_o'], r['e_r'], r['c_r']
    if tr is not None:
        eo, er = max(eo, tr['e_o']), max(er, tr['e_r'])
    if co == cr:
        return 'EXPANDED-ONLY (weak)'
    if co > cr:
        return 'CUT-EARLIER' if er - eo >= co - cr else 'ORIG-CALLS-MORE'
    return 'CUT-LATER' if eo - er >= cr - co else 'OURS-CALLS-MORE'


def rle(st):
    """long site strings as runs: EEEEECC -> E5 C2"""
    if not st:
        return '-'
    if len(st) <= 16:
        return st
    out = []
    for ch in st:
        if out and out[-1][0] == ch:
            out[-1][1] += 1
        else:
            out.append([ch, 1])
    return ' '.join('%s%d' % (c, n) for c, n in out)


def strong(r):
    return r['c_o'] != r['c_r']


def score(r):
    return abs(r['e_o'] - r['e_r']) + abs(r['c_o'] - r['c_r'])


def print_cmp(cat, ours, res, verbose=False):
    oa = res['addr']
    e = ours.rec.get(oa, {})
    print('0x%x %s  %.1f%%  ours %s' % (oa, e.get('name', ''), 100 * (e.get('matching') or 0),
                                         '0x%x' % res['ours'] if res['ours'] else '-'))
    allc = sorted(set(res['so']) | set(res['sr']))
    for c in allc:
        a, b = res['so'].get(c, ''), res['sr'].get(c, '')
        mark = '  ' if a == b else '!!'
        print('  %s %-58s orig %-14s ours %-14s' % (mark, helper_label(cat, ours, c)[:58], a or '-', b or '-'))
    if verbose:
        for side, ev in (('orig', res['ev_o']), ('ours', res['ev_r'])):
            print('  %s events:' % side)
            for a, c, k, end, h in ev:
                print('    0x%x %s 0x%x%s' % (a, k, c, ('' if h in (None, c) else ' (called 0x%x)' % h)))


# ----------------------------------------------------------------------------------------------- validation

# Expected from the worker notes (orig side). Each entry: (function, helper, expected orig site string regex,
# note). Ours is printed for information.
VALIDATE = [
    (0x4d5720, 0x431ef0, r'^E+C+$', 'b121: dot expanded in tests 1-2, called in test 3 and 4'),
    (0x4d5720, 0x43d230, r'C{3}', 'b121: -= called x3 in test 4'),
    (0x4d5720, 0x4d5be0, r'C', 'b121: cross called in test 4'),
    (0x473250, 0x473b30, r'^E{3}C{4}$|E+C{4}', 'b133: pool accessor expanded pools 1-3, called pools 4-7'),
    (0x4e0560, 0x4e0d40, r'C', 'b112: 0x4e0d40 called once (case 5)'),
    (0x4e0560, 0x4ddad0, r'C{3}', 'b112: 3x matrix product 0x4ddad0 called'),
    (0x4c84c0, 0x43b860, r'C', 'b111: sUnk0x08 ctor called in the inlined sModelMesh ctor loop'),
    (0x4bda20, 0x43b860, r'C', 'b126/b104: sUnk0x08 ctor called inside an expanded array-ctor loop'),
]


def validate(cat, funcs, ours, tol):
    print('== validation (expected original site strings, from notes/workers/b111 b112 b121 b126 b133)')
    hits = miss = 0
    for fa, ha, rx, note in VALIDATE:
        res = compare(cat, funcs, ours, fa, tol)
        if ha not in cat.helpers:
            print('  MISS  0x%x / 0x%x: helper not in catalogue (%s)' % (fa, ha, note))
            miss += 1
            continue
        c = cat.helpers[ha]['cls']
        so, sr = res['so'].get(c, ''), res['sr'].get(c, '')
        ok = re.search(rx, so) is not None
        hits += ok
        miss += not ok
        print('  %-4s  0x%x %-40s orig %-12s ours %-12s %s' % ('HIT' if ok else 'MISS', fa,
                                                               helper_label(cat, ours, c)[:40], so or '-', sr or '-',
                                                               note))
    print('  %d hit / %d miss' % (hits, miss))
    # SetRenderState in 0x4e0560 (b112: 25 expanded, then 15 calls)
    res = compare(cat, funcs, ours, 0x4e0560, tol)
    for c, s in sorted(res['so'].items()):
        if len(s) >= 10:
            print('  0x4e0560 long site string: %s orig %s ours %s' % (helper_label(cat, ours, c)[:50], s,
                                                                        res['sr'].get(c, '')))
    return hits, miss


def compare_many(cat, funcs, ours, addrs, tol, jobs):
    """{addr: compare() result without event lists}, in parallel"""
    G.update(cat=cat, funcs=funcs, ours=ours)
    out = {}
    if jobs > 1 and len(addrs) > 20:
        import multiprocessing as mp
        with mp.Pool(jobs, initializer=_init_worker, initargs=(ours.bdir, tol)) as pool:
            for r in pool.imap_unordered(_work, [(a, tol) for a in addrs], chunksize=4):
                if r:
                    out[r['addr']] = r
    else:
        for a in addrs:
            r = _work((a, tol))
            if r:
                out[a] = r
    return out


def fp_check(cat, funcs, ours, tol, n=40, verbose=False, jobs=6):
    """100%% functions (scanner-degenerate: tests mapping + bounds) and register/slot-only residue functions"""
    exact = [a for a, e in ours.rec.items() if e.get('matching') == 1.0 and e.get('type', 1) == 1 and a in funcs
             and len(funcs[a]) > 60]
    exact.sort(key=lambda a: -len(funcs[a]))
    bad = 0
    tot = 0
    fj = os.path.join(SHARED, 'notes', 'progress', 'fnindex.json')
    try:
        rows = json.load(open(fj))['functions']
    except Exception as ex:
        print('  fnindex.json not read: %s' % ex)
        rows = []
    allc = set(exact[:n]) | {int(r['addr'], 16) for r in rows}
    allc = [a for a in allc if a in funcs and a in ours.o2r]
    R = compare_many(cat, funcs, ours, allc, tol, jobs)
    for a in exact[:n]:
        res = R[a]
        tot += 1
        if res['rows']:
            bad += 1
            print('  100%% but differs: 0x%x %s' % (a, [(r['cls'], r['orig'], r['ours']) for r in res['rows']][:4]))
    print('  100%% functions (biggest %d): %d with any site difference' % (tot, bad))
    # functions by fnindex verdict class: register/slot/scheduling/tie residue should show ~no site difference,
    # 'inline' verdicts should show more
    by = defaultdict(list)
    for r in rows:
        by[r.get('class') or 'unknown'].append(int(r['addr'], 16))
    for cl in ('register', 'slot', 'scheduling', 'tie', 'inline', 'structure', 'data', 'unknown'):
        bad = tot = 0
        badc = 0
        ex = []
        for a in by.get(cl, []):
            if a not in funcs or a not in ours.o2r:
                continue
            res = R.get(a)
            if res is None:
                continue
            tot += 1
            if any(r['c_o'] != r['c_r'] for r in res['rows']):
                badc += 1
            if res['rows']:
                bad += 1
                if len(ex) < 6:
                    ex.append('0x%x %s' % (a, ' '.join('%x:%s/%s' % (r['cls'], r['orig'] or '-', r['ours'] or '-')
                                                        for r in res['rows'][:2])))
        print('  fnindex class %-10s: %3d of %3d functions show a site difference, %3d a CALL-count difference'
              % (cl, bad, tot, badc))
        for e in ex[:6 if verbose else 0]:
            print('      ' + e)


# ---------------------------------------------------------------------------------------------------- report


def _work(args):
    oa, tol = args
    res = compare(G['cat'], G['funcs'], G['ours'], oa, tol)
    if res is None:
        return None
    if not res['rows']:
        res.pop('ev_o')
        res.pop('ev_r')
    return res


G = {}


def srcmap(e):
    """orig address -> nearest preceding '(file:line)' in reccmp's diff of the function (our source line)"""
    pts = []
    cur = None
    for blk in e.get('diff') or []:
        for sl in blk[1] if len(blk) > 1 else []:
            if not isinstance(sl, dict):
                continue
            for kind in ('both', 'orig', 'recomp'):
                for ln in sl.get(kind, []):
                    m = re.search(r'\(([\w.]+:\d+)\)\s*$', ln[1])
                    if m:
                        cur = m.group(1)
                    if kind != 'recomp' and cur and ln[0]:
                        pts.append((int(ln[0], 16), cur))
    pts.sort()
    return pts


def src_at(pts, a):
    k = bisect.bisect_right([p[0] for p in pts], a) - 1
    return pts[k][1] if k >= 0 else None


def report(cat, funcs, ours, tol, path, min_bytes, jobs):
    todo = [oa for oa, e in ours.rec.items() if e.get('type', 1) == 1 and e.get('recomp') and oa in funcs
            and oa < GAME_END and (e.get('matching') or 0) < 1.0]
    R = compare_many(cat, funcs, ours, todo, False, jobs)
    flagged = [a for a, r in R.items() if any(strong(x) for x in r['rows'])]
    RT = compare_many(cat, funcs, ours, flagged, True, jobs)
    sizes, _, _ = load_orig_funcs()
    rows = []
    weak = []
    units = {}
    for ad, nm, obj, isf in ours.syms:
        units[ad] = obj.replace('.cpp.obj', '.cpp').replace('.c.obj', '.c').replace('.obj', '')
    nstub = 0
    nflip = 0
    for a, r in R.items():
        if not r['rows']:
            continue
        if units.get(r['ours'], '').startswith('stubs'):
            nstub += 1  # a dummy stub body, not a reconstruction
            continue
        e = ours.rec[a]
        unb = int(round(sizes.get(a, 0) * (1 - (e.get('matching') or 0))))
        if unb < min_bytes:
            continue
        if any(strong(x) for x in r['rows']):
            rows.append((unb, r, e))
        elif sum(x['e_o'] for x in r['rows']) == sum(x['e_r'] for x in r['rows']):
            nflip += 1  # same number of expansions, attributed to look-alike helpers (2- vs 3-component ops)
        else:
            weak.append((unb, r, e))
    rows.sort(key=lambda x: (-x[0], x[1]['addr']))
    weak.sort(key=lambda x: (-x[0], x[1]['addr']))
    out = []
    out.append('# Inline helper sites: original vs ours (tools/inlsites.py, worker inl1)')
    out.append('')
    out.append('Generated %s from build %s. Per function below 100%%: the small helpers (body <= %d bytes scanned for'
               % (__import__('time').strftime('%Y-%m-%d %H:%M'), ours.bdir, MAX_HELPER))
    out.append('expansions, <= %d bytes calls recorded) whose sites differ between the original and our build. Site string'
               % MAX_CALLEE)
    out.append("= the helper's sites in address order: E = expanded inline (pattern found), C = called out of line.")
    out.append('"exact" = contiguous pattern match, "tol" = tolerant match (gaps, constants folded / held in registers,')
    out.append('swapped x87 operands).')
    out.append('')
    out.append('Kinds (from the CALL counts: exact on the original side; on our side they depend on mapping our call targets')
    out.append('back to original addresses - "trust" flags rows where some small call of ours stayed unmapped or a helper')
    out.append('was identified by body only, and functions below 50% where a call difference more likely means unfinished')
    out.append('code than an inline decision):')
    out.append('- CUT-EARLIER: same number of sites, the original CALLS at sites ours expands -> its inline budget ran out')
    out.append('  sooner: ours has more budget (caller smaller / fewer charged sites) or fewer candidate sites before the cut')
    out.append('  (rules I1, I2, I6, I7, I11). The first C in the original string is the cut.')
    out.append('- CUT-LATER: the reverse (ours calls where the original expands).')
    out.append('- ORIG-CALLS-MORE / OURS-CALLS-MORE: call counts differ and the recognised expansions do not account for it')
    out.append('  (expansion not recognised, or the code really differs: a helper ours does not use, a ctor ours inlines that')
    out.append('  the original calls from an array loop, ...).')
    out.append('- EXPANDED-ONLY (weak, second table): only the number of recognised expansions differs. Often scheduling or')
    out.append('  register differences that break the pattern in one build; measured noise: see notes/workers/inl1.md.')
    out.append('Helpers that emit no code (empty ctors: the I2/I7 "empty sites") are invisible to this tool.')
    out.append("\"src\" = our source line nearest to the original's first unmirrored call site (from reccmp's diff; blank")
    out.append('when the diff has no line there).')
    out.append('')
    out.append('Scanned %d functions below 100%%; %d with a call-count difference, %d with expansion-only differences '
               '(listed if unmatched bytes >= %d; %d stub bodies skipped; %d functions whose only difference is which'
               % (len(R), len(rows), len(weak), min_bytes, nstub, nflip))
    out.append('look-alike helper claims the same number of expansions are not listed).')
    out.append('')
    out.append('## Call-count differences (strong), ranked by unmatched bytes')
    out.append('')
    out.append('| # | function | unit | name | score | unmatched B | helper | orig exact | ours exact | orig tol | ours tol '
               '| kind | src | trust |')
    out.append('|---|---|---|---|---|---|---|---|---|---|---|---|---|---|')
    k = 0
    for unb, r, e in rows:
        k += 1
        first = True
        rt = RT.get(r['addr'])
        trows = {x['cls']: x for x in (rt['rows'] if rt else [])}
        tso = rt['so'] if rt else {}
        tsr = rt['sr'] if rt else {}
        pts = srcmap(e)
        for row in sorted(r['rows'], key=lambda x: -score(x)):
            if not strong(row):
                continue
            c = row['cls']
            src = ''
            evo = [x for x in r.get('ev_o', []) if x[1] == c and x[2] == 'C']
            if evo:
                n_same = min(row['c_o'], row['c_r'])
                pick = evo[-(row['c_o'] - n_same)] if row['c_o'] > n_same else evo[0]
                src = src_at(pts, pick[0]) or ''
            trust = []
            if r.get('unmapped'):
                trust.append('SUSPECT: %d unmapped small call(s) in ours (%s)' % (
                    len(r['unmapped']), ', '.join(sorted(set(r['unmapped']))[:2])))
            if row.get('body'):
                trust.append('ours mapped by body only')
            if (e.get('matching') or 0) < 0.5:
                trust.append('low score: unfinished code?')
            out.append('| %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s |' % (
                k if first else '', '0x%x' % r['addr'] if first else '',
                units.get(r['ours'], '') if first else '', (e.get('name') or '')[:40] if first else '',
                '%.1f' % (100 * (e.get('matching') or 0)) if first else '', unb if first else '',
                helper_label(cat, ours, c)[:60], rle(row['orig']), rle(row['ours']),
                rle(tso.get(c, '')), rle(tsr.get(c, '')), classify(row, trows.get(c)), src,
                '; '.join(trust) or 'ok'))
            first = False
    out.append('')
    out.append('## Expansion-only differences (weak), ranked by unmatched bytes (top 60)')
    out.append('')
    out.append('| function | unit | score | unmatched B | helper | orig exact | ours exact |')
    out.append('|---|---|---|---|---|---|---|')
    for unb, r, e in weak[:60]:
        for row in r['rows'][:3]:
            out.append('| 0x%x | %s | %.1f | %d | %s | %s | %s |' % (
                r['addr'], units.get(r['ours'], ''), 100 * (e.get('matching') or 0), unb,
                helper_label(cat, ours, row['cls'])[:60], rle(row['orig']), rle(row['ours'])))
    open(path, 'w', encoding='utf-8').write('\n'.join(out) + '\n')
    print('wrote %s: %d functions with a call-count difference, %d expansion-only (of %d scanned)'
          % (path, len(rows), len(weak), len(R)))
    return rows


def _init_worker(bdir, tol):
    cat, funcs, names = build_orig()
    G.update(cat=cat, funcs=funcs, ours=Ours(bdir, cat))


# ------------------------------------------------------------------------------------------------------ main


def main():
    if sys.argv[1:2] == ['--scan']:
        # the inlinescan report, folded here (plan_1214 2.4): python tools/inlsites.py --scan [inlinescan args]
        import inlinescan
        old = sys.argv
        sys.argv = [old[0] + ' --scan'] + old[2:]
        try:
            return inlinescan.main()
        finally:
            sys.argv = old
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--tolerant', action='store_true')
    ap.add_argument('--validate', action='store_true')
    ap.add_argument('--fp', action='store_true', help='false-positive check (100%% and register-residue functions)')
    ap.add_argument('--report')
    ap.add_argument('--min-bytes', type=int, default=0)
    ap.add_argument('--helper')
    ap.add_argument('--build', default=builddir.default())
    ap.add_argument('--rebuild', action='store_true')
    ap.add_argument('--jobs', type=int, default=6)
    ap.add_argument('--stats', action='store_true')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    cat, funcs, names = build_orig(a.rebuild)
    if a.stats:
        sc = sum(1 for c in cat.classes.values() if c['scannable'])
        print('helpers %d, classes %d, scannable classes %d' % (len(cat.helpers), len(cat.classes), sc))
        return
    if a.helper:
        h = int(a.helper, 16)
        c = cat.helpers[h]['cls'] if h in cat.helpers else None
        if c is None:
            print('0x%x is not in the catalogue' % h)
            return
        print('class 0x%x members %s scannable %s' % (c, ['0x%x' % m for m in cat.classes[c]['members']],
                                                      cat.classes[c]['scannable']))
        tot = Counter()
        for fa in sorted(funcs):
            ev = [x for x in scan_function(cat, funcs[fa], orig_call_map(cat), a.tolerant,
                                           cat.helpers[fa]['cls'] if fa in cat.helpers else None, only=c) if x[1] == c]
            if ev:
                s = ''.join(x[2] for x in ev)
                tot.update(s)
                print('  0x%x %-40s %s' % (fa, names.get(fa, '')[:40], s))
        print('  total %s' % dict(tot))
        return
    ours = Ours(a.build, cat)
    if a.validate:
        validate(cat, funcs, ours, a.tolerant)
    if a.fp:
        fp_check(cat, funcs, ours, a.tolerant, verbose=a.v, jobs=a.jobs)
    if a.report:
        report(cat, funcs, ours, a.tolerant, a.report, a.min_bytes, a.jobs)
    for s in a.addrs:
        res = compare(cat, funcs, ours, int(s, 16), a.tolerant)
        if res is None:
            print('%s: not an original function' % s)
            continue
        print_cmp(cat, ours, res, a.v)


if __name__ == '__main__':
    main()
