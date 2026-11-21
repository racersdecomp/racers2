#!/usr/bin/env python
"""triage.py - deterministic diff triage for the LR2 matching work.

  triage.py 0xADDR [0xADDR ...]     human report per function: regions, source lines, category, candidate rules
  triage.py --json 0xADDR           the same as JSON (for the permuter / sweeps)
  triage.py --similar-fixes 0xADDR [-k 5]   past fixes (notes/fixledger) whose before-state looked like this function's diff
  triage.py --all                   whole tree: notes/triage/functions.tsv + summary.md (+ cache)
  triage.py --json-file F --pdb P   use another reccmp.json / PDB (validation of an old build)

Inputs: <build>/reccmp.json (reccmp's own aligned diff = same alignment and operand masking as the score; written by
tools/cmp.sh) and <build>/LEGORacers2.pdb (source lines, via the cvdump that ships with reccmp).  No rebuild needed.
Build: LR2_BUILD (default "build") under the worktree.  Output dir: $LR2_SHARED/notes/triage.

Categories (see CATEGORIES below): reorder, vptr-order, structcopy-order, regswap, fpcommute, addrorder, stackslot,
litconst, const-value, symbol (NOT FIXABLE when the name looks like a static-local / thunk / folded function),
calling-conv, call-diff, loop, switch, nullcheck, rebias, frame, block-extra, block-missing, shape.
"""
import bisect
import collections
import difflib
import hashlib
import json
import os
import pickle
import re
import subprocess
import sys
import time

VERSION = hashlib.sha1(open(__file__, 'rb').read()).hexdigest()[:10]
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
TEXT_BASE = 0x401000  # section 0001 offset -> VA


def shared_root():
    v = os.environ.get('LR2_SHARED')
    if v:
        return v
    try:
        c = subprocess.check_output(['git', '-C', ROOT, 'rev-parse', '--path-format=absolute', '--git-common-dir'],
                                    text=True).strip()
        return os.path.dirname(c)
    except Exception:
        return ROOT


SHARED = shared_root()
OUTDIR = os.environ.get('TRIAGE_OUT') or os.path.join(SHARED, 'notes', 'triage')

# ------------------------------------------------------------------------------------------------ rule book
RULES = {
    'R1': 'statement order: constant store / zeroing / single load is 1-4 places off in the same block (try moving the statement)',
    'R2': 'ctor init-list vs body split: vptr store marks the boundary; members stored before it are in the init list',
    'R3': 'loop form: write the natural indexed loop (counter vs strength-reduced pointer; `int i = 0;` before the pointer local)',
    'R4': 'struct copy order: inline operator= returning void vs *this, or plain struct assignment',
    'R5a': 'x87 same-kind operands: `a + b` loads b first, swap them in the source',
    'R5b': 'x87 constant loaded first: the constant is a NAMED `static const float` (GLOBAL at the orig address), not a literal',
    'R5c': 'x87 operand loaded first went through a float local / inline accessor: add `float t = x;` (try each float operand, also an earlier one)',
    'R6': 'register differs, shape nearly equal: remove/add a named temp, ternary vs if/else assign, cached global pointer local',
    'R7': 'store is in a later basic block: statement goes after the if/else join or inside the loop',
    'R8': 'stack offsets shifted after pushes: object is a temporary in the argument list (`f(&sVec3(0,0,0))`)',
    'R9': 'constant member store of a local struct before a ctor call: struct needs an inline ctor with init list (header)',
    'R10': 'named local: remove `p = f(); x = *p;` or the opposite, hoist object/args into locals before the call (object expression evaluated first)',
    'R11': 'pointer set-up (`lea reg,[this+n]`) before a neighbouring store: declare the pointer local before that store',
    'R12': 'identical stores <-> loop, scalar stores <-> inline Set() helper, `v++, i++` order',
    'R13': 'loop guard: `if (n>0) do{}while(--n)` <-> `for (n=..; n>0; n--)`; nested if <-> flat condition',
    'R14': 'x87 sums: right operand evaluated first for equal-weight sides (reverse the term order; for products use R5c)',
    'R15': 'chained assignment `a = b = expr` keeps the value on the FPU stack',
    'R16': 'compare/assign with a shared-pool float global where the original used a literal: use 0.0f / 1.0f / 0.5f ...',
    'R21': 'scratch ROTATION (eax->ecx->edx): the local allocator hands eax,ecx,edx round-robin through the whole function; one more/fewer scratch temp EARLIER (or a precoloured skip) shifts every later one - find the first differing scratch register and fix the shape there',
    'R22': 'scratch 2-swap with ecx/eax: a temp live across a precoloured ecx (thiscall `this`, shift count, rep) or eax (return) skips it: object-before-args (`T* o = g_x; o->F(arg)`) / evaluation order of the call',
    'R23': 'operand order: `cmp a,b` vs `cmp b,a` / commutative op sides: write the comparison the other way round (`end <= p` -> `p >= end`), or swap kinds (indirect [reg] operand stays memory on the right of -/cmp)',
    'R24': 'load-op split: a global/stack operand of add/sub/and/or/xor/cmp is loaded into a free scratch register first (post-pass, per block, from eax); an indirect [reg+n] operand is not - the free registers at that point decide',
    'R25': 'reg-reg copy: parameter copied to a register vs read from its slot, or copy not coalesced - number of uses / uses across calls of the parameter, named copy',
    'C1': 'compare form: `a < b` vs `b > a`, `x < 9` vs `x <= 8`, `> -1` vs `>= 0`, `!(a > b)`: swap operand order / bound form until the cmp+jcc match',
    'K1': 'search/copy loop: walking pointer + counter (`int i = 0;` BEFORE the pointer local; countdown + `return total - n`)',
    'K2': 'switch vs if-chain/formula: write the switch out with every case so the jump table matches',
    'K3': 'inlined helper: add a file-local `inline` copy of the callee (or call it out of line if ours inlined)',
    'K4': 'temporaries: original materialises vector temporaries (`m = sVec3C(0,0,0)` stack temp + reload); member type / helper type wrong',
    'K5': 'member TYPE has an out-of-line ctor the original did not call: give the member a same-size plain struct (local to the class)',
    'K6': 'wrong signature / missing `return this` / base-class cast form (`(T*)((char*)p+off)` has no null check)',
    'K7': 'branch polarity / create-first order / `^` between bool compares',
    'K8': 'struct re-base: all field accesses through one base shifted by a constant -> member/base class layout (padding or a base member missing)',
    'K9': 'volatile-byte or bit-field style flag clear (`mov eax,[m]; and al,0xfe; mov [m],eax`)',
    'K10': 'member copied with integer mov in the original but fld/fstp in ours (or reverse): member/struct type (int vs float), or struct assignment instead of per-member float copy',
    'K11': 'signedness / width: movsx vs mov / movzx: char vs unsigned char, short vs int return or cast',
    'K12': 'float vs double: literal without/with `f` suffix, double local where original used float (or reverse)',
    'S1': 'NOT FIXABLE from source: symbol naming / folded duplicate / function-local static / atexit thunk (sym1 classes)',
    'S2': 'constant value differs (immediate): check the original constant (possible real bug or wrong literal)',
    'S3': 'frame size differs: follows from another cause (temps, spills, register pressure) - fix the others first',
}
CATEGORY_RULES = {
    'reorder': ['R1', 'R10', 'R11', 'R12'],
    'vptr-order': ['R2', 'R9', 'K3', 'K5'],
    'structcopy-order': ['R4', 'R1'],
    'regswap': ['R6', 'R10', 'R1', 'R3', 'R11', 'K3'],
    # reg3: regswap split by WHICH allocator decision differs (notes/vc6_register_allocation.md, reg3 sections)
    'regswap-callee': ['R6', 'R10', 'R1', 'K3'],        # global colouring: priority / tie (regwhy.py)
    'regswap-scratch': ['R21', 'R22', 'R10', 'R6'],     # local pass: round-robin cursor / precoloured conflict
    'regswap-operand': ['R23', 'R19', 'R5a'],           # operand order of a commutative op / compare
    'regswap-reload': ['R24', 'R10', 'R6'],             # load-op split, or memory re-read vs register
    'regswap-copy': ['R25', 'R10', 'R6'],               # extra/missing reg-reg copy: parameter copy / coalescing
    'fpcommute': ['R5a', 'R5b', 'R5c', 'R14', 'R15', 'R16'],
    'addrorder': ['R3', 'K1'],
    'stackslot': ['R8', 'R5c', 'S3'],
    'litconst': ['R16', 'R5b'],
    'const-value': ['S2', 'C1', 'K2'],
    'symbol': ['S1'],
    'calling-conv': ['R10', 'K6'],
    'call-diff': ['K3', 'K4', 'K5'],
    'loop': ['R3', 'R13', 'K1'],
    'switch': ['K2'],
    'nullcheck': ['K6'],
    'rebias': ['K8'],
    'frame': ['S3', 'K4'],
    'block-extra': ['K3', 'K7', 'K4'],
    'block-missing': ['K3', 'K7', 'K4'],
    'shape': ['K4', 'K7', 'R10', 'R6'],
    'branch-cond': ['C1', 'K7', 'R13', 'R5a'],
    'temp': ['R10', 'R11', 'R6', 'R1'],
    'literal-type': ['K12', 'R16'],
    'int-fp-copy': ['K10', 'R4'],
    'type-cast': ['K11', 'K6', 'K12'],
    'stack-temps': ['K4', 'R8', 'K5'],
}
# categories where the fix is a pure source-statement/constant edit that a tool can try without reading (sweep readiness)
MECHANICAL = {
    'litconst': 'literal vs named float constant: substitute 0.0f/1.0f (or the named const) per site, accept if score rises (lit1 did this)',
    'fpcommute': 'x87 operand order: swap same-kind operands / add a float temp per operand, rebuild-free via the scratch harness',
    'reorder': 'single moved store/load/const: statement-move search (stmtswap.py, 1-4 places)',
    'vptr-order': 'ctor init-list/body split search (lsearch.py ctor)',
    'structcopy-order': 'operator= return type void/*this switch in the header',
}

CATEGORY_PRIO = ['int-fp-copy', 'type-cast', 'literal-type', 'block-missing', 'block-extra', 'call-diff', 'switch', 'loop', 'rebias', 'nullcheck', 'stack-temps',
                 'calling-conv', 'frame', 'shape', 'branch-cond', 'const-value', 'litconst', 'symbol', 'stackslot', 'fpcommute', 'addrorder', 'regswap',
                 'regswap-callee', 'regswap-scratch', 'regswap-operand', 'regswap-reload', 'regswap-copy',
                 'structcopy-order', 'vptr-order', 'reorder']

