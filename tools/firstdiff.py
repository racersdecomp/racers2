#!/usr/bin/env python
"""firstdiff.py 0xADDR [--all] [--json] [--no-ties] [--ties] [--max N]

For ONE function: where does our code first diverge from the original, and WHY (what kind of divergence)?
Meant for the TOP-DOWN ORDER of notes/big_brief.md: tells a worker whether the first difference is a root cause
(prefix-causal: operand-order tie, scheduling, block structure) or a likely knock-on (whole-function: registers,
stack slots, frame, inlining budget).

Inputs: build/reccmp.json (reccmp's aligned diff of the last build - run tools/cmp.sh first), the original exe and our
build exe (capstone: full listings, basic blocks, frame facts), build/LEGORacers2.map (end of our function),
tools/tiepredict.py (symbol/temp ids of the commutative compares; run automatically when an OPERAND-ORDER TIE is
among the reported divergences, ~10 s, --no-ties to skip).

Output
  1. FRAME / SHAPE: whole-function facts, ours vs orig: frame size, callee-saved pushes (where), calls, branches,
     loops, returns. A difference here is whole-function by definition.
  2. FIRST DIVERGENCE (+ the first PREFIX-CAUSAL one when they differ): addresses, basic block, class, causal kind.
  3. The next divergences that are NOT knock-ons of earlier ones (default 3; --max N, --all for every cluster);
     knock-ons (same register mapping, same stack-slot shift, frame-size shift) are counted and named.

Classes (heuristic - "unclassified" is printed instead of guessing):
  STRUCTURE            call / branch present on one side only, different branch shape      (fix with the block map)
  INLINE               one side calls a function whose body the other side expanded         (inliner budget: whole-function)
  OPERAND-ORDER TIE    commutative operands swapped (fld a;fmul b vs fld b;fmul a)          (prefix-causal: symbol/temp ids)
  SCHEDULING           the same instructions in another order inside a block               (prefix-causal)
  REGISTER             same op, different register                                         (whole-function: allocation)
  STACK-SLOT           same op, different [esp/ebp+N]                                      (whole-function: slot packing)
  SPILL/EXTRA-INSTR    instructions only on one side (stack temp, register copy, extra)    (whole-function unless it is a value shape)
  FRAME-SIZE           sub esp,N / push-ecx differs                                         (whole-function)
  CONSTANT/NAMING      only an immediate, field offset, symbol or callee name differs      (local)
Causal kinds: PREFIX-CAUSAL = later code cannot change it (fix the EARLIEST one first); WHOLE-FUNCTION = later code
reaches back (settle these last); LOCAL = independent of order.
Not covered: instructions the aligner pairs differently from a human reader (a swapped pair split into delete+insert
groups far apart is only recognised inside one basic block).
"""
import argparse
import bisect
import csv
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
def _shared():
    v = os.environ.get('LR2_SHARED')
    if v:
        return v
    try:    # a worktree: the main checkout (holder of iso/, ghidra_out2/) is the parent of the common git dir
        c = subprocess.run(['git', 'rev-parse', '--git-common-dir'], cwd=ROOT, capture_output=True, text=True).stdout.strip()
        main = os.path.dirname(os.path.abspath(os.path.join(ROOT, c)))
        if os.path.exists(os.path.join(main, 'iso')):
            return main
    except Exception:
        pass
    return ROOT


SHARED = _shared()
ORIG_EXE = os.path.join(SHARED, 'iso', 'install', 'LEGO Racers 2.exe')
BUILD = os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build'))

REG32 = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp', 'esp')
SUBREG = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx', 'dl': 'edx', 'dh': 'edx',
          'dx': 'edx', 'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp', 'sp': 'esp'}
REG_RE = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?si|e?di|e?bp|e?sp)\b|\bst\(\d\)')
STK_RE = re.compile(r'\[(esp|ebp) ([+-]) (0x[0-9a-f]+|\d+)\]')
NUM_RE = re.compile(r'\b0x[0-9a-f]+\b|\b\d+\b')
NAME_RE = re.compile(r'[A-Za-z_?@$][\w?@$:.<>~`\']*')
SIZEWORDS = {'byte', 'word', 'dword', 'qword', 'tbyte', 'ptr', 'st', 'short', 'near', 'far'}
COMMUT = {'fmul', 'fadd', 'imul', 'add', 'and', 'or', 'xor', 'fmulp', 'faddp'}
LOADS = {'fld', 'mov', 'fild', 'movzx', 'movsx'}
PREFIX_CLASSES = {'OPERAND-ORDER TIE', 'SCHEDULING', 'STRUCTURE'}
LOCAL_CLASSES = {'CONSTANT/NAMING'}


# ----------------------------------------------------------------------------------------------- disassembly
def load_pe(path):
    import pefile
    pe = pefile.PE(path, fast_load=True)
    return pe, open(path, 'rb').read()


def read_va(pe, data, va, n):
    off = pe.get_offset_from_rva(va - pe.OPTIONAL_HEADER.ImageBase)
    return data[off:off + n]


class Ins:
    __slots__ = ('va', 'size', 'mn', 'ops', 'tgt', 'text')

    def __init__(self, va, size, mn, ops):
        self.va, self.size, self.mn, self.ops = va, size, mn, ops
        self.tgt = None
        self.text = (mn + ' ' + ops).strip()
        if (mn == 'call' or mn == 'jmp' or mn.startswith('j')) and re.fullmatch(r'0x[0-9a-f]+', ops):
            self.tgt = int(ops, 16)


