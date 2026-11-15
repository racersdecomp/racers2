#!/usr/bin/env python
"""Merge queue: agents submit finished branches, the coordinator (or a background loop) lands them.

  tools/queue.sh submit <branch> [--note "..."]    any agent, any worktree; records commit, time, note
  tools/queue.sh status [--all|--failed]           pending / running / recent results (default: open + last 15)
  tools/queue.sh run [--once] [--push] [--ship-every N] [--loop SEC] [--no-ship] [--no-build]
  tools/queue.sh retry <id|branch>                 put a FAILED entry back in the queue (a new submit also works)
  tools/queue.sh cancel <id|branch>

`run` (one runner at a time; lock with heartbeat and stale takeover) takes PENDING entries oldest first and
runs `tools/land.py <commit>` on the integrator worktree (default ../lr2-wt/integrator or $LR2_INTEGRATOR),
serialised per worktree by land.py's own lock. land.py merges, regenerates src/stubs_auto.cpp, runs the
precheck + build + regression gate; on conflict / regression / precheck FAIL the integration tree is left
untouched and the entry is marked FAILED with the short reason; the runner continues with the next entry.
When the queue drains (or after every N successful lands with --ship-every N) `tools/ship.py HEAD` verifies
the integration tip with a clean build; --push also pushes it. --once handles a single entry and does not
ship. --loop SEC keeps polling every SEC seconds instead of exiting when the queue is empty (the ship then
happens whenever it drains). --no-ship never ships. LR2_SHIP_CMD replaces the ship command (testing).
Idempotent: submitting the same branch@commit twice is a no-op; a newer commit of a still-PENDING branch
supersedes the old entry. A runner that died mid-land is recovered at the next start (a half-done merge is
aborted, a landed-but-unrecorded entry is marked LANDED, otherwise the entry goes back to PENDING).

State: $LR2_SHARED/notes/landq/ (override: LR2_LANDQ): e/<id>.json one file per submission, ledger.md one
line per finished entry (the coordinator only needs `grep FAILED notes/landq/ledger.md`), log-<id>.txt per
land, runner.lock.
"""
import json
import os
import re
import subprocess
import sys
import threading
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HEARTBEAT_S = 15
STALE_S = 120


def shared_root():
    if os.environ.get('LR2_SHARED'):
        return os.environ['LR2_SHARED']
    p = subprocess.run(['git', '-C', ROOT, 'rev-parse', '--path-format=absolute', '--git-common-dir'], capture_output=True, text=True)
    c = p.stdout.strip()
    return os.path.dirname(c) if c else ROOT


SHARED = shared_root()
QDIR = os.environ.get('LR2_LANDQ') or os.path.join(SHARED, 'notes', 'landq')
EDIR = os.path.join(QDIR, 'e')
LEDGER = os.path.join(QDIR, 'ledger.md')
LOCK = os.path.join(QDIR, 'runner.lock')


def integrator():
    return os.environ.get('LR2_INTEGRATOR') or os.path.join(os.path.dirname(SHARED), 'lr2-wt', 'integrator')


def git(*a, cwd=None):
    p = subprocess.run(['git'] + list(a), cwd=cwd or SHARED, capture_output=True, text=True, errors='replace')
    return p.returncode, p.stdout.strip(), p.stderr.strip()


def now():
    return time.strftime('%Y-%m-%d %H:%M:%S')


def load_all():
    os.makedirs(EDIR, exist_ok=True)
    out = []
    for n in sorted(os.listdir(EDIR)):
        if n.endswith('.json'):
            try:
                out.append(json.load(open(os.path.join(EDIR, n))))
            except Exception:
                pass
    return out


def save(e):
    p = os.path.join(EDIR, e['id'] + '.json')
    tmp = p + '.tmp%d' % os.getpid()
    with open(tmp, 'w') as f:
        json.dump(e, f, indent=1)
    os.replace(tmp, p)


