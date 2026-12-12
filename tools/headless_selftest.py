#!/usr/bin/env python
"""Selftest of dependency-aware launches (headless.py launch --after, mergequeue.py --after, waitany.py).

  python tools/headless_selftest.py [path/to/waitany.py]
Everything runs in a temporary state and queue directory; opencode launches go to a fake ocrun.sh. No model starts."""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time

TMP = tempfile.mkdtemp(prefix='lr2-hdself-')
STATE = os.path.join(TMP, 'headless').replace('\\', '/')
QDIR = os.path.join(TMP, 'landq').replace('\\', '/')
FAKE = os.path.join(TMP, 'fake_ocrun.sh').replace('\\', '/')
os.makedirs(STATE)
os.makedirs(os.path.join(QDIR, 'e'))
with open(FAKE, 'w', newline='\n') as f:
    f.write('''#!/bin/bash
S="$LR2_HEADLESS_STATE"
printf '{"tag": "%s", "model": "fake", "oc": true, "pid": null, "runs": []}' "$1" > "$S/$1.json"
echo "00-00 00:00 start $1 $2" >> "$S/ocrun.log"
sleep 8
echo "00-00 00:00 exit $1 rc=0" >> "$S/ocrun.log"
''')
os.environ.update(LR2_HEADLESS_STATE=STATE, LR2_LANDQ=QDIR, LR2_OCRUN=FAKE, LR2_GATE_POLL='0.5', LR2_WAIT_POLL='0.5')

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import headless as h          # noqa: E402  (the environment above must be set first)
import mergequeue as mq       # noqa: E402

fails = []
_n = [1000000000000000]


def check(name, ok, detail=''):
    print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, '' if ok else detail))
    if not ok:
        fails.append(name)


def entry(branch, status, eid=None, **kw):
    if eid is None:
        _n[0] += 1000001
        eid = str(_n[0])
    mq.save(dict({'id': eid, 'seq': int(eid), 'branch': branch, 'commit': 'abcdef0123', 'time': '', 'note': '',
                  'status': status, 'reason': ''}, **kw))
    return eid


def until(fn, secs=30):
    end = time.time() + secs
    while time.time() < end:
        try:
            if fn():
                return True
        except (OSError, ValueError, KeyError):
            pass
        time.sleep(0.3)
    return False


def cli(*a):
    p = subprocess.run([sys.executable, os.path.join(HERE, 'headless.py')] + list(a), capture_output=True, text=True,
                       timeout=60)
    return p.returncode, p.stdout + p.stderr


# --- resolver
entry('w/done', 'LANDED')
pend = entry('w/pend', 'PENDING')
canc = entry('w/canc', 'CANCELLED')
entry('w/bad', 'FAILED')
old = entry('w/again', 'FAILED')
entry('w/again', 'LANDED')
check('landed dep', h.check_deps(['done'])[0] == 'ok' and h.check_deps(['w/done'])[0] == 'ok')
check('pending dep waits', h.check_deps(['done', 'pend'])[0] == 'wait')
check('cancelled dep blocks, by tag and by queue id',
      h.check_deps(['canc'])[0] == 'blocked' and h.check_deps(['q' + canc[-6:]])[0] == 'blocked')
check('failed dep blocks', h.check_deps(['pend', 'bad'])[0] == 'blocked')
check('a resubmit replaces a FAILED entry', h.check_deps(['again'])[0] == 'ok' and h.check_deps([old])[0] == 'ok')
check('unknown queue id', h.check_deps(['999999999'])[0] == 'blocked' and not h.known_dep('999999999'))
check('unknown tag refused', not h.known_dep('no-such-tag-xyz'))
h.save('bad', {'tag': 'bad', 'pid': os.getpid()})
real_alive = h.alive
h.alive = lambda pid: True
check('failed dep with its worker still running waits', h.check_deps(['bad'])[0] == 'wait')
h.alive = real_alive
os.remove(h.path('bad', 'json'))

# --- command line
prompt = os.path.join(TMP, 'brief.txt')
open(prompt, 'w').write('# what: selftest brief\nbrief\n')
# a launch without a task summary is refused (dashboard Task column); --what or a spec supplies one
bare = os.path.join(TMP, 'bare.txt')
open(bare, 'w').write('brief\n')
rc, out = cli('launch', 'zzdry', '--model', 'savant', '--prompt-file', bare, '--dry-run')
check('launch without a task summary is refused', rc != 0 and 'task summary' in out, out)
rc, out = cli('launch', 'zzdry', '--model', 'savant', '--prompt-file', bare, '--what', 'x', '--dry-run')
check('--what supplies the task summary', rc == 0 and 'would launch' in out, out)
spec = os.path.join(TMP, 'spec.json')
open(spec, 'w').write('{"prefix": "zzspec", "model": "savant", "what": "spec task", "prompt": "hi {{tag}}"}')
rc, out = cli('launch', '--spec', spec, '--dry-run')
check('--spec with prefix/prompt/what dry-runs', rc == 0 and 'would launch zzspec?' in out, out)
open(spec, 'w').write('{"prefix": "zzspec", "model": "savant", "prompt": "hi"}')
rc, out = cli('launch', '--spec', spec, '--dry-run')
check('--spec without what is refused', rc != 0 and 'what' in out, out)
for deps, want in (('done', 'would launch'), ('pend', 'WAITING and start a gate'), ('canc', 'BLOCKED, not launch')):
    rc, out = cli('launch', 'zzdry', '--model', 'savant', '--prompt-file', prompt, '--after', deps, '--dry-run')
    check('dry run --after ' + deps, rc == 0 and want in out and not os.path.exists(h.path('zzdry', 'json')), out)

