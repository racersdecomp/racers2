#!/usr/bin/env python
"""tieshift.py - which id SHIFT flips an x87 operand-order hash tie (x16r1, rules X16 / X17 / X64).

  python tools/tieshift.py 0xADDR [--unit u.cpp] [--src FILE] [--top 8] [-v]

The order of two same-shape operands of a commutative x87 op is decided by hash16 of the rank key (X16):
  [tmp#X+d] -> d + 7 + (X & 3) << 14      [sym#Y+d] -> d + 7 + (Y & 7) << 13
  tmp#X leaf -> X << 6 (16 bits)          sym#Y leaf -> Y << 5 (16 bits)       (larger = loaded first)
Optimizer temp ids are value-numbering misses in walk order (X17), so adding / removing DISTINCT values in the source
before a point shifts every later temp id by the same amount; adding / removing a user symbol (a referenced local,
an inline-expansion symbol) shifts the later user ids.
This tool
  1. finds the SWAP-MEM sites of the function (fxorder / diffsites: `fld A; fmul B` orig vs `fld B; fmul A` ours),
  2. runs tiepredict --temps --ids on our source and maps every site to the operand compare(s) with the same two
     displacements (a [tmp+0] operand is resolved through its address temp `+(sym#Y, d)`),
  3. treats every other hash-decided compare as "must keep" and searches shift plans:
       T(a@p)        a more temps (mod 4) from temp #p on
       T(a@p,b@q)    two such steps
       U(c@y)        c more user ids (mod 8) from sym #y on (whole-id leaves: exact)
       T+U           one of each
     scoring each plan by (sites fixed, kept compares broken).
A plan is a TARGET, not a source edit: pick a construct that adds / removes that many distinct values just before the
named temp's expression (X17 lever list; `tiepredict --temps --plain` diffs two variants to count what a construct
added). Expression-operand compares (`expr(op ..)`) are held fixed (their hash sums operand hashes; listed as such).
"""
import argparse
import collections
import os
import re
import subprocess
import sys
import lr2paths

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import fxorder  # noqa: E402
import diffsites  # noqa: E402

OP = re.compile(r'(\[[^\]]*\]|expr\(op [0-9a-f]+\)|sym#[0-9a-f]+(?:\([^)]*\))?|tmp#[0-9a-f]+|const)\s+([0-9a-f]{8})')
TDEF = re.compile(r't#([0-9a-f]+) \(temp #(\d+), id&3=\d\): (.*?)\s+\[([a-z:-]+)\]')
ADDR = re.compile(r'^\+\(sym#([0-9a-f]+)(?:\([^)]*\))?, (\d+)\)$')


def parse_op(txt):
    """-> dict(kind, id, disp)  kind: tmem smem tleaf sleaf other"""
    m = re.match(r'\[(tmp|sym)#([0-9a-f]+)(?:\([^)]*\))?\+0x([0-9a-f]+)\]$', txt)
    if m:
        return dict(kind=m.group(1)[0] + 'mem', id=int(m.group(2), 16), disp=int(m.group(3), 16), txt=txt)
    m = re.match(r'(tmp|sym)#([0-9a-f]+)', txt)
    if m and not txt.startswith('['):
        return dict(kind=m.group(1)[0] + 'leaf', id=int(m.group(2), 16), disp=None, txt=txt)
    return dict(kind='other', id=None, disp=None, txt=txt)


