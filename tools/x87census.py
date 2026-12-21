#!/usr/bin/env python
"""x87census.py - sort the x87 residue of functions into concrete mechanisms (x87c).

  python tools/x87census.py 0xADDR [...] [-v]        # per function: hunks with mechanism + both x87 sequences
  python tools/x87census.py --list FILE [--tsv OUT]  # many functions; summary table mechanism -> rows / bytes

Reads the last build (tools/cmp.sh) like shapeclass.py and takes the instructions shapeclass assigns to `x87`.
Those are grouped into hunks (runs that are close in either listing); each hunk gets ONE mechanism, the first
test that fires in this order:
  SLOT        aligned x87 instruction, only the frame displacement differs (frame layout, not x87)
  MOVE        a deleted chunk reappears as an inserted chunk elsewhere (statement / sub-expression order)
  BLOCK       a chunk of 12+ x87 instructions on one side (block placement / large restructuring)
  LOADORDER   same instructions and operands, other pairing: which operand is the fld and which the fop (X16 order)
  FTOL        _ftol call / fistp / fild differs
  COMPARE     fcom/fcomp/fucom/fnstsw/test ah/sahf differs
  PRECISION   qword (double) operand on one side only
  SPILL       a float stored to / loaded from the stack frame on one side only (spill vs keep on the x87 stack)
  DUP         fld st(N) on one side, a memory reload on the other (reuse on the stack vs re-load: CSE / named temp)
  CONST       fld1/fldz or a (FLOAT) constant on one side, other operand on the other
  STORE       fst vs fstp (+ fstp st(0) / fld) - store-and-keep vs store-and-pop
  FXCH        only the number / place of fxch differs
  REVERSE     same instructions up to the reverse forms (fsub/fsubr, fdiv/fdivr, ...p) - operand order of - and /
  ORDER       same multiset (or a one-sided chunk whose operands all reappear one-sided on the other side) of instructions in another order (operand order of + and *, statement order)
  ADDR        same mnemonics, memory operands differ only in base register / scale (address register choice)
  OPERAND     same mnemonics, other memory operands (which field / which side is loaded first)
  EXPR        the instruction multisets differ otherwise (different expression tree: more / fewer loads or ops)
Leads for research, not verdicts.
"""
import argparse
import json
import os
import re
import sys
import lr2paths
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
import shapeclass as SC  # noqa: E402

MECHS = ('BLOCK', 'MOVE', 'SLOT', 'FTOL', 'COMPARE', 'PRECISION', 'SPILL', 'DUP', 'CONST', 'STORE', 'FXCH', 'REVERSE', 'ORDER', 'ADDR',
         'OPERAND', 'EXPR')
REV = {'fsubr': 'fsub', 'fdivr': 'fdiv', 'fsubrp': 'fsubp', 'fdivrp': 'fdivp'}
FRAME = re.compile(r'\[(esp|ebp)[^\]]*\]')
BASE = re.compile(r'\[[^\]]*\]')


def mn(t):
    return t.split(' ', 1)[0]


def isx(t):
    return t[:1] == 'f' or '_ftol' in t or t.startswith(('test ah', 'sahf'))


def norm_addr(t):
    """memory operand with registers abstracted -> compares offsets only"""
    return re.sub(r'\b(e[a-ds][xip]|e[sd]i|ebp|esp)\b', 'R', t)


