#!/usr/bin/env python
"""imulorder.py - which hash-decided operand compare is behind an INT (or any) commutative operand-order diff, and which
symbol / temp id shift flips it (im1, IMUL-OPERAND-ORDER; int-side companion of tools/tieshift.py).

  python tools/imulorder.py 0xADDR [--unit u.cpp] [--src FILE] [--jobs 2] [--max 30] [--all-kinds]

Why: c2 orders the operands of every commutative tuple (int AND float + * & | ^) with one comparator
(FUN_1070f6ae, rank key height<<24 | count<<16 | hash16; larger first; equal = list order). Between two same-shape
memory operands only hash16 decides (tiepredict docstring, X16):
  [tmp#X+d] -> d + 7 + (X & 3) << 14     [sym#Y+d] -> d + 7 + (Y & 7) << 13     tmp leaf X << 6, sym leaf Y << 5
The RNG `imul` (`m_seed * m_mul`: [tmp(&m_seed)+0] vs [sym(rnd)+0]) is the classic int case (G111).
tieshift maps listing sites to compares by register binding, which only works for x87 `fld/fop` pairs. This tool does
not guess: it FORCES each hash-decided compare the other way (tiepredict --poke at every comparator hit of the pair,
loser key := winner key + 1), compiles, and scores the forced object against the original with the normal scorer.
A compare whose flip raises the score is a site compare; flips that lower it are kept compares.

Scores here are LAYOUT-BLIND (imo1): a right flip that changes an instruction length moves jump distances, alignment
padding and switch-table offsets, and the plain scorer then ranks it below base (0x474e70: both wrong RNG draws read
`keep`). Jump targets are masked and padding / table lines dropped before the sequences are matched; the numbers are
therefore not fscore numbers (--layout restores the plain scorer).
A SITE compare that no small U / T shift can flip (two direct leaves such as vector pieces v+0 / w+0 order by their
FULL ids; expression temps are not modelled) is listed as UNPLANNABLE and left out of the plan search, which still has
to keep every `keep` compare.

Output per compare: base / forced score, the two operands with their ids, and the minimal id shifts that flip it:
  U+c  the user symbol's id + c (mod 8: c more referenced locals / inline symbols before it)
  T+v  the temp's id + v (mod 4: v more distinct values before the temp's expression; X17)
Then the combined plan check: every improving flip forced TOGETHER (one compile) = the score the id shifts would give if
no other compare moved. Realise the shift with natural source (named locals, declaration order, inline param temps per
INLINE-BIND-ORDER), then measure with fscore; the forced score is an upper bound, not a promise.
"""
import argparse
import difflib
import os
import re
import shutil
import subprocess
import sys
import lr2paths
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

OPND = re.compile(r'^(.*?) ([0-9a-f]{8}) vs (.*?) ([0-9a-f]{8})  -> (.*) first  \[(?:hash|shape)\]')
SHAPE = False      # --shape: also force mem-vs-mem SHAPE compares (set in main)
HITS = re.compile(r'^HITS (.*) \| (.*) : (.*)$')
LOG = re.compile(r'^log: (.*)$', re.M)
TDEF = re.compile(r't#([0-9a-f]+) \(temp #(\d+), id&3=\d\): (.*)$')


LAYOUT_LINE = re.compile(r'^(start \+ |nop$|mov edi, edi$|lea ecx, \[ecx\]$|int3$)')


def norm_line(text):
    """instruction text without source-line suffix and jump distance; None for padding / switch-table lines"""
    t = text.split('\t')[0].strip()
    if LAYOUT_LINE.match(t):
        return None
    return re.sub(r'^(j\w+) -?(0x)?[0-9a-f]+$', r'\1 X', t)


def layout_blind(res):
    """percent match of the two instruction lists of a reccmp result with layout-derived text removed"""
    d = res.diff
    a, b = ([n for n in (norm_line(x[1]) for x in side) if n is not None] for side in (d.orig_inst, d.recomp_inst))
    return 100.0 * difflib.SequenceMatcher(None, a, b, autojunk=False).ratio()


def unit_of(addr):
    import diffsites
    return diffsites.unit_map().get('%06x' % addr)


