#!/usr/bin/env python
"""shapeclass.py - split a function's residue against the original into actionable sub-classes (cen2).

  python tools/shapeclass.py 0xADDR [...] [-v]          # one table per function; -v lists every residue instruction
  python tools/shapeclass.py --list FILE --json         # one `SC<tab>{json}` line per address (used by census.py)
  python tools/shapeclass.py --selftest

Reads the last build (tools/cmp.sh) through the fscore scorer, like regtriage.py, and prints regtriage's letter too.
The two listings are aligned with registers, stack displacements and jump distances abstracted; every instruction (or
aligned pair) that still differs gets ONE sub-class, weighted by its byte length:
  frame        stack slot / frame size differs; a spill or reload present on one side only
  esp-shift    same instruction once [esp+n] is rebased by the push depth at that point (unk1): a knock-on of a push /
               call placed elsewhere (see call-site / inline-call / sched-order), NOT a frame-slot difference
  x87-commute  `fld A; fop B` against `fld B; fop A` on stack slots (rebased): commutative operand order (X16 tie)
  dead-store   a stack store on one side only whose slot is overwritten or never read again on that side (unk1)
  rr-scratch   eax/ecx/edx renamed by one consistent mapping over a run of instructions (round-robin scratch shift)
  reg-alloc    other register differences (callee-saved choice, inconsistent mapping, an extra copy / push / pop)
  store-order  a store to memory (not the stack) that both sides have, at another place
  sched-order  another instruction both sides have, at another place within the same basic block
  call-site    argument push order / count, `add esp`, the call sequence of the same callees
  inline-call  a callee is called more often on one side (inlined or hand-expanded on the other)
  block-layout a run of 5+ instructions moved far, or an instruction moved to another block; jump condition / target
               differs
  loop-form    residue at a back edge or in the counter / step instructions next to one
  x87          x87 instructions that differ or move (operand order, fxch, spill precision)
  zero-piece   zero (or another constant) held in a register against an immediate, xor / test / cmp 0 on one side
  const-ref    same instruction, other constant, member offset, global or string
  expr-width   operand width / signedness / lea-versus-add differences
  other        anything else
A jump or jump-table entry that only differs in distance (same aligned target) is a knock-on and gets no weight
(a table entry with another target is block-layout).
The numbers are leads for dispatch, not verdicts: a hunk that is really a different expression lands in several rows.
"""
import argparse
import bisect
import difflib
import json
import os
import re
import sys
import lr2paths
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
import regtriage as rt  # noqa: E402

CLASSES = ('frame', 'esp-shift', 'x87-commute', 'dead-store', 'rr-scratch', 'reg-alloc', 'store-order', 'sched-order', 'call-site', 'inline-call',
           'block-layout', 'loop-form', 'x87', 'zero-piece', 'const-ref', 'expr-width', 'other')

FAMILY = {}
for _f, _n in (('eax', 'eax ax al ah'), ('ecx', 'ecx cx cl ch'), ('edx', 'edx dx dl dh'), ('ebx', 'ebx bx bl bh'),
               ('esi', 'esi si'), ('edi', 'edi di'), ('ebp', 'ebp bp')):
    for _r in _n.split():
        FAMILY[_r] = _f
SCRATCH = ('eax', 'ecx', 'edx')

JUMP = re.compile(r'^(j\w+|loop\w*) @(\d+|out)$')
EBPSLOT = re.compile(r'\[ebp [-+] (0x[0-9a-f]+|\d+)\]')
OFFN = re.compile(r'<OFFSET\d+>')
NUM = re.compile(r'(?<![\w@?$])-?(0x[0-9a-f]+|\d+)\b')
SYM = re.compile(r'"(\\.|[^"])*" \(STRING\)|[^\[\],]+? \((DATA|FUNCTION|STRING|FLOAT|LABEL|OFFSET|GLOBAL|IMPORT|VTABLE)\)|<OFF>')
MEMDST = re.compile(r'^\w+ (?:byte |word |dword |qword |xword )?(?:ptr )?(?:\w\w:)?\[([^\]]*)\]')
STORES = ('mov', 'add', 'sub', 'and', 'or', 'xor', 'inc', 'dec', 'shl', 'shr', 'sar', 'neg', 'not')
JTENTRY = re.compile(r'^start \+ (0x[0-9a-f]+|\d+)$')
ZEROISH = re.compile(r'^(xor (\w+), \2|push 0|(mov|cmp) [^,]*\[[^\]]*\], 0|(mov|cmp) \w+, 0|test (\w+), \5)$')


