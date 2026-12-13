#!/usr/bin/env python
"""residue_tally.py - rank the KINDS of difference left between our build and the original (LR2 matching decomp).

usage: python tools/residue_tally.py [--json reccmp.json] [--out-md notes/residue_tally.md] [--out-tsv notes/residue_tally.tsv]
                                     [--workers notes/workers] [--lib notes/library_functions.csv] [--all]

Reads a reccmp.json that carries per-function diffs (tools/cmp.sh writes <build>/reccmp.json), takes every game function
(0x401000..0x519e90, not in the library list, type 1) that is not 100% and classifies the remaining difference
(several classes per function allowed), from three sources:
  auto   - instruction-level detectors in this file (naming/register/slot/scheduling levels as in tools/regnorm.py,
           register-role split, prologue shape, x87, constants, inline-vs-call heuristics) plus tools/triage.py's cluster
           categories (analyze_entry), mapped onto the class list below.
  triage - the category came from triage.py only.
  agent  - keyword classification of the "Residue" sections the matching agents wrote in notes/workers/*.md
           (marked [A] in the TSV; informational, they can be older than the build).
Writes one TSV row per function and a markdown report (per-class: functions, total original bytes, sole-blocker
functions/bytes, 10 largest examples) plus the cheap-win list (naming-only at >= 99%).
With --all, the markdown also gets a final section listing every function below 100% (address, orig size,
score %, unmatched bytes = size * (100 - score) / 100, classes, name), ranked by unmatched bytes descending.
Without --all the markdown output is unchanged.
The TSV's last column, bucket, is the hand-assigned mechanism of the FIRST divergence (census), read from
--buckets (default notes/research/census_buckets.tsv: address, bucket, lever, evidence); blank = not classified yet.
Sole blocker = the function has exactly one class after ignoring 'naming' (names need annotation work, not codegen) and
after collapsing umbrella classes into their mechanism class (see PARENT).
"""
import argparse
import collections
import csv
import glob
import json
import os
import builddir
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import triage  # noqa: E402

LO, HI = 0x401000, 0x519e90

# umbrella class -> the mechanism classes it contains (an umbrella is dropped when a mechanism class is present)
PARENT = {
    'register-only': ['scratch-register rotation', 'callee-saved role swap', 'callee/scratch role mix'],
}
SYM_RE = re.compile(r'"[^"]*" \((?:STRING|WIDE_STRING)\)|(?:[^\s,\[\]]|\[[^\]\s]*\])+ \((?:FUNCTION|DATA|OFFSET|STRING|WIDE_STRING|VTABLE|VFTABLE|GUID|IMPORT|THUNK|VARIABLE|UNK|FLOAT|DOUBLE)\)|<OFFSET\d+>|(?<![0-9a-fx])0x[4-6][0-9a-f]{5}(?![0-9a-f])')
CALLEE_SAVED = {'ebx', 'esi', 'edi', 'ebp'}
SCRATCH = {'eax', 'ecx', 'edx'}
FULL = dict(triage._FULL) if hasattr(triage, '_FULL') else {}
REGS = re.compile(r'\b(eax|ebx|ecx|edx|esi|edi|ebp|al|bl|cl|dl|ah|ch|dh|bh|ax|cx|dx|bx|si|di)\b')
TOP = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx',
       'dl': 'edx', 'dh': 'edx', 'dx': 'edx', 'si': 'esi', 'di': 'edi'}


class DummyLines:
    def lookup(self, a):
        return None

    def func_extent(self, a):
        return None


def full(r):
    return TOP.get(r, r)


def symnorm(s):
    s = SYM_RE.sub('SYM', s)
    return re.sub(r'\b(j[a-z]+|jmp|call) -?0x[0-9a-f]+\b', r'\1 REL', s)


def regnorm(s):
    return REGS.sub('R', s)


