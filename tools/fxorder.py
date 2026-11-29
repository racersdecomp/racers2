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


SYMDEF = re.compile(r'sym#([0-9a-f]+)\s+(local|param\(first\)|param|field|other \w+)\s+(.*)$')
OPND = re.compile(r'(sym#([0-9a-f]+)\(([^)]*)\)|\[?tmp#[0-9a-f]+[^ ]*|const)\s+([0-9a-f]{8})')
GLOBAL_POOL_FIRST = 0x20     # ids 0x01-0x1f: the function's first 31 own symbols; 0x20-0x3f: globals / statics it references


def parse_ids(lines):
    """creation list -> {id: (kind, name, is_global, is_float, order)}; later owners of a recycled id overwrite earlier ones
    only when the earlier one was freed (we keep the FIRST owner: phase A symbols are the ones that decide)"""
    ids = {}
    for n, x in enumerate(lines):
        if ' vs ' in x or ' free ' in x:
            continue
        m = SYMDEF.search(x)
        if not m:
            continue
        i = int(m.group(1), 16)
        kind, rest = m.group(2), m.group(3).strip()
        name = rest.split()[0] if rest else '?'
        base = None
        pm = re.search(r'piece of sym#([0-9a-f]+)', rest)
        if pm:
            base = int(pm.group(1), 16)
        glob = (kind == 'local' and 'frame+' in rest and not name.startswith('_this')) and (name.startswith('?') or i >= GLOBAL_POOL_FIRST)
        if base is not None and base in ids:
            glob = ids[base][2]
        ids.setdefault(i, (kind, name, glob, ' flt' in rest or ':flt' in rest, n))
    return ids


def short(nm):
    nm = re.sub(r'^\?([A-Za-z0-9_]+)@@[^+]*', r'\1', nm)
    return nm.lstrip('_')


def parse_cmp(x):
    """-> None or [(text, id or None, name, key)] * 2, first_index, tag"""
    if ' vs ' not in x or '->' not in x:
        return None
    left, right = x.split('->', 1)
    ops = [(m.group(1), int(m.group(2), 16) if m.group(2) else None, m.group(3) or m.group(1), int(m.group(4), 16)) for m in OPND.finditer(left)]
    if len(ops) != 2:
        return None
    first = 0 if ops[0][3] >= ops[1][3] else 1
    tag = re.search(r'\[([a-z-]+(?:, [^\]]*)?)\]', right)
    return ops, first, (tag.group(1) if tag else '')


def pool(i, ids):
    if i is None:
        return 'temp'
    k = ids.get(i)
    if k and k[2]:
        return 'GLOBAL'
    if i < GLOBAL_POOL_FIRST:
        return 'LOCAL-EARLY'
    return 'LOCAL-LATE'


