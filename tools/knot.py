#!/usr/bin/env python
"""knot.py - large "knot" functions: region map, JOINT forced-decision set, decomposition (fx12, 2026-11-29).

A knot = a big function whose register decisions cascade, so the best SINGLE forced allocator decision gains a few
points and one-at-a-time source edits stall. This tool works on the saved c2replay set of the unit (c2 alone, ~1.6 s a
state) and answers three questions, in this order:

  python tools/knot.py map   UNIT.cpp:0xADDR [--obj OBJ] [-v]
      REGIONS of the original (switch cases from its jump tables, else 256-byte windows) and, per region, the diff
      sites of the current build by group: SHAPE (instructions differ: statement / block / temporary / inline /
      branch / spill), REG (same instructions, other registers), FRAME (slot displacements only), ORDER (same
      multiset, other order). Fix SHAPE regions first: shape changes which decisions exist.

  python tools/knot.py solve UNIT.cpp:0xADDR --out DIR [--site pick|cursor|both] [--jobs 6] [--max-seconds 540]
                              [--passes 1] [--from K] [--only-regs]
      JOINT decision set by ORDERED GREEDY: decisions are visited in c2's own order (pick 1, 2, ...; then local-pass
      cursors); at decision K every alternative register is tried WITH all earlier accepted decisions in place and
      the best is kept if it raises the byte score. Forced picks skip c2's conflict test, so a half-done register
      swap is a legal stepping stone here (two values share a register for one step) - that is why the ordered walk
      climbs where single picks and pairs stall. Resumable: rerun the same command (state in DIR/state.json).

  python tools/knot.py prune UNIT.cpp:0xADDR --out DIR [--jobs 6]
      Drops every decision whose removal does not lower the score (MINIMAL set), then measures each survivor's
      FOOTPRINT: the regions whose diff changes when that one decision is dropped, its score share and sample
      instructions (-> which value it is). Decisions that share no region are independent sub-knots.

  python tools/knot.py report DIR            the tables again (DIR/report.md)
  --variant FILE.cpp on map / solve / prune: the same on a variant source of the unit (own saved set
      build/c2replay/UNIT@FILE.cpp). `solve --from A --to B` = window search: after a source edit meant to realise
      decision K, search only picks near K (ordinals shift when priorities change) to see what is still needed.
  python tools/knot.py local UNIT.cpp:0xADDR --src VARIANT.cpp [--src ...]
      LOCALITY of a source edit: compiles each variant (c2replay capture) and lists the regions whose code changed
      against the current source. An edit whose change stays inside its own region can be worked by a separate
      worker; an edit that moves other regions is a whole-function (register / frame) lever.

The forced code can be WRONG (shared registers): a forced 100 only says the original's bytes are reachable with
those decisions. The set is the work list for source mapping, never a build input.
"""
import argparse
import collections
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

RNAME = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 6: 'ebp', 7: 'esi', 8: 'edi'}
RNUM = {v: k for k, v in RNAME.items()}
GROUP = {'REG': 'REG', 'FRAME': 'FRAME', 'SCHED': 'ORDER', 'OPERAND-ORDER': 'ORDER'}
GROUPS = ['SHAPE', 'REG', 'FRAME', 'ORDER']
EPS = 1e-4
_W = {}


# ---------------------------------------------------------------- original exe: regions

def exe_path():
    shared = os.environ.get('LR2_SHARED') or ROOT
    return os.path.join(shared, 'iso', 'install', 'LEGO Racers 2.exe')


class PE:
    def __init__(self, path):
        self.b = open(path, 'rb').read()
        pe = struct.unpack_from('<I', self.b, 0x3c)[0]
        nsec = struct.unpack_from('<H', self.b, pe + 6)[0]
        opt = struct.unpack_from('<H', self.b, pe + 20)[0]
        self.base = struct.unpack_from('<I', self.b, pe + 24 + 28)[0]
        self.secs = []
        o = pe + 24 + opt
        for i in range(nsec):
            vs, va, rs, rp = struct.unpack_from('<IIII', self.b, o + 8)
            self.secs.append((self.base + va, max(vs, rs), rp))
            o += 40

    def read(self, va, n):
        for a, s, rp in self.secs:
            if a <= va < a + s:
                return self.b[rp + va - a: rp + va - a + n]
        return b''


