#!/usr/bin/env python
"""Machine-wide slot pool: limit how many heavy jobs (builds) run at once, across all worktrees.

  slots.sh run <pool> <max> [--weight W] [--cpu N] [--class C] [--timeout SEC] [--quiet] -- cmd args...
  slots.sh status [pool]     (no argument: every pool plus the CPU budget by class)
  slots.sh clean <pool>          drop stale holders now

`run` blocks until W units (default 1) of the pool's <max> units are free, runs the command with the
units held, releases them, and exits with the command's status (75 = timed out waiting).
State: $LR2_SHARED/notes/slots/<pool>/h-*.json, one file per holder {pid, weight, cmd, cwd, since};
a short-lived mkdir lock (.lock) serialises the check-and-take. A holder is stale (taken over) when
its PID is gone, or its heartbeat file mtime is older than STALE_S (the holder touches it every
HEARTBEAT_S; covers a reused PID or a frozen holder). Waiters poll with jitter, oldest waiter wins
(a ticket file w-*.json is kept while waiting; a newer waiter never overtakes an older one that fits).
GLOBAL CPU BUDGET (machine-wide, LR2_CPU_BUDGET threads, default 20): `--cpu N` additionally draws N threads from
one budget shared by all pools, with priority classes (--class or LR2_CPU_CLASS, default build):
verify (= ship/land) > build (cmp.sh, precheck, rt build) > game (rt.py launches) > equiv > perm. A waiting higher
class that can run gets freed units before any lower class; same class is FIFO. perm is background filler: at
most budget-8 threads. Pool "-" = budget only (no pool). Callers declare real thread use. In python:
`with slots.hold(cpu=8, cls="equiv"): ...`. LR2_NOSLOT=1 skips everything.
Environment: LR2_SLOTS_TIMEOUT (default 5400 s), LR2_SLOTS_DIR (override the state root).
STALL WATCHDOG: if nothing was granted anywhere for LR2_SLOTS_STALL_S (default 120) seconds, a waiter that has waited that
long and is the highest-priority oldest waiter that fits is granted regardless of the ordering rules; the line
"slots: broke a stall" goes to stderr and to <state root>/stalls.log. `status` prints a STALL line for waiters + no holder.
LIVE COPY: unless LR2_SLOTS_NOLIVE=1, this file adopts the definitions of the integrator worktree's tools/slots.py
(<repo parent>/lr2-wt/integrator/tools/slots.py, or LR2_SLOTS_LIVE=<path>) when it exists, so a scheduler fix reaches
every worktree at once. `slots.sh selftest` runs the scheduler regression tests (tools/slots_selftest.py).
"""
import ctypes
import json
import os
import random
import shutil
import subprocess
import sys
import threading
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HEARTBEAT_S = 20
STALE_S = 180
LOCK_STALE_S = 30
TIMEOUT_DEFAULT = 5400


def shared_root():
    if os.environ.get('LR2_SHARED'):
        return os.environ['LR2_SHARED']
    p = subprocess.run(['git', '-C', ROOT, 'rev-parse', '--path-format=absolute', '--git-common-dir'],
                       capture_output=True, text=True)
    c = p.stdout.strip()
    return os.path.dirname(c) if c else ROOT


def pool_dir(pool):
    base = os.environ.get('LR2_SLOTS_DIR') or os.path.join(shared_root(), 'notes', 'slots')
    d = os.path.join(base, pool)
    os.makedirs(d, exist_ok=True)
    return d


def pid_alive(pid):
    if os.name == 'nt':
        k = ctypes.windll.kernel32
        h = k.OpenProcess(0x1000, False, pid)  # PROCESS_QUERY_LIMITED_INFORMATION
        if not h:
            return False
        code = ctypes.c_ulong()
        ok = k.GetExitCodeProcess(h, ctypes.byref(code))
        k.CloseHandle(h)
        return bool(ok) and code.value == 259  # STILL_ACTIVE
    try:
        os.kill(pid, 0)
        return True
    except OSError:
        return False


def read(p):
    try:
        with open(p) as f:
            return json.load(f)
    except Exception:
        return None


def stale(path, d):
    """A holder/waiter file is stale if its pid is dead or its heartbeat stopped."""
    try:
        age = time.time() - os.path.getmtime(path)
    except OSError:
        return False
    if d is None:
        return age > 5  # unreadable and not being written right now
    return (not pid_alive(int(d.get('pid', 0)))) or age > STALE_S


