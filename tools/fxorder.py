#!/usr/bin/env python
"""fxorder.py - x87 operand order as a prediction (fx4; rules X16, fx3 FX-N1 / FX-N2, fx4 FX-N3..).

  python tools/fxorder.py --scan [--tsv OUT] [--min 0] [--all-sites]
        every non-exact game function of the last build (build/reccmp.json) whose diff has an x87 OPERAND-ORDER
        site: the same float memory operands on both sides in another order (`fld A; fmul B` vs `fld B; fmul A`),
        resident-vs-memory (`fld st(0); fmul [m]` vs `fld [m]; fmul st(1)`), or fxch / st(i) only. Ranked: rows
        whose WHOLE diff is such sites first (PURE), then by unmatched instruction lines.
  python tools/fxorder.py 0xADDR [--unit u.cpp] [--src FILE] [-v]
        one function: its x87 order sites, then every float operand compare c2 made for OUR source
        (tools/tiepredict.py --ids, real cl.exe under the logger), the symbols and ids behind each, which compare
        each site's operands belong to (matched by displacement), the id relation the ORIGINAL order needs, and the
        cheapest first-reference move that gives it (see LEVERS).
  python tools/fxorder.py 0xADDR --probe [--unit u.cpp]
        confirm by measurement: for each float symbol piece of the function, a variant that references it FIRST
        (a single-use local hoisted to the top of the function: `float fxp = <piece>;` + the first reading
        statement left alone is NOT code-neutral, so the probe only reports the SCORE: a gain says "this piece must
        be numbered earlier"; it is not a patch). Scored with tools/fscore.py.

How c2 decides (X16): the operand list of a commutative float tuple is sorted by key height<<24 | count<<16 | hash16,
larger first = loaded first. Same-shape operands tie on the high 16 bits; then
  * two direct symbol leaves (register candidates, pieces of a split local aggregate): the LATER-numbered symbol first;
  * [base+disp] operands: (disp + 7 + 0x100 * (id(base) << 5)) & 0xffff, so id(base) & 7, then disp;
  * a resident x87 value against a memory piece: also the symbol ids (FX-N1).
User symbols are numbered at their first PLAIN reference in the IL stream (references inside inline members and
whole-struct copies do not number an aggregate's pieces).

LEVERS (cheapest first; all leave the differing statement's own code alone):
  L-HOIST   a single-use float local for one term, declared before the statement (`float nx = n.m_x * d->m_x;`):
            forward-substituted, but numbers the pieces it reads in declaration order (FX-N2)
  L-EMBED   the scalar defined inside its first use (`v.m_x *= (s = e);`): s numbered just before the pieces (FX-N1)
  L-MEMBER  earlier plain component statements <-> inline members (Set / operator+= / operator*=): moves the ids of
            the pieces past / before the scalar (FX-N1)
  L-DECL    an initialised declaration counts as a reference: move the declaration with its initialiser
  L-ORDER   swap two independent earlier statements that first reference the two symbols
"""
import argparse
import collections
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import builddir  # noqa: E402
import diffsites  # noqa: E402

MEM = re.compile(r'\[[^\]]*\]')
COMM = ('fmul', 'fadd', 'fmulp', 'faddp', 'fld', 'fsub', 'fsubr', 'fsubp', 'fsubrp', 'fdiv', 'fdivr', 'fcom', 'fcomp')


def isx87(t):
    m = diffsites.mn(t)
    return m.startswith('f') and m != 'fwait'


def memop(t):
    m = MEM.search(t)
    if not m:
        return None
    s = m.group(0)
    s = re.sub(r'\b(esp|ebp)( [-+] (?:0x[0-9a-f]+|\d+))?', 'FRAME', s)   # slot numbers move: compare by shape only
    return s


