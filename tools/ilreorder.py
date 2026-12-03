"""ilreorder: move one of c2's post-inline IL instruction records before/after another, re-run c2 alone, score.

The front-end IL (the ex file c2replay_mut edits) is pre-inline: an inline call is still a call there and c2 expands it
from the `in` file. The instruction list that the register allocator and scheduler see exists only in c2's memory. This
tool runs c2 (from a c2replay capture) under tools/c2replay/c2force.c with a breakpoint at the local pass entry
(FUN_107336f4, ecx = function record), where the list is [[[ecx+8]]+0x1c] linked by +0:

  python tools/ilreorder.py DIR --fn 0x4b8f40 --list            # the records of the function (idx, address, words)
  python tools/ilreorder.py DIR --fn 0x4b8f40 --move 41:37      # relink record 41 after record 37, run c2, score
  python tools/ilreorder.py DIR --fn 0x4b8f40 --move 41:37 --move 50:44 --keep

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


def run(d, ghit, actions, tag):
    """one c2 run with the breakpoint at the local pass entry -> (rc, obj, log lines, workdir)"""
    d, meta = C.load(d)
    bp = os.path.join(d, '%s-bp-%d.txt' % (tag, os.getpid()))
    log = os.path.join(d, '%s-log-%d.txt' % (tag, os.getpid()))
    with open(bp, 'w') as f:
        f.write('%x %d %s\n' % (LOCAL, ghit, ' '.join(actions)))
    rc, obj, out, w = C.run(d, wrap=[F.debugger(C), bp], env_extra={'DBG_OUT': log}, tag=tag, timeout=900)
    lines = open(log, encoding='latin-1').read().splitlines() if os.path.exists(log) else []
    for p in (bp, log):
        if os.path.exists(p):
            os.remove(p)
    return rc, obj, lines, w


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('dir')
    ap.add_argument('--fn', required=True)
    ap.add_argument('--nth', type=int, default=1)
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--move', action='append', default=[], help='X:W = relink record X after record W')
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
    if a.list:
        rc, obj, lines, w = run(a.dir, ghit, ['L%d' % ghit], 'illist')
        print('%s: local pass entries %s (using hit %d); logging run %s' % (
            name, hits[name], ghit, 'identical' if hits.get('_identical') else 'NOT identical'))
        for ln in lines:
            if ln.startswith(('LIST', 'REC')):
                print(ln)
        shutil.rmtree(w, ignore_errors=True)
        return 0
    acts = ['M%d:%s' % (ghit, m) for m in a.move]
    rc, obj, lines, w = run(a.dir, ghit, acts, 'ilmove')
    for ln in lines:
        if ln.startswith('MOVE'):
            print(ln)
    if rc or not obj:
        print('c2 FAILED rc %s' % rc)
        return 1
    addr = int(a.fn, 16) if a.fn.lower().startswith('0x') else None
    sc = C.Score() if addr is not None else None
    changed, others, score = F.judge(C, M, u, name, obj, addr, sc)
    print('%s moves %s: function %s%s, other functions changed %d, whole object %s' % (
        name, ' '.join(a.move) or '(none)', 'CHANGED' if changed else 'same',
        '' if score is None else ' (score %.2f)' % score, others,
        'identical' if C.same_obj(os.path.join(u.dir, 'ref.obj'), obj) else 'differs'))
    if a.keep:
        print('object:', obj)
    else:
        shutil.rmtree(w, ignore_errors=True)
    return 0


if __name__ == '__main__':
    sys.exit(main())