def one(a, addr):
    js = load_json(a.json)
    e = next((x for x in js['data'] if x.get('type') == 1 and int(x['address'], 16) == addr), None)
    if not e:
        print('0x%x: not in %s' % (addr, a.json))
        return 1
    unit = a.unit or diffsites.unit_map().get('%06x' % addr)
    print('== 0x%x %s (%s) %.2f%%' % (addr, e.get('name', '?'), unit, float(e['matching']) * 100))
    sites = diffsites.sites_of(e, addr)
    want = []
    for s in sites:
        k = site_kind(s['O'], s['R'])
        if not k:
            continue
        print('site +0x%x %s: %s' % (s['off'], k[0], k[1]))
        if a.v or k[0] in ('SWAP-MEM', 'RESIDENT'):
            print('     orig: ' + '; '.join(x.replace('dword ptr ', '') for x in s['O']))
            print('     ours: ' + '; '.join(x.replace('dword ptr ', '') for x in s['R']))
        if k[0] in ('SWAP-MEM', 'RESIDENT'):
            want.append(s)
    print('other sites: %d' % sum(1 for s in sites if not site_kind(s['O'], s['R'])))
    if not unit or unit == '?':
        print('no unit known: pass --unit')
        return 1
    txt = tiepredict(unit, addr, a.src)
    lines = txt.splitlines()
    ids = parse_ids(lines)
    cmps = []
    for x in lines:
        c = parse_cmp(x)
        if c and 'pre-opt' not in x:
            cmps.append(c)
    nloc = sum(1 for i in ids if i < GLOBAL_POOL_FIRST)
    print('-- symbols: %d ids below 0x20 (the first local pool: full at 31), %d global / static ids' % (nloc, sum(1 for i in ids.values() if i[2])))
    print('-- operand compares decided by symbol ids (%d):' % len(cmps))
    seen = set()
    rows = []
    for ops, first, tag in cmps:
        key = tuple((o[0], o[3]) for o in ops)
        if key in seen:
            continue
        seen.add(key)
        fl = any(o[1] is not None and ids.get(o[1], (0, 0, 0, False))[3] for o in ops) or any('flt' in o[2] for o in ops)
        A, B = ops[first], ops[1 - first]
        pa, pb = pool(A[1], ids), pool(B[1], ids)
        rows.append((A, B, pa, pb, fl, tag))
        if fl or a.v:
            print('   loads %-28s (%s%s) before %-28s (%s%s)  [%s]' % (
                short(A[2])[:28], pa, ' #%x' % A[1] if A[1] is not None else '', short(B[2])[:28], pb,
                ' #%x' % B[1] if B[1] is not None else '', tag[:12]))
    print('-- predictions for the order sites:')
    said = 0
    for s in want:
        names = set(re.findall(r'\[([A-Za-z_][A-Za-z0-9_]*)(?:\+\d+)? \((?:DATA|OFFSET)\)\]', ' '.join(s['O'] + s['R'])))
        lo = next((x for x in s['O'] if diffsites.mn(x) == 'fld'), '')
        for nm in names:
            orig_global_first = nm in lo
            for A, B, pa, pb, fl, tag in rows:
                if nm not in A[2] and nm not in B[2]:
                    continue
                ours_global_first = nm in A[2]
                other = B if ours_global_first else A
                po = pb if ours_global_first else pa
                oid = other[1]
                if ours_global_first == orig_global_first:
                    continue
                said += 1
                if not orig_global_first:
                    need = (GLOBAL_POOL_FIRST - oid) if oid is not None and oid < GLOBAL_POOL_FIRST else None
                    print('   +0x%x: original loads `%s` BEFORE the global `%s`; ours numbers it #%s (%s).' % (
                        s['off'], short(other[2]), nm, '%x' % oid if oid is not None else '?', po))
                    print('        (a) `%s` is a LITERAL in the source if it is a constant (a literal never loads before a variable): FX-N3a' % nm)
                    if need:
                        print('        (b) or %d more own symbol(s) are numbered before `%s` (pool boundary 0x1f -> next block): an earlier '
                              'block / switch case in source order, a separate counter, a named local: FX-N3b' % (need, short(other[2])))
                else:
                    print('   +0x%x: original loads the global `%s` BEFORE `%s`; ours numbers that operand #%s (%s).' % (
                        s['off'], nm, short(other[2]), '%x' % oid if oid is not None else '?', po))
                    if po == 'LOCAL-LATE':
                        over = sum(1 for i in ids if i < GLOBAL_POOL_FIRST)
                        print('        `%s` must be among the function\'s first 31 own symbols (first pool %d/31 used): reference it '
                              'earlier (statement / case order, declaration with initialiser), use fewer symbols before it, or write '
                              'it in the caller\'s own text if it is a symbol of an inline expansion: FX-N3b' % (short(other[2]), over))
                    elif po == 'temp' or oid is None:
                        print('        ours has no symbol there (literal / temporary): the source names a variable or constant global: FX-N3a')
    if not said:
        print('   (no global-vs-local site resolved by name; read the compare list against the sites above: the operand the '
              'original loads first must get the LARGER id among same-pool symbols = be referenced LATER (FX-N1 / N2))')
    if a.probe:
        probe(a, addr, unit)
    if a.raw:
        print(txt)
    return 0


