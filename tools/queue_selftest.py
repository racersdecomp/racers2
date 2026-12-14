#!/usr/bin/env python
"""Self-test for the merge-queue tooling (auto1): land gating, runner controls, auto-retry, ship dedupe, post-ship hook.

  python tools/queue_selftest.py [--keep]

Builds a throwaway repo in a temp dir (never touches the real integrator worktree or notes): a fake tools/precheck.sh
whose verdict is driven by marker files in the merged tree (FAILCHECK, SLEEP, MOVEIT, REGEN), an `integration` branch
checked out in a separate worktree, and worker branches. Drives this tree's tools/land.py both through the mergequeue.py
of the CURRENT integration branch (the code the running queue runner has loaded; it is the one that spawns land.py)
and through this tree's mergequeue.py, then tools/shipwatch.py's auto-retry and ship planning against the resulting
queue state, ship.py's already-shipped logic and postship.py's HANDOFF edit. Exit 0 = all passed.
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
FAILS = []
N = [0]


def check(cond, what):
    N[0] += 1
    print('  %s %s' % ('ok  ' if cond else 'FAIL', what), flush=True)
    if not cond:
        FAILS.append(what)


def sh(cmd, cwd, env=None, check_rc=True):
    p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, errors='replace', env=env)
    if check_rc and p.returncode:
        raise RuntimeError('%s failed: %s' % (cmd, p.stdout + p.stderr))
    return p


def g(cwd, *a):
    return sh(['git'] + list(a), cwd).stdout.strip()


PRECHECK = r'''#!/bin/bash
if [ "$1" = "--static" ]; then echo "[PASS] a  static ok"; exit 0; fi
echo "$(git symbolic-ref -q HEAD || echo DETACHED) $(git rev-parse refs/heads/integration)" >> "$LR2_TEST_TRACE"
[ -f SLEEP ] && sleep "$(cat SLEEP)"
[ -f MOVEIT ] && git update-ref refs/heads/integration "$(git commit-tree "$2^{tree}" -p "$2" -m moved)"
[ -f REGEN ] && echo "// regenerated $RANDOM" >> src/stubs_auto.cpp
if [ -f EQUIVDIFF ]; then
  # sco30: precheck's equiv check, as tools/precheck.py prints it; only reported when land.py asked for it (--equiv)
  case " $* " in *" --equiv "*)
    echo "[PASS] e  regressions vs base x: 0 dropped from 100% (2 -> 2 at 100%, +0 new)"
    echo "[$(head -1 EQUIVDIFF)] equiv  equiv on 9 changed functions: DIFFERENT 1, EQUIVALENT 8"
    tail -n +2 EQUIVDIFF | while read -r l; do echo "       $l"; done
    echo "[TIME] equiv 1.0 s"
    exit 0;;
  esac
fi
if [ -f FAILCHECK ]; then
  echo "[FAIL] e  regressions vs base x: 1 dropped from 100% (2 -> 1 at 100%, +0 new)"
  while read -r l; do echo "       $l"; done < FAILCHECK
  exit 1
fi
echo "[PASS] e  regressions vs base x: 0 dropped from 100% (2 -> 2 at 100%, +0 new)"
'''

# stand-in for tools/equiv.py (drop-equiv of a land with expected drops): every function EQUIVALENT, or DIFFERENT when
# the tree has DROPDIFF
FAKE_EQUIV = '''import json, os, sys
a = sys.argv
out = a[a.index('--json') + 1]
v = 'DIFFERENT' if os.path.exists('DROPDIFF') else 'EQUIVALENT'
os.makedirs(os.path.dirname(out), exist_ok=True)
json.dump([{'address': x, 'verdict': v, 'description': 'return eax: orig 0x1 / ours 0x2'} for x in a if x.startswith('0x')],
          open(out, 'w'))
'''

FILES = {
    'src/a.cpp': '#include "a.h"\n// FUNCTION: LEGORACERS2 0x401000\nint A::f() { return 1; }\n',
    'src/a.h': '#include "common.h"\nstruct A { int f(); };\n',
    'src/common.h': '#define COMMON 1\n',
    'src/b.cpp': '#include "b.h"\n// FUNCTION: LEGORACERS2 0x402000\nint B::f() { return 2; }\n',
    'src/b.h': 'struct B { int f(); };\n',
    'src/stubs_auto.cpp': '// generated\n',
    'tools/precheck.sh': PRECHECK,
    'tools/equiv.py': FAKE_EQUIV,
    'x.txt': 'base\n',
    '.gitignore': 'notes/\n',
}


def write(root, files):
    for p, t in files.items():
        full = os.path.join(root, p)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, 'w', newline='\n') as f:
            f.write(t)


def branch(repo, name, files, base='integration', msg=None, delete=()):
    g(repo, 'checkout', '-q', '-B', name, base)
    write(repo, files)
    for d in delete:
        os.remove(os.path.join(repo, d))
    g(repo, 'add', '-A')
    g(repo, 'commit', '-q', '-m', msg or name)
    sha = g(repo, 'rev-parse', 'HEAD')
    g(repo, 'checkout', '-q', '--detach')
    return sha


def main():
    keep = '--keep' in sys.argv
    tmp = tempfile.mkdtemp(prefix='lr2qtest-')
    repo, integ, landq, tools_old = (os.path.join(tmp, x) for x in ('repo', 'integ', 'landq', 'oldtools'))
    os.makedirs(repo)
    env = dict(os.environ, LR2_SHARED=repo, LR2_INTEGRATOR=integ, LR2_LANDQ=landq, LR2_LAND_LOCKED='1',
               LR2_SLOTS_NOLIVE='1', LR2_SLOTS_DIR=os.path.join(tmp, 'slots'), LR2_TEST_TRACE=os.path.join(tmp, 'trace.txt'),
               LR2_NOSLOT='1', GIT_AUTHOR_NAME='t', GIT_AUTHOR_EMAIL='t@t', GIT_COMMITTER_NAME='t', GIT_COMMITTER_EMAIL='t@t')
    for k in ('LR2_LAND_NOGATE', 'LR2_SHIPWATCH_SHIP_CMD', 'LR2_SHIPWATCH_QUEUE'):
        env.pop(k, None)
    os.environ.update(env)
    print('selftest dir %s' % tmp)
    try:
        g(repo, 'init', '-q', '-b', 'main')
        g(repo, 'config', 'core.autocrlf', 'false')
        write(repo, FILES)
        g(repo, 'add', '-A')
        g(repo, 'commit', '-q', '-m', 'base')
        g(repo, 'branch', 'integration')
        g(repo, 'worktree', 'add', '-q', integ, 'integration')
        # the queue runner's mergequeue.py as it is on the live integration branch, next to THIS tree's land.py
        os.makedirs(os.path.join(tools_old, 'tools'))
        live = sh(['git', 'show', 'integration:tools/mergequeue.py'], ROOT, check_rc=False)
        oldmq = os.path.join(tools_old, 'tools', 'mergequeue.py')
        with open(oldmq, 'w', newline='\n') as f:
            f.write(live.stdout if live.returncode == 0 else open(os.path.join(HERE, 'mergequeue.py')).read())
        for f in ('land.py', 'slots.py', 'stalecheck.py', 'expected_drops.py', 'artifactcheck.py', 'equiv_class.py',
                  'lr2common.py', 'lr2paths.py'):
            shutil.copy(os.path.join(HERE, f), os.path.join(tools_old, 'tools', f))
        newmq = os.path.join(HERE, 'mergequeue.py')

        def queue(mq, *a):
            return sh([sys.executable, mq] + list(a), ROOT, env=dict(os.environ), check_rc=False)

        def entries():
            d = os.path.join(landq, 'e')
            return {json.load(open(os.path.join(d, n)))['branch']: json.load(open(os.path.join(d, n)))
                    for n in sorted(os.listdir(d)) if n.endswith('.json')}

        def state():
            return (g(integ, 'symbolic-ref', '-q', '--short', 'HEAD') if sh(['git', 'symbolic-ref', '-q', 'HEAD'], integ, check_rc=False).returncode == 0 else 'DETACHED',
                    g(integ, 'rev-parse', 'refs/heads/integration'))

        def land_via(mq, br, sha):
            queue(mq, 'submit', br)
            r = queue(mq, 'run', '--once', '--no-ship')
            return entries()[br], r

        print('land gating through the LIVE (running) runner code:')
        s_pass = branch(repo, 'w/pass', {'src/b.cpp': FILES['src/b.cpp'] + '// pass\n', 'REGEN': '1\n'})
        before = state()[1]
        e, r = land_via(oldmq, 'w/pass', s_pass)
        st = state()
        check(e['status'] == 'LANDED', 'pass: LANDED (%s)' % e.get('reason', '')[:60])
        check(st[0] == 'integration', 'pass: HEAD re-attached to integration')
        check(st[1] == e.get('landed_head'), 'pass: landed_head == refs/heads/integration')
        check(sh(['git', 'merge-base', '--is-ancestor', s_pass, 'integration'], integ, check_rc=False).returncode == 0, 'pass: branch contained')
        check(g(integ, 'status', '--porcelain', '--untracked-files=no') == '', 'pass: regenerated stubs committed, tree clean')
        trace = open(env['LR2_TEST_TRACE']).read().splitlines()
        check(trace and trace[-1] == 'DETACHED %s' % before, 'pass: checks ran on a detached candidate, integration untouched meanwhile')
        check(not os.path.exists(os.path.join(repo, '.git', 'worktrees', 'integ', 'LR2_LAND_CANDIDATE')), 'pass: marker removed')

        s_conf = branch(repo, 'w/conflict', {'x.txt': 'theirs\n'}, base='main')
        # integration changes x.txt differently -> conflict
        s_x = branch(repo, 'w/xside', {'x.txt': 'ours\n'})
        land_via(oldmq, 'w/xside', s_x)
        head0 = state()[1]
        e, r = land_via(oldmq, 'w/conflict', s_conf)
        check(e['status'] == 'FAILED' and e['reason'].startswith('CONFLICT'), 'conflict: FAILED CONFLICT')
        check(state() == ('integration', head0), 'conflict: attached, integration unchanged')

        s_fail = branch(repo, 'w/failb', {'src/b.cpp': FILES['src/b.cpp'] + '// edit\n', 'FAILCHECK': '0x402000 B::f: 100% -> 90.00%\n'})
        e, r = land_via(oldmq, 'w/failb', s_fail)
        check(e['status'] == 'FAILED' and 'REGRESSION' in e['reason'], 'check fail: FAILED REGRESSION')
        check(state() == ('integration', head0), 'check fail: attached, integration unchanged')
        logt = open(os.path.join(landq, 'log-%s.txt' % e['id'][-6:])).read()
        check('LAND-DETAIL: {"kind": "REGRESSION"' in logt and '0x402000 B::f' in logt, 'check fail: LAND-DETAIL line with the full list')

        s_mv = branch(repo, 'w/mover', {'MOVEIT': '1\n', 'src/a.cpp': FILES['src/a.cpp'] + '// m\n'})
        e, r = land_via(oldmq, 'w/mover', s_mv)
        st = state()
        check(e['status'] == 'FAILED' and 'MOVED' in e['reason'], 'moved: FAILED MOVED (%s)' % e['reason'][:50])
        check(st[0] == 'integration' and st[1] != head0 and g(integ, 'log', '-1', '--format=%s', st[1]) == 'moved',
              'moved: the concurrent commit is kept, worktree on it')
        head1 = st[1]

        # killed mid-land: land.py dies while the checks run; the next land heals the worktree
        s_slow = branch(repo, 'w/slow', {'SLEEP': '4\n', 'src/a.cpp': FILES['src/a.cpp'] + '// slow\n'})
        open(env['LR2_TEST_TRACE'], 'w').close()
        p = subprocess.Popen([sys.executable, os.path.join(HERE, 'land.py'), s_slow, '--wt', integ], cwd=ROOT,
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        t0 = time.time()
        while time.time() - t0 < 30 and not open(env['LR2_TEST_TRACE']).read().strip():
            time.sleep(0.3)
        time.sleep(0.5)
        p.kill()
        p.wait()
        gd = g(integ, 'rev-parse', '--absolute-git-dir')
        check(state()[0] == 'DETACHED' and os.path.exists(os.path.join(gd, 'LR2_LAND_CANDIDATE')),
              'killed: left detached with a marker (simulated exit 143)')
        check(state()[1] == head1, 'killed: integration never saw the unverified merge')
        time.sleep(6)   # the orphaned check (like a real killed build) finishes and dirties the tree; heal() must cope
        s_p2 = branch(repo, 'w/pass2', {'src/b.h': FILES['src/b.h'] + '// p2\n'})
        e, r = land_via(oldmq, 'w/pass2', s_p2)
        st = state()
        check(e['status'] == 'LANDED' and st[0] == 'integration' and st[1] == e['landed_head'], 'killed: next land heals and lands')
        check(sh(['git', 'merge-base', '--is-ancestor', s_slow, 'integration'], integ, check_rc=False).returncode != 0,
              'killed: the killed candidate is not in integration')
        # NOGATE kill switch -> in-place land still works
        open(os.path.join(landq, 'NOGATE'), 'w').close()
        s_ng = branch(repo, 'w/nogate', {'src/b.cpp': FILES['src/b.cpp'] + '// ng\n'})
        open(env['LR2_TEST_TRACE'], 'w').close()
        e, r = land_via(oldmq, 'w/nogate', s_ng)
        check(e['status'] == 'LANDED' and open(env['LR2_TEST_TRACE']).read().startswith('refs/heads/integration'),
              'NOGATE: lands in place (old behaviour)')
        os.remove(os.path.join(landq, 'NOGATE'))

        print('submit during a candidate window (this tree\'s mergequeue.py):')
        with open(os.path.join(gd, 'LR2_LAND_CANDIDATE'), 'w') as f:
            json.dump({'target': 'integration', 'orig': state()[1]}, f)
        s_win = branch(repo, 'w/win', {'src/b.h': FILES['src/b.h'] + '// win\n'})
        g(integ, 'checkout', '-q', '--detach')
        g(integ, 'merge', '-q', '--no-edit', s_win)    # the candidate contains w/win, integration does not
        r = queue(newmq, 'submit', 'w/win')
        check('submitted' in r.stdout, 'submit checks refs/heads/integration, not the candidate HEAD')
        r = queue(newmq, 'run', '--once', '--no-ship')   # recover() must discard the candidate, then land w/win
        st = state()
        check(entries()['w/win']['status'] == 'LANDED' and st[0] == 'integration', 'new runner: recover() restores the branch, lands')

        print('runner controls (this tree\'s mergequeue.py):')
        sa = branch(repo, 'w/qa', {'src/b.cpp': FILES['src/b.cpp'] + '// qa\n'})
        sb = branch(repo, 'w/qb', {'src/b.cpp': FILES['src/b.cpp'] + '// qb\n'})
        sc = branch(repo, 'w/guard9', {'tools/new.py': 'x = 1\n'})
        for b in ('w/qa', 'w/qb', 'w/guard9'):
            queue(newmq, 'submit', b)
        r = queue(newmq, 'front', 'w/qb')
        es = entries()
        check(es['w/qb']['seq'] < min(es['w/qa']['seq'], es['w/guard9']['seq']), 'front: lowest seq (also what the live runner picks)')
        with open(os.path.join(landq, 'config.json'), 'w') as f:
            json.dump({'priority': ['w/guard*', 'tools-only']}, f)
        queue(newmq, 'run', '--once', '--no-ship')
        es = entries()
        check(es['w/guard9']['status'] == 'LANDED' and es['w/qb']['status'] == 'PENDING', 'config priority: w/guard* goes before a fronted entry')
        open(os.path.join(landq, 'STOP'), 'w').close()
        r = queue(newmq, 'run', '--loop', '1', '--no-ship')
        es = entries()
        check(es['w/qb']['status'] == 'PENDING' and not os.path.exists(os.path.join(landq, 'STOP')) and r.returncode == 0,
              'STOP: runner exits before the next entry, removes the file')
        os.remove(os.path.join(landq, 'config.json'))
        queue(newmq, 'cancel', 'w/qa')
        queue(newmq, 'cancel', 'w/qb')

        print('auto-retry (tools/shipwatch.py):')
        sys.path.insert(0, HERE)
        import importlib
        import shipwatch
        importlib.reload(shipwatch)
        # failures: function in an untouched unit (retry), in the touched unit (no), via header closure (no)
        s_r1 = branch(repo, 'w/r1', {'src/b.cpp': FILES['src/b.cpp'] + '// r1\n', 'FAILCHECK': '0x401000 A::f: 100% -> not compared (removed / stub)\n'})
        s_r2 = branch(repo, 'w/r2', {'src/a.cpp': FILES['src/a.cpp'] + '// r2\n', 'FAILCHECK': '0x401000 A::f: 100% -> 95.00%\n'})
        s_r3 = branch(repo, 'w/r3', {'src/common.h': '#define COMMON 2\n', 'FAILCHECK': '0x401000 A::f: 100% -> 95.00%\n'})
        s_r4 = branch(repo, 'w/r4', {'src/b.h': FILES['src/b.h'] + '// r4\n',
                                     'FAILCHECK': 'fold group survivor changed: run tools/icffold.py --members --apply\nvtable 0x401000 A::`vftable\': 100% -> 95.45%\n'})
        s_r5 = branch(repo, 'w/r5', {'CMakeLists.txt': 'x\n', 'FAILCHECK': '0x401000 A::f: 100% -> 95.00%\n'})
        for b in ('w/r1', 'w/r2', 'w/r3', 'w/r4', 'w/r5'):
            land_via(oldmq, b, None)
        es = entries()
        check(all(es[b]['status'] == 'FAILED' for b in ('w/r1', 'w/r2', 'w/r3', 'w/r4', 'w/r5')), 'five failing branches FAILED')
        stt = {}
        time.sleep(1.1)
        os.environ['LR2_SHIPWATCH_QUEUE'] = oldmq
        n0 = shipwatch.retry_pass(list(entries().values()), stt)
        es = entries()
        check(n0 == 1 and es['w/mover']['status'] == 'PENDING', 'retried: MOVED (lands happened since)')
        check(all(es[b]['status'] == 'FAILED' for b in ('w/r1', 'w/r4')), 'no retry before a new land (same base)')
        queue(oldmq, 'cancel', 'w/mover')
        s_l = branch(repo, 'w/land1', {'y.txt': 'l1\n'})
        land_via(oldmq, 'w/land1', s_l)
        n1 = shipwatch.retry_pass(list(entries().values()), stt)
        es = entries()
        check(es['w/r1']['status'] == 'PENDING', 'retried: failure in an untouched unit (removed / stub class)')
        check(es['w/r4']['status'] == 'PENDING', 'retried: fold-survivor hint + vtable in an untouched unit')
        check(es['w/r2']['status'] == 'FAILED', 'not retried: function in the unit the branch touched')
        check(es['w/r3']['status'] == 'FAILED', 'not retried: unit includes a header the branch touched')
        check(es['w/r5']['status'] == 'FAILED', 'not retried: branch touches build configuration')
        check(es['w/conflict']['status'] == 'FAILED', 'not retried: conflict')
        led = open(os.path.join(landq, 'ledger.md')).read()
        check(led.count('AUTORETRY') == 3 and n1 == 2, 'each retry logged to the ledger (%d)' % n1)
        queue(oldmq, 'run', '--once', '--no-ship')
        queue(oldmq, 'run', '--once', '--no-ship')     # r1, r4 fail again at the same head
        check(entries()['w/r1']['status'] == 'FAILED', 'retried entry failed again')
        n2 = shipwatch.retry_pass(list(entries().values()), stt)
        check(n2 == 0, 'at most one retry per branch@commit per head')
        s_l2 = branch(repo, 'w/land2', {'x.txt': 'land2\n'})
        land_via(oldmq, 'w/land2', s_l2)
        n3 = shipwatch.retry_pass(list(entries().values()), stt)
        check(n3 == 0, 'same failure not retried again after a land that does not touch its units')
        s_l3 = branch(repo, 'w/land3', {'src/a.cpp': FILES['src/a.cpp'] + '// fix\n'})
        land_via(oldmq, 'w/land3', s_l3)
        n4 = shipwatch.retry_pass(list(entries().values()), stt)
        check(n4 == 2 and entries()['w/r1']['status'] == 'PENDING', 'retried again after a land touching the named unit')
        queue(oldmq, 'cancel', 'w/r1')
        queue(oldmq, 'cancel', 'w/r4')

        print('ship planning (tools/shipwatch.py) and ship.py already-shipped logic:')
        ships = os.path.join(repo, 'notes', 'progress', 'ships.json')
        os.makedirs(os.path.dirname(ships), exist_ok=True)
        json.dump([], open(ships, 'w'))
        es = list(entries().values())
        sha, why = shipwatch.ship_plan(es, [], True, 3, 45, {})
        tip = g(integ, 'rev-parse', 'integration')
        check(sha == tip, 'ships the newest landed head (%s)' % why[:70])
        fake = os.path.join(tmp, 'fakeship.py')
        with open(fake, 'w') as f:
            f.write('import json,sys,time\np=%r\nl=json.load(open(p))\nl.append({"time":time.strftime("%%Y-%%m-%%dT%%H:%%M:%%S"),'
                    '"commit":sys.argv[1][:7],"ok":True,"pushed":"--push" in sys.argv})\njson.dump(l,open(p,"w"))\nprint("ship OK")\n' % ships)
        os.environ['LR2_SHIPWATCH_SHIP_CMD'] = '%s %s' % (sys.executable.replace('\\', '/'), fake.replace('\\', '/'))
        last = {}
        s = dict(shipwatch.settings(['--push', '--every', '2']))
        shipwatch.cycle(s, {}, last)
        l1 = json.load(open(ships))
        check(len(l1) == 1 and l1[0]['commit'] == tip[:7], 'cycle ships once')
        shipwatch.cycle(s, {}, last)
        check(len(json.load(open(ships))) == 1, 'no double ship of the same commit')
        s_l4 = branch(repo, 'w/land4', {'x.txt': 'land4\n'})
        land_via(oldmq, 'w/land4', s_l4)
        shipwatch.cycle(s, {}, last)
        check(len(json.load(open(ships))) == 1, 'one new land < every=2: no ship yet')
        s_l5 = branch(repo, 'w/land5', {'x.txt': 'land5\n'})
        land_via(oldmq, 'w/land5', s_l5)
        shipwatch.cycle(s, {}, last)
        l2 = json.load(open(ships))
        check(len(l2) == 2 and l2[-1]['commit'] == g(integ, 'rev-parse', '--short=7', 'integration'), 'second land: ships the new head')
        s_l6 = branch(repo, 'w/land6', {'x.txt': 'land6\n'})
        land_via(oldmq, 'w/land6', s_l6)
        sha, why = shipwatch.ship_plan(list(entries().values()), json.load(open(ships)), True, 3, 0.0, {})
        check(sha is not None, 'one unshipped land older than T minutes: ships (%s)' % why[:60])
        os.environ.pop('LR2_SHIPWATCH_SHIP_CMD', None)

        import ship
        importlib.reload(ship)
        h = g(integ, 'rev-parse', 'integration')
        h1 = g(integ, 'rev-parse', 'integration~1')
        led = [{'commit': h[:7], 'ok': True, 'pushed': True, 'time': 't'}]
        check(ship.already_done(h, led, True)[0] == 0, 'ship.py: verified + pushed sha is skipped')
        check(ship.already_done(h1, led, True)[0] == 0, 'ship.py: ancestor of the last pushed ship is skipped')
        led2 = [{'commit': h1[:7], 'ok': True, 'pushed': True, 'time': 't'}, {'commit': h[:7], 'ok': True, 'pushed': False, 'time': 't'}]
        check(ship.already_done(h, led2, True) == 'push', 'ship.py: verified, not pushed + --push -> push only')
        led_t = ('# h\n0x401000\tA::f\t100\t90%\tw/x@abc1234 2026-11-22\tG10\tev\n'
                 '0x402000\tB::g\t100\t90%\tw/y@abc1235 2026-11-20\tG10\tev\n')
        bad, okd = ship.split_accepted(['0x401000 A::f: 100% -> 90%', '0x402000 B::g: 100% -> 80%', '0x403000 C: 100% -> missing'],
                                       led_t, '2026-11-22T16:00:00+0000')
        check([x[0][:8] for x in okd] == ['0x401000'] and len(bad) == 2, 'ship.py: ledgered drop since prev ship accepted, old/unlisted fail')
        check(ship.already_done(h, led2, False)[0] == 0, 'ship.py: verified, not pushed, no --push -> skipped')
        check(ship.already_done(h, [{'commit': h1[:7], 'ok': True, 'pushed': True, 'time': 't'}], True) is None, 'ship.py: new sha ships')

        print('post-ship hook HANDOFF edit (tools/postship.py):')
        import postship
        hf = os.path.join(tmp, 'HANDOFF.md')
        with open(hf, 'w', newline='') as f:
            f.write('# H\r\n## Verified state (keep this section current)\r\n- origin/main = abc1234 (1 game fns) [older:] def5678 (0)\r\n## Next\r\n')
        postship.HANDOFF = hf
        msg = postship.update_handoff('0123456789', {'exact': 3043, 'exact_pct': 55.3, 'equiv': 818, 'runtime_pct': 53.7,
                                                     'equiv_file': 'equiv_full5.json'}, '2026-11-15 23:00')
        t = open(hf, newline='').read()
        check(t.count('\r\n') == 4 and '- origin/main = 0123456 (3043 game fns at 100% = 55.3%; 818 tested equivalent (equiv_full5.json); '
              'runtime 53.7%' in t and '[older:] abc1234 (1 game fns) [older:] def5678 (0)' in t, 'HANDOFF verified line rewritten (CRLF kept)')
        postship.update_handoff('0123456789', {'exact': 3044, 'exact_pct': 55.3, 'equiv': 818, 'runtime_pct': 53.7,
                                                'equiv_file': 'equiv_full5.json'}, '2026-11-15 23:05')
        t = open(hf, newline='').read()
        check(t.count('0123456') == 1 and '3044' in t, 're-run for the same sha replaces, does not stack')

        print('expected drops (submit --expect-drops FILE, land.py check e split, tools/repair_ledger.tsv):')
        xf = 'tools/expected_drops/t.tsv'
        rowb = '0x402000\t100\tG10 symbol count\tPS2 header declares it\n'
        s_x2 = branch(repo, 'w/xd2', {'src/b.cpp': FILES['src/b.cpp'] + '// xd2\n', xf: rowb,
                                      'FAILCHECK': '0x402000 B::f: 100% -> 90.00%\n0x401000 A::f: 100% -> 80.00%\n'})
        r = queue(newmq, 'submit', 'w/xd2', '--expect-drops', xf)
        check('1 expected drop' in r.stdout and entries()['w/xd2'].get('expect_drops') == xf, 'submit records the file (%s)' % r.stdout.strip()[:60])
        queue(newmq, 'run', '--once', '--no-ship')
        e = entries()['w/xd2']
        check(e['status'] == 'FAILED' and '0x401000' in e['reason'] and '0x402000' not in e['reason'],
              'unlisted drop still FAILS; the listed one is not in the reason (%s)' % e['reason'][:70])
        s_x0 = branch(repo, 'w/xd0', {'src/b.cpp': FILES['src/b.cpp'] + '// xd0\n'})
        r = queue(newmq, 'submit', 'w/xd0', '--expect-drops', xf)
        check(r.returncode == 2 and 'not committed' in r.stdout and 'w/xd0' not in entries(), 'submit refuses a file not committed on the branch')
        s_x1 = branch(repo, 'w/xd1', {'src/b.cpp': FILES['src/b.cpp'] + '// xd1\n', xf: rowb,
                                      'FAILCHECK': '0x402000 B::f: 100% -> 90.00%\nfold group survivor changed: run tools/icffold.py\n'})
        queue(newmq, 'submit', 'w/xd1', '--expect-drops', xf)
        queue(newmq, 'run', '--once', '--no-ship')
        e = entries()['w/xd1']
        led_p = os.path.join(integ, 'tools', 'repair_ledger.tsv')
        led_t = open(led_p).read() if os.path.exists(led_p) else ''
        check(e['status'] == 'LANDED' and 'expected drops 1' in e['reason'], 'all drops listed: LANDED, count in the landing line (%s)' % e['reason'][:60])
        check('0x402000\tB::f\t100\t90.00%\tw/xd1@' in led_t and 'G10 symbol count' in led_t, 'accepted drop appended to tools/repair_ledger.tsv')
        check(g(integ, 'status', '--porcelain', '--untracked-files=no') == '' and
              'tools/repair_ledger.tsv' in g(integ, 'show', '--name-only', '--format=', 'integration'), 'ledger committed with the land')
        check('expected drops 1' in open(os.path.join(landq, 'ledger.md')).read(), 'queue ledger line carries the count')
        # a runner started before mergequeue.py knew the flag: land.py reads expect_drops from the RUNNING entry
        s_x3 = branch(repo, 'w/xd3', {'src/a.cpp': FILES['src/a.cpp'] + '// xd3\n', xf: '0x401000  100  inline budget  original listing\n',
                                      'FAILCHECK': '0x401000 A::f: 100% -> 70.00%\n'})
        queue(newmq, 'submit', 'w/xd3', '--expect-drops', xf)
        queue(oldmq, 'run', '--once', '--no-ship')
        e = entries()['w/xd3']
        led_t = open(led_p).read()
        check(e['status'] == 'LANDED' and led_t.count('\n') == 3 and 'inline budget' in led_t,
              'old runner code: land.py finds the file through the queue entry (%s)' % e['reason'][:50])

        print('sco30: equiv DIFFERENT fails the land (changed functions and expected drops):')
        head = state()[1]
        for br, st_, detail_, want in (
                ('w/eq1', 'FAIL', '0x403000 C::g: return eax: orig 0x1 / ours 0x2\n', 'FAILED'),
                ('w/eq2', 'PASS', '0x403000 C::g: x   [hand-judged ARTEFACT class "y", tools/equiv_known.txt]\n', 'LANDED'),
                ('w/eq3', 'WARN', '0x403000 C::g: OUT-PARAM OVERRUN: z\n', 'LANDED')):
            branch(repo, br, {'src/%s.cpp' % br[2:]: '// eq\n', 'EQUIVDIFF': '%s\n%s' % (st_, detail_)},
                   delete=('FAILCHECK',) if os.path.exists(os.path.join(integ, 'FAILCHECK')) else ())
            queue(newmq, 'submit', br)
            queue(newmq, 'run', '--once', '--no-ship')
            e = entries()[br]
            check(e['status'] == want and (want == 'LANDED' or ('equiv DIFFERENT' in e['reason'] and '0x403000' in e['reason'])),
                  '%s: precheck equiv %s -> %s (%s)' % (br, st_, want, e['reason'][:60]))
            if st_ != 'FAIL':
                g(integ, 'rm', '-q', 'EQUIVDIFF')
                g(integ, 'commit', '-q', '-m', 'drop marker')
            else:
                check(state() == ('integration', head), 'equiv DIFFERENT: integration untouched')
        s_dd = branch(repo, 'w/eqdrop', {'src/eqdrop.cpp': '// d\n', 'DROPDIFF': '1\n',
                                         'tools/expected_drops/eqdrop.tsv': '0x407000\t100\tG10 tie\twhy\n',
                                         'FAILCHECK': '0x407000 H::h: 100% -> 90.00%\n'})
        queue(newmq, 'submit', 'w/eqdrop')
        queue(newmq, 'run', '--once', '--no-ship')
        e = entries()['w/eqdrop']
        check(e['status'] == 'FAILED' and 'equiv DIFFERENT on expected drop' in e['reason'],
              'DIFFERENT on an expected drop fails (%s)' % e['reason'][:60])

        print('shp2: drop files found without --expect-drops, carried entries, carried --after:')
        # g10r3: listed 100 -> 100* and data-label rows, submitted WITHOUT the flag -> must land
        s_a1 = branch(repo, 'w/xa1', {'src/xa1.cpp': '// xa1\n', 'tools/expected_drops/xa1.tsv':
                                      '0x404000\t100\tG10 tie\tPS2 statics\n0x405000\t100\tdata label (D8)\tno code change\n',
                                      'FAILCHECK': '0x404000 D::f: 100% -> effective match only (100%*, no longer exact)\n'
                                                   '0x405000 E::g: 100% -> 98.84%\n'})
        r = queue(newmq, 'submit', 'w/xa1')
        check('2 drop row(s) in tools/expected_drops/xa1.tsv' in r.stdout, 'submit names the auto-found file (%s)' % r.stdout.strip()[:80])
        queue(newmq, 'run', '--once', '--no-ship')
        e = entries()['w/xa1']
        check(e['status'] == 'LANDED' and 'expected drops 2' in e['reason'], 'no flag: listed 100* + data-label drops LAND (%s)' % e['reason'][:70])
        # carried: xb1 fails (unlisted drop); xb2 carries xb1, lists both files, --after xb1 does not hold it
        s_b1 = branch(repo, 'w/xb1', {'src/xb1.cpp': '// xb1\n', 'FAILCHECK': '0x406000 F::f: 100% -> 90.00%\n'})
        queue(newmq, 'submit', 'w/xb1')
        queue(newmq, 'run', '--once', '--no-ship')
        check(entries()['w/xb1']['status'] == 'FAILED', 'xb1 FAILED (setup)')
        s_b2 = branch(repo, 'w/xb2', {'tools/expected_drops/xb2.tsv': '0x406000\t100\tG10 tie\tcarried xb1 row\n'}, base='w/xb1')
        r = queue(newmq, 'submit', 'w/xb2', '--after', 'w/xb1')
        check('carries w/xb1' in r.stdout and 'FAILED' in r.stdout, 'submit warns: carries a FAILED entry (%s)' % r.stdout.strip()[:80])
        check('is carried by this branch' in r.stdout, 'submit notes the carried --after')
        st = queue(newmq, 'status').stdout
        check('held --after' not in st, 'status: the carried --after does not hold the entry')
        queue(newmq, 'run', '--once', '--no-ship')
        e = entries()['w/xb2']
        check(e['status'] == 'LANDED', 'carrying entry lands past its FAILED dependency (%s)' % e['reason'][:70])
        branch(repo, 'w/xb3', {'src/xb3.cpp': '// xb3\n'}, base='w/xb2')
        r = queue(newmq, 'submit', 'w/xb3')
        check('carries w/xb1' not in r.stdout, 'no warning for a FAILED entry already landed through another branch')
        queue(newmq, 'cancel', 'w/xb3')
        # PENDING carried entry: warning, and --cancel-carried cancels it
        s_c1 = branch(repo, 'w/xc1', {'src/xc1.cpp': '// xc1\n'})
        queue(newmq, 'submit', 'w/xc1')
        s_c2 = branch(repo, 'w/xc2', {'src/xc2.cpp': '// xc2\n'}, base='w/xc1')
        r = queue(newmq, 'submit', 'w/xc2')
        check('is PENDING and its commit is in this branch' in r.stdout and entries()['w/xc1']['status'] == 'PENDING',
              'submit warns about a PENDING carried entry, leaves it')
        s_c3 = branch(repo, 'w/xc2', {'src/xc2b.cpp': '// xc2b\n'}, base='w/xc2')
        r = queue(newmq, 'submit', 'w/xc2', '--cancel-carried')
        check(entries()['w/xc1']['status'] == 'CANCELLED' and 'carried by w/xc2' in entries()['w/xc1']['reason'],
              '--cancel-carried cancels the carried PENDING entry (%s)' % r.stdout.strip()[:80])

        print('class facts (cls1): harvest on land, never blocks, submit warning:')
        for x in entries().values():   # entries left PENDING by the cases above would run first
            if x['status'] == 'PENDING':
                queue(newmq, 'cancel', x['branch'])
        notes = os.path.join(tmp, 'notes')
        os.environ['LR2_NOTES'] = notes
        # stand-in for notes/scripts/classfacts.py (the real one has its own selftest): files the tag's CLASS lines
        fake = '''import os, sys
a = sys.argv
root, tag = a[a.index('--root') + 1], a[a.index('--tag') + 1]
if os.path.exists(os.path.join(root, 'BOOM')):
    sys.exit(1)
lines = [l for l in open(os.path.join(root, 'workers', tag + '.md')) if l.startswith('CLASS ')]
if '--neg-only' in a:
    lines = [l for l in lines if 'NEG' in l]
if lines:
    os.makedirs(os.path.join(root, 'classes'), exist_ok=True)
    open(os.path.join(root, 'classes', tag + '.md'), 'w').write(''.join(lines) + a[a.index('--source') + 1])
    print('changed: classes/%s.md' % tag)
print('classfacts: %d facts -> %d pages' % (len(lines), bool(lines)))
'''
        block = '## CLASS facts\nCLASS A: f returns 1\nCLASS A: NEG g is flat\n'
        write(notes, {'scripts/classfacts.py': fake, 'workers/cf1.md': block, 'workers/cf2.md': block, 'workers/cf3.md': block,
                      'workers/cf4.md': 'no block\n', 'other.md': 'someone else\n', '.gitignore': ''})
        g(notes, 'init', '-q', '-b', 'main')
        g(notes, 'add', 'scripts', 'workers', '.gitignore')
        g(notes, 'commit', '-q', '-m', 'notes')

        def qledger():
            return open(os.path.join(landq, 'ledger.md')).read()

        # each case adds its own file: src/a.cpp / b.cpp already differ on integration after the cases above
        branch(repo, 'w/cf1', {'src/cf1.cpp': '// cf1\n'}, delete=('FAILCHECK',))   # left there by the xd cases
        r = queue(newmq, 'submit', 'w/cf1')
        check('CLASS facts' not in r.stdout, 'no warning when the notes carry the block')
        queue(newmq, 'run', '--once', '--no-ship')
        page = os.path.join(notes, 'classes', 'cf1.md')
        check(entries()['w/cf1']['status'] == 'LANDED' and os.path.exists(page) and 'returns 1' in open(page).read(),
              'harvest on land: page written')
        check(g(notes, 'show', '--name-only', '--format=%s', 'HEAD').split() [:1] == ['classfacts:'] and
              g(notes, 'show', '--name-only', '--format=', 'HEAD') == 'classes/cf1.md', 'only the harvested file committed')
        check('other.md' in g(notes, 'status', '--porcelain'), 'other uncommitted notes files left alone')
        check('classfacts: cf1 q' in qledger() and '2 facts -> 1 pages (push refused; commit left local)' in qledger(),
              'no remote: push refusal logged, commit kept')

        branch(repo, 'w/cf2', {'src/cf2.cpp': '// cf2\n','FAILCHECK': '0x402000 B::f: 100% -> 1%\n'})
        queue(newmq, 'submit', 'w/cf2')
        queue(newmq, 'run', '--once', '--no-ship')
        t = open(os.path.join(notes, 'classes', 'cf2.md')).read()
        check(entries()['w/cf2']['status'] == 'FAILED' and 'NEG' in t and 'returns 1' not in t, 'failed entry: NEG lines only')

        write(notes, {'BOOM': '1'})
        branch(repo, 'w/cf3', {'src/cf3.cpp': '// cf3\n'})
        queue(newmq, 'submit', 'w/cf3')
        r = queue(newmq, 'run', '--once', '--no-ship')
        check(entries()['w/cf3']['status'] == 'LANDED' and r.returncode == 0 and 'cf3 q' in qledger() and
              'harvest FAILED' in qledger(), 'harvest failure does not block the land')
        os.remove(os.path.join(notes, 'BOOM'))

        branch(repo, 'w/cf4', {'src/cf4.cpp': '// cf4\n'})
        r = queue(newmq, 'submit', 'w/cf4')
        check('WARNING w/cf4 changes src/' in r.stdout and entries()['w/cf4']['status'] == 'PENDING',
              'submit warns (not refuses) without a CLASS facts block')
        queue(newmq, 'cancel', 'w/cf4')
        branch(repo, 'w/cf5', {'x.txt': 'tools only\n'})
        r = queue(newmq, 'submit', 'w/cf5')
        check('CLASS facts' not in r.stdout, 'no warning when src/ is untouched')
        queue(newmq, 'cancel', 'w/cf5')
        os.environ.pop('LR2_NOTES')

        print('build artifacts in branch history (tools/artifactcheck.py): submit and land refuse')

        def commit_on(name, files=None, delete=()):
            g(repo, 'checkout', '-q', name)
            write(repo, files or {})
            for d in delete:
                os.remove(os.path.join(repo, d))
            g(repo, 'add', '-A')
            g(repo, 'commit', '-q', '-m', name + ' more')
            sha = g(repo, 'rev-parse', 'HEAD')
            g(repo, 'checkout', '-q', '--detach')
            return sha

        def refused(br, *words):
            r = queue(newmq, 'submit', br)
            check(r.returncode == 2 and 'REFUSED' in r.stdout and 'rewrite the branch' in r.stdout
                  and all(w in r.stdout for w in words) and br not in entries(), '%s refused (%s)' % (br, r.stdout.strip()[-80:] if r.returncode != 2 else words[-1]))

        s_a1 = branch(repo, 'w/art1', {'src/art1.cpp': '// a\n', 'out/junk.OBJ': 'x\n'})
        commit_on('w/art1', delete=('out/junk.OBJ',))
        refused('w/art1', s_a1[:10], 'out/junk.OBJ')
        s_a2 = branch(repo, 'w/art2', {'build/log.txt': 'x\n', 'ghidra_proj3/db.gbf': 'x\n'})
        refused('w/art2', s_a2[:10], 'build/log.txt', 'ghidra_proj3/db.gbf')
        s_a3 = branch(repo, 'w/art3', {'docs/blob.txt': 'x' * (1024 * 1024 + 1)})
        commit_on('w/art3', delete=('docs/blob.txt',))
        refused('w/art3', s_a3[:10], 'docs/blob.txt', 'MB')
        # evil merge: the artifact exists only in a merge commit
        branch(repo, 'w/side', {'src/side.cpp': '// side\n'})
        branch(repo, 'w/art4', {'src/art4.cpp': '// a\n'})
        g(repo, 'checkout', '-q', 'w/art4')
        g(repo, 'merge', '-q', '--no-ff', '--no-commit', 'w/side')
        write(repo, {'lib/x.lib': 'x\n'})
        g(repo, 'add', '-A')
        g(repo, 'commit', '-q', '-m', 'evil merge')
        s_a4 = g(repo, 'rev-parse', 'HEAD')
        g(repo, 'checkout', '-q', '--detach')
        commit_on('w/art4', delete=('lib/x.lib',))
        refused('w/art4', s_a4[:10], 'lib/x.lib')

        # a bad commit that reaches the queue anyway (submitted by an older mergequeue.py): land.py refuses it
        branch(repo, 'w/art5', {'src/art5.cpp': '// a\n'})
        queue(newmq, 'submit', 'w/art5')
        s_a5 = commit_on('w/art5', {'bin/y.dll': 'x\n'})
        ent = entries()['w/art5']
        ent['commit'] = s_a5
        json.dump(ent, open(os.path.join(landq, 'e', ent['id'] + '.json'), 'w'))
        head = state()[1]
        queue(newmq, 'run', '--once', '--no-ship')
        e = entries()['w/art5']
        check(e['status'] == 'FAILED' and e['reason'].startswith('ARTIFACT') and s_a5[:7] in e['reason'] and 'bin/y.dll' in e['reason'],
              'land refuses (%s)' % e['reason'][:80])
        check(state() == ('integration', head), 'land refusal: integration untouched')

        # an artifact already on integration, brought in by merging integration, is not the branch's fault
        branch(repo, 'w/clean', {'src/clean.cpp': '// c\n'})
        g(integ, 'checkout', '-q', 'integration')
        write(integ, {'third_party/prebuilt/p.obj': 'x\n'})
        g(integ, 'add', 'third_party')
        g(integ, 'commit', '-q', '-m', 'vendored object already published')
        g(repo, 'checkout', '-q', 'w/clean')
        g(repo, 'merge', '-q', '--no-edit', 'integration')
        g(repo, 'checkout', '-q', '--detach')
        r = queue(newmq, 'submit', 'w/clean')
        check('submitted' in r.stdout, 'merge of integration with a published .obj is accepted (%s)' % r.stdout.strip()[:80])
        queue(newmq, 'run', '--once', '--no-ship')
        check(entries()['w/clean']['status'] == 'LANDED', 'and lands (%s)' % entries()['w/clean']['reason'][:60])
    finally:
        if not keep:
            shutil.rmtree(tmp, ignore_errors=True)
            sh(['git', 'worktree', 'prune'], ROOT, check_rc=False)
    print('%d checks, %d failed%s' % (N[0], len(FAILS), (': ' + '; '.join(FAILS)) if FAILS else ''))
    return 1 if FAILS else 0


if __name__ == '__main__':
    sys.exit(main())
