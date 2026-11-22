#!/usr/bin/env python
"""shapescan.py - source-shape features of the EXTRA / many-site functions, and clusters of shared features (shape1).

  python tools/shapescan.py                      every function whose dominant class is EXTRA or with 12+ collapsed sites
  python tools/shapescan.py --all                every non-exact game function
  python tools/shapescan.py 0xADDR [...]         features of those functions (any class)
  python tools/shapescan.py --tsv FILE           also write one row per function

Input: build/reccmp.json (tools/cmp.sh) + tools/diffsites.py (sites, collapse, dominant) + both executables (call targets
that reccmp printed as <OFFSETn> are decoded from the E8 rel32 bytes).

Features, all computed over the differing lines only (equal lines cancel, so these are whole-function deltas):
  calls     direct call targets on one side only: `ORIG-CALLS X` = the original calls X where we do not (we inlined X,
            or call something else); `OURS-CALLS X` = we call X where the original does not (the original inlined X)
  vcalls    indirect call count delta (virtual / pointer calls)
  ninsn     instruction count delta (orig - ours)
  rep       rep movs / rep stos count per side (struct copies, array fills)
  backedge  backward jumps per side (loop back edges; a delta = different loop form / unrolled / extra loop)
  frame     `sub esp, N` of the prologue per side, callee-saved pushes per side
  eh        SEH frame setup (fs:[0]) per side: a destructor-bearing temporary or local on one side only
  x87       x87 instruction count per side, fld / fstp / fxch separately
  stk       stack-slot loads/stores per side (temporaries, spills)
  push      push count per side (argument shape, struct by value)
  movs4     runs of >=3 dword copies through a register (inline struct copy) per side
Cluster keys: every call target on one side only, plus coarse flags (EH-ONE-SIDE, REP-ONE-SIDE, BACKEDGE-DELTA, FRAME-DELTA,
X87-DELTA>=4, BIG-INSN-DELTA>=8, PUSH-DELTA), plus unit. Ranked by function count then unmatched bytes.
"""
import argparse
import collections
import csv
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import builddir  # noqa: E402
import diffsites as DS  # noqa: E402

X87 = re.compile(r'^f[a-z0-9]+\b')
STK = re.compile(r'\[(esp|ebp)( [-+] (?:0x[0-9a-f]+|\d+))?\]')
CALLD = re.compile(r'^call (?!dword ptr)(.+)$')
SUBESP = re.compile(r'^sub esp, (0x[0-9a-f]+|\d+)$')


class PE:
    def __init__(self, p):
        self.d = open(p, 'rb').read()
        d = self.d
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        n = struct.unpack_from('<H', d, pe + 6)[0]
        opt = struct.unpack_from('<H', d, pe + 20)[0]
        self.base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
        off = pe + 24 + opt
        self.sec = []
        for _ in range(n):
            vsz, va, rsz, rptr = struct.unpack_from('<IIII', d, off + 8)
            self.sec.append((self.base + va, max(vsz, rsz), rptr))
            off += 40

    def byte(self, va, n=1):
        for s, sz, p in self.sec:
            if s <= va < s + sz:
                return self.d[p + va - s:p + va - s + n]
        return b''

    def calltarget(self, va):
        b = self.byte(va, 5)
        if len(b) == 5 and b[0] == 0xE8:
            return (va + 5 + struct.unpack('<i', b[1:])[0]) & 0xffffffff
        return None


def load_names(js, mapfile):
    o2n, r2n = {}, {}
    for e in js['data']:
        try:
            oa = int(e['address'], 16)
        except (KeyError, ValueError):
            continue
        o2n[oa] = e.get('name', '')
        if e.get('recomp'):
            r2n[int(e['recomp'], 16)] = e.get('name', '')
    # our own symbols that have no original counterpart (out-of-line inlines, helpers) from the link map
    if mapfile and os.path.exists(mapfile):
        rx = re.compile(r'^\s*0001:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s')
        for ln in open(mapfile, encoding='latin-1'):
            m = rx.match(ln)
            if m:
                a = int(m.group(2), 16)
                if a not in r2n:
                    r2n[a] = 'OURS:' + m.group(1)
    return o2n, r2n


