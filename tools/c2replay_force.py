#!/usr/bin/env python
"""c2replay_force.py - override single decisions of c2's register allocator while it compiles a saved set
(tools/c2replay.py force). c2.dll itself is NOT patched: it runs under a breakpoint debugger
(tools/c2replay/c2force.c) that changes one register or one memory word at a named point.

  python tools/c2replay.py force DIR --fn 0xADDR --list                 the decision points of the function
  python tools/c2replay.py force DIR --fn 0xADDR --decisions FILE       run with the decisions of FILE
  python tools/c2replay.py force DIR --fn 0xADDR --search pick|assign|cursor [--max N]
                                                                        every SINGLE forced decision, scored
  python tools/c2replay.py force DIR --fn 0xADDR --explain [K]          op86: every pick's AVAILABLE set + scores
                (lowest wins, ties in class order eax ecx edx esi edi ebx ebp); for pick K (or every tied pick) the
                earlier ranges holding each unavailable register, with the block where their range ends (last use):
                the place a statement reorder frees or keeps the register (rule I40, op85/op86)
  python tools/c2replay.py force DIR --fn 0xADDR|NAME --inltrace       op90: c2's REAL inline decision at every
                candidate site of the function (expander 0x107181a8), in decision order, indented by depth: callee,
                IL size, args/params, inline_depth limit, budget B, sites left n, share (B - charged size) / n, the
                35000 running total, -> INLINE / REFUSE(size|depth|args|total) / ACCEPTED-BUT-NOT-EXPANDED (a late
                refusal: ReturnUdt / EH / growth). NAME = a substring of the decorated name (e.g. ??4cModel)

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
        if len(head) < 3 or head[0] != 'BP' or any('=' not in x for x in head[3:]):
            continue                        # (a run killed at the timeout can leave a truncated last line)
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


def explain(C, d, name):
    """op86 --explain: one logging run; for every pick of the function the range (id, blocks, priority, benefit),
    its AVAILABLE register set at the pick (bit n = register n, [[range+0x20]+0]+8 as op32's drop= force edits it), the
    score array, the register chosen. -> list of dicts in pick order."""
    d, meta = C.load(d)
    bp = os.path.join(d, 'explain-bp-%d.txt' % os.getpid())
    log = os.path.join(d, 'explain-log-%d.txt' % os.getpid())
    with open(bp, 'w') as f:
        f.write('%x [ecx+0x18]+0:24\n' % FN_START)
        f.write('%x ebx+0:16 abs+0x%x:9 [[ebx+0x20]+0]+8:1 [ebx+0x28]+0x6c:1 [ebx+0x30]+0x6c:1\n' % (PICK, SCORES))
    rc, obj, out, w = C.run(d, wrap=[debugger(C), bp], env_extra={'DBG_OUT': log}, tag='explain', timeout=3600)
    ev, _ = parse_log(log) if os.path.exists(log) else ([], [])
    for p in (bp, log):
        if os.path.exists(p):
            os.remove(p)
    shutil.rmtree(w, ignore_errors=True)
    import struct
    res, cur = [], None
    for addr, hit, regs, ds in ev:
        if addr == FN_START:
            cur = b''.join(struct.pack('<I', x) for x in ds[0]).split(b'\0')[0].decode('latin-1')
        elif cur == name and addr == PICK and len(ds) >= 5:
            r, sc = ds[0], ds[1]
            s32 = lambda v: v - (1 << 32) if v >> 31 else v
            res.append({'k': len(res) + 1, 'reg': regs['edi'], 'rec': regs['ebx'], 'id': r[7], 'pri': s32(r[3]),
                        'ben': s32(r[15]), 'refs': r[9], 'avail': ds[2][0] if ds[2] else 0,
                        'b0': ds[3][0] & 0xffff if ds[3] else -1, 'b1': ds[4][0] & 0xffff if ds[4] else -1,
                        'scores': {n: s32(sc[n]) for n in RNAME}})
    return res


def print_explain(picks, k=None):
    """Per pick: chosen register, available set, scores of the available registers (lowest wins, ties in class
    order eax ecx edx esi edi ebx ebp). For pick K (or every pick whose winner was not alone at its score) also:
    for each register NOT available, the earlier picks holding it whose block span overlaps (the interfering live
    ranges; their LAST USE is where a statement reorder frees the register), and for each tied register who ties."""
    order = (1, 2, 3, 7, 8, 4, 6)
    for p in picks:
        av = [r for r in order if p['avail'] >> r & 1]
        best = min((p['scores'][r] for r in av), default=None)
        ties = [RNAME[r] for r in av if p['scores'][r] == best]
        print('pick %2d id %3x -> %-3s blk %d..%d pri %d ben %d refs %d | avail %s | scores %s%s' % (
            p['k'], p['id'], RNAME.get(p['reg'], p['reg']), p['b0'], p['b1'], p['pri'], p['ben'], p['refs'],
            ','.join(RNAME[r] for r in av) or '-',
            ' '.join('%s=%d' % (RNAME[r], p['scores'][r]) for r in av),
            '  TIE ' + '/'.join(ties) if len(ties) > 1 else ''))
        if k is not None and p['k'] != k:
            continue
        if k is None and len(ties) < 2:
            continue
        for r in order:
            if r in av:
                continue
            hold = [q for q in picks[:p['k'] - 1] if q['reg'] == r and q['b0'] <= p['b1'] and p['b0'] <= q['b1']]
            print('      %-3s unavailable: %s' % (RNAME[r], ', '.join(
                'pick %d id %x blk %d..%d%s' % (q['k'], q['id'], q['b0'], q['b1'],
                                                ' (ENDS in blk %d: last use there)' % q['b1'] if p['b0'] <= q['b1'] <= p['b1'] and q['b1'] == p['b0'] else '')
                for q in hold) or 'not by an earlier pick of this function (class / call-crossing / pre-coloured)'))


INL_DRV, INL_EXP, INL_SITE, INL_REF, INL_ACC = 0x107180fd, 0x107181a8, 0x10718707, 0x10718242, 0x107187b3


def inltrace(C, d, want):
    """op90: one logging run of the unit; c2's inline decisions for the function(s) whose name contains `want`.
    Breakpoints [read in c2 0x107181a8]: 0x107180fd per-function driver (ecx = function record, [[ecx]+0x18] name);
    0x107181a8 expander entry (edx = depth, [esp+4] = budget); 0x10718707 per-site test (edi = callee symbol: +0x18
    name, +0x6b params, +0x6d IL size, +0x73 flags; esi = actual args, eax = hidden struct return; ebx = site:
    +8 inline_depth limit; [esp+0x30] sites left n, [esp+0x34] depth, [esp+0x48] budget; [0x1079f234] running total);
    0x10718242 = early refusal; 0x107187b3 = accepted (clone made; no expander entry after it = late refusal)."""
    import struct
    d, meta = C.load(d)
    bp = os.path.join(d, 'inl-bp.txt')
    log = os.path.join(d, 'inl-log.txt')
    with open(bp, 'w') as f:
        f.write('%x [[ecx+0]+0x18]+0:10\n' % INL_DRV)
        f.write('%x [[ecx+0]+0x18]+0:10 esp+4:2\n' % INL_EXP)
        f.write('%x [edi+0x18]+0:10 edi+0x6b:3 ebx+8:1 esp+0x30:1 esp+0x34:1 esp+0x48:1 abs+0x1079f234:1\n' % INL_SITE)
        f.write('%x\n%x\n' % (INL_REF, INL_ACC))
    rc, obj, out, w = C.run(d, wrap=[debugger(C), bp], env_extra={'DBG_OUT': log}, tag='inl', timeout=3600)
    if rc or not obj:
        sys.exit('c2replay force --inltrace: logging run failed rc %s: %s' % (rc, out[-400:]))
    res = ['# logging run gave the reference object: %s' % C.same_obj(os.path.join(d, 'ref.obj'), obj)]
    shutil.rmtree(w, ignore_errors=True)

    def nm(ds):
        return b''.join(struct.pack('<I', x) for x in ds).split(b'\0')[0].decode('latin-1')
    ev, _ = parse_log(log)
    on, pend = False, None
    for i, (addr, hit, regs, ds) in enumerate(ev):
        if addr == INL_DRV:
            on = want in nm(ds[0])
            if on:
                res.append('=== %s' % nm(ds[0]))
            continue
        if not on:
            continue
        if addr == INL_EXP:
            res.append('%s  [expand %s depth=%d budget=%d]' % ('  ' * regs['edx'], nm(ds[0]), regs['edx'], ds[1][0]))
        elif addr == INL_SITE:
            raw = struct.pack('<III', *ds[1])
            nparams, size = struct.unpack('<hh', raw[0:4])
            flags = struct.unpack('<I', raw[8:12])[0]
            lim, n, depth, budget, total = ds[2][0] & 0xff, ds[3][0], ds[4][0], ds[5][0], ds[6][0]
            why = []
            if lim < depth:
                why.append('depth')
            if not flags & 0x2000:
                if size > 40 and size > budget:
                    why.append('size')
                if total > 35000:
                    why.append('total')
            if regs['esi'] != nparams + regs['eax']:
                why.append('args')
            pend = (depth, '%s%-40s sz=%4d args=%d/%d+%d lim=%d B=%5d n=%2d share=%5d tot=%5d' % (
                '  ' * depth, nm(ds[0])[:40], size, regs['esi'], nparams, regs['eax'], lim, budget, n,
                (budget - (size if size > 40 else 0)) // max(n, 1), total), why)
        elif addr == INL_REF and pend:
            res.append(pend[1] + '  -> REFUSE(%s)' % ','.join(pend[2] or ['other']))
            pend = None
        elif addr == INL_ACC and pend:
            nxt = ev[i + 1] if i + 1 < len(ev) else None
            ok = nxt is not None and nxt[0] == INL_EXP and nxt[2]['edx'] == pend[0] + 1
            res.append(pend[1] + ('  -> INLINE' if ok else '  -> ACCEPTED-BUT-NOT-EXPANDED'))
            pend = None
    return res


def cmd_force(a):
    import c2replay as C
    import c2replay_mut as M
    if a.inltrace:
        print('\n'.join(inltrace(C, a.dir, a.fn if not a.fn.lower().startswith('0x') else fn_name(IL.Unit(a.dir), a.fn))))
        return 0
    u = IL.Unit(a.dir)
    name = fn_name(u, a.fn)
    addr = int(a.fn, 16) if a.fn.lower().startswith('0x') else None
    st = sites(C, a.dir, a.refresh)
    if not st.get('_identical'):
        print('WARNING: the logging run did not give the reference object')
    if name not in st:
        sys.exit('c2 did not compile %s in this set' % name)
    mine = st[name]
    if a.explain is not None:
        print_explain(explain(C, a.dir, name), a.explain or None)
        return 0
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
    p.add_argument('--inltrace', action='store_true',
                   help="op90: c2's real inline decision at every candidate site (budget, n, share, refusal test)")
    p.add_argument('--explain', type=int, nargs='?', const=0, metavar='K',
                   help='op86: every pick with its available set + scores; for pick K (or, without K, every tied '
                        'pick) which earlier ranges hold the unavailable registers')
    p.set_defaults(f=cmd_force)
