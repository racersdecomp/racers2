#!/usr/bin/env python
"""diffsites.py - split every non-exact game function's diff into SITES and classify each site (census2).

  python tools/diffsites.py 0xADDR [0xADDR ...]     show sites of those functions (add -v for the instruction pairs)
  python tools/diffsites.py --all                   classify every non-exact game function, write notes/diffsites.tsv/.md
  python tools/diffsites.py --selftest

Input is build/reccmp.json (tools/cmp.sh): the alignment reccmp itself produced (difflib over the normalised
instruction text, names substituted), so sites are exactly the orig-only / recomp-only groups of its diff.
A RAW SITE is a maximal run of differing instructions (orig side, recomp side) between two equal instructions.
The three-line context reccmp keeps around each hunk is all we see of the equal stretches; that is enough: every differing
group is complete.

Classes per site (first match; details in classify_site):
  CONST-DATA     same instructions, a symbol / constant-pool / global / immediate / field offset differs (call target too)
  OPERAND-ORDER  commutative operands, or cmp/test operands (+ the inverted jcc) swapped
  FRAME          prologue/epilogue pushes/pops, sub/add esp, ebp frame, ret/leave, or only [esp/ebp +- N] slot displacements
  REG            same opcodes and operand shapes, registers differ
  SCHED          same instruction multiset in the window, different order
  X87            fp-stack order: fxch, fdiv/fdivr, fsub/fsubr, popping forms, st(i) choice
  SPILL          extra / missing stack load/store (or load-op split) around an otherwise identical window
  BRANCH         jump sense / layout / block order (jumps are the only unmatched instructions)
  CALL-INLINE    one side has a call, the other has inline code instead
  EXTRA          instructions on one side only that fit none of the above
  OTHER          equal length, different instructions that fit none of the above
COLLAPSE (what the "collapsed" count merges, always within one function):
  * all FRAME sites -> 1 (knock-on displacement changes)
  * REG sites whose register pairs (orig->ours) are consistent with ONE permutation and share a pair -> 1
  * CONST-DATA sites with the same differing token pair (the same wrong global used at many places) -> 1
  * OPERAND-ORDER sites with the same instruction shape -> 1
  * dropped as knock-ons (not sites): jump displacements only, shifted jump-table entries (`start + N`)
  * a callee-saved register pushed/popped on one side only: the FRAME sites and every site that mentions it -> 1
  * balanced windows: up to 4 neighbouring sites inside one reccmp hunk whose orig and ours instruction multisets are equal
    (an instruction moved past others shows as a delete here and an insert there) -> 1 SCHED (BRANCH if jumps move)
Dominant class of a function = class with most collapsed sites (ties: more instruction lines, then class order).
"""
import argparse
import collections
import csv
import json
import os
import builddir
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
LO, HI = 0x401000, 0x519e90

CLASSES = ['REG', 'OPERAND-ORDER', 'SCHED', 'SPILL', 'FRAME', 'X87', 'BRANCH', 'CALL-INLINE', 'CONST-DATA', 'EXTRA', 'OTHER']

ANN = re.compile(r'\s*\t\(([^)]*?):(\d+)(?:, pinned)?\)\s*$')
SYM = re.compile(r'"[^"]*" \((?:STRING|WIDE_STRING)\)|(?:[^\s,\[\]]|\[[^\]\s]*\])+ \((?:FUNCTION|DATA|OFFSET|STRING|WIDE_STRING|VTABLE|VFTABLE|GUID|IMPORT|THUNK|VARIABLE|UNK|FLOAT|DOUBLE)\)|<OFFSET\d+>|(?<![0-9a-fx])0x[4-6][0-9a-f]{5}(?![0-9a-f])')
REL = re.compile(r'^(j[a-z]+|jmp|call|loop\w*) -?0x[0-9a-f]+$')
PAD = re.compile(r'^(nop|int3|nop\s.*|lea esi, \[esi\]|lea edi, \[edi\]|lea esi, \[esi \+ 0\]|lea edi, \[edi \+ 0\])\s*$')
R32 = 'eax ecx edx ebx esi edi ebp esp'.split()
TOP = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx',
       'dl': 'edx', 'dh': 'edx', 'dx': 'edx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp'}
REGRE = re.compile(r'\b(eax|ebx|ecx|edx|esi|edi|ebp|al|bl|cl|dl|ah|ch|dh|bh|ax|cx|dx|bx|si|di|bp)\b')
STACK = re.compile(r'\[(esp|ebp)( [-+] (?:0x[0-9a-f]+|\d+))?\]')
IMM = re.compile(r'(?<![\w.])(?:-?0x[0-9a-f]+|-?\d+)(?![\w.])')
COMM = {'add', 'and', 'or', 'xor', 'imul', 'test', 'cmp', 'adc', 'fadd', 'fmul', 'xchg'}
JSWAP = {'jl': 'jg', 'jg': 'jl', 'jle': 'jge', 'jge': 'jle', 'jb': 'ja', 'ja': 'jb', 'jbe': 'jae', 'jae': 'jbe',
         'jne': 'jne', 'je': 'je', 'jnz': 'jnz', 'jz': 'jz'}