# ------------------------------------------------------------------------------------------------ instruction text
REG_RE = r"\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?[sb]p)\b"
REG32 = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx',
         'dl': 'edx', 'dh': 'edx', 'dx': 'edx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp', 'sp': 'esp'}
ANN_RE = re.compile(r'\s*\t\(([^)]*?):(\d+)(?:, pinned)?\)\s*$')
NUM_RE = re.compile(r'^-?(0x[0-9a-fA-F]+|\d+)$')
MEM_RE = re.compile(r'^(?:(byte|word|dword|qword|tbyte|xmmword) ptr )?(?:(\w+):)?\[(.*)\]$')


def split_ops(s):
    out, depth, cur = [], 0, ''
    i = 0
    while i < len(s):
        c = s[i]
        if c in '[(':
            depth += 1
        elif c in '])':
            depth -= 1
        if c == ',' and depth == 0 and s[i:i + 2] == ', ':
            out.append(cur)
            cur = ''
            i += 2
            continue
        cur += c
        i += 1
    if cur:
        out.append(cur)
    return out


def parse_ins(text):
    text = text.strip()
    parts = text.split(None, 1)
    mn = parts[0]
    ops = split_ops(parts[1]) if len(parts) > 1 else []
    # prefixes (rep, lock)
    if mn in ('rep', 'repe', 'repne', 'lock') and ops:
        p2 = parts[1].split(None, 1)
        mn = mn + ' ' + p2[0]
        ops = split_ops(p2[1]) if len(p2) > 1 else []
    return mn, ops


def num(s):
    return int(s, 16) if '0x' in s.lower() else int(s)


def parse_mem(op):
    m = MEM_RE.match(op)
    if not m:
        return None
    size, _seg, inner = m.groups()
    sym = None
    sm = re.match(r'^(.*?) \(([A-Z]+)\)$', inner)
    if sm:
        inner, kind = sm.group(1), sm.group(2)
    inner = inner.replace(' - ', ' + -')
    regs, disp = [], None
    for t in inner.split(' + '):
        t = t.strip()
        if not t:
            continue
        base = t.split('*')[0]
        if re.fullmatch(REG_RE, base):
            regs.append(t)
        elif NUM_RE.match(t):
            disp = (disp or 0) + num(t)
        else:
            sym = t if sym is None else sym + '+' + t
    return {'size': size, 'regs': regs, 'disp': disp, 'sym': sym, 'raw': op}


def kind_of(ins):
    mn, ops = parse_ins(ins)
    if mn == 'mov':
        a, b = (ops + ['', ''])[:2]
        if '[' in a:
            return 'store'
        if '[' in b:
            return 'load'
        if re.fullmatch(REG_RE, b.strip()):
            return 'regmove'
        return 'const'
    if mn in ('xor', 'sub') and len(ops) == 2 and ops[0] == ops[1]:
        return 'zero'
    if mn == 'lea':
        return 'lea'
    if mn.startswith('f'):
        return 'fp'
    if mn in ('push', 'pop'):
        return mn
    if mn in ('add', 'sub') and ops and ops[0] == 'esp':
        return 'espadj'
    if mn in ('inc', 'dec', 'add', 'sub', 'imul', 'shl', 'sar', 'shr', 'and', 'or', 'neg', 'not', 'xor'):
        return 'arith'
    if mn in ('cmp', 'test'):
        return 'cmp'
    if mn.startswith('j'):
        return 'jump'
    return mn


def clean(s):
    """instruction with relative jump/call displacement masked"""
    m = re.match(r'^(j\w+|loop\w*)\s+(-?0x[0-9a-f]+|-?\d+)$', s)
    if m:
        return m.group(1) + ' REL'
    m = re.match(r'^call\s+(-?0x[0-9a-f]+)$', s)
    if m:
        return 'call REL'
    return s


def n_stack(s):
    return re.sub(r'\[esp( [+-] 0x[0-9a-f]+| [+-] \d+)?\]', '[esp+S]', s)


def n_addr(s):
    def f(m):
        return '[' + ' + '.join(sorted(m.group(1).split(' + '))) + ']'
    return re.sub(r'\[([^\]]+)\]', f, s)


def n_fp(s):
    m = re.match(r'^(fld|fmul|fadd|fild|fsub|fsubr|fdiv|fdivr)\s+(.*)$', s)
    if m and 'st(' not in m.group(2):
        return 'FPLOADOP ' + m.group(2)
    m = re.match(r'^(fmulp|faddp|fmul|fadd|fsubp|fsubrp|fsub|fsubr|fdivp|fdivrp)\s+st\(\d\)(, st\(\d\))?$', s)
    if m:
        return 'FPOP'
    return s


def n_reg(s):
    return re.sub(REG_RE, 'R', s)


def n_sym(s):
    mn, ops = parse_ins(s)
    out = []
    for o in ops:
        mm = parse_mem(o)
        if mm:
            o2 = (mm['size'] + ' ptr ' if mm['size'] else '') + '[' + ' + '.join(
                [r for r in mm['regs']] + (['N'] if mm['disp'] is not None else []) + (['SYM'] if mm['sym'] else [])) + ']'
            out.append(o2)
        elif NUM_RE.match(o):
            out.append('N')
        elif re.fullmatch(REG_RE, o) or o.startswith('st'):
            out.append(o)
        else:
            out.append('SYM')
    return mn + ' ' + ', '.join(out)


def n_cmp(s):
    m = re.match(r'^(cmp|test)\s+(.*)$', s)
    if m:
        return m.group(1) + ' ' + ', '.join(sorted(split_ops(m.group(2))))
    if re.match(r'^j(?!mp)\w+ REL$', s):
        return 'jCC REL'
    return s


LEVELS = [('reorder', lambda s: s), ('stackslot', n_stack), ('addrorder', n_addr), ('fpcommute', n_fp),
          ('branch-cond', n_cmp), ('regswap', n_reg), ('symbol', n_sym)]


# ------------------------------------------------------------------------------------------------ line table
class Lines:
    """recomp address -> (file, line) from the PDB (cvdump -l)."""

    def __init__(self, pdb, cache_dir=None):
        self.blocks = []  # (start, end, file, [(addr, line)...])
        key = None
        cpath = None
        if cache_dir:
            st = os.stat(pdb)
            key = '%d-%d' % (st.st_size, int(st.st_mtime))
            cpath = os.path.join(cache_dir, 'lines-%s.pkl' % hashlib.sha1(os.path.abspath(pdb).encode()).hexdigest()[:8])
            try:
                with open(cpath, 'rb') as fh:
                    k, blocks = pickle.load(fh)
                if k == key:
                    self.blocks = blocks
                    self._index()
                    return
            except Exception:
                pass
        cv = os.path.join(SHARED, '.venv', 'Lib', 'site-packages', 'reccmp', 'bin', 'cvdump.exe')
        txt = subprocess.run([cv, '-l', pdb], capture_output=True, text=True, errors='replace').stdout
        hdr = re.compile(r'^\s+(.+?) \(\w+\), 0001:([0-9A-F]+)-([0-9A-F]+), line/addr pairs = (\d+)')
        cur = None
        for ln in txt.splitlines():
            m = hdr.match(ln)
            if m:
                f = m.group(1).replace('\\', '/').split('/')[-1]
                cur = (TEXT_BASE + int(m.group(2), 16), TEXT_BASE + int(m.group(3), 16), f, [])
                self.blocks.append(cur)
                continue
            if cur is not None and ln.startswith('   ') and ln.strip():
                t = ln.split()
                for i in range(0, len(t) - 1, 2):
                    try:
                        cur[3].append((TEXT_BASE + int(t[i + 1], 16), int(t[i])))
                    except ValueError:
                        pass
        self.blocks.sort(key=lambda b: b[0])
        if cpath:
            try:
                os.makedirs(cache_dir, exist_ok=True)
                with open(cpath, 'wb') as fh:
                    pickle.dump((key, self.blocks), fh)
            except Exception:
                pass
        self._index()

    def _index(self):
        self.starts = [b[0] for b in self.blocks]
        self._addrs = {}

    def block_at(self, addr):
        i = bisect.bisect_right(self.starts, addr) - 1
        # overlapping inline blocks: scan back a few
        for j in range(i, max(i - 4, -1), -1):
            b = self.blocks[j]
            if b[0] <= addr < b[1]:
                return b
        return None

    def lookup(self, addr):
        b = self.block_at(addr)
        if not b:
            return None
        ents = b[3]
        ak = self._addrs.get(id(b))
        if ak is None:
            ak = self._addrs[id(b)] = [e[0] for e in ents]
        k = bisect.bisect_right(ak, addr) - 1
        if k < 0:
            return (b[2], ents[0][1]) if ents else None
        return (b[2], ents[k][1])

    def func_extent(self, addr):
        b = self.block_at(addr)
        return (b[0], b[1], b[2]) if b else None


# ------------------------------------------------------------------------------------------------ source text
class Src:
    def __init__(self, roots):
        self.idx = {}
        self.cache = {}
        for r in roots:
            for dp, dn, fn in os.walk(r):
                for f in fn:
                    if f.lower().endswith(('.cpp', '.h', '.c', '.inl')):
                        self.idx.setdefault(f.lower(), os.path.join(dp, f))

    def text(self, fname, line):
        p = self.idx.get(fname.lower())
        if not p:
            return ''
        if p not in self.cache:
            try:
                self.cache[p] = open(p, encoding='utf-8', errors='replace').read().splitlines()
            except OSError:
                self.cache[p] = []
        L = self.cache[p]
        return L[line - 1].strip() if 0 < line <= len(L) else ''


# ------------------------------------------------------------------------------------------------ stream building
def build_hunks(diff):
    """reccmp diff -> list of hunks; each hunk is a list of items {k:'b'|'o'|'r', oa, ra, t, ann}"""
    hunks = []
    for _hdr, groups in diff or []:
        st = []
        for g in groups:
            if 'both' in g:
                for oa, t, ra in g['both']:
                    m = ANN_RE.search(t)
                    ann = (m.group(1), int(m.group(2))) if m else None
                    st.append({'k': 'b', 'oa': int(oa, 16) if oa else None, 'ra': int(ra, 16) if ra else None, 't': ANN_RE.sub('', t), 'ann': ann})
            else:
                for oa, t in g.get('orig', []):
                    st.append({'k': 'o', 'oa': int(oa, 16) if oa else None, 'ra': None, 't': ANN_RE.sub('', t), 'ann': None})
                for ra, t in g.get('recomp', []):
                    m = ANN_RE.search(t)
                    ann = (m.group(1), int(m.group(2))) if m else None
                    st.append({'k': 'r', 'oa': None, 'ra': int(ra, 16) if ra else None, 't': ANN_RE.sub('', t), 'ann': ann})
        hunks.append(st)
    return hunks