def mech(O, R):
    so, sr = ' '.join(O), ' '.join(R)
    for pat, name in ((r'_ftol|fistp|fild', 'FTOL'), (r'fcom|fucom|fnstsw|test ah|sahf|ftst', 'COMPARE'),
                      (r'qword', 'PRECISION')):
        if len(re.findall(pat, so)) != len(re.findall(pat, sr)):
            return name
    def opnd(t):
        return key(t[len(mn(t)):].strip())
    if Counter(mn(t) for t in O) == Counter(mn(t) for t in R) and \
            Counter(opnd(t) for t in O) == Counter(opnd(t) for t in R) and \
            Counter(key(t) for t in O) != Counter(key(t) for t in R):
        return 'LOADORDER'
    fo = [t for t in O if FRAME.search(t) and mn(t) in ('fstp', 'fst')]
    fr = [t for t in R if FRAME.search(t) and mn(t) in ('fstp', 'fst')]
    if len(fo) != len(fr):
        return 'SPILL'
    do = sum(1 for t in O if re.match(r'fld st\(\d\)', t))
    dr = sum(1 for t in R if re.match(r'fld st\(\d\)', t))
    if do != dr:
        return 'DUP'
    co = sum(1 for t in O if mn(t) in ('fld1', 'fldz') or '(FLOAT)' in t)
    cr = sum(1 for t in R if mn(t) in ('fld1', 'fldz') or '(FLOAT)' in t)
    if co != cr:
        return 'CONST'
    if Counter(mn(t) for t in O if mn(t) in ('fst', 'fstp')) != Counter(mn(t) for t in R if mn(t) in ('fst', 'fstp')):
        return 'STORE'
    nfo = [t for t in O if mn(t) != 'fxch']
    nfr = [t for t in R if mn(t) != 'fxch']
    if len(nfo) != len(O) or len(nfr) != len(R):
        if [norm_addr(t) for t in nfo] == [norm_addr(t) for t in nfr]:
            return 'FXCH'
    def rv(t):
        m = mn(t)
        return REV.get(m, m) + t[len(m):]
    if Counter(mn(t) for t in nfo) != Counter(mn(t) for t in nfr) and \
            Counter(REV.get(mn(t), mn(t)) for t in nfo) == Counter(REV.get(mn(t), mn(t)) for t in nfr):
        return 'REVERSE'
    if Counter(norm_addr(t) for t in nfo) == Counter(norm_addr(t) for t in nfr):
        if [norm_addr(t) for t in nfo] == [norm_addr(t) for t in nfr]:
            return 'ADDR'
        return 'ORDER'
    if Counter(norm_addr(rv(t)) for t in nfo) == Counter(norm_addr(rv(t)) for t in nfr):
        return 'REVERSE'
    if [mn(t) for t in nfo] == [mn(t) for t in nfr]:
        return 'OPERAND'
    if Counter(mn(t) for t in nfo) == Counter(mn(t) for t in nfr):
        return 'OPERAND'
    if len(nfo) != len(O) or len(nfr) != len(R):
        if Counter(norm_addr(t) for t in nfo) == Counter(norm_addr(t) for t in nfr):
            return 'FXCH'
    return 'EXPR'


SLOT = re.compile(r'\[(esp|ebp)[^\]]*\]')


def key(t):
    """registers and frame displacements abstracted"""
    return norm_addr(SLOT.sub('[S]', t))


def single(O, R):
    """pure insert / delete chunk"""
    X = O or R
    s = ' '.join(X)
    if re.search(r'_ftol|fistp|fild', s):
        return 'FTOL'
    if re.search(r'fcom|fucom|fnstsw|test ah|sahf|ftst', s):
        return 'COMPARE'
    if all(FRAME.search(t) or mn(t) == 'fxch' for t in X):
        return 'SPILL'
    if all(mn(t) == 'fxch' for t in X):
        return 'FXCH'
    if all(re.match(r'fld st|fstp st|fst ', t) or mn(t) == 'fxch' for t in X):
        return 'DUP'
    if all(mn(t) in ('fst', 'fstp') for t in X):
        return 'STORE'
    if any(mn(t) in ('fld1', 'fldz') or '(FLOAT)' in t for t in X) and len(X) <= 2:
        return 'CONST'
    return 'EXPR'


def _split(idx, txt, END):
    cur = []
    for k in idx:
        cur.append(k)
        t = txt(k)
        if mn(t) in END and not t.startswith('fstp st'):
            yield cur
            cur = []
    if cur:
        yield cur


def reloads(raw):
    """store-then-reload pairs: `fstp/fst [M]` and a later x87 read of the same non-frame [M] within 12 x87 instrs
    (each component of a member Vector stored and read back in the next statement = no x87 forwarding)"""
    xs = [t for t in raw if isx(t)]
    n = 0
    for k, t in enumerate(xs):
        if mn(t) in ('fstp', 'fst') and '[' in t and (os.environ.get('X87_FRAME') or not FRAME.search(t)):
            m = BASE.search(t).group(0)
            for u in xs[k + 1:k + 13]:
                if m in u and mn(u) in ('fstp', 'fst'):
                    break
                if m in u:
                    n += 1
                    break
    return n