def fn_extent(addr):
    """size of the original function: up to the next compared function start"""
    js = json.load(open(os.path.join(ROOT, 'build', 'reccmp.json')))['data']
    al = sorted(int(e['address'], 16) for e in js)
    nxt = next((a for a in al if a > addr), addr + 0x4000)
    return nxt - addr


def regions(addr):
    """-> list of (start, end, label): switch-case targets of the original's jump tables, else 256-byte windows"""
    size = fn_extent(addr)
    pe = PE(exe_path())
    code = pe.read(addr, size)
    targets, tables = set(), []
    for m in re.finditer(rb'\xff\x24[\x85\x8d\x95\x9d\xad\xb5\xbd]', code):
        t = struct.unpack_from('<I', code, m.start() + 3)[0]
        if not addr <= t < addr + size:
            continue
        n = 0
        while True:
            v = struct.unpack_from('<I', pe.read(t + 4 * n, 4))[0]
            if not addr <= v < addr + size:
                break
            targets.add(v)
            n += 1
        tables.append((t, n))
    end = min([t for t, _ in tables] + [addr + size])
    if len(targets) >= 3:
        cuts = sorted(x for x in targets if addr < x < end)
        lab = 'case'
    else:
        cuts = list(range(addr + 0x100, end, 0x100))
        lab = 'win'
    out, prev = [], addr
    for i, c in enumerate(cuts + [end]):
        out.append((prev, c, 'head' if not i else '%s%d' % (lab, i)))
        prev = c
    return out


def region_of(regs, oa):
    for i, (a, b, _) in enumerate(regs):
        if a <= oa < b:
            return i
    return len(regs) - 1


# ---------------------------------------------------------------- one state = one c2 run

def split_target(t):
    unit, _, fn = t.partition(':')
    return os.path.basename(unit), fn


def setup(unit, fn):
    """per process: scorer, saved set, decision sites"""
    if _W.get('key') == (unit, fn):
        return _W
    import c2replay as C
    import c2replay_force as F
    import c2replay_il as IL
    import diffsites as DS
    src = os.environ.get('KNOT_SRC')
    d = os.path.join(ROOT, 'build', 'c2replay', unit + ('@' + os.path.basename(src) if src else ''))
    if not os.path.exists(os.path.join(d, 'meta.json')):
        if src:
            C.capture(unit, src=src, out=d, quiet=True)
        else:
            C.capture(unit, quiet=True)
    u = IL.Unit(d)
    st = F.sites(C, d)
    name = F.fn_name(u, fn)
    _W.update(key=(unit, fn), C=C, F=F, DS=DS, d=d, u=u, name=name, mine=st[name], sc=C.Score(), addr=int(fn, 16),
              dbg=F.debugger(C))
    return _W


def sites_of_obj(W, obj):
    r = W['sc'].sc.score(W['addr'], W['u'].meta['unit'], obj)
    if r is None or r.get('result') is None:
        return None, []
    from reccmp.compare.diff import combined_diff
    from reccmp.difflib import get_grouped_opcodes
    raw = r['result'].diff
    diff = combined_diff(get_grouped_opcodes(raw.codes, n=3), raw.orig_inst, raw.recomp_inst)
    sites = W['DS'].sites_of({'diff': diff}, W['addr'])
    return r['ratio'] * 100.0, [(s['oa'], s['cls'], s['n'], s['O'], s['R']) for s in sites]