def site_kind(O, R):
    """-> None or (kind, detail). kinds: SWAP-MEM, RESIDENT, FXCH, SPILL-POINT"""
    O = diffsites.strip_pad(O)
    R = diffsites.strip_pad(R)
    if not O or not R or not all(isx87(x) for x in O + R):
        return None
    mo = [memop(x) for x in O if memop(x)]
    mr = [memop(x) for x in R if memop(x)]
    no = [diffsites.mn(x) for x in O]
    nr = [diffsites.mn(x) for x in R]
    if sorted(mo) == sorted(mr) and mo:
        lo = [memop(x) for x in O if diffsites.mn(x) == 'fld' and memop(x)]
        lr = [memop(x) for x in R if diffsites.mn(x) == 'fld' and memop(x)]
        st_o = any('st(' in x for x in O)
        st_r = any('st(' in x for x in R)
        if mo != mr and sorted(no) == sorted(nr) and lo != lr:
            return 'SWAP-MEM', 'orig loads %s, ours %s' % (' '.join(lo) or '-', ' '.join(lr) or '-')
        if lo != lr or (st_o != st_r):
            return 'RESIDENT', 'orig loads %s, ours %s' % (' '.join(lo) or 'st', ' '.join(lr) or 'st')
        if mo != mr:
            return 'SWAP-MEM', 'same loads, ops in another order'
        if any(m == 'fxch' for m in no + nr) or no != nr:
            return 'FXCH', 'stack order only'
        return None
    if not mo and not mr:
        return 'FXCH', 'stack order only'
    so = sorted(m for x, m in ((x, memop(x)) for x in O) if m and diffsites.mn(x) in ('fstp', 'fst'))
    sr = sorted(m for x, m in ((x, memop(x)) for x in R) if m and diffsites.mn(x) in ('fstp', 'fst'))
    if so != sr or len(O) != len(R):
        return 'SPILL-POINT', 'store / reload point differs'
    return None


def load_json(path):
    return json.load(open(path, encoding='utf-8', errors='replace'))


def scan(a):
    js = load_json(a.json)
    try:
        um = {int(k, 16): v for k, v in diffsites.unit_map().items()}
    except Exception:
        um = {}
    rows = []
    for e in js['data']:
        if e.get('type') != 1 or e.get('library'):
            continue
        ad = int(e['address'], 16)
        if not (diffsites.LO <= ad < diffsites.HI) or float(e['matching']) >= 1.0:
            continue
        sites = diffsites.sites_of(e, ad)
        if not sites:
            continue
        ks = [(s, site_kind(s['O'], s['R'])) for s in sites]
        hit = [(s, k) for s, k in ks if k and (a.all_sites or k[0] in ('SWAP-MEM', 'RESIDENT'))]
        if not hit:
            continue
        x87n = sum(1 for s, k in ks if k)
        other = len(sites) - x87n
        lines = sum(s['n'] for s in sites)
        cnt = collections.Counter(k[0] for s, k in ks if k)
        rows.append((other != 0, lines, ad, um.get(ad, '?'), float(e['matching']) * 100, cnt, other, hit))
    rows.sort(key=lambda r: (r[0], r[1]))
    out = []
    print('addr      unit                      score  PURE lines  SWAP RESID FXCH SPILLPT other  first site')
    for imp, lines, ad, unit, sc, cnt, other, hit in rows:
        if sc < a.min:
            continue
        s, k = hit[0]
        print('0x%06x  %-24s %6.2f  %-4s %5d  %4d %5d %4d %7d %5d  +0x%x %s' % (
            ad, unit[:24], sc, 'no' if imp else 'PURE', lines, cnt['SWAP-MEM'], cnt['RESIDENT'], cnt['FXCH'], cnt['SPILL-POINT'],
            other, s['off'], k[1][:70]))
        if a.sites:
            for s2, k2 in hit:
                tag = 'CONST ' if any('(DATA)' in x or '(FLOAT)' in x or '(OFFSET)' in x for x in s2['O'] + s2['R']) else ''
                print('      +0x%x %s %s%s | orig: %s | ours: %s' % (s2['off'], k2[0], tag, k2[1][:60], '; '.join(s2['O'])[:110],
                                                                 '; '.join(s2['R'])[:110]))
        out.append('\t'.join(str(x) for x in ('0x%06x' % ad, unit, '%.2f' % sc, 'PURE' if not imp else '', lines, cnt['SWAP-MEM'],
                                              cnt['RESIDENT'], cnt['FXCH'], cnt['SPILL-POINT'], other)))
    print('%d functions with an x87 operand-order site (%d PURE)' % (len(rows), sum(1 for r in rows if not r[0])))
    if a.tsv:
        with open(a.tsv, 'w') as f:
            f.write('addr\tunit\tscore\tpure\tlines\tswap\tresident\tfxch\tspillpt\tother\n' + '\n'.join(out) + '\n')


# ------------------------------------------------------------------ one function
CMP = re.compile(r'sym#([0-9a-f]+)\(([^)]*)\)')
DISP = re.compile(r'[-+] (0x[0-9a-f]+|\d+)\]')