def slotnorm(s):
    return re.sub(r'\[(R|esp|ebp) ([-+]) (0x[0-9a-f]+|\d+)\]', r'[\1 \2 S]', s)


def flat(hunks):
    A, B, dO, dR = [], [], [], []
    for h in hunks:
        for it in h:
            if it['k'] != 'r':
                A.append(it['t'])
            if it['k'] != 'o':
                B.append(it['t'])
            if it['k'] == 'o':
                dO.append(it['t'])
            if it['k'] == 'r':
                dR.append(it['t'])
    drop = lambda L: [x for x in L if not triage.PAD_RE.match(x)]
    return drop(A), drop(B), drop(dO), drop(dR)


def regpairs(A, B):
    pairs = collections.Counter()
    for a, b in zip(A, B):
        ra, rb = REGS.findall(a), REGS.findall(b)
        if len(ra) == len(rb):
            for x, y in zip(ra, rb):
                if full(x) != full(y):
                    pairs[(full(x), full(y))] += 1
    return pairs


FCOMM = re.compile(r'^(fadd|fmul) (dword|qword) ptr (\[.*\])$')
FLD = re.compile(r'^fld (dword|qword) ptr (\[.*\])$')


def commnorm(L):
    """canonicalise x87 commutative operand order: fld A; fadd B == fld B; fadd A (same width)"""
    out = list(L)
    i = 0
    while i < len(out) - 1:
        a, b = FLD.match(out[i]), FCOMM.match(out[i + 1])
        if a and b and a.group(1) == b.group(2):
            x, y = sorted([a.group(2), b.group(3)])
            out[i] = 'fld %s ptr %s' % (a.group(1), x)
            out[i + 1] = '%s %s ptr %s' % (b.group(1), b.group(2), y)
            i += 2
        else:
            i += 1
    return out


def strict_reg(dO, dR):
    """True when some aligned differing pair is identical after register normalisation (a real register difference)"""
    for a, b in zip(dO, dR):
        a, b = symnorm(a), symnorm(b)
        if a != b and regnorm(a) == regnorm(b):
            return True
    return False


def reg_mechanism(pairs):
    out = set()
    for a, b in pairs:
        if a in CALLEE_SAVED and b in CALLEE_SAVED:
            out.add('callee-saved role swap')
        elif a in SCRATCH and b in SCRATCH:
            out.add('scratch-register rotation')
        else:
            out.add('callee/scratch role mix')
    return out