CALLEE = {'ebx', 'esi', 'edi', 'ebp'}


def mn(s):
    return s.split(' ', 1)[0]


def ops(s):
    if ' ' not in s:
        return []
    rest = s.split(' ', 1)[1]
    out, d, cur = [], 0, ''
    for ch in rest:
        if ch == '[':
            d += 1
        elif ch == ']':
            d -= 1
        if ch == ',' and d == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += ch
    out.append(cur.strip())
    return out


def sym(s):
    return SYM.sub('SYM', s)


def relm(s):
    return REL.sub(lambda m: m.group(1) + ' REL', s)


def regm(s):
    return REGRE.sub('R', s)


def top(r):
    return TOP.get(r, r)


def slotm(s):
    return STACK.sub('[S]', s)


def immm(s):
    return IMM.sub('N', s)


def base(s):
    """text with symbols and jump displacements masked"""
    return relm(sym(s))


def isjump(s):
    m = mn(s)
    return m.startswith('j') or m.startswith('loop')


def isstackmov(s):
    return mn(s) in ('mov', 'movzx', 'movsx', 'fld', 'fstp', 'fst', 'fild', 'fistp', 'lea') and bool(STACK.search(s)) \
        or bool(re.match(r'^(mov|push|pop)\b', s) and STACK.search(s) and False)


def isframe(s):
    b = s
    if re.match(r'^(push|pop) (ebx|esi|edi|ebp)$', b):
        return True
    if re.match(r'^(sub|add) esp, (0x[0-9a-f]+|\d+)$', b) or b in ('mov ebp, esp', 'mov esp, ebp', 'leave', 'push ebp', 'pop ebp'):
        return True
    return mn(b) == 'ret'


# ------------------------------------------------------------------ pairwise (equal-length, aligned) classes
def pair_class(o, r):
    """class of one aligned instruction pair: eq / const / opord / slot / reg / branch / x87 / mixed"""
    if o == r:
        return 'eq'
    if relm(o) == relm(r):
        return 'disp'
    bo, br = base(o), base(r)
    if bo == br:
        return 'const'
    mo, mr = mn(bo), mn(br)
    oo, orr = ops(bo), ops(br)
    if mo == mr and mo in COMM and len(oo) == 2 and len(orr) == 2 and oo[0] != oo[1] and oo[0] == orr[1] and oo[1] == orr[0]:
        return 'opord'
    if mo == mr and len(oo) == 2 and len(orr) == 2 and mo in ('cmp', 'test') and sorted(oo) == sorted(orr):
        return 'opord'
    srt = lambda t: re.sub(r'\[(e[a-z]{2}) \+ (e[a-z]{2})( [+-] 0x[0-9a-f]+)?\]', lambda m: '[' + ' + '.join(sorted([m.group(1), m.group(2)])) + (m.group(3) or '') + ']', t)
    if srt(bo) == srt(br):
        return 'opord'   # base + index registers swapped inside a memory operand
    if mo == mr == 'lea' and len(oo) == 2 and len(orr) == 2 and oo[0] == orr[0]:
        m1, m2 = re.match(r'^\[(\w+) \+ (\w+)\]$', oo[1]), re.match(r'^\[(\w+) \+ (\w+)\]$', orr[1])
        if m1 and m2 and m1.group(1) == m2.group(2) and m1.group(2) == m2.group(1):
            return 'opord'
    if isframe(bo) and isframe(br):
        return 'frame'
    ro, rr = regm(bo), regm(br)
    if ro == rr:
        return 'reg'
    if regm(slotm(bo)) == regm(slotm(br)):
        return 'slot'
    if immm(bo) == immm(br):
        return 'const'
    if mo == mr and mo.startswith('f') and not re.search(r'\[', bo + br):
        return 'x87'   # st(i) choice differs; a different memory operand is not fp-stack order
    if isjump(bo) and isjump(br) and mo != mr:
        return 'branch'
    if mo.startswith('f') and mr.startswith('f') and mo != mr:
        return 'x87'
    return 'mixed'


def reg_pairs(o, r):
    """orig->ours register pairs (top 32-bit register) of one aligned pair"""
    a, b = REGRE.findall(o), REGRE.findall(r)
    return {(top(x), top(y)) for x, y in zip(a, b) if top(x) != top(y)} if len(a) == len(b) else set()


def sym_tokens(o, r):
    a, b = SYM.findall(o) + IMM.findall(sym(o)), SYM.findall(r) + IMM.findall(sym(r))
    return tuple((x, y) for x, y in zip(a, b) if x != y)


# ------------------------------------------------------------------ site classification
def strip_pad(L):
    return [x for x in L if not PAD.match(x)]