def run_state(W, decisions, tag):
    """decisions = [(site, k, value)] -> (score or None, sites)"""
    C, F, d, mine = W['C'], W['F'], W['d'], W['mine']
    lines = {}
    for site, k, v in decisions:
        addr, target = F.SITES[site]
        ghit = mine[site][0][0] + k - 1          # hits of one function are consecutive
        if site == 'cursor':
            v = F.TABLE + 4 * v
        lines.setdefault(addr, []).append('w%d:%s=%x' % (ghit, target, v))
    bp = os.path.join(d, 'knot-bp-%s.txt' % tag)
    log = os.path.join(d, 'knot-log-%s.txt' % tag)
    with open(bp, 'w') as f:
        if not lines:
            f.write('%x\n%x\n%x\n' % (F.PICK, F.ASSIGN, F.DEF))
        for addr, ws in lines.items():
            last = max(int(w[1:].split(':')[0]) for w in ws)
            f.write('%x %d %s\n' % (addr, last, ' '.join(ws)))
    rc, obj, out, w = C.run(d, wrap=[W['dbg'], bp], env_extra={'DBG_OUT': log}, tag='knot' + tag, timeout=120,
                            objname='knot-%s.obj' % tag)
    try:
        if rc or not obj:
            return None, []
        return sites_of_obj(W, obj)
    finally:
        shutil.rmtree(w, ignore_errors=True)
        for p in (bp, log):
            if os.path.exists(p):
                os.remove(p)


def _job(args):
    unit, fn, decisions, tag = args
    try:
        W = setup(unit, fn)
        return run_state(W, [tuple(x) for x in decisions], '%s-%d' % (tag, os.getpid()))
    except Exception as ex:      # pylint: disable=broad-except
        return None, [('ERR', repr(ex))]


class Pool:
    def __init__(self, unit, fn, jobs):
        from concurrent.futures import ProcessPoolExecutor
        self.unit, self.fn = unit, fn
        self.ex = ProcessPoolExecutor(max_workers=jobs)

    def map(self, dlist):
        return list(self.ex.map(_job, [(self.unit, self.fn, d, 'j') for d in dlist]))

    def close(self):
        self.ex.shutdown()


# ---------------------------------------------------------------- tables

def by_region(regs, sites):
    """-> {region index: {group: instruction lines}}, {region index: signature}"""
    cnt = collections.defaultdict(lambda: collections.Counter())
    sig = collections.defaultdict(list)
    for oa, cls, n, O, R in sites:
        i = region_of(regs, oa)
        cnt[i][GROUP.get(cls, 'SHAPE')] += n
        sig[i].append((cls, tuple(O), tuple(R)))
    return cnt, {i: tuple(v) for i, v in sig.items()}


def changed_regions(regs, a, b):
    _, sa = by_region(regs, a)
    _, sb = by_region(regs, b)
    return sorted(i for i in set(sa) | set(sb) if sa.get(i) != sb.get(i))


def map_table(regs, sites, other=None, title='now'):
    cnt, _ = by_region(regs, sites)
    oc = by_region(regs, other)[0] if other is not None else None
    L = ['| region | orig | bytes | %s | %s |' % (' '.join(GROUPS), 'forced: ' + ' '.join(GROUPS) if oc is not None else 'state'),
         '|---|---|---|---|---|']
    tot = collections.Counter()
    for i, (a, b, lab) in enumerate(regs):
        c = cnt.get(i, {})
        tot.update(c)
        row = ' '.join('%d' % c.get(g, 0) for g in GROUPS)
        if oc is not None:
            o = oc.get(i, {})
            st = ' '.join('%d' % o.get(g, 0) for g in GROUPS)
        else:
            st = 'clean' if not c else ('SHAPE first' if c.get('SHAPE') else 'decisions only')
        L.append('| %s | 0x%x | %d | %s | %s |' % (lab, a, b - a, row, st))
    L.append('| total (%s) | | | %s | |' % (title, ' '.join('%d' % tot.get(g, 0) for g in GROUPS)))
    return '\n'.join(L)


def dec_text(d):
    site, k, v = d
    return '%s %d %s' % (site, k, RNAME.get(v, v) if site != 'cursor' else v)


# ---------------------------------------------------------------- commands

def load_state(out):
    p = os.path.join(out, 'state.json')
    if os.path.exists(p):
        return json.load(open(p))
    return None


def save_state(out, st):
    os.makedirs(out, exist_ok=True)
    tmp = os.path.join(out, 'state.json.tmp')
    json.dump(st, open(tmp, 'w'))
    os.replace(tmp, os.path.join(out, 'state.json'))
    with open(os.path.join(out, 'decisions.txt'), 'w') as f:
        f.write('# knot.py %s  base %.2f -> %.2f\n' % (st['target'], st['base'], st['cur']))
        for d in st['D']:
            f.write(dec_text(d) + '\n')