def hunks(det, o, r):
    """x87-only streams of both listings, aligned on abstracted text; each non-equal chunk -> mechanism.
    A deleted chunk whose text reappears as an inserted chunk (or vice versa) is MOVE."""
    import difflib
    oi = [k for k in range(o.n) if isx(o.raw[k])]
    ri = [k for k in range(r.n) if isx(r.raw[k])]
    ok = [key(o.raw[k]) for k in oi]
    rk = [key(r.raw[k]) for k in ri]
    sm = difflib.SequenceMatcher(None, ok, rk, autojunk=False)
    res = []
    chunks = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            for a_, b_ in zip(range(i1, i2), range(j1, j2)):
                ta, tb = o.raw[oi[a_]], r.raw[ri[b_]]
                if ta != tb:
                    m = 'SLOT' if SLOT.sub('[S]', ta) == SLOT.sub('[S]', tb) else 'ADDR'
                    res.append((m, o.size[oi[a_]], o.addr[oi[a_]], [ta], [tb]))
            continue
        chunks.append([tag, i1, i2, j1, j2])
    # statement-level move detection: split every chunk side into statements (ending at a store / compare),
    # a statement whose abstracted text is also an unmatched statement of the other side somewhere = MOVE
    END = ('fstp', 'fst', 'fcomp', 'fcom', 'fistp')
    def split(idx, raw, keys):
        st, cur = [], []
        for k in idx:
            cur.append(k)
            if mn(raw[k]) in END and not raw[k].startswith('fstp st'):
                st.append(cur); cur = []
        if cur:
            st.append(cur)
        return st
    pool_r = Counter()
    so, sr = [], []
    for c in chunks:
        tag, i1, i2, j1, j2 = c
        so.append(split(range(i1, i2), [o.raw[oi[k]] for k in range(o.n and len(oi))], ok) if False else
                  [list(g) for g in _split(list(range(i1, i2)), lambda k: o.raw[oi[k]], END)])
        sr.append([list(g) for g in _split(list(range(j1, j2)), lambda k: r.raw[ri[k]], END)])
        for g in sr[-1]:
            pool_r[tuple(rk[k] for k in g)] += 1
    pool_o = Counter(tuple(ok[k] for k in g) for gs in so for g in gs)
    # whole-function statement counts: a statement with the same count on both sides only moved
    allo = Counter(tuple(ok[k] for k in g) for g in _split(list(range(len(oi))), lambda k: o.raw[oi[k]], END))
    allr = Counter(tuple(rk[k] for k in g) for g in _split(list(range(len(ri))), lambda k: r.raw[ri[k]], END))
    for t_, n_ in allo.items():
        if len(t_) >= 2 and allr.get(t_) == n_:
            pool_r[t_] += 99
            pool_o[t_] += 99
    for n_, c in enumerate(chunks):
        tag, i1, i2, j1, j2 = c
        mo = [g for g in so[n_] if len(g) >= 2 and pool_r[tuple(ok[k] for k in g)] > 0]
        for g in mo:
            pool_r[tuple(ok[k] for k in g)] -= 1
        mr = [g for g in sr[n_] if len(g) >= 2 and pool_o[tuple(rk[k] for k in g)] > 0]
        for g in mr:
            pool_o[tuple(rk[k] for k in g)] -= 1
        if mo:
            res.append(('MOVE', sum(o.size[oi[k]] for g in mo for k in g), o.addr[oi[mo[0][0]]],
                        [o.raw[oi[k]] for g in mo for k in g], []))
        drop_o = {k for g in mo for k in g}
        drop_r = {k for g in mr for k in g}
        oo = [k for k in range(i1, i2) if k not in drop_o]
        rr = [k for k in range(j1, j2) if k not in drop_r]
        if not oo and not rr:
            continue
        O = [o.raw[oi[k]] for k in oo]
        R = [r.raw[ri[k]] for k in rr]
        w = sum(o.size[oi[k]] for k in oo) or sum(r.size[ri[k]] for k in rr)
        site = o.addr[oi[oo[0]]] if oo else (o.addr[oi[i1 - 1]] if i1 > 0 else None)
        if max(len(O), len(R)) >= 12:
            m = 'BLOCK'
        elif O and R:
            m = mech(O, R)
        else:
            m = single(O, R)
        res.append((m, w, site, O, R))
    # one-sided EXPR chunks whose memory operands all occur in the other side's one-sided chunks: the same terms
    # in another order (sum term order / statement order split by the aligner) -> ORDER
    MEM = re.compile(r'\[[^\]]*\]')
    def ops(X):
        return Counter(key(x) for t in X for x in MEM.findall(t))
    po, pr = Counter(), Counter()
    for m, w, site, O, R in res:
        if m == 'EXPR' and not R:
            po += ops(O)
        if m == 'EXPR' and not O:
            pr += ops(R)
    out = []
    for m, w, site, O, R in res:
        if m == 'EXPR' and (not O or not R):
            mine = ops(O or R)
            other = pr if O else po
            if mine and all(other[k] >= v for k, v in mine.items()):
                m = 'ORDER'
        out.append((m, w, site, O, R))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--list')
    ap.add_argument('--tsv')
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--reload', action='store_true', help='list rows where the original reloads stored members more often')
    a = ap.parse_args()
    addrs = [int(x, 16) for x in a.addrs]
    if a.list:
        for line in open(a.list):
            m = re.search(r'0x[0-9a-fA-F]+', line)
            if m:
                addrs.append(int(m.group(0), 16))
    import fscore
    import c2replay as C
    from permuter import coff
    sc = C.Score()
    units, objs = {}, {}
    srcdir = os.path.join(ROOT, 'src')
    for n in lr2paths.src_names(srcdir=srcdir):
        if n.endswith(('.cpp', '.c')):
            for m in fscore.ANN.findall(open(lr2paths.srcfile(n, srcdir), errors='replace').read()):
                units.setdefault(int(m, 16), n)
    tot = defaultdict(lambda: [0, 0.0, None])
    rowsby = defaultdict(set)
    tsv = open(a.tsv, 'w') if a.tsv else None
    for ad in addrs:
        unit = units.get(ad)
        if not unit:
            continue
        bo = sc.sc.base_obj(unit)
        if unit not in objs:
            objs[unit] = coff.Obj(bo) if os.path.exists(bo) else None
        r = sc.sc.score(ad, unit, bo, objs[unit]) if objs[unit] is not None else None
        if r is None or r.get('result') is None:
            continue
        d = r['result'].diff
        w, sites, det = SC.classify(d.orig_inst, d.recomp_inst)
        o, n = SC.Side(d.orig_inst), SC.Side(d.recomp_inst)
        if a.reload:
            ro, rr = reloads(o.raw), reloads(n.raw)
            if ro != rr or not a.list:
                print('RELOAD 0x%x %s orig %d ours %d' % (ad, unit, ro, rr))
            continue
        hs = hunks(det, o, n)
        # scale hunk weights to shapeclass's x87 bytes
        xb = w.get('x87', 0)
        hw = sum(h[1] for h in hs) or 1
        per = Counter()
        for m, hb, site, O, R in hs:
            b = hb
            per[m] += b
            t = tot[m]
            t[1] += b
            if t[2] is None or b > t[2][0]:
                t[2] = (b, '0x%x' % ad, '0x%x' % site if site else '-', O[:8], R[:8])
            rowsby[m].add(ad)
            if tsv:
                tsv.write('0x%x\t%s\t%s\t%.1f\t%s\t%s\t%s\n' % (ad, unit, m, b, '0x%x' % site if site else '-',
                                                             ' ; '.join(O[:10]), ' ; '.join(R[:10])))
        if a.v or not a.list:
            print('0x%x %s score=%.2f x87=%.1f  %s' % (ad, unit, 100 * r['ratio'], xb,
                                                      ' '.join('%s:%.0f' % kv for kv in per.most_common())))
            if a.v:
                for m, hb, site, O, R in hs:
                    print('  %-9s %s' % (m, '0x%x' % site if site else '-'))
                    print('      orig: %s' % ' ; '.join(O[:10]))
                    print('      ours: %s' % ' ; '.join(R[:10]))
    if len(addrs) > 1:
        print('\n| mechanism | rows | bytes | largest example |')
        print('|---|---|---|---|')
        for m in sorted(tot, key=lambda k: -tot[k][1]):
            b, ex = tot[m][1], tot[m][2]
            print('| %s | %d | %.0f | %s @%s (%.0f) |' % (m, len(rowsby[m]), b, ex[1], ex[2], ex[0]))
    return 0


if __name__ == '__main__':
    sys.exit(main())