class Side:
    def __init__(self, inst):
        self.raw = rt.clean(inst)
        self.addr = [int(a, 16) if a else None for a, _ in inst]
        self.n = len(self.raw)
        self.ebp = 'mov ebp, esp' in self.raw[:4]
        self.size = []
        for k in range(self.n):
            a = self.addr[k]
            b = self.addr[k + 1] if k + 1 < self.n else None
            s = b - a if a is not None and b is not None else 0
            self.size.append(s if 0 < s <= 15 else 3)
        self.abs = [self.norm(t) for t in self.raw]
        self.target = {}
        for k, t in enumerate(self.raw):
            m = JUMP.match(t)
            if m and m.group(2) != 'out':
                self.target[k] = int(m.group(2))
        self.back = sorted(k for k, t in self.target.items() if t <= k)
        self.leaders = sorted(set(self.target.values()) | {k + 1 for k, t in enumerate(self.raw) if t[:1] == 'j' or t[:3] == 'ret'})
        self.depth = espdepth(self.raw)

    def enorm(self, k, t):
        """[esp + n] rebased to the frame: n minus the push depth before instruction k (unk1)"""
        d = self.depth[k]
        if d is None:
            return t
        return ESPD.sub(lambda m: '[F%+d]' % (int(m.group(2) or '0', 0) * (-1 if m.group(1) == '-' else 1) - d), t)

    def slotless(self, t):
        t = OFFN.sub('<OFF>', t)
        if self.ebp:
            t = EBPSLOT.sub('[S]', t)
        return rt.absslot(t)

    def norm(self, t):
        m = JUMP.match(t)
        if m:
            return m.group(1) + ' @'
        return rt.absreg(self.slotless(t))

    def block(self, k):
        return bisect.bisect_right(self.leaders, k)

    def jt_target(self, k):
        """instruction index a jump-table entry `start + 0x..` points at (None if not an entry / no such instruction)"""
        m = JTENTRY.match(self.raw[k])
        if not m or self.addr[0] is None:
            return None
        want = self.addr[0] + int(m.group(1), 16)
        return self.addr.index(want) if want in self.addr else None

    def nearback(self, k):
        """k is a back jump or sits in the 4 instructions before one"""
        i = bisect.bisect_left(self.back, k)
        return i < len(self.back) and self.back[i] - k <= 4


ESPD = re.compile(r'\[esp(?: ([-+]) (0x[0-9a-f]+|\d+))?\]')


def espdepth(raw):
    """bytes pushed below the entry esp before each instruction (None where unknown). Linear walk; a call not
    followed by `add esp` pops the pushes since the previous call (callee cleanup); a jump target takes the depth
    recorded at its first jump; after jmp / ret the depth comes from a recorded jump only."""
    n = len(raw)
    at = {}
    out = []
    d, pend = 0, 0
    for k, t in enumerate(raw):
        if k in at:
            d = at[k]
            pend = 0
        out.append(d)
        if d is None:
            continue
        m = mnem(t)
        mj = JUMP.match(t)
        if mj and mj.group(2) != 'out':
            at.setdefault(int(mj.group(2)), d)
        if m == 'push':
            d += 4
            pend += 4
        elif m == 'pop':
            d -= 4
        elif re.match(r'^sub esp, (0x[0-9a-f]+|\d+)$', t):
            d += int(t.split(', ')[1], 0)
        elif re.match(r'^add esp, (0x[0-9a-f]+|\d+)$', t):
            d -= int(t.split(', ')[1], 0)
            pend = 0
        elif m == 'call':
            nxt = raw[k + 1] if k + 1 < n else ''
            if not nxt.startswith('add esp'):
                d -= pend
            pend = 0
        if m in ('jmp', 'ret') or t.startswith('ret'):
            d = at.get(k + 1)
            pend = 0
    return out