def ledger(line):
    os.makedirs(QDIR, exist_ok=True)
    with open(LEDGER, 'a') as f:
        f.write('- %s %s\n' % (now(), line))


def find(key):
    es = load_all()
    m = [e for e in es if e['id'] == key or e['id'].endswith(key)]
    if not m:
        m = [e for e in es if e['branch'] == key]
    return m[-1] if m else None


# --------------------------------------------------------------------------------------------- submit

def cmd_submit(a):
    note = ''
    if '--note' in a:
        i = a.index('--note')
        note = a[i + 1]
        a = a[:i] + a[i + 2:]
    if len(a) != 1:
        print(__doc__)
        return 2
    branch = a[0]
    rc, sha, err = git('rev-parse', '--verify', '-q', branch + '^{commit}')
    if rc:
        print('queue: unknown branch %s' % branch)
        return 2
    # warn about uncommitted work in the worktree that has this branch checked out
    rc, wl, _ = git('worktree', 'list', '--porcelain')
    cur = None
    for line in wl.splitlines():
        if line.startswith('worktree '):
            cur = line[9:]
        elif cur and line.strip() == 'branch refs/heads/' + branch.replace('refs/heads/', ''):
            st = git('status', '--porcelain', '--untracked-files=no', cwd=cur)[1]
            if st:
                print('queue: WARNING %s has uncommitted tracked changes; only the committed tip %s is queued' % (cur, sha[:7]))
    integ = integrator()
    if os.path.isdir(integ) and git('merge-base', '--is-ancestor', sha, 'HEAD', cwd=integ)[0] == 0:
        print('queue: %s (%s) is already contained in the integration branch; nothing to land' % (branch, sha[:7]))
        return 0
    es = load_all()
    for e in es:
        if e['branch'] == branch and e['commit'] == sha and e['status'] in ('PENDING', 'RUNNING', 'LANDED'):
            print('queue: already queued: %s @ %s (%s, id %s)' % (branch, sha[:7], e['status'], e['id'][-6:]))
            return 0
    for e in es:
        if e['branch'] == branch and e['status'] == 'PENDING':
            e['status'], e['reason'] = 'SUPERSEDED', 'resubmitted at %s' % sha[:7]
            save(e)
    seq = time.time_ns()
    e = {'id': '%d' % (seq // 1000), 'seq': seq, 'branch': branch, 'commit': sha, 'time': now(), 'note': note,
         'status': 'PENDING', 'reason': '', 'from': os.path.basename(ROOT)}
    save(e)
    pos = len([x for x in es if x['status'] == 'PENDING' and x['branch'] != branch]) + 1
    print('queue: submitted %s @ %s (id %s, position %d). Check: tools/queue.sh status' % (branch, sha[:7], e['id'][-6:], pos))
    return 0


# ---------------------------------------------------------------------------------------------- status

def cmd_status(a):
    es = load_all()
    show = es
    if '--failed' in a:
        show = [e for e in es if e['status'] == 'FAILED']
    elif '--all' not in a:
        done = [e for e in es if e['status'] not in ('PENDING', 'RUNNING')][-15:]
        show = sorted([e for e in es if e['status'] in ('PENDING', 'RUNNING')] + done, key=lambda e: e['seq'])
    h = lock_holder()
    print('runner: %s' % ('pid %s since %s' % (h['pid'], h['since']) if h else 'not running'))
    print('open: %d pending, %d running; failed: %d' % tuple(len([e for e in es if e['status'] == s]) for s in ('PENDING', 'RUNNING', 'FAILED')))
    for e in show:
        print('  %-10s %s %-26s %s %s%s%s' % (e['status'], e['id'][-6:], e['branch'], e['commit'][:7], e['time'][5:16],
                                              ('  | ' + e['reason'][:150]) if e.get('reason') else '',
                                              ('  [%s]' % e['note'][:60]) if e.get('note') else ''))
    return 0


def cmd_retry(a):
    e = find(a[0]) if a else None
    if not e:
        print('queue: no such entry')
        return 2
    rc, sha, _ = git('rev-parse', '--verify', '-q', e['branch'] + '^{commit}')
    if not rc:
        e['commit'] = sha
    e['status'], e['reason'] = 'PENDING', ''
    save(e)
    print('queue: %s back in the queue @ %s' % (e['branch'], e['commit'][:7]))
    return 0


def cmd_cancel(a):
    e = find(a[0]) if a else None
    if not e or e['status'] != 'PENDING':
        print('queue: no such PENDING entry')
        return 2
    e['status'], e['reason'] = 'CANCELLED', 'cancelled'
    save(e)
    return 0


# -------------------------------------------------------------------------------------------- runner

def pid_alive(pid):
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import slots
    return slots.pid_alive(pid)


def lock_holder():
    p = os.path.join(LOCK, 'holder.json')
    try:
        h = json.load(open(p))
        if pid_alive(int(h['pid'])) and time.time() - os.path.getmtime(p) < STALE_S:
            return h
    except Exception:
        pass
    return None


def acquire():
    os.makedirs(QDIR, exist_ok=True)
    for _ in range(3):
        try:
            os.mkdir(LOCK)
        except FileExistsError:
            if lock_holder():
                return False
            try:   # stale (holder gone / frozen) or half-created: take over
                st = time.time() - os.path.getmtime(LOCK)
            except OSError:
                continue
            if not os.path.exists(os.path.join(LOCK, 'holder.json')) and st < 5:
                time.sleep(2)     # another runner is just creating it
                continue
            release()
            continue
        json.dump({'pid': os.getpid(), 'since': now()}, open(os.path.join(LOCK, 'holder.json'), 'w'))
        return True
    return False


def release():
    try:
        os.remove(os.path.join(LOCK, 'holder.json'))
    except OSError:
        pass
    try:
        os.rmdir(LOCK)
    except OSError:
        pass


def heartbeat(stop):
    p = os.path.join(LOCK, 'holder.json')
    while not stop.wait(HEARTBEAT_S):
        try:
            os.utime(p, None)
        except OSError:
            pass


def recover(integ):
    """After a runner crash RUNNING entries have no runner: restore the integration tree, then mark/requeue them."""
    run = [e for e in load_all() if e['status'] == 'RUNNING']
    if not run:
        return
    gd = git('rev-parse', '--absolute-git-dir', cwd=integ)[1]
    if os.path.exists(os.path.join(gd, 'MERGE_HEAD')):
        git('merge', '--abort', cwd=integ)
    for e in run:
        head = git('rev-parse', 'HEAD', cwd=integ)[1]
        if git('merge-base', '--is-ancestor', e['commit'], 'HEAD', cwd=integ)[0] == 0:
            e['status'], e['reason'] = 'LANDED', 'recovered after runner crash (commit is in integration)'
            ledger('LANDED %s @ %s (recovered)' % (e['branch'], e['commit'][:7]))
        else:
            # a half-done land (merge committed, gate not finished): back to the head recorded before it started
            if e.get('orig') and head != e['orig'] and git('merge-base', '--is-ancestor', e['orig'], 'HEAD', cwd=integ)[0] == 0:
                git('reset', '--hard', e['orig'], cwd=integ)
            e['status'], e['reason'] = 'PENDING', 'requeued after runner crash'
        save(e)
        print('queue: recovered %s -> %s' % (e['branch'], e['status']))


def run_cmd(cmd, log):
    with open(log, 'w') as f:
        return subprocess.call(cmd, stdout=f, stderr=subprocess.STDOUT)


def land_one(e, integ, nobuild):
    log = os.path.join(QDIR, 'log-%s.txt' % e['id'][-6:])
    e['status'], e['orig'], e['started'] = 'RUNNING', git('rev-parse', 'HEAD', cwd=integ)[1], now()
    save(e)
    cmd = [sys.executable, os.path.join(ROOT, 'tools', 'land.py'), e['commit'], '--wt', integ, '--name', e['branch']]
    if nobuild:
        cmd.append('--no-build')
    t0 = time.time()
    rc = run_cmd(cmd, log)
    text = open(log, errors='replace').read()
    m = re.findall(r'^LAND-RESULT: (.*)$', text, re.M)
    res = m[-1] if m else ('exit %d: %s' % (rc, ' '.join(text.split())[-200:]))
    e['elapsed_s'], e['finished'] = int(time.time() - t0), now()
    if rc == 0:
        e['status'], e['reason'] = 'LANDED', res
        e['landed_head'] = git('rev-parse', 'HEAD', cwd=integ)[1]
        ledger('LANDED %s @ %s -> %s (%ds) %s' % (e['branch'], e['commit'][:7], e['landed_head'][:7], e['elapsed_s'], res.replace('OK ', '')[:160]))
    else:
        e['status'], e['reason'] = 'FAILED', res[:400]
        ledger('FAILED %s @ %s: %s  (log %s)%s' % (e['branch'], e['commit'][:7], res[:300], os.path.basename(log),
                                                    ('  note: ' + e['note']) if e.get('note') else ''))
    save(e)
    print('queue: %s %s @ %s %s' % (e['status'], e['branch'], e['commit'][:7], e['reason'][:120]), flush=True)
    return rc == 0


def ship(integ, push):
    sha = git('rev-parse', 'HEAD', cwd=integ)[1]
    c = os.environ.get('LR2_SHIP_CMD')
    cmd = c.split() + [sha] if c else [sys.executable, os.path.join(ROOT, 'tools', 'ship.py'), sha] + (['--push'] if push else [])
    log = os.path.join(QDIR, 'log-ship-%s.txt' % sha[:7])
    print('queue: ship %s%s ...' % (sha[:7], ' --push' if push else ''), flush=True)
    rc = run_cmd(cmd, log)
    tail = ' '.join(open(log, errors='replace').read().split())[-250:]
    ledger('SHIP %s %s%s' % (sha[:7], 'OK' if rc == 0 else 'FAILED: ' + tail, ' (pushed)' if rc == 0 and push else ''))
    print('queue: ship %s' % ('OK' if rc == 0 else 'FAILED (see %s)' % log), flush=True)
    return rc == 0


def cmd_run(a):
    once, push, nobuild, noship = ('--once' in a), ('--push' in a), ('--no-build' in a), ('--no-ship' in a)
    every = int(a[a.index('--ship-every') + 1]) if '--ship-every' in a else 0
    loop = float(a[a.index('--loop') + 1]) if '--loop' in a else 0
    integ = integrator()
    if not os.path.isdir(integ):
        print('queue: integrator worktree %s not found (LR2_INTEGRATOR)' % integ)
        return 2
    if not acquire():
        h = lock_holder()
        print('queue: another runner is active (pid %s since %s)' % (h and h['pid'], h and h['since']))
        return 3
    stop = threading.Event()
    threading.Thread(target=heartbeat, args=(stop,), daemon=True).start()
    since_ship = 0
    try:
        recover(integ)
        while True:
            pend = [e for e in load_all() if e['status'] == 'PENDING']
            if not pend:
                if since_ship and not noship:
                    ship(integ, push)
                    since_ship = 0
                if loop:
                    time.sleep(loop)
                    continue
                break
            e = min(pend, key=lambda x: x['seq'])
            if land_one(e, integ, nobuild):
                since_ship += 1
                if every and since_ship >= every and not noship:
                    ship(integ, push)
                    since_ship = 0
            if once:
                break
    finally:
        stop.set()
        release()
    return 0


def main():
    a = sys.argv[1:]
    f = {'submit': cmd_submit, 'status': cmd_status, 'run': cmd_run, 'retry': cmd_retry, 'cancel': cmd_cancel}.get(a[0]) if a else None
    if not f:
        print(__doc__)
        return 2
    return f(a[1:])


if __name__ == '__main__':
    sys.exit(main())