def disasm_func(pe, data, start, end):
    """Recursive descent from start inside [start, end): returns instructions sorted by address."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    code = read_va(pe, data, start, end - start + 16)
    seen = {}
    work = [start]
    while work:
        a = work.pop()
        while start <= a < end and a not in seen:
            ci = next(md.disasm(code[a - start:a - start + 16], a, 1), None)
            if ci is None:
                break
            ins = Ins(ci.address, ci.size, ci.mnemonic, ci.op_str)
            seen[a] = ins
            a += ci.size
            if ins.mn.startswith('ret'):
                break
            if ins.mn == 'jmp':
                if ins.tgt is not None:
                    work.append(ins.tgt)
                else:
                    m = re.search(r'\*4 \+ (0x[0-9a-f]+)\]', ins.ops)
                    if m:
                        t = int(m.group(1), 16)
                        while start <= t < end:
                            v = int.from_bytes(read_va(pe, data, t, 4), 'little')
                            if not (start <= v < end):
                                break
                            work.append(v)
                            t += 4
                break
            if ins.mn.startswith('j') and ins.tgt is not None:
                work.append(ins.tgt)
    return [seen[k] for k in sorted(seen)]


def build_blocks(inss, start):
    leaders = {start}
    for i, ins in enumerate(inss):
        if ins.mn == 'jmp' or ins.mn.startswith('j') or ins.mn.startswith('ret'):
            if ins.tgt is not None:
                leaders.add(ins.tgt)
            if i + 1 < len(inss):
                leaders.add(inss[i + 1].va)
    ls = sorted(leaders)
    return ls


def block_of(leaders, va):
    return max(0, bisect.bisect_right(leaders, va) - 1)


class Func:
    pass


def analyse(pe, data, start, end):
    f = Func()
    f.start, f.end = start, end
    f.ins = disasm_func(pe, data, start, end)
    f.leaders = build_blocks(f.ins, start)
    f.addrs = [i.va for i in f.ins]
    f.calls = [i for i in f.ins if i.mn == 'call']
    f.jumps = [i for i in f.ins if i.mn == 'jmp' or i.mn.startswith('j')]
    f.rets = [i for i in f.ins if i.mn.startswith('ret')]
    f.back = [i for i in f.jumps if i.tgt is not None and i.tgt <= i.va]
    # frame
    fr = 0
    ebp = False
    pushes = []
    first_branch = None
    for idx, ins in enumerate(f.ins):
        if first_branch is None and (ins.mn == 'call' or ins.mn.startswith('j')):
            first_branch = idx
        if ins.mn == 'push' and ins.ops in ('ebx', 'esi', 'edi', 'ebp'):
            if ins.ops == 'ebp' and idx == 0:
                ebp = True
            elif idx < 24 or True:
                pushes.append((idx, ins.va, ins.ops))
    # frame size: leading sub esp / push ecx / chkstk
    for idx, ins in enumerate(f.ins[:10]):
        if ins.mn == 'sub' and ins.ops.startswith('esp, '):
            try:
                fr += int(ins.ops[5:], 0)
            except ValueError:
                pass
        elif ins.mn == 'push' and ins.ops == 'ecx' and fr == 0 and idx < 2:
            fr = 4
        elif ins.mn == 'mov' and ins.ops.startswith('eax, 0x') and idx + 1 < len(f.ins) and f.ins[idx + 1].mn == 'call':
            try:
                v = int(ins.ops[5:], 0)
                if v >= 0x1000:
                    fr = v
            except ValueError:
                pass
        elif ins.mn in ('call',) or ins.mn.startswith('j'):
            break
    f.frame = fr
    f.ebp = ebp
    f.pushes = pushes
    f.first_branch_idx = first_branch
    f.pops = [i for i in f.ins if i.mn == 'pop' and i.ops in ('ebx', 'esi', 'edi', 'ebp')]
    return f


def push_where(f):
    """Callee-saved pushes: 'esi@entry' or 'edi@B3(+0x10, after N calls)'."""
    out = []
    for idx, va, reg in f.pushes:
        blk = block_of(f.leaders, va)
        ncall = sum(1 for c in f.calls if c.va < va)
        early = f.first_branch_idx is None or idx < f.first_branch_idx
        if early:
            out.append('%s@entry' % reg)
        else:
            out.append('%s@B%d(after %d call%s)' % (reg, blk, ncall, '' if ncall == 1 else 's'))
    return out


# ----------------------------------------------------------------------------------------------- text analysis
def split_ins(text):
    text = re.sub(r'\s*\t\(.*?\)\s*$', '', text).strip()
    parts = text.split(None, 1)
    mn = parts[0] if parts else ''
    ops = parts[1] if len(parts) > 1 else ''
    if mn in ('rep', 'repne', 'repe', 'lock') and ops:
        p2 = ops.split(None, 1)
        mn = mn + ' ' + p2[0]
        ops = p2[1] if len(p2) > 1 else ''
    return mn, ops


def reg_canon(r):
    return r if r.startswith('st(') else SUBREG.get(r, r)


def shape(ops):
    """(shape string, stack tuples, register list, residual token list) - the residual = numbers and names."""
    stk = [(m.group(1), m.group(2) + str(int(m.group(3), 0))) for m in STK_RE.finditer(ops)]
    s = STK_RE.sub('[STK]', ops)
    regs = [m.group(0) for m in REG_RE.finditer(s)]
    s2 = REG_RE.sub('R', s)
    resid = []

    def numsub(m):
        resid.append(m.group(0))
        return 'K'
    s3 = NUM_RE.sub(numsub, s2)

    def namesub(m):
        w = m.group(0)
        if w in SIZEWORDS or w in ('R', 'K', 'STK'):
            return w
        resid.append(w)
        return 'N'
    s4 = NAME_RE.sub(namesub, s3)
    return s4, stk, regs, resid


def addr_swap(a, b):
    ma, mb = mem_ops(a[1]), mem_ops(b[1])
    if len(ma) != len(mb) or not ma:
        return False
    for x, y in zip(ma, mb):
        rx, ry = REG_RE.findall(x) if False else [m.group(0) for m in REG_RE.finditer(x)], [m.group(0) for m in REG_RE.finditer(y)]
        if sorted(rx) != sorted(ry):
            return False
    return STK_RE.sub('', a[1]) != '' and a[1] != b[1] and \
        re.sub(r'\[[^\]]*\]', '[M]', a[1]) == re.sub(r'\[[^\]]*\]', '[M]', b[1])


def has_stack(ops):
    return bool(STK_RE.search(ops)) or ' ptr [esp' in ops or '[esp]' in ops


def pair_kinds(a, b):
    """a, b: (mn, ops). Returns set of kinds or None when the operand structure differs."""
    if a[0] != b[0]:
        return None
    sa, ska, ra, qa = shape(a[1])
    sb, skb, rb, qb = shape(b[1])
    if sa != sb:
        return None
    kinds = set()
    if ra != rb:
        kinds.add('REGISTER')
    if ska != skb:
        kinds.add('STACK-SLOT')
    if qa != qb:
        kinds.add('CONSTANT/NAMING')
    return kinds


def reg_pairs(a, b):
    sa = shape(a[1])
    sb = shape(b[1])
    return [(x, y) for x, y in zip(sa[2], sb[2]) if x != y]


def stk_pairs(a, b):
    sa = shape(a[1])
    sb = shape(b[1])
    return [(x, y) for x, y in zip(sa[1], sb[1]) if x != y]


def mem_ops(ops):
    return re.findall(r'\[[^\]]*\]', ops)


# ----------------------------------------------------------------------------------------------- groups / clusters
class Group:
    pass


def groups_from_json(diff):
    """Flatten reccmp's JSON diff into ordered replace groups with their position."""
    groups = []
    last_orig = None
    last_rec = None
    for hunk in diff:
        for ch in hunk[1]:
            if 'both' in ch:
                for o_va, text, r_va in ch['both']:
                    if o_va:
                        last_orig = int(o_va, 16)
                    if r_va:
                        last_rec = int(r_va, 16)
            else:
                g = Group()
                g.O = [(int(a, 16), split_ins(t)) for a, t in ch.get('orig', [])]
                g.R = [(int(a, 16), split_ins(t)) for a, t in ch.get('recomp', [])]
                g.prev_orig = last_orig
                g.prev_rec = last_rec
                g.o_va = g.O[0][0] if g.O else None
                g.r_va = g.R[0][0] if g.R else None
                groups.append(g)
                if g.O:
                    last_orig = g.O[-1][0]
                if g.R:
                    last_rec = g.R[-1][0]
    return groups