def tiepredict(src, addr, pokes=(), extra=()):
    cmd = [sys.executable, os.path.join(HERE, 'tiepredict.py'), src, '--fn', '0x%x' % addr, '--temps', '--ids', '--hits']
    cmd += list(extra)
    if SHAPE:
        cmd += ['--hits-shape']
    for p in pokes:
        cmd += ['--cmp-tok', p]
    r = subprocess.run(cmd, capture_output=True, text=True, errors='replace', cwd=ROOT, timeout=1800)
    txt = r.stdout
    m = LOG.search(txt)
    obj = None
    if m:
        d = os.path.dirname(m.group(1).strip())
        if os.path.exists(os.path.join(d, 'u.obj')):
            keep = os.path.join(ROOT, 'build', 'imulorder')
            os.makedirs(keep, exist_ok=True)
            obj = os.path.join(keep, '%x_%d_%s.obj' % (addr, os.getpid(), os.path.basename(d)))
            shutil.copy(os.path.join(d, 'u.obj'), obj)
    return txt, obj


def parse(txt):
    cmps, hits, temps = [], {}, {}
    for x in txt.splitlines():
        m = TDEF.search(x)
        if m:
            temps[int(m.group(1), 16)] = (int(m.group(2)), m.group(3).strip())
            continue
        m = HITS.match(x)
        if m:
            hits[(m.group(1).strip(), m.group(2).strip())] = [h.split(':') for h in m.group(3).split()]
            continue
        if ' vs ' in x and ('[hash]' in x or (SHAPE and '[shape]' in x and x[40:].strip().startswith('[')
                                              and ' vs [' in x)):
            body = x[40:].strip() if len(x) > 40 else x
            m = OPND.match(body)
            if m:
                cmps.append(dict(a=m.group(1).strip(), ka=int(m.group(2), 16), b=m.group(3).strip(),
                                 kb=int(m.group(4), 16), first=m.group(5)))
    return cmps, hits, temps


def flip_pokes(hl, slot=0):
    """every hit: make the operand that LOST at the last hit win (its key := other key + 1)"""
    last = hl[-1]
    hit, side, ke, kd = last[0], last[1], int(last[2], 16), int(last[3], 16)
    xfirst_last = (ke >= kd) == (side == 'A')        # was X (sorted-first text) first at the last hit?
    target_x = not xfirst_last
    # node-sticky: the operand nodes change registers between sorts (and after a force), so save the target node at
    # the pair's first hit (slot SLOT) and rewrite its key at every later comparator hit
    hit0, side0 = hl[0][0], hl[0][1]
    reg = 'ecx' if target_x == (side0 == 'A') else 'edx'
    other = 'edx' if reg == 'ecx' else 'ecx'
    top = max(max(int(h[2], 16), int(h[3], 16)) for h in hl) + 1
    t, o = 2 * slot, 2 * slot + 1          # slot pair: write only while the compare is exactly this pair (cTO)
    return ['s%d=%s@%s' % (t, reg, hit0), 's%d=%s@%s' % (o, other, hit0), 'w=c%d%d+0xc=%x' % (t, o, top)]


def ident(t):
    m = re.search(r'(tmp|sym)#([0-9a-f]+)', t)
    return (m.group(1), int(m.group(2), 16)) if m else (None, None)


def low16(t, key, idv):
    """recompute hash16 of operand text t with id idv (None if the shape is not modelled)"""
    m = re.match(r'\[(tmp|sym)#[0-9a-f]+(?:\([^)]*\))?\+0x([0-9a-f]+)\]$', t)
    if m:
        d = int(m.group(2), 16)
        return (d + 7 + ((idv & 3) << 14 if m.group(1) == 'tmp' else (idv & 7) << 13)) & 0xffff
    m = re.match(r'(tmp|sym)#[0-9a-f]+', t)
    if m:
        return (idv << 6 if m.group(1) == 'tmp' else idv << 5) & 0xffff
    return None