def classify_site(O, R):
    """-> (class, extra) for one raw site (lists of normalised instruction texts)"""
    O, R = strip_pad(O), strip_pad(R)
    if not O and not R:
        return 'OTHER', None
    bo, br = [base(x) for x in O], [base(x) for x in R]
    ro, rr = [regm(x) for x in bo], [regm(x) for x in br]
    # mov/fld r,[A]; op r,[B]  vs  mov/fld r,[B]; op r,[A] with a commutative op (imul, add, fadd, ...)
    if len(O) == 2 and len(R) == 2 and mn(bo[0]) == mn(br[0]) in ('mov', 'fld') and mn(bo[1]) == mn(br[1]) in COMM             and len(ops(bo[0])) and ops(bo[0])[-1] == ops(br[1])[-1] and ops(bo[1])[-1] == ops(br[0])[-1] and ops(bo[0])[-1] != ops(bo[1])[-1]:
        return 'OPERAND-ORDER', None
    # ---- aligned pairs
    if len(O) == len(R):
        pcs = [pair_class(a, b) for a, b in zip(O, R)]
        if 'mixed' not in pcs:
            s = set(pcs) - {'eq', 'disp'}
            reg = set()
            tok = ()
            for a, b, c in zip(O, R, pcs):
                if c == 'reg':
                    reg |= reg_pairs(a, b)
                if c == 'const':
                    tok += sym_tokens(a, b)
            if 'branch' in s and 'opord' in s and all(mn(base(a)) == JSWAP.get(mn(base(b)), '?') for a, b, c in zip(O, R, pcs) if c == 'branch'):
                s.discard('branch')
            if not s:
                return 'DISP', None
            if 'x87' in s:
                return 'X87', None
            if 'frame' in s and not s & {'const', 'opord', 'branch', 'reg'}:
                return 'FRAME', None
            if 'const' in s:
                return 'CONST-DATA', tok
            if 'opord' in s:
                return 'OPERAND-ORDER', None
            if 'branch' in s:
                return 'BRANCH', None
            if 'slot' in s:
                return 'FRAME', None
            if 'reg' in s:
                if all(isframe(x) for x, c in zip(O, pcs) if c == 'reg'):
                    return 'FRAME', None
                return 'REG', reg
            return 'OTHER', None
    # ---- whole-site comparisons (different length or mixed pairs)
    if all(isframe(x) for x in O + R):
        return 'FRAME', None
    co, cr = collections.Counter(bo), collections.Counter(br)
    cro, crr = collections.Counter(ro), collections.Counter(rr)
    jmps = any(isjump(x) or mn(x) == 'ret' for x in O + R)
    if co == cr or cro == crr:
        if jmps:
            return 'BRANCH', None
        if any(mn(x).startswith('f') for x in O + R):
            return 'SCHED', None  # same multiset: scheduling of fp loads/stores
        return 'SCHED', None
    # x87: drop fxch and compare with the fp family folded
    def fold(L):
        out = []
        for x in L:
            m = mn(x)
            if m == 'fxch':
                continue
            m2 = {'fdivr': 'fdiv', 'fsubr': 'fsub', 'fdivrp': 'fdiv', 'fsubrp': 'fsub', 'faddp': 'fadd', 'fmulp': 'fmul', 'fdivp': 'fdiv',
                  'fsubp': 'fsub', 'fstp': 'fst', 'fcomp': 'fcom', 'fcompp': 'fcom', 'fucomp': 'fucom', 'fucompp': 'fucom'}.get(m, m)
            out.append(m2 + ' ' + regm(x.split(' ', 1)[1]) if ' ' in x else m2)
        return out
    fx = [x for x in O + R if mn(x).startswith('f')]
    if fx and (any(mn(x) == 'fxch' for x in O + R) or len(fx) == len(O + R)):
        a, b = fold(ro), fold(rr)
        if a == b or collections.Counter(a) == collections.Counter(b):
            return 'X87', None
    # jumps are the only unmatched instructions
    nj = lambda L: collections.Counter(x for x in L if not isjump(x) and mn(x) != 'ret')
    if nj(ro) == nj(rr) and jmps:
        return 'BRANCH', None
    # calls vs inline code
    ca = sum(1 for x in O if mn(x) == 'call')
    cb = sum(1 for x in R if mn(x) == 'call')
    if ca != cb:
        fewer, more = (O, R) if ca < cb else (R, O)
        if len([x for x in fewer if mn(x) != 'call']) >= len([x for x in more if mn(x) != 'call']) + 2 or \
                (len(fewer) > len(more) and ca != cb):
            return 'CALL-INLINE', None
    # stack spill / reload / load-op split
    def nostack(L):
        out = []
        for x in L:
            if re.match(r'^mov (e?[abcd]x|e?[sd]i|e?bp|[abcd]l), dword ptr \[(esp|ebp)', x) or re.match(r'^mov dword ptr \[(esp|ebp)[^\]]*\], (e?[abcd]x|e?[sd]i|e?bp)$', x) or \
                    re.match(r'^mov (e[a-d]x|e[sd]i|ebp), (e[a-d]x|e[sd]i|ebp)$', x):
                continue
            out.append(slotm(STACK.sub('V', x)) if False else x)
        return out
    def vabs(x):
        x = REGRE.sub('V', STACK.sub('V', x))
        return re.sub(r'(dword|word|byte|qword) ptr V', 'V', x).replace('[V]', 'V')
    a, b = [vabs(x) for x in [regm(y) for y in nostack(bo)]], [vabs(x) for x in [regm(y) for y in nostack(br)]]
    a2, b2 = [vabs(slotm(x)) for x in [regm(y) for y in nostack(bo)]], [vabs(slotm(x)) for x in [regm(y) for y in nostack(br)]]
    if a != [vabs(x) for x in ro] or b != [vabs(x) for x in rr] or len(O) != len(R):
        if a == b or collections.Counter(a) == collections.Counter(b) or a2 == b2:
            return 'SPILL', None
    # load-op split: one side mov+op, other op with a memory operand
    nm = lambda L: collections.Counter(vabs(x) for x in L if mn(x) not in ('mov',))
    if abs(len(O) - len(R)) <= 2 and nm(ro) == nm(rr) and sum(nm(ro).values()) and len(O) != len(R):
        return 'SPILL', None
    if len(O) != len(R) and any(mn(x).startswith('f') and mn(x) != 'fwait' for x in O + R):
        return 'X87', None   # fp value kept on the fp stack vs stored/reloaded, extra fld/fstp, ...
    if len(O) != len(R):
        return 'EXTRA', None
    return 'OTHER', None