def txt(p):
    return (p[0] + ' ' + p[1]).strip()


def classify_group(g):
    """Sets g.cls, g.detail (short). Does not know about other groups."""
    O = [p for _, p in g.O]
    R = [p for _, p in g.R]
    nOc = sum(1 for p in O if p[0] == 'call')
    nRc = sum(1 for p in R if p[0] == 'call')
    nOj = sum(1 for p in O if p[0].startswith('j'))
    nRj = sum(1 for p in R if p[0].startswith('j'))
    g.detail = ''
    g.pairs = []
    if not O or not R:
        side = 'orig' if O else 'ours'
        body = O or R
        if any(p[0] == 'call' or p[0].startswith('j') or p[0].startswith('ret') for p in body):
            g.cls = 'STRUCTURE'
            g.detail = 'call/branch only in %s' % side
            return
        if any(has_stack(p[1]) for p in body):
            g.cls = 'SPILL/EXTRA-INSTR'
            g.detail = 'stack temp access only in %s' % side
            return
        if all(p[0] == 'mov' and re.fullmatch(r'e?[a-z]{2}, e?[a-z]{2}', p[1]) for p in body):
            g.cls = 'SPILL/EXTRA-INSTR'
            g.detail = 'register copy only in %s' % side
            return
        g.cls = 'SPILL/EXTRA-INSTR'
        g.detail = 'extra instruction(s) only in %s' % side
        return
    # same multiset, other order
    if len(O) == len(R) and sorted(map(txt, O)) == sorted(map(txt, R)) and [txt(p) for p in O] != [txt(p) for p in R]:
        g.cls = 'SCHEDULING'
        g.detail = 'same %d instruction(s), different order' % len(O)
        return
    if len(O) == len(R) and all(a[0] == b[0] for a, b in zip(O, R)):
        # operand-order tie: adjacent load + commutative op with cross-swapped operands
        diffi = [i for i, (a, b) in enumerate(zip(O, R)) if a != b]
        tie_i = set()
        for i in range(len(O) - 1):
            a1, a2, b1, b2 = O[i], O[i + 1], R[i], R[i + 1]
            if is_tie_pair(a1, a2, b1, b2):
                tie_i.update((i, i + 1))
        if tie_i and set(diffi) <= tie_i:
            g.cls = 'OPERAND-ORDER TIE'
            i = min(tie_i)
            g.detail = 'orig loads %s first, ours %s (op %s)' % (O[i][1].split(', ')[-1], R[i][1].split(', ')[-1], O[i + 1][0])
            return
        kinds = set()
        ok = True
        for a, b in zip(O, R):
            if a == b:
                continue
            k = pair_kinds(a, b)
            if k is None:
                ok = False
                break
            kinds |= k
            g.pairs.append((a, b))
        if ok and kinds:
            if any(a[0] == 'sub' and a[1].startswith('esp,') for a, b in g.pairs) and 'CONSTANT/NAMING' in kinds:
                g.cls = 'FRAME-SIZE'
                g.detail = 'sub esp: orig %s ours %s' % tuple(next((p[1] for p in pr if p[0] == 'sub'), '?') for pr in
                                                          (O, R))
                return
            if kinds == {'REGISTER'} and all(addr_swap(a, b) for a, b in g.pairs):
                g.cls = 'OPERAND-ORDER TIE'
                a, b = g.pairs[0]
                g.detail = 'address base/index swapped: orig `%s` vs ours `%s`' % (txt(a), txt(b))
                return
            for c in ('REGISTER', 'STACK-SLOT', 'CONSTANT/NAMING'):
                if c in kinds:
                    g.cls = c
                    break
            g.detail = '+'.join(sorted(kinds)) if len(kinds) > 1 else ''
            if kinds == {'CONSTANT/NAMING'} and len(g.pairs) == 1 and g.pairs[0][0][0] == 'mov' and g.pairs[0][0][1].startswith('eax, 0x')                     and FRAME_SIZES[0] != FRAME_SIZES[1]:
                try:
                    if (int(g.pairs[0][0][1][5:], 0), int(g.pairs[0][1][1][5:], 0)) == tuple(FRAME_SIZES):
                        g.cls = 'FRAME-SIZE'
                        g.detail = 'stack-probe size (mov eax, N; call __chkstk): orig %s ours %s' % (g.pairs[0][0][1][5:], g.pairs[0][1][1][5:])
                        return
                except ValueError:
                    pass
            if kinds == {'CONSTANT/NAMING'} and all(a[0] == 'add' and b[0] == 'add' and a[1].startswith('esp, ') and b[1].startswith('esp, ')
                                                    for a, b in g.pairs) and FRAME_SIZES[0] != FRAME_SIZES[1]:
                try:
                    ia, ib = int(g.pairs[0][0][1][5:], 0), int(g.pairs[0][1][1][5:], 0)
                    if (ia, ib) == tuple(FRAME_SIZES):
                        g.cls = 'FRAME-SIZE'
                        g.detail = 'epilogue `add esp` of the frame-size difference'
                        g.epilogue = True
                        return
                except ValueError:
                    pass
            if g.cls == 'CONSTANT/NAMING' and all(a[0].startswith('j') and a[0] == b[0] and re.fullmatch(r'0x[0-9a-f]+', a[1])
                                                  for a, b in g.pairs):
                g.cls = 'JUMP-DISTANCE'
                g.detail = 'branch displacement follows a code-size difference'
                return
            if g.cls == 'CONSTANT/NAMING':
                p = g.pairs[0]
                if p[0][0] == 'call':
                    g.detail = 'callee differs: %s vs %s' % (p[0][1], p[1][1])
                else:
                    g.detail = 'orig `%s` vs ours `%s`' % (txt(p[0]), txt(p[1]))
                    if '(FLOAT)' in p[0][1] and '(DATA)' in p[1][1]:
                        g.detail += '  [float literal vs shared-constant symbol: reccmp naming noise, see brief "Shared float constants"]' 
            return
    # different shapes
    if nOj != nRj or (nOj and [p[0] for p in O if p[0].startswith('j')] != [p[0] for p in R if p[0].startswith('j')]):
        g.cls = 'STRUCTURE'
        g.detail = 'branches differ (orig %d, ours %d); if one side is an expanded helper body (cached render state, ...) see inlinecheck' % (nOj, nRj)
        return
    if nOc != nRc:
        calling = 'orig' if nOc > nRc else 'ours'
        other = R if nOc > nRc else O
        if len(other) >= 3 or abs(len(O) - len(R)) >= 3:
            tg = [p[1] for p in (O if nOc > nRc else R) if p[0] == 'call']
            g.cls = 'INLINE'
            g.detail = '%s calls %s, the other side has %d inline instruction(s)' % (calling, ', '.join(tg[:2]), len(other))
            return
        g.cls = 'STRUCTURE'
        g.detail = 'calls differ (orig %d, ours %d)' % (nOc, nRc)
        return
    if len(O) != len(R) and not nOj and not nRj and not nOc and not nRc:
        g.cls = 'SPILL/EXTRA-INSTR'
        g.detail = 'orig %d / ours %d instruction(s): extra or missing instruction(s) plus changed operands' % (len(O), len(R))
        return
    g.cls = 'unclassified'
    g.detail = 'orig %d / ours %d instruction(s), different operations' % (len(O), len(R))


