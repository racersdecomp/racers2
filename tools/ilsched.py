#!/usr/bin/env python
"""ilsched.py - IL edit -> SCHEDULER INPUT -> issue order, measured pair by pair (deep13, 2026-11-28).

  python tools/ilsched.py UNIT.cpp:0xADDR ... | --list FILE   [--kinds a,b] [--max N] [--jobs J] [--out DIR]
  python tools/ilsched.py --tally DIR/pairs.tsv

For each function: capture the unit (ilsolve's machinery), enumerate ilsolve's level-1 IL edits, run c2 on each edited
IL UNDER THE SCHEDULER LOGGER (the breakpoints of tools/schedlog.py, wrapped around c2replay's driver) and compare
every scheduling window of the function with the unedited run:
  W   the windows changed (count / cut)                       R   instructions or registers changed in the window
  O   same instructions, other PRE-SCHEDULE order             P   fp-pseudo entries (0x162) added / removed / moved
  E   same instructions, other dependence edges               H   same edges, other heights / priorities (knock-on)
  ORD the final code order differs.
An order change with no R is a SCHEDULER pair. For each one the delta is REPLAYED on the base window (schedsim):
  P-only : base + the edited run's pseudo entries (schedwhy.insert_pseudo, same producer / consumer / place)
  O-only : base with the edited run's pre-schedule order (edges re-derived by schedwhy.reorder)
and the replay is compared with the edited run's real order (`model=ok` / `model=FAIL`). Output: DIR/pairs.tsv
(one row per (edit, changed window)), DIR/edits.tsv (one row per edit: score vs the original, classes), and a tally.
"""
import argparse
import collections
import os
import shutil
import sys
import threading
import queue
import re
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import c2replay as C          # noqa: E402
import ilsolve as S           # noqa: E402
import schedlog as SL         # noqa: E402
import schedsim as ss         # noqa: E402
import schedwhy as W          # noqa: E402
import tiepredict as tp       # noqa: E402

PSEUDO = (0x162, 0x8, 0x1ae)


def bp_text():
    return ('%x [ecx+0x18]+0:24\n' % tp.FN_START + '%x edx+0:5\n' % SL.WIN +
            '%x ecx+0:16 [ecx+0x1c]+0:8 abs+0x%x:1 %s\n' % (SL.PICK, SL.CYCLE, SL.operand_spec()) +
            '%x ecx+0:6\n' % SL.EDGE)


class Runner:
    def __init__(self, root, n):
        self.root = os.path.abspath(root)
        self.free = queue.Queue()
        for i in range(n):
            self.free.put(i)
        self.made = set()
        self.lock = threading.Lock()
        self.dbg = tp.build_dbg()

    def run(self, d, files, filt):
        i = self.free.get()
        try:
            dst = os.path.join(self.root, 'w%d' % i, os.path.basename(d))
            with self.lock:
                if (i, d) not in self.made:
                    shutil.rmtree(dst, ignore_errors=True)
                    os.makedirs(dst)
                    for f in os.listdir(d):
                        p = os.path.join(d, f)
                        if os.path.isfile(p):
                            shutil.copyfile(p, os.path.join(dst, f))
                    self.made.add((i, d))
            lg = os.path.join(self.root, 'w%d' % i, 'lg')
            shutil.rmtree(lg, ignore_errors=True)
            os.makedirs(lg)
            bp = os.path.join(lg, 'bp.txt')
            open(bp, 'w').write(bp_text())
            rc, obj, out, wd = C.run(dst, files=files, tag='s', wrap=[self.dbg, bp],
                                     env_extra={'DBG_OUT': os.path.join(lg, 'log.txt')}, timeout=600)
            wins = None
            keep = None
            if rc == 0 and obj and os.path.exists(os.path.join(lg, 'log.txt')):
                _, wins = SL.parse_log(lg, filt)
                keep = os.path.join(self.root, 'w%d' % i, 'last.obj')
                os.replace(obj, keep)
            shutil.rmtree(wd, ignore_errors=True)
            return rc, keep, wins, i
        except Exception:
            self.free.put(i)
            raise

    def release(self, i):
        self.free.put(i)