# ------------------------------------------------------------------ function level
def load_sites(diff):
    """reccmp diff -> list of hunks, each a list of segments ('E', [(oa,text)]) / ('D', [(oa,text)] orig, [(ra,text)] recomp)"""
    hunks = []
    for _hdr, groups in diff or []:
        segs = []
        for g in groups:
            if 'both' in g:
                lines = [(int(oa, 16) if oa else None, ANN.sub('', t)) for oa, t, ra in g['both']]
                segs.append(['E', lines])
            else:
                o = [(int(oa, 16) if oa else None, ANN.sub('', t)) for oa, t in g.get('orig', [])]
                r = [(int(ra, 16) if ra else None, ANN.sub('', t)) for ra, t in g.get('recomp', [])]
                if segs and segs[-1][0] == 'D':
                    segs[-1][1] += o
                    segs[-1][2] += r
                else:
                    segs.append(['D', o, r])
        hunks.append(segs)
    return hunks


def sites_of(entry, fstart):
    """-> list of raw site dicts"""
    sites = []
    for hi, segs in enumerate(load_sites(entry.get('diff'))):
        last = None
        for k, sg in enumerate(segs):
            if sg[0] == 'E':
                last = sg[1][-1][0] if sg[1] else last
                continue
            O = [t for _, t in sg[1]]
            R = [t for _, t in sg[2]]
            if not strip_pad(O) and not strip_pad(R):
                continue
            oa = next((a for a, _ in sg[1] if a is not None), None)
            if oa is None:
                oa = last
            if oa is None:
                oa = next((x[1][0][0] for x in segs[k + 1:] if x[0] == 'E' and x[1]), fstart)
            if all(re.match(r'^start \+ 0x[0-9a-f]+$', x) for x in O + R):
                continue   # jump-table entries shifted by a size change elsewhere
            cls, extra = classify_site(O, R)
            if cls == 'DISP':
                continue   # jump displacements only: knock-on of a size change elsewhere
            sites.append(dict(hunk=hi, idx=k, oa=oa, off=(oa - fstart) if oa is not None else -1, O=O, R=R, cls=cls, extra=extra,
                              n=max(len(O), len(R))))
    return sites