class Lock:
    def __init__(self, d):
        self.p = os.path.join(d, '.lock')

    def __enter__(self):
        while True:
            try:
                os.mkdir(self.p)
                return self
            except (FileExistsError, PermissionError):   # Windows: mkdir during another process's rmdir -> access denied; retry
                try:
                    if time.time() - os.path.getmtime(self.p) > LOCK_STALE_S:
                        os.rmdir(self.p)
                        continue
                except OSError:
                    pass
                time.sleep(0.05 + random.random() * 0.1)

    def __exit__(self, *a):
        try:
            os.rmdir(self.p)
        except OSError:
            pass


def scan(d, prefix, drop_stale=True):
    out = []
    for n in sorted(os.listdir(d)):
        if not (n.startswith(prefix) and n.endswith('.json')):
            continue
        p = os.path.join(d, n)
        j = read(p)
        if drop_stale and stale(p, j):
            try:
                os.remove(p)
            except OSError:
                pass
            continue
        if j is not None:
            j['_file'] = n
            out.append(j)
    return out


CPU_POOL = 'cpu'
# priority classes of the global CPU budget: lower rank wins freed units
RANKS = {'verify': 0, 'ship': 0, 'land': 0, 'build': 1, 'game': 2, 'equiv': 3, 'perm': 4}
PERM_HEADROOM = 8          # permuter (rank 4) may hold at most budget - PERM_HEADROOM threads


def cpu_budget():
    return int(os.environ.get('LR2_CPU_BUDGET', '20'))


def pool_free(pool, mx):
    if pool == '-':
        return 10 ** 9
    return mx - sum(int(h.get('weight', 1)) for h in scan(pool_dir(pool), 'h-'))


class _Null:
    def __enter__(self):
        return self

    def __exit__(self, *a):
        pass


def base_dir():
    return os.environ.get('LR2_SLOTS_DIR') or os.path.join(shared_root(), 'notes', 'slots')


def stall_s():
    return float(os.environ.get('LR2_SLOTS_STALL_S', '120'))


def note_grant():
    """Stamp 'something was granted somewhere' (the stall watchdog's progress clock)."""
    p = os.path.join(base_dir(), 'last_grant')
    try:
        with open(p, 'a'):
            pass
        os.utime(p, None)
    except OSError:
        pass


def since_grant():
    try:
        return time.time() - os.path.getmtime(os.path.join(base_dir(), 'last_grant'))
    except OSError:
        return 1e9


def log_stall(msg):
    line = '%s slots: broke a stall: %s' % (time.strftime('%Y-%m-%dT%H:%M:%S'), msg)
    print(line, file=sys.stderr, flush=True)
    try:
        with open(os.path.join(base_dir(), 'stalls.log'), 'a') as f:
            f.write(line + chr(10))
    except OSError:
        pass


GRANT_LOG_MAX = 5 * 1024 * 1024


def log_grant(kind, me, waited=None, held=None, forced=False):
    """Grant/release log (perfB; logging only, no effect on scheduling): one TSV line per event in
    <state root>/grants.log (rotated to grants.log.1 at 5 MB) and, when LR2_SLOTS_TRACE names a file, there too
    (tools/land.py sets it to collect the waits of its own children). Columns: time, G(rant)/R(elease)/T(imeout),
    pid, pool, class, weight, cpu, waited s, held s, forced (stall watchdog), cwd, command."""
    try:
        line = '\t'.join([time.strftime('%Y-%m-%dT%H:%M:%S'), kind, str(me.get('pid')), str(me.get('pool')), str(me.get('cls')),
                          str(me.get('weight')), str(me.get('cpu')), '' if waited is None else '%.1f' % waited,
                          '' if held is None else '%.1f' % held, '1' if forced else '0', str(me.get('cwd', ''))[:120],
                          str(me.get('cmd', '')).replace('\t', ' ').replace('\n', ' ')[:160]]) + '\n'
        targets = [os.path.join(base_dir(), 'grants.log')]
        if os.environ.get('LR2_SLOTS_TRACE'):
            targets.append(os.environ['LR2_SLOTS_TRACE'])
        for t in targets:
            try:
                if t == targets[0] and os.path.getsize(t) > GRANT_LOG_MAX:
                    os.replace(t, t + '.1')
            except OSError:
                pass
            with open(t, 'a') as f:
                f.write(line)
    except Exception:
        pass