def classify(e):
    """-> (classes: dict class -> source, info)"""
    cls = {}

    def add(c, src='auto'):
        cls.setdefault(c, src)

    hunks = triage.build_hunks(e['diff'])
    A, B, dO, dR = flat(hunks)
    res = triage.analyze_entry(e, DummyLines())
    sn = lambda L: [symnorm(x) for x in L]
    As, Bs = sn(A), sn(B)
    ca, cb = collections.Counter(As), collections.Counter(Bs)
    # ---- whole-function shape (regnorm levels)
    ra, rb = [regnorm(x) for x in As], [regnorm(x) for x in Bs]
    sa, sb = [slotnorm(x) for x in ra], [slotnorm(x) for x in rb]
    sl_a, sl_b = [slotnorm(re.sub(r'\[(esp|ebp) ', '[\\1 ', x)) for x in As], [slotnorm(x) for x in Bs]
    # slot-only: slot-normalise but keep registers (esp/ebp-based displacement only)
    slot_only = lambda x: re.sub(r'\[(esp|ebp)( [-+] (?:0x[0-9a-f]+|\d+))?\]', r'[\1 S]', x)
    shape = None
    # ORDER FIRST (2026-12-05): a pure permutation also lines up position-by-position as a register/slot rename
    # (swap `mov ebx,[s1]; mov ebp,[s2]` -> regnorm+slotnorm equal), and an x87 commutative operand swap
    # (fld A; fadd B <-> fld B; fadd A) lines up as a base-register swap. Test those explanations before renames.
    ca_, cb_ = collections.Counter(As), collections.Counter(Bs)
    if As == Bs:
        shape = 'naming-only'
    elif ca_ == cb_:
        shape = 'instruction scheduling'
    elif commnorm(As) == commnorm(Bs) or collections.Counter(commnorm(As)) == collections.Counter(commnorm(Bs)):
        shape = 'x87 operand order / FPU-stack value'
    elif ra == rb:
        shape = 'register-only'
    elif [slot_only(x) for x in As] == [slot_only(x) for x in Bs]:
        shape = 'slot-only'
    elif [slot_only(x) for x in ra] == [slot_only(x) for x in rb]:
        shape = 'register+slot only'
    elif collections.Counter(As) == collections.Counter(Bs):
        shape = 'instruction scheduling'
    elif collections.Counter(ra) == collections.Counter(rb):
        shape = 'scheduling+register'
    elif collections.Counter(slot_only(x) for x in ra) == collections.Counter(slot_only(x) for x in rb):
        shape = 'scheduling+register+slot'
    if shape:
        add(shape)
    if shape == 'naming-only' or not shape:
        pass
    # naming present anywhere (aligned pair differing only by a symbol name)
    rawO, rawR = collections.Counter(dO), collections.Counter(dR)
    if shape != 'naming-only':
        sym_only = lambda x: SYM_RE.sub('SYM', x)
        so = collections.Counter(sym_only(x) for x in dO if 'SYM' in sym_only(x))
        sr = collections.Counter(sym_only(x) for x in dR if 'SYM' in sym_only(x))
        common = (so & sr)
        rawcommon = collections.Counter({k: v for k, v in (rawO & rawR).items() if 'SYM' in sym_only(k)})
        if sum(common.values()) > sum(rawcommon.values()):
            add('naming')
    # ---- register mechanism (positional pairs are valid only when the sequences align 1:1)
    if shape in ('register-only', 'register+slot only') and len(A) == len(B):
        for c in reg_mechanism(regpairs(As, Bs)):
            add(c)
    if shape in ('scheduling+register', 'scheduling+register+slot'):
        pass
    # ---- triage clusters
    cats = collections.Counter()
    for c in res['clusters']:
        cats[c['category']] += 1
        for a in c.get('also', []):
            cats[a] += 0  # presence only via 'categories' of the function
    allc = set(res['categories']) | set(cats)
    m = {
        'regswap-callee': 'callee-saved role swap', 'regswap-scratch': 'scratch-register rotation',
        'regswap-operand': 'commutative operand order', 'regswap-reload': 'register reload / load-op split / spill',
        'regswap-copy': 'reg-reg copy coalescing', 'regswap': 'register choice (unspecified)',
        'fpcommute': 'x87 operand order / FPU-stack value', 'int-fp-copy': 'int-vs-fp member copy',
        'stackslot': 'slot-only (partial)', 'stack-temps': 'stack temporaries', 'temp': 'stack temporaries',
        'reorder': 'instruction scheduling', 'vptr-order': 'instruction scheduling', 'structcopy-order': 'instruction scheduling',
        'addrorder': 'instruction scheduling', 'frame': 'prologue / frame shape', 'calling-conv': 'calling convention',
        'loop': 'loop structure / head duplication', 'branch-cond': 'block layout / branch polarity',
        'block-extra': 'block layout / branch polarity', 'block-missing': 'block layout / branch polarity',
        'switch': 'jump-table / switch shape', 'litconst': 'constant / literal-pool', 'literal-type': 'constant / literal-pool',
        'const-value': 'constant / literal-pool', 'rebias': 'struct layout / field-offset bias', 'nullcheck': 'null-check (cast) difference',
        'type-cast': 'operand width / signedness', 'shape': 'structural', 'call-diff': 'call-diff',
    }
    REGF = {'scratch-register rotation', 'callee-saved role swap', 'callee/scratch role mix', 'commutative operand order',
            'register reload / load-op split / spill', 'reg-reg copy coalescing', 'register choice (unspecified)'}
    SLOTF = {'slot-only (partial)', 'stack temporaries'}
    SCHF = {'instruction scheduling'}
    # scheduling shapes: the register/slot renames are what a different order produces (the allocator colours in
    # schedule order), so triage's per-cluster register labels are consequences, not causes -> not admitted.
    FAM = {'naming-only': set(), 'register-only': REGF, 'slot-only': SLOTF, 'register+slot only': REGF | SLOTF,
           'instruction scheduling': SCHF, 'scheduling+register': SCHF,
           'scheduling+register+slot': SCHF,
           'x87 operand order / FPU-stack value': {'x87 operand order / FPU-stack value'}}
    for k in allc:
        if k == 'symbol':
            continue
        c = m.get(k)
        if not c:
            continue
        if shape and c not in FAM[shape]:
            continue   # the whole-function shape already explains the diff; triage's cluster label is a restatement
        if shape in ('register-only', 'register+slot only') and any(x in cls for x in ('scratch-register rotation', 'callee-saved role swap', 'callee/scratch role mix')) and c in ('register choice (unspecified)',):
            continue
        if c in REGF and not strict_reg(dO, dR):
            continue   # triage called it a register swap but no aligned pair differs only by register (addressing / order)
        add(c, 'triage')
    # symbol: naming vs function-local static vs real operand-symbol difference
    if 'symbol' in allc:
        stat = res.get('not_fixable') or any(c.get('notfixable') for c in res['clusters'])
        symtxt = ' '.join(c.get('detail', '') for c in res['clusters'])
        if shape == 'naming-only':
            pass
        elif stat and re.search(r'static|\$S\d|thunk|folded|atexit|local', symtxt, re.I):
            add('function-local static naming', 'triage')
        elif stat:
            add('naming', 'triage')
        else:
            add('different symbol operand (data/global/string)', 'triage')
    # function-local static naming when shape says naming-only and the symbols look like statics
    if shape == 'naming-only' and any('(FLOAT)' in x for x in dO + dR):
        cls.pop('naming-only', None)
        add('literal vs shared-global float (naming; same pool address?)')
    elif shape == 'naming-only':
        names = ' '.join(x for x in dO + dR)
        if re.search(r'\$S\d|_\?\?|\$\$|static|`\w+\'', names):
            add('function-local static naming')
    small = len(dO) + len(dR) <= 120   # detectors below are only trusted on small diffs
    # ---- own detectors on the differing instructions
    # constant cached in a callee-saved register
    ci = re.compile(r'^mov (ebx|esi|edi|ebp), (-?0x[0-9a-f]+|-?\d+)$')
    if small and sum(1 for x in dO if ci.match(x)) != sum(1 for x in dR if ci.match(x)):
        add('constant cached in callee-saved register')
    # x87 value kept on the FPU stack / fxch / fst vs fstp
    fx = lambda L, p: sum(1 for x in L if re.match(p, x))
    if small and (fx(dO, r'fxch') != fx(dR, r'fxch') or fx(dO, r'fst ') != fx(dR, r'fst ') or fx(dO, r'fstp st') != fx(dR, r'fstp st')):
        add('x87 operand order / FPU-stack value')
    # RNG imul operand order (inline random helper): imul r, [reg] vs imul r, [reg+0x10]
    ri = re.compile(r'^imul e\w\w, dword ptr \[e\w\w(?: \+ 0x10)?\]$')
    io, ir = [x for x in dO if ri.match(x)], [x for x in dR if ri.match(x)]
    if small and io and ir:
        add('RNG imul operand order')
    # prologue shape: ebp frame without asm / late callee-saved push / frame size
    def prologue(L):
        return L[:14]
    pa, pb = prologue(A), prologue(B)
    pushA = [x for x in pa if re.match(r'^push (ebx|esi|edi|ebp)$', x)]
    pushB = [x for x in pb if re.match(r'^push (ebx|esi|edi|ebp)$', x)]
    ebpA = any(pa[i] == 'push ebp' and pa[i + 1] == 'mov ebp, esp' for i in range(len(pa) - 1))
    ebpB = any(pb[i] == 'push ebp' and pb[i + 1] == 'mov ebp, esp' for i in range(len(pb) - 1))
    if ebpA != ebpB:
        add('ebp frame without asm')
    elif pushA != pushB and sorted(pushA) == sorted(pushB):
        add('late callee-saved push / prologue shape')
    elif [x for x in pa if x.startswith('sub esp')] != [x for x in pb if x.startswith('sub esp')] and 'prologue / frame shape' not in cls:
        add('prologue / frame shape')
    if 'prologue / frame shape' in cls and (ebpA != ebpB):
        cls.pop('prologue / frame shape')
    # inline-vs-call (budget): one side calls something the other does not, and the other side has the body
    co = collections.Counter(symnorm(x) for x in dO if x.startswith('call '))
    cr = collections.Counter(symnorm(x) for x in dR if x.startswith('call '))
    miss, extra = co - cr, cr - co
    if extra and not miss and len(dO) >= len(dR) + 3:
        add('inline-vs-call')
    elif miss and not extra and len(dR) >= len(dO) + 3:
        add('inline-vs-call')
    elif miss or extra:
        if 'call-diff' not in cls:
            add('call-diff')
    if 'call-diff' in cls:
        cls['callee/call-sequence differs'] = cls.pop('call-diff')
    # collapse umbrella classes
    for par, kids in PARENT.items():
        if par in cls and any(k in cls for k in kids):
            pass  # keep umbrella listed; sole logic below uses mechanism classes
    return cls, res


