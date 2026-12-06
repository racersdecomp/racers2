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

  python tools/knot.py shift UNIT.cpp:0xADDR [--out DIR] [--grid 12] [--max-events 4] [--from K --to K] [--no-lines]
      CURSOR-SHIFT trial (rr1): c2's local pass picks eax/ecx/edx for block-local temporaries ROUND ROBIN from one
      per-function cursor, so ONE temporary more or fewer in our IL rotates every later scratch pick (fx15: a `?:`
      value inside a call argument = one extra step; if/else into a named local = none). The trial forces the cursor
      one step forward (the original has ONE MORE round-robin temporary before that point) or one step back (ONE
      FEWER) at a definition; the shift then holds for the rest of the function. Coarse grid over the definitions
      (both directions), k-ary refinement to the exact definition, greedy over events. Prints per event: definition
      K, direction, score gain, regions whose diff changed, and the source WINDOW (lines + the temporaries defined
      there with rr / hint) where a step has to be added or removed. Much cheaper than `solve --site cursor`
      (3 runs at every definition, in order): about 2*grid + 3*jobs runs per event.

LEGALITY (kl1): every forced pick is checked against c2's own conflict data, the range's available-register set at
the pick (see AVAIL); solve / prune reject a set with a forced pick outside it (--allow-illegal: old behaviour,
an upper bound only). `legal TARGET --out DIR` checks a saved set, `--repair` makes it legal (state saved; then
solve runs a legal pass from pick 1), `--control` validates the check on the unforced build (must report 0).
The set is the work list for source mapping, never a build input.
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
SCRATCH = ['eax', 'ecx', 'edx']
_W = {}


# ---------------------------------------------------------------- original exe: regions

def exe_path():
    import lr2paths     # resolves the main checkout from a worktree too (ROOT is the worktree)
    return lr2paths.EXE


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
    C.ensure(unit, src=src or None, out=d, pin=True)    # recaptured after an edit of the source / headers / flags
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


# Legality (kl1): a forced pick bypasses c2's choice but NOT its bookkeeping, so c2's own conflict data is the test.
# At PICK (0x10733101) ebx = the range being coloured and [range+0x20] its available-register set: the class
# registers minus those of already-coloured interfering neighbours (commit FUN_10733230 removes them), minus
# eax/ecx/edx when the range crosses a call, ebp when the function needs a frame, esi/edi/ebp for byte-accessed
# values (FUN_10731cc5). The pick itself only ever chooses from it. A forced register outside it = two live values in
# one register / a clobbered or impossible register = code no source can produce. A forced register inside it is
# committed normally (uncoloured neighbours lose it, they split / spill as c2 would), so the result stays legal.
AVAIL = '[[ebx+0x20]+0]+0:3'


def legal_check():
    return os.environ.get('KNOT_LEGAL', '1') != '0'


def avail_of(ds):
    """bit-set dump [base, ?, bits] (as regwhatif.bits_of) -> set of c2 register numbers, None when unreadable"""
    if not ds or len(ds[0]) < 3 or not any(ds[0]):
        return None
    w = ds[0]
    return {w[0] + k for k in range(32) if w[2] >> k & 1}


def run_state(W, decisions, tag, control=False):
    """decisions = [(site, k, value)] -> (score or None, sites, illegal)
    illegal = [(site, k, value, sorted available set or None)]: forced picks whose register is not in the range's
    available set at that pick in THIS run (availability depends on the earlier forced picks of the same run).
    control=True: nothing forced, every pick of the function is checked (validates the decoding: must be empty)."""
    C, F, d, mine = W['C'], W['F'], W['d'], W['mine']
    lines, chk = {}, {}
    for site, k, v in decisions:
        addr, target = F.SITES[site]
        ghit = mine[site][0][0] + k - 1          # hits of one function are consecutive
        if site == 'pick':
            chk[ghit] = (site, k, v)
        if site == 'cursor':
            v = F.TABLE + 4 * v
        lines.setdefault(addr, []).append('w%d:%s=%x' % (ghit, target, v))
    if control:
        first = mine['pick'][0][0]
        chk = {first + i: ('pick', i + 1, p[1]) for i, p in enumerate(mine['pick'])}
    want = (legal_check() or control) and bool(chk)
    bp = os.path.join(d, 'knot-bp-%s.txt' % tag)
    log = os.path.join(d, 'knot-log-%s.txt' % tag)
    with open(bp, 'w') as f:
        if control:
            f.write('%x %d %s\n' % (F.PICK, max(chk), AVAIL))
        elif not lines:
            f.write('%x\n%x\n%x\n' % (F.PICK, F.ASSIGN, F.DEF))
        for addr, ws in lines.items():
            last = max(int(w[1:].split(':')[0]) for w in ws)
            dump = ' ' + AVAIL if (want and addr == F.PICK) else ''
            f.write('%x %d%s %s\n' % (addr, last, dump, ' '.join(ws)))
    rc, obj, out, w = C.run(d, wrap=[W['dbg'], bp], env_extra={'DBG_OUT': log}, tag='knot' + tag, timeout=120,
                            objname='knot-%s.obj' % tag)
    try:
        if rc or not obj:
            return None, [], []
        bad = []
        if want:
            ev, _wr = F.parse_log(log) if os.path.exists(log) else ([], [])
            seen = {hit: (regs['edi'], avail_of(ds)) for addr, hit, regs, ds in ev if addr == F.PICK and hit in chk}
            W['last_avail'] = seen
            for hit, (site, k, v) in sorted(chk.items()):
                if control:
                    v = seen.get(hit, (v, None))[0]
                av = seen.get(hit, (None, None))[1]
                if av is None or v not in av:
                    bad.append((site, k, v, None if av is None else sorted(av)))
        score, sites = sites_of_obj(W, obj)
        return score, sites, bad
    finally:
        shutil.rmtree(w, ignore_errors=True)
        for p in (bp, log):
            if os.path.exists(p):
                os.remove(p)