# --- real detached gate: wait, then launch (fake ocrun.sh)
entry('w/dep1a', 'PENDING', eid='1000000900000001')
with open(os.devnull, 'w') as null:
    saved, sys.stdout = sys.stdout, null
    h.register_waiting('t1', 'opencode/fake', prompt, None, ['dep1a'], None, h.check_deps(['dep1a'])[1])
    sys.stdout = saved
check('gate holds its lock', until(lambda: h.gate_alive('t1')))
rc, out = cli('gate', 't1')
check('a second gate exits', rc == 0 and 'already running' in out, out)
rc, out = cli('status', 't1')
check('status shows WAITING with the pending dep', 'WAITING' in out and 'dep1a' in out and 'NOT RUNNING' not in out, out)
check('not launched while pending', h.load('t1')['status'] == 'WAITING')

waitany = sys.argv[1] if len(sys.argv) > 1 else os.path.join(h.ROOT, 'notes', 'headless', 'qtools', 'waitany.py')


def waiter(tag):
    return subprocess.Popen([sys.executable, waitany, tag], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)


w = waiter('t1') if os.path.exists(waitany) else None
if w:
    time.sleep(2)
    check('waitany: WAITING is still running', w.poll() is None, w.poll() is not None and w.stdout.read())
entry('w/dep1a', 'LANDED', eid='1000000900000001')
check('gate launches once the dep lands', until(lambda: h.load('t1').get('pid') and 'status' not in h.load('t1')))
check('prompt copied for ocrun.sh', open(h.path('t1', 'txt')).read() == '# what: selftest brief\nbrief\n')
check('gate exits after launching', until(lambda: not h.gate_alive('t1')))
if w:
    time.sleep(1.5)
    check('waitany: running through the launch', w.poll() is None)
    out = w.communicate(timeout=60)[0]
    check('waitany: exit seen', out.startswith('exited: t1'), out)

# --- gate: a dep that gets cancelled; stop; timeout
entry('w/dep2a', 'PENDING', eid='1000000900000002')
with open(os.devnull, 'w') as null:
    saved, sys.stdout = sys.stdout, null
    for tag in ('t2', 't3'):
        h.register_waiting(tag, 'opencode/fake', prompt, None, ['dep2a'], None, [])
    h.register_waiting('t4', 'opencode/fake', prompt, None, ['dep2a'], 1.0 / 3600, [])
    sys.stdout = saved
check('--after-timeout blocks', until(lambda: h.load('t4')['status'] == 'BLOCKED'
                                      and 'timeout' in h.load('t4')['reason']))
rc, out = cli('stop', 't3')
check('stop cancels a WAITING tag', h.load('t3')['status'] == 'BLOCKED', out)
entry('w/dep2a', 'CANCELLED', eid='1000000900000002')
check('gate blocks on a cancelled dep', until(lambda: h.load('t2')['status'] == 'BLOCKED'))
rc, out = cli('status', 't2')
check('status shows BLOCKED', 'BLOCKED' in out and 'CANCELLED' in out, out)
check('chain: dep that is BLOCKED itself blocks', h.check_deps(['t2'])[0] == 'blocked')
if os.path.exists(waitany):
    out = waiter('t2').communicate(timeout=60)[0]
    check('waitany: BLOCKED is exited', out.startswith('exited: t2'), out)
check('deps.log records it', 'BLOCKED t2' in open(os.path.join(STATE, 'deps.log')).read())

# --- status over records without a model field (hand-written / non-worker json)
h.save('nomodel', {'tag': 'nomodel', 'pid': None})
h.save('nomodeloc', {'tag': 'nomodeloc', 'oc': True})
h.save('nomodelw', {'tag': 'nomodelw', 'status': 'WAITING'})
rc, out = cli('status')
rows = {l.split()[0]: l for l in out.splitlines() if l.startswith('nomodel')}
check('status (no tag) shows ? for a record without a model',
      rc == 0 and ' ? ' in rows.get('nomodel', '') and ' ? ' in rows.get('nomodeloc', '')
      and 'WAITING' in rows.get('nomodelw', ''), out)

# --- merge queue --after
es = [{'id': '1', 'branch': 'w/x', 'status': 'LANDED', 'commit': 'a'},
      {'id': '2', 'branch': 'w/y', 'status': 'PENDING', 'commit': 'b'}]
check('queue holds an entry until its dep lands',
      mq.waiting_on({'after': ['x']}, es) == [] and len(mq.waiting_on({'after': ['x', 'y']}, es)) == 1
      and mq.waiting_on({}, es) == [])

if until(lambda: not any(h.gate_alive(t) for t in ('t1', 't2', 't3', 't4'))):
    time.sleep(1)
    shutil.rmtree(TMP, ignore_errors=True)
print('%d failure(s)' % len(fails))
sys.exit(1 if fails else 0)