def short(n):
    n = n or '?'
    if n.startswith('OURS:'):
        try:
            import msvcdemangle
            d = msvcdemangle.demangle(n[5:])
            if d:
                return 'OURS:' + d.split('(')[0][-60:]
        except Exception:
            pass
        return n[:70]
    return n[:70]


def target(text, va, pe, names):
    m = CALLD.match(text)
    if not m:
        return None
    t = m.group(1).strip()
    if t.startswith('<OFFSET') or re.match(r'^-?0x[0-9a-f]+$', t):
        if va is not None and pe is not None:
            a = pe.calltarget(va)
            if a is not None:
                return short(names.get(a, 'FUN_%08x' % a))
        return 'UNRESOLVED'
    return short(re.sub(r' \((FUNCTION|UNK|THUNK|IMPORT)\)$', '', t))


def side_lines(e):
    """-> (orig [(va,text)], ours [(va,text)]) of every differing line"""
    O, R = [], []
    for h in DS.load_sites(e.get('diff')):
        for sg in h:
            if sg[0] == 'D':
                O += [(a, t) for a, t in sg[1] if not DS.PAD.match(t)]
                R += [(a, t) for a, t in sg[2] if not DS.PAD.match(t)]
    return O, R


def copyruns(L):
    """runs of >=3 consecutive-ish dword register copies (mov r,[m] ... mov [m],r) = an inline struct copy"""
    runs, cur = 0, 0
    for _, t in L:
        if re.match(r'^mov (e[a-z]{2}), dword ptr \[', t) or re.match(r'^mov dword ptr \[[^\]]+\], e[a-z]{2}$', t):
            cur += 1
        else:
            if cur >= 6:
                runs += 1
            cur = 0
    if cur >= 6:
        runs += 1
    return runs


def features(e, ope, rpe, o2n, r2n):
    O, R = side_lines(e)
    f = {}
    co = collections.Counter(x for x in (target(t, a, ope, o2n) for a, t in O) if x)
    cr = collections.Counter(x for x in (target(t, a, rpe, r2n) for a, t in R) if x)
    f['orig_calls'] = co - cr
    f['ours_calls'] = cr - co
    f['vcalls'] = (sum(1 for _, t in O if t.startswith('call dword ptr')), sum(1 for _, t in R if t.startswith('call dword ptr')))
    f['ninsn'] = len(O) - len(R)
    f['rep'] = (sum(1 for _, t in O if t.startswith('rep')), sum(1 for _, t in R if t.startswith('rep')))
    be = lambda L: sum(1 for _, t in L if re.match(r'^(j[a-z]+|loop\w*) -0x', t))
    f['backedge'] = (be(O), be(R))
    so = [int(m.group(1), 0) for m in (SUBESP.match(t) for _, t in O) if m]
    sr = [int(m.group(1), 0) for m in (SUBESP.match(t) for _, t in R) if m]
    f['frame'] = (so[0] if so else None, sr[0] if sr else None)
    pp = lambda L: sum(1 for _, t in L if re.match(r'^push (ebx|esi|edi|ebp)$', t))
    f['csave'] = (pp(O), pp(R))
    f['eh'] = (sum(1 for _, t in O if 'fs:[0]' in t), sum(1 for _, t in R if 'fs:[0]' in t))
    x = lambda L, rx: sum(1 for _, t in L if re.match(rx, t))
    f['x87'] = (x(O, r'^f'), x(R, r'^f'))
    f['fxch'] = (x(O, r'^fxch'), x(R, r'^fxch'))
    f['fstp'] = (x(O, r'^fst'), x(R, r'^fst'))
    f['stk'] = (sum(1 for _, t in O if STK.search(t) and not t.startswith('lea')), sum(1 for _, t in R if STK.search(t) and not t.startswith('lea')))
    f['push'] = (x(O, r'^push '), x(R, r'^push '))
    f['leastk'] = (sum(1 for _, t in O if t.startswith('lea') and STK.search(t)), sum(1 for _, t in R if t.startswith('lea') and STK.search(t)))
    f['movs4'] = (copyruns(O), copyruns(R))
    f['nO'], f['nR'] = len(O), len(R)
    return f