def mnem(t):
    return t.split(' ', 1)[0]


def is_stack(t):
    return '[esp' in t or '[S]' in t


def is_store(t):
    m = MEMDST.match(t)
    return bool(m) and mnem(t) in STORES and not is_stack(t) and m.group(1) != 'S'


def storedst(side, k):
    """destination text of a `mov [mem], x` that is not a stack slot (base register abstracted)"""
    a = side.abs[k]
    if a.startswith('mov ') and is_store(a):
        d = side.raw[k][4:].rsplit(', ', 1)[0]
        return OFFN.sub('<OFF>', rt.absreg(d))
    return None


def shape(t):
    return NUM.sub('#', SYM.sub('#', t))


def regs(t):
    return rt.RRE.findall(t)


def callee(t):
    if t.startswith('call '):
        x = t[5:]
        return x if '(' in x or '::' in x else None     # indirect / register calls are not named
    return None


def classify(inst_o, inst_r):
    """-> (weights {class: bytes}, sites {class: first orig address}, details [(class, orig idx, ours idx)])"""
    o, r = Side(inst_o), Side(inst_r)
    sm = difflib.SequenceMatcher(None, o.abs, r.abs, autojunk=False)
    ops = sm.get_opcodes()
    det = []    # (class, i or None, j or None)
    amap = {}   # orig index -> ours index (aligned)
    for tag, i1, i2, j1, j2 in ops:
        if tag == 'equal':
            for k in range(i2 - i1):
                amap[i1 + k] = j1 + k
    keys = sorted(amap)

    def mapped(i):
        """our index that corresponds to orig index i (interpolated inside hunks)"""
        if i in amap:
            return amap[i]
        p = bisect.bisect_right(keys, i) - 1
        if p < 0:
            return i
        return amap[keys[p]] + (i - keys[p])

    # 1. aligned pairs that differ in registers, slots or jump target
    regpairs = []
    for i in keys:
        j = amap[i]
        a, b = o.raw[i], r.raw[j]
        if a == b:
            continue
        if JUMP.match(a):
            ti, tj = o.target.get(i), r.target.get(j)
            if ti is None or tj is None:
                continue
            if abs(mapped(ti) - tj) > 0 and ti in amap:
                det.append(('loop-form' if ti <= i or tj <= j else 'block-layout', i, j))
            continue
        a2, b2 = OFFN.sub('<OFF>', a), OFFN.sub('<OFF>', b)
        if a2 == b2:
            continue
        sa, sb = o.slotless(a2), r.slotless(b2)
        if sa == sb and o.enorm(i, a2) == r.enorm(j, b2):
            det.append(('esp-shift', i, j))
        elif sa == sb and commute(o, r, i, j, amap):
            det.append(('x87-commute', i, j))
        elif sa == sb:
            det.append(('frame', i, j))
        elif rt.absreg(a2) == rt.absreg(b2):
            regpairs.append((i, j))
        elif rt.absreg(sa) == rt.absreg(sb) and regs(sa) != regs(sb):
            # both a slot and a register differ
            regpairs.append((i, j))
        else:
            det.append(('frame', i, j))

    # runs of register pairs (gaps of <= 4 aligned instructions) with one consistent scratch mapping
    runs = []
    for i, j in regpairs:
        if runs and i - runs[-1][-1][0] <= 5:
            runs[-1].append((i, j))
        else:
            runs.append([(i, j)])
    for run in runs:
        # split the run greedily where the mapping stops being a function
        seg, fwd, bwd = [], {}, {}

        def flush():
            for p in seg:
                det.append(('rr-scratch' if len(seg) > 1 else 'reg-alloc', p[0], p[1]))
        for i, j in run:
            pairs = [(FAMILY[x], FAMILY[y]) for x, y in zip(regs(o.slotless(o.raw[i])), regs(r.slotless(r.raw[j])))]
            diff = [p for p in pairs if p[0] != p[1]]
            if not all(x in SCRATCH and y in SCRATCH for x, y in diff):
                flush()
                seg, fwd, bwd = [], {}, {}
                det.append(('reg-alloc', i, j))
                continue
            if any(fwd.get(x, y) != y or bwd.get(y, x) != x for x, y in diff):
                flush()
                seg, fwd, bwd = [], {}, {}
            for x, y in diff:
                fwd[x] = y
                bwd[y] = x
            seg.append((i, j))
        flush()

    left_o, left_r = [], []
    hunk_o, hunk_r = {}, {}
    for h, (tag, i1, i2, j1, j2) in enumerate(ops):
        if tag != 'equal':
            for i in range(i1, i2):
                left_o.append(i)
                hunk_o[i] = h
            for j in range(j1, j2):
                left_r.append(j)
                hunk_r[j] = h

    # callee imbalance: inline versus call
    co = Counter(c for c in map(callee, o.raw) if c)
    cr = Counter(c for c in map(callee, r.raw) if c)
    more_o, more_r = co - cr, cr - co
    inl_hunks = set()
    for i in left_o:
        if callee(o.raw[i]) in more_o:
            inl_hunks.add(hunk_o[i])
    for j in left_r:
        if callee(r.raw[j]) in more_r:
            inl_hunks.add(hunk_r[j])

    # 2. moved instructions: the same abstract text unmatched on both sides
    pool = {}
    for j in left_r:
        pool.setdefault(r.abs[j], []).append(j)
    moved = {}
    for i in left_o:
        if o.raw[i][:1] == 'j':
            continue
        c = pool.get(o.abs[i])
        if not c:
            continue
        want = mapped(i)
        j = min(c, key=lambda x: (r.raw[x] != o.raw[i], abs(x - want)))
        c.remove(j)
        moved[i] = j
    taken = set(moved.values())
    for i in sorted(moved):
        j = moved[i]
        run = 1
        for d in (1, -1):
            k = d
            while moved.get(i + k) == j + k:
                run += 1
                k += d
        t = o.abs[i]
        m = mnem(t)
        if run >= 5 and abs(j - mapped(i)) > 8:
            c = 'block-layout'
        elif m[:1] == 'f':
            c = 'x87'
        elif m in ('push', 'call') or t.startswith('add esp'):
            c = 'reg-alloc' if m == 'push' and t == 'push R32' and (i < 8 or j < 8) else 'call-site'
        elif is_store(t):
            c = 'store-order'
        else:
            # same block when the place it went to in our listing is in the block that its orig neighbourhood maps to
            c = 'sched-order' if r.block(j) == r.block(min(mapped(i), r.n - 1)) else 'block-layout'
        det.append((c, i, j))
    left_o = [i for i in left_o if i not in moved]
    left_r = [j for j in left_r if j not in taken]

    # 3. same instruction with another constant / symbol / offset, inside one hunk
    pool = {}
    for j in left_r:
        pool.setdefault((hunk_r[j], shape(r.abs[j])), []).append(j)
    paired = set()
    rest_o = []
    for i in left_o:
        t = o.abs[i]
        c = pool.get((hunk_o[i], shape(t)))
        if c and not JUMP.match(o.raw[i]) and shape(t) != t:
            j = c.pop(0)
            paired.add(j)
            ti, tj = o.jt_target(i), r.jt_target(j)
            if ti is not None and tj is not None:
                # a jump-table entry: same aligned target = a knock-on of size changes before it (no weight, like
                # a jump that only differs in distance); another target = the case goes to another arm
                if mapped(ti) != tj:
                    det.append(('block-layout', i, j))
                continue
            if hunk_o[i] in inl_hunks:
                cls = 'inline-call'
            elif t.startswith(('add esp', 'sub esp')):
                cls = 'frame' if t.startswith('sub') else 'call-site'
            elif ZEROISH.match(o.raw[i]) or ZEROISH.match(r.raw[j]):
                cls = 'zero-piece'
            elif 'st(' in o.raw[i] and 'st(' in r.raw[j]:
                cls = 'x87'  # another x87 stack slot, not another constant
            else:
                cls = 'const-ref'
            det.append((cls, i, j))
        else:
            rest_o.append(i)
    left_o, left_r = rest_o, [j for j in left_r if j not in paired]

    # 3b. a store to the same place with an immediate on one side and a register on the other (or another value)
    pool = {}
    for j in left_r:
        d = storedst(r, j)
        if d:
            pool.setdefault(d, []).append(j)
    paired = set()
    rest_o = []
    for i in left_o:
        d = storedst(o, i)
        c = pool.get(d) if d else None
        if c:
            want = mapped(i)
            j = min(c, key=lambda x: abs(x - want))
            c.remove(j)
            paired.add(j)
            x, y = o.raw[i].rsplit(', ', 1)[-1], r.raw[j].rsplit(', ', 1)[-1]
            ix, iy = x[:1].isdigit(), y[:1].isdigit()
            if hunk_o[i] in inl_hunks:
                cls = 'inline-call'
            elif ix != iy:
                cls = 'zero-piece'
            elif ix and x != y:
                cls = 'const-ref'
            elif x != y:
                cls = 'rr-scratch' if FAMILY.get(x) in SCRATCH and FAMILY.get(y) in SCRATCH else 'reg-alloc'
            else:
                cls = 'store-order'
            det.append((cls, i, j))
        else:
            rest_o.append(i)
    left_o, left_r = rest_o, [j for j in left_r if j not in paired]

    # 4. instructions present on one side only (or really different)
    def one(side, k, hunk):
        t = side.raw[k]
        a = side.abs[k]
        m = mnem(t)
        if hunk in inl_hunks:
            return 'inline-call'
        if m[:1] == 'j':
            return 'loop-form' if k in side.back else 'block-layout'
        if len(o.back) != len(r.back) and side.nearback(k):
            return 'loop-form'
        if side.nearback(k) and (m in ('inc', 'dec', 'cmp', 'test') or re.match(r'^(add|sub|lea) ', t)) and not t.startswith(('add esp', 'sub esp')):
            return 'loop-form'
        if m[:1] == 'f':
            return 'x87'
        if t.startswith('sub esp'):
            return 'frame'
        if ZEROISH.match(t):
            return 'zero-piece'
        if m in ('push', 'pop') and a in ('push R32', 'pop R32'):
            return 'reg-alloc' if m == 'pop' or k < 8 else 'call-site'
        if m in ('push', 'call') or t.startswith('add esp'):
            return 'call-site'
        if re.match(r'^(mov|xchg) R(32|16|8), R(32|16|8)$', a):
            return 'reg-alloc'
        if is_stack(side.slotless(t)):
            return 'dead-store' if deadstore(side, k) else 'frame'
        if m in ('movsx', 'movzx', 'lea', 'cdq', 'sar', 'shr', 'cwde') or re.match(r'^and \w+, 0xff(ff)?$', t):
            return 'expr-width'
        return 'other'

    # an orig-only and an ours-only instruction of one hunk that differ only in width
    for i in left_o:
        det.append((one(o, i, hunk_o[i]), i, None))
    for j in left_r:
        det.append((one(r, j, hunk_r[j]), None, j))

    w, sites = Counter(), {}
    for c, i, j in det:
        # an aligned / moved pair weighs its orig bytes; two one-sided instructions weigh half as much as a pair each
        w[c] += o.size[i] if i is not None and j is not None else 0.5 * (o.size[i] if i is not None else r.size[j])
        if i is not None and o.addr[i] is not None and (c not in sites or o.addr[i] < sites[c]):
            sites[c] = o.addr[i]
    return dict(w), sites, det