def _job(args):
    unit, fn, decisions, tag = args[:4]
    try:
        W = setup(unit, fn)
        return run_state(W, [tuple(x) for x in decisions], '%s-%d' % (tag, os.getpid()), *args[4:])
    except Exception as ex:      # pylint: disable=broad-except
        return None, [('ERR', repr(ex))], []


def gate(r):
    """(score, sites, illegal) -> the score a search may use: None for an illegal set (unless --allow-illegal)"""
    score, _s, bad = r
    return None if (bad and legal_check()) else score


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

def state_stale(st, inputs, base=None):
    """was this saved search measured on another source / header / flag state than the current set? States written
    before the key existed are judged by their base score (base = score of the current build, or None)."""
    if st.get('inputs'):
        return st['inputs'] != inputs
    return base is not None and st.get('base') is not None and abs(base - st['base']) > 0.005


def load_state(out, W=None, restart=False):
    p = os.path.join(out, 'state.json')
    if not os.path.exists(p):
        return None
    with open(p) as f:
        st = json.load(f)
    if W is None:
        return st
    inputs = W['u'].meta.get('inputs')
    base = None if st.get('inputs') else sites_of_obj(W, os.path.join(W['d'], 'ref.obj'))[0]
    if not state_stale(st, inputs, base):
        st['inputs'] = inputs
        return st
    if not restart:
        sys.exit('knot: %s was measured on an older source / header / flags (or another --variant). Run solve again, '
                 'or test its picks on the current build: legal TARGET --decisions %s'
                 % (p, os.path.join(out, 'decisions.txt')))
    n = 1
    while os.path.exists(os.path.join(out, 'stale%d-state.json' % n)):
        n += 1
    for name in ('state.json', 'decisions.txt', 'report.md', 'trials.tsv'):
        if os.path.exists(os.path.join(out, name)):
            os.replace(os.path.join(out, name), os.path.join(out, 'stale%d-%s' % (n, name)))
    print('knot: the source changed since %s was written: moved to stale%d-*, starting a new search' % (p, n))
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
    st = load_state(a.out, W, restart=True)
    if st is None:
        base = run_state(W, [], 'base')[0]
        st = dict(target=a.target, base=base, cur=base, D=[], site='pick', k=a.start, npass=1, log=[],
                  inputs=W['u'].meta.get('inputs'))
    sites_order = ['pick', 'cursor'] if a.site == 'both' else [a.site]
    if st['site'] not in sites_order:
        st['site'], st['k'] = sites_order[0], a.start
    pool = Pool(unit, fn, a.jobs)
    if st['D'] and legal_check() and not st.get('legal'):
        # a state written before the legality check (or with --allow-illegal): make it legal, then go on from there
        D, cur, dropped = repair(pool, st['D'])
        if dropped:
            print('legality: dropped %s; %.2f -> %.2f (legal); next pass starts at pick 1' % (
                ', '.join(dec_text(x) for x in dropped), st['cur'], cur), flush=True)
            st.update(D=D, cur=cur, site=sites_order[0], k=1)
        st['legal'] = True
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
            for c, r in zip(cands, res):
                score, raw = gate(r), r[0]
                tsv.write('%d\t%s\t%d\t%s\t%s%s\n' % (st['npass'], site, k, c[-1][2] if len(c) > len(rest) else 'drop',
                                                     '' if score is None else '%.3f' % score,
                                                     '\tillegal %.3f' % raw if r[2] and raw is not None else ''))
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
    st['legal'] = legal_check()
    save_state(a.out, st)
    pool.close()
    print('done: %.2f -> %.2f with %d decisions (%s/decisions.txt); next: knot.py prune' % (
        st['base'], st['cur'], len(st['D']), a.out))
    return 0