def verify_hold_s():
    return float(os.environ.get('LR2_SLOTS_VERIFY_HOLD_S', '600'))


def held_for_verify(me, cd):
    """perfB2 (coordinator: the merge pipeline wins): a game-class or lower waiter does not start while a verify-class
    (land/ship) CPU waiter is queued - also when that waiter is blocked on its own pool, and also not via the stall
    watchdog - so verify gets the budget as game launches finish. Guard: a waiter that has waited longer than
    LR2_SLOTS_VERIFY_HOLD_S (600 s) is no longer held (no starvation). Pure deferral of lower classes to verify:
    verify never defers to them, so it adds no wait cycle."""
    if int(me.get('rank', 0)) < RANKS['game'] or not cd:
        return False
    try:
        if time.time() - float(me.get('since', time.time())) > verify_hold_s():
            return False
    except (TypeError, ValueError):
        return False
    return any(int(x.get('rank', 9)) == RANKS['verify'] and x['id'] != me['id'] for x in scan(cd, 'w-'))


def fits(x, cd):
    """Could waiter x run right now (capacity only)?"""
    cfree = cpu_budget() - sum(int(h['cpu']) for h in scan(cd, 'h-'))
    if int(x.get('cpu', 0)) > cfree:
        return False
    if x['pool'] == '-':
        return True
    hs = scan(pool_dir(x['pool']), 'h-')
    free = int(x['max']) - sum(int(h.get('weight', 1)) for h in hs)
    w = int(x.get('weight', 1))
    return w <= free or (not hs and w > int(x['max']))


def fair_s():
    return float(os.environ.get('LR2_SLOTS_FAIR_S', '300'))


def aged(x):
    """Fairness bound: a waiter that has waited longer than LR2_SLOTS_FAIR_S (300 s) blocks younger waiters even while its
    cpu request does not fit yet (so the budget drains for it); before that, younger ones that fit backfill past it."""
    try:
        return time.time() - float(x.get('since', time.time())) > fair_s()
    except (TypeError, ValueError):
        return False


def break_stall(d, mx, w, me, ticket, waited):
    """Watchdog: waiters exist, nothing was granted anywhere for stall_s() seconds and we have waited that long.
    If we are the highest-priority oldest waiter that fits (rank, then age; across this pool and the cpu budget),
    take the slot regardless of the ordering rules. Returns the holder paths or None."""
    n = stall_s()
    cd = pool_dir(CPU_POOL)
    # The no-grant clock is machine-wide, so grants in other pools kept resetting it (b232: 12 min wait). A pool with
    # no live holder cannot make progress by itself, so there the waiter's own wait is the clock.
    pool_idle = bool(d) and not scan(d, 'h-')
    if waited < n or (since_grant() < n and not pool_idle):
        return None
    if held_for_verify(me, cd):
        return None   # perfB2: the watchdog does not push a game launch past a queued verify waiter
    cands = {}
    for dd in ([d] if d else []) + [cd]:
        for x in scan(dd, 'w-'):
            cands[x['id']] = x
    cands[me['id']] = me
    for x in sorted(cands.values(), key=lambda x: (int(x.get('rank', 1)), x['seq'])):
        if fits(x, cd):
            if x['id'] != me['id']:
                return None  # that waiter breaks the stall (its own watchdog), or the normal rules serve it now
            break
    else:
        return None
    paths = try_take(d, mx, w, me, ticket, force=True)
    if paths is not None:
        me['_forced'] = True
        log_stall('pid %s (%s, class %s, pool %s) granted after %d s with no grant anywhere for %d s; waiters: %s' % (
            me['pid'], me['cwd'], me['cls'], me['pool'], waited, n,
            ', '.join('%s/%s/w%s' % (x['pid'], x['cls'], x.get('weight', 1)) for x in cands.values())))
    return paths