def shifts(c):
    """minimal U / T shifts of either operand that flip compare c (the other operand fixed)"""
    res = []
    first_is_a = c['ka'] >= c['kb']          # tie: list order, a (ecx side) stays first
    for side in ('a', 'b'):
        me, km = c[side], c['k' + side]
        kind, idv = ident(me)
        if kind is None or low16(me, km, idv) != (km & 0xffff):
            continue
        mod = 4 if kind == 'tmp' else 8
        for s in range(1, mod):
            nk = (km & 0xffff0000) | low16(me, km, idv + s)
            ka, kb = (nk, c['kb']) if side == 'a' else (c['ka'], nk)
            if (ka >= kb) != first_is_a:
                res.append('%s+%d(%s#%x)' % ('T' if kind == 'tmp' else 'U', s, kind, idv))
                break
    return res


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr')
    ap.add_argument('--unit')
    ap.add_argument('--src')
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--max', type=int, default=30)
    ap.add_argument('--all-kinds', action='store_true', help='also force compares with expr / const operands')
    ap.add_argument('--shape', action='store_true',
                    help='also force post-optimizer SHAPE compares between two memory operands (imr1: RMW `x = [p+d] OP x`, '
                         'd != 0: a height-1 address tree vs the leaf address temp of x, the hash never decides)')
    ap.add_argument('--pairs', type=int, default=0, metavar='N',
                    help='also force up to N PAIRS of memory-vs-memory compares together (sites whose single flip changes an '
                         'instruction length and mis-aligns the scorer)')
    ap.add_argument('--layout', action='store_true', help='score with the plain scorer (jump distances, padding, tables count)')
    ap.add_argument('--want', metavar='REGEX',
                    help='plan only the SITE compares whose operand text matches REGEX (e.g. "this" = the RNG draws); the '
                         'other SITEs are left free in the plan search')
    a = ap.parse_args()
    global SHAPE
    SHAPE = a.shape
    addr = int(a.addr, 16)
    unit = a.unit or unit_of(addr)
    src = a.src or lr2paths.srcfile(unit)
    import c2replay
    sc = c2replay.Score()

    def score(obj):
        if not obj:
            return None
        if a.layout:
            return sc.score(addr, unit, obj)
        r = sc.sc.score(addr, unit, obj)
        if r is None or r.get('result') is None:
            return None
        return layout_blind(r['result'])

    txt, obj0 = tiepredict(src, addr)
    cmps, hits, temps = parse(txt)
    base = score(obj0)
    print('== 0x%x %s: base (tiepredict compile) %.2f, %d hash compares, %d with hits' % (
        addr, unit, base if base is not None else -1, len(cmps), len(hits)))
    todo = []
    for c in cmps:
        key = tuple(sorted([c['a'], c['b']]))
        hl = hits.get(key)
        if not hl:
            continue
        if not a.all_kinds and ('expr(' in c['a'] + c['b'] or 'const' in c['a'] + c['b']):
            continue
        c['hits'] = hl
        todo.append(c)
    todo = todo[:a.max]

    def run(c):
        _, o = tiepredict(src, addr, flip_pokes(c['hits']))
        return score(o)
    with ThreadPoolExecutor(max(1, a.jobs)) as ex:
        res = list(ex.map(run, todo))
    good = []
    for c, r in zip(todo, res):
        d = (r - base) if (r is not None and base is not None) else None
        tag = 'SITE' if d and d > 0.001 else 'keep' if d and d < -0.001 else 'inert'
        if tag == 'SITE':
            good.append(c)
        print('%-5s %+6.2f  %s %08x vs %s %08x  first: %s  hits %d  flip by: %s' % (
            tag, d if d is not None else 0, c['a'], c['ka'], c['b'], c['kb'], c['first'][:30], len(c['hits']),
            ' or '.join(shifts(c)) or '(not modelled)'))
        for t in (c['a'], c['b']):
            k, i = ident(t)
            if k == 'tmp' and i in temps:
                print('        tmp#%x = temp #%d %s' % (i, temps[i][0], temps[i][1][:90]))
    if a.pairs:
        # a single flip that changes an instruction's LENGTH (imul [eax] vs [eax+0x10]) shifts the scorer's alignment
        # and can score below base even when the site is right: force pairs of memory-vs-memory compares together
        mm = [i for i, c in enumerate(todo) if c['a'].startswith('[') and c['b'].startswith('[')]
        prs = [(i, j) for k, i in enumerate(mm) for j in mm[k + 1:]][:a.pairs]

        def runp(ij):
            i, j = ij
            _, o = tiepredict(src, addr, flip_pokes(todo[i]['hits'], 0) + flip_pokes(todo[j]['hits'], 1))
            return score(o)
        with ThreadPoolExecutor(max(1, a.jobs)) as ex:
            pres = list(ex.map(runp, prs))
        for (i, j), r in zip(prs, pres):
            d = (r - base) if (r is not None and base is not None) else 0
            print('PAIR  %+6.2f  %s vs %s  +  %s vs %s' % (d, todo[i]['a'], todo[i]['b'], todo[j]['a'], todo[j]['b']))
            if d > 0.001:
                for k in (i, j):
                    res[k] = base + d          # treat both as SITE compares for the plan search
                    if todo[k] not in good:
                        good.append(todo[k])
    if len(good) > 1:
        pk = [p for i, c in enumerate(good[:5]) for p in flip_pokes(c['hits'], i)]
        _, o = tiepredict(src, addr, pk)
        r = score(o)
        print('ALL %d SITE flips together: %.2f' % (len(good), r if r is not None else -1))
    if good:
        plans(todo, res, base, temps, a.want)
    return 0