def cmd_prune(a):
    unit, fn = split_target(a.target)
    W = setup(unit, fn)
    st = load_state(a.out, W)
    if st is None:
        sys.exit('no state in %s: run solve first' % a.out)
    regs = regions(W['addr'])
    pool = Pool(unit, fn, a.jobs)
    D = [list(d) for d in st['D']]
    if legal_check():
        D = repair(pool, D)[0]
    (base, bsites, _), (cur, csites, _) = pool.map([[], D])
    # minimal set: drop, latest first, anything whose removal does not lower the score
    changed = True
    while changed and D:
        changed = False
        res = pool.map([[d for d in D if d != x] for x in D])
        drops = [(sc - cur, x) for x, sc in zip(D, map(gate, res)) if sc is not None and sc >= cur - EPS]
        if drops:
            drops.sort(key=lambda t: -t[0])
            x = drops[0][1]
            D = [d for d in D if d != x]
            cur, csites, _ = pool.map([D])[0]
            changed = True
            print('  dropped %s (score %.2f)' % (dec_text(x), cur), flush=True)
    res = pool.map([[d for d in D if d != x] for x in D])
    pool.close()
    foot = []
    for x, (sc, sites) in zip(D, [(gate(r), r[1]) for r in res]):
        ch = changed_regions(regs, csites, sites) if sc is not None else []
        mine = set((cls, tuple(O), tuple(R)) for _oa, cls, _n, O, R in csites)
        sample = [(oa, O, R) for oa, cls, _n, O, R in sites if (cls, tuple(O), tuple(R)) not in mine][:3]
        foot.append(dict(dec=x, without=sc, share=None if sc is None else cur - sc, regions=ch,
                         sample=[[oa, O[:3], R[:3]] for oa, O, R in sample]))
    st.update(D=D, cur=cur, pruned=True, foot=foot, base=base, legal=legal_check())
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
         ('LEGAL set (kl1 check: every forced pick is in its range\'s available set, c2\'s own conflict data); '
          'share "legal" = dropping it makes the set illegal (kept for legality, not for score).' if st.get('legal') else
          'UNCHECKED set (--allow-illegal or written before the legality check): forced code may be wrong; '
          'run `knot.py legal TARGET --out DIR`.'),
         'The set is a work list for source mapping.', '',
         '## Regions: diff instruction lines by group, current source vs under the forced set', '',
         map_table(regs, [tuple(s) for s in st['map_base']], [tuple(s) for s in st['map_forced']]), '',
         '## Decisions (c2 order), score share, regions touched when dropped', '',
         '| decision | share | regions | sample (orig / ours without it) |', '|---|---|---|---|']
    foot = st.get('foot', [])
    for f in foot:
        smp = ' ;; '.join('0x%x %s / %s' % (oa, '; '.join(O), '; '.join(R)) for oa, O, R in f['sample'][:2])
        L.append('| %s | %s | %s | %s |' % (dec_text(f['dec']), ('legal' if st.get('legal') else '') if f['share'] is None
                                           else '%.2f' % f['share'],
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


def repair(pool, D):
    """make a forced set legal: take its EARLIEST illegal pick, try every register of that pick's available set and
    the drop, keep the best legal result; if none is legal yet (a later pick is illegal too), drop it and go on.
    Falls back to the empty set when the repaired set scores below the unforced base.
    -> (legal D, score, [dropped / replaced decisions])"""
    D, changed = [list(d) for d in D], []
    while True:
        (score, _s, bad), (base, _b, _x) = pool.map([D, []])
        if not bad:
            if changed and score is not None and base is not None and score < base - EPS:
                print('repair: %.2f is below the unforced %.2f: starting from the empty set' % (score, base))
                return [], base, [list(d) for d in D] + changed
            return D, score, changed
        site, k, v, av = bad[0]
        x = next(d for d in D if d[0] == site and d[1] == k)
        rest = [d for d in D if d is not x]
        cands = [[d if d is not x else [site, k, r] for d in D] for r in (av or []) if r != v] + [rest]
        res = pool.map(cands)
        ok = [(gate(r), c) for c, r in zip(cands, res) if gate(r) is not None]
        D = max(ok, key=lambda t: t[0])[1] if ok else rest
        changed.append(x)


def cmd_legal(a):
    unit, fn = split_target(a.target)
    W = setup(unit, fn)
    if a.control:
        score, _s, bad = run_state(W, [], 'ctl', True)
        print('%s control: %d unforced picks checked, %d outside their logged available set (must be 0), score %.2f' % (
            a.target, len(W['mine']['pick']), len(bad), score or 0))
        hist = collections.Counter(len(av) if av is not None else -1 for _v, av in W.get('last_avail', {}).values())
        print('  available-set sizes (size: picks): %s' % ', '.join('%d: %d' % kv for kv in sorted(hist.items())))
        for site, k, v, av in bad[:20]:
            print('  pick %d %s avail %s' % (k, RNAME.get(v, v), av))
        return 1 if bad else 0
    st = load_state(a.out, W) if a.out and not a.decisions else None
    if a.decisions:
        D = [list(d) for d in W['F'].read_decisions(a.decisions)]
    elif st:
        D = [list(d) for d in st['D']]
    else:
        sys.exit('legal: --out DIR with a state.json or --decisions FILE')
    score, _s, bad = run_state(W, D, 'legal')
    badk = {(s, k): av for s, k, _v, av in bad}
    print('%s: %d decisions, score %.2f, %s' % (a.target, len(D), score or 0,
                                               'LEGAL' if not bad else '%d ILLEGAL' % len(bad)))
    for d in D:
        av = badk.get((d[0], d[1]), 0)
        print('  %-14s %s' % (dec_text(d), 'ok' if av == 0 else 'ILLEGAL: available %s' % (
            '?' if av is None else ' '.join(RNAME.get(r, str(r)) for r in av))))
    if not a.repair:
        return 1 if bad else 0
    pool = Pool(unit, fn, a.jobs)
    D2, cur, changed = repair(pool, D)
    pool.close()
    print('repaired: %.2f with %d decisions (changed / dropped: %s)' % (cur, len(D2), ', '.join(map(dec_text, changed))))
    for d in D2:
        print('  ' + dec_text(d))
    if st is not None and a.out and not a.decisions:
        st.setdefault('D_unchecked', st['D'])
        st.setdefault('cur_unchecked', st['cur'])
        st.update(D=D2, cur=cur, legal=True, site='pick', k=1, pruned=False)
        save_state(a.out, st)
        print('state saved: `knot.py solve %s --out %s%s` runs a legal pass from pick 1, then prune' % (
            a.target, a.out, ' --variant ' + a.variant if a.variant else ''))
    return 0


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

# ---------------------------------------------------------------- cursor-shift trial (rr1)
STEP_TEXT = {1: 'ONE MORE step', 2: 'ONE FEWER step'}
STEP_LEVER = {
    1: 'add a round-robin temporary in the window: a `?:` / `(c != 0) + k` value written inside the call argument or '
       'subscript instead of an if/else named local; a named block-local value spelled out at each use (LP4); a '
       'free function instead of a member call on a loaded object (LP1 reversed); a zero-fill for-loop instead of an '
       'aggregate initialiser `= {0, ..}` (rrc2); a named argument local spelled inline in the argument (rrc2)',
    2: 'remove a round-robin temporary in the window: `?:` inside an argument / subscript / one-use initialiser -> '
       '`T v; if (c) v = a; else v = b;` (fx15); name a value read 2+ times in one block (LP4); member call with '
       'hidden this (LP1); name a whole pushed argument that loads a member: `int size = m_n * h * 8; f(size)` '
       '(rrc2); an aggregate initialiser instead of a zero-fill loop (rrc2)',
}


def def_lines(unit, fn, src=None):
    """K (1-based, non-precoloured definitions = the numbering of `cursor K`) -> (source line, IL text, path, reg)
    from tools/reglog.py --defs (one compile under the logger)."""
    upath = src or os.path.join(ROOT, 'src', unit)
    out = subprocess.run([sys.executable, os.path.join(HERE, 'reglog.py'), upath, '--fn', fn, '--defs'], cwd=ROOT,
                         capture_output=True, text=True, encoding='latin-1').stdout
    text = open(upath, encoding='latin-1').read().split('\n')
    first = 0
    for i, l in enumerate(text):
        if re.search(r'//\s*FUNCTION:\s*LEGORACERS2\s+%s\b' % fn, l, re.I):
            for j in range(i + 1, min(i + 4, len(text))):
                if re.search(r'\w+\s*\(', text[j]):
                    first = j + 1
                    break
            break
    km, k = {}, 0
    for line in out.splitlines():
        m = re.search(r'^\s*L(\d+)\s+(.*?)\s+t\d+ := (\S+) (rr|hint|pre|other\S*)(.*)$', line)
        if not m or m.group(4) == 'pre':
            continue
        k += 1
        # the pick's own conflict facts (rrc3): `skip=edx(conflict),..` = registers the cursor passed because they
        # were busy / interfering, `busy=ecx` = a register the pick found occupied
        note = ' '.join(re.findall(r'(?:skip|busy)=\S+', m.group(5).split(';')[0]))
        km[k] = (first + int(m.group(1)), ' '.join(m.group(2).split())[:46], m.group(4)[:5], m.group(3), note)
    return km


def window_diagnosis(e, window):
    """rrc3 (0x40bb20): what a cursor event can stand for besides an added / removed rr temporary, read off our own
    picks in the window. A forced cursor step at K is the same decision whether the original (a) has one more / fewer
    rr temp, (b) has a register busy (conflict skip) that ours has free, or the reverse, or (c) takes the HINT path at a
    definition where ours picks round robin (a constant / select into a named global web: `mode = 0 ..` hinted to the
    web's register, 0 steps) - the score cannot tell them apart, the window's picks can."""
    out = []
    for k, ln, il, path, reg, note in window:
        if note and 'skip=' in note:
            out.append('K%d L%d: ours SKIPPED %s -> if that register is free there in the original, the '
                       'original is one step BEHIND ours from here (ONE FEWER): find the value holding it (a global '
                       'web colour: run tools/tiekey.py first; a longer live range; a precoloured this / call operand)'
                       % (k, ln, note.split('skip=')[1].split()[0]))
        elif note and 'busy=' in note:
            out.append('K%d L%d: %s was busy at this pick in ours' % (k, ln, note.split('busy=')[1].split()[0]))
        if path.startswith('other'):
            out.append('K%d L%d: CALLEE-SAVED FALLBACK in ours (%s, path other@1073cc6c: no scratch register free / '
                       'the temp spans a call); it does NOT move the cursor. If the original has a scratch register '
                       'here, it is ONE step on from here - and the reverse: an original esi/edi/ebx for a block-local '
                       'value = all three scratch busy there (e.g. load-load-store-store instead of interleaved '
                       'copies, 0x41d360 [ecx+0x34] -> esi)' % (k, ln, reg))
        if path == 'rr' and re.match(r'mov t\d+ <- (0|k\d+|-?\d+)$', il):
            out.append('K%d L%d: constant definition picked round robin in ours; in the original it may take the HINT '
                       'path (0 steps) = the value is a named global web written on two paths (`T v; if (c) v = a; else '
                       'v = b;`, fx15) - or the reverse for ONE MORE' % (k, ln))
    if e['step'] == 1:
        out.append('ONE MORE in the original can also be a CONFLICT SKIP there: a value live across definition %d in '
                   'the original (precoloured this / shift count / call argument evaluated earlier, a global web in '
                   'that register) that ours has elsewhere or dead: compare the original\'s live registers at the '
                   'window with ours before adding a temporary' % e['k'])
    return out


def global_precheck(unit, fn):
    """rrc3: local-pass events measured while a GLOBAL range has the wrong register are masked (a global web colour
    decides which registers a local pick finds busy). -> tiekey's VERDICT line (one logger compile, ~1 min)."""
    try:
        out = subprocess.run([sys.executable, os.path.join(HERE, 'tiekey.py'), os.path.join('src', unit), '--fn', fn],
                             cwd=ROOT, capture_output=True, text=True, encoding='latin-1', timeout=900).stdout
    except Exception:      # pylint: disable=broad-except
        return None
    v = [l for l in out.splitlines() if l.startswith('VERDICT')]
    return v[0] if v else None


def cursors_under(W, D, nat):
    """the cursor before every definition of the function with the cursor decisions D in place (one logging run)
    -> (list, True); (nat, False) when the log cannot be read."""
    F, d, mine = W['F'], W['d'], W['mine']
    first, n = mine['cursor'][0][0], len(mine['cursor'])
    ws = ['w%d:%s=%x' % (first + k - 1, F.SITES['cursor'][1], F.TABLE + 4 * v) for _s, k, v in D]
    tag = 'cur-%d' % os.getpid()
    bp = os.path.join(d, 'knot-bp-%s.txt' % tag)
    log = os.path.join(d, 'knot-log-%s.txt' % tag)
    with open(bp, 'w') as f:
        f.write('%x abs+0x%x:1 %s\n' % (F.DEF, F.CURSOR, ' '.join(ws)))
    w = None
    try:
        _rc, _obj, _out, w = W['C'].run(d, wrap=[W['dbg'], bp], env_extra={'DBG_OUT': log}, tag='knot' + tag,
                                        timeout=300, objname='knot-%s.obj' % tag)
        ev, _wr = F.parse_log(log) if os.path.exists(log) else ([], [])
        got = {hit - first + 1: (ds[0][0] - F.TABLE) // 4 for addr, hit, _r, ds in ev
               if addr == F.DEF and first <= hit < first + n and ds and ds[0]}
        if len(got) == n and all(0 <= v < 3 for v in got.values()):
            out = [got[k] for k in range(1, n + 1)]
            for _s, k, v in D:
                out[k - 1] = v
            return out, True
    except Exception:      # pylint: disable=broad-except
        pass
    finally:
        if w:
            shutil.rmtree(w, ignore_errors=True)
        for p in (bp, log):
            if os.path.exists(p):
                os.remove(p)
    return list(nat), False


def shift_search(W, pool, a, regs, lines, say=print):
    """greedy cursor-shift events -> (base, cur, events); event = dict(k, step, value, gain, score, k0, k1, regions)"""
    base, bsites, _ = run_state(W, [], 'shbase-%d' % os.getpid())
    nat0 = [v for _, v in W['mine']['cursor']]
    n = len(nat0)
    if base is None:
        return None, None, []
    if base >= 100 - EPS or n < 2 or any(not 0 <= v < 3 for v in nat0):
        return base, base, []
    nat, D, cur, csites, events = list(nat0), [], base, bsites, []
    t0 = time.time()

    def sc(memo, c):
        return memo[c][0] if memo[c][0] is not None else -1.0

    for _rnd in range(a.max_events):
        memo = {}

        def trial(cands):
            todo = [c for c in cands if c not in memo]
            res = pool.map([D + [['cursor', k, (nat[k - 1] + s) % 3]] for k, s in todo])
            for c, r in zip(todo, res):
                memo[c] = r
        used = set(d[1] for d in D)
        # a shift at K and at K+1 differ only when definition K took a round-robin pick (the cursor moved)
        pts = [k for k in range(1, n + 1) if (k == 1 or nat[k - 1] != nat[k - 2]) and k not in used
               and a.start <= k <= (a.to or n)]
        if not pts:
            break
        g = a.grid
        grid = pts if (not g or len(pts) <= g) else sorted(set(pts[int(round(i * (len(pts) - 1) / float(g - 1)))]
                                                                for i in range(g)))
        trial([(k, s) for k in grid for s in (1, 2)])
        best = max(memo, key=lambda c: (sc(memo, c), c[0]))
        bc0, _ = by_region(regs, csites)

        def cleared(c):
            """diff lines removed in regions that got better (a shift placed too early also damages the regions
            between it and the real event, so the total score alone hides small / late events)"""
            if memo[c][0] is None:
                return 0
            nc0, _ = by_region(regs, memo[c][1])
            return sum(max(0, sum(bc0[i].values()) - sum(nc0.get(i, {}).values())) for i in bc0)
        if sc(memo, best) > cur + EPS:
            s = best[1]
            gi = grid.index(best[0])
            lo, hi = (grid[gi - 1] if gi else pts[0]), (grid[gi + 1] if gi + 1 < len(grid) else pts[-1])
        else:
            # stage 2: the latest grid point that still clears regions brackets the event from below
            gain = {c: cleared(c) for c in memo}
            top = max(gain.values())
            if top <= 0:
                break
            s = max(gain, key=lambda c: (gain[c], sc(memo, c)))[1]
            kg = max(k for (k, s2) in gain if s2 == s and gain[(k, s)] * 2 >= max(gain[c] for c in gain if c[1] == s))
            gi = grid.index(kg)
            lo, hi = kg, (grid[gi + 1] if gi + 1 < len(grid) else pts[-1])
        while time.time() - t0 < a.max_seconds:
            tested = sorted(k for (k, s2) in memo if s2 == s and lo <= k <= hi)
            top = max(sc(memo, (k, s)) for k in tested)
            plateau = [k for k in tested if sc(memo, (k, s)) >= top - EPS]
            inner = set()
            for bk, edge in ((plateau[-1], 1), (plateau[0], -1)):
                j = tested.index(bk) + edge
                other = tested[j] if 0 <= j < len(tested) else (hi + 1 if edge == 1 else lo - 1)
                inner.update(k for k in pts if min(bk, other) < k < max(bk, other) and lo <= k <= hi
                             and (k, s) not in memo)
            inner = sorted(inner)
            if not inner:
                break
            m = max(2, a.jobs)
            pick = inner if len(inner) <= m else sorted(set(inner[int(round(x * (len(inner) - 1) / float(m - 1)))]
                                                             for x in range(m)))
            trial([(k, s) for k in pick])
        tested = sorted(k for (k, s2) in memo if s2 == s and lo <= k <= hi)
        top = max(sc(memo, (k, s)) for k in tested)
        if top <= cur + EPS:
            break
        plateau = [k for k in tested if sc(memo, (k, s)) >= top - EPS]
        k2 = plateau[-1]
        k1 = k2
        for k in reversed(plateau):         # run of neighbouring points ending at k2
            if pts.index(k1) - pts.index(k) <= 1:
                k1 = k
        prev = [k for k in pts if k < k1]
        score, sites, _bad = memo[(k2, s)]
        ch = changed_regions(regs, csites, sites)
        bc, _ = by_region(regs, csites)
        nc, _ = by_region(regs, sites)
        e = dict(k=k2, step=s, value=(nat[k2 - 1] + s) % 3, natural=nat[k2 - 1], gain=score - cur, score=score,
                 k1=k1, k0=prev[-1] if prev else 1,
                 regions=[(regs[i][2], sum(bc.get(i, {}).values()), sum(nc.get(i, {}).values())) for i in ch],
                 trials=len(memo))
        events.append(e)
        D.append(['cursor', k2, e['value']])
        say('EVENT %d: cursor %d %d (%s instead of %s) = the original has %s before definition %d: %.2f -> %.2f '
            '(%+.2f, %d runs)' % (len(events), k2, e['value'], SCRATCH[e['value']], SCRATCH[e['natural']],
                                  STEP_TEXT[s], k2, cur, score, score - cur, len(memo)))
        say('   regions changed: %s' % (' '.join('%s(%d>%d)' % tuple(r) for r in e['regions']) or '-'))
        cur, csites = score, sites
        if cur >= 100 - EPS or time.time() - t0 > a.max_seconds:
            break
        nat2, exact = cursors_under(W, D, nat)
        if not exact:                       # estimate: everything after the event is s steps on
            nat2 = [v if k < k2 else (v + s) % 3 for k, v in enumerate(nat, 1)]
            nat2[k2 - 1] = e['value']
            say('   (cursor log not readable: later cursors estimated)')
        nat = nat2
    if not events and getattr(a, 'pairs', 0) and time.time() - t0 < a.max_seconds:
        cur, D, events = pair_search(W, pool, a, regs, nat0, base, bsites, t0, say)
    return base, cur, events


def pair_search(W, pool, a, regs, nat, base, bsites, t0, say=print):
    """two-event window (rrc2, 0x4cc300): the original is s steps off for definitions K1..K2-1 only (one construct adds
    a step, a later one removes it, or the reverse). Forced as `cursor K1 nat+s` + `cursor K2 nat` (the natural value
    = the restoring shift); K2 among the next a.pairs round-robin points after K1. Each half alone damages the regions
    after it, so the single-event search cannot see such rows."""
    n = len(nat)
    pts = [k for k in range(1, n + 1) if (k == 1 or nat[k - 1] != nat[k - 2]) and a.start <= k <= (a.to or n)]
    cands = [(k1, k2, s) for i, k1 in enumerate(pts) for k2 in pts[i + 1:i + 1 + a.pairs] for s in (1, 2)]
    memo = {}
    say('PAIRS: %d windows (K1, K2 among the next %d rr points, both directions)' % (len(cands), a.pairs))
    step = max(6, 2 * a.jobs)
    for i in range(0, len(cands), step):
        if time.time() - t0 > a.max_seconds:
            say('   (time box: %d of %d windows tried)' % (i, len(cands)))
            break
        part = cands[i:i + step]
        res = pool.map([[['cursor', k1, (nat[k1 - 1] + s) % 3], ['cursor', k2, nat[k2 - 1]]] for k1, k2, s in part])
        memo.update(zip(part, res))
    ok = [c for c in memo if memo[c][0] is not None]
    if not ok:
        return base, [], []
    best = max(ok, key=lambda c: (memo[c][0], -(c[1] - c[0])))
    score, sites, _bad = memo[best]
    if score <= base + EPS:
        say('PAIRS: no window raises the score (best %.2f at K%d..K%d)' % (score, best[0], best[1]))
        return base, [], []
    k1, k2, s = best
    prev = [k for k in pts if k < k1]
    ch = changed_regions(regs, bsites, sites)
    bc, _ = by_region(regs, bsites)
    nc, _ = by_region(regs, sites)
    regions_ = [(regs[i][2], sum(bc.get(i, {}).values()), sum(nc.get(i, {}).values())) for i in ch]
    e1 = dict(k=k1, step=s, value=(nat[k1 - 1] + s) % 3, natural=nat[k1 - 1], gain=score - base, score=score,
              k1=k1, k0=prev[-1] if prev else 1, regions=regions_, trials=len(memo))
    pk = [k for k in pts if k < k2]
    e2 = dict(k=k2, step=3 - s, value=nat[k2 - 1], natural=(nat[k2 - 1] + s) % 3, gain=0.0, score=score,
              k1=k2, k0=pk[-1] if pk else k1, regions=[], trials=0)
    say('EVENT PAIR: cursor %d %d + cursor %d %d = the original has %s before definition %d and %s before %d: '
        '%.2f -> %.2f (%d runs)' % (k1, e1['value'], k2, e2['value'], STEP_TEXT[s], k1, STEP_TEXT[3 - s], k2,
                                    base, score, len(memo)))
    say('   regions changed: %s' % (' '.join('%s(%d>%d)' % tuple(r) for r in regions_) or '-'))
    return score, [['cursor', k1, e1['value']], ['cursor', k2, e2['value']]], [e1, e2]


def cmd_shift(a):
    unit, fn = split_target(a.target)
    W = setup(unit, fn)
    regs = regions(W['addr'])
    n = len(W['mine']['cursor'])
    print('%s: %d definition picks' % (a.target, n), flush=True)
    gv = None
    if not getattr(a, 'no_precheck', True) and not os.environ.get('KNOT_SRC'):
        gv = global_precheck(unit, fn)
        if gv:
            print('GLOBAL PRECHECK (tiekey): ' + gv, flush=True)
            if not gv.startswith('VERDICT LOCAL'):
                print('   a GLOBAL range has the wrong register: fix it first (tiekey FLIP / statement order), then re-run '
                      'shift - local levers measured on wrong global colours are masked (rrc3, 0x40bb20: gs/cps order '
                      '+ an if/else local, each flat or negative alone)', flush=True)
    pool = Pool(unit, fn, a.jobs)
    try:
        base, cur, events = shift_search(W, pool, a, regs, None, say=lambda t: print(t, flush=True))
    finally:
        pool.close()
    if events and not a.no_lines:
        lines = def_lines(unit, fn, os.environ.get('KNOT_SRC'))
        if len(lines) != n:
            print('   (reglog lists %d definitions, the saved set %d: source windows not shown)' % (len(lines), n))
            lines = {}
        for i, e in enumerate(events, 1):
            if not lines:
                break
            e['lines'] = (lines.get(e['k0'], (0,))[0], lines.get(e['k'], (0,))[0])
            e['window'] = [(k,) + tuple(lines[k]) for k in range(e['k0'], e['k'] + 1) if k in lines]
            print('WINDOW %d (%s before definition %d): definitions %d..%d, source lines %d..%d; the step is added / '
                  'removed here (same score for a shift at %d..%d)' % (i, STEP_TEXT[e['step']], e['k'], e['k0'], e['k'],
                                                                       e['lines'][0], e['lines'][1], e['k1'], e['k']))
            for k, ln, il, path, reg, note in e['window']:
                print('     K%-4d L%-5d %-5s %-4s %-46s %s%s' % (k, ln, path, reg, il, note,
                                                                 '   <- first pick that wants the shift'
                                                                 if k == e['k1'] else ''))
            print('   lever: ' + STEP_LEVER[e['step']])
            e['diagnosis'] = window_diagnosis(e, e['window'])
            prev = [w for w in e['window'] if w[0] < e['k1'] and w[3] == 'rr']
            if prev:
                # cs2 (Dec 5, rule LP9): a forced shift at K can equally mean "the rr def before K is NOT rr in the
                # original" (a global web keeps that register, the cursor stays): ONE MORE + a busy skip and ONE FEWER
                # land on the same register. Source form: the value named in a local read after another statement.
                k, ln, il, path, reg, note = prev[-1]
                e['diagnosis'].append(
                    'LP9 alternative: K%d (L%d `%s`, %s) may be a GLOBAL web in the original, not an rr def (cursor stays '
                    'at %s): name that value in a local and read it after an intervening statement (`T v = expr; <other '
                    'statement>; use(v);` - in the very next statement the front end folds the local, LP3). 0x4f3980: '
                    '`unsigned short id = m_nextId; *(unsigned int*) buffer = total; *(unsigned short*) (buffer + 6) = '
                    'id;` 97.01 -> 100' % (k, ln, il.strip(), reg, reg))
            for t in e['diagnosis']:
                print('   check: ' + t)
    if base is None:
        print('SHIFT %s: base build not scored' % a.target)
        return 1
    dec = ['cursor %d %d' % (e['k'], e['value']) for e in events]
    print('SHIFT %s: %.2f -> %.2f with %d cursor event(s)%s' % (
        a.target, base, cur, len(events), (': ' + '; '.join(dec)) if dec else
        ' (no single cursor shift raises the score: not a round-robin rotation, or masked by other residue)'))
    res = dict(target=a.target, base=base, cur=cur, ndefs=n, events=events, global_precheck=gv)
    if a.out:
        os.makedirs(a.out, exist_ok=True)
        with open(os.path.join(a.out, 'shift-decisions.txt'), 'w') as f:
            f.write('# knot.py shift %s  base %.2f -> %.2f\n%s\n' % (a.target, base, cur, '\n'.join(dec)))
        json.dump(res, open(os.path.join(a.out, 'shift.json'), 'w'), indent=1)
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)
    return 0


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
    p = sub.add_parser('shift', help='cursor-shift trial: where the local-pass round robin wants a step more / fewer')
    p.add_argument('target')
    p.add_argument('--out')
    p.add_argument('--json', help='write the result (events) to this file')
    p.add_argument('--grid', type=int, default=12, help='coarse points per round (0 = every definition)')
    p.add_argument('--max-events', type=int, default=4)
    p.add_argument('--jobs', type=int, default=6)
    p.add_argument('--max-seconds', type=float, default=540)
    p.add_argument('--from', dest='start', type=int, default=1)
    p.add_argument('--to', type=int, default=0)
    p.add_argument('--no-lines', action='store_true', help='skip the reglog compile (no source windows)')
    p.add_argument('--no-precheck', action='store_true', help='skip the tiekey global-colour precheck (~1 min)')
    p.add_argument('--pairs', type=int, default=0, metavar='N',
                   help='when no single event helps: try two-event windows (shift at K1, natural again at K2, K2 among '
                        'the next N round-robin points; rrc2). ~2*N runs per rr point')
    p = sub.add_parser('legal', help='legality of a forced set (state of --out or --decisions FILE); --repair, --control')
    p.add_argument('target')
    p.add_argument('--out')
    p.add_argument('--decisions')
    p.add_argument('--control', action='store_true', help='no forcing: every natural pick must be in its set')
    p.add_argument('--repair', action='store_true', help='make the set legal (state saved when --out)')
    p.add_argument('--jobs', type=int, default=6)
    for q in sub.choices.values():
        q.add_argument('--variant', help='work on this variant source of the unit instead of src/ (own saved set)')
        if q is not sub.choices['legal']:
            q.add_argument('--allow-illegal', action='store_true',
                           help='old behaviour: accept forced picks outside the available set (upper bound only)')
    a = ap.parse_args()
    if getattr(a, 'allow_illegal', False):
        os.environ['KNOT_LEGAL'] = '0'
    if getattr(a, 'variant', None):
        os.environ['KNOT_SRC'] = os.path.abspath(a.variant)
    if getattr(a, 'out', None):
        a.out = os.path.abspath(a.out)
    return {'map': cmd_map, 'solve': cmd_solve, 'prune': cmd_prune, 'report': cmd_report, 'local': cmd_local, 'legal': cmd_legal,
            'shift': cmd_shift}[a.cmd](a)


if __name__ == '__main__':
    sys.exit(main() or 0)