def try_take(d, mx, w, me, ticket, force=False):
    """Under the locks: take w pool units and me['cpu'] budget threads if free and no waiter that should go first
    (an older waiter of the same pool that fits; any higher-priority cpu waiter that could run; an older same-class
    cpu waiter that fits) is ahead of us. force=True (the stall watchdog) skips those ordering rules and keeps only the
    capacity checks. Returns the holder file paths or None."""
    cpu = int(me.get('cpu', 0))
    cd = pool_dir(CPU_POOL) if cpu else None
    with (Lock(cd) if cd else _Null()):
        with (Lock(d) if d else _Null()):
            if d:
                holders = scan(d, 'h-')
                used = sum(int(h.get('weight', 1)) for h in holders)
                waiters = [x for x in scan(d, 'w-') if x['_file'] != ticket]
                free = mx - used
                for x in ([] if force else waiters):
                    if x['seq'] < me['seq'] and int(x.get('weight', 1)) <= free and int(x.get('rank', 0)) <= int(me.get('rank', 0))                             and (aged(x) or fits(x, pool_dir(CPU_POOL))):  # a lower-priority older waiter must not block (deadlocks with the cpu rule below); one whose cpu does not fit now does not block either, until it has aged (b232)
                        return None  # an older waiter will take what is free
                if not (w <= free or (not holders and w > mx)):  # an oversized job may run alone
                    return None
            if cpu:
                budget = cpu_budget()
                hs = scan(cd, 'h-')
                cfree = budget - sum(int(h['cpu']) for h in hs)
                if me['cls'] == 'perm' and sum(int(h['cpu']) for h in hs if h['cls'] == 'perm') + cpu > budget - PERM_HEADROOM:
                    return None
                if cpu > cfree:
                    return None
                if not force and held_for_verify(me, cd):
                    return None
                for x in ([] if force else scan(cd, 'w-')):
                    if x['_file'] == ticket:
                        continue
                    if x['rank'] < me['rank'] and pool_free(x['pool'], int(x['max'])) >= int(x['weight']):
                        return None  # a higher class is waiting and can run as soon as units free up
                    if x['rank'] == me['rank'] and x['seq'] < me['seq'] and (int(x['cpu']) <= cfree or aged(x)) \
                            and pool_free(x['pool'], int(x['max'])) >= int(x['weight']):   # perfB: not behind one stuck on its full pool
                        return None
            paths = []
            for dd in (d, cd):
                if dd:
                    path = os.path.join(dd, 'h-%s.json' % me['id'])
                    with open(path, 'w') as f:
                        json.dump(me, f)
                    paths.append(path)
            note_grant()
            return paths


def heartbeat(paths, stop):
    while not stop.wait(HEARTBEAT_S):
        for p in paths:
            try:
                os.utime(p, None)
            except OSError:
                pass


class Held:
    """Pool units + CPU-budget threads held by this process until release()."""

    def __init__(self, paths, stop, me=None, waited=None):
        self.paths, self.stop = paths, stop
        self.me, self.waited, self.t0 = me, waited, time.time()

    def release(self):
        if self.me is not None and not self.stop.is_set():
            log_grant('R', self.me, self.waited, time.time() - self.t0, self.me.get('_forced', False))
        self.stop.set()
        for p in self.paths:
            try:
                os.remove(p)
            except OSError:
                pass


def _drop(tickets, stop):
    stop.set()
    for t in tickets:
        try:
            os.remove(t)
        except OSError:
            pass