def norm(t):
    t = DS.base(t)
    t = DS.STACK.sub('[S]', t)
    t = DS.REGRE.sub('R', t)
    t = re.sub(r'\[R \+ R\*\d\]|\[R\*\d \+ R\]|\[R \+ R\]', '[R+R]', t)
    t = re.sub(r'\[R [-+] (0x[0-9a-f]+|\d+)\]', '[R+N]', t)
    t = DS.IMM.sub('N', t)
    return t


def extra_items(e, ad):
    """net one-side-only normalised instructions of the function's EXTRA / CALL-INLINE / SPILL / OTHER sites"""
    sites = DS.sites_of(e, ad)
    c = collections.Counter()
    for s in sites:
        if s['cls'] not in ('EXTRA', 'CALL-INLINE', 'SPILL', 'OTHER'):
            continue
        o = collections.Counter(norm(x) for x in DS.strip_pad(s['O']) if not DS.isjump(x))
        r = collections.Counter(norm(x) for x in DS.strip_pad(s['R']) if not DS.isjump(x))
        for k, v in (o - r).items():
            c['orig+ ' + k] += v
        for k, v in (r - o).items():
            c['ours+ ' + k] += v
    return c


MOVEONLY = re.compile(r'^(mov R, R|mov R, dword ptr \[S\]|mov dword ptr \[S\], R|mov R, byte ptr \[S\]|mov byte ptr \[S\], R|'
                      r'push R|pop R|xchg R, R|lea R, \[S\]|push dword ptr \[S\]|mov dword ptr \[S\], N|'
                      r'(add|sub) esp, N|fld dword ptr \[S\]|fstp dword ptr \[S\]|fst dword ptr \[S\]|fxch.*|fld st\(N\)|fstp st\(N\)|ret.*|leave)$')


def compute_delta(e):
    """whole-function net difference of normalised instructions, split into moves/spills/stack (allocation-shaped) and
    everything else (computation: arithmetic, compares, member/global loads and stores, calls, x87 arithmetic).
    -> (alloc_items Counter, comp_items Counter) with keys 'orig+ X' / 'ours+ X'"""
    O, R = side_lines(e)
    o = collections.Counter(norm(t) for _, t in O if not DS.isjump(t))
    r = collections.Counter(norm(t) for _, t in R if not DS.isjump(t))
    al, cp = collections.Counter(), collections.Counter()
    for side, d in (('orig+ ', o - r), ('ours+ ', r - o)):
        for k, v in d.items():
            (al if MOVEONLY.match(k) else cp)[side + k] += v
    return al, cp


def verdict(cp, al):
    """ALLOC = the computation is identical, only moves/spills/stack slots differ (register allocation knock-on);
    SHAPE = net computation differs (source shape); MIXED = a little of both"""
    n = sum(cp.values())
    if n <= 2:
        return 'ALLOC'
    # a member/global reload vs a register-kept value is computation-neutral: one 'mov R, [R+N]' each way
    ld = sum(v for k, v in cp.items() if re.search(r'^(orig|ours)\+ mov R, (dword|word|byte) ptr \[(R\+N|R|SYM|R\+R)\]$', k))
    if n - ld <= 2:
        return 'RELOAD'
    # only x87 instructions differ: operand order (X16 ties) or fp-stack residency (X6 / X20 double locals, resident fields)
    nx = sum(v for k, v in cp.items() if k.split('+ ', 1)[1].startswith('f'))
    if n - nx <= 2:
        return 'X87ONLY'
    return 'SHAPE' if n >= 6 else 'MIXED'


