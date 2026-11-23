#!/usr/bin/env python
"""pickwhy.py 0xADDR [--pick K --to REG [--ypick K2]] [--unit FILE.cpp] [--variant SPEC NAME] [--all] [--keep]
pickwhy.py --selftest | --selftest-full

deep1-pick (2026-11-23). Why does c2's global colouring give range X register R at pick K, where a forced
`pick K REG` (tools/c2replay.py force) gives the original's bytes?

One compile of the unit with the real cl.exe under the tiepredict breakpoint logger (the regwhatif.py breakpoint
set; work dir in build/work-pickwhy/tmp). The K-th hit of 0x10733101 inside the function is pick K, the same
count c2replay_force uses. Prints:
  - every pick of the function: K, round, range, priority, benefit, tie key, id, insertion seq, refs, blocks,
    available set, the score of esi/edi/ebx/ebp (and eax/ecx/edx when available), register taken;
  - for pick K: range X (the popped one) and Y = the range that, in our run, took REG later in the same round
    (preferably an interfering one); their per-block priority terms;
  - CLASS:
      a-tie   equal priority AND equal tie key: insertion order (range id / bucket order) decided
      a-key   equal priority, tie key decided (C1: later-block last definition wins)
      b       unequal priorities; prints the gap Y would need (and X's score row)
      c       X popped and Y popped in the order that the original also needs? no: X's own score row made it
              take R although REG was free and scored >= (preference / neighbour bonus decided)
      d       Y not found in the round / REG not available to X / other
    plus two replays of the round (regwhatif's model): Y moved directly before X (order hypothesis) and X given
    REG in our order (choice hypothesis); for each the registers of X and Y.
Known forced picks (Stage 4): built into KNOWN; --pick/--to override. The 0x46d3c0 / 0x50bea0 entries describe the
PRE-fix sources (b7d6c1d2~1): on the current tree those functions are at 100 and pick K is another range.
--unit FILE: compile FILE in place of the unit (keep the unit's file name; quoted includes still resolve from src/).
Self-test: deep1-pick's two closures on both sides of b7d6c1d2 (rebuilt from git): pre = a-key (equal priority,
the tie key decides the wrong way), post = b (the fix gives the original's range a higher priority).
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from collections import Counter

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-pickwhy')
os.makedirs(HERE, exist_ok=True)
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import tiepredict as tp      # noqa: E402
import regprio as rp         # noqa: E402
import regwhatif as rw       # noqa: E402

SCR = HERE
# addr: (forced pick K, register, Y = the later pick that flips in `force --trace`)  [M, deep1-pick 2026-11-23]
# 0x4b1fa0 dropped: Stage 4's `pick 6 edi` gives 85.09 on today's source (no single pick reaches 100)
KNOWN = {0x42c510: (3, 'ebp', 4), 0x45de20: (1, 'edi', 3), 0x447b20: (2, 'esi', 4),
         0x4fb080: (3, 'edi', 4), 0x4bd900: (1, 'edi', 8), 0x4819f0: (20, 'esi', 21), 0x50bea0: (2, 'esi', 3),
         0x46d3c0: (8, 'ebx', 9)}
REG = rp.REG
NUM = {v: k for k, v in REG.items()}
SHOW = [7, 8, 4, 6, 1, 2, 3]


def compile_unit(unit, variant=None):
    unit = os.path.abspath(unit)
    dbg = tp.build_dbg()
    base = os.path.join(SCR, 'tmp')
    os.makedirs(base, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='pw-', dir=base)
    src = unit
    if variant:
        ns = {}
        exec(open(variant[0], encoding='latin-1').read(), ns)
        text = open(unit, encoding='latin-1', newline='').read().replace('\r\n', '\n')
        hdr = {}
        for nm in list(ns.get('CHAIN', [])) + [variant[1]]:
            for e in ns['VARIANTS'][nm]:
                if len(e) == 3 and isinstance(e[0], str) and e[0].endswith('.h'):
                    # header edit (fscore form): the edited copy goes into tmp, which the unit copy includes first
                    # (quoted includes search the including file's directory first; a header included from ANOTHER
                    # header in src/ still sees src/)
                    h = hdr.get(e[0]) or open(os.path.join(ROOT, 'src', e[0]), encoding='latin-1',
                                               newline='').read().replace(chr(13) + chr(10), chr(10))
                    if e[1] not in h:
                        raise SystemExit('header text not found: %r' % e[1][:60])
                    hdr[e[0]] = h.replace(e[1], e[2], 1)
                    continue
                if e[0] not in text:
                    shutil.rmtree(tmp, ignore_errors=True)
                    raise SystemExit('variant text not found: %r' % e[0][:60])
                text = text.replace(e[0], e[1], e[2] if len(e) > 2 else 1)
        src = os.path.join(tmp, os.path.basename(unit))
        open(src, 'w', encoding='latin-1', newline='').write(text)
        for h, ht in hdr.items():
            open(os.path.join(tmp, h), 'w', encoding='latin-1', newline='').write(ht)
    bp = os.path.join(tmp, 'bp.txt')
    open(bp, 'w').write(rw.bp_text())
    log = os.path.join(tmp, 'log.txt')
    env = dict(os.environ)
    env['DBG_OUT'] = log
    vc = os.path.join(tp.SHARED, 'tools', 'msvc600-sp5', 'VC98')
    env['INCLUDE'] = os.path.join(vc, 'Include')
    env['PATH'] = tp.BIN + os.pathsep + env.get('PATH', '')
    cmd = [dbg, bp, os.path.join(tp.BIN, 'cl.exe'), '/nologo', '/c'] + tp.flags() + ['/I' + os.path.dirname(unit),
                                                                                    '/I' + os.path.join(ROOT, 'src')] + \
        ['/Fo' + os.path.join(tmp, 'u.obj'), '/FAs', '/Fa' + os.path.join(tmp, 'u.asm'), src]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=900)
    if not os.path.exists(log) or not os.path.exists(os.path.join(tmp, 'u.asm')):
        raise SystemExit('compile failed: %s %s' % (r.stdout[-1500:], r.stderr[-500:]))
    return tmp


def regs(s):
    return ' '.join(REG.get(r, str(r)) for r in sorted(s, key=lambda r: SHOW.index(r) if r in SHOW else 9))


def picks_of(log, segs):
    """-> list of (K, seg, key) in pick order (score events)"""
    out = []
    # map key -> segment by walking events in order with segment boundaries
    si = -1
    for e in log['events']:
        if e[0] == 'round':
            si += 1
        elif e[0] == 'score':
            out.append((len(out) + 1, si, e[1], e[2]))
    return out


def node_line(n, sc=None):
    sc = sc or n.score or [0] * 9
    av = n.pick[0] if n.pick else n.avail
    return ('%-10s pri %6d ben %4d tie %4x id %4x seq %4d refs %3d blk %d..%d d%d/%d av{%s} pref[%s] '
            'sc %s -> %s' % (n.desc, n.pri, n.ben, n.tie, n.id, n.seq, n.refs, n.b0, n.b1, n.d0, n.d1, regs(av),
                             ' '.join('%s:%d' % (REG.get(r, r), c) for r, c in (n.pick[3] if n.pick and len(n.pick) > 3
                                                                                 else n.prefs)),
                             ' '.join('%s=%d' % (REG[r], sc[r]) for r in SHOW if r in av),
                             REG.get(n.reg, '-')))


def analyse(addr, unit=None, K=None, to=None, variant=None, show_all=False, keep=False, quiet=False, ypick=None):
    unit = unit or rw.unit_of(addr)
    if unit is None:
        raise SystemExit('no unit for 0x%x' % addr)
    if K is None and addr in KNOWN:
        K, to, ypick = KNOWN[addr]
    tmp = compile_unit(unit, variant)
    filt = rw.fn_match(unit, addr)[0]
    try:
        log = rw.parse_log(tmp, filt)
        segs = rw.build_rounds(log)
        try:
            il = rw.il_texts(tmp, tp.fn_filter(os.path.abspath(unit), hex(addr)))
        except Exception:
            il = {}
    finally:
        if not keep:
            shutil.rmtree(tmp, ignore_errors=True)
    out = []
    P = out.append
    picks = picks_of(log, segs)
    P('# 0x%x %s (%s): %d rounds, %d picks' % (addr, log['name'], os.path.basename(unit), len(segs), len(picks)))
    chk = {}
    for s in segs:
        chk[s['r']] = rw.check_round(s)
    for k, si, key, sc in picks:
        s = segs[si] if 0 <= si < len(segs) else None
        if s is None or key not in s['nodes']:
            P('  pick %2d r%d %s (not in round)' % (k, si + 1, key))
            continue
        n = s['nodes'][key]
        if show_all or K is None or abs(k - K) <= 6:
            P('  pick %2d r%d %s%s' % (k, si + 1, node_line(n, sc), '   <== forced to %s' % to if k == K else ''))
    res = dict(addr=addr, cls='?', out=out)
    if K is None:
        if not quiet:
            print('\n'.join(out))
        return res
    if K > len(picks):
        P('pick %d not logged' % K)
        res['cls'] = 'd-nopick'
        print('\n'.join(out))
        return res
    _, si, kx, scx = picks[K - 1]
    s = segs[si]
    X = s['nodes'][kx]
    T = NUM[to]
    c = chk[s['r']]
    nb = c['nb']
    P('# round %d: replay %s, scores %s, order %s' % (s['r'] + 1, 'OK' if not c['bad'] else 'MISMATCH',
                                                      'OK' if not c['sbad'] else 'MISMATCH',
                                                      'OK' if c['order_ok'] else 'NOT sorted'))
    # Y: popped after X in the round, took T; prefer neighbours
    after = s['order'][X.popi + 1:]
    cand = [j for j in after if s['nodes'][j].reg == T]
    cand.sort(key=lambda j: (j not in nb[kx], s['nodes'][j].popi))
    if not cand:
        # maybe T was taken earlier by someone not interfering, or never: try later rounds
        P('# no range popped after X in this round took %s' % to)
        res['cls'] = 'd-noY'
        res.update(X=X)
        if not quiet:
            print('\n'.join(out))
        return res
    ky = cand[0]
    if ypick:
        _, siy, kyy, scy = picks[ypick - 1]
        if siy != si or kyy not in s['nodes']:
            P('# Y (pick %d) is in round %d, X in round %d: cross-round, UNVALIDATED' % (ypick, siy + 1, si + 1))
        else:
            ky = kyy
    Y = s['nodes'][ky]
    P('X  ' + node_line(X, scx))
    P('Y  ' + node_line(Y) + ('  (interferes with X)' if ky in nb[kx] else '  (NOT a neighbour of X)'))
    rnd = log['rounds'][s['r']]
    for nm, key, n in (('X', kx, X), ('Y', ky, Y)):
        terms = rnd['terms'].get(key, [])
        tsum = sum(t[2] for t in terms)
        blocks = rnd['blocks']
        P('  %s terms (sum %d, list pri %d): %s' % (nm, tsum, n.pri, ' '.join(
            '%d%s%+d' % (blocks[bi][0], kind, amt) for bi, kind, amt, cost in terms)))
        refs = rnd['refs'].get(key, [])
        P('  %s refs: %s' % (nm, ' '.join('b%d:%s%d@L%d' % (blocks[x['bi']][0], x['kind'][0], x['cost'], x['line'])
                                         for x in refs)))
        for x in refs:
            P('      b%d %s %s' % (blocks[x['bi']][0], x['kind'], il.get(x['ptr'], '?')[:70]))
    # per-block value lists for the blocks X or Y touch
    descs = {}
    for e in log['events']:
        if e[0] == 'ins':
            descs[e[1]] = e[2]['desc']
    base = rw.brace_line(unit, addr)
    srcl = open(unit, encoding='latin-1').read().split('\n')
    blocks = rnd['blocks']
    touch = sorted({t[0] for key in (kx, ky) for t in rnd['terms'].get(key, [])})
    for bi in touch:
        b, d, w, N = blocks[bi]
        vals = [(descs.get(k, k), t[3], t[1]) for k, ts in rnd['terms'].items() for t in ts if t[0] == bi and
                t[1] != 't']
        lines = sorted({base + x['line'] - 1 for k in rnd['refs'] for x in rnd['refs'][k] if x['bi'] == bi})
        P('  blk %3d d%d N_b %2d: cand [%s] + %d others; X %s Y %s; lines %s' % (
            b, d, N, ', '.join('%s c%d%s' % (v, c, '!' if kd == 'd' else '') for v, c, kd in vals), N - len(vals),
            ''.join('%+d' % t[2] for t in rnd['terms'].get(kx, []) if t[0] == bi) or '.',
            ''.join('%+d' % t[2] for t in rnd['terms'].get(ky, []) if t[0] == bi) or '.',
            ' '.join(str(l) for l in lines[:8])))
    if show_all:
        for l in sorted({base + x['line'] - 1 for k in (kx, ky) for x in rnd['refs'].get(k, [])}):
            P('    %d: %s' % (l, srcl[l - 1].strip()[:100] if 0 < l <= len(srcl) else ''))
    # classification
    stale = [nm for nm, key, n in (('X', kx, X), ('Y', ky, Y)) if not rnd['terms'].get(key)]
    gap = Y.pri - X.pri
    if X.pri == Y.pri and X.tie == Y.tie:
        cls = 'a-tie'
        why = 'equal priority %d and tie key %x: insertion order decided (X seq %d id %x, Y seq %d id %x)' % (
            X.pri, X.tie, X.seq, X.id, Y.seq, Y.id)
    elif X.pri == Y.pri:
        cls = 'a-key'
        why = 'equal priority %d, tie key X %x > Y %x decided' % (X.pri, X.tie, Y.tie)
    else:
        cls = 'b'
        why = 'priority X %d > Y %d: Y needs %+d (or X %+d) to pop first' % (X.pri, Y.pri, X.pri - Y.pri + (
            0 if Y.tie > X.tie else 1), -(X.pri - Y.pri + (0 if Y.tie > X.tie else 1)))
    # replay hypotheses
    order = list(s['order'])
    o2 = list(order)
    o2.remove(ky)
    o2.insert(o2.index(kx), ky)
    a1, _ = rw.replay(s, nb, c['av0'], o2)
    hyp_order = (a1.get(kx), a1.get(ky))
    # choice hypothesis: X in our order but with T
    seg2 = dict(s)
    P('# replay with Y popped right before X: X->%s Y->%s' % (REG.get(a1.get(kx), '-'), REG.get(a1.get(ky), '-')))
    xs = scx
    if T not in (X.pick[0] if X.pick else X.avail):
        cls2 = 'T not available to X'
    elif xs[T] > xs[X.reg]:
        cls2 = 'score of %s (%d) > %s (%d): a score change would also do it' % (to, xs[T], REG[X.reg], xs[X.reg])
    else:
        cls2 = 'scores equal (%s %d, %s %d): table order chose %s' % (REG[X.reg], xs[X.reg], to, xs[T], REG[X.reg])
    exch = hyp_order == (T, X.reg)
    if stale:
        cls = 'UNVALIDATED'
        why += '; priority of %s not rebuilt in this round (stale list value)' % '/'.join(stale)
    if c['bad'] or c['sbad']:
        why += '; replay of this round does not reproduce ours'
    P('CLASS %s: %s; order swap gives the exchange: %s; at X: %s' % (cls, why, 'YES' if exch else 'NO', cls2))
    if not exch and cls != 'd':
        cls = cls + '?'
    res.update(cls=cls, X=X, Y=Y, gap=gap, exch=exch, why=why, choice=cls2)
    if not quiet:
        print('\n'.join(out))
    return res


SELFTEST = [('worldrain.cpp', 0x46d3c0), ('hulltriangle.cpp', 0x50bea0)]


def selftest(full=False):
    import iltools_selftest as S
    why = S.need_orig_exe()
    if why:
        print('SELFTEST SKIP: ' + why)
        return 3
    rd = S.run_dir(HERE, 'pickwhy')
    ok = True
    for unit, ad in (SELFTEST if full else SELFTEST[:1]):
        pre, post = S.pin(S.PIN_SLOT_PICK, unit, rd, near='0x%x' % ad)
        got = []
        for src in (pre, post):
            try:
                r = analyse(ad, src, quiet=True)
                got.append((r.get('cls'), getattr(r.get('X'), 'pri', None), getattr(r.get('Y'), 'pri', None)))
            except SystemExit as e:
                got.append(('ERROR %s' % str(e)[:200], None, None))
        good = (got[0][0] == 'a-key' and got[0][1] == got[0][2] and got[1][0] == 'b'
                and got[1][1] is not None and got[1][1] > got[1][2])
        ok = ok and good
        print('0x%x %s: pre class %s (X/Y pri %s/%s) | post class %s (X/Y pri %s/%s) : %s' % (
            ad, unit, got[0][0], got[0][1], got[0][2], got[1][0], got[1][1], got[1][2], 'OK' if good else 'FAIL'))
    if ok:
        S.done_dir(rd)
    print('SELFTEST', 'PASS' if ok else 'FAIL (kept %s)' % rd)
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--unit', help='compile this file in place of the unit (same file name)')
    ap.add_argument('--pick', type=int, help='pick K (K-th hit of the pick breakpoint in the function)')
    ap.add_argument('--to', help='register the forced pick gives (esi edi ebx ebp ...)')
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'), help='fscore variant spec')
    ap.add_argument('--all', action='store_true', help='print every pick and source line')
    ap.add_argument('--keep', action='store_true', help='keep the compile dir under the work dir')
    ap.add_argument('--ypick', type=int, help='pick number of Y (default: the first later pick that took REG)')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--selftest-full', action='store_true')
    a = ap.parse_args()
    if a.selftest or a.selftest_full:
        return selftest(a.selftest_full)
    if not a.addr:
        ap.print_help()
        return 2
    if a.unit and not os.path.exists(a.unit):
        sys.exit('pickwhy: no file %s' % a.unit)
    if (a.pick is None) != (a.to is None):
        sys.exit('pickwhy: --pick and --to go together')
    analyse(int(a.addr, 16), a.unit, a.pick, a.to, a.variant, a.all, a.keep, ypick=a.ypick)
    return 0


if __name__ == '__main__':
    sys.exit(main())