FMEM = re.compile(r'^(fld|fadd|fmul|fsub|fsubr|fdiv|fdivr|fcom|fcomp) (dword|qword) ptr (\[[^\]]*\])$')


def commute(o, r, i, j, amap):
    """aligned pair i/j is one half of `fld A; fop B` (orig) against `fld B; fop A` (ours), slots rebased (unk1)"""
    for a, b in ((i, j), (i - 1, j - 1)):
        if a < 0 or b < 0 or amap.get(a) != b or amap.get(a + 1) != b + 1 or a + 1 >= o.n or b + 1 >= r.n:
            continue
        m = [FMEM.match(x) for x in (o.raw[a], o.raw[a + 1], r.raw[b], r.raw[b + 1])]
        if not all(m) or m[0].group(1) != 'fld' or m[2].group(1) != 'fld' or m[1].group(1) != m[3].group(1):
            continue
        if m[1].group(1) not in ('fadd', 'fmul'):
            continue
        oa, ob = o.enorm(a, m[0].group(3)), o.enorm(a + 1, m[1].group(3))
        ra, rb = r.enorm(b, m[2].group(3)), r.enorm(b + 1, m[3].group(3))
        if oa == rb and ob == ra and oa != ob:
            return True
    return False


STDST = re.compile(r'^(mov|fstp|fst|fistp|fist) (?:byte |word |dword |qword |tbyte )?(?:ptr )?(\[esp[^\]]*\])')