UMBRELLA = {'register-only', 'register+slot only', 'scheduling+register', 'scheduling+register+slot', 'slot-only'}


def sole(cls):
    c = set(cls) - {'naming'}
    if not c:
        return 'naming-only' if cls else ''
    if len(c) > 1:
        c -= UMBRELLA   # a mechanism class is more specific than the whole-function shape
    if 'slot-only' in c:
        c.discard('slot-only (partial)')
    if len(c) > 1 and 'register choice (unspecified)' in c:
        c.discard('register choice (unspecified)')
    return next(iter(c)) if len(c) == 1 else ''


AGENT_KW = [
    (r'naming only|name only|symbol name|sym1', 'naming'),
    (r'register (choice|assignment|only)|only register|regalloc|register colou?ring', 'register-only'),
    (r'stack.?slot|slot assignment|frame slots', 'slot-only'),
    (r'scratch|round-robin|rotation', 'scratch-register rotation'),
    (r'callee-saved|callee saved', 'callee-saved role swap'),
    (r'immediate caching|caches? the constant|cached in e', 'constant cached in callee-saved register'),
    (r'imul', 'RNG imul operand order'),
    (r'fxch|fpu stack|x87 (operand|order|tie)', 'x87 operand order / FPU-stack value'),
    (r'late push|push (esi|edi|ebx)', 'late callee-saved push / prologue shape'),
    (r'ebp frame', 'ebp frame without asm'),
    (r'inlin', 'inline-vs-call'),
    (r'loop (head|dup)|duplicat', 'loop structure / head duplication'),
    (r'switch|jump table', 'jump-table / switch shape'),
    (r'schedul|statement order|order', 'instruction scheduling'),
    (r'tail merg|cross-?jump', 'block layout / branch polarity'),
]