def plans(todo, res, base, temps, want=None):
    """joint id-shift plans: T(v@p) = v more temps from temp ordinal p on, U(c@y) = c more user ids from sym id y on.
    A plan must flip every SITE compare and keep every `keep` compare (inert ones are free)."""
    roles = []
    for c, r in zip(todo, res):
        d = (r - base) if (r is not None and base is not None) else 0
        role = 'site' if d > 0.001 else 'keep' if d < -0.001 else None
        if not role:
            continue
        ops = []
        for side in ('a', 'b'):
            kind, idv = ident(c[side])
            if kind is None or low16(c[side], c['k' + side], idv) != (c['k' + side] & 0xffff):
                ops = None
                break
            ordn = temps.get(idv, (None,))[0] if kind == 'tmp' else idv
            ops.append((c[side], c['k' + side], kind, idv, ordn))
        if role == 'site' and (not ops or not shifts(c)):
            kind = 'direct leaves, order = full ids' if ops else 'expression operand, not modelled'
            print('UNPLANNABLE (%s): %s vs %s' % (kind, c['a'], c['b']))
            continue
        if role == 'site' and want and not re.search(want, c['a'] + ' ' + c['b']):
            continue
        if ops:
            roles.append((role, ops, c['ka'] >= c['kb']))

    def ok(ts, us):
        for role, ops, a_first in roles:
            ks = []
            for t, k, kind, idv, ordn in ops:
                if kind == 'tmp':
                    nid = idv + sum(v for p, v in ts if ordn is not None and ordn >= p)
                else:
                    nid = idv + sum(v for y, v in us if idv >= y)
                ks.append((k & 0xffff0000) | low16(t, k, nid))
            if ((ks[0] >= ks[1]) != a_first) != (role == 'site'):
                return False
        return True
    tp = sorted({o[4] for _, ops, _ in roles for o in ops if o[2] == 'tmp' and o[4] is not None})
    up = sorted({o[3] for _, ops, _ in roles for o in ops if o[2] == 'sym'})
    cand = []
    for p in tp:
        for v in (1, 2, 3):
            cand.append(([(p, v)], []))
    for y in up:
        for c in range(1, 8):
            cand.append(([], [(y, c)]))
            for p in tp:
                for v in (1, 2, 3):
                    cand.append(([(p, v)], [(y, c)]))
    for i, p in enumerate(tp):
        for q in tp[i + 1:]:
            for v in (1, 2, 3):
                for w in (1, 2, 3):
                    cand.append(([(p, v), (q, w)], []))
    good = [x for x in cand if ok(*x)]
    if not good:        # no one-shift plan: two user-id shifts, then two user-id shifts and one temp shift
        two = [(y, c, z, e) for i, y in enumerate(up) for z in up[i + 1:] for c in range(1, 8) for e in range(1, 8)]
        good = [([], [(y, c), (z, e)]) for y, c, z, e in two if ok([], [(y, c), (z, e)])]
        if not good:
            good = [([(p, v)], [(y, c), (z, e)]) for p in tp for v in (1, 2, 3) for y, c, z, e in two
                    if ok([(p, v)], [(y, c), (z, e)])]
    good.sort(key=lambda x: (len(x[0]) + len(x[1]), x))
    print('id-shift plans fixing all %d SITE compares, keeping %d keep compares (%d found; T+v@#p = v more temps '
          '(mod 4) created before temp #p; U+c@y = c more user ids (mod 8) from sym id y on; -k = 4-k / 8-k):' % (
              sum(1 for r in roles if r[0] == 'site'), sum(1 for r in roles if r[0] == 'keep'), len(good)))
    for ts, us in good[:12]:
        print('   ' + ', '.join(['T+%d@#%d' % (v, p) for p, v in ts] + ['U+%d@sym#%x' % (c, y) for y, c in us]))


if __name__ == '__main__':
    sys.exit(main())
