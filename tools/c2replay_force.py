#!/usr/bin/env python
"""c2replay_force.py - override single decisions of c2's register allocator while it compiles a saved set
(tools/c2replay.py force). c2.dll itself is NOT patched: it runs under a breakpoint debugger
(tools/c2replay/c2force.c) that changes one register or one memory word at a named point.

  python tools/c2replay.py force DIR --fn 0xADDR --list                 the decision points of the function
  python tools/c2replay.py force DIR --fn 0xADDR --decisions FILE       run with the decisions of FILE
  python tools/c2replay.py force DIR --fn 0xADDR --search pick|assign|cursor [--max N]
                                                                        every SINGLE forced decision, scored

Decision file: one decision a line, `SITE K VALUE` (# comments):
  pick K R      global colouring: the K-th pick of the function (end of FUN_10732f7c, 0x10733101, edi = the register
                chosen) returns register R instead
  assign K R    local pass: the K-th register assignment of a temporary (FUN_1073cc74, ecx = register) uses R
  cursor K I    local pass: before the K-th definition pick (call of FUN_1073c97c at 0x107385b4) the round-robin
                cursor (0x1079d710) is set to entry I of the table at 0x107adff4; `cursor 1 I` = the cursor at entry
K counts from 1 inside the function. R = eax ecx edx ebx ebp esi edi (c2 numbers 1 2 3 4 6 7 8).
`--trace` with --decisions prints which LATER picks of the function changed after the forced one.
A forced run that does not finish in C2FORCE_TIMEOUT seconds (default 120; a normal run takes a few seconds) counts
as a c2 failure: some forced `cursor` values make c2 loop forever (about 1 run in 80, reg4 2026-12-08).
`null` as the only line = the control: the debugger with the breakpoints and no write (object must be identical).

A forced decision is NOT checked by c2: `pick` and `assign` skip the allocator's own conflict test, so the code can
be wrong (two live values in one register). The score against the original is the judge; 100 = the original's bytes.
"""
import json
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import c2replay_il as IL  # noqa: E402

FN_START = 0x1071b95b       # ecx = function symbol, [ecx+0x18] = name
PICK = 0x10733101           # edi = register chosen, ebx = range
ASSIGN = 0x1073cc74         # ecx = register number, edx = temp symbol
DEF = 0x107385b4            # call FUN_1073c97c
CURSOR = 0x1079d710
SCORES = 0x1079d868         # at PICK: the score of each register (index = register number) for the range in ebx
TABLE = 0x107adff4
SITES = {'pick': (PICK, 'edi'), 'assign': (ASSIGN, 'ecx'), 'cursor': (DEF, 'abs+%x' % CURSOR)}
REG = {'eax': 1, 'ecx': 2, 'edx': 3, 'ebx': 4, 'ebp': 6, 'esi': 7, 'edi': 8}
RNAME = {v: k for k, v in REG.items()}


def debugger(C):
    exe = os.path.join(C.OUT, 'c2force.exe')
    src = os.path.join(HERE, 'c2replay', 'c2force.c')
    if not os.path.exists(exe) or os.path.getmtime(exe) < os.path.getmtime(src):
        os.makedirs(C.OUT, exist_ok=True)
        env = C.cl_env()
        r = subprocess.run([C.cl_exe(env), '-nologo', '-Fe' + exe, '-Fo' + os.path.join(C.OUT, 'c2force.obj'), src],
                           cwd=C.OUT, capture_output=True, text=True, env=env, creationflags=C.NOWIN)
        if r.returncode or not os.path.exists(exe):
            sys.exit('c2replay: cannot build c2force.exe\n' + r.stdout + r.stderr)
    return exe


def parse_log(path):
    """-> list of (addr, hit, regs, dumps) and the WRITE lines"""
    ev, wr = [], []
    for line in open(path, encoding='latin-1'):
        if line.startswith('WRITE'):
            wr.append(line.split())
            continue
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 3 or head[0] != 'BP':
            continue
        regs = {k: int(v, 16) for k, v in (x.split('=') for x in head[3:])}
        ds = [[int(x, 16) for x in p.partition(':')[2].split()] for p in parts[1:]]
        ev.append((int(head[1], 16), int(head[2]), regs, ds))
    return ev, wr