def deadstore(side, k):
    """a stack store whose slot is overwritten before any read, or never read again, on this side (unk1).
    A `lea` of a slot at most 0x40 below it (aggregate address taken) counts as a read."""
    m = STDST.match(side.raw[k])
    if not m:
        return False
    slot = side.enorm(k, m.group(2))
    try:
        sv = int(slot[2:-1])
    except ValueError:
        return False
    escaped = False
    for l in range(k + 1, side.n):
        t = side.raw[l]
        if t.startswith('lea ') and '[esp' in t:
            mm = ESPD.search(t)
            b = side.enorm(l, mm.group(0)) if mm else ''
            try:
                bv = int(b[2:-1])
            except ValueError:
                return False
            if bv <= sv < bv + 0x40:
                escaped = True      # address taken: read by the next call, unless overwritten first
            continue
        if escaped and t.startswith('call'):
            return False
        if '[esp' not in t:
            continue
        mm = ESPD.search(t)
        if not mm or side.enorm(l, mm.group(0)) != slot:
            continue
        ms = STDST.match(t)
        return bool(ms) and ms.group(1) in ('mov', 'fstp', 'fistp') and side.enorm(l, ms.group(2)) == slot
    return True


def selftest():
    def mk(lines):
        return [('0x%x' % (0x1000 + 4 * k), t) for k, t in enumerate(lines)]
    cases = [
        (['mov eax, dword ptr [esi]', 'mov ecx, dword ptr [eax]', 'ret'],
         ['mov ecx, dword ptr [esi]', 'mov eax, dword ptr [ecx]', 'ret'], 'rr-scratch'),
        (['mov dword ptr [esp + 4], eax', 'ret'], ['mov dword ptr [esp + 8], eax', 'ret'], 'frame'),
        (['mov dword ptr [esi + 4], eax', 'mov ecx, 7', 'ret'], ['mov ecx, 7', 'mov dword ptr [esi + 4], eax', 'ret'], None),
        (['mov eax, dword ptr [esi + 4]', 'ret'], ['mov eax, dword ptr [esi + 8]', 'ret'], 'const-ref'),
        (['mov dword ptr [esi + 4], 0x3f800000', 'ret'], ['mov dword ptr [esi + 4], ebp', 'ret'], 'zero-piece'),
        (['mov ecx, esi', 'call a::B (FUNCTION)', 'ret'], ['mov eax, dword ptr [esi]', 'ret'], 'inline-call'),
        (['push eax', 'mov dword ptr [esp + 8], ecx', 'mov dword ptr [esp + 0xc], ecx', 'call f (FUNCTION)', 'ret'],
         ['mov dword ptr [esp + 4], ecx', 'mov dword ptr [esp + 8], ecx', 'push eax', 'call f (FUNCTION)', 'ret'], 'esp-shift'),
        (['fld dword ptr [esp + 4]', 'fmul dword ptr [esp + 8]', 'ret'], ['fld dword ptr [esp + 8]', 'fmul dword ptr [esp + 4]', 'ret'], 'x87-commute'),
        (['mov dword ptr [esp + 4], ebx', 'mov dword ptr [esp + 4], ecx', 'call f (FUNCTION)', 'ret'], ['mov dword ptr [esp + 4], ecx', 'call f (FUNCTION)', 'ret'], 'dead-store'),
    ]
    bad = 0
    for k, (a, b, want) in enumerate(cases):
        w = classify(mk(a), mk(b))[0]
        top = max(w, key=w.get) if w else None
        ok = top == want if want else top in ('store-order', 'sched-order')
        bad += not ok
        print('case %d %s %s' % (k, 'ok' if ok else 'FAIL', w))
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--list')
    ap.add_argument('--json', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    addrs = [int(x, 16) for x in a.addrs]
    if a.list:
        for line in open(a.list):
            m = re.search(r'0x[0-9a-fA-F]+', line)
            if m:
                addrs.append(int(m.group(0), 16))
    import fscore
    import c2replay as C
    sc = C.Score()
    from permuter import coff
    objs = {}
    units = {}
    srcdir = os.path.join(ROOT, 'src')
    for n in lr2paths.src_names(srcdir=srcdir):
        if n.endswith(('.cpp', '.c')):
            for m in fscore.ANN.findall(open(lr2paths.srcfile(n, srcdir), errors='replace').read()):
                units.setdefault(int(m, 16), n)
    for ad in addrs:
        unit = units.get(ad)
        r = None
        if unit:
            bo = sc.sc.base_obj(unit)
            if unit not in objs:
                objs[unit] = coff.Obj(bo) if os.path.exists(bo) else None
            r = sc.sc.score(ad, unit, bo, objs[unit]) if objs[unit] is not None else None
        rec = {'addr': '0x%x' % ad, 'rt': 'NOUNIT' if not unit else 'NOSCORE', 'sub': {}, 'site': {}}
        det = []
        if r is not None and r.get('result') is not None:
            d = r['result'].diff
            t = rt.triage(r['result'])
            w, sites, det = classify(d.orig_inst, d.recomp_inst)
            rec.update(rt=t['cls'], score=round(100 * r['ratio'], 2), sub={k: round(v, 1) for k, v in w.items()},
                       site={k: '0x%x' % v for k, v in sites.items()})
        if a.json:
            print('SC\t' + json.dumps(rec), flush=True)
            continue
        tot = sum(rec['sub'].values()) or 1
        print('%s %s rt=%s score=%s' % (rec['addr'], unit, rec['rt'], rec.get('score')))
        for c, v in sorted(rec['sub'].items(), key=lambda kv: -kv[1]):
            print('  %-13s %5.1f%%  %7.1f  first %s' % (c, 100 * v / tot, v, rec['site'].get(c, '-')))
        if a.v and det:
            o, n = Side(d.orig_inst), Side(d.recomp_inst)
            for c, i, j in sorted(det, key=lambda x: (x[1] if x[1] is not None else 1 << 30, x[2] or 0)):
                print('    %-13s %-8s %-44s | %s' % (c, '0x%x' % o.addr[i] if i is not None and o.addr[i] else '',
                                                    o.raw[i][:44] if i is not None else '',
                                                    n.raw[j][:60] if j is not None else ''))
    return 0


if __name__ == '__main__':
    sys.exit(main())