def agent_labels(wdir):
    out = collections.defaultdict(set)
    for f in sorted(glob.glob(os.path.join(wdir, '*.md'))):
        lines = open(f, encoding='utf-8', errors='replace').read().splitlines()
        cur = None
        i = 0
        while i < len(lines):
            ln = lines[i]
            mh = re.match(r'^#{2,3} ', ln)
            if mh and re.search(r'residue', ln, re.I):
                addrs = re.findall(r'0x[0-9a-fA-F]{6}', ln)
                if not addrs and cur:
                    addrs = [cur]
                j = i + 1
                body = []
                while j < len(lines) and not re.match(r'^#{1,3} ', lines[j]) and len(body) < 40:
                    body.append(lines[j])
                    j += 1
                txt = (ln + ' ' + ' '.join(body)).lower()
                labs = {lab for pat, lab in AGENT_KW if re.search(pat, txt)}
                for a in addrs:
                    out[a.lower()] |= labs
            elif ln.startswith('## '):
                m = re.match(r'^## (0x[0-9a-fA-F]{6})', ln)
                cur = m.group(1).lower() if m else cur
            i += 1
    return out


METHOD = """
## Method
- Population: reccmp.json entries (type 1) in 0x401000..0x519e90, not in notes/library_functions.csv, matching < 1.0 (includes the reccmp-"effective" ones: same instructions, other order). Bytes are the ORIGINAL sizes from tools/orig_sizes.csv.
- Whole-function shape (tools/regnorm.py levels, done on the aligned full instruction sequences with symbol names/absolute addresses/rel jumps masked): naming-only = equal after name masking; register-only = equal after register masking; slot-only = equal after [esp/ebp +- N] masking; register+slot only; instruction scheduling = same multiset, other order; scheduling+register(+slot).
- Register mechanism: for register-only shapes the positional register pairs are split into callee-saved<->callee-saved (role swap), eax/ecx/edx rotation, or mixed. For non-aligned functions the label comes from triage.py's regswap-* split (marked [T]).
- Structural classes come from tools/triage.py clusters (loop, branch-cond/block-extra/block-missing = layout/polarity, switch, call-diff, shape = structural, frame, stack-temps, fpcommute = x87 order, int-fp-copy, litconst/const-value, rebias, nullcheck, type-cast, symbol).
- Own detectors (only on diffs of <= 120 differing instructions): constant cached in callee-saved register (count of `mov ebx|esi|edi|ebp, imm` differs), x87 value on FPU stack (fxch / fst vs fstp counts differ), RNG imul operand order (imul r,[reg] / [reg+0x10] on both sides), prologue shape (push ebp;mov ebp,esp on one side only = ebp frame without asm; same pushes in another order = late push; sub esp differs), inline-vs-call (one side has extra calls and the other has >= 3 more instructions, tools/inlinecheck.py / inlprobe.py NOT run).
- Agent residue sections (notes/workers/*.md headings containing "Residue") are keyword-classified and merged as [A]; they only add classes, they never remove automatic ones.
- sole blocker = exactly one class after ignoring 'naming' and collapsing a whole-function shape label into its mechanism class.

## Caveats
- Heuristic. A function with many classes (big structural diffs) is not a sole blocker of anything; sole numbers matter mainly for the 90%+ population.
- naming-only means "identical after masking symbol names and absolute 0x4xxxxx-0x6xxxxx addresses"; the reccmp diff does not show whether two different names sit at the same address, so a wrong-global use would be hidden. The literal-vs-shared-float class is the same situation (literal pool slot vs g_pi etc.; L1 notes say the address is the same).
- 'instruction scheduling' also catches functions whose multiset only matches by chance for tiny functions, and counts reccmp-effective matches (see column).
- x87 / constant / RNG / prologue detectors compare counts and can be fooled by unrelated edits; inline-vs-call is a size heuristic.
- Agent notes can predate the current build.
- The build used is the integrator's newest reccmp.json; scores shift as branches land.
"""


