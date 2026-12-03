"""ilreorder: move one of c2's post-inline IL instruction records before/after another, re-run c2 alone, score.

The front-end IL (the ex file c2replay_mut edits) is pre-inline: an inline call is still a call there and c2 expands it
from the `in` file. The instruction list that the register allocator and scheduler see exists only in c2's memory. This
tool runs c2 (from a c2replay capture) under tools/c2replay/c2force.c with a breakpoint at the local pass entry
(FUN_107336f4, ecx = function record), where the list is [[[ecx+8]]+0x1c] linked by +0:

  python tools/ilreorder.py DIR --fn 0x4b8f40 --list            # the records of the function (idx, address, words)
  python tools/ilreorder.py DIR --fn 0x4b8f40 --move 41:37      # relink record 41 after record 37, run c2, score
  python tools/ilreorder.py DIR --fn 0x4b8f40 --move 41:37 --move 50:44 --keep

  python tools/ilreorder.py DIR --fn 0x4b8f40 --merge 68       # merge copy record 68 (dst = src) into its readers
  python tools/ilreorder.py DIR --fn 0x4b8f40 --list --tree     # also dump the operand trees of every record

DIR is a c2replay capture (python tools/c2replay.py capture src/x.cpp). Indexes are those printed by --list of the
same capture. --nth picks which local-pass entry of the function (default 1, the first). A move with nothing
moved (the control) must give the reference object: run --move 0:0 to check (it is refused by c2force and so is a
plain run with the breakpoint armed). Moves are made at the local pass entry, after the global allocation
(picks) and before the local pass, the post pass and the scheduler.
"""
import argparse
import os
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import c2replay as C  # noqa: E402
import c2replay_force as F  # noqa: E402
import c2replay_il as IL  # noqa: E402

LOCAL = 0x107336f4


def local_hits(d, refresh=False):
    """{function name: [global hit numbers of the local pass entry]} (cached in the capture)"""
    import json
    d, meta = C.load(d)
    cache = os.path.join(d, 'ilreorder-sites.json')
    if os.path.exists(cache) and not refresh:
        return json.load(open(cache))
    bp = os.path.join(d, 'ilreorder-bp.txt')
    log = os.path.join(d, 'ilreorder-log.txt')
    with open(bp, 'w') as f:
        f.write('%x [ecx+0x18]+0:24\n%x\n' % (F.FN_START, LOCAL))
    rc, obj, out, w = C.run(d, wrap=[F.debugger(C), bp], env_extra={'DBG_OUT': log}, tag='ilsites', timeout=3600)
    if rc or not obj:
        sys.exit('ilreorder: logging run failed rc %s: %s' % (rc, out[-400:]))
    ev, _ = F.parse_log(log)
    res, cur = {'_identical': C.same_obj(os.path.join(d, 'ref.obj'), obj)}, None
    for addr, hit, regs, ds in ev:
        if addr == F.FN_START:
            cur = res.setdefault(b''.join(struct.pack('<I', x) for x in ds[0]).split(b'\0')[0].decode('latin-1'), [])
        elif addr == LOCAL and cur is not None:
            cur.append(hit)
    json.dump(res, open(cache, 'w'))
    shutil.rmtree(w, ignore_errors=True)
    return res


def run(d, ghit, actions, tag, objname=None):
    """one c2 run with the breakpoint at the local pass entry -> (rc, obj, log lines, workdir)
    tag must be unique among concurrent runs (it names the bp/log files and the work dir); give objname too then."""
    d, meta = C.load(d)
    bp = os.path.join(d, '%s-bp-%d.txt' % (tag, os.getpid()))
    log = os.path.join(d, '%s-log-%d.txt' % (tag, os.getpid()))
    with open(bp, 'w') as f:
        f.write('%x %d %s\n' % (LOCAL, ghit, ' '.join(actions)))
    rc, obj, out, w = C.run(d, wrap=[F.debugger(C), bp], env_extra={'DBG_OUT': log}, tag=tag, timeout=900,
                            objname=objname)
    lines = open(log, encoding='latin-1').read().splitlines() if os.path.exists(log) else []
    for p in (bp, log):
        if os.path.exists(p):
            os.remove(p)
    return rc, obj, lines, w


def records(lines):
    """REC lines -> list of dicts idx, op, flags, line"""
    out = []
    for ln in lines:
        if ln.startswith('REC '):
            t = ln.split('|')[0].split()
            w = [int(x, 16) for x in t[3:15]]
            out.append({'idx': int(t[1]), 'op': w[1], 'flags': w[2], 'line': w[4] & 0xffffff, 'text': ln})
    return out