def block_info(f, va):
    if va is None:
        return None
    b = block_of(f.leaders, va)
    lo = f.leaders[b]
    hi = f.leaders[b + 1] if b + 1 < len(f.leaders) else f.end
    ncall = sum(1 for c in f.calls if c.va < va)
    depth = sum(1 for j in f.back if j.tgt <= va <= j.va)
    return dict(block=b, lo=lo, hi=hi, nblocks=len(f.leaders), after_calls=ncall, loop_depth=depth)


FRAME_SIZES = [0, 0]   # orig, ours
FRAME_DELTA = [0]      # ours - orig frame size: esp-relative operands of ours are shifted by this


def opnd_last(p):
    return p[1].split(', ')[-1]


def same_opnd(x, y):
    """orig operand x == our operand y, allowing the frame-size shift on [esp + N]."""
    if x == y:
        return True
    mx, my = STK_RE.search(x), STK_RE.search(y)
    if mx and my and mx.group(1) == my.group(1) == 'esp' and STK_RE.sub('', x) == STK_RE.sub('', y):
        sx = int(mx.group(3), 0) * (1 if mx.group(2) == '+' else -1)
        sy = int(my.group(3), 0) * (1 if my.group(2) == '+' else -1)
        return sy - sx == FRAME_DELTA[0]
    return False


def is_tie_pair(a1, a2, b1, b2):
    """orig (a1, a2) vs ours (b1, b2): a load and a commutative op whose memory operands are swapped."""
    return (a2[0] in COMMUT and a1[0] in LOADS and a1[0] == b1[0] and a2[0] == b2[0] and a1 != b1
            and mem_ops(a1[1]) and mem_ops(a2[1]) and same_opnd(opnd_last(a1), opnd_last(b2))
            and same_opnd(opnd_last(a2), opnd_last(b1)) and opnd_last(a1) != opnd_last(a2))


def atomize(g):
    """Split a same-shape group (same length, same mnemonic sequence) into its independent differences."""
    if len(g.O) != len(g.R) or len(g.O) < 2 or any(a[1][0] != b[1][0] for a, b in zip(g.O, g.R)):
        return [g]
    atoms = []
    i = 0
    n = len(g.O)
    while i < n:
        if g.O[i][1] == g.R[i][1]:
            i += 1
            continue
        w = 1
        if i + 1 < n and is_tie_pair(g.O[i][1], g.O[i + 1][1], g.R[i][1], g.R[i + 1][1]):
            w = 2
        x = Group()
        x.O, x.R = g.O[i:i + w], g.R[i:i + w]
        x.prev_orig = g.prev_orig if i == 0 else g.O[i - 1][0]
        x.prev_rec = g.prev_rec if i == 0 else g.R[i - 1][0]
        x.o_va, x.r_va = x.O[0][0], x.R[0][0]
        atoms.append(x)
        i += w
    return atoms or [g]


SIMPLE_MEM = re.compile(r'\[(e[a-z]{2})(?: ([+-]) (0x[0-9a-f]+|\d+))?\]')


def simple_eff(p):
    m = SIMPLE_MEM.search(p[1])
    if not m or len(mem_ops(p[1])) != 1:
        return None
    d = 0 if not m.group(2) else int(m.group(3), 0) * (1 if m.group(2) == '+' else -1)
    return m.group(1), d


def shift_between(f, lo, hi, reg):
    t = 0
    for i in f.ins:
        if lo < i.va < hi and i.mn == 'add' and i.ops.startswith(reg + ', ') and re.fullmatch(reg + r', (0x[0-9a-f]+|\d+)', i.ops):
            t += int(i.ops.split(', ')[1], 0)
        elif lo < i.va < hi and i.mn == 'sub' and re.fullmatch(reg + r', (0x[0-9a-f]+|\d+)', i.ops):
            t -= int(i.ops.split(', ')[1], 0)
    return t


