#!/usr/bin/env python
"""Machine-wide slot pool: limit how many heavy jobs (builds) run at once, across all worktrees.

  slots.sh run <pool> <max> [--weight W] [--timeout SEC] [--quiet] -- cmd args...
  slots.sh status [pool]
  slots.sh clean <pool>          drop stale holders now

`run` blocks until W units (default 1) of the pool's <max> units are free, runs the command with the
units held, releases them, and exits with the command's status (75 = timed out waiting).
State: $LR2_SHARED/notes/slots/<pool>/h-*.json, one file per holder {pid, weight, cmd, cwd, since};
a short-lived mkdir lock (.lock) serialises the check-and-take. A holder is stale (taken over) when
its PID is gone, or its heartbeat file mtime is older than STALE_S (the holder touches it every
HEARTBEAT_S; covers a reused PID or a frozen holder). Waiters poll with jitter, oldest waiter wins
(a ticket file w-*.json is kept while waiting; a newer waiter never overtakes an older one that fits).
Environment: LR2_SLOTS_TIMEOUT (default 5400 s), LR2_SLOTS_DIR (override the state root).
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
            except FileExistsError:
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


def try_take(d, mx, w, me, ticket):
    """Under the lock: take w units if free and no older waiter that fits is ahead of us."""
    with Lock(d):
        holders = scan(d, 'h-')
        used = sum(int(h.get('weight', 1)) for h in holders)
        waiters = [x for x in scan(d, 'w-') if x['_file'] != ticket]
        free = mx - used
        for x in waiters:
            if x['seq'] < me['seq'] and int(x.get('weight', 1)) <= free:
                return None  # an older waiter will take what is free
        if w <= free or (not holders and w > mx):  # an oversized job may run alone
            path = os.path.join(d, 'h-%s.json' % me['id'])
            with open(path, 'w') as f:
                json.dump(me, f)
            return path
    return None


def heartbeat(paths, stop):
    while not stop.wait(HEARTBEAT_S):
        for p in paths:
            try:
                os.utime(p, None)
            except OSError:
                pass


def cmd_run(args):
    timeout = float(os.environ.get('LR2_SLOTS_TIMEOUT', TIMEOUT_DEFAULT))
    w = 1
    quiet = False
    rest = args
    pos = []
    while rest and rest[0] != '--':
        a = rest.pop(0)
        if a == '--weight':
            w = int(rest.pop(0))
        elif a == '--timeout':
            timeout = float(rest.pop(0))
        elif a == '--quiet':
            quiet = True
        else:
            pos.append(a)
    if len(pos) != 2 or not rest or rest[0] != '--' or len(rest) < 2:
        print(__doc__)
        return 2
    pool, mx = pos[0], int(pos[1])
    command = rest[1:]
    d = pool_dir(pool)
    pid = os.getpid()
    ident = '%d-%d' % (pid, int(time.time() * 1000))
    me = {'id': ident, 'pid': pid, 'weight': w, 'cmd': ' '.join(command)[:200], 'cwd': os.getcwd(),
          'since': time.time(), 'seq': time.time_ns()}
    ticket = 'w-%s.json' % ident
    tpath = os.path.join(d, ticket)
    with open(tpath, 'w') as f:
        json.dump(me, f)
    stop = threading.Event()
    threading.Thread(target=heartbeat, args=([tpath], stop), daemon=True).start()
    t0 = time.time()
    told = False
    hpath = None
    try:
        while True:
            hpath = try_take(d, mx, w, me, ticket)
            if hpath:
                break
            if time.time() - t0 > timeout:
                hs = scan(d, 'h-')
                print('slots: timed out after %d s waiting for pool "%s" (%d/%d units in use by: %s). '
                      'Raise LR2_SLOTS_TIMEOUT, or check `tools/slots.sh status %s`.' % (
                          timeout, pool, sum(int(h.get('weight', 1)) for h in hs), mx,
                          '; '.join('pid %s %s' % (h['pid'], h['cwd']) for h in hs), pool), file=sys.stderr)
                return 75
            if not told and not quiet:
                hs = scan(d, 'h-')
                print('slots: waiting for pool "%s" (%d/%d in use)...' % (
                    pool, sum(int(h.get('weight', 1)) for h in hs), mx), file=sys.stderr, flush=True)
                told = True
            time.sleep(0.5 + random.random())
        stop.set()
        try:
            os.remove(tpath)
        except OSError:
            pass
        stop = threading.Event()
        threading.Thread(target=heartbeat, args=([hpath], stop), daemon=True).start()
        if told and not quiet:
            print('slots: got %s after %d s' % (pool, time.time() - t0), file=sys.stderr, flush=True)
        try:
            return subprocess.call(command)
        except KeyboardInterrupt:
            return 130
        except FileNotFoundError:
            exe = shutil.which(command[0])
            print('slots: cannot run %s' % command[0], file=sys.stderr)
            return 127
    finally:
        stop.set()
        for p in (hpath, tpath):
            if p:
                try:
                    os.remove(p)
                except OSError:
                    pass


def cmd_status(args):
    base = os.environ.get('LR2_SLOTS_DIR') or os.path.join(shared_root(), 'notes', 'slots')
    pools = args or (sorted(os.listdir(base)) if os.path.isdir(base) else [])
    for pool in pools:
        d = pool_dir(pool)
        hs, ws = scan(d, 'h-'), scan(d, 'w-')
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


if __name__ == '__main__':
    sys.exit(main())