PAD_RE = re.compile(r'^(nop|int3|nop\s.*|lea esi, \[esi\]|lea edi, \[edi\])\s*$')


def _balanced(items):
    O = [x for x in items if x['k'] == 'o' and not PAD_RE.match(x['t'])]
    R = [x for x in items if x['k'] == 'r' and not PAD_RE.match(x['t'])]
    O, R = strip_rel(O, R)
    O = [clean(x['t']) for x in O]
    R = [clean(x['t']) for x in R]
    if not O or not R:
        return False
    for _n, fn in LEVELS:
        O = [fn(x) for x in O]
        R = [fn(x) for x in R]
        if collections.Counter(O) == collections.Counter(R):
            return True
    return False


def merge_balanced(hunk, regs):
    """merge neighbouring clusters whose union is a pure move/rename (a reorder split by > GAP matching insns)"""
    out = []
    i = 0
    while i < len(regs):
        r = dict(regs[i])
        if not _balanced(hunk[r['lo']:r['hi'] + 1]):
            for j in range(i + 1, min(i + 4, len(regs))):
                if _balanced(hunk[r['lo']:regs[j]['hi'] + 1]):
                    r['hi'] = regs[j]['hi']
                    i = j
                    break
        out.append(r)
        i += 1
    return out


def split_regions(hunk):
    """maximal runs of non-matching items -> clusters (regions separated by <= GAP matching insns are one cluster)"""
    GAP = 4
    regs = []
    cur = None
    gap = 0
    for i, it in enumerate(hunk):
        if it['k'] == 'b':
            if cur is not None:
                gap += 1
                if gap > GAP:
                    regs.append(cur)
                    cur = None
            continue
        if cur is None:
            cur = {'lo': i, 'hi': i}
        cur['hi'] = i
        gap = 0
    if cur is not None:
        regs.append(cur)
    regs = merge_balanced(hunk, regs)
    out = []
    for r in regs:
        seg = hunk[r['lo']:r['hi'] + 1]
        before = hunk[max(0, r['lo'] - 3):r['lo']]
        after = hunk[r['hi'] + 1:r['hi'] + 4]
        # strict regions inside the cluster
        sub = []
        c = None
        for it in seg:
            if it['k'] != 'b' and PAD_RE.match(it['t']):
                continue
            if it['k'] == 'b':
                if c is not None:
                    sub.append(c)
                    c = None
                continue
            if c is None:
                c = {'o': [], 'r': []}
            c['o' if it['k'] == 'o' else 'r'].append(it)
        if c is not None:
            sub.append(c)
        O = [x for x in seg if x['k'] == 'o' and not PAD_RE.match(x['t'])]
        R = [x for x in seg if x['k'] == 'r' and not PAD_RE.match(x['t'])]
        O, R = strip_rel(O, R)
        keep = {id(x) for x in O + R}
        sub = [s for s in sub if any(id(x) in keep for x in s['o'] + s['r'])]
        out.append({'seg': seg, 'before': before, 'after': after, 'regions': sub, 'O': O, 'R': R})
    return [c for c in out if c['O'] or c['R']]


REL_J = re.compile(r'^(j\w+|loop\w*)\s+-?(0x[0-9a-f]+|\d+)$')


def strip_rel(O, R):
    """drop pairs of jumps that differ only in their relative displacement (a consequence of code size elsewhere)"""
    cnt = collections.Counter()
    for x in O:
        m = REL_J.match(x['t'])
        if m:
            cnt[(m.group(1), 'o')] += 1
    drop_o, drop_r = set(), set()
    avail = collections.Counter()
    for x in R:
        m = REL_J.match(x['t'])
        if m:
            avail[m.group(1)] += 1
    for x in O:
        m = REL_J.match(x['t'])
        if m and avail[m.group(1)] > 0:
            avail[m.group(1)] -= 1
            drop_o.add(id(x))
            drop_r.add(m.group(1))
    # remove the same number of R jumps per mnemonic
    take = collections.Counter()
    for x in O:
        if id(x) in drop_o:
            take[REL_J.match(x['t']).group(1)] += 1
    R2 = []
    for x in R:
        m = REL_J.match(x['t'])
        if m and take[m.group(1)] > 0:
            take[m.group(1)] -= 1
            continue
        R2.append(x)
    return [x for x in O if id(x) not in drop_o], R2


# ------------------------------------------------------------------------------------------------ classification helpers
def pair_by_key(O, R, fn):
    qs = collections.defaultdict(list)
    for r in R:
        qs[fn(clean(r['t']))].append(r)
    pairs = []
    for o in O:
        q = qs.get(fn(clean(o['t'])))
        if q:
            pairs.append((o, q.pop(0)))
    return pairs


def reg_pairs(a, b):
    ra = re.findall(REG_RE, a)
    rb = re.findall(REG_RE, b)
    if len(ra) != len(rb):
        return []
    return [(x, y) for x, y in zip(ra, rb) if x != y]


def reg_mapping(pairs):
    m = collections.defaultdict(collections.Counter)
    for o, r in pairs:
        for x, y in reg_pairs(o['t'], r['t']):
            m[x][y] += 1
    mapping = {x: c.most_common(1)[0][0] for x, c in m.items()}
    consistent = all(len(c) == 1 for c in m.values()) and len(set(mapping.values())) == len(mapping)
    return mapping, consistent


def operand_diffs(a, b):
    """kinds of operand differences between two instructions with equal mnemonic; [] if not comparable"""
    ma, oa = parse_ins(clean(a))
    mb, ob = parse_ins(clean(b))
    if ma != mb or len(oa) != len(ob):
        return None
    out = []
    for x, y in zip(oa, ob):
        if x == y:
            continue
        mx, my = parse_mem(x), parse_mem(y)
        rx = re.fullmatch(REG_RE, x) or x.startswith('st')
        ry = re.fullmatch(REG_RE, y) or y.startswith('st')
        if rx and ry:
            out.append(('reg', x, y))
        elif mx and my:
            if mx['sym'] != my['sym']:
                lit = ('(FLOAT)' in x) != ('(FLOAT)' in y)
                out.append(('litconst' if lit else 'sym', mx['sym'] or x, my['sym'] or y, x, y))
            elif sorted(mx['regs']) != sorted(my['regs']):
                if [re.sub(r'\*\d', '', r) for r in mx['regs']] == [re.sub(r'\*\d', '', r) for r in my['regs']]:
                    out.append(('scale', x, y))
                else:
                    out.append(('reg', x, y))
            elif mx['regs'] != my['regs']:
                out.append(('addrorder', x, y))
            elif mx['disp'] != my['disp']:
                if mx['regs'] and mx['regs'][0] == 'esp':
                    out.append(('stack', mx['disp'], my['disp']))
                else:
                    out.append(('disp', (mx['disp'] or 0), (my['disp'] or 0), mx['regs']))
            else:
                out.append(('size', x, y))
        elif NUM_RE.match(x) and NUM_RE.match(y):
            out.append(('imm', num(x), num(y)))
        elif (mx or my) and not (rx or ry):
            out.append(('sym', x, y))
        elif not (mx or my or rx or ry or NUM_RE.match(x) or NUM_RE.match(y)):
            out.append(('sym', x, y))
        elif (NUM_RE.match(x) and not NUM_RE.match(y) and not (mx or my or rx or ry)) or \
                (NUM_RE.match(y) and not NUM_RE.match(x) and not (mx or my or rx or ry)):
            out.append(('sym', x, y))
        else:
            out.append(('operand-kind', x, y))
    return out


NOTFIX_PAT = re.compile(r'(\?s_|\?\?_B|\$S\d|@@YA.*@@@|`.*::`\d+\'|FUN_inline_Get\w+@@|atexit|0x4038d0|\bg_unk0x52f2\w+|\bg_pi\b)')


def sym_fixability(a, b):
    s = a + ' ' + b
    if NOTFIX_PAT.search(s):
        return 'static-local / thunk / shared-constant naming (NOT FIXABLE, sym1)'
    if 'vftable' in s or '`vftable' in s:
        return 'vftable naming (VTABLE annotation, sym1)'
    return ''


def calls_of(items):
    out = []
    for x in items:
        mn, ops = parse_ins(x['t'])
        if mn == 'call':
            out.append(clean(x['t']) if ops and not ops[0].startswith('dword ptr') else 'call ' + ops[0])
    return out


def callee_name(c):
    c = re.sub(r'^call\s+', '', c)
    return re.sub(r'\s*\((FUNCTION|DATA|OFFSET)\)$', '', c)


def moved_info(cl):
    """for a multiset-equal cluster: which instructions moved and what lies between."""
    seg = cl['seg']
    bidx = 0
    pos_o, pos_r = {}, {}
    # position = number of 'b' items before it in the stream
    nb = 0
    ordo, ordr = [], []
    for it in seg:
        if it['k'] == 'b':
            nb += 1
        elif it['k'] == 'o':
            ordo.append((it, nb))
        else:
            ordr.append((it, nb))
    bs = [it for it in seg if it['k'] == 'b']
    # fold the cluster's context (items before/after) is not needed: use shared 'b' items only
    qs = collections.defaultdict(list)
    for it, nbb in ordr:
        qs[clean(it['t'])].append((it, nbb))
    moves = []
    for it, nbo in ordo:
        q = qs.get(clean(it['t']))
        if not q:
            continue
        r, nbr = q.pop(0)
        lo, hi = min(nbo, nbr), max(nbo, nbr)
        crossed = bs[lo:hi]
        moves.append({'insn': it['t'], 'kind': kind_of(it['t']), 'ours_later': nbr > nbo, 'crossed': hi - lo,
                      'call_between': any(parse_ins(c['t'])[0] == 'call' for c in crossed),
                      'orig_addr': it['oa'], 'our_addr': r['ra']})
    return moves