def cmd_map(a):
    unit, fn = split_target(a.target)
    W = setup(unit, fn)
    regs = regions(W['addr'])
    score, sites = sites_of_obj(W, a.obj or os.path.join(W['d'], 'ref.obj'))
    print('%s %s: %.2f, %d regions, %d picks, %d local definitions' % (fn, W['name'][:40], score, len(regs),
                                                                    len(W['mine']['pick']), len(W['mine']['cursor'])))
    print(map_table(regs, sites))
    if a.verbose:
        for oa, cls, n, O, R in sites:
            print('  0x%x %s %s | %s || %s' % (oa, regs[region_of(regs, oa)][2], cls, '; '.join(O[:3]), '; '.join(R[:3])))


def cmd_solve(a):
    unit, fn = split_target(a.target)
    t0 = time.time()
    W = setup(unit, fn)
    st = load_state(a.out)
    if st is None:
        base, _ = run_state(W, [], 'base')
        st = dict(target=a.target, base=base, cur=base, D=[], site='pick', k=a.start, npass=1, log=[])
    sites_order = ['pick', 'cursor'] if a.site == 'both' else [a.site]
    if st['site'] not in sites_order:
        st['site'], st['k'] = sites_order[0], a.start
    pool = Pool(unit, fn, a.jobs)
    tsv = open(os.path.join(a.out, 'trials.tsv'), 'a') if os.makedirs(a.out, exist_ok=True) is None else None
    print('%s base %.2f, resume at %s %d (pass %d), score %.2f, %d decisions' % (
        a.target, st['base'], st['site'], st['k'], st['npass'], st['cur'], len(st['D'])), flush=True)
    done = False
    while not done:
        site = st['site']
        n = len(W['mine'][site]) + (a.extra if site == 'pick' else 0)
        if a.to:
            n = min(n, a.to)
        while st['k'] <= n:
            if time.time() - t0 > a.max_seconds:
                save_state(a.out, st)
                print('time box: stopped at %s %d, score %.2f (%d decisions); rerun to resume' % (
                    site, st['k'], st['cur'], len(st['D'])))
                pool.close()
                return 2
            k = st['k']
            rest = [d for d in st['D'] if not (d[0] == site and d[1] == k)]
            had = [d for d in st['D'] if d[0] == site and d[1] == k]
            alts = (0, 1, 2) if site == 'cursor' else ((4, 6, 7, 8) if a.only_regs else (1, 2, 3, 4, 6, 7, 8))
            cands = [rest + [[site, k, v]] for v in alts if not (had and had[0][2] == v)]
            if had:
                cands.append(rest)
            res = pool.map(cands)
            best = None
            for c, (score, _s) in zip(cands, res):
                tsv.write('%d\t%s\t%d\t%s\t%s\n' % (st['npass'], site, k, c[-1][2] if len(c) > len(rest) else 'drop',
                                                   '' if score is None else '%.3f' % score))
                if score is not None and (best is None or score > best[0] + EPS):
                    best = (score, c)
            tsv.flush()
            if best and best[0] > st['cur'] + EPS:
                st['log'].append([st['npass'], site, k, best[0] - st['cur'], best[0]])
                print('  %s %d -> %s  %.2f -> %.2f' % (site, k, dec_text(best[1][-1]) if len(best[1]) > len(rest) else 'dropped',
                                                      st['cur'], best[0]), flush=True)
                st['D'], st['cur'] = best[1], best[0]
            st['k'] = k + 1
            if st['cur'] >= 100 - EPS:
                break
            if k % 10 == 0:
                save_state(a.out, st)
        i = sites_order.index(site)
        if st['cur'] >= 100 - EPS:
            done = True
        elif i + 1 < len(sites_order):
            st['site'], st['k'] = sites_order[i + 1], 1
        elif st['npass'] < a.passes:
            st['npass'] += 1
            st['site'], st['k'] = sites_order[0], 1
        else:
            done = True
    save_state(a.out, st)
    pool.close()
    print('done: %.2f -> %.2f with %d decisions (%s/decisions.txt); next: knot.py prune' % (
        st['base'], st['cur'], len(st['D']), a.out))
    return 0