def tie_adjusted(c, d, fo, fr):
    """the same tie, with `add reg, imm` between the load and the op shifting the address register."""
    a1, a2, b1, b2 = c['O'][0][1], d['O'][0][1], c['R'][0][1], d['R'][0][1]
    if not (a2[0] in COMMUT and a1[0] in LOADS and a1[0] == b1[0] and a2[0] == b2[0] and fo and fr):
        return False
    ea1, ea2, eb1, eb2 = simple_eff(a1), simple_eff(a2), simple_eff(b1), simple_eff(b2)
    if not (ea1 and ea2 and eb1 and eb2) or len({ea1[0], ea2[0], eb1[0], eb2[0]}) != 1:
        return False
    reg = ea1[0]
    so = shift_between(fo, c['O'][0][0], d['O'][0][0], reg)
    sr = shift_between(fr, c['R'][0][0], d['R'][0][0], reg)
    return ea1[1] == eb2[1] + sr and ea2[1] + so == eb1[1] and ea1[1] != ea2[1] + so


def tie_across_gap(cl, fo=None, fr=None):
    """load / commutative-op pair split by unchanged instructions between them: one OPERAND-ORDER TIE."""
    out = []
    i = 0
    while i < len(cl):
        c = cl[i]
        if i + 1 < len(cl):
            d = cl[i + 1]
            if (len(c['O']) == 1 and len(c['R']) == 1 and len(d['O']) == 1 and len(d['R']) == 1 and c['blk'] == d['blk']
                    and c['cls'] != 'OPERAND-ORDER TIE' and (is_tie_pair(c['O'][0][1], d['O'][0][1], c['R'][0][1], d['R'][0][1])
                                                            or tie_adjusted(c, d, fo, fr))):
                e = dict(c)
                e['cls'] = 'OPERAND-ORDER TIE'
                e['detail'] = 'orig loads %s first, ours %s (op %s; the pair is split by unchanged instructions)' % (
                    c['O'][0][1][1].split(', ')[-1], c['R'][0][1][1].split(', ')[-1], d['O'][0][1][0])
                e['O'] = c['O'] + d['O']
                e['R'] = c['R'] + d['R']
                e['groups'] = c['groups'] + d['groups']
                e['pairs'] = []
                out.append(e)
                i += 2
                continue
        out.append(c)
        i += 1
    return out


def moved_calls(cl, fo=None):
    """A call that is only in orig in one cluster and only in ours in another (same callee text): one STRUCTURE cluster."""
    cl = list(cl)
    done = set()
    for i, c in enumerate(cl):
        if i in done:
            continue
        co = [txt(p) for _, p in c['O'] if p[0] == 'call' and '[' not in p[1]]
        if not co or any(p[0] == 'call' for _, p in c['R']):
            continue
        for j, d in enumerate(cl):
            if j == i or j in done:
                continue
            cr = [txt(p) for _, p in d['R'] if p[0] == 'call' and '[' not in p[1]]
            if cr and not any(p[0] == 'call' for _, p in d['O']) and set(co) & set(cr):
                t = sorted(set(co) & set(cr))[0]
                dist = None
                if fo is not None and d.get('pos'):
                    ia = next((k for k, x in enumerate(fo.ins) if x.va == c['O'][0][0]), None)
                    ib = next((k for k, x in enumerate(fo.ins) if x.va == d['pos']), None)
                    if ia is not None and ib is not None:
                        dist = abs(ia - ib)
                where = 'later (0x%x)' % d['R'][0][0] if j > i else 'earlier (0x%x)' % d['R'][0][0]
                if dist is not None and dist <= 2:
                    c['cls'] = 'SCHEDULING'
                    c['detail'] = '`%s` sits %d instruction(s) %s in ours than in orig (a non-call instruction crosses the call)' % (
                        t, max(dist, 1), 'later' if j > i else 'earlier')
                else:
                    c['cls'] = 'STRUCTURE'
                    c['detail'] = '`%s` is at a different position: orig at 0x%x, ours %s (call order = statement / evaluation order)' % (
                        t, c['O'][0][0], where)
                c['R'] = c['R'] + d['R'] if j < i else c['R'] + d['R']
                c['pairs'] = []
                done.add(j)
                break
    return [c for i, c in enumerate(cl) if i not in done]


def relax(p):
    """instruction with registers and stack slots masked (numbers kept)."""
    if p[0].startswith('j') and re.fullmatch(r'0x[0-9a-f]+', p[1]):
        return p[0]
    o = STK_RE.sub('[STK]', p[1])
    o = REG_RE.sub('R', o)
    return p[0] + ' ' + o