def movable(r, allops=False):
    """ordinary instruction records (flags low 0x10c / 0x10e); labels, block markers and branches are barriers"""
    if allops:
        return r['op'] not in (0xf, 0x10, 0x1ae, 0x1af) and (r['flags'] & 0xfff) not in (0x111, 0x19, 0x1a)
    return (r['flags'] & 0xfff) in (0x10c, 0x10e)


def scan_moves(recs, window, allops=False, drops=False):
    """every single move X:W inside a run of movable records (W may be the barrier before the run = to its front),
    |W-X| <= window; an adjacent swap is listed once (X:X+1, not X+1:X-1). drops: also D X for each movable X."""
    mv, n, i = [], len(recs), 1
    while i < n:
        if not movable(recs[i], allops):
            i += 1
            continue
        j = i
        while j + 1 < n and movable(recs[j + 1], allops):
            j += 1
        for x in range(i, j + 1):
            for w in range(i - 1, j + 1):
                if w == x or w == x - 1 or w == x - 2 and x - 1 >= i or abs(w - x) > window:
                    continue
                mv.append(('M', x, w))
            if drops:
                mv.append(('D', x, None))
                if recs[x]['op'] == 1:
                    mv.append(('G', x, None))
        i = j + 1
    mv.sort(key=lambda m: (0 if m[0] in 'DG' else abs(m[2] - m[1]), m[1]))   # nearest first (time-boxed scans)
    return mv


def act_str(m, ghit):
    return '%s%d:%d' % (m[0], ghit, m[1]) if m[0] in 'DG' else 'M%d:%d:%d' % (ghit, m[1], m[2])


def move_name(m):
    return '%s%d' % (m[0], m[1]) if m[0] in 'DG' else '%d:%d' % (m[1], m[2])