# --------------------------------------------------------------------------------------------- window comparison
def txt(n):
    return SL.node_text(n)


def pre(w):
    return sorted(w['picks'], key=lambda p: w['nodes'][p]['order'])


def code(w, seq):
    return [p for p in seq if w['nodes'][p]['op'] not in PSEUDO]


def names(w, seq):
    """node -> (text, occurrence) over the code nodes in seq (pre-order)"""
    cnt = collections.Counter()
    out = {}
    for p in seq:
        t = txt(w['nodes'][p])
        out[p] = (t, cnt[t])
        cnt[t] += 1
    return out


def pseudo_places(w, nm=None):
    """fp-pseudo entries as (name of the code node before it in pre-order, producer name, consumer name)"""
    nodes = w['nodes']
    nm = nm or canon_names(w, code(w, pre(w)))
    out = []
    last = None
    for p in pre(w):
        if nodes[p]['op'] in PSEUDO:
            if nodes[p]['op'] == 0x162:
                # producer = the x87 def-use predecessor with the longest latency (the value the entry stands for;
                # the others are the stack's older entries at latency 0), latest in pre-order on a tie;
                # consumer = a def-use successor, else a use-def one
                pr = sorted(((e[3], nodes[e[0]]['order'], e[0]) for e in w['edges'] if e[1] == p and e[2] & 1 and e[0] in nm))
                su = sorted((0 if e[2] & 1 else 1, nodes[e[1]]['order'], e[1]) for e in w['edges'] if e[0] == p and e[1] in nm)
                out.append((nm.get(last), nm.get(pr[-1][2]) if pr else None, nm.get(su[0][2]) if su else None))
        else:
            last = p
    return out


def code_edges(w, nm):
    return sorted((nm[f], nm[t], lat, fl & 0xffffff) for (f, t, fl, lat, f16) in w['edges'] if f in nm and t in nm)


REGS = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp')
SYM = re.compile(r'^sym\d+$')
TOK = re.compile(r'[A-Za-z_]\w*|\d+|\S')


def renaming(wb, we, cb, ce):
    """same pre-order instruction by instruction except a consistent permutation of the integer registers ->
    {edited reg: base reg}, else None"""
    if len(cb) != len(ce):
        return None
    m, r = {}, {}
    for x, y in zip(cb, ce):
        a, b = TOK.findall(txt(wb['nodes'][x])), TOK.findall(txt(we['nodes'][y]))
        if len(a) != len(b):
            return None
        for u, v in zip(a, b):
            if u == v and u not in REGS:
                continue
            if not ((u in REGS and v in REGS) or (SYM.match(u) and SYM.match(v))):
                return None
            if m.setdefault(v, u) != u or r.setdefault(u, v) != v:
                return None
    return m if any(k != v for k, v in m.items()) else None


def names_ren(w, seq, ren):
    cnt = collections.Counter()
    out = {}
    for p in seq:
        t = ' '.join(ren.get(x, x) for x in TOK.findall(txt(w['nodes'][p])))
        out[p] = (t, cnt[t])
        cnt[t] += 1
    return out


def canon_names(w, seq, nosym=False):
    cnt = collections.Counter()
    out = {}
    for p in seq:
        t = ' '.join('sym' if nosym and SYM.match(x) else x for x in TOK.findall(txt(w['nodes'][p])))
        out[p] = (t, cnt[t])
        cnt[t] += 1
    return out