def motifs(cp):
    """named recurring shapes in the net computation delta (cp: Counter of 'orig+ X' / 'ours+ X')"""
    def n(side, rx):
        return sum(v for k, v in cp.items() if k.startswith(side + '+ ') and re.match(rx, k[len(side) + 2:]))
    M = []
    a, b = n('orig', r'^f\w+ st\(N\)'), n('ours', r'^f\w+ dword ptr \[S\]$')
    if min(a, b) >= 1:
        M.append('X87-ORIG-KEEPS-ST(i)-OURS-RELOADS-TEMP')   # original keeps a value on the fp stack, we spill/reload a float temp
    a, b = n('ours', r'^f\w+ st\(N\)'), n('orig', r'^f\w+ dword ptr \[S\]$')
    if min(a, b) >= 1:
        M.append('X87-OURS-KEEPS-ST(i)-ORIG-RELOADS-TEMP')
    a, b = n('orig', r'^fld dword ptr \[(R|R\+N|SYM)\]'), n('ours', r'^f(mul|add) dword ptr \[(R|R\+N|SYM)\]')
    c, d = n('ours', r'^fld dword ptr \[(R|R\+N|SYM)\]'), n('orig', r'^f(mul|add) dword ptr \[(R|R\+N|SYM)\]')
    if min(a, b) >= 1 and min(c, d) >= 1:
        M.append('X87-COMMUTED-OPERANDS')
    a, b = n('orig', r'^(mov (dword|word|byte) ptr \[[^\]]+\], N|push N)$'), n('ours', r'^(mov (dword|word|byte) ptr \[[^\]]+\], R|push R)$')
    if a >= 2 and b >= 2:
        M.append('ORIG-IMMEDIATES-OURS-REG-CONSTANT')
    a, b = n('ours', r'^(mov (dword|word|byte) ptr \[[^\]]+\], N|push N)$'), n('orig', r'^(mov (dword|word|byte) ptr \[[^\]]+\], R|push R)$')
    if a >= 2 and b >= 0 and n('ours', r'^push N$') >= 2:
        M.append('OURS-PUSH-IMMEDIATES')
    if n('orig', r'^add R, N$') >= 2 and n('ours', r'^lea R, \[R\+N\]$') >= 1 or n('ours', r'^add R, N$') >= 2 and n('orig', r'^lea R, \[R\+N\]$') >= 1:
        M.append('POINTER-STEP-VS-INDEXED')
    if n('orig', r'^movsx|^movzx') + n('ours', r'^movsx|^movzx') >= 2 or n('orig', r'^(cmp|test) (byte|word) ptr') and n('ours', r'^mov R, (byte|word) ptr'):
        M.append('WIDTH-OR-SIGNEDNESS')
    if n('orig', r'^set|^sbb|^neg') + n('ours', r'^set|^sbb|^neg') >= 2:
        M.append('BOOL-FORM')
    if n('ours', r'^xor R, R$') - n('orig', r'^xor R, R$') >= 2 or n('orig', r'^xor R, R$') - n('ours', r'^xor R, R$') >= 2:
        M.append('ZEROING-DELTA')
    if n('orig', r'^(inc|dec) R$') >= 1 and n('ours', r'^(add|sub) R, R$|^(inc|dec) R$') >= 1 and n('orig', r'^(inc|dec) R$') != n('ours', r'^(inc|dec) R$'):
        M.append('COUNTER-FORM')
    if n('orig', r'^mov R, (dword|word|byte) ptr \[(R|R\+N)\]$') - n('ours', r'^mov R, (dword|word|byte) ptr \[(R|R\+N)\]$') >= 3:
        M.append('ORIG-MORE-MEMBER-LOADS')
    if n('ours', r'^mov R, (dword|word|byte) ptr \[(R|R\+N)\]$') - n('orig', r'^mov R, (dword|word|byte) ptr \[(R|R\+N)\]$') >= 3:
        M.append('OURS-MORE-MEMBER-LOADS')
    return M