def make_clusters(groups, forig, frec=None):
    """Group the replace groups: adjacent groups in one orig block that are insert/delete/spill type are merged;
    a block whose orig-only and ours-only instructions are the same multiset is one SCHEDULING cluster."""
    groups = [x for g in groups for x in atomize(g)]
    for g in groups:
        classify_group(g)
        pos = g.o_va if g.o_va is not None else g.prev_orig
        g.blk = block_of(forig.leaders, pos) if pos is not None else 0
    clusters = []
    for g in groups:
        merged = False
        if clusters:
            c = clusters[-1]
            if c['blk'] == g.blk and c['mergeable'] and g.cls in ('SPILL/EXTRA-INSTR',) + (('SCHEDULING',) if False else ()):
                c['groups'].append(g)
                merged = True
        if not merged:
            clusters.append(dict(groups=[g], blk=g.blk, mergeable=g.cls == 'SPILL/EXTRA-INSTR'))
    # a mergeable cluster may also absorb the next non-insert group when it only pairs a store form with the cluster
    out = []
    for c in clusters:
        gs = c['groups']
        O = [p for g in gs for _, p in g.O]
        R = [p for g in gs for _, p in g.R]
        cl = dict(groups=gs, blk=c['blk'])
        if len(gs) > 1 and sorted(map(txt, O)) == sorted(map(txt, R)):
            cl['cls'] = 'SCHEDULING'
            cl['detail'] = 'instructions moved within the block (%d orig / %d ours)' % (len(O), len(R))
        elif len(gs) > 1:
            cl['cls'] = 'SPILL/EXTRA-INSTR'
            cl['detail'] = 'orig %d / ours %d instruction(s) differ in this block' % (len(O), len(R))
            if any(has_stack(p[1]) for p in O + R):
                cl['detail'] += ' (stack temp involved)'
        else:
            cl['cls'] = gs[0].cls
            cl['detail'] = gs[0].detail
        cl['O'] = [(a, p) for g in gs for a, p in g.O]
        cl['R'] = [(a, p) for g in gs for a, p in g.R]
        cl['pos'] = gs[0].o_va if gs[0].o_va is not None else gs[0].prev_orig
        cl['rpos'] = gs[0].r_va if gs[0].r_va is not None else gs[0].prev_rec
        cl['pairs'] = [pr for g in gs for pr in g.pairs]
        out.append(cl)
    # SCHEDULING: a window of neighbouring clusters in one block whose orig-side and ours-side instructions are the
    # same multiset (exactly, or up to register / stack-slot names) in a different order
    merged = []
    i = 0
    WIN = ('SPILL/EXTRA-INSTR', 'SCHEDULING', 'unclassified', 'REGISTER', 'STACK-SLOT', 'CONSTANT/NAMING')
    while i < len(out):
        hit = None
        if out[i]['cls'] in WIN:
            for k in range(i, min(i + 8, len(out))):
                if not (0 <= out[k]['blk'] - out[i]['blk'] <= 1) or out[k]['cls'] not in WIN:
                    break
                win = out[i:k + 1]
                if all(w['cls'] in ('REGISTER', 'STACK-SLOT', 'CONSTANT/NAMING') for w in win):
                    continue
                Oall = [p for w in win for _, p in w['O']]
                Rall = [p for w in win for _, p in w['R']]
                if not Oall or not Rall:
                    continue
                if sorted(map(txt, Oall)) == sorted(map(txt, Rall)):
                    hit = (k, 'exact')
                    break
                if sorted(map(relax, Oall)) == sorted(map(relax, Rall)) and list(map(relax, Oall)) != list(map(relax, Rall)):
                    hit = (k, 'relaxed')
                    break
        if hit:
            k, how = hit
            win = out[i:k + 1]
            c = dict(win[0])
            c['O'] = [x for w in win for x in w['O']]
            c['R'] = [x for w in win for x in w['R']]
            c['groups'] = [x for w in win for x in w['groups']]
            c['cls'] = 'SCHEDULING'
            c['pairs'] = []
            across = len({w['blk'] for w in win}) > 1
            c['detail'] = 'instructions moved within the block%s (%d orig / %d ours)%s' % (
                ' / across one block boundary' if across else '', len(c['O']), len(c['R']),
                '' if how == 'exact' else ', same instructions up to register / stack-slot names')
            merged.append(c)
            i = k + 1
        else:
            merged.append(out[i])
            i += 1
    merged = tie_across_gap(merged, forig, frec)
    return moved_calls(merged, forig)


def causal(cls):
    if cls in PREFIX_CLASSES:
        return 'PREFIX-CAUSAL'
    if cls in LOCAL_CLASSES or cls == 'JUMP-DISTANCE':
        return 'LOCAL'
    if cls == 'unclassified':
        return 'unknown'
    return 'WHOLE-FUNCTION'


def mark_knockons(clusters, fo, fr):
    """Walk in order; flag clusters explained by an earlier one. Sets c['knock'] = reason or None."""
    regmap = {}
    slotmap = {}
    deltas = set()
    frame_diff = fr.frame - fo.frame
    first_reg = first_slot = first_frame = None
    for n, c in enumerate(clusters):
        c['knock'] = None
        c['n'] = n
        if c['cls'] == 'JUMP-DISTANCE':
            c['knock'] = 'branch displacement differs because the code it spans differs in size'
        elif c['cls'] == 'REGISTER':
            pairs = []
            for a, b in c['pairs']:
                pairs += reg_pairs(a, b)
            pairs = [(reg_canon(x), reg_canon(y)) for x, y in pairs]
            if pairs and first_reg is not None and all(regmap.get(x) == y or regmap.get(y) == x for x, y in pairs):
                c['knock'] = 'same register mapping as #%d (%s)' % (first_reg + 1, ', '.join('%s->%s' % kv for kv in sorted(set(pairs))))
            else:
                if first_reg is None:
                    first_reg = n
                for x, y in pairs:
                    regmap.setdefault(x, y)
                c['regmap'] = sorted(set(pairs))
        elif c['cls'] == 'STACK-SLOT':
            pairs = []
            for a, b in c['pairs']:
                pairs += stk_pairs(a, b)
            ds = set()
            ok = bool(pairs)
            for (bx, dx), (by, dy) in pairs:
                ds.add(int(dy) - int(dx))
                if slotmap.get((bx, dx)) not in (None, (by, dy)):
                    ok = False
            known = all(slotmap.get(x) == y or slotmap.get(y) == x for x, y in pairs)
            if pairs and (known or (frame_diff and ds == {frame_diff}) or (first_slot is not None and ds <= deltas and len(ds) == 1)):
                why = 'frame-size shift %+d' % frame_diff if frame_diff and ds == {frame_diff} else \
                    'same slot mapping/shift as #%d' % (first_slot + 1 if first_slot is not None else 0)
                c['knock'] = why
            else:
                if first_slot is None:
                    first_slot = n
                for x, y in pairs:
                    slotmap[x] = y
                deltas |= ds
        elif c['cls'] == 'FRAME-SIZE':
            if first_frame is not None:
                c['knock'] = 'same frame-size difference as #%d (epilogue)' % (first_frame + 1)
            else:
                first_frame = n
    return clusters


# ----------------------------------------------------------------------------------------------- tie prediction
def find_unit(addr):
    pat = re.compile(r'//\s*(FUNCTION|STUB):\s*LEGORACERS2\s+0x0*%x\b' % addr, re.I)
    for fn in sorted(os.listdir(os.path.join(ROOT, 'src'))):
        if not fn.endswith('.cpp'):
            continue
        try:
            with open(os.path.join(ROOT, 'src', fn), encoding='latin-1') as fh:
                if pat.search(fh.read()):
                    return fn
        except OSError:
            pass
    return None