def probe(a, addr, unit):
    """symbol-count probe: k dead locals at the top of the function (each shifts every later own id by one)"""
    src = a.src or os.path.join(ROOT, 'src', unit)
    text = open(src, encoding='utf-8', errors='replace').read()
    m = re.search(r'//\s*FUNCTION:\s*LEGORACERS2\s+0x0*%x\b[^\n]*\n' % addr, text)
    if not m:
        print('probe: annotation not found')
        return
    q = re.compile(r'\n\{\r?\n').search(text, m.end())
    old = text[m.start():q.end()]
    if text.count(old) != 1:
        print('probe: function head not unique')
        return
    ks = [1, 2, 3, 4, 6, 8, 12, 16, 24, 31]
    d = os.path.join(builddir.default(), 'scratch-fxorder')
    os.makedirs(d, exist_ok=True)
    spec = os.path.join(d, 'probe_%x.py' % addr)
    with open(spec, 'w', encoding='utf-8', newline='') as f:
        f.write('OLD = %r\nVARIANTS = {\n' % old)
        for k in ks:
            f.write("    'pad%d': [(OLD, OLD + %r)],\n" % (k, '\t' + ' '.join('int fxpad%d = 0;' % j for j in range(k)) + '\n'))
        f.write('}\n')
    cmd = [sys.executable, os.path.join(HERE, 'fscore.py'), '0x%x' % addr, '--variant', spec]
    if a.src:
        cmd += ['--src', a.src, '--unit', unit]
    pr = subprocess.run(cmd, capture_output=True, text=True, errors='replace', cwd=ROOT)
    if not getattr(a, 'quiet', False):
        print('-- probe (k dead locals first; a score change = a pool-boundary / id-parity dependence, not a patch):')
    res = {}
    for x in (pr.stdout + pr.stderr).splitlines():
        m2 = re.match(r'^(base|pad\d+)\s+0x[0-9a-f]+\s+([0-9.]+)%', x)
        if m2:
            res[m2.group(1)] = float(m2.group(2))
            if not a.quiet:
                print('   ' + x.strip())
    return res


def probe_list(a):
    um = diffsites.unit_map()
    addrs = [int(x.split()[0], 16) for x in open(a.probe_list) if x.strip().startswith('0x')]
    for ad in addrs:
        unit = um.get('%06x' % ad)
        if not unit:
            continue
        a.quiet = True
        r = probe(a, ad, unit) or {}
        base = r.get('base')
        if base is None:
            print('0x%06x %s: no base score' % (ad, unit), flush=True)
            continue
        ch = ['%s=%.2f' % (k, v) for k, v in r.items() if k != 'base' and abs(v - base) > 0.005]
        best = max(r.values())
        print('0x%06x %-24s base %.2f best %.2f %s %s' % (ad, unit, base, best, 'GAIN' if best > base + 0.005 else ('moves' if ch else 'flat'),
                                                       ' '.join(ch)), flush=True)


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
    ap.add_argument('--probe-list', help='file of addresses (first column, e.g. the --tsv of --scan): symbol-count probe of each, one line per function')
    ap.add_argument('--quiet', action='store_true')
    ap.add_argument('--probe', action='store_true', help='score k dead locals at the top of the function (symbol-count probe)')
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--json', default=os.path.join(builddir.default(), 'reccmp.json'))
    a = ap.parse_args()
    if a.scan:
        return scan(a)
    if a.probe_list:
        return probe_list(a)
    rc = 0
    for x in a.addrs:
        rc |= one(a, int(x, 16)) or 0
    return rc


if __name__ == '__main__':
    sys.exit(main())