def keys(f, unit, cp=None):
    K = ['MOTIF ' + m for m in motifs(cp or collections.Counter())]
    for t in f['orig_calls']:
        K.append('ORIG-CALLS ' + t)
    for t in f['ours_calls']:
        K.append('OURS-CALLS ' + t)
    if f['eh'][0] != f['eh'][1]:
        K.append('EH-ONE-SIDE %s' % ('orig' if f['eh'][0] > f['eh'][1] else 'ours'))
    if f['rep'][0] != f['rep'][1]:
        K.append('REP-DELTA %s' % ('orig-more' if f['rep'][0] > f['rep'][1] else 'ours-more'))
    if f['backedge'][0] != f['backedge'][1]:
        K.append('BACKEDGE-DELTA %s' % ('orig-more' if f['backedge'][0] > f['backedge'][1] else 'ours-more'))
    a, b = f['frame']
    if a != b:
        K.append('FRAME-DELTA %s' % ('orig-bigger' if (a or 0) > (b or 0) else 'ours-bigger'))
    if abs(f['x87'][0] - f['x87'][1]) >= 4:
        K.append('X87-DELTA %s' % ('orig-more' if f['x87'][0] > f['x87'][1] else 'ours-more'))
    if abs(f['ninsn']) >= 8:
        K.append('INSN-DELTA %s' % ('orig-longer' if f['ninsn'] > 0 else 'ours-longer'))
    if f['vcalls'][0] != f['vcalls'][1]:
        K.append('VCALL-DELTA')
    if f['movs4'][0] != f['movs4'][1]:
        K.append('COPYRUN-DELTA %s' % ('orig-more' if f['movs4'][0] > f['movs4'][1] else 'ours-more'))
    if abs(f['stk'][0] - f['stk'][1]) >= 4:
        K.append('STACK-ACCESS-DELTA %s' % ('orig-more' if f['stk'][0] > f['stk'][1] else 'ours-more'))
    if f['leastk'][0] != f['leastk'][1]:
        K.append('LEA-STACK-DELTA %s' % ('orig-more' if f['leastk'][0] > f['leastk'][1] else 'ours-more'))
    K.append('UNIT ' + unit)
    return K