def acquire(pool, mx, w=1, cpu=0, cls='build', timeout=None, quiet=False, cmd=''):
    """Block until `w` units of pool `pool` (max `mx`; '-' = no pool) and `cpu` threads of the global budget are
    free, honouring class priority. Returns a Held, or None on timeout."""
    if timeout is None:
        timeout = float(os.environ.get('LR2_SLOTS_TIMEOUT', TIMEOUT_DEFAULT))
    if cls not in RANKS:
        cls = 'build'
    budget = cpu_budget()
    if cpu:
        cpu = max(1, min(int(cpu), budget - (PERM_HEADROOM if cls == 'perm' else 0)))
    d = None if pool == '-' else pool_dir(pool)
    pid = os.getpid()
    ident = '%d-%d' % (pid, int(time.time() * 1000))
    me = {'id': ident, 'pid': pid, 'weight': w, 'cmd': cmd[:200], 'cwd': os.getcwd(), 'since': time.time(),
          'seq': time.time_ns(), 'cpu': cpu, 'cls': cls, 'rank': RANKS[cls], 'pool': pool, 'max': mx}
    ticket = 'w-%s.json' % ident
    tickets = [os.path.join(dd, ticket) for dd in ([d] if d else []) + ([pool_dir(CPU_POOL)] if cpu else [])]
    for t in tickets:
        with open(t, 'w') as f:
            json.dump(me, f)
    tstop = threading.Event()
    threading.Thread(target=heartbeat, args=(list(tickets), tstop), daemon=True).start()
    t0 = time.time()
    told = False
    try:
        while True:
            paths = try_take(d, mx, w, me, ticket) or break_stall(d, mx, w, me, ticket, time.time() - t0)
            if paths is not None:
                break
            if time.time() - t0 > timeout:
                hs = scan(d, 'h-') if d else []
                print('slots: timed out after %d s waiting for pool "%s" cpu=%d class=%s (%d/%s units in use by: %s). '
                      'Raise LR2_SLOTS_TIMEOUT, or check `tools/slots.sh status`.' % (
                          timeout, pool, cpu, cls, sum(int(h.get('weight', 1)) for h in hs), mx,
                          '; '.join('pid %s %s' % (h['pid'], h['cwd']) for h in hs)), file=sys.stderr)
                _drop(tickets, tstop)
                log_grant('T', me, time.time() - t0)
                return None
            if not told and not quiet:
                print('slots: waiting for pool "%s" (class %s, %d cpu threads of budget %d)...' % (pool, cls, cpu, budget),
                      file=sys.stderr, flush=True)
                told = True
            time.sleep(0.5 + random.random())
    except BaseException:
        _drop(tickets, tstop)
        raise
    _drop(tickets, tstop)
    hstop = threading.Event()
    threading.Thread(target=heartbeat, args=(list(paths), hstop), daemon=True).start()
    if told and not quiet:
        print('slots: got %s after %d s' % (pool, time.time() - t0), file=sys.stderr, flush=True)
    log_grant('G', me, time.time() - t0, None, me.get('_forced', False))
    return Held(paths, hstop, me, time.time() - t0)


class hold:
    """with slots.hold(cpu=8, cls='equiv'): ...  (in-process use by python tools; budget only, no pool)"""

    def __init__(self, cpu, cls, timeout=None, quiet=True):
        self.args = ('-', 0, 0, cpu, cls, timeout, quiet, 'in-process %s' % ' '.join(sys.argv)[:120])
        self.h = None

    def __enter__(self):
        if not os.environ.get('LR2_NOSLOT'):
            self.h = acquire(*self.args)
            if self.h is None:
                raise RuntimeError('slots: timed out waiting for the CPU budget')
        return self

    def __exit__(self, *a):
        if self.h:
            self.h.release()


def cmd_run(args):
    timeout = float(os.environ.get('LR2_SLOTS_TIMEOUT', TIMEOUT_DEFAULT))
    w = 1
    quiet = False
    cpu = 0
    cls = os.environ.get('LR2_CPU_CLASS', 'build')
    rest = args
    pos = []
    while rest and rest[0] != '--':
        a = rest.pop(0)
        if a == '--weight':
            w = int(rest.pop(0))
        elif a == '--timeout':
            timeout = float(rest.pop(0))
        elif a == '--cpu':
            cpu = int(rest.pop(0))
        elif a == '--class':
            cls = rest.pop(0)
        elif a == '--quiet':
            quiet = True
        else:
            pos.append(a)
    if len(pos) != 2 or not rest or rest[0] != '--' or len(rest) < 2:
        print(__doc__)
        return 2
    pool, mx = pos[0], int(pos[1])
    command = rest[1:]
    h = acquire(pool, mx, w, cpu, cls, timeout, quiet, ' '.join(command))
    if h is None:
        return 75
    try:
        return subprocess.call(command)
    except KeyboardInterrupt:
        return 130
    except FileNotFoundError:
        print('slots: cannot run %s' % command[0], file=sys.stderr)
        return 127
    finally:
        h.release()


def _cls_match(h, cl):
    return h['cls'] == cl or (cl == 'verify' and h['cls'] in ('ship', 'land'))