def compare(wb, we, t):
    """-> (classes set, detail dict) for one window pair"""
    cb, ce = code(wb, pre(wb)), code(we, pre(we))
    nb, ne = canon_names(wb, cb), canon_names(we, ce)
    cls = set()
    det = {}
    if sorted(nb.values()) != sorted(ne.values()):
        ren = renaming(wb, we, cb, ce)
        if ren is not None:
            cls.add('r' if any(k in REGS for k in ren) else 's')
            det['ren'] = ren
            ne = names_ren(we, ce, ren)
        if ren is None or sorted(nb.values()) != sorted(ne.values()):
            nb, ne = canon_names(wb, cb, True), canon_names(we, ce, True)
            if sorted(nb.values()) != sorted(ne.values()):
                cls.add('R')
                return cls, det
            cls.add('s')
            det['nosym'] = 1
    fb = [nb[p] for p in code(wb, wb['picks'])]
    fe = [ne[p] for p in code(we, we['picks'])]
    if fb != fe:
        cls.add('ORD')
    if [nb[p] for p in cb] != [ne[p] for p in ce]:
        cls.add('O')
    pb, pe = pseudo_places(wb, nb), pseudo_places(we, ne)
    if pb != pe:
        cls.add('P')
        det['pseudo'] = (len(pb), len(pe), [x for x in pe if x not in pb], [x for x in pb if x not in pe])
    eb, ee = code_edges(wb, nb), code_edges(we, ne)
    if eb != ee:
        cls.add('E')
        det['edges'] = ([x for x in ee if x not in eb][:4], [x for x in eb if x not in ee][:4])
    hb = sorted((nb[p], wb['nodes'][p]['height']) for p in cb)
    he = sorted((ne[p], we['nodes'][p]['height']) for p in ce)
    if hb != he:
        cls.add('H')
    if 'ORD' in cls:
        det['model'] = model_check(wb, we, nb, ne, cls, t)
        if det.get('nosym') and det['model'] == 'FAIL':
            det['model'] = 'n/a(sym)'     # two locals' accesses collapsed to one name: the mapping is ambiguous
        # control: the replay of the edited window itself must give its logged order
        got = [p for p in ss.replay(we, t) if p in ne]
        if got != code(we, we['picks']):
            det['model'] += '/selfFAIL'
        if DUMP[0]:
            import pickle
            DUMP[1] += 1
            pickle.dump((wb, we), open(os.path.join(DUMP[0], 'fail%03d.pkl' % DUMP[1]), 'wb'))
            det['model'] += '#%d' % DUMP[1]
    return cls, det


DUMP = [None, 0]


def flip_mem(w, seq):
    """memory edges follow the pre-schedule order: a may-alias pair whose two ends change places gets the reverse edge
    (kind from the two ends' roles: store -> load 0x20, load -> store 0x40, store -> store 0x80; latency 0)"""
    pos = {p: k for k, p in enumerate(seq)}
    nodes = w['nodes']
    out = []
    flipped = 0
    for (f, to, fl, lat, f16) in w['edges']:
        if fl & 0xe0 and not fl & ~0xe0 & 0xffffff and f in pos and to in pos and pos[f] > pos[to]:
            wf, wt = nodes[to]['f3a'] & 2, nodes[f]['f3a'] & 2
            k = 0x80 if wf and wt else 0x20 if wf else 0x40
            out.append((to, f, k, 0, f16))
            flipped += 1
        else:
            out.append((f, to, fl, lat, f16))
    if not flipped:
        return w
    import copy
    w2 = W.rebuilt(w['nodes'], w['edges'], copy.deepcopy(nodes), out, list(seq))
    w2['fn'] = w.get('fn')
    return w2