def disp_of(m):
    d = DISP.search(m or '')
    if not d:
        return 0
    return int(d.group(1), 0)


def tiepredict(unit, addr, src=None):
    cmd = [sys.executable, os.path.join(HERE, 'tiepredict.py'), src or os.path.join(ROOT, 'src', unit), '--fn', '0x%x' % addr, '--ids']
    p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', cwd=ROOT)
    return p.stdout + p.stderr


def one(a, addr):
    js = load_json(a.json)
    e = next((x for x in js['data'] if x.get('type') == 1 and int(x['address'], 16) == addr), None)
    if not e:
        print('0x%x: not in %s' % (addr, a.json))
        return 1
    unit = a.unit or diffsites.unit_map().get("%06x" % addr)
    print('== 0x%x %s (%s) %.2f%%' % (addr, e.get('name', '?'), unit, float(e['matching']) * 100))
    sites = diffsites.sites_of(e, addr)
    want = []
    for s in sites:
        k = site_kind(s['O'], s['R'])
        if not k:
            continue
        print('site +0x%x %s: %s' % (s['off'], k[0], k[1]))
        if a.v:
            for x in s['O']:
                print('     - ' + x)
            for x in s['R']:
                print('     + ' + x)
        if k[0] in ('SWAP-MEM', 'RESIDENT'):
            lo = [x for x in s['O'] if diffsites.mn(x) == 'fld']
            lr = [x for x in s['R'] if diffsites.mn(x) == 'fld']
            want.append((s['off'], k[0], lo[0] if lo else '', lr[0] if lr else ''))
    print('other sites: %d' % sum(1 for s in sites if not site_kind(s['O'], s['R'])))
    if not unit or unit == '?':
        print('no unit known: pass --unit')
        return 1
    txt = tiepredict(unit, addr, a.src)
    lines = txt.splitlines()
    made = [x for x in lines if 'sym#' in x and (' flt' in x or ':flt' in x) and ' vs ' not in x]
    cmps = [x for x in lines if ' vs ' in x]
    fl = [x for x in cmps if 'flt' in x or re.search(r'\bf(mul|add)|float|R4|R8', x)]
    print('-- float symbols / pieces in creation order (%d)' % len(made))
    for x in made:
        print('   ' + x.strip()[:150])
    print('-- operand compares that involve a float symbol (%d of %d)' % (len(fl), len(cmps)))
    for x in fl:
        print('   ' + x.strip()[:230])
    print('-- needed (original loads first):')
    for off, kind, lo, lr in want:
        d_o, d_r = disp_of(memop(lo) or ''), disp_of(memop(lr) or '')
        cand = [x for x in fl if ('%+d' % d_o) in x or ('0x%x' % d_o) in x or (':%d' % d_o) in x or ('+%d:' % d_o) in x]
        print('   +0x%x %s: orig `%s`, ours `%s` -> %d candidate compare(s)' % (off, kind, lo, lr, len(cand)))
        for x in cand[:4]:
            ids = CMP.findall(x)
            if len(ids) >= 2:
                (i1, n1), (i2, n2) = ids[0], ids[1]
                print('      %s(#%s) vs %s(#%s): the order flips when their first references swap' % (n1, i1, n2, i2))
                print('      levers: L-HOIST a single-use float local reading `%s` before the first reference of `%s` (or the '
                      'reverse); L-EMBED / L-MEMBER when one of them is a scalar local' % (n2.split('+')[0], n1.split('+')[0]))
    if a.raw:
        print(txt)
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--scan', action='store_true')
    ap.add_argument('--all-sites', action='store_true', help='--scan: also rows that only have FXCH / SPILL-POINT sites')
    ap.add_argument('--tsv')
    ap.add_argument('--sites', action='store_true', help='--scan: print every order site (CONST = a global / literal operand)')
    ap.add_argument('--min', type=float, default=0.0)
    ap.add_argument('--unit')
    ap.add_argument('--src')
    ap.add_argument('--raw', action='store_true')
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--json', default=os.path.join(builddir.default(), 'reccmp.json'))
    a = ap.parse_args()
    if a.scan:
        return scan(a)
    rc = 0
    for x in a.addrs:
        rc |= one(a, int(x, 16)) or 0
    return rc


if __name__ == '__main__':
    sys.exit(main())