def run_tiepredict(addr, unit, wanted_disps):
    cmd = [sys.executable, os.path.join(HERE, 'tiepredict.py'), os.path.join('src', unit), '--fn', '0x%x' % addr]
    try:
        r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=400)
    except Exception as e:  # noqa
        return ['tiepredict failed: %s' % e]
    lines = r.stdout.splitlines()
    blocks = []
    for ln in lines:
        if re.search(r'\]\s+[0-9a-f]{8} vs ', ln) or re.search(r'expr\(op [0-9a-f]+\)\s+[0-9a-f]{8} vs', ln):
            blocks.append([ln])
        elif blocks and ln.startswith(' ' * 20):
            blocks[-1].append(ln)

    def rel(b):
        s = ' '.join(b)
        return all(re.search(r'(\+0x%x\b|, %d\)|, 0x%x\))' % (d, d, d), s) for d in wanted_disps) if wanted_disps else False
    sel = [b for b in blocks if rel(b)] or []
    note = 'compares naming displacements %s' % sorted(wanted_disps) if sel else \
        'no compare names those displacements; first compares of the function'
    if not sel:
        sel = blocks[:3]
    out = [note]
    for b in sel[:4]:
        for ln in b:
            ln = re.sub(r'^\?FUN_\w+@\w+@@\S*\s*', '', ln)
            out.append('    ' + ln.strip())
    if not blocks:
        out.append('(tiepredict printed no same-shape compare: the order is decided by SHAPE, not by a hash tie)')
    return out


# ----------------------------------------------------------------------------------------------- driver
def load_sizes(addr):
    p = os.path.join(HERE, 'orig_sizes.csv')
    try:
        for r in csv.reader(open(p)):
            if r and r[0].lower() == '0x%x' % addr:
                return int(r[1])
    except OSError:
        pass
    p = os.path.join(SHARED, 'ghidra_out2', 'functions.csv')
    for r in csv.reader(open(p)):
        try:
            if int(r[0], 16) == addr:
                return int(r[1])
        except ValueError:
            pass
    return None


def our_end(start):
    syms = []
    mp = os.path.join(BUILD, 'LEGORacers2.map')
    for ln in open(mp, errors='replace'):
        m = re.match(r'\s*0001:[0-9a-f]{8}\s+\S+\s+([0-9a-f]{8})\s', ln)
        if m:
            syms.append(int(m.group(1), 16))
    syms = sorted(set(syms))
    k = bisect.bisect_right(syms, start)
    return syms[k] if k < len(syms) else start + 0x4000