def classify_cluster(cl):
    """-> dict(category, detail, rules[], ...)"""
    O = [clean(x['t']) for x in cl['O']]
    R = [clean(x['t']) for x in cl['R']]
    nO, nR = len(O), len(R)
    info = {'nO': nO, 'nR': nR}
    tags = []
    # whole-block insertion / deletion
    flat_o = [x['t'] for x in cl['O']]
    flat_r = [x['t'] for x in cl['R']]
    vptr = any('vftable' in t for t in flat_o + flat_r)

    # ---- level search (multiset equal at normalisation level)
    fo, fr = list(O), list(R)
    level = None
    for name, fn in LEVELS:
        fo = [fn(x) for x in fo]
        fr = [fn(x) for x in fr]
        if nO and nR and collections.Counter(fo) == collections.Counter(fr):
            level = name
            break
    if level is not None:
        # did order change?
        # (compare the order of the normalised sequences)
        ordered_same = fo == fr
        if level == 'reorder':
            mv = moved_info(cl)
            info['moves'] = mv
            kinds = collections.Counter(m['kind'] for m in mv) if mv else collections.Counter()
            moved_texts = [m['insn'] for m in mv]
            if any('vftable' in t for t in moved_texts) or vptr:
                cat = 'vptr-order'
            elif mv and all(m['kind'] in ('load', 'store', 'regmove') and ('[' in m['insn']) for m in mv) and len(mv) >= 2 \
                    and kinds.get('load') and kinds.get('store'):
                cat = 'structcopy-order'
            else:
                cat = 'reorder'
            info['moved_kinds'] = dict(kinds)
            rules = list(CATEGORY_RULES[cat])
            if any(m['kind'] in ('zero', 'const', 'store') for m in mv):
                rules = ['R1'] + [r for r in rules if r != 'R1']
            if any(m['insn'].startswith(('mov ecx', 'push', 'lea')) and m['call_between'] for m in mv):
                rules = ['R10'] + [r for r in rules if r != 'R10']
            if any(m['insn'].startswith('lea') for m in mv):
                rules = ['R11', 'R3'] + [r for r in rules if r not in ('R11', 'R3')]
            if any(m['kind'] == 'fp' for m in mv):
                rules += ['R5c', 'R14']
            info['detail'] = 'moved: ' + '; '.join(
                '%s (ours %s by %d insn%s)' % (m['insn'], 'later' if m['ours_later'] else 'earlier', m['crossed'],
                                               ', call between' if m['call_between'] else '') for m in mv[:4])
            return dict(info, category=cat, rules=_uniq(rules))
        pairs = pair_by_key(cl['O'], cl['R'], dict(LEVELS)[level] if level != 'fpcommute' else n_fp) \
            if False else None
        if level == 'regswap':
            pairs = pair_by_key(cl['O'], cl['R'], n_reg)
            mp, cons = reg_mapping(pairs)
            info['regmap'] = mp
            info['regmap_consistent'] = cons
            info['reordered'] = not ordered_same
            info['detail'] = 'registers orig->ours: ' + ', '.join('%s->%s' % kv for kv in sorted(mp.items())) + \
                             ('' if cons else ' (INCONSISTENT)') + ('; also reordered' if not ordered_same else '')
            return regswap_split(info, mp, cons, pairs)
        if level == 'stackslot':
            info['detail'] = '[esp+N] offsets differ (' + n_stack(O[0]) + ')'
            return dict(info, category='stackslot', rules=_uniq(CATEGORY_RULES['stackslot']))
        if level == 'addrorder':
            info['detail'] = 'address operand term order / lea operand order differs'
            return dict(info, category='addrorder', rules=_uniq(CATEGORY_RULES['addrorder']))
        if level == 'fpcommute':
            info['detail'] = 'x87 operand roles swapped (fld A; fmul B vs fld B; fmul A)'
            pr = pair_by_key(cl['O'], cl['R'], n_fp)
            names = set()
            for o, r in pr:
                d = operand_diffs(o['t'], r['t'])
                if d:
                    for e in d:
                        if e[0] in ('litconst', 'sym'):
                            names.add(str(e[1]) + ' / ' + str(e[2]))
            # which side is the literal / constant?
            allt = ' '.join(flat_o + flat_r)
            rules = list(CATEGORY_RULES['fpcommute'])
            if '(FLOAT)' in allt:
                rules = ['R5b'] + [r for r in rules if r != 'R5b']
                info['detail'] += ' ; literal operand present ((FLOAT)): orig loads constant ' + \
                    ('first' if any('fld dword ptr [' in t and '(FLOAT)' in t for t in flat_o) else 'second')
            return dict(info, category='fpcommute', rules=_uniq(rules))
        if level == 'branch-cond':
            info['detail'] = 'compare operand order / branch condition differs: orig [%s] ours [%s]' % (
                '; '.join(x for x in O if x.startswith(('cmp', 'test', 'j')))[:90], '; '.join(x for x in R if x.startswith(('cmp', 'test', 'j')))[:90])
            return dict(info, category='branch-cond', rules=_uniq(CATEGORY_RULES['branch-cond']))
        if level == 'symbol':
            return _symbol_cluster(cl, info)
    # ---- register allocation incl. extra/missing reg-reg copies
    rr = lambda t: re.match(r'^mov (e?[abcd]x|e?[sd]i|e?bp), (e?[abcd]x|e?[sd]i|e?bp)$', t)
    O2 = [x for x in O if not rr(x)]
    R2 = [x for x in R if not rr(x)]
    if (len(O2) != nO or len(R2) != nR) and O2 and R2:
        f1, f2 = O2, R2
        for _n, fn in LEVELS[:-1]:
            f1 = [fn(x) for x in f1]
            f2 = [fn(x) for x in f2]
            if collections.Counter(f1) == collections.Counter(f2):
                info['detail'] = 'register allocation differs incl. extra/missing reg-reg copy (orig %d, ours %d `mov r,r`); level %s' % (
                    nO - len(O2), nR - len(R2), _n)
                info['detail'] += '; copy coalescing / parameter copy (R25)'
                return dict(info, category='regswap-copy', rules=_uniq(CATEGORY_RULES['regswap-copy']))
    # ---- reg3: load-op split / reload (`mov r,[m]; op x,r` on one side, `op x,[m]` on the other)
    lo, lr = _loadop_fold(O), _loadop_fold(R)
    if (lo != O or lr != R) and nO and nR:
        f1, f2 = lo, lr
        for _n, fn in LEVELS:
            f1 = [fn(x) for x in f1]
            f2 = [fn(x) for x in f2]
            if collections.Counter(f1) == collections.Counter(f2):
                info['detail'] = 'load-op split / memory operand vs register (orig %d, ours %d split loads); level %s (R24)' % (
                    nO - len(lo), nR - len(lr), _n)
                return dict(info, category='regswap-reload', rules=_uniq(CATEGORY_RULES['regswap-reload']))
    # ---- compare bound form (cmp x, 9; jl  vs  cmp x, 8; jle)
    def n_cmp2(t):
        t = n_cmp(t)
        return re.sub(r'(?<![\w+*])-?(0x[0-9a-f]+|\d+)', 'N', t) if t.startswith(('cmp', 'test')) else t
    if nO and nR and collections.Counter(map(n_cmp2, O)) == collections.Counter(map(n_cmp2, R)) and             any(x.startswith(('cmp', 'test')) for x in O):
        info['detail'] = 'compare bound / form differs: orig [%s] ours [%s]' % (
            '; '.join(x for x in O if x.startswith(('cmp', 'test', 'j')))[:90], '; '.join(x for x in R if x.startswith(('cmp', 'test', 'j')))[:90])
        return dict(info, category='branch-cond', rules=_uniq(CATEGORY_RULES['branch-cond']))
    # ---- non-multiset-equal: operand-only (equal length, equal mnemonics, position-wise)
    if nO == nR and nO:
        mn_o = [parse_ins(x)[0] for x in O]
        mn_r = [parse_ins(x)[0] for x in R]
        if mn_o == mn_r:
            return _symbol_cluster(cl, info)
    return _structural_cluster(cl, info, O, R, flat_o, flat_r, vptr)


SCRATCH = {'eax', 'ecx', 'edx', 'al', 'cl', 'dl', 'ah', 'ch', 'dh', 'ax', 'cx', 'dx'}
_FULL = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx', 'dl': 'edx', 'dh': 'edx', 'dx': 'edx'}


def regswap_split(info, mp, cons, pairs):
    """reg3: name the allocator decision behind a register difference.
    operand - every paired instruction has the same operands in another order (commutative op / compare side)
    callee  - a callee-saved register is involved: global colouring (priority / tie; tools/regwhy.py)
    scratch - only eax/ecx/edx: the LOCAL pass. A 3-cycle (eax->ecx->edx->eax or reverse) is the round-robin cursor
              offset by one pick (one scratch temp more/fewer EARLIER in the function, R21); a 2-swap with ecx is
              usually a precoloured-register conflict (ecx `this` / cl shift count) one side has (R22)."""
    ops = []
    for o, r in pairs or []:
        mo, oo = parse_ins(clean(o['t']))
        mr, orr = parse_ins(clean(r['t']))
        ops.append(mo == mr and oo != orr and sorted(oo) == sorted(orr))
    if ops and all(ops):
        info['detail'] += ' [operand order: same operands, other side (R23)]'
        return dict(info, category='regswap-operand', rules=_uniq(CATEGORY_RULES['regswap-operand']))
    regs = set(mp) | set(mp.values())
    if not mp:
        info['detail'] += ' [no integer register pairs (x87 stack / other)]'
        return dict(info, category='regswap', rules=_uniq(CATEGORY_RULES['regswap']))
    width = lambda r: 32 if r.startswith('e') else (16 if r.endswith('x') or r in ('si', 'di', 'bp', 'sp') else 8)
    if any(width(a) != width(b) for a, b in mp.items()):
        info['detail'] += ' [operand WIDTH differs (e.g. edx vs dx): type of the value (short/char vs int), K11]'
        return dict(info, category='type-cast', rules=_uniq(CATEGORY_RULES['type-cast']))
    if 'esp' in regs:
        info['detail'] += ' [register vs stack slot: spill / reload (R24)]'
        return dict(info, category='regswap-reload', rules=_uniq(CATEGORY_RULES['regswap-reload']))
    if not cons and len(set(mp.values())) < len(mp):
        info['detail'] += ' [several original registers -> one of ours: base-pointer reload vs this+offset addressing (R24/R10)]'
        return dict(info, category='regswap-reload', rules=_uniq(CATEGORY_RULES['regswap-reload']))
    if regs - SCRATCH:
        return dict(info, category='regswap-callee', rules=_uniq(CATEGORY_RULES['regswap-callee']))
    full = {}
    for a, b in mp.items():
        full.setdefault(_FULL.get(a, a), _FULL.get(b, b))
    fwd = {'eax': 'ecx', 'ecx': 'edx', 'edx': 'eax'}
    back = {v: k for k, v in fwd.items()}
    if len(full) >= 2 and all(a in fwd for a in full) and (all(fwd[a] == b for a, b in full.items())
                                                         or all(back[a] == b for a, b in full.items())):
        ahead = all(fwd[a] == b for a, b in full.items())
        info['detail'] += (' [scratch ROTATION: ours is one round-robin pick %s the original -> %s scratch temp '
                           'earlier in the function, or a precoloured skip the other side lacks (R21)]') % (
            'ahead of' if ahead else 'behind', 'ours has one more' if ahead else 'ours has one fewer')
    elif len(full) == 2 and 'ecx' in full and full.get(full['ecx']) == 'ecx':
        info['detail'] += ' [scratch 2-swap with ecx: precoloured ecx (this / shift / rep) conflict - object-before-args (R22)]'
    else:
        info['detail'] += ' [scratch register choice (local pass, R21/R22)]'
    return dict(info, category='regswap-scratch', rules=_uniq(CATEGORY_RULES['regswap-scratch']))