def model_check(wb, we, nb, ne, cls, t):
    """replay the base window with the edited run's input delta -> 'ok' / 'FAIL' / 'n/a(...)'.
    Delta = (1) the fp-pseudo entries added / removed (same producer, consumer, place), then (2) the edited run's
    pre-schedule order of the code nodes (every no-code entry glued to the code node before it), with the memory
    edges of the pairs that changed places reversed and the heights recomputed (flip_mem)."""
    target = [ne[p] for p in code(we, we['picks'])]
    inv = {v: k for k, v in nb.items()}
    w2 = wb
    if 'P' in cls:
        pb, pe = pseudo_places(wb, nb), pseudo_places(we, ne)
        for (after, x, y) in [x for x in pe if x not in pb]:
            if x is None or y is None or x not in inv or y not in inv:
                return 'n/a(pseudo-ends)'
            w2, _ = W.insert_pseudo(w2, inv[x], inv[y], inv.get(after, inv[x]))
        for (after, x, y) in [x for x in pb if x not in pe]:
            Ps = [p for p in pre(w2) if w2['nodes'][p]['op'] == 0x162 and
                  any(e[0] == inv.get(x) and e[1] == p for e in w2['edges'])]
            if not Ps:
                return 'n/a(pseudo-rem)'
            w2 = W.remove_pseudo(w2, Ps[0])
    if 'O' in cls:
        seq = [inv[ne[p]] for p in code(we, pre(we))]
        bseq = code(wb, pre(wb))
        for c in bseq:
            if wb['nodes'][c]['op'] == 0x0e and set(bseq[:bseq.index(c)]) != set(seq[:seq.index(c)]):
                return 'n/a(barrier)'      # a statement moved across a call: not a scheduler decision (CROSS-BARRIER)
        bpre = pre(w2)
        full = bpre[:next((k for k, p in enumerate(bpre) if p in nb), 0)]
        for p in seq:
            full.append(p)
            k = bpre.index(p)
            while k + 1 < len(bpre) and bpre[k + 1] not in nb:
                k += 1
                full.append(bpre[k])
        try:
            out = W.try_order(flip_mem(w2, full), full, t)
        except Exception as x:  # pylint: disable=broad-except
            return 'err(%s)' % type(x).__name__
        if out is None:
            return 'n/a(reorder)'
    elif 'P' in cls or 'E' not in cls:
        out = ss.replay(w2, t)
    else:
        return 'n/a(E)'
    got = [nb[p] for p in out if p in nb]
    return 'ok' if got == target else 'FAIL'


# --------------------------------------------------------------------------------------------- driver
def solve(spec, a, sc, R, outp, oute):
    unit, fnaddr = spec.split(':')
    addr = int(fnaddr, 16)
    sargs = argparse.Namespace(out=a.out, jobs=a.jobs, kinds=a.kinds, depth=1, budget=a.max, edit_fn=None)
    So = S.Solver(sargs, sc)
    U = So.unit(unit, None)
    frec = U.u.find(fnaddr)
    exoff, exend, syoff, syend = U.fn_blocks(frec)
    ex0, sy0 = U.u.data['ex'][exoff:exend], U.u.data['sy'][syoff:syend]
    real = U.u.meta.get('real') or os.path.join('src', unit)
    filt = tp.fn_filter(real, fnaddr)
    t = ss.tables(tp.BIN)
    rc, obj, wb, slot = R.run(U.d, U.files_for(frec, ex0, sy0, U.F.fresh), filt)
    try:
        base = sc.score(addr, U.u.meta['unit'], obj) if obj else None
    finally:
        R.release(slot)
    if not wb:
        print('%s: base run failed rc %s' % (fnaddr, rc))
        return
    kinds = set(a.kinds.split(',')) if a.kinds else set(S.ORDER)
    _, eds = So.enumerate(U, frec, ex0, sy0, U.F.fresh, kinds, True)
    skip = set(a.skip.split(',')) if a.skip else set()
    eds = [e for e in eds if e.kind not in skip]
    rank = {'legal': 0, 'nh': 1, 'U': 2}
    eds.sort(key=lambda e: (S.KPRI.get(e.kind, 9), rank.get(e.legal, 3)))
    eds = eds[:a.max]
    print('%s %s: base %.2f, %d windows, %d edits' % (fnaddr, unit, base or -1, len(wb), len(eds)), flush=True)
    lock = threading.Lock()

    def one(e):
        try:
            S.Fn(e.ex, e.sy, U.u.tb, U.u)
            files = e.files if e.files is not None else U.files_for(frec, e.ex, e.sy, e.fresh)
        except Exception:  # pylint: disable=broad-except
            return
        rc, obj, we, slot = R.run(U.d, files, filt)
        try:
            s = sc.score(addr, U.u.meta['unit'], obj) if obj else None
        finally:
            R.release(slot)
        if not we:
            return
        allc = set()
        rows = []
        if len(we) != len(wb):
            allc.add('W')
        else:
            for k, (x, y) in enumerate(zip(wb, we)):
                cls, det = compare(x, y, t)
                allc |= cls
                if 'ORD' in cls:
                    rows.append((k, cls, det))
        with lock:
            oute.write('%s\t%s\t%s\t%.2f\t%.2f\t%s\t%s\n' % (fnaddr, e.kind, e.legal, base or -1, s if s is not None else -1,
                                                            ','.join(sorted(allc)) or '-', e.human[:160]))
            for k, cls, det in rows:
                outp.write('%s\t%s\t%d\t%s\t%s\t%.2f\t%s\t%s\n' % (
                    fnaddr, e.kind, k, ','.join(sorted(cls)), det.get('model', '-'), (s or -1) - (base or 0),
                    repr({x: v for x, v in det.items() if x != 'model'})[:400], e.human[:140]))
            outp.flush()
            oute.flush()
    with ThreadPoolExecutor(a.jobs) as ex:
        list(ex.map(one, eds))


