#!/usr/bin/env python
"""schedlog.py - MEASURE c2's instruction scheduler for one function (worker cmp11, 2026-11-17).

usage:
  python tools/schedlog.py src/unit.cpp --fn 0xADDR [--variant SPEC.py NAME] [--win N ...] [--edges] [--raw]
  python tools/schedlog.py src/unit.cpp --fn 0xADDR --whatif WIN [--target i,j,..] [--drop a-b,..] [--add a-b-lat,..]
                           [--search]
  python tools/schedlog.py --selftest

--whatif (op36, 2026-12-12): replay window WIN with edges dropped / added (pre-schedule indices as printed) and the
heights RECOMPUTED (a dropped alias edge lowers everything above it, which schedwhy's single-edge search does not
model). --target = the original's order as pre-indices (a prefix is enough, the rest is taken from our order) ->
HIT when the replay gives it; --search tries every single edge drop and every pair of memory-edge drops. Write the
target by hand from the original listing (schedwhy mis-pairs identical [esp+n] texts).

Compiles the unit with the build's real cl.exe and flags under the tiepredict breakpoint logger (no source change, no
patched compiler) and prints, per scheduling WINDOW of the function (notes/vc6_scheduling.md):
  - the instructions in PRE-SCHEDULE order (the order the scheduler was handed = IL / statement order after register
    allocation) with: final position, issue cycle, priority (L = reads memory, h = height, the rest of the key),
    and the asm text (decoded from the operand records: `op dsts <- srcs`, implicit operands included);
  - with --edges every dependence edge (from -> to, latency, kind: reg / mem-alias / barrier).
A line marked `<<` moved: its final position differs from its pre-schedule position.
Use it on a SCHEDULING residue to see whether our order is (a) already the pre-schedule order (then the lever is
statement / expression order, not the scheduler), (b) forced by an edge (alias, register reuse) or (c) a priority tie.
tools/firstdiff.py --sched uses the same log to classify SCHEDULING clusters.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import lr2paths

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tiepredict as tp      # noqa: E402
import regprio as rp         # noqa: E402  (variant_source)
import builddir              # noqa: E402  (the one build path)

WIN = 0x107396f6      # dependence builder entry: one call per scheduled window (edx = first instr, [esp+4] = last)
PICK = 0x1073b53e     # node leaves the ready list = issued (ecx = node); cycle counter at 0x1079f238
EDGE = 0x1073b107     # successor edge released when its source is issued (ecx = edge)
CYCLE = 0x1079f238

I = '[ecx+0x1c]'
OPS = [('s', '[%s+0x18]' % I), ('s', '[[%s+0x18]+0]' % I), ('s', '[[[%s+0x18]+0]+0]' % I),
       ('d', '[%s+0x1c]' % I), ('d', '[[%s+0x1c]+0]' % I)]
REGN = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 5: 'esp', 6: 'ebp', 7: 'esi', 8: 'edi', 42: 'flags'}


def operand_spec():
    """Per operand: 13 words of the operand, its register number, base / index register numbers, symbol id."""
    out = []
    for _, o in OPS:
        out += ['%s+0:13' % o, '[%s+0x18]+0x1c:1' % o, '[[%s+0x28]+0x18]+0x1c:1' % o, '[[%s+0x2c]+0x18]+0x1c:1' % o,
                '[%s+0x14]+0x1c:1' % o]
    return ' '.join(out)


def regname(n):
    return REGN.get(n, 'r%d' % n)


def _one(x):
    return x[0] if x else 0


def decode_operands(ds):
    """ds = the dumps after the first three of a PICK line -> (srcs, dsts); operand = dict(kind, text, regs, mem, ...)."""
    srcs, dsts = [], []
    for k, (sd, _) in enumerate(OPS):
        d = ds[k * 5:k * 5 + 5]
        if len(d) < 5 or len(d[0]) < 13 or d[0][1] == 0:
            continue
        w = d[0]
        kind = w[2] & 0xff
        o = dict(kind=kind, regs=[], mem=None, alias=None, sym=None, imm=None)
        if kind == 1:
            o['regs'] = [_one(d[1])]
            o['text'] = regname(_one(d[1]))
        elif kind in (5, 6):
            b, i = (_one(d[2]) if w[10] else 0), (_one(d[3]) if w[11] else 0)
            disp = w[9] - (1 << 32) if w[9] & 0x80000000 else w[9]
            o['regs'] = [r for r in (b, i) if r]
            o['mem'] = ('ind', b, i, disp)
            o['alias'] = w[7]
            t = '+'.join(regname(r) for r in (b, i) if r)
            o['text'] = '[%s%s]' % (t, ('%+d' % disp) if disp else '') + (('#%x' % w[7]) if os.environ.get('SCHEDLOG_ALIAS') and kind == 6 else '')
        elif kind == 2:
            o['sym'] = _one(d[4])
            o['mem'] = ('sym', o['sym'], w[6] & 0xffff)
            o['addrtaken'] = w[5]          # symbol pointer (kept for the alias question)
            o['text'] = '[sym%d%s]' % (o['sym'], ('%+d' % (w[6] & 0xffff)) if w[6] & 0xffff else '')
        elif kind == 7:
            o['imm'] = w[6]
            o['text'] = '%d' % (w[6] - (1 << 32) if w[6] & 0x80000000 else w[6])
        else:
            o['text'] = 'k%x' % kind
        (srcs if sd == 's' else dsts).append(o)
    return srcs, dsts


def compile_unit(unit, variant=None, extra_bp=''):
    unit = os.path.abspath(unit)
    dbg = tp.build_dbg()
    base = os.path.join(builddir.default(), 'schedlog')
    os.makedirs(base, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='sl-', dir=base)
    src = rp.variant_source(unit, variant[0], variant[1]) if variant else unit
    bp = os.path.join(tmp, 'bp.txt')
    open(bp, 'w').write('%x [ecx+0x18]+0:24\n' % tp.FN_START +
                        '%x edx+0:5\n' % WIN +
                        '%x ecx+0:16 [ecx+0x1c]+0:8 abs+0x%x:1 %s\n' % (PICK, CYCLE, operand_spec()) +
                        '%x ecx+0:6\n' % EDGE + extra_bp)
    log = os.path.join(tmp, 'log.txt')
    env = dict(os.environ)
    env['DBG_OUT'] = log
    vc = os.path.join(tp.SHARED, 'tools', 'msvc600-sp5', 'VC98')
    env['INCLUDE'] = os.path.join(vc, 'Include')
    env['PATH'] = tp.BIN + os.pathsep + env.get('PATH', '')
    cmd = [dbg, bp, os.path.join(tp.BIN, 'cl.exe'), '/nologo', '/c'] + tp.flags() + \
        ['/Fo' + os.path.join(tmp, 'u.obj'), '/FAs', '/Fa' + os.path.join(tmp, 'u.asm'), src]
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=900)
    finally:
        if src != unit and os.path.exists(src):
            os.remove(src)
    if not os.path.exists(log):
        sys.exit('no log: %s %s' % (r.stdout, r.stderr))
    return tmp


def parse_log(tmp, filt):
    """-> (function name, [window]); window = dict(nodes={ptr: node}, picks=[ptr], edges=[(from, to, flags, lat, f16)])."""
    cur = '?'
    name = None
    wins = []
    w = None
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if addr == tp.FN_START:
            cur = tp.dstr(ds[0]) if ds else '?'
            w = None
            continue
        if filt:
            nm, cls = filt
            if not tp.fn_match((nm, cls), cur):
                continue
        name = cur
        regs = dict(x.split('=') for x in head[3:] if '=' in x)
        if addr == WIN:
            w = dict(nodes={}, picks=[], edges=[], fn=cur)
            wins.append(w)
        elif addr == PICK and w is not None and len(ds) >= 3 and len(ds[0]) >= 16:
            n = ds[0]
            ptr = int(regs['ecx'], 16)
            ins = ds[1] if len(ds[1]) >= 8 else [0] * 8
            node = dict(ptr=ptr, instr=n[7], npred=n[8] & 0xffff, outdeg=n[8] >> 16, pri=n[10], cur=n[11], ready=n[12],
                        height=n[13] & 0xffff, order=n[13] >> 16, lat=n[14] & 0xff, f39=(n[14] >> 8) & 0xff,
                        f3a=(n[14] >> 16) & 0xff, op=ins[1], kind=ins[2] & 0xff, fp=((ins[2] >> 16) & 0xf000) == 0x4000,
                        f0a=(ins[2] >> 16) & 0xffff, line=ins[4] & 0xffff, cycle=ds[2][0] if ds[2] else 0)
            node['srcs'], node['dsts'] = decode_operands(ds[3:])
            w['nodes'][ptr] = node
            w['picks'].append(ptr)
        elif addr == EDGE and w is not None and ds and len(ds[0]) >= 6:
            e = ds[0]
            w['edges'].append((e[2], e[3], e[4], e[5] & 0xffff, (e[5] >> 16) & 0xff))
    return name, wins




# ----------------------------------------------------------------------------------------------------- report
# c2 machine-opcode ids seen in the log (learned from listings; `?` = guessed from operand shape)
OPN = {0x1: 'mov', 0x8: '(flags-kill)', 0xc: 'pop', 0xd: 'push', 0xe: 'call', 0xf: 'jcc', 0x10: 'jmp', 0x12: 'lea',
       0x1e: 'inc', 0x21: 'dec', 0x23: 'neg?', 0x2a: 'shl', 0x2b: 'sar/shr', 0x2d: 'add', 0x2e: 'and?', 0x2f: 'cmp',
       0x30: 'or?', 0x31: 'sbb', 0x32: 'sub', 0x33: 'test', 0x34: 'xor', 0x45: 'fmul', 0x46: 'fmul', 0x47: 'fadd',
       0x48: 'fsub', 0x49: 'fsubr', 0x4b: 'faddp/fmulp', 0x5c: 'fcom', 0x5d: 'fcomp', 0x5e: 'fcompp', 0x5f: 'fxch',
       0x60: 'fld', 0x62: 'fst', 0x63: 'fstp', 0x6e: 'fnstsw', 0xb9: 'pop', 0xba: 'push', 0xc1: 'imul',
       0x162: '(fp-pseudo)', 0x1ae: '(block-end)'}


def edge_kind(fl):
    if fl & 0x80000:
        return 'barrier'
    k = []
    if fl & 1:
        k.append('def-use')
    if fl & 2:
        k.append('use-def')
    if fl & 4:
        k.append('def-def')
    if fl & 0x1000000:
        k.append('what-if')
    if fl & ~0x1080007:
        k.append('memory(%x)' % (fl & ~0x1080007))
    return '+'.join(k) or ('fl=%x' % fl)


def node_text(n):
    return '%s %s <- %s' % (OPN.get(n['op'], 'op%x' % n['op']), ', '.join(o['text'] for o in n['dsts']),
                           ', '.join(o['text'] for o in n['srcs']))


def measure(unit, fn, variant=None):
    tmp = compile_unit(unit, variant)
    filt = tp.fn_filter(os.path.abspath(unit), fn) if fn else None
    name, wins = parse_log(tmp, filt)
    if not os.environ.get('SCHEDLOG_KEEP'):
        shutil.rmtree(tmp, ignore_errors=True)
    else:
        print('# kept ' + tmp)
    return dict(name=name, wins=wins)


def report(res, a):
    wins = res['wins']
    print('# %s: %d scheduled window(s)' % (res['name'], len(wins)))
    print('# columns: pre = pre-schedule index, fin = issue position, cyc = cycle, L = reads memory, h = height, line = source line')
    for i, w in enumerate(wins):
        if a.win and i not in a.win:
            continue
        nodes = w['nodes']
        pre = sorted(w['picks'], key=lambda p: nodes[p]['order'])
        pos = {p: k for k, p in enumerate(w['picks'])}
        moved = sum(1 for k, p in enumerate(pre) if pos[p] != k)
        if not moved and not a.all and not a.win:
            continue
        print('\n== window %d: %d node(s), %d moved ==' % (i, len(pre), moved))
        print('  pre fin cyc L  h line  instruction')
        for k, p in enumerate(pre):
            n = nodes[p]
            print('  %3d %3d %3d %s %2d %4d  %s%s' % (
                k, pos[p], n['cycle'], 'L' if n['f3a'] & 1 else ' ', n['height'], n['line'], node_text(n),
                '   <<' if pos[p] != k else ''))
        if a.edges:
            idx = {p: k for k, p in enumerate(pre)}
            for (f, t, fl, lat, f16) in sorted(w['edges'], key=lambda e: (idx.get(e[0], 999), idx.get(e[1], 999))):
                if f in idx and t in idx:
                    print('    edge %d -> %d  lat %d  %s%s' % (idx[f], idx[t], lat, edge_kind(fl),
                                                              (' breakable(%x)' % f16) if f16 & 0x1f else ''))


def _recompute(w, pre, drop=(), add=()):
    """(op36) copy of window w with edges dropped / added and every node's height and priority recomputed
    (h = max(h(succ) + lat) + 1, leaves 1; priority carries height << 13). Exact on unmodified windows."""
    import copy
    w = copy.deepcopy(w)
    drop = set(drop)
    edges = [e for e in w['edges'] if e[0] in w['nodes'] and e[1] in w['nodes'] and (e[0], e[1]) not in drop]
    edges += [(f, to, 0, lat, 0) for (f, to, lat) in add]
    w['edges'] = edges
    succ = {p: [] for p in pre}
    for (f, to, fl, lat, f16) in edges:
        succ[f].append((to, lat))
    h = {}
    for p in reversed(pre):
        h[p] = max([h[s] + lat for s, lat in succ[p] if s in h] + [0]) + 1
    for p in pre:
        n = w['nodes'][p]
        n['pri'] += (h[p] - n['height']) << 13
        n['height'] = h[p]
    return w


def whatif(res, a):
    """(op36) --whatif WIN: replay one window with --drop / --add edges (pre-schedule indices) and recomputed
    heights; with --target (the original's order as pre-indices, a prefix is enough) also print HIT and, with
    --search, every single edge drop / pair of memory-edge drops that reproduces the target. Used to prove the
    may-alias edges behind 0x4b96f0 and 0x4bee30 (notes/research/TRACKS.md SCHED-ALIAS-MEMBER-FORM)."""
    import itertools
    import schedsim as ss
    t = ss.tables(tp.BIN)
    w0 = res['wins'][a.whatif]
    nodes = w0['nodes']
    pre = sorted(nodes, key=lambda p: nodes[p]['order'])
    idx = {p: k for k, p in enumerate(pre)}
    bad = sum(1 for p in pre if _recompute(w0, pre)['nodes'][p]['height'] != nodes[p]['height'])
    print('# window %d: %d node(s); height model mismatches %d' % (a.whatif, len(pre), bad))
    print('logged ', [idx[p] for p in w0['picks']])
    tgt = None
    if a.target:
        tgt = [pre[int(x)] for x in a.target.split(',')]
        tgt += [p for p in w0['picks'] if p not in tgt]
        print('target ', [idx[p] for p in tgt])

    def pairs(s, n):
        return [tuple(pre[int(v)] for v in x.split('-')[:2]) + tuple(int(v) for v in x.split('-')[2:n])
                for x in (s or '').split(',') if x]
    drop, add = pairs(a.drop, 2), pairs(a.add, 3)
    order = None
    if a.order:     # (op201) another pre-schedule order as pre-indices; a prefix is enough, the rest keep ours
        seq = [pre[int(x)] for x in a.order.split(',')]
        seq += [p for p in pre if p not in seq]
        order = {p: k for k, p in enumerate(seq)}
    if drop or add or order:
        ww = _recompute(w0, pre, drop, add)
        out = ss.replay(ww, t, order=order)
        print('what-if', [idx[p] for p in out], 'HIT' if out == tgt else '')
        for p in pre:
            if ww['nodes'][p]['height'] != nodes[p]['height']:
                print('   h %d: %d -> %d' % (idx[p], nodes[p]['height'], ww['nodes'][p]['height']))
    if a.search and tgt:
        es = [(e[0], e[1]) for e in w0['edges'] if e[0] in idx and e[1] in idx]
        mem = [(e[0], e[1]) for e in w0['edges'] if e[0] in idx and e[1] in idx and edge_kind(e[2]).startswith('memory')]
        for c in [[e] for e in es] + [list(c) for c in itertools.combinations(mem, 2)]:
            if ss.replay(_recompute(w0, pre, c), t) == tgt:
                print('HIT drop', ['%d->%d' % (idx[x], idx[y]) for x, y in c])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?')
    ap.add_argument('--fn')
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'))
    ap.add_argument('--win', type=int, nargs='*')
    ap.add_argument('--edges', action='store_true')
    ap.add_argument('--all', action='store_true', help='also windows where nothing moved')
    ap.add_argument('--whatif', type=int, metavar='WIN', help='replay window WIN with --drop / --add (heights recomputed)')
    ap.add_argument('--target', help='--whatif: the original order as pre-indices (prefix)')
    ap.add_argument('--drop', help='--whatif: edges a-b,... to drop')
    ap.add_argument('--add', help='--whatif: edges a-b-lat,... to add')
    ap.add_argument('--order', help='--whatif: another pre-schedule order as pre-indices, prefix (op201)')
    ap.add_argument('--search', action='store_true', help='--whatif: single drops / memory-edge pair drops that give --target')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        sys.exit(selftest())
    if not a.unit or not a.fn:
        ap.error('unit and --fn are required')
    res = measure(a.unit, a.fn, a.variant)
    if a.whatif is not None:
        return whatif(res, a)
    report(res, a)


SELFTEST_UNITS = ('carai.cpp', 'hud.cpp', 'waterfall.cpp')


def selftest(units=SELFTEST_UNITS):
    """The replay (tools/schedsim.py) must reproduce c2's issue order in every logged window of whole units; the
    what-if machinery of schedwhy.py rests on that."""
    import schedsim as ss
    t = ss.tables(tp.BIN)
    tot = ok = moved = movedok = hbad = nn = 0
    for u in units:
        path = lr2paths.srcfile(u)
        if not os.path.exists(path):
            print('selftest: %s missing, skipped' % u)
            continue
        wins = measure(path, None)['wins']
        for w in wins:
            pre = sorted(w['picks'], key=lambda p: w['nodes'][p]['order'])
            mv = pre != w['picks']
            good = ss.replay(w, t) == w['picks']
            tot += 1
            ok += good
            moved += mv
            movedok += mv and good
            nn += len(w['nodes'])
        print('selftest %s: %d windows so far, %d replayed exactly' % (u, tot, ok))
    print('selftest: replay exact in %d/%d windows (%d/%d of those where the scheduler moved something); '
          '%d nodes' % (ok, tot, movedok, moved, nn))
    good = tot > 0 and ok == tot
    print('selftest: %s' % ('PASS' if good else 'FAIL'))
    return 0 if good else 1


if __name__ == '__main__':
    main()