def cmd_status(args):
    base = os.environ.get('LR2_SLOTS_DIR') or os.path.join(shared_root(), 'notes', 'slots')
    # (rt5) only directories are pools: notes/slots also holds plain files (last_grant)
    pools = args or (sorted(x for x in os.listdir(base) if os.path.isdir(os.path.join(base, x)))
                     if os.path.isdir(base) else [])
    for pool in pools:
        d = pool_dir(pool)
        hs, ws = scan(d, 'h-'), scan(d, 'w-')
        if pool == CPU_POOL:
            if ws and not hs and max(time.time() - x['since'] for x in ws) > 30:
                print('STALL: the CPU budget has %d waiter(s), no holder and %d threads free; the watchdog grants after %d s'
                      ' without any grant (LR2_SLOTS_STALL_S)' % (len(ws), cpu_budget(), stall_s()))
            print('CPU budget: %d/%d threads in use, %d waiting (LR2_CPU_BUDGET)' % (sum(int(h['cpu']) for h in hs), cpu_budget(), len(ws)))
            for cl in ('verify', 'build', 'game', 'equiv', 'perm'):
                mine = [h for h in hs if _cls_match(h, cl)]
                print('  class %-7s rank %d: %2d threads in %d jobs, %d waiting' % (
                    cl, RANKS[cl], sum(int(h['cpu']) for h in mine), len(mine), len([x for x in ws if _cls_match(x, cl)])))
            for h in hs:
                print('  held  pid %-6s cpu=%-2s %-6s %4d s  %s  [%s]' % (h['pid'], h['cpu'], h['cls'], time.time() - h['since'], h['cmd'][:50], h['cwd']))
            for x in ws:
                print('  wait  pid %-6s cpu=%-2s %-6s %4d s  %s' % (x['pid'], x['cpu'], x['cls'], time.time() - x['since'], x['cmd'][:50]))
            continue
        if ws and not hs and (pool != CPU_POOL or True):
            old = max(time.time() - x['since'] for x in ws)
            cfree = cpu_budget() - sum(int(h['cpu']) for h in scan(pool_dir(CPU_POOL), 'h-'))
            if old > 30 and (pool == CPU_POOL or cfree > 0):
                print('STALL: pool %s has %d waiter(s) (oldest %d s) and no holder while CPU budget is free (%d of %d); the watchdog'
                      ' grants after %d s without any grant (LR2_SLOTS_STALL_S); see notes/slots/stalls.log' % (
                          pool, len(ws), old, cfree, cpu_budget(), stall_s()))
        print('pool %s: %d units held by %d, %d waiting' % (pool, sum(int(h.get('weight', 1)) for h in hs), len(hs), len(ws)))
        for h in hs:
            print('  held  pid %-6s w=%s %4d s  %s  [%s]' % (h['pid'], h.get('weight', 1), time.time() - h['since'], h['cmd'][:60], h['cwd']))
        for x in ws:
            print('  wait  pid %-6s w=%s %4d s  %s' % (x['pid'], x.get('weight', 1), time.time() - x['since'], x['cmd'][:60]))
    return 0


def main():
    a = sys.argv[1:]
    if not a:
        print(__doc__)
        return 2
    if a[0] == 'run':
        return cmd_run(a[1:])
    if a[0] == 'selftest':
        import slots_selftest
        return slots_selftest.run()
    if a[0] == 'status':
        return cmd_status(a[1:])
    if a[0] == 'clean':
        for pool in a[1:]:
            d = pool_dir(pool)
            with Lock(d):
                scan(d, 'h-')
                scan(d, 'w-')
        return 0
    print(__doc__)
    return 2


def _adopt_live():
    """Every worktree runs the scheduler of the integrator worktree when it exists (the fix of a scheduler bug reaches
    all agents at once, without merging): this module's definitions are replaced by the live copy's. Falls back to
    this file when the live one is missing, unreadable or does not compile. LR2_SLOTS_NOLIVE=1 disables it
    (the self-test); LR2_SLOTS_LIVE=<path> overrides the location."""
    if os.environ.get('LR2_SLOTS_NOLIVE') or globals().get('_IS_LIVE') or sys.argv[1:2] == ['selftest']:
        return
    live = os.environ.get('LR2_SLOTS_LIVE') or os.path.join(os.path.dirname(shared_root()), 'lr2-wt', 'integrator', 'tools', 'slots.py')
    try:
        if not os.path.exists(live) or os.path.samefile(live, os.path.abspath(__file__)):
            return
        code = compile(open(live, encoding='utf-8').read(), live, 'exec')
        g = dict(globals(), _IS_LIVE=True, __name__='lr2_slots_live')
        exec(code, g)
        globals().update({k: v for k, v in g.items() if not k.startswith('__')})
    except Exception:
        pass


_adopt_live()


if __name__ == '__main__':
    sys.exit(main())