def fmt(f):
    def c(C):
        return ','.join('%s%s' % (k, '' if v == 1 else 'x%d' % v) for k, v in sorted(C.items())) or '-'
    p = lambda t: '%s/%s' % t
    return ('dI=%+d nO/nR=%d/%d origcalls=[%s] ourscalls=[%s] vcall=%s rep=%s back=%s frame=%s csave=%s eh=%s x87=%s fxch=%s stk=%s push=%s leastk=%s copyrun=%s'
            % (f['ninsn'], f['nO'], f['nR'], c(f['orig_calls']), c(f['ours_calls']), p(f['vcalls']), p(f['rep']), p(f['backedge']),
               p(tuple('%s' % (hex(x) if x is not None else '-') for x in f['frame'])), p(f['csave']), p(f['eh']), p(f['x87']), p(f['fxch']),
               p(f['stk']), p(f['push']), p(f['leastk']), p(f['movs4'])))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--json', default=os.path.join(builddir.default(), 'reccmp.json'))
    ap.add_argument('--tsv')
    ap.add_argument('--patterns', action='store_true', help='rank normalised one-side instructions of the EXTRA-like sites')
    ap.add_argument('--verdicts', action='store_true', help='ALLOC / RELOAD / MIXED / SHAPE per function from the net computation delta')
    ap.add_argument('--min', type=int, default=2, help='smallest cluster to print')
    ap.add_argument('--top', type=int, default=60)
    a = ap.parse_args()
    sh = DS.shared()
    js = json.load(open(a.json, encoding='utf-8'))
    bd = os.path.dirname(a.json)
    ope = PE(os.path.join(sh, 'iso', 'install', 'LEGO Racers 2.exe'))
    rpe = PE(os.path.join(bd, 'LEGORacers2.exe'))
    o2n, r2n = load_names(js, os.path.join(bd, 'LEGORacers2.map'))
    lib = {int(r['address'], 16) for r in csv.DictReader(open(os.path.join(sh, 'notes', 'library_functions.csv')))}
    sizes = {int(r['address'], 16): int(r['size']) for r in csv.DictReader(open(os.path.join(HERE, 'orig_sizes.csv')))}
    um = DS.unit_map()
    want = {int(x, 16) for x in a.addrs}
    rows = []
    for e, ad, size in DS.population(js, lib, sizes):
        if want and ad not in want:
            continue
        sites, cs = DS.analyse(e, ad)
        dom = DS.dominant(cs)
        if not want and not a.all and not (dom == 'EXTRA' or len(cs) >= 12):
            continue
        f = features(e, ope, rpe, o2n, r2n)
        unit = um.get('%06x' % ad, '?')
        ub = size * (1 - float(e['matching']))
        cnt = collections.Counter(c['cls'] for c in cs)
        rows.append(dict(addr=ad, name=e['name'], unit=unit, size=size, score=100 * float(e['matching']), ub=ub, col=len(cs),
                         dom=dom, nextra=cnt['EXTRA'], ncall=cnt['CALL-INLINE'], f=f, keys=keys(f, unit), items=extra_items(e, ad)))
        al, cp = compute_delta(e)
        rows[-1].update(al=al, cp=cp, verdict=verdict(cp, al), keys=keys(f, unit, cp))
        rows[-1]['keys'].append('VERDICT ' + rows[-1]['verdict'])
    if a.verdicts:
        vc = collections.Counter()
        vb = collections.Counter()
        for r in rows:
            vc[r['verdict']] += 1
            vb[r['verdict']] += r['ub']
        for k in vc:
            print('%-7s %3d functions %6.0f unmatched bytes' % (k, vc[k], vb[k]))
        for r in sorted(rows, key=lambda r: -r['ub']):
            print('0x%x %-34s %-20s %5d %6.2f ub=%4.0f %s ncomp=%d nalloc=%d | %s' % (
                r['addr'], r['name'][:34], r['unit'][:20], r['size'], r['score'], r['ub'], r['verdict'], sum(r['cp'].values()),
                sum(r['al'].values()), ', '.join('%s x%d' % (k, v) for k, v in r['cp'].most_common(6))))
        return
    if a.patterns:
        pf = collections.defaultdict(list)
        for r in rows:
            for k, v in r['items'].items():
                pf[k].append((r, v))
        print('normalised one-side instructions in EXTRA/CALL-INLINE/SPILL/OTHER sites: item, functions, occurrences, top members')
        for k, mem in sorted(pf.items(), key=lambda kv: (-len(kv[1]), -sum(v for _, v in kv[1])))[:a.top]:
            print('%-52s %3d %4d  %s' % (k[:52], len(mem), sum(v for _, v in mem),
                                        ' '.join('0x%x' % r['addr'] for r, _ in sorted(mem, key=lambda x: -x[1])[:8])))
        return
    if want:
        for r in rows:
            print('0x%x %s %s %d %.2f%% col=%d dom=%s EXTRA=%d CALL-INLINE=%d ub=%.0f' % (r['addr'], r['name'], r['unit'], r['size'], r['score'],
                                                                                         r['col'], r['dom'], r['nextra'], r['ncall'], r['ub']))
            print('   ' + fmt(r['f']))
            print('   keys: ' + '; '.join(r['keys']))
        return
    print('%d functions, %.0f unmatched bytes' % (len(rows), sum(r['ub'] for r in rows)))
    cl = collections.defaultdict(list)
    for r in rows:
        for k in r['keys']:
            cl[k].append(r)
    rank = sorted(cl.items(), key=lambda kv: (-len(kv[1]), -sum(r['ub'] for r in kv[1])))
    print('\n## clusters (key, functions, unmatched bytes, members)')
    shown = 0
    for k, mem in rank:
        if len(mem) < a.min or shown >= a.top:
            continue
        shown += 1
        print('%-70s %3d %6.0f  %s' % (k[:70], len(mem), sum(r['ub'] for r in mem),
                                      ' '.join('0x%x' % r['addr'] for r in sorted(mem, key=lambda r: -r['ub'])[:12])))
    if a.tsv:
        with open(a.tsv, 'w', encoding='utf-8', newline='') as fh:
            w = csv.writer(fh, delimiter='\t')
            w.writerow(['addr', 'name', 'unit', 'size', 'score', 'unmatched', 'collapsed', 'dominant', 'extra_sites', 'features', 'keys'])
            for r in sorted(rows, key=lambda r: -r['ub']):
                w.writerow(['0x%x' % r['addr'], r['name'], r['unit'], r['size'], '%.2f' % r['score'], '%.0f' % r['ub'], r['col'], r['dom'],
                            r['nextra'], fmt(r['f']), '; '.join(r['keys'])])


if __name__ == '__main__':
    main()