def main():
    ap = argparse.ArgumentParser()
    shared = triage.SHARED
    ap.add_argument('--json', default=os.path.join(builddir.default(), 'reccmp.json'))
    ap.add_argument('--out-md', default=os.path.join(shared, 'notes', 'residue_tally.md'))
    ap.add_argument('--out-tsv', default=os.path.join(shared, 'notes', 'residue_tally.tsv'))
    ap.add_argument('--workers', default=os.path.join(shared, 'notes', 'workers'))
    ap.add_argument('--lib', default=os.path.join(shared, 'notes', 'library_functions.csv'))
    ap.add_argument('--buckets', default=os.path.join(shared, 'notes', 'research', 'census_buckets.tsv'))
    ap.add_argument('--all', action='store_true',
                    help='append a section listing every function below 100%%, ranked by unmatched bytes')
    a = ap.parse_args()
    d = json.load(open(a.json, encoding='utf-8'))
    lib = {int(r['address'], 16) for r in csv.DictReader(open(a.lib))}
    sizes = {int(r['address'], 16): int(r['size']) for r in csv.DictReader(open(os.path.join(HERE, 'orig_sizes.csv')))}
    agent = agent_labels(a.workers)
    rows = []
    for e in d['data']:
        if e.get('type') != 1 or not e.get('diff') or e.get('library'):
            continue
        ad = int(e['address'], 16)
        if not (LO <= ad < HI) or ad in lib or float(e['matching']) >= 1.0:
            continue
        cls, res = classify(e)
        if e.get('stub'):
            cls['stub (unimplemented)'] = 'auto'
        if not cls:
            cls['unclassified'] = 'auto'
        al = agent.get(e['address'].lower(), set())
        srcs = {c: s for c, s in cls.items()}
        for lab in al:
            tgt = [c for c in cls if c == lab or c.startswith(lab)]
            if not tgt:
                srcs[lab] = 'agent'
        rows.append({'addr': e['address'], 'name': e['name'], 'size': sizes.get(ad, 0), 'score': float(e['matching']),
                     'eff': bool(e.get('effective')), 'cls': srcs, 'sole': sole(srcs), 'agent': sorted(al)})
    write(rows, a, d)
    print('classified %d functions' % len(rows))