def cmd_prune(a):
    unit, fn = split_target(a.target)
    W = setup(unit, fn)
    st = load_state(a.out)
    if st is None:
        sys.exit('no state in %s: run solve first' % a.out)
    regs = regions(W['addr'])
    pool = Pool(unit, fn, a.jobs)
    D = [list(d) for d in st['D']]
    (base, bsites), (cur, csites) = pool.map([[], D])
    # minimal set: drop, latest first, anything whose removal does not lower the score
    changed = True
    while changed and D:
        changed = False
        res = pool.map([[d for d in D if d != x] for x in D])
        drops = [(sc - cur, x) for x, (sc, _) in zip(D, res) if sc is not None and sc >= cur - EPS]
        if drops:
            drops.sort(key=lambda t: -t[0])
            x = drops[0][1]
            D = [d for d in D if d != x]
            cur, csites = pool.map([D])[0]
            changed = True
            print('  dropped %s (score %.2f)' % (dec_text(x), cur), flush=True)
    res = pool.map([[d for d in D if d != x] for x in D])
    pool.close()
    foot = []
    for x, (sc, sites) in zip(D, res):
        ch = changed_regions(regs, csites, sites) if sc is not None else []
        mine = set((cls, tuple(O), tuple(R)) for _oa, cls, _n, O, R in csites)
        sample = [(oa, O, R) for oa, cls, _n, O, R in sites if (cls, tuple(O), tuple(R)) not in mine][:3]
        foot.append(dict(dec=x, without=sc, share=None if sc is None else cur - sc, regions=ch,
                         sample=[[oa, O[:3], R[:3]] for oa, O, R in sample]))
    st.update(D=D, cur=cur, pruned=True, foot=foot, base=base)
    st['map_base'] = [list(s) for s in bsites]
    st['map_forced'] = [list(s) for s in csites]
    save_state(a.out, st)
    write_report(a.out, st, regs)


def components(foot):
    """decisions that share a region -> one sub-knot"""
    par = list(range(len(foot)))

    def find(i):
        while par[i] != i:
            par[i] = par[par[i]]
            i = par[i]
        return i
    owner = {}
    for i, f in enumerate(foot):
        for r in f['regions']:
            if r in owner:
                par[find(i)] = find(owner[r])
            owner[r] = i
    comp = collections.defaultdict(list)
    for i in range(len(foot)):
        comp[find(i)].append(i)
    return list(comp.values())


def write_report(out, st, regs):
    L = ['# knot report %s' % st['target'], '',
         'base %.2f -> forced %.2f with %d decisions (minimal set: every one lowers the score when dropped).' % (
             st['base'], st['cur'], len(st['D'])),
         'Forced code may be wrong; the set is a work list for source mapping.', '',
         '## Regions: diff instruction lines by group, current source vs under the forced set', '',
         map_table(regs, [tuple(s) for s in st['map_base']], [tuple(s) for s in st['map_forced']]), '',
         '## Decisions (c2 order), score share, regions touched when dropped', '',
         '| decision | share | regions | sample (orig / ours without it) |', '|---|---|---|---|']
    foot = st.get('foot', [])
    for f in foot:
        smp = ' ;; '.join('0x%x %s / %s' % (oa, '; '.join(O), '; '.join(R)) for oa, O, R in f['sample'][:2])
        L.append('| %s | %s | %s | %s |' % (dec_text(f['dec']), '' if f['share'] is None else '%.2f' % f['share'],
                                           ' '.join(regs[i][2] for i in f['regions']), smp[:300]))
    # a decision that touches half the regions is GLOBAL (frame / function-wide value): it is not one region's work
    glob = [f for f in foot if len(f['regions']) * 2 >= len(regs)]
    loc = [f for f in foot if len(f['regions']) * 2 < len(regs)]
    L += ['', '## Decomposition', '',
          'GLOBAL decisions (touch >= half of the regions; whole-function levers: map these FIRST, one owner): %s' % (
              ', '.join('%s (share %.2f)' % (dec_text(f['dec']), f['share'] or 0) for f in glob) or 'none'), '',
          'Sub-knots among the other decisions (decisions sharing a region = one worker):', '']
    comps = components(loc)
    for c in sorted(comps, key=lambda c: -sum(loc[i]['share'] or 0 for i in c)):
        rs = sorted(set(r for i in c for r in loc[i]['regions']))
        L.append('- %s: regions %s, share %.2f' % (', '.join(dec_text(loc[i]['dec']) for i in c),
                                                  ' '.join(regs[r][2] for r in rs) or '(none visible)',
                                                  sum(loc[i]['share'] or 0 for i in c)))
    fm = by_region(regs, [tuple(s) for s in st['map_forced']])[0]
    shape = [regs[i][2] for i in sorted(fm) if fm[i].get('SHAPE')]
    L += ['', 'Regions with SHAPE residue under the forced set (source shape work, one region = one unit of work): %s' % (
        ' '.join(shape) or 'none')]
    text = '\n'.join(L) + '\n'
    open(os.path.join(out, 'report.md'), 'w').write(text)
    print(text)