def collapse(sites):
    """-> list of collapsed site dicts (cls, off, n, members)"""
    out = []
    used = [False] * len(sites)
    # balanced windows inside a hunk: neighbouring sites whose orig and ours instruction multisets are equal
    def folds(L):
        f0 = lambda x: ('jcc' + x[x.index(' '):]) if isjump(x) and mn(x) != 'jmp' and not mn(x).startswith('loop') else x
        L = [f0(regm(base(x))) for x in strip_pad(L)]
        return [collections.Counter(L), collections.Counter(slotm(x) for x in L)]

    def balanced(win):
        O = [x for j in win for x in sites[j]['O']]
        R = [x for j in win for x in sites[j]['R']]
        fo, fr = folds(O), folds(R)
        if not any(a == b for a, b in zip(fo, fr)):
            return None
        if any(sites[j]['cls'] in ('REG', 'CONST-DATA', 'OPERAND-ORDER', 'FRAME') for j in win):
            return None
        if all(sites[j]['cls'] in ('SCHED', 'BRANCH') and len(win) == 1 for j in win):
            return None
        allx = O + R
        if any(mn(x) in ('jmp', 'ret') for x in allx) or collections.Counter(mn(x) for x in O if isjump(x)) != collections.Counter(mn(x) for x in R if isjump(x)):
            return 'BRANCH'
        return 'SCHED'

    byh = {0: list(range(len(sites)))}
    for hi, idxs in byh.items():
        i = 0
        while i < len(idxs):
            merged = False
            for w in (6, 5, 4, 3, 2):
                win = idxs[i:i + w]
                if len(win) < w or any(used[j] for j in win):
                    continue
                cls = balanced(win)
                if cls:
                    for j in win:
                        used[j] = True
                    out.append(dict(cls=cls, off=min(sites[j]['off'] for j in win), n=sum(sites[j]['n'] for j in win), members=win))
                    i += w
                    merged = True
                    break
            if not merged:
                i += 1
    # a pure delete and a pure insert elsewhere (other hunks): one moved instruction run
    dels = [i for i, s in enumerate(sites) if not used[i] and s['O'] and not s['R']]
    inss = [i for i, s in enumerate(sites) if not used[i] and s['R'] and not s['O']]
    for i in dels:
        for j in inss:
            if used[i] or used[j]:
                continue
            if folds(sites[i]['O'])[0] == folds(sites[j]['R'])[0] or folds(sites[i]['O'])[1] == folds(sites[j]['R'])[1]:
                used[i] = used[j] = True
                allx = sites[i]['O'] + sites[j]['R']
                out.append(dict(cls='BRANCH' if any(mn(x) in ('jmp', 'ret') for x in allx) else 'SCHED', off=min(sites[i]['off'], sites[j]['off']),
                                n=sites[i]['n'] + sites[j]['n'], members=[i, j]))
    # frame sites -> one
    fr = [i for i, s in enumerate(sites) if s['cls'] == 'FRAME' and not used[i]]
    if fr:
        # a callee-saved register pushed/popped on one side only: sites that mention it are the same decision
        pp = re.compile(r'^(push|pop) (ebx|esi|edi|ebp)$')
        xs = {top(REGRE.findall(x)[0]) for i in fr if bool(sites[i]['O']) != bool(sites[i]['R']) for x in sites[i]['O'] + sites[i]['R'] if pp.match(x)}
        absorbed = []
        if xs:
            for i, s in enumerate(sites):
                if not used[i] and s['cls'] in ('REG', 'EXTRA', 'SPILL', 'OTHER') and any(top(r) in xs for x in s['O'] + s['R'] for r in REGRE.findall(x)):
                    absorbed.append(i)
        mem = fr + absorbed
        cls = 'REG' if any(sites[i]['cls'] == 'REG' for i in absorbed) else 'FRAME'
        out.append(dict(cls=cls, off=min(sites[i]['off'] for i in mem), n=sum(sites[i]['n'] for i in mem), members=mem))
        for i in mem:
            used[i] = True
    # REG sites: connected consistent permutation groups
    groups = []   # [mapping dict, inv dict, members, pairs]
    for i, s in enumerate(sites):
        if used[i] or s['cls'] != 'REG':
            continue
        P = s['extra'] or set()
        placed = False
        for g in groups:
            share = bool(({a for a, _ in P} | {b for _, b in P}) & ({a for a, _ in g[3]} | {b for _, b in g[3]}))
            ok = all(g[0].get(a, b) == b and g[1].get(b, a) == a for a, b in P)
            if (share or P <= g[3]) and ok:
                for a, b in P:
                    g[0][a] = b
                    g[1][b] = a
                g[3] |= P
                g[2].append(i)
                placed = True
                break
        if not placed:
            groups.append([{a: b for a, b in P}, {b: a for a, b in P}, [i], set(P)])
    for g in groups:
        out.append(dict(cls='REG', off=min(sites[i]['off'] for i in g[2]), n=sum(sites[i]['n'] for i in g[2]), members=g[2]))
        for i in g[2]:
            used[i] = True
    # CONST-DATA with the same token pair
    cg = collections.OrderedDict()
    for i, s in enumerate(sites):
        if used[i] or s['cls'] != 'CONST-DATA':
            continue
        cg.setdefault(tuple(s['extra'] or ()) or ('?', i), []).append(i)
    for k, g in cg.items():
        out.append(dict(cls='CONST-DATA', off=min(sites[i]['off'] for i in g), n=sum(sites[i]['n'] for i in g), members=g))
        for i in g:
            used[i] = True
    # OPERAND-ORDER sites with the same instruction shape: one tie rule applied at several places
    og = collections.OrderedDict()
    for i, s in enumerate(sites):
        if not used[i] and s['cls'] == 'OPERAND-ORDER':
            og.setdefault(tuple(immm(regm(base(x))) for x in s['O']), []).append(i)
    for k, g in og.items():
        out.append(dict(cls='OPERAND-ORDER', off=min(sites[i]['off'] for i in g), n=sum(sites[i]['n'] for i in g), members=g))
        for i in g:
            used[i] = True
    for i, s in enumerate(sites):
        if not used[i]:
            out.append(dict(cls=s['cls'], off=s['off'], n=s['n'], members=[i]))
    out.sort(key=lambda c: (c['off'] if c['off'] >= 0 else 1 << 30))
    return out