def _loadop_fold(seq):
    """fold `mov r, [m]` + a later single use `op x, r` into `op x, [m]` (the post-pass load-op split, R24)."""
    out = list(seq)
    i = 0
    while i < len(out):
        m = re.match(r'^mov (e[abcd]x), (dword ptr \[[^\]]+\])$', out[i])
        if m:
            r, mem = m.group(1), m.group(2)
            for j in range(i + 1, min(i + 6, len(out))):
                mm = re.match(r'^(add|sub|and|or|xor|cmp|adc|sbb) (e\w\w), %s$' % r, out[j])
                if mm and mm.group(2) != r:
                    out[j] = '%s %s, %s' % (mm.group(1), mm.group(2), mem)
                    del out[i]
                    i -= 1
                    break
                if re.search(r'\b%s\b' % r, out[j]):
                    break
        i += 1
    return out


def _uniq(l):
    seen, out = set(), []
    for x in l:
        if x not in seen:
            seen.add(x)
            out.append(x)
    return out


def _symbol_cluster(cl, info):
    """operand-only differences (same mnemonics, in order or after normalisation)"""
    O, R = cl['O'], cl['R']
    pairs = list(zip(O, R)) if [parse_ins(clean(x['t']))[0] for x in O] == [parse_ins(clean(x['t']))[0] for x in R] \
        else pair_by_key(O, R, n_sym)
    kinds = collections.Counter()
    ex = []
    disps = []
    notfix = ''
    for o, r in pairs:
        d = operand_diffs(o['t'], r['t'])
        if d is None:
            kinds['operand-kind'] += 1
            continue
        for e in d:
            kinds[e[0]] += 1
            if e[0] == 'disp':
                disps.append((e[1], e[2], tuple(e[3])))
            if e[0] in ('sym', 'litconst'):
                nf = sym_fixability(str(e[1]), str(e[2]))
                if nf:
                    notfix = nf
                if len(ex) < 3:
                    ex.append('%s -> %s' % (e[1], e[2]) if e[0] == 'sym' else 'orig %s vs ours %s' % (e[3], e[4]))
            if e[0] == 'imm' and len(ex) < 3:
                ex.append('imm %s -> %s' % (hex(e[1]), hex(e[2])))
    info['opkinds'] = dict(kinds)
    info['disps'] = disps
    # priority
    if not kinds:
        info['detail'] = 'no operand differences found'
        return dict(info, category='shape', rules=_uniq(CATEGORY_RULES['shape']))
    if kinds.get('sym') or kinds.get('litconst'):
        if kinds.get('litconst') and not kinds.get('sym'):
            info['detail'] = 'literal vs named constant: ' + '; '.join(ex)
            return dict(info, category='litconst', rules=_uniq(CATEGORY_RULES['litconst']), notfixable=bool(notfix))
        info['detail'] = 'symbol/operand naming: ' + '; '.join(ex)
        if notfix:
            info['detail'] += ' [' + notfix + ']'
            info['notfixable'] = True
        return dict(info, category='symbol', rules=_uniq(CATEGORY_RULES['symbol'] if notfix else ['S1', 'R16']))
    if kinds.get('imm'):
        info['detail'] = 'immediate constant differs: ' + '; '.join(ex)
        cmpish = any(x['t'].startswith(('cmp', 'sub')) for x in O + R) or             any(re.match(r'^jmp dword ptr \[\w+\*4', x['t']) for x in cl['after'] + cl['before'])
        if cmpish:
            info['detail'] += '  (bound/case-range off by N: compare form `<9` vs `<=8`, or switch case range)'
            return dict(info, category='branch-cond', rules=['C1', 'K2', 'S2'])
        return dict(info, category='const-value', rules=_uniq(CATEGORY_RULES['const-value']))
    if kinds.get('disp'):
        deltas = collections.Counter(b - a for a, b, _ in disps)
        d, n = deltas.most_common(1)[0]
        info['disp_delta'] = d
        if n == len(disps) and len(disps) >= 2:
            info['detail'] = 'constant displacement bias %+d on %d field accesses (struct re-base / member layout)' % (d, n)
            return dict(info, category='rebias', rules=_uniq(CATEGORY_RULES['rebias']))
        info['detail'] = 'field displacement differs: ' + ', '.join('%#x->%#x' % (a, b) for a, b, _ in disps[:4])
        return dict(info, category='rebias', rules=_uniq(CATEGORY_RULES['rebias']))
    if kinds.get('stack') and not kinds.get('reg'):
        info['detail'] = '[esp+N] stack slot offsets differ'
        return dict(info, category='stackslot', rules=_uniq(CATEGORY_RULES['stackslot']))
    if kinds.get('reg'):
        pr = pairs
        mp, cons = reg_mapping(pr)
        info['regmap'] = mp
        info['regmap_consistent'] = cons
        info['detail'] = 'registers orig->ours: ' + ', '.join('%s->%s' % kv for kv in sorted(mp.items())) + \
                         ('' if cons else ' (INCONSISTENT)')
        return regswap_split(info, mp, cons, pr)
    if kinds.get('addrorder') or kinds.get('scale'):
        info['detail'] = 'address operand order differs'
        return dict(info, category='addrorder', rules=_uniq(CATEGORY_RULES['addrorder']))
    if kinds.get('size'):
        info['detail'] = 'operand width differs (float vs double literal/operand, dword vs qword)'
        return dict(info, category='literal-type', rules=_uniq(CATEGORY_RULES['literal-type']))
    info['detail'] = 'operand kinds differ: ' + str(dict(kinds))
    return dict(info, category='shape', rules=_uniq(CATEGORY_RULES['shape']))