def low16(o, tid, uid):
    k = o['kind']
    if k == 'tmem':
        return (o['disp'] + 7 + ((tid & 3) << 14)) & 0xffff
    if k == 'smem':
        return (o['disp'] + 7 + ((uid & 7) << 13)) & 0xffff
    if k == 'tleaf':
        return (tid << 6) & 0xffff
    if k == 'sleaf':
        return (uid << 5) & 0xffff
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr')
    ap.add_argument('--unit')
    ap.add_argument('--src')
    ap.add_argument('--top', type=int, default=8)
    ap.add_argument('--json', default=os.path.join(fxorder.builddir.default(), 'reccmp.json'))
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    addr = int(a.addr, 16)
    js = fxorder.load_json(a.json)
    e = next((x for x in js['data'] if x.get('type') == 1 and int(x['address'], 16) == addr), None)
    if not e:
        print('0x%x not in %s' % (addr, a.json))
        return 1
    unit = a.unit or diffsites.unit_map().get('%06x' % addr)
    print('== 0x%x %s (%s) %.2f%%' % (addr, e.get('name', '?'), unit, float(e['matching']) * 100))
    sites = []
    for s in diffsites.sites_of(e, addr):
        k = fxorder.site_kind(s['O'], s['R'])
        if not k or k[0] != 'SWAP-MEM':
            continue
        lo = [x for x in s['O'] if diffsites.mn(x) == 'fld']
        lr = [x for x in s['R'] if diffsites.mn(x) == 'fld']
        if not lo or not lr:
            continue
        mo, mr = fxorder.MEM.search(lo[0]).group(0), fxorder.MEM.search(lr[0]).group(0)
        dO, dR = fxorder.disp_of(mo), fxorder.disp_of(mr)
        rO, rR = re.search(r'\[(\w+)', mo).group(1), re.search(r'\[(\w+)', mr).group(1)
        sites.append((s['off'], (rR, dR), (rO, dO), '; '.join(x.replace('dword ptr ', '') for x in s['O'])))
    cmd = [sys.executable, os.path.join(HERE, 'tiepredict.py'), a.src or lr2paths.srcfile(unit), '--fn', '0x%x' % addr,
           '--temps', '--ids']
    txt = subprocess.run(cmd, capture_output=True, text=True, errors='replace', cwd=ROOT).stdout
    temps = {}
    for m in TDEF.finditer(txt):
        temps[int(m.group(1), 16)] = (int(m.group(2)), m.group(3), m.group(4))
    cmps = []
    seen = set()
    for x in txt.splitlines():
        if ' vs ' not in x or '->' not in x or 'pre-opt' in x:
            continue
        ops = OP.findall(x.split('->', 1)[0])
        if len(ops) != 2:
            continue
        A, B = parse_op(ops[0][0]), parse_op(ops[1][0])
        kA, kB = int(ops[0][1], 16), int(ops[1][1], 16)
        if kA >> 16 != kB >> 16:
            continue
        key = (A['txt'], B['txt'])
        if key in seen:
            continue
        seen.add(key)
        ok = True
        for o, k in ((A, kA), (B, kB)):
            o['key'] = k
            lv = low16(o, o['id'] or 0, o['id'] or 0)
            o['model'] = lv is not None and lv == (k & 0xffff)
            o['n'] = temps.get(o['id'], (None,))[0] if o['kind'][0] == 't' else None
            o['eff'] = None
            if o['kind'] == 'smem':
                o['eff'] = (o['id'], o['disp'])
            elif o['kind'] == 'tmem' and o['id'] in temps:
                am = ADDR.match(temps[o['id']][1])
                o['eff'] = (int(am.group(1), 16), int(am.group(2)) + o['disp']) if am else ('t', o['disp'])
            ok = ok and o['model']
        cmps.append(dict(A=A, B=B, first=0 if kA >= kB else 1, fixed=not ok, want=None, site=None))
    # map sites: a site operand [reg+d] is [base+disp] with reg / offset unknown per base symbol: vote the bindings
    cand = []
    votes = collections.Counter()
    for off, R, O, desc in sites:
        for c in cmps:
            W, L = (c['A'], c['B']) if c['first'] == 0 else (c['B'], c['A'])
            if not (W['eff'] and L['eff']) or W['eff'][0] == 't' or L['eff'][0] == 't':
                continue
            bw = (W['eff'][0], R[0], R[1] - W['eff'][1])
            bl = (L['eff'][0], O[0], O[1] - L['eff'][1])
            if bw[2] < 0 or bl[2] < 0 or (bw[0] == bl[0] and bw[1:] != bl[1:]):
                continue
            cand.append((off, c, bw, bl))
    # backtracking: per site one binding pair (or none), bindings consistent both ways; most sites, fewest bases
    offs = [s[0] for s in sites]
    opts = {o: sorted({(bw, bl) for o2, c, bw, bl in cand if o2 == o})[:6] for o in offs}   # cap: big functions
    offs = offs[:10]
    sols = []
    # evidence: `fld X; f(mul|add) Y` pairs of OUR listing (tiepredict's u.asm) as ((reg, disp), (reg, disp))
    pairs = set()
    lm = re.search(r'^log: (.*)log\.txt', txt, re.M)
    fn = next((x.split()[0] for x in txt.splitlines() if ' vs ' in x), None)
    if lm and fn and os.path.exists(os.path.join(lm.group(1).strip(), 'u.asm')):
        asm = open(os.path.join(lm.group(1).strip(), 'u.asm'), errors='replace').read()
        pm = re.search('^' + re.escape(fn) + r'\S*\s+PROC', asm, re.M)   # tiepredict truncates the name column
        i0 = pm.start() if pm else -1
        body = asm[i0:asm.find('ENDP', i0)].splitlines() if i0 >= 0 else []
        body = [x.strip() for x in body if x.strip() and not x.strip().startswith(';')]

        def rd(x):
            m = re.search(r'\[(e\w\w)([+-]\d+)?\]', x)
            return (m.group(1), int(m.group(2) or 0)) if m and '$' not in x else None
        for x, y in zip(body, body[1:]):
            if x.startswith('fld') and re.match(r'f(mul|add)\s', y) and rd(x) and rd(y):
                pairs.add((rd(x), rd(y)))

    def evidence(bind):
        n = 0
        for c in cmps:
            W, L = (c['A'], c['B']) if c['first'] == 0 else (c['B'], c['A'])
            if W['eff'] and L['eff'] and W['eff'][0] in bind and L['eff'][0] in bind:
                rw, ow = bind[W['eff'][0]]
                rl, ol = bind[L['eff'][0]]
                n += ((rw, ow + W['eff'][1]), (rl, ol + L['eff'][1])) in pairs
        return n

    def dfs(i, bind, n):
        if i == len(offs):
            sols.append((n, evidence(bind), -len(bind), dict(bind)))
            return
        for pair in opts[offs[i]]:
            nb = dict(bind)
            good = True
            for b, r, o in pair:
                if nb.get(b, (r, o)) != (r, o) or any(v == (r, o) and k != b for k, v in nb.items()):
                    good = False
                    break
                nb[b] = (r, o)
            if good:
                dfs(i + 1, nb, n + 1)
        dfs(i + 1, bind, n)
    dfs(0, {}, 0)
    sols.sort(key=lambda t: (t[0], t[1], t[2]), reverse=True)
    best = sols[0][3] if sols else {}
    if a.v:
        print('listing pairs %d (%s); top bindings:' % (len(pairs), fn))
        for t in sols[:4]:
            print('   sites %d evidence %d %s' % (t[0], t[1], t[3]))
    tops = [t[3] for t in sols if t[:3] == sols[0][:3]][:3] if sols else [{}]
    if len(tops) > 1:
        print('NOTE: %d bindings fit equally well (symmetric bases): plans for each below' % len(tops))
    for best in tops:
        for c in cmps:
            c['want'] = c['site'] = None
        regs = {v: k for k, v in best.items()}
        for off, R, O, desc in sites:
            hit = 0
            for o2, c, bw, bl in cand:
                if o2 == off and all(best.get(x[0]) == x[1:] and regs.get(x[1:]) == x[0] for x in (bw, bl)):
                    c['want'] = 1 - c['first']
                    c['site'] = off
                    hit += 1
            print('site +0x%x orig %s : %d compare(s)%s' % (off, desc, hit, '' if hit else '  (no compare with these operands)'))
        print('bindings: ' + ', '.join('sym#%x=[%s+0x%x]' % (b, r, o) for b, (r, o) in sorted(best.items()) if regs.get((r, o)) == b))
        for c in cmps:
            if c['want'] is None:
                c['want'] = c['first']
        live = [c for c in cmps if not c['fixed']]
        tids = sorted({o['n'] for c in live for o in (c['A'], c['B']) if o['n'] is not None})
        uids = sorted({o['id'] for c in live for o in (c['A'], c['B']) if o['kind'][0] == 's'})
        if a.v:
            for c in cmps:
                print('  %s %-22s %08x vs %-22s %08x first=%d want=%d%s' % (
                    'S' if c['site'] is not None else ' ', c['A']['txt'], c['A']['key'], c['B']['txt'], c['B']['key'], c['first'],
                    c['want'], ' FIXED' if c['fixed'] else ''))

        def evaluate(ts, us):
            fixed = broken = 0
            for c in live:
                ks = []
                for o in (c['A'], c['B']):
                    tid = o['id'] + sum(v for p, v in ts if o['n'] is not None and o['n'] >= p) if o['kind'][0] == 't' else 0
                    uid = o['id'] + sum(v for p, v in us if o['id'] >= p) if o['kind'][0] == 's' else 0
                    ks.append(((o['key'] >> 16) << 16) | low16(o, tid, uid))
                f = 0 if ks[0] >= ks[1] else 1
                if c['site'] is not None:
                    fixed += f == c['want']
                elif f != c['want']:
                    broken += 1
            return fixed, broken

        nsite = len({c['site'] for c in live if c['site'] is not None})
        plans = []
        if len(tids) > 40:   # big function: step points near the site temps only
            stids = {o['n'] for c in live if c['site'] is not None for o in (c['A'], c['B']) if o['n'] is not None}
            tids = sorted(t for t in tids if any(abs(t - s) <= 8 for s in stids)) or tids[:40]
            uids = sorted({o['id'] for c in live if c['site'] is not None for o in (c['A'], c['B']) if o['kind'][0] == 's'}) or uids[:20]
        for i, p in enumerate(tids):
            for v in (1, 2, 3):
                plans.append(([(p, v)], []))
                for q in tids[i + 1:]:
                    for w in (1, 2, 3):
                        plans.append(([(p, v), (q, w)], []))
        for y in uids:
            for c in range(1, 8):
                plans.append(([], [(y, c)]))
                for p in tids:
                    for v in (1, 2, 3):
                        plans.append(([(p, v)], [(y, c)]))
        base = evaluate([], [])
        print('compares: %d hash-decided (%d held fixed: expr operands), site compares %d; now: sites right %d, kept broken %d' % (
            len(cmps), len(cmps) - len(live), sum(1 for c in live if c['site'] is not None), base[0], base[1]))
        res = []
        for ts, us in plans:
            f, b = evaluate(ts, us)
            res.append((-(f - b), b, len(ts) + len(us), ts, us, f))
        res.sort(key=lambda r: (r[0], r[1], r[2]))

        def tdesc(p):
            t = next((v for v in temps.values() if v[0] == p), None)
            return 'temp #%d %s [%s]' % (p, t[1][:40], t[2]) if t else 'temp #%d' % p
        print('best plans (score = site compares right - kept compares broken):')
        for r in res[:a.top]:
            s = ', '.join('T +%d from %s' % (v, tdesc(p)) for p, v in r[3])
            s += (', ' if r[3] and r[4] else '') + ', '.join('U +%d from sym#%x' % (v, y) for y, v in r[4])
            print('  sites %d/%d broken %d : %s' % (r[5], sum(1 for c in live if c['site'] is not None), r[1], s))
    return 0


if __name__ == '__main__':
    sys.exit(main())