def sites(C, d, refresh=False):
    """one logging run of the whole unit -> {function name: {site: [(global hit, value), ...]}} (cached in the set)"""
    d, meta = C.load(d)
    cache = os.path.join(d, 'force-sites.json')
    if os.path.exists(cache) and not refresh:
        try:
            return json.load(open(cache))
        except ValueError:
            pass                            # a run was interrupted while writing it
    bp = os.path.join(d, 'force-bp.txt')
    log = os.path.join(d, 'force-log.txt')
    with open(bp, 'w') as f:
        f.write('%x [ecx+0x18]+0:24\n' % FN_START)
        f.write('%x abs+0x%x:9\n%x\n%x abs+0x%x:1\n' % (PICK, SCORES, ASSIGN, DEF, CURSOR))
    rc, obj, out, w = C.run(d, wrap=[debugger(C), bp], env_extra={'DBG_OUT': log}, tag='sites', timeout=3600)
    if rc or not obj:
        sys.exit('c2replay force: logging run failed rc %s: %s' % (rc, out[-400:]))
    same = C.same_obj(os.path.join(d, 'ref.obj'), obj)
    ev, _ = parse_log(log)
    res, cur = {'_identical': same}, None
    import struct
    for addr, hit, regs, ds in ev:
        if addr == FN_START:
            name = b''.join(struct.pack('<I', x) for x in ds[0]).split(b'\0')[0].decode('latin-1')
            cur = res.setdefault(name, {'pick': [], 'assign': [], 'cursor': []})
        elif cur is not None:
            if addr == PICK:
                cur['pick'].append((hit, regs['edi'], regs['ebx'], ds[0]))
            elif addr == ASSIGN:
                cur['assign'].append((hit, regs['ecx']))
            elif addr == DEF:
                cur['cursor'].append((hit, (ds[0][0] - TABLE) // 4))
    json.dump(res, open(cache, 'w'))
    shutil.rmtree(w, ignore_errors=True)
    return res


def read_decisions(path):
    out = []
    for line in open(path):
        t = line.split('#')[0].split()
        if not t or t[0] == 'null':
            continue
        out.append((t[0], int(t[1]), REG[t[2]] if t[2] in REG else int(t[2], 0)))
    return out


def force(C, d, name, decisions, tag='force', keep=False, st=None, trace=False):
    """decisions = [(site, k, value)] -> (rc, obj, writes, workdir)"""
    d, meta = C.load(d)
    st = st or sites(C, d)
    mine = st[name]
    lines = {}
    for site, k, v in decisions:
        addr, target = SITES[site]
        ghit = mine[site][k - 1][0]
        if site == 'cursor':
            v = TABLE + 4 * v
        lines.setdefault(addr, []).append('w%d:%s=%x' % (ghit, target, v))
    bp = os.path.join(d, '%s-bp-%d.txt' % (tag, os.getpid()))
    log = os.path.join(d, '%s-log-%d.txt' % (tag, os.getpid()))
    with open(bp, 'w') as f:
        if not lines:                       # the control: same breakpoints, no write
            f.write('%x\n%x\n%x\n' % (PICK, ASSIGN, DEF))
        for addr, ws in lines.items():
            last = max(int(w[1:].split(':')[0]) for w in ws)
            if trace:                       # keep logging: every later pick of the unit is in the log
                f.write('%x %s\n' % (addr, ' '.join(ws)))
            else:
                f.write('%x %d %s\n' % (addr, last, ' '.join(ws)))  # the breakpoint is dropped after its last write
    rc, obj, out, w = C.run(d, wrap=[debugger(C), bp], env_extra={'DBG_OUT': log}, tag=tag, timeout=int(os.environ.get('C2FORCE_TIMEOUT', '120')))
    ev, wr = parse_log(log) if os.path.exists(log) else ([], [])
    if trace:
        wr = (wr, ev)
    for p in (bp, log):
        if not keep and os.path.exists(p):
            os.remove(p)
    return rc, obj, wr, w


def fn_name(u, fn):
    return u.find(fn).f['name']


def judge(C, M, u, name, obj, addr, sc):
    from permuter import coff
    ref = coff.Obj(os.path.join(u.dir, 'ref.obj'))
    new = coff.Obj(obj)
    changed = M.fn_sig(ref, name) != M.fn_sig(new, name)
    others = sum(1 for g in u.funcs if g.f['name'] != name and g.f['name'] in ref.by_name
                 and M.fn_sig(ref, g.f['name']) != M.fn_sig(new, g.f['name']))
    score = sc.score(addr, u.meta['unit'], obj) if sc and addr is not None else None
    return changed, others, score


def search(C, d, fn, site, sc, maxk=None, out=None, stop=True):
    """every single forced decision at one site -> list of (k, old, new, rc, changed, score); best first"""
    import c2replay_mut as M
    u = IL.Unit(d)
    name = fn_name(u, fn)
    addr = int(fn, 16) if fn.lower().startswith('0x') else None
    st = sites(C, d)
    mine = st.get(name)
    if mine is None:
        return None, []
    base = sc.score(addr, u.meta['unit'], os.path.join(u.dir, 'ref.obj')) if addr is not None else None
    res = []
    hits = mine[site][:maxk] if maxk else mine[site]
    for k, h in enumerate(hits, 1):
        ghit, old = h[0], h[1]
        alts = range(7) if site == 'cursor' else (1, 2, 3, 4, 6, 7, 8)
        for v in alts:
            if v == old:
                continue
            rc, obj, wr, w = force(C, d, name, [(site, k, v)], st=st)
            if rc == 0 and obj:
                changed, others, score = judge(C, M, u, name, obj, addr, sc)
            else:
                changed, others, score = None, None, None
            shutil.rmtree(w, ignore_errors=True)
            res.append((k, old, v, rc, changed, score))
            if out:
                out.write('%s\t%s\t%d\t%d\t%d\t%s\t%s\t%s\n' % (fn, site, k, old, v, rc, changed,
                                                              '' if score is None else '%.2f' % score))
                out.flush()
            if stop and score is not None and score >= 99.995:
                return base, res
    return base, res


def cmd_force(a):
    import c2replay as C
    import c2replay_mut as M
    u = IL.Unit(a.dir)
    name = fn_name(u, a.fn)
    addr = int(a.fn, 16) if a.fn.lower().startswith('0x') else None
    st = sites(C, a.dir, a.refresh)
    if not st.get('_identical'):
        print('WARNING: the logging run did not give the reference object')
    if name not in st:
        sys.exit('c2 did not compile %s in this set' % name)
    mine = st[name]
    if a.list:
        print('%s: %d picks, %d temporary assignments, %d definition picks' % (
            name, len(mine['pick']), len(mine['assign']), len(mine['cursor'])))
        for i, h in enumerate(mine['pick'], 1):
            print('pick %2d: range %x gets %-3s scores %s' % (i, h[2] if len(h) > 2 else 0, RNAME.get(h[1], h[1]),
                  ' '.join('%s=%d' % (RNAME[r], h[3][r] - (1 << 32) if h[3][r] >> 31 else h[3][r])
                           for r in (1, 2, 3, 7, 8, 4, 6)) if len(h) > 3 else ''))
        print('assign ' + ' '.join('%d:%s' % (i, RNAME.get(v, v)) for i, (_, v) in enumerate(mine['assign'], 1)))
        print('cursor ' + ' '.join('%d:%d' % (i, v) for i, (_, v) in enumerate(mine['cursor'], 1)))
        return 0
    sc = C.Score() if addr is not None else None
    if a.search:
        base, res = search(C, a.dir, a.fn, a.search, sc, a.max, stop=not a.all)
        best = sorted([r for r in res if r[5] is not None], key=lambda r: -r[5])[:8]
        print('%s %s: baseline %s, %d single forced decisions tried, %d failed in c2, %d changed the function' % (
            a.fn, a.search, base, len(res), sum(1 for r in res if r[3] != 0), sum(1 for r in res if r[4])))
        for k, old, v, rc, changed, score in best:
            print('  %s %d: %s -> %s  score %.2f' % (a.search, k, RNAME.get(old, old) if a.search != 'cursor' else old,
                                                    RNAME.get(v, v) if a.search != 'cursor' else v, score))
        return 0
    dec = read_decisions(a.decisions)
    rc, obj, wr, w = force(C, a.dir, name, dec, keep=a.keep, trace=a.trace)
    if a.trace:
        wr, ev = wr
        new = {hit: regs['edi'] for addr, hit, regs, ds in ev if addr == PICK}
        print('picks of the function, ours -> forced run (the forced one marked *):')
        forced = set(k for site, k, v in dec if site == 'pick')
        print('  ' + ' '.join('%d:%s%s' % (i, RNAME.get(h[1], h[1]),
                                         '' if new.get(h[0], h[1]) == h[1] else '>%s%s' % (
                                             RNAME.get(new[h[0]], new[h[0]]), '*' if i in forced else ''))
                              for i, h in enumerate(mine['pick'], 1)))
    if rc or not obj:
        print('c2 FAILED rc %s with %d decisions (%d writes made)' % (rc, len(dec), len(wr)))
        return 1
    changed, others, score = judge(C, M, u, name, obj, addr, sc)
    print('%d decisions, %d writes made: function %s%s, other functions changed %d, whole object %s' % (
        len(dec), len(wr), 'CHANGED' if changed else 'same', '' if score is None else ' (score %.2f)' % score, others,
        'identical' if C.same_obj(os.path.join(u.dir, 'ref.obj'), obj) else 'differs'))
    if a.keep:
        print('work directory:', w)
    else:
        shutil.rmtree(w, ignore_errors=True)
    return 0


def add_commands(sub, c2replay):
    p = sub.add_parser('force')
    p.add_argument('dir')
    p.add_argument('--fn', required=True)
    p.add_argument('--decisions')
    p.add_argument('--list', action='store_true')
    p.add_argument('--search', choices=sorted(SITES))
    p.add_argument('--max', type=int)
    p.add_argument('--all', action='store_true')
    p.add_argument('--refresh', action='store_true')
    p.add_argument('--keep', action='store_true')
    p.add_argument('--trace', action='store_true')
    p.set_defaults(f=cmd_force)