def _structural_cluster(cl, info, O, R, flat_o, flat_r, vptr):
    nO, nR = len(O), len(R)
    co, cr = calls_of(cl['O']), calls_of(cl['R'])
    cmo, cmr = collections.Counter(co), collections.Counter(cr)
    miss = list((cmo - cmr).elements())  # in orig only
    extra = list((cmr - cmo).elements())  # in ours only
    mn = lambda L: collections.Counter(parse_ins(x)[0] for x in L)
    mo, mr = mn(O), mn(R)
    feats = {}  # category -> detail

    # int moves vs fld/fstp pairs
    fpc = lambda L: sum(1 for t in L if re.match(r'^(fld|fstp) dword ptr', t))
    imv = lambda L: sum(1 for t in L if re.match(r'^mov (dword ptr )?\[.*\], e\w\w$', t) or re.match(r'^mov e\w\w, dword ptr \[', t))
    if (fpc(R) >= 2 and fpc(O) == 0 and imv(O) >= 2 and not miss and not extra) or (fpc(O) >= 2 and fpc(R) == 0 and imv(R) >= 2 and not miss and not extra):
        info['detail'] = 'copy through %s in the original, through %s in ours (member type int vs float / struct assignment)' % (
            'integer regs' if fpc(R) else 'FPU', 'FPU' if fpc(R) else 'integer regs')
        return dict(info, category='int-fp-copy', rules=_uniq(CATEGORY_RULES['int-fp-copy']))
    ext = lambda L: sum(1 for t in L if t.startswith(('movsx', 'movzx')))
    if ext(O) != ext(R) and abs(nO - nR) <= 2 and not miss and not extra:
        info['detail'] = 'sign/zero extension differs (orig %d movsx/movzx, ours %d): type or cast signedness' % (ext(O), ext(R))
        return dict(info, category='type-cast', rules=_uniq(CATEGORY_RULES['type-cast']))
    la = lambda L: sum(1 for t in L if t.startswith('lea '))
    ad = lambda L: sum(1 for t in L if re.match(r'^(add|inc) ', t))
    if abs(nO - nR) <= 1 and ((la(O) > la(R) and ad(R) > ad(O)) or (la(R) > la(O) and ad(O) > ad(R))) and not miss and not extra             and (nO + nR) <= 24:
        info['detail'] = 'address generation differs: %s uses lea where %s uses add (loop/pointer form, R3/R11)' % (
            'orig' if la(O) > la(R) else 'ours', 'ours' if la(O) > la(R) else 'orig')
        return dict(info, category='addrorder', rules=_uniq(CATEGORY_RULES['addrorder'] + ['R11']))
    # all-x87 cluster
    if nO and nR and all(parse_ins(x)[0].startswith('f') for x in O + R) and not miss and not extra:
        info['detail'] = 'x87 sequence differs (operand roles / fsub-fsubr / st(0) reuse): only-orig {%s} only-ours {%s}' % (
            ','.join(sorted((mo - mr).elements())[:6]), ','.join(sorted((mr - mo).elements())[:6]))
        return dict(info, category='fpcommute', rules=_uniq(CATEGORY_RULES['fpcommute']))
    # branch-condition only
    jo = [x for x in O if x.startswith('j')]
    jr = [x for x in R if x.startswith('j')]
    if nO and nR and len(jo) == nO and len(jr) == nR:
        info['detail'] = 'branch condition / polarity differs: orig [%s] ours [%s] (compare operand order, loop exit form, if/else polarity)' % (
            '; '.join(O[:3]), '; '.join(R[:3]))
        return dict(info, category='branch-cond', rules=_uniq(CATEGORY_RULES['branch-cond']))
    # jump table
    jt_o = any(re.search(r'\[\w+\*4 \+', t) and t.startswith('jmp') for t in O)
    jt_r = any(re.search(r'\[\w+\*4 \+', t) and t.startswith('jmp') for t in R)
    if jt_o != jt_r:
        feats['switch'] = 'jump table in %s only (switch vs compare chain)' % ('original' if jt_o else 'ours')
    elif jt_o and jt_r:
        feats['switch'] = 'both use a jump table; table shape/case range differs'
    # ecx set-up only
    ecx_only = all(re.match(r'^(mov ecx|lea ecx|push ecx|mov esi, ecx|mov ecx, esi|mov edi, ecx|mov ebp, ecx)', t) for t in O + R) \
        and not miss and not extra
    if ecx_only and (nO or nR) and abs(nO - nR) <= 1:
        feats['calling-conv'] = 'this-pointer (ecx) set-up differs: orig [%s] ours [%s]' % ('; '.join(O[:3]), '; '.join(R[:3]))
    if miss or extra:
        parts = []
        if extra:
            parts.append('ours calls %s (orig has it inlined or not at all)' % ', '.join(sorted({callee_name(c) for c in extra})[:3]))
        if miss:
            parts.append('orig calls %s (ours inlines it or lacks it)' % ', '.join(sorted({callee_name(c) for c in miss})[:3]))
        info['callees_extra'] = sorted({callee_name(c) for c in extra})
        info['callees_missing'] = sorted({callee_name(c) for c in miss})
        if len(extra) == len(miss) and nO == nR and len(extra) >= 1 and nO <= 2 * len(extra) + 2:
            feats['call-diff'] = 'different callee at the same site: orig %s, ours %s [folded duplicate? NOT FIXABLE if linker-folded, sym1]' % (
                ', '.join(sorted({callee_name(c) for c in miss})), ', '.join(sorted({callee_name(c) for c in extra})))
            info['notfixable_maybe'] = True
        else:
            feats['call-diff'] = '; '.join(parts)
    # null check
    nc = lambda L: ('sbb' in mn(L)) or any(re.match(r'^test (\w+), \1$', t) for t in L)
    if nc(O) != nc(R) and 'sbb' in (mo + mr):
        feats['nullcheck'] = 'null check / neg-sbb cast sequence on %s side only (base-class cast form)' % ('orig' if nc(O) else 'our')
    elif nc(O) != nc(R) and (mo.get('je', 0) + mo.get('jne', 0) != mr.get('je', 0) + mr.get('jne', 0)):
        feats['nullcheck'] = 'extra/missing test+branch (null check) on %s' % ('orig' if nO > nR else 'ours')
    # frame / epilogue
    frm = lambda t: re.match(r'^(sub|add) esp, ', t) or re.match(r'^(push|pop) e(bx|si|di|bp)$', t) or re.match(r'^ret\b', t) \
        or re.match(r'^mov ebp, esp$', t)
    fr_o = [t for t in O if frm(t)]
    fr_r = [t for t in R if frm(t)]
    if (fr_o or fr_r) and (len(fr_o) + len(fr_r)) >= max(1, (nO + nR) - 1) and abs(nO - nR) <= 4:
        feats['frame'] = 'prologue/epilogue differs: orig [%s] ours [%s] (frame size, saved-register set, shared epilogue)' % (
            '; '.join(fr_o[:3]), '; '.join(fr_r[:3]))
    elif (nO + nR) > 12 and collections.Counter(fr_o) != collections.Counter(fr_r):
        info['frame_delta'] = 'orig [%s] ours [%s]' % ('; '.join(fr_o[:4]), '; '.join(fr_r[:4]))
    # loop skeleton
    back = lambda items: sum(1 for x in items if re.match(r'^j\w+ -', x['t']) or re.match(r'^loop', x['t']))
    ctx_back = sum(1 for x in cl['seg'] if x['k'] == 'b' and re.match(r'^j\w+ -', x['t']))
    ptrwalk = lambda L: sum(1 for t in L if re.match(r'^(add \w+, (4|8|0x[0-9a-f]+)|lea \w+, \[\w+ \+ (0x)?[0-9a-f]+\])$', t))
    incr = lambda L: sum(1 for t in L if re.match(r'^(inc|dec) ', t))
    if back(cl['O']) + back(cl['R']) + ctx_back > 0 and (mo - mr or mr - mo) and (nO + nR) >= 6:
        what = []
        if ptrwalk(O) != ptrwalk(R):
            what.append('pointer-walk step (add/lea) on %s' % ('orig' if ptrwalk(O) > ptrwalk(R) else 'ours'))
        if incr(O) != incr(R):
            what.append('inc/dec counter on %s' % ('orig' if incr(O) > incr(R) else 'ours'))
        feats['loop'] = 'loop skeleton differs: ' + ('; '.join(what) if what else 'condition/skeleton instructions differ') + \
                        '; only-orig {%s} only-ours {%s}' % (','.join(sorted((mo - mr).elements())[:6]), ','.join(sorted((mr - mo).elements())[:6]))
    # stack temporaries (vector temporaries / spilled locals)
    est = lambda L: sum(1 for t in L if re.match(r'^mov (dword ptr )?\[esp( \+ \w+)?\], ', t) or re.match(r'^fstp? dword ptr \[esp', t))
    if abs(est(O) - est(R)) >= 3:
        feats['stack-temps'] = '%s has %d more stack-slot stores (esp-relative): %s' % (
            'orig' if est(O) > est(R) else 'ours', abs(est(O) - est(R)),
            'original materialises temporaries/locals that ours folds (vector temporaries, K4)' if est(O) > est(R)
            else 'ours materialises temporaries the original folds away')
    # vptr store on one side only
    vo = [t for t in flat_o if 'vftable' in t]
    vr = [t for t in flat_r if 'vftable' in t]
    if bool(vo) != bool(vr) or (vo and vr and len(vo) != len(vr)):
        feats['vptr-order'] = 'vptr store only in %s (inlined base ctor/dtor, init-list/body split, or class layout)' % ('orig' if len(vo) > len(vr) else 'ours')
    # sub/dec + je chain (switch without table) vs cmp chain
    sw = lambda L: sum(1 for t in L if re.match(r'^(sub \w+, \d+|dec \w+)$', t)) >= 1 and sum(1 for t in L if re.match(r'^j(e|ne)', t)) >= 2
    cc = lambda L: sum(1 for t in L if t.startswith('cmp')) >= 2 and sum(1 for t in L if re.match(r'^j(e|ne)', t)) >= 2
    if 'switch' not in feats and ((sw(O) and cc(R)) or (sw(R) and cc(O))):
        feats['switch'] = 'switch (sub/dec+je chain) on %s vs compare chain on %s: write `switch` with the original case labels' % (
            'orig' if sw(O) else 'ours', 'ours' if sw(O) else 'orig')
    # unrolled stores vs loop
    rep = lambda L: max(collections.Counter(re.sub(r'\[[^\]]*\]', '[M]', t) for t in L if re.match(r'^mov ((dword|byte|word) ptr )?\[', t)).values(), default=0)
    if 'loop' not in feats and ((rep(O) >= 3 and rep(R) < 3) or (rep(R) >= 3 and rep(O) < 3)):
        feats['loop'] = 'repeated identical stores on %s only (unrolled stores vs `for` loop, R12)' % ('orig' if rep(O) >= 3 else 'ours')
    # branch polarity
    jc = lambda L: collections.Counter(t.split()[0] for t in L if t.startswith('j') and not t.startswith('jmp'))
    if jc(O) != jc(R):
        feats['branch-cond'] = 'branch polarity / condition differs: orig %s ours %s' % (dict(jc(O)), dict(jc(R)))
    # x87 share
    fps = sum(1 for t in O + R if parse_ins(t)[0].startswith('f'))
    if 4 <= (nO + nR) <= 40 and fps * 2 >= (nO + nR):
        feats['fpcommute'] = 'x87-dominated difference (%d of %d instructions)' % (fps, nO + nR)
    # signed/unsigned
    sg = lambda L: collections.Counter(parse_ins(t)[0] for t in L if parse_ins(t)[0] in ('sar', 'shr', 'movsx', 'movzx', 'idiv', 'div', 'imul', 'mul', 'cdq', 'jl', 'jg', 'jle', 'jge', 'jb', 'ja', 'jbe', 'jae'))
    if (sg(O) != sg(R)) and abs(nO - nR) <= 2 and any(k in (sg(O) + sg(R)) for k in ('sar', 'shr', 'movsx', 'movzx', 'idiv', 'div', 'cdq')):
        feats['type-cast'] = 'signedness/width ops differ: orig %s ours %s (signed vs unsigned, char vs unsigned char)' % (dict(sg(O)), dict(sg(R)))
    # load-only difference (named temp caching a member / global load)
    ld = lambda L: [t for t in L if re.match(r'^mov e\w\w, (dword ptr )?\[', t)]
    if 1 <= abs(nO - nR) <= 2 and not miss and not extra and abs(len(ld(O)) - len(ld(R))) == abs(nO - nR):
        feats['temp'] = '%s has %d extra member/global load(s): named temp (cache the value in a local) or reload form' % (
            'orig' if len(ld(O)) > len(ld(R)) else 'ours', abs(len(ld(O)) - len(ld(R))))
    # block extra / missing
    if nO == 0 and nR >= 1:
        feats['block-extra'] = 'ours has %d extra instruction(s): %s' % (nR, '; '.join(R[:3]))
        info['block'] = R
    elif nR == 0 and nO >= 1:
        feats['block-missing'] = 'ours is missing %d instruction(s): %s' % (nO, '; '.join(O[:3]))
        info['block'] = O
    elif nR >= nO + 4:
        feats['block-extra'] = 'ours longer by %d instructions (possible extra code / unfolded temporaries)' % (nR - nO)
    elif nO >= nR + 4:
        feats['block-missing'] = 'ours shorter by %d instructions (possible missing code / folded temporaries)' % (nO - nR)
    if not feats:
        info['detail'] = 'different instructions: only-orig {%s} only-ours {%s}' % (
            ','.join(sorted((mo - mr).elements())[:8]), ','.join(sorted((mr - mo).elements())[:8]))
        return dict(info, category='shape', rules=_uniq(CATEGORY_RULES['shape']))
    order = ['vptr-order', 'switch', 'call-diff', 'nullcheck', 'loop', 'type-cast', 'fpcommute', 'branch-cond', 'calling-conv', 'stack-temps', 'temp', 'frame', 'block-missing', 'block-extra']
    primary = [k for k in order if k in feats][0]
    info['also'] = [k for k in order if k in feats and k != primary]
    info['detail'] = feats[primary] + ('  [also: %s]' % ', '.join(info['also']) if info['also'] else '')
    rules = []
    for k in [primary] + info['also']:
        rules += CATEGORY_RULES[k]
    return dict(info, category=primary, rules=_uniq(rules)[:6])



# ------------------------------------------------------------------------------------------------ function analysis
def src_lines_for(cl, lines):
    """list of (file, line) our-side lines for a cluster (R items; else lines around the insertion point)"""
    got = []
    for it in cl['R']:
        got.append((lines.lookup(it['ra']) if it['ra'] else None) or it['ann'])
    if not cl['R']:
        for it in cl['before'][-1:] + cl['after'][:1]:
            if it['ra'] is not None:
                got.append(lines.lookup(it['ra']))
    out = sorted({g for g in got if g})
    # also lines of the matched neighbours when R is empty
    return out