def tally(path):
    c = collections.Counter()
    m = collections.Counter()
    byk = collections.defaultdict(collections.Counter)
    for ln in open(path):
        f = ln.rstrip('\n').split('\t')
        if len(f) < 6 or not f[0].startswith('0x'):
            continue
        cl = set(f[3].split(',')) if ',' in f[3] else set(re.findall('ORD|[A-Za-z]', f[3]))
        cls = ','.join(sorted(cl))
        key = 'sched' if 'R' not in cl else 'R'
        if key == 'sched' and 'r' in cl:
            key = 'sched+ren'
        c[(key, cls)] += 1
        if key.startswith('sched'):
            m[(cls, re.sub('#.*', '', f[4]))] += 1
            byk[f[1]][cls] += 1
    print('pairs by class:')
    for k, v in sorted(c.items(), key=lambda x: -x[1]):
        print('  %-6s %-10s %d' % (k[0], k[1], v))
    print('scheduler pairs, model replay:')
    for k, v in sorted(m.items(), key=lambda x: -x[1]):
        print('  %-10s %-14s %d' % (k[0], k[1], v))
    print('scheduler pairs by edit kind:')
    for k, v in sorted(byk.items()):
        print('  %-10s %s' % (k, dict(v)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('specs', nargs='*')
    ap.add_argument('--list')
    ap.add_argument('--kinds')
    ap.add_argument('--max', type=int, default=150)
    ap.add_argument('--jobs', type=int, default=6)
    ap.add_argument('--out', default=os.path.join('build', 'ilsched'))
    ap.add_argument('--tally')
    ap.add_argument('--skip', default='commute,ptrint,keyswap,keyshift')
    a = ap.parse_args()
    if a.tally:
        return tally(a.tally)
    specs = list(a.specs)
    if a.list:
        for ln in open(a.list):
            f = ln.split()
            if f and ':' in f[0]:
                specs.append(f[0])
    os.makedirs(a.out, exist_ok=True)
    DUMP[0] = a.out
    sc = C.Score()
    R = Runner(os.path.join(a.out, 'work'), a.jobs)
    pp, pe = os.path.join(a.out, 'pairs.tsv'), os.path.join(a.out, 'edits.tsv')
    import slots
    with open(pp, 'a') as outp, open(pe, 'a') as oute, slots.hold(cpu=a.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        for spec in specs:
            try:
                solve(spec, a, sc, R, outp, oute)
            except Exception as x:  # pylint: disable=broad-except
                import traceback
                traceback.print_exc()
                print('%s: failed %r' % (spec, x))
    tally(pp)


if __name__ == '__main__':
    main()