def dominant(cs):
    if not cs:
        return ''
    cnt = collections.Counter()
    lines = collections.Counter()
    for c in cs:
        cnt[c['cls']] += 1
        lines[c['cls']] += c['n']
    return min(cnt, key=lambda k: (-cnt[k], -lines[k], CLASSES.index(k)))


def population(js, lib, sizes):
    for e in js['data']:
        if e.get('type') != 1 or e.get('library'):
            continue
        ad = int(e['address'], 16)
        if not (LO <= ad < HI) or ad in lib:
            continue
        if float(e['matching']) >= 1.0 and not e.get('effective'):
            continue
        if float(e['matching']) >= 1.0:
            continue
        yield e, ad, sizes.get(ad, 0)


def analyse(e, ad):
    sites = sites_of(e, ad)
    cs = collapse(sites)
    return sites, cs


def fmt_site(s, v=True):
    L = ['  site@+0x%x %s (hunk %d)' % (s['off'], s['cls'], s['hunk'])]
    if v:
        for x in s['O'][:8]:
            L.append('     - ' + x)
        for x in s['R'][:8]:
            L.append('     + ' + x)
    return '\n'.join(L)


def unit_map():
    sys.path.insert(0, HERE)
    import fnindex
    return fnindex.unit_map(os.path.join(ROOT, 'src'))


def shared():
    s = os.environ.get('LR2_SHARED')
    if s:
        return s
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import lr2paths
    return lr2paths.SHARED


def fnindex_classes(sh):
    out = {}
    p = os.path.join(sh, 'notes', 'fnindex.md')
    if not os.path.exists(p):
        return out
    for ln in open(p, encoding='utf-8', errors='replace'):
        c = [x.strip() for x in ln.split('|')]
        if len(c) > 10 and re.match(r'^0x[0-9a-f]+$', c[1]):
            out[int(c[1], 16)] = c[9]
    return out


def run_all(a):
    sh = shared()
    js = json.load(open(a.json, encoding='utf-8'))
    if not os.path.exists(os.path.join(sh, 'notes', 'library_functions.csv')): raise SystemExit('diffsites.py: needs ' + os.path.join(sh, 'notes', 'library_functions.csv') + ' (local notes data, not in the repo)')
    lib = {int(r['address'], 16) for r in csv.DictReader(open(os.path.join(sh, 'notes', 'library_functions.csv')))}
    sizes = {int(r['address'], 16): int(r['size']) for r in csv.DictReader(open(os.path.join(HERE, 'orig_sizes.csv')))}
    um = unit_map()
    rows = []
    for e, ad, size in population(js, lib, sizes):
        sites, cs = analyse(e, ad)
        cnt = collections.Counter(c['cls'] for c in cs)
        first = cs[0] if cs else None
        rows.append(dict(addr=ad, name=e['name'], unit=um.get('%06x' % ad, '?'), size=size, score=100 * float(e['matching']),
                         raw=len(sites), col=len(cs), cnt=cnt, dom=dominant(cs), first=(first['cls'], first['off']) if first else ('', -1),
                         sites=sites, cs=cs, stub=bool(e.get('stub'))))
    return rows