def scan(a, u, name, ghit):
    """try every candidate single move; with --rounds R, keep the best and rescan the moved list (greedy chain)"""
    import threading
    import time
    import c2replay_mut as M
    from concurrent.futures import ThreadPoolExecutor
    addr = int(a.fn, 16)
    sc = C.Score()
    base = sc.score(addr, u.meta['unit'], os.path.join(u.dir, 'ref.obj'))
    acc = [('M', int(m.split(':')[0]), int(m.split(':')[1])) for m in a.move] + [('D', int(x), None) for x in a.drop] + \
        [('G', int(x), None) for x in a.merge]
    lock = threading.Lock()
    if acc:   # a starting chain: score it
        rc, obj, lines, w = run(a.dir, ghit, [act_str(m, ghit) for m in acc], 'ilscan0', objname='ilscan0.obj')
        if rc or not obj:
            sys.exit('ilreorder: starting moves fail c2 rc %s' % rc)
        base = F.judge(C, M, u, name, obj, addr, sc)[2]
        shutil.rmtree(w, ignore_errors=True)
    for rnd in range(max(1, a.rounds)):
        pre = [act_str(m, ghit) for m in acc]
        rc, obj, lines, w = run(a.dir, ghit, pre + ['L%d' % ghit], 'illist')
        shutil.rmtree(w, ignore_errors=True)
        recs = records(lines)
        mv = scan_moves(recs, a.window, a.allops, a.drops)
        print('%s round %d after [%s]: %d records, %d candidate moves (window %d%s), base %.2f, jobs %d' % (
            name, rnd + 1, ' '.join(move_name(m) for m in acc), len(recs), len(mv), a.window,
            ', drops' if a.drops else '', base, a.jobs), flush=True)
        res, t0 = [], time.time()
        deadline = t0 + a.time if a.time else None
        free = list(range(a.jobs))

        def one(m):
            if deadline and time.time() > deadline:
                return None
            with lock:
                slot = free.pop()
            try:
                rc, obj, lines, w = run(a.dir, ghit, pre + [act_str(m, ghit)], 'ilscan%d' % slot,
                                        objname='ilscan%d.obj' % slot)
                if rc or not obj:
                    r = (m, None, None, 'c2 rc %s' % rc)
                else:
                    with lock:
                        changed, others, score = F.judge(C, M, u, name, obj, addr, sc)
                    r = (m, score, others, 'same' if not changed else '')
                shutil.rmtree(w, ignore_errors=True)
            finally:
                with lock:
                    free.append(slot)
            return r

        with ThreadPoolExecutor(a.jobs) as ex:
            for r in ex.map(one, mv):
                if r is None:
                    continue
                res.append(r)
                if a.verbose:
                    print('  %-8s %s' % (move_name(r[0]), r[1:]), flush=True)
        done = len(res)
        ok = [r for r in res if r[1] is not None]
        wins = sorted([r for r in ok if r[1] > base + 1e-9], key=lambda r: (-r[1], r[2]))
        print('ran %d/%d moves in %.0fs (%d c2 failures, %d same object); base %.2f' % (
            done, len(mv), time.time() - t0, done - len(ok), sum(1 for r in ok if r[3] == 'same'), base))
        print('best %.2f' % max([r[1] for r in ok] or [base]))
        byidx = {r['idx']: r for r in recs}
        for m, score, others, note in wins:
            x = byidx.get(m[1])
            y = byidx.get(m[2]) if m[0] == 'M' else None
            if x is None:
                print('WIN %-8s %.2f -> %.2f others %d' % (move_name(m), base, score, others))
                continue
            print('WIN %-8s %.2f -> %.2f others %d | x op %x line %d%s' % (
                move_name(m), base, score, others, x['op'], x['line'],
                '' if y is None else ' | after op %x line %d' % (y['op'], y['line'])))
        if not wins:
            break
        acc.append(wins[0][0])
        base = wins[0][1]
        if a.rounds > 1:
            print('CHAIN %s -> %.2f' % (' '.join(move_name(m) for m in acc), base), flush=True)
        if base >= 100.0 - 1e-9:
            break
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('dir')
    ap.add_argument('--fn', required=True)
    ap.add_argument('--nth', type=int, default=1)
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--move', action='append', default=[], help='X:W = relink record X after record W')
    ap.add_argument('--drop', action='append', default=[], help='X = unlink record X (delete it from the list)')
    ap.add_argument('--merge', action='append', default=[],
                    help='X = merge copy record X: unlink it and rewrite later reads of its dst to its src')
    ap.add_argument('--tree', action='store_true', help='--list: also print operand trees (TREE lines)')
    ap.add_argument('--scan', action='store_true', help='try every single move inside each run of movable records')
    ap.add_argument('--window', type=int, default=8, help='--scan: max distance |W-X| (default 8)')
    ap.add_argument('--drops', action='store_true',
                    help='--scan: also try unlinking (D) each movable record and merging (G) each copy record')
    ap.add_argument('--allops', action='store_true', help='--scan: treat every non-label/branch record as movable')
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--time', type=int, default=0, help='--scan: stop starting moves after this many seconds (per round)')
    ap.add_argument('--rounds', type=int, default=1, help='--scan: greedy chain, keep the best move and rescan (default 1)')
    ap.add_argument('-v', '--verbose', action='store_true')
    ap.add_argument('--keep', action='store_true')
    ap.add_argument('--refresh', action='store_true')
    a = ap.parse_args()
    import c2replay_mut as M
    u = IL.Unit(a.dir)
    name = F.fn_name(u, a.fn)
    hits = local_hits(a.dir, a.refresh)
    if name not in hits or len(hits[name]) < a.nth:
        sys.exit('ilreorder: no local pass entry %d for %s (%s)' % (a.nth, name, hits.get(name)))
    ghit = hits[name][a.nth - 1]
    if a.scan:
        return scan(a, u, name, ghit)
    if a.list:
        pre = ['M%d:%s' % (ghit, m) for m in a.move] + ['D%d:%s' % (ghit, x) for x in a.drop] + \
            ['G%d:%s' % (ghit, x) for x in a.merge]
        rc, obj, lines, w = run(a.dir, ghit, pre + ['L%d' % ghit] + (['T%d' % ghit] if a.tree else []), 'illist')
        print('%s: local pass entries %s (using hit %d); logging run %s' % (
            name, hits[name], ghit, 'identical' if hits.get('_identical') else 'NOT identical'))
        for ln in lines:
            if ln.startswith(('LIST', 'REC', 'TREE', 'MERGE', 'MREW', 'MOVE', 'DROP')):
                print(ln)
        shutil.rmtree(w, ignore_errors=True)
        return 0
    acts = ['M%d:%s' % (ghit, m) for m in a.move] + ['D%d:%s' % (ghit, x) for x in a.drop] + \
        ['G%d:%s' % (ghit, x) for x in a.merge]
    rc, obj, lines, w = run(a.dir, ghit, acts, 'ilmove')
    for ln in lines:
        if ln.startswith(('MOVE', 'DROP', 'MERGE', 'MREW')):
            print(ln)
    if rc or not obj:
        print('c2 FAILED rc %s' % rc)
        return 1
    addr = int(a.fn, 16) if a.fn.lower().startswith('0x') else None
    sc = C.Score() if addr is not None else None
    changed, others, score = F.judge(C, M, u, name, obj, addr, sc)
    print('%s moves %s: function %s%s, other functions changed %d, whole object %s' % (
        name, ' '.join(a.move + ['D' + x for x in a.drop] + ['G' + x for x in a.merge]) or '(none)', 'CHANGED' if changed else 'same',
        '' if score is None else ' (score %.2f)' % score, others,
        'identical' if C.same_obj(os.path.join(u.dir, 'ref.obj'), obj) else 'differs'))
    if a.keep:
        print('object:', obj)
    else:
        shutil.rmtree(w, ignore_errors=True)
    return 0


if __name__ == '__main__':
    sys.exit(main())