def fmt_ins(pairs, limit=6):
    out = ['  %s' % txt(p) for _, p in pairs[:limit]]
    if len(pairs) > limit:
        out.append('  ... (+%d)' % (len(pairs) - limit))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('addr')
    ap.add_argument('--all', action='store_true', help='list every divergence cluster (default: first + 3 independent)')
    ap.add_argument('--max', type=int, default=3, help='independent divergences after the first (default 3)')
    ap.add_argument('--json', action='store_true')
    ap.add_argument('--ties', action='store_true', help='always run tiepredict')
    ap.add_argument('--no-ties', action='store_true')
    a = ap.parse_args()
    addr = int(a.addr, 0)
    key = '0x%x' % addr

    jp = os.path.join(BUILD, 'reccmp.json')
    data = json.load(open(jp))['data']
    ent = next((e for e in data if e.get('type') == 1 and e['address'] == key), None)
    if ent is None:
        print('%s: no function entry in %s (not annotated / not built?)' % (key, jp))
        return 2
    exe_ours = os.path.join(BUILD, 'LEGORacers2.exe')
    stale = os.path.getmtime(jp) < os.path.getmtime(exe_ours) - 60
    print('firstdiff %s %s   similarity %.2f%%%s' % (key, ent['name'], ent['matching'] * 100,
                                                    '   [WARNING: reccmp.json older than the exe - run tools/cmp.sh]' if stale else ''))
    if not ent.get('recomp'):
        print('not implemented in our build (no recomp address).')
        return 0
    if ent['matching'] >= 1.0:
        print('identical to the original (100%).')
        return 0
    osz = load_sizes(addr)
    if not osz:
        print('original size unknown (tools/orig_sizes.csv, functions.csv)')
        return 2
    rstart = int(ent['recomp'], 16)
    rend = our_end(rstart)
    pe_o, d_o = load_pe(ORIG_EXE)
    pe_r, d_r = load_pe(exe_ours)
    fo = analyse(pe_o, d_o, addr, addr + osz)
    fr = analyse(pe_r, d_r, rstart, rend)

    # 1. frame / shape
    def shp(f):
        return 'blocks %d, calls %d, jumps %d, loops %d, rets %d, instructions %d' % (
            len(f.leaders), len(f.calls), len(f.jumps), len(f.back), len(f.rets), len(f.ins))
    print('\n== 1. FRAME / SHAPE (whole-function facts) ==')
    fdiff = []
    print('  frame      orig %-6s ours %-6s %s' % (hex(fo.frame), hex(fr.frame), '' if fo.frame == fr.frame else '<-- DIFFERS (%+d)' % (fr.frame - fo.frame)))
    if fo.frame != fr.frame:
        fdiff.append('frame size')
    if fo.ebp != fr.ebp:
        fdiff.append('ebp frame')
        print('  ebp frame  orig %s ours %s <-- DIFFERS' % (fo.ebp, fr.ebp))
    po, pr_ = push_where(fo), push_where(fr)
    print('  saved regs orig %s' % (', '.join(po) or 'none'))
    print('             ours %s %s' % (', '.join(pr_) or 'none', '' if po == pr_ else '<-- DIFFERS'))
    if po != pr_:
        fdiff.append('callee-saved pushes')
    print('  orig  %s' % shp(fo))
    print('  ours  %s' % shp(fr))
    for nm, x, y in (('blocks', len(fo.leaders), len(fr.leaders)), ('calls', len(fo.calls), len(fr.calls)),
                     ('jumps', len(fo.jumps), len(fr.jumps)), ('loops', len(fo.back), len(fr.back)),
                     ('rets', len(fo.rets), len(fr.rets))):
        if x != y:
            fdiff.append('%s %d vs %d' % (nm, x, y))
    if len(fo.calls) != len(fr.calls):
        print('  note: call counts differ (orig %d, ours %d): an inline-vs-call decision is likely - python tools/inlinecheck.py %s' % (
            len(fo.calls), len(fr.calls), key))
    if any(s.split()[0] in ('blocks', 'calls', 'jumps', 'loops', 'rets') for s in fdiff):
        print('  note: block-shape counts differ -> STRUCTURE first (block map) before instruction-level work.')

    # 2. divergences
    groups = groups_from_json(ent.get('diff') or [])
    if not groups:
        print('\nreccmp has no diff recorded for this function (score < 100 but no replace groups: data/size only?).')
        return 0
    FRAME_DELTA[0] = fr.frame - fo.frame
    FRAME_SIZES[0], FRAME_SIZES[1] = fo.frame, fr.frame
    clusters = make_clusters(groups, fo, fr)
    mark_knockons(clusters, fo, fr)
    indep = [c for c in clusters if not c['knock']]
    print('\n== 2. DIVERGENCES: %d cluster(s) (%d independent, %d knock-on) ==' % (len(clusters), len(indep), len(clusters) - len(indep)))

    def show(c, title):
        bi = block_info(fo, c['pos']) if c['pos'] else None
        print('\n-- %s: %s   [%s]' % (title, c['cls'], causal(c['cls'])))
        if bi:
            print('   orig 0x%x / ours 0x%x   block B%d of %d (orig 0x%x-0x%x), after %d call(s), loop depth %d' % (
                c['O'][0][0] if c['O'] else (c['pos'] or 0), c['R'][0][0] if c['R'] else (c['rpos'] or 0),
                bi['block'], bi['nblocks'], bi['lo'], bi['hi'], bi['after_calls'], bi['loop_depth']))
        if c['detail']:
            print('   ' + c['detail'])
        print('   orig:')
        for ln in fmt_ins(c['O']) or ['  (nothing)']:
            print('   ' + ln)
        if not c['O']:
            print('     (nothing)')
        print('   ours:')
        for ln in fmt_ins(c['R']):
            print('   ' + ln)
        if not c['R']:
            print('     (nothing)')
        if c['cls'] == 'REGISTER' and c.get('regmap'):
            print('   register mapping orig->ours: ' + ', '.join('%s->%s' % kv for kv in c['regmap']))
        if c['cls'] == 'STACK-SLOT':
            sp = []
            for a_, b_ in c['pairs']:
                sp += stk_pairs(a_, b_)
            if sp:
                print('   slots orig->ours: ' + ', '.join('[%s%s]->[%s%s]' % (x[0], x[1], y[0], y[1]) for x, y in sp[:4]))

    result = []
    cand = next((c for c in indep if c['cls'] in PREFIX_CLASSES), None) or         next((c for c in indep if causal(c['cls']) == 'WHOLE-FUNCTION'), None) or (indep[0] if indep else None)
    if cand is not None:
        print('   ROOT-CAUSE CANDIDATE: #%d %s [%s]  (first independent PREFIX-CAUSAL cluster, else the first whole-function one)' % (
            cand['n'] + 1, cand['cls'], causal(cand['cls'])))
    first = clusters[0]
    if first['knock']:
        print('\n-- #1 is %s (%s): not a root cause.' % (first['cls'], first['knock']))
        first = indep[0] if indep else first
        show(first, 'FIRST DIVERGENCE that is not a knock-on (#%d)' % (first['n'] + 1))
    else:
        show(first, 'FIRST DIVERGENCE (#1)')
    result.append(first)
    if first['cls'] not in PREFIX_CLASSES and first['cls'] != 'unclassified':
        fp = next((c for c in clusters if c['cls'] in PREFIX_CLASSES), None)
        if fp is not None:
            print('\n   first divergence is %s; the first PREFIX-CAUSAL one is cluster #%d (%s) - fix that before chasing this.' % (
                causal(first['cls']), fp['n'] + 1, fp['cls']))
            show(fp, 'FIRST PREFIX-CAUSAL (#%d)' % (fp['n'] + 1))
            result.append(fp)
        else:
            print('\n   no PREFIX-CAUSAL divergence anywhere: the first one is probably the whole story (allocation / frame level).')
    if fdiff and first['cls'] in ('STACK-SLOT', 'REGISTER'):
        print('   (function-level differences: %s - slot/register differences are most likely knock-ons of these)' % ', '.join(fdiff))
    shown = 0
    rest = [c for c in indep if c is not first and all(c is not r for r in result)]
    lim = len(rest) if a.all else a.max
    if rest:
        print('\n== 3. NEXT INDEPENDENT DIVERGENCES (not knock-ons of earlier ones) ==')
    for c in rest[:lim]:
        show(c, 'divergence #%d' % (c['n'] + 1))
        result.append(c)
    if len(rest) > lim:
        print('\n   (%d more independent cluster(s); --all to list)' % (len(rest) - lim))
    kn = [c for c in clusters if c['knock'] and c is not clusters[0]]
    if kn:
        print('\n   knock-ons skipped: %s' % '; '.join('#%d %s (%s)' % (c['n'] + 1, c['cls'], c['knock']) for c in kn[:8]) +
              (' ...' if len(kn) > 8 else ''))

    # tiepredict for ties
    ties = [c for c in result if c['cls'] == 'OPERAND-ORDER TIE']
    if (ties or a.ties) and not a.no_ties:
        unit = find_unit(addr)
        if unit:
            wanted = set()
            c = ties[0] if ties else None
            if c:
                for _, p in c['O']:
                    for m in re.finditer(r'\[\w+ \+ (0x[0-9a-f]+|\d+)\]', p[1]):
                        wanted.add(int(m.group(1), 0))
            print('\n== tiepredict (%s, --fn %s): deciding ids for the OPERAND-ORDER TIE ==' % (unit, key))
            for ln in run_tiepredict(addr, unit, wanted):
                print(ln)
            print('   (full: python tools/tiepredict.py src/%s --fn %s --temps; see notes/vc6_numbering.md 9-10, rules X15-X17)' % (unit, key))
        else:
            print('\n(tiepredict: unit file for %s not found in src/)' % key)
    if any(c['cls'] == 'INLINE' for c in result):
        print('\n   INLINE: run `python tools/inlinecheck.py %s` (budget model) and see notes/vc6_inlining.md.' % key)
    if a.json:
        print(json.dumps(dict(candidate=(cand['n'] + 1) if cand else None, clusters=[dict(n=c['n'] + 1, cls=c['cls'], causal=causal(c['cls']), detail=c['detail'], knock=c['knock'],
                               orig=hex(c['pos'] or 0)) for c in clusters])))
    return 0


if __name__ == '__main__':
    import rule
    rule.run_main(main, old_ids=False)