def analyze_entry(e, lines, src=None):
    hunks = build_hunks(e['diff'])
    clusters = []
    for h in hunks:
        for cl in split_regions(h):
            c = classify_cluster(cl)
            c['lines'] = src_lines_for(cl, lines)
            c['o_addr'] = [cl['O'][0]['oa'], cl['O'][-1]['oa']] if cl['O'] else None
            c['r_addr'] = [cl['R'][0]['ra'], cl['R'][-1]['ra']] if cl['R'] else None
            c['n_regions'] = len(cl['regions'])
            c['orig'] = [x['t'] for x in cl['O']][:40]
            c['ours'] = [x['t'] for x in cl['R']][:40]
            c['ctx_before'] = [x['t'] for x in cl['before']]
            c['ctx_after'] = [x['t'] for x in cl['after']]
            c['ndiff'] = max(len(cl['O']), len(cl['R']))
            clusters.append(c)
    # function-level: constant displacement bias across clusters?
    alld = []
    for c in clusters:
        alld += [(a, b) for a, b, _ in c.get('disps', [])]
    func_notes = []
    if len(alld) >= 3:
        deltas = collections.Counter(b - a for a, b in alld)
        d, n = deltas.most_common(1)[0]
        if n >= 0.8 * len(alld):
            func_notes.append('constant displacement bias %+d on %d/%d differing field accesses' % (d, n, len(alld)))
            for c in clusters:
                if c['category'] == 'regswap' and False:
                    pass
    # frame size
    frame = None
    for h in hunks:
        for it in h:
            if it['k'] in ('o', 'r') and re.match(r'^sub esp, ', it['t']):
                frame = frame or {}
                frame['orig' if it['k'] == 'o' else 'ours'] = it['t']
    if frame:
        func_notes.append('frame: ' + ', '.join('%s %s' % kv for kv in frame.items()))
    # dominant
    w = collections.Counter()
    for c in clusters:
        w[c['category']] += max(1, c['ndiff'])
    if not w:
        dom = 'jump-offset'
    else:
        top = max(w.values())
        cands = [k for k, v in w.items() if v == top]
        dom = sorted(cands, key=lambda k: CATEGORY_PRIO.index(k) if k in CATEGORY_PRIO else 99)[0]
    rules = []
    for c in clusters:
        rules += c['rules']
    ndiff = sum(c['ndiff'] for c in clusters)
    nO = sum(c['nO'] for c in clusters)
    nR = sum(c['nR'] for c in clusters)
    nreg = sum(c['n_regions'] for c in clusters)
    ext = lines.func_extent(int(e['recomp'], 16)) if e.get('recomp') else None
    unit = ext[2] if ext else '?'
    size = (ext[1] - ext[0]) if ext else 0
    notfix = [c for c in clusters if c.get('notfixable') or c['category'] == 'symbol' and 'NOT FIXABLE' in c.get('detail', '')]
    all_notfix = bool(clusters) and all(c.get('notfixable') or c['category'] == 'symbol' and 'NOT FIXABLE' in c.get('detail', '')
                                        for c in clusters)
    return {'address': e['address'], 'name': e['name'], 'unit': unit, 'size': size, 'score': float(e.get('matching', 0)),
            'recomp': e.get('recomp'), 'ndiff': ndiff, 'nO': nO, 'nR': nR, 'regions': nreg, 'clusters': clusters,
            'dominant': dom, 'categories': _uniq(sorted(w, key=lambda k: -w[k]) + [a for c in clusters for a in c.get('also', [])]), 'rules': _uniq(rules)[:8],
            'notes': func_notes, 'not_fixable': all_notfix, 'effective': bool(e.get('effective'))}


# ------------------------------------------------------------------------------------------------ rendering
def fmt_lines(lines_list, src, limit=8):
    out = []
    for f, ln in lines_list[:limit]:
        out.append('    %s:%d: %s' % (f, ln, src.text(f, ln) if src else ''))
    if len(lines_list) > limit:
        out.append('    ... %d more lines' % (len(lines_list) - limit))
    return out


def render(res, src):
    L = []
    L.append('%s %s  score %.1f%%  unit %s  size %d bytes' % (res['address'], res['name'], res['score'] * 100, res['unit'], res['size']))
    L.append('  differing instructions %d (orig-only %d, ours-only %d) in %d region(s), %d cluster(s); dominant: %s%s' % (
        res['ndiff'], res['nO'], res['nR'], res['regions'], len(res['clusters']), res['dominant'],
        '  [NOT FIXABLE from source]' if res['not_fixable'] else ''))
    L.append('  categories: ' + ', '.join(res['categories']) + '   candidate rules: ' + ', '.join(res['rules']))
    for n in res['notes']:
        L.append('  note: ' + n)
    for i, c in enumerate(res['clusters'], 1):
        L.append('  [%d] %s: %s' % (i, c['category'], c.get('detail', '')))
        L.append('      orig %s (%d insn)   ours %s (%d insn)   rules %s' % (
            '%#x-%#x' % tuple(c['o_addr']) if c['o_addr'] else '-', c['nO'],
            '%#x-%#x' % tuple(c['r_addr']) if c['r_addr'] else '-', c['nR'], ','.join(c['rules'])))
        if c['lines']:
            L.append('      source lines (ours):')
            L += ['  ' + x for x in fmt_lines(c['lines'], src)]
        for t in c['orig'][:6]:
            L.append('        - ' + t)
        if len(c['orig']) > 6:
            L.append('        - ... (%d)' % len(c['orig']))
        for t in c['ours'][:6]:
            L.append('        + ' + t)
        if len(c['ours']) > 6:
            L.append('        + ... (%d)' % len(c['ours']))
    return '\n'.join(L)


# ------------------------------------------------------------------------------------------------ driver
def default_build():
    b = os.environ.get('LR2_BUILD', 'build')
    p = os.path.join(ROOT, b)
    return p


def load_entries(json_path):
    d = json.load(open(json_path, encoding='utf-8'))
    return d['data']


def is_game(unit, name):
    u = (unit or '').lower()
    if u in ('?', ''):
        return True
    return not any(k in u for k in ('vorbis', 'ogg', 'wx', 'strmbase', 'crt', 'amfilter', 'mdct', 'codebook', 'floor', 'res0',
                                    'bitwise', 'framing', 'ctlutil', 'combase', 'renderer', 'transfrm', 'outputq', 'source',
                                    'schedule', 'transfrm', 'mtype', 'wxdebug', 'wxlist', 'wxutil', 'amextra', 'psfactory',
                                    'mmreg', 'envelope', 'smallft', 'lpc', 'lsp', 'mapping0', 'psy', 'registry', 'sharedbk',
                                    'synthesis', 'vorbisfile', 'window', 'block', 'info', 'analysis', 'bitrate', 'lookup',
                                    'sharedmem', 'floor0', 'floor1', 'res1', 'res2'))


def tokens_of_lines(lines_list, src):
    toks = set()
    for f, ln in lines_list:
        t = src.text(f, ln)
        for m in re.finditer(r'\b([A-Za-z_]\w+)\s*\(', t):
            n = m.group(1)
            if n in ('if', 'for', 'while', 'switch', 'return', 'sizeof', 'float', 'int', 'unsigned', 'char'):
                continue
            toks.add('call:' + n)
        for m in re.finditer(r'\b(g_\w+|k_\w+|c_\w+)\b', t):
            toks.add('glob:' + m.group(1))
        for m in re.finditer(r'\b([sc][A-Z]\w+)\b', t):
            toks.add('type:' + m.group(1))
        for m in re.finditer(r'\b([A-Z][A-Z0-9_]{3,})\b', t):
            toks.add('macro:' + m.group(1))
    return toks


def asm_features(res):
    feats = set()
    for c in res['clusters']:
        for n in c.get('callees_extra', []):
            if not n.startswith('dword ptr'):
                feats.add('callee-ours:' + n)
        for n in c.get('callees_missing', []):
            if not n.startswith('dword ptr'):
                feats.add('callee-orig:' + n)
        for t in c['orig'] + c['ours']:
            for m in re.finditer(r'\b(g_\w+|k_\w+|c_\w+)\b', t):
                feats.add('sym:' + m.group(1))
            for m in re.finditer(r'\[(0\.0|1\.0|0\.5|2\.0|3\.0|255\.0|100\.0|\d+\.\d+) \(FLOAT\)\]', t):
                feats.add('floatlit:' + m.group(1))
    return feats


def run_all(entries, lines, src, jobs_note=''):
    t0 = time.time()
    cache_path = os.path.join(OUTDIR, 'cache.pkl')
    cache = {}
    try:
        with open(cache_path, 'rb') as fh:
            v, cache = pickle.load(fh)
        if v != VERSION:
            cache = {}
    except Exception:
        cache = {}
    results, hits = [], 0
    for e in entries:
        if e.get('type') != 1 or not e.get('diff') or e.get('stub') or e.get('library'):
            continue
        if float(e.get('matching', 0)) >= 1.0:
            continue
        key = hashlib.sha1((VERSION + json.dumps(e['diff'], separators=(',', ':'))).encode()).hexdigest()
        r = cache.get(key)
        if r is None:
            r = analyze_entry(e, lines)
            r['lines_txt'] = None
            cache[key] = r
        else:
            hits += 1
        # recompute source text per run (sources can change without a diff change)
        results.append(dict(r))
    os.makedirs(OUTDIR, exist_ok=True)
    with open(cache_path, 'wb') as fh:
        pickle.dump((VERSION, cache), fh)
    return results, hits, time.time() - t0


def band(s):
    if s >= 0.9:
        return '90-99.9'
    if s >= 0.8:
        return '80-90'
    if s >= 0.6:
        return '60-80'
    if s >= 0.3:
        return '30-60'
    return '0-30'