def tbl(rows, key):
    by = collections.defaultdict(list)
    for r in rows:
        for c in r['cls']:
            by[c].append(r)
    out = []
    for c, L in by.items():
        so = [r for r in L if r['sole'] == c]
        out.append((c, L, so))
    out.sort(key=lambda t: (-sum(r['size'] for r in t[2]), -sum(r['size'] for r in t[1])))
    return out


def load_buckets(path):
    if not os.path.exists(path):
        return {}
    with open(path, encoding='utf-8') as fh:
        return {int(r['address'], 16): r['bucket'] for r in csv.DictReader(fh, delimiter='\t')}


def write(rows, a, d):
    buckets = load_buckets(a.buckets)
    with open(a.out_tsv, 'w', encoding='utf-8', newline='') as fh:
        fh.write('address\tsize\tscore\tclasses\tsole_class\tname\teffective\tagent_classes\tbucket\n')
        for r in sorted(rows, key=lambda r: int(r['addr'], 16)):
            cl = ';'.join(c + ('[A]' if s == 'agent' else '[T]' if s == 'triage' else '') for c, s in sorted(r['cls'].items()))
            fh.write('\t'.join([r['addr'], str(r['size']), '%.4f' % r['score'], cl, r['sole'], r['name'],
                                'eff' if r['eff'] else '', ';'.join(r['agent']), buckets.get(int(r['addr'], 16), '')]) + '\n')
    T = tbl(rows, 'cls')
    tot = sum(r['size'] for r in rows)
    solef = [r for r in rows if r['sole']]
    L = ['# Residue tally (generated by tools/residue_tally.py)', '',
         'Source: %s (reccmp function_count %s). %d game functions (0x401000..0x519e90, no library code) below 100%%, %d original bytes; %d of them have a single class (sole blocker) = %d bytes.'
         % (a.json, d.get('function_count'), len(rows), tot, len(solef), sum(r['size'] for r in solef)), '']
    L += ['Ranked by sole-blocker bytes, then total bytes. "Total" = functions carrying the class (a function counts in every class it has); "sole" = the class is the ONLY non-naming class.', '',
          '| rank | class | functions | total orig bytes | sole functions | sole bytes | of which reccmp-effective (sole) |', '|---|---|---|---|---|---|---|']
    for i, (c, Lr, so) in enumerate(T, 1):
        L.append('| %d | %s | %d | %d | %d | %d | %d |' % (i, c, len(Lr), sum(r['size'] for r in Lr), len(so), sum(r['size'] for r in so), sum(1 for r in so if r['eff'])))
    L += [METHOD, '']
    for c, Lr, so in T:
        L += ['### %s (sole examples first, then largest)' % c, '| address | size | score | sole | name |', '|---|---|---|---|---|']
        ex = sorted(Lr, key=lambda r: (r['sole'] != c, -r['size']))[:10]   # sole-blocker examples first, then by size
        for r in ex:
            L.append('| %s | %d | %.1f | %s | %s |' % (r['addr'], r['size'], r['score'] * 100, 'yes' if r['sole'] == c else '', r['name']))
        L.append('')
    cheap = [r for r in rows if r['score'] >= 0.99 and (r['sole'] in ('naming-only', 'function-local static naming', 'literal vs shared-global float (naming; same pool address?)') or set(r['cls']) <= {'naming-only', 'naming', 'function-local static naming', 'literal vs shared-global float (naming; same pool address?)'})]
    L += ['## Cheap wins: naming-only functions at 99%+', '', '%d functions, %d bytes.' % (len(cheap), sum(r['size'] for r in cheap)), '',
          '| address | size | score | classes | name |', '|---|---|---|---|---|']
    for r in sorted(cheap, key=lambda r: -r['size']):
        L.append('| %s | %d | %.2f | %s | %s |' % (r['addr'], r['size'], r['score'] * 100, ';'.join(r['cls']), r['name']))
    nm = [r for r in rows if r not in cheap and (r['sole'] in ('naming-only', 'function-local static naming', 'literal vs shared-global float (naming; same pool address?)') or set(r['cls']) <= {'naming-only', 'naming'})]
    L += ['', '## Naming-only / static-naming below 99%%: %d functions, %d bytes' % (len(nm), sum(r['size'] for r in nm)), '',
          '| address | size | score | classes | name |', '|---|---|---|---|---|']
    for r in sorted(nm, key=lambda r: -r['size']):
        L.append('| %s | %d | %.2f | %s | %s |' % (r['addr'], r['size'], r['score'] * 100, ';'.join(r['cls']), r['name']))
    if getattr(a, 'all', False):
        def unmatched(r):
            return (1.0 - r['score']) * r['size']  # size * (100 - score%) / 100
        ranked = sorted(rows, key=lambda r: (-unmatched(r), int(r['addr'], 16)))
        L += ['', '## All functions below 100% (--all)', '',
              '%d functions, %d orig bytes, %.1f unmatched bytes (size x (100 - score) / 100), ranked by unmatched bytes descending (address breaks ties).'
              % (len(ranked), tot, sum(unmatched(r) for r in ranked)), '',
              '| rank | address | size | score % | unmatched bytes | classes | name |',
              '|---|---|---|---|---|---|---|']
        for i, r in enumerate(ranked, 1):
            classes = ';'.join(sorted(r['cls'])).replace('|', '\\|')
            name = str(r['name']).replace('|', '\\|')
            L.append('| %d | %s | %d | %.2f | %.1f | %s | %s |'
                     % (i, r['addr'], r['size'], r['score'] * 100, unmatched(r), classes, name))
        L.append('')
    open(a.out_md, 'w', encoding='utf-8').write('\n'.join(L) + '\n')


if __name__ == '__main__':
    main()