def cmd_report(a):
    st = load_state(a.dir)
    unit, fn = split_target(st['target'])
    write_report(a.dir, st, regions(int(fn, 16)))


def cmd_local(a):
    unit, fn = split_target(a.target)
    W = setup(unit, fn)
    C = W['C']
    regs = regions(W['addr'])
    base, bsites = sites_of_obj(W, os.path.join(W['d'], 'ref.obj'))
    print('%s base %.2f' % (a.target, base))
    for src in a.src:
        out = os.path.join(ROOT, 'build', 'c2replay', 'knot-local-%d' % os.getpid())
        shutil.rmtree(out, ignore_errors=True)
        try:
            C.capture(unit, src=src, out=out, quiet=True)
            sc, sites = sites_of_obj(W, os.path.join(out, 'ref.obj'))
        except SystemExit as ex:
            print('%s: compile failed (%s)' % (src, str(ex)[:200]))
            continue
        finally:
            shutil.rmtree(out, ignore_errors=True)
        if sc is None:
            print('%s: not scored' % src)
            continue
        ch = changed_regions(regs, bsites, sites)
        bc, _ = by_region(regs, bsites)
        nc, _ = by_region(regs, sites)
        print('%s: %.2f (%+.2f), %d of %d regions changed: %s' % (
            os.path.basename(src), sc, sc - base, len(ch), len(regs),
            ' '.join('%s(%d>%d)' % (regs[i][2], sum(bc.get(i, {}).values()), sum(nc.get(i, {}).values())) for i in ch)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('map')
    p.add_argument('target')
    p.add_argument('--obj')
    p.add_argument('-v', '--verbose', action='store_true')
    p = sub.add_parser('solve')
    p.add_argument('target')
    p.add_argument('--out', required=True)
    p.add_argument('--site', default='pick', choices=['pick', 'cursor', 'both'])
    p.add_argument('--jobs', type=int, default=6)
    p.add_argument('--max-seconds', type=float, default=540)
    p.add_argument('--passes', type=int, default=1)
    p.add_argument('--from', dest='start', type=int, default=1)
    p.add_argument('--extra', type=int, default=20, help='picks to try past the base count (cascades add picks)')
    p.add_argument('--only-regs', action='store_true', help='picks: callee-saved alternatives only')
    p.add_argument('--to', type=int, default=0, help='last decision index to visit (window search)')
    p = sub.add_parser('prune')
    p.add_argument('target')
    p.add_argument('--out', required=True)
    p.add_argument('--jobs', type=int, default=6)
    p = sub.add_parser('report')
    p.add_argument('dir')
    p = sub.add_parser('local')
    p.add_argument('target')
    p.add_argument('--src', action='append', required=True)
    for q in sub.choices.values():
        q.add_argument('--variant', help='work on this variant source of the unit instead of src/ (own saved set)')
    a = ap.parse_args()
    if getattr(a, 'variant', None):
        os.environ['KNOT_SRC'] = os.path.abspath(a.variant)
    if getattr(a, 'out', None):
        a.out = os.path.abspath(a.out)
    return {'map': cmd_map, 'solve': cmd_solve, 'prune': cmd_prune, 'report': cmd_report, 'local': cmd_local}[a.cmd](a)


if __name__ == '__main__':
    sys.exit(main() or 0)