def write_outputs(results, src, info):
    os.makedirs(OUTDIR, exist_ok=True)
    eff_n = sum(1 for r in results if r['effective'])
    game = [r for r in results if is_game(r['unit'], r['name']) and not r['effective']]
    game_all = [r for r in results if is_game(r['unit'], r['name'])]
    hdr = ['address', 'name', 'unit', 'size', 'score', 'ndiff', 'regions', 'dominant', 'categories', 'rules', 'not_fixable',
           'effective', 'lines', 'detail']
    with open(os.path.join(OUTDIR, 'functions.tsv'), 'w', encoding='utf-8') as fh:
        fh.write('\t'.join(hdr) + '\n')
        for r in sorted(game_all, key=lambda r: int(r['address'], 16)):
            spans = collections.defaultdict(list)
            for c in r['clusters']:
                for f, ln in c['lines']:
                    spans[f].append(ln)
            lr = ';'.join('%s:%d-%d' % (f, min(v), max(v)) for f, v in spans.items())
            det = ' | '.join(c.get('detail', '')[:100] for c in r['clusters'][:2])
            fh.write('\t'.join([r['address'], r['name'], r['unit'], str(r['size']), '%.4f' % r['score'], str(r['ndiff']),
                                str(r['regions']), r['dominant'], ','.join(r['categories']), ','.join(r['rules']),
                                'NOTFIX' if r['not_fixable'] else '', 'eff' if r['effective'] else '', lr, det]) + '\n')
    # features / shared cause
    groups = collections.defaultdict(list)
    for r in game:
        if r['not_fixable']:
            continue
        toks = set(asm_features(r))
        for c in r['clusters']:
            if c['ndiff'] <= 30:
                toks |= tokens_of_lines(c['lines'], src)
        r['_toks'] = toks
        for t in toks:
            groups[t].append(r)
    uses = collections.Counter()
    for pth in set(src.idx.values()):
        try:
            for w in re.findall(r'[A-Za-z_]\w+', open(pth, encoding='utf-8', errors='replace').read()):
                uses[w] += 1
        except OSError:
            pass
    def n_uses(tok):
        return uses.get(tok.split(':', 1)[1], 0) if tok.split(':', 1)[0] in ('call', 'glob', 'type', 'macro', 'sym') else 0
    total = len(game)
    common = {t for t, v in groups.items() if len(v) > 0.2 * total}
    # categories x tokens
    cat_groups = collections.defaultdict(list)
    for t, v in groups.items():
        if t in common or len(v) < 3:
            continue
        by = collections.defaultdict(list)
        for r in v:
            by[r['dominant']].append(r)
        for cat, rs in by.items():
            if len(rs) >= 3:
                cat_groups[(t, cat)] = rs
    L = []
    L.append('# Triage summary (generated by tools/triage.py --all)')
    L.append('')
    L.append('Source: %s  (%s)  analysed %d functions below 100%% (%d game functions below 100%%, %d more are reccmp effective matches = done, excluded below) in %.1f s; cache hits %d.' % (
        info['json'], info['stamp'], len(results), total, eff_n, info['secs'], info['hits']))
    L.append('A function counts once, under its dominant category (weighted by differing instructions). "ndiff" = sum over clusters of max(orig-only, ours-only).')
    L.append('')
    bycat = collections.Counter(r['dominant'] for r in game)
    L.append('## Counts by dominant category and band')
    bands = ['90-99.9', '80-90', '60-80', '30-60', '0-30']
    L.append('| category | n | NOT FIXABLE | ' + ' | '.join(bands) + ' | median ndiff |')
    L.append('|---|---|---|' + '---|' * (len(bands) + 1))
    for cat, n in bycat.most_common():
        rs = [r for r in game if r['dominant'] == cat]
        nd = sorted(r['ndiff'] for r in rs)
        L.append('| %s | %d | %d | %s | %d |' % (cat, n, sum(1 for r in rs if r['not_fixable']),
                                                    ' | '.join(str(sum(1 for r in rs if band(r['score']) == b)) for b in bands), nd[len(nd) // 2]))
    L.append('')
    L.append('Any-cluster presence (a function with several causes counts in each):')
    anyc = collections.Counter()
    for r in game:
        for c in r['categories']:
            anyc[c] += 1
    L.append(', '.join('%s %d' % kv for kv in anyc.most_common()))
    L.append('')
    # worklist
    L.append('## Cheapest-first worklist (not NOT-FIXABLE, <= 10 differing instructions, mechanical or rule-mapped category)')
    L.append('')
    L.append('Top 80 by (ndiff, regions); full list in functions.tsv.')
    L.append('| address | name | unit | score | ndiff | regions | category | rules |')
    L.append('|---|---|---|---|---|---|---|---|')
    work = [r for r in game if not r['not_fixable'] and r['ndiff'] <= 10 and r['dominant'] not in ('shape', 'const-value', 'symbol')
            and not r['effective']]
    work.sort(key=lambda r: (r['ndiff'], r['regions'], -r['score']))
    for r in work[:80]:
        L.append('| %s | %s | %s | %.1f | %d | %d | %s | %s |' % (r['address'], r['name'][:40], r['unit'], r['score'] * 100, r['ndiff'],
                                                                r['regions'], r['dominant'], ','.join(r['rules'][:4])))
    L.append('')
    L.append('Worklist size before the cut: %d functions.' % len(work))
    L.append('')
    # shared cause
    L.append('## Shared-cause groups (functions whose differing source lines / differing instructions share a token)')
    L.append('Tokens: call:<fn> = call on a differing source line (inline helpers included), type:<sX/cX> = type named on a differing line,')
    L.append('glob:<g_/k_/c_ symbol>, macro:<CAPS>, callee-ours/orig:<fn> = call present only on one side in the asm diff, sym:<g_ symbol> in a differing instruction,')
    L.append('floatlit:<v> = shared-pool float literal in a differing instruction. Tokens present in > 20% of all functions are dropped.')
    L.append('')
    L.append('### Top groups overall (>= 3 functions, by size)')
    L.append('src uses = occurrences of the identifier in src/ (generic tokens have a huge count; a token whose group is a large share of its uses is the real shared cause).')
    L.append('| token | functions | src uses | dominant categories | example addresses |')
    L.append('|---|---|---|---|---|')
    ranked = sorted(((t, v) for t, v in groups.items() if t not in common and len(v) >= 3
                     and (n_uses(t) == 0 or len(v) * 12 >= n_uses(t))), key=lambda kv: -len(kv[1]))
    for t, v in ranked[:70]:
        cc = collections.Counter(r['dominant'] for r in v)
        L.append('| %s | %d | %s | %s | %s |' % (t, len(v), n_uses(t) or '-', ', '.join('%s %d' % kv for kv in cc.most_common(3)), ' '.join(r['address'] for r in v[:5])))
    L.append('')
    L.append('### Token x category groups (sharper: same token AND same dominant category, >= 3 functions)')
    L.append('| token | category | functions | avg score | example addresses |')
    L.append('|---|---|---|---|---|')
    for (t, cat), rs in sorted(((k, v) for k, v in cat_groups.items() if n_uses(k[0]) == 0 or len(v) * 12 >= n_uses(k[0])),
                               key=lambda kv: -len(kv[1]))[:50]:
        L.append('| %s | %s | %d | %.0f%% | %s |' % (t, cat, len(rs), 100 * sum(r['score'] for r in rs) / len(rs), ' '.join(r['address'] for r in rs[:5])))
    L.append('')
    # mechanical sweeps
    L.append('## Categories that can be swept mechanically (no agent reading)')
    for cat, how in MECHANICAL.items():
        rs = [r for r in game if r['dominant'] == cat and not r['not_fixable']]
        small = [r for r in rs if r['ndiff'] <= 4]
        L.append('- %s: %d functions (%d with <= 4 differing instructions). %s.' % (cat, len(rs), len(small), how))
    L.append('- regswap with a consistent mapping: %d functions (needs a lever search; no deterministic fix).' % sum(
        1 for r in game if r['dominant'].startswith('regswap') and all(c.get('regmap_consistent', True) for c in r['clusters'])))
    L.append('')
    L.append('NOT FIXABLE (naming / folded / static-local): %d functions; callee-name-only (possible folded duplicates): %d.' % (
        sum(1 for r in game if r['not_fixable']), sum(1 for r in game if any(c.get('notfixable_maybe') for c in r['clusters']))))
    L.append('')
    L.append('## Per-unit concentration (top 15 units by function count)')
    uc = collections.Counter(r['unit'] for r in game)
    L.append(', '.join('%s %d' % kv for kv in uc.most_common(15)))
    open(os.path.join(OUTDIR, 'summary.md'), 'w', encoding='utf-8').write('\n'.join(L) + '\n')
    return bycat


def main():
    args = sys.argv[1:]
    if not args or args[0] in ('-h', '--help'):
        print(__doc__)
        return 2
    as_json = '--json' in args
    similar = '--similar-fixes' in args
    allm = '--all' in args
    build = default_build()

    def opt(name, default):
        return args[args.index(name) + 1] if name in args else default

    jpath = opt('--json-file', os.path.join(build, 'reccmp.json'))
    pdb = opt('--pdb', os.path.join(build, 'LEGORacers2.pdb'))
    srcroot = opt('--src', os.path.join(ROOT, 'src'))
    addrs = [a for a in args if re.fullmatch(r'0x[0-9a-fA-F]+', a)]
    if not os.path.exists(jpath):
        print('triage: %s missing; run tools/cmp.sh first' % jpath, file=sys.stderr)
        return 1
    entries = load_entries(jpath)
    lines = Lines(pdb, cache_dir=os.path.join(build, 'tmp'))
    if similar:   # worked examples of fixes with a similar before-state signature (notes/fixledger, tools/fixledger.py)
        sys.path.insert(0, HERE)
        import fixledger
        return fixledger.similar_main(args, entries, lines)
    src = Src([srcroot])
    if allm:
        t0 = time.time()
        results, hits, secs = run_all(entries, lines, src)
        info = {'json': jpath, 'stamp': time.strftime('%Y-%m-%d %H:%M', time.localtime(os.path.getmtime(jpath))), 'secs': time.time() - t0,
                'hits': hits}
        bycat = write_outputs(results, src, info)
        print('triaged %d functions in %.1f s (cache hits %d) -> %s' % (len(results), time.time() - t0, hits, OUTDIR))
        for k, v in bycat.most_common():
            print('  %-18s %d' % (k, v))
        return 0
    byaddr = {int(e['address'], 16): e for e in entries if e.get('type') == 1}
    rc = 0
    outs = []
    for a in addrs:
        e = byaddr.get(int(a, 16))
        if e is None:
            print('triage: no function at %s in %s' % (a, jpath), file=sys.stderr)
            rc = 1
            continue
        if not e.get('diff'):
            print('%s %s: already 100%% (%.1f%%), nothing to triage' % (a, e['name'], float(e['matching']) * 100))
            continue
        res = analyze_entry(e, lines)
        outs.append(res)
        if not as_json:
            print(render(res, src))
            print()
    if as_json:
        print(json.dumps(outs if len(outs) != 1 else outs[0], indent=1, default=str))
    return rc


if __name__ == '__main__':
    import rule
    rule.run_main(main, old_ids=True)