def write_outputs(rows, a):
    sh = shared()
    nd = os.path.join(sh, 'notes')
    with open(os.path.join(nd, 'diffsites.tsv'), 'w', encoding='utf-8', newline='') as fh:
        fh.write('addr\tunit\tsize\tscore\tsites_raw\tsites_collapsed\t' + '\t'.join(CLASSES) + '\tdominant\tfirst_class\tfirst_offset\n')
        for r in sorted(rows, key=lambda r: r['addr']):
            fh.write('0x%x\t%s\t%d\t%.2f\t%d\t%d\t%s\t%s\t%s\t%s\n' % (
                r['addr'], r['unit'], r['size'], r['score'], r['raw'], r['col'], '\t'.join(str(r['cnt'].get(c, 0)) for c in CLASSES),
                r['dom'] or '-', r['first'][0] or '-', ('0x%x' % r['first'][1]) if r['first'][1] >= 0 else '-'))
    fx = fnindex_classes(sh)
    L = ['# Diff sites census (generated by tools/diffsites.py --all; do not edit)', '']
    tot = len(rows)
    L.append('%d game functions below 100%% (reccmp.json %s), %d original bytes, %d unmatched bytes (size x (100-score)).' % (
        tot, os.path.relpath(a.json, ROOT) if os.path.isabs(a.json) else a.json, sum(r['size'] for r in rows),
        round(sum(r['size'] * (100 - r['score']) / 100 for r in rows))))
    L += ['', 'A SITE is a maximal run of differing instructions in reccmp\'s own alignment; classes and the collapse rules are in the',
          'docstring of tools/diffsites.py. "Collapsed" merges knock-on sites (one register permutation, all FRAME, same wrong global,',
          'a moved instruction = delete+insert). Dominant class = class with most collapsed sites, ties by instruction lines.', '']
    L += ['## Totals by dominant class', '', '| class | functions | unmatched bytes | orig bytes |', '|---|---|---|---|']
    byc = collections.defaultdict(list)
    for r in rows:
        byc[r['dom'] or 'NODIFF'].append(r)
    for c in sorted(byc, key=lambda c: -sum(r['size'] * (100 - r['score']) / 100 for r in byc[c])):
        rs = byc[c]
        L.append('| %s | %d | %d | %d |' % (c, len(rs), round(sum(r['size'] * (100 - r['score']) / 100 for r in rs)), sum(r['size'] for r in rs)))
    L += ['', '## Collapsed site count histogram (how many functions are N sites from matching)', '', '| sites | functions | unmatched bytes | cumulative functions |', '|---|---|---|---|']
    h = collections.Counter(min(r['col'], 12) for r in rows)
    cum = 0
    for k in sorted(h):
        cum += h[k]
        L.append('| %s | %d | %d | %d |' % (('%d' % k) if k < 12 else '12+', h[k],
                                             round(sum(r['size'] * (100 - r['score']) / 100 for r in rows if min(r['col'], 12) == k)), cum))
    hr = collections.Counter(min(r['raw'], 12) for r in rows)
    L += ['', 'Raw site count (before collapse): ' + ', '.join('%s:%d' % (('%d' % k) if k < 12 else '12+', hr[k]) for k in sorted(hr)), '']
    L += ['Raw total sites %d, collapsed total %d.' % (sum(r['raw'] for r in rows), sum(r['col'] for r in rows)), '']
    L += ['## Single-site functions (cheapest targets), by class', '']
    one = [r for r in rows if r['col'] == 1]
    for c in CLASSES:
        rs = sorted([r for r in one if r['dom'] == c], key=lambda r: -r['score'])
        if not rs:
            continue
        L += ['### %s (%d functions)' % (c, len(rs)), '', '| addr | unit | score | size | site offset | orig | ours |', '|---|---|---|---|---|---|---|']
        for r in rs:
            m0 = r['cs'][0]['members'] if r['cs'] else []
            if not m0:
                continue
            s = dict(off=r['cs'][0]['off'], O=[x for i in m0 for x in r['sites'][i]['O']], R=[x for i in m0 for x in r['sites'][i]['R']])
            o = '; '.join(s['O'][:4]) + (' ...(%d)' % len(s['O']) if len(s['O']) > 4 else '')
            t = '; '.join(s['R'][:4]) + (' ...(%d)' % len(s['R']) if len(s['R']) > 4 else '')
            L.append('| 0x%x | %s | %.2f | %d | +0x%x | `%s` | `%s` |' % (r['addr'], r['unit'], r['score'], r['size'], s['off'], o.replace('|', '/'), t.replace('|', '/')))
        L.append('')
    L += ['## Top 20 units by non-exact functions', '', '| unit | functions | unmatched bytes | single-site | dominant classes |', '|---|---|---|---|---|']
    bu = collections.defaultdict(list)
    for r in rows:
        bu[r['unit']].append(r)
    for u in sorted(bu, key=lambda u: (-len(bu[u]), u))[:20]:
        rs = bu[u]
        dc = collections.Counter(r['dom'] for r in rs).most_common(3)
        L.append('| %s | %d | %d | %d | %s |' % (u, len(rs), round(sum(r['size'] * (100 - r['score']) / 100 for r in rs)),
                                                 sum(1 for r in rs if r['col'] == 1), ', '.join('%s %d' % kv for kv in dc)))
    L += ['', '## Comparison with the fnindex class column (rows = fnindex class, columns = diffsites dominant class)', '',
          'fnindex classes are keyword classes of the last agent VERDICT (history), not measured from the diff; functions without a row count as "(none)".', '']
    cols = [c for c in CLASSES if any(r['dom'] == c for r in rows)]
    conf = collections.defaultdict(collections.Counter)
    for r in rows:
        conf[fx.get(r['addr'], '(none)') or '(none)'][r['dom']] += 1
    L.append('| fnindex \\ diffsites | ' + ' | '.join(cols) + ' | total |')
    L.append('|' + '---|' * (len(cols) + 2))
    for k in sorted(conf, key=lambda k: -sum(conf[k].values())):
        L.append('| %s | %s | %d |' % (k, ' | '.join(str(conf[k].get(c, 0)) for c in cols), sum(conf[k].values())))
    L.append('')
    vp = os.path.join(nd, 'diffsites_validation.md')
    if os.path.exists(vp):
        L += [open(vp, encoding='utf-8').read().rstrip(), '']
    open(os.path.join(nd, 'diffsites.md'), 'w', encoding='utf-8').write('\n'.join(L) + '\n')


