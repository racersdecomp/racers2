"""prisweep.py - systematic DUP-ARM / DUP-TAIL lead finder: force round-1 register priorities in the REAL c2 (fr7, 2026-12-05).

  python tools/prisweep.py 0xADDR [0xADDR ...] [--out TSV] [--jobs 2] [--grid quick|full] [--budget SEC]
  python tools/prisweep.py --list LIST [--out TSV] ...         LIST: lines whose first token is 0xADDR (unit from fnindex)
  python tools/prisweep.py --fnindex [--classes register,slot,..] [--min-score 0] ...   every non-100 fnindex row
  python tools/prisweep.py --report TSV [--top 40]             ranked table of the leads found so far

Why (notes/vc6_register_allocation.md "fr4 additions", SETTLED fr4 DUP-ARM): c2 ranks the global register priorities
BEFORE it cross-jumps identical code, so a statement the author wrote twice (both arms, every return path) adds
priority to every range referenced there with no trace in the final instructions. 0x507910 was found by hand: key
k4#6 priority 10, `regsplit --force 'k4#6:pri=N'` + objscore gave 100 for N >= 27. This tool does that bisect for
every range of every function:

 1. one logger compile of the unit (tools/regprio.compile_unit): every range's FIRST list insertion (round 1) in the
    function = (DESC, priority, insertion hit number). Const ranges are skipped unless --consts.
 2. per range, forced compiles (tools/c2replay c2force logger, write action `w<hit>:mcx+c=<pri>`, the same write
    regsplit --force does) at the grid: one step UP in the pop order (just above the next higher priority), one step
    DOWN (just below the next lower), and with --grid full also 0 and max+1. Each forced u.obj is scored like cmp.sh
    (objscore / fscore Scoring).
 3. for the best gain of each function: bisect the smallest |delta| that still gives that score (monotone assumed)
    = "needs +N priority" (DUP-ARM: find a statement naming that value which the author could have written twice;
    -N: our source has a duplicate / extra reference the original lacks).

Output TSV (resumable: functions already in it are skipped), one row per (function, range, forced value):
  addr unit base desc pri forced delta score gain
and one `BEST` row per function after the bisect. `--report` ranks the BEST rows by gain.
Forced priorities move ROUND 1's pop order only (later rounds recompute); a gain means "the priority/ref count of this
range is the lever", not that a source form exists. Respect the build pool: --jobs <= 2 (one compile per job).
"""
import argparse
import json
import multiprocessing as mp
import os
import re
import shutil
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
_SH = (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')))
if re.match(r'^/[a-z]/', _SH):          # Git Bash path in the environment
    _SH = _SH[1] + ':' + _SH[2:]
FNINDEX = os.path.join(_SH, 'notes', 'progress', 'fnindex.json')
os.environ['REGPRIO_KEEP'] = '1'        # this tool removes its own temp dirs


def inserts(tmp, filt):
    """-> [(desc, pri, hit)] first list insertion of every range of the function, in insertion order."""
    import tiepredict as tp
    import regprio as rp
    cur = '?'
    seen = {}
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 3 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if addr == tp.FN_START:
            cur = tp.dstr(ds[0]) if ds else '?'
            continue
        if addr != rp.LIST_INSERT or (filt and not tp.fn_match(filt, cur)) or len(ds) < 3 or len(ds[0]) < 17:
            continue
        rg, sy, cv = ds[:3]
        kind = (sy[1] & 0xff) if len(sy) > 1 else -1
        d = ('const %d' % rp.s32(cv[6])) if kind == 0xd and len(cv) > 6 else 'k%x#%x' % (kind, sy[7] if len(sy) > 7 else 0)
        if d not in seen:
            seen[d] = (d, rp.s32(rg[3]), int(head[2].lstrip('#')))
    return list(seen.values())


_SC = {}


def score_obj(obj, unit, addr):
    import fscore as fs
    if 'sc' not in _SC:
        bdir = os.path.abspath(os.path.join(fs.ROOT, os.environ.get('LR2_BUILD', 'build')))
        fs.ensure_pairing_hook()
        _SC['sc'] = fs.Scoring(fs.snapshot(bdir))
    r = _SC['sc'].score(addr, os.path.basename(unit), obj)
    return None if not r or r['ratio'] < 0 else 100.0 * r['ratio']


def compile_forced(unit, addr, writes):
    """writes: [(hit, pri)] -> score of the function in the forced object (None on failure)."""
    import contextlib
    import io
    import regprio as rp
    os.environ['REGPRIO_LI'] = ''.join(' w%d:mcx+c=%x' % (h, p & 0xffffffff) for h, p in writes)
    os.environ['REGPRIO_DBG'] = 'force' if writes else ''
    tmp = None
    try:
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            tmp = rp.compile_unit(unit)
            obj = os.path.join(tmp, 'u.obj')
            return score_obj(obj, unit, addr) if os.path.exists(obj) else None
    except SystemExit:
        return None
    finally:
        os.environ['REGPRIO_LI'] = ''
        os.environ['REGPRIO_DBG'] = ''
        if tmp:
            shutil.rmtree(tmp, ignore_errors=True)


def grid(pri, others, full):
    up = sorted(p for p in others if p > pri)
    dn = sorted((p for p in others if p < pri), reverse=True)
    vals = []
    if up:
        vals.append(up[0] + 1)
    if dn and dn[0] - 1 >= 0:
        vals.append(dn[0] - 1)
    if full:
        mx = max(others + [pri]) + 1
        for v in (mx, 0):
            if v != pri and v not in vals:
                vals.append(v)
    return vals


def sweep_fn(job):
    """One function: -> list of TSV rows (strings)."""
    addr, unit, full, consts, maxr = job
    import tiepredict as tp
    import regprio as rp
    t0 = time.time()
    unitp = os.path.join(ROOT, 'src', unit)
    rows = []
    try:
        filt = tp.fn_filter(unitp, '0x%x' % addr)
        os.environ['REGPRIO_DBG'] = ''
        os.environ['REGPRIO_LI'] = ''
        import contextlib
        import io
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            tmp0 = rp.compile_unit(unitp)
        ins = inserts(tmp0, filt)
        obj0 = os.path.join(tmp0, 'u.obj')
        base = score_obj(obj0, unitp, addr) if os.path.exists(obj0) else None
        shutil.rmtree(tmp0, ignore_errors=True)
    except BaseException as ex:   # pylint: disable=broad-except
        return ['0x%x\t%s\tERR\t%s' % (addr, unit, repr(ex)[:200])]
    if base is None or not ins:
        return ['0x%x\t%s\tNONE\tbase=%s ranges=%d' % (addr, unit, base, len(ins))]
    if not consts:
        ins = [x for x in ins if not x[0].startswith('const')]
    ins = sorted(ins, key=lambda x: -x[1])[:maxr]
    pris = [p for _, p, _ in ins]
    best = (0.0, None)
    for i, (d, p, h) in enumerate(ins):
        others = pris[:i] + pris[i + 1:]
        for v in grid(p, others, full):
            s = compile_forced(unitp, addr, [(h, v)])
            g = (s - base) if s is not None else -999
            rows.append('0x%x\t%s\t%.2f\t%s\t%d\t%d\t%+d\t%s\t%+.2f' % (addr, unit, base, d, p, v, v - p,
                                                                       'n/a' if s is None else '%.2f' % s, g))
            if s is not None and g > best[0] + 0.005:
                best = (g, (d, p, h, v, s))
    if best[1]:
        d, p, h, v, s = best[1]
        lo, hi = p, v              # bisect the smallest move that keeps score s (monotone assumed)
        step = 0
        while abs(hi - lo) > 1 and step < 8:
            mid = (lo + hi) // 2
            sm = compile_forced(unitp, addr, [(h, mid)])
            if sm is not None and sm >= s - 0.005:
                hi = mid
            else:
                lo = mid
            step += 1
        rows.append('0x%x\t%s\t%.2f\t%s\t%d\t%d\t%+d\t%.2f\t%+.2f\tBEST' % (addr, unit, base, d, p, hi, hi - p, s, s - base))
    else:
        rows.append('0x%x\t%s\t%.2f\t-\t-\t-\t-\t-\t+0.00\tBEST nogain ranges=%d %.0fs' % (addr, unit, base, len(ins),
                                                                                         time.time() - t0))
    return rows


def load_index():
    return {int(f['addr'], 16): f for f in json.load(open(FNINDEX))['functions']}


def done_set(out):
    s = set()
    if os.path.exists(out):
        for l in open(out):
            p = l.split('\t')
            if len(p) > 2 and ('BEST' in l or p[2] in ('ERR', 'NONE')):
                s.add(int(p[0], 16))
    return s


def report(out, top):
    best = []
    for l in open(out):
        p = l.rstrip('\n').split('\t')
        if len(p) > 9 and p[9].startswith('BEST') and p[3] != '-':
            best.append(p)
    best.sort(key=lambda p: -float(p[8]))
    print('fn\tunit\tbase\trange\tpri\tforced\tneeds\tscore\tgain')
    for p in best[:top]:
        print('\t'.join(p[:9]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--list')
    ap.add_argument('--fnindex', action='store_true')
    ap.add_argument('--classes', default='')
    ap.add_argument('--min-score', type=float, default=0)
    ap.add_argument('--max-size', type=int, default=100000)
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'prisweep.tsv'))
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--grid', choices=('quick', 'full'), default='quick')
    ap.add_argument('--consts', action='store_true')
    ap.add_argument('--max-ranges', type=int, default=40)
    ap.add_argument('--budget', type=int, default=0, help='stop submitting new functions after SEC seconds')
    ap.add_argument('--report')
    ap.add_argument('--top', type=int, default=40)
    a = ap.parse_args()
    if a.report:
        return report(a.report, a.top)
    idx = load_index()
    todo = [int(x, 16) for x in a.addrs]
    if a.list:
        todo += [int(l.split()[0], 16) for l in open(a.list) if l.strip().startswith('0x')]
    if a.fnindex:
        cls = set(c for c in a.classes.split(',') if c)
        fl = [f for f in idx.values() if f['score'] < 100 and f['score'] >= a.min_score and f['size'] <= a.max_size
              and (not cls or f.get('class') in cls)]
        todo += [int(f['addr'], 16) for f in sorted(fl, key=lambda f: -f['unmatched'])]
    done = done_set(a.out)
    jobs = []
    for ad in todo:
        if ad in done or ad not in idx:
            if ad not in idx:
                print('skip 0x%x: not in fnindex' % ad)
            continue
        jobs.append((ad, idx[ad]['unit'], a.grid == 'full', a.consts, a.max_ranges))
    print('prisweep: %d functions (%d already done) -> %s' % (len(jobs), len(done), a.out))
    t0 = time.time()
    with mp.Pool(max(1, min(a.jobs, 2))) as pool, open(a.out, 'a') as fo:
        pend = []
        it = iter(jobs)
        while True:
            while len(pend) < max(1, min(a.jobs, 2)) and not (a.budget and time.time() - t0 > a.budget):
                j = next(it, None)
                if j is None:
                    break
                pend.append(pool.apply_async(sweep_fn, (j,)))
            if not pend:
                break
            pend[0].wait()
            rows = pend.pop(0).get()
            for r in rows:
                fo.write(r + '\n')
            fo.flush()
            print([r for r in rows if 'BEST' in r or 'ERR' in r or 'NONE' in r][-1:])
            sys.stdout.flush()


if __name__ == '__main__':
    main()