# ------------------------------------------------------------------ selftest
SELF = [
    # (orig lines, ours lines, expected class)
    (['mov eax, dword ptr [esi + 4]'], ['mov ecx, dword ptr [esi + 4]'], 'REG'),
    (['add eax, ecx'], ['add ecx, eax'], 'OPERAND-ORDER'),
    (['cmp eax, ecx', 'jl 0x10'], ['cmp ecx, eax', 'jg 0x10'], 'OPERAND-ORDER'),
    (['mov eax, g_a (DATA)'], ['mov eax, g_b (DATA)'], 'CONST-DATA'),
    (['push 0x10'], ['push 0x14'], 'CONST-DATA'),
    (['mov eax, 1', 'mov ecx, 2'], ['mov ecx, 2', 'mov eax, 1'], 'SCHED'),
    (['sub esp, 0x10'], ['sub esp, 0x14'], 'FRAME'),
    (['mov eax, dword ptr [esp + 0x10]'], ['mov eax, dword ptr [esp + 0x14]'], 'FRAME'),
    (['push esi', 'push edi'], ['push edi', 'push esi'], 'FRAME'),
    (['fdiv dword ptr [esi]'], ['fdivr dword ptr [esi]'], 'X87'),
    (['fld dword ptr [esi]', 'fxch st(1)'], ['fld dword ptr [esi]'], 'X87'),
    (['mov dword ptr [esp + 0x10], eax'], [], 'SPILL'),
    (['jge 0x10'], ['jl 0x10'], 'BRANCH'),
    (['call foo (FUNCTION)'], ['mov eax, dword ptr [ecx + 4]', 'add eax, 1', 'mov dword ptr [ecx + 4], eax'], 'CALL-INLINE'),
    (['xor eax, eax'], ['mov eax, 0', 'inc ecx'], 'EXTRA'),
    (['lea eax, [ecx + 4]'], ['sub eax, ecx'], 'OTHER'),
    (['fld dword ptr [esi]'], ['fld dword ptr [edi]'], 'REG'),
    (['mov edx, dword ptr [esi + eax]'], ['mov edx, dword ptr [eax + esi]'], 'OPERAND-ORDER'),
    (['mov edx, dword ptr [esi + 0xa8]', 'imul edx, dword ptr [esi + 0xa0]'], ['mov edx, dword ptr [esi + 0xa0]', 'imul edx, dword ptr [esi + 0xa8]'], 'OPERAND-ORDER'),
    (['fcomp dword ptr [esp + 0x18]'], ['fcom dword ptr [esp + 0x18]'], 'X87'),
]


def selftest():
    bad = 0
    for O, R, want in SELF:
        got = classify_site(O, R)[0]
        if got != want:
            bad += 1
            print('SELFTEST FAIL: %s -> %s (want %s): %s | %s' % (O, got, want, O, R))
    # collapse: one permutation across 3 sites -> 1 collapsed site
    def mk(h, i, o, r, off):
        c, x = classify_site([o], [r])
        return dict(hunk=h, idx=i, oa=off, off=off, O=[o], R=[r], cls=c, extra=x, n=1)
    s = [mk(0, 1, 'mov eax, ecx', 'mov ecx, eax', 0), mk(1, 1, 'add eax, 1', 'add ecx, 1', 8), mk(2, 1, 'push edx', 'push eax', 16)]
    cs = collapse(s)
    if len(cs) != 2:
        bad += 1
        print('SELFTEST FAIL collapse REG: %d' % len(cs))
    # moved instruction: delete here, insert there
    s = [dict(hunk=0, idx=1, oa=0, off=0, O=['mov eax, 1'], R=[], cls='EXTRA', extra=None, n=1),
         dict(hunk=0, idx=3, oa=8, off=8, O=[], R=['mov eax, 1'], cls='EXTRA', extra=None, n=1)]
    cs = collapse(s)
    if len(cs) != 1 or cs[0]['cls'] != 'SCHED':
        bad += 1
        print('SELFTEST FAIL collapse move: %s' % cs)
    print('selftest: %d cases, %d failures' % (len(SELF) + 2, bad))
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--json', default=os.path.join(builddir.default(), 'reccmp.json'))
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if a.all:
        rows = run_all(a)
        write_outputs(rows, a)
        print('diffsites: %d functions, wrote notes/diffsites.tsv and notes/diffsites.md in %s' % (len(rows), shared()))
        cnt = collections.Counter(r['dom'] for r in rows)
        print(' '.join('%s=%d' % kv for kv in cnt.most_common()))
        return 0
    js = json.load(open(a.json, encoding='utf-8'))
    want = {int(x, 16) for x in a.addrs}
    for e in js['data']:
        if e.get('type') == 1 and int(e['address'], 16) in want:
            ad = int(e['address'], 16)
            sites, cs = analyse(e, ad)
            print('%s %s  score %.2f  raw %d collapsed %d  dominant %s' % (e['address'], e['name'], 100 * float(e['matching']), len(sites), len(cs), dominant(cs)))
            for c in cs:
                print('  [collapsed %s +0x%x, %d site(s)]' % (c['cls'], c['off'], len(c['members'])))
            if a.v:
                for s in sites:
                    print(fmt_site(s))
    return 0


if __name__ == '__main__':
    sys.exit(main())
