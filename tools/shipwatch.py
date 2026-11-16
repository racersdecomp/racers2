#!/usr/bin/env python
"""Ship sidecar + auto-retry for the merge queue: the routine coordination around tools/queue.sh, unattended.

  tools/shipwatch.sh run [--every N] [--minutes T] [--push] [--loop SEC] [--once] [--no-ship] [--no-retry] [--dry-run]
  tools/shipwatch.sh status

SHIP: the queue runner ships only when the queue drains, which with many agents may never happen. shipwatch compares
the LANDED entries (notes/landq/e/*.json, their landed_head) with notes/progress/ships.json and ships the newest landed
head after N (default 3) unshipped lands, or after T minutes (default 45) with any unshipped land. It ships the
recorded landed_head of the newest LANDED entry that is still on the integration branch - never the branch tip, which
(before land gating) can be an unverified merge in progress. The ship is `<integrator>/tools/ship.sh <sha> [--push]`;
ship.py holds the "verify" slot pool itself and skips a sha ships.json already has as verified (+ pushed), so the
runner's drain-ship and shipwatch never verify the same commit twice. Until the integrator's ship.py has that
self-lock (it lands with this tool), shipwatch does not ship at all (the runner's direct ship.py call takes no pool and
would share ../lr2-wt/verify with ours). A sha whose ship failed is not shipped again; the next land makes a new one.
Ledger line (same format as the runner's): `SHIP <sha7> OK (pushed) [shipwatch]` / `SHIP <sha7> FAILED: ... [shipwatch]`.

AUTO-RETRY: after a new LANDED entry, FAILED entries whose failure is caused by the base, not by the branch, go back
in the queue (`<integrator>/tools/mergequeue.py retry <id>`): every REGRESSION item names a function / vtable whose
unit the branch's own diff (merge-base..commit) does not touch (the unit = the file with its FUNCTION / SYNTHETIC /
VTABLE / ... annotation at the integration head or the branch commit; touched = the file itself, a header in its
include closure, or a touched file that includes it) - including "not compared (removed / stub)" and the "fold
group survivor changed" hint; precheck FAILs whose detail lines name only files the branch did not touch; and
"MOVED" (integration moved during a gated land). Never retried: conflicts, exit/timeouts, unmappable addresses,
truncated lists, branches that touch build/check configuration (CMakeLists, link order, precheck, icffold, ...),
anything in a file the branch touched. Only when the branch tip still equals the failed commit and no newer entry of
the branch exists. At most ONE automatic retry per branch@commit per integration head; once retried, the same
failure is retried again only after a land that touches one of the named units (or tools/). Each retry is a ledger
line `AUTORETRY <branch> @ <sha7> (id ..): <reason> [head <sha7>]`. State: notes/landq/shipwatch_state.json.

Live config (re-read every loop): notes/landq/config.json {"shipwatch": {"every": 3, "minutes": 45, "ship": true,
"retry": true}} overrides the command line. One instance: notes/landq/shipwatch.lock (heartbeat, stale takeover).
LAST MILE (off by default): config.json {"lastmile": true} makes the loop start tools/lastmile_auto.sh on each newly
shipped commit once the queue is idle (see notes/tooling.md "lastmile"). Set false / remove the key to turn it off.
Test hooks: LR2_LANDQ, LR2_INTEGRATOR, LR2_SHIPWATCH_SHIP_CMD (replaces the ship command; the sha and --push are
appended), LR2_SHIPWATCH_QUEUE (mergequeue.py to call), LR2_SHIPWATCH_FORCE_SHIP=1 (skip the self-lock check).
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
LOCK = os.path.join(QDIR, 'shipwatch.lock')
STATE = os.path.join(QDIR, 'shipwatch_state.json')
CONFIG = os.path.join(QDIR, 'config.json')
SHIPS = os.path.join(SHARED, 'notes', 'progress', 'ships.json')
MARKER = 'LR2_LAND_CANDIDATE'
# a branch touching any of these can change the build / the checks everywhere: its failures are never "base-caused"
GLOBAL_RE = re.compile(r'(^|/)(CMakeLists\.txt|[^/]*\.cmake|[^/]*\.ya?ml|[^/]*\.def)$|^tools/(link_order\.txt|linkorder\.py|'
                       r'orig_sizes\.csv|stub_addresses\.txt|autostub\.py|icffold\.py|cmp\.sh|pbuild\.py|precheck\.py|'
                       r'precheck\.sh|sizecheck\.py|sizecheck_known\.txt|equiv_known\.txt|ordercheck\.py|equiv\.py|'
                       r'shared_constants\.\w+|env\.sh|speclint\.py)$')
FILE_RE = re.compile(r'((?:[\w.\-]+/)*[\w.\-]+\.(?:cpp|c|h|hpp|inc|py|sh|txt|csv|md|yml|json))\b')


def integrator():
    return os.environ.get('LR2_INTEGRATOR') or os.path.join(os.path.dirname(SHARED), 'lr2-wt', 'integrator')


def git(*a, cwd=None):
    p = subprocess.run(['git'] + list(a), cwd=cwd or integrator(), capture_output=True, text=True, errors='replace')
    return p.returncode, p.stdout.strip()


def now():
    return time.strftime('%Y-%m-%d %H:%M:%S')


def log(msg):
    print('%s shipwatch: %s' % (now(), msg), flush=True)


def ledger(line):
    with open(LEDGER, 'a') as f:
        f.write('- %s %s\n' % (now(), line))


def load_json(p, default):
    try:
        return json.load(open(p))
    except Exception:
        return default


def save_json(p, d):
    tmp = p + '.tmp%d' % os.getpid()
    with open(tmp, 'w') as f:
        json.dump(d, f, indent=1)
    os.replace(tmp, p)


def load_all():
    out = []
    try:
        names = sorted(os.listdir(EDIR))
    except OSError:
        return out
    for n in names:
        if n.endswith('.json'):
            e = load_json(os.path.join(EDIR, n), None)
            if isinstance(e, dict) and 'id' in e:
                out.append(e)
    return out


def tstamp(s):
    try:
        return time.mktime(time.strptime(s[:19], '%Y-%m-%d %H:%M:%S'))
    except Exception:
        return 0.0


def target_ref():
    """the integration branch ref of the integrator worktree (also during a gated land on a detached candidate)"""
    integ = integrator()
    rc, ref = git('symbolic-ref', '-q', 'HEAD', cwd=integ)
    if rc == 0 and ref:
        return ref
    rc, gd = git('rev-parse', '--absolute-git-dir', cwd=integ)
    m = load_json(os.path.join(gd, MARKER), {}) if not rc else {}
    return 'refs/heads/' + m['target'] if m.get('target') else 'refs/heads/integration'


def rev(r):
    rc, s = git('rev-parse', '-q', '--verify', r + '^{commit}')
    return s if rc == 0 and s else None


def is_ancestor(a, b):
    return git('merge-base', '--is-ancestor', a, b)[0] == 0


# ------------------------------------------------------------------------------------------------- lock

def pid_alive(pid):
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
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


def release():
    for f in (lambda: os.remove(os.path.join(LOCK, 'holder.json')), lambda: os.rmdir(LOCK)):
        try:
            f()
        except OSError:
            pass


def acquire():
    os.makedirs(QDIR, exist_ok=True)
    for _ in range(3):
        try:
            os.mkdir(LOCK)
        except FileExistsError:
            if lock_holder():
                return False
            try:
                st = time.time() - os.path.getmtime(LOCK)
            except OSError:
                continue
            if not os.path.exists(os.path.join(LOCK, 'holder.json')) and st < 5:
                time.sleep(2)
                continue
            release()
            continue
        json.dump({'pid': os.getpid(), 'since': now(), 'log': os.environ.get('LR2_SHIPWATCH_LOG', '')},
                  open(os.path.join(LOCK, 'holder.json'), 'w'))
        return True
    return False


def heartbeat(stop):
    p = os.path.join(LOCK, 'holder.json')
    while not stop.wait(HEARTBEAT_S):
        try:
            os.utime(p, None)
        except OSError:
            pass


# ------------------------------------------------------------------------------------------------- ship

def ship_ready():
    """the integrator's ship.py serialises itself in the verify pool and skips already-shipped commits"""
    if os.environ.get('LR2_SHIPWATCH_FORCE_SHIP') or os.environ.get('LR2_SHIPWATCH_SHIP_CMD'):
        return True
    try:
        s = open(os.path.join(integrator(), 'tools', 'ship.py'), encoding='utf-8', errors='replace').read()
    except OSError:
        return False
    return 'LR2_SHIP_LOCKED' in s and 'already_done' in s


def ship_plan(entries, ships, push, every, minutes, state):
    """-> (sha or None, explanation)"""
    tip = rev(target_ref())
    if not tip:
        return None, 'no integration branch'
    landed = sorted([e for e in entries if e.get('status') == 'LANDED' and e.get('landed_head')],
                    key=lambda e: (e.get('finished', ''), e['seq']))
    target = None
    for e in reversed(landed[-40:]):
        if is_ancestor(e['landed_head'], tip):
            target = e
            break
    if not target:
        return None, 'no landed head on the integration branch'
    sha = rev(target['landed_head'])
    if not sha:
        return None, 'landed head %s unknown' % target['landed_head'][:7]
    s7 = sha[:7]
    good = [s for s in ships if s.get('ok') and (s.get('pushed') or not push)]
    if any(s['commit'] == s7 for s in good):
        return None, 'newest landed head %s already shipped' % s7
    if s7 in state.get('ship_failed', {}) or any(s['commit'] == s7 and not s.get('ok') for s in ships):
        return None, 'ship of %s failed; waiting for the next land' % s7
    base = None
    for s in sorted(good, key=lambda s: s.get('time', ''), reverse=True):
        b = rev(s['commit'])
        if b and is_ancestor(b, sha):
            base = b
            break
    horizon = time.time() - 48 * 3600
    heads, oldest = set(), None
    for e in landed:
        t = tstamp(e.get('finished', ''))
        if t < horizon:
            continue
        h = e['landed_head']
        if h in heads or (base and is_ancestor(h, base)) or not is_ancestor(h, sha):
            continue
        heads.add(h)
        oldest = t if oldest is None else min(oldest, t)
    n = len(heads)
    age = (time.time() - oldest) / 60 if oldest else 0
    why = '%d unshipped land(s) since %s, oldest %d min ago (ship at %d lands or %d min)' % (
        n, base[:7] if base else 'no shipped ancestor', age, every, minutes)
    if n and (n >= every or age >= minutes):
        return sha, why
    return None, why


def do_ship(sha, push, state):
    c = os.environ.get('LR2_SHIPWATCH_SHIP_CMD')
    cmd = (c.split() if c else ['bash', os.path.join(integrator(), 'tools', 'ship.sh')]) + [sha] + (['--push'] if push else [])
    logf = os.path.join(QDIR, 'log-shipwatch-%s.txt' % sha[:7])
    log('ship %s%s -> %s' % (sha[:7], ' --push' if push else '', logf))
    with open(logf, 'w') as f:
        rc = subprocess.call(cmd, stdout=f, stderr=subprocess.STDOUT)
    text = open(logf, errors='replace').read()
    if rc == 0 and 'nothing to do' in text:
        log('ship %s: %s' % (sha[:7], ' '.join(text.split())[-160:]))
        return True
    tail = ' '.join(text.split())[-250:]
    ledger('SHIP %s %s%s [shipwatch]' % (sha[:7], 'OK' if rc == 0 else 'FAILED: ' + tail, ' (pushed)' if rc == 0 and push else ''))
    log('ship %s %s' % (sha[:7], 'OK' if rc == 0 else 'FAILED (see %s)' % logf))
    if rc:
        state.setdefault('ship_failed', {})[sha[:7]] = now()
    return rc == 0


# ------------------------------------------------------------------------------------------- auto-retry

class Tree:
    """include graph + annotation lookup over src/ at a set of revisions (cached per revision set)"""

    def __init__(self, revs):
        self.revs = [r for r in revs if r]
        self.inc = {}
        files = set()
        for r in self.revs:
            rc, out = git('ls-tree', '-r', '--name-only', r, '--', 'src')
            files.update(out.splitlines())
        self.files = files
        by_base = {}
        for f in files:
            by_base.setdefault(os.path.basename(f).lower(), []).append(f)
        for r in self.revs:
            rc, out = git('grep', '-n', '-E', r'^\s*#\s*include\s*"', r, '--', 'src')
            for line in out.splitlines():
                parts = line.split(':', 3)
                if len(parts) < 4:
                    continue
                src, inc = parts[1], re.search(r'"([^"]+)"', parts[3])
                if not inc:
                    continue
                name = inc.group(1).replace('\\', '/')
                cand = os.path.normpath(os.path.join(os.path.dirname(src), name)).replace('\\', '/')
                if cand not in files:
                    cand = 'src/' + name if 'src/' + name in files else None
                if cand is None:
                    hits = by_base.get(os.path.basename(name).lower(), [])
                    cand = hits[0] if len(hits) == 1 else None
                if cand:
                    self.inc.setdefault(src, set()).add(cand)
        self._clo = {}

    def closure(self, f):
        if f not in self._clo:
            seen, todo = set(), [f]
            while todo:
                x = todo.pop()
                for y in self.inc.get(x, ()):
                    if y not in seen:
                        seen.add(y)
                        todo.append(y)
            self._clo[f] = seen
        return self._clo[f]

    def units(self, addr):
        out = set()
        for r in self.revs:
            rc, o = git('grep', '-l', '-i', '-E', r'LEGORACERS2 0x0*%x\b' % addr, r, '--', 'src')
            out.update(l.split(':', 1)[1] for l in o.splitlines() if ':' in l)
        return out

    def touched(self, unit, changed):
        if unit in changed or self.closure(unit) & changed:
            return True
        return any(unit in self.closure(c) for c in changed)


def failure_detail(e):
    """-> (kind, regression items, {check: lines}, problem) parsed from the land log (LAND-DETAIL when present)"""
    p = os.path.join(QDIR, 'log-%s.txt' % e['id'][-6:])
    try:
        text = open(p, errors='replace').read()
    except OSError:
        return None, [], {}, 'no land log %s' % os.path.basename(p)
    if e.get('commit', '')[:7] not in text and e.get('commit') not in text:
        return None, [], {}, 'land log is not from commit %s' % e['commit'][:7]
    d = re.findall(r'^LAND-DETAIL: (\{.*\})\s*$', text, re.M)
    if d:
        try:
            j = json.loads(d[-1])
        except Exception:
            j = None
        if j:
            bad = [x for x in j.get('problems', []) if x.startswith('precheck produced no build check') or 'check failed:' in x]
            return j.get('kind'), j.get('regressions', []), j.get('precheck', {}), ('build failed / no verdict' if bad else '')
    res = re.findall(r'^LAND-RESULT: (\w+)', text, re.M)
    kind = res[-1] if res else None
    if kind != 'REGRESSION':
        return kind, [], {}, ''
    regs, pre = [], {}
    probs = re.findall(r'^  - (.*)$', text.split('land FAILED, tree reset', 1)[-1], re.M)
    for x in probs:
        if x.startswith('build/regression: '):
            body = x[len('build/regression: '):]
            if len(body) >= 1500:
                return kind, [], {}, 'regression list truncated in the log'
            regs = body.split('; ')
        elif re.match(r'precheck \w FAIL: ', x):
            body = x[len('precheck x FAIL: '):]
            if len(body) >= 400:
                return kind, [], {}, 'precheck detail truncated in the log'
            pre[x[9]] = body.split('; ')
        else:
            return kind, [], {}, 'unrecognised problem: %s' % x[:80]
    return kind, regs, pre, ''


def changed_files(commit, head):
    rc, mb = git('merge-base', commit, head)
    if rc or not mb:
        return None
    rc, out = git('diff', '--name-only', mb, commit)
    return set(out.splitlines()) if rc == 0 else None


def classify(e, head):
    """-> (retry?, reason, set of unit files named)"""
    if str(e.get('reason', '')).startswith('CONFLICT'):
        return False, 'conflict', set()
    if is_ancestor(e['commit'], head):
        return False, 'already contained in integration', set()
    kind, regs, pre, problem = failure_detail(e)
    if problem:
        return False, problem, set()
    if kind == 'MOVED':
        return True, 'integration moved during the land', set()
    if kind != 'REGRESSION':
        return False, 'failure kind %s' % kind, set()
    changed = changed_files(e['commit'], head)
    if changed is None:
        return False, 'no merge base', set()
    glob_ = sorted(f for f in changed if GLOBAL_RE.search(f))
    if glob_:
        return False, 'branch touches build/check configuration (%s)' % ', '.join(glob_[:3]), set()
    if not regs and not pre:
        return False, 'no failure items', set()
    tree = Tree([head, e['commit']])
    units, why = set(), []
    for item in regs:
        item = item.strip()
        if not item or item.startswith('fold group survivor changed'):
            continue
        m = re.match(r'(?:vtable )?0x([0-9a-fA-F]+)\b', item)
        if not m:
            return False, 'unrecognised regression item: %s' % item[:80], set()
        addr = int(m.group(1), 16)
        us = tree.units(addr)
        if not us:
            return False, '0x%x has no annotation at the head or the branch' % addr, set()
        hit = [u for u in us if tree.touched(u, changed)]
        if hit:
            return False, '0x%x is in %s, touched by the branch' % (addr, hit[0]), set()
        units |= us
        why.append('0x%x' % addr)
    for chk, lines in pre.items():
        for line in lines:
            fs = set(FILE_RE.findall(line))
            if not fs:
                return False, 'precheck %s detail names no file: %s' % (chk, line[:80]), set()
            for f in fs:
                if f in changed or any(c.endswith('/' + f) or f.endswith('/' + c) or os.path.basename(c) == f for c in changed):
                    return False, 'precheck %s names %s, touched by the branch' % (chk, f), set()
            units |= {f for f in fs}
            why.append('precheck %s %s' % (chk, '/'.join(sorted(fs))[:40]))
    if not why:
        return False, 'nothing but hints in the failure', set()
    return True, 'base-caused: %s outside the branch diff' % ', '.join(why[:6]) + (' (+%d)' % (len(why) - 6) if len(why) > 6 else ''), units


def lands_touch(prev_head, head, units):
    rc, out = git('diff', '--name-only', prev_head, head)
    if rc:
        return True
    ch = set(out.splitlines())
    return bool(ch & set(units)) or any(f.startswith('tools/') for f in ch)


def queue_retry(e, dry):
    q = os.environ.get('LR2_SHIPWATCH_QUEUE') or os.path.join(integrator(), 'tools', 'mergequeue.py')
    if dry:
        return True, '(dry run)'
    p = subprocess.run([sys.executable, q, 'retry', e['id']], capture_output=True, text=True, errors='replace')
    return p.returncode == 0, (p.stdout + p.stderr).strip()


def retry_pass(entries, state, dry=False):
    head = rev(target_ref())
    if not head:
        return 0
    landed_t = [tstamp(e.get('finished', '')) for e in entries if e.get('status') == 'LANDED']
    last_land = max(landed_t) if landed_t else 0
    done = 0
    retried = state.setdefault('retried', {})
    seen = state.setdefault('seen', {})
    for e in sorted([e for e in entries if e.get('status') == 'FAILED'], key=lambda e: e['seq']):
        br, c = e['branch'], e['commit']
        if any(x['branch'] == br and int(x['id']) > int(e['id']) for x in entries):
            continue   # superseded by a newer submission of the branch
        if tstamp(e.get('finished', '')) >= last_land:
            continue   # no land since the failure: the base is the same
        if rev(br) != c:
            continue   # the branch moved on; its agent resubmits
        key = '%s@%s@%s' % (br, c[:10], head[:10])
        if key in retried:
            continue
        ok, reason, units = classify(e, head)
        prev = state.setdefault('by_commit', {}).get('%s@%s' % (br, c[:10]))
        if ok and prev and not lands_touch(prev['head'], head, set(prev.get('units', [])) | units):
            ok, reason = False, 'same failure after the automatic retry at %s; no land since touches its units' % prev['head'][:7]
        if not ok:
            if seen.get(key) != reason:
                log('no retry %s @ %s (id %s): %s' % (br, c[:7], e['id'][-6:], reason))
                seen[key] = reason
            continue
        good, out = queue_retry(e, dry)
        if not good:
            log('retry of %s failed: %s' % (br, out[-200:]))
            continue
        retried[key] = now()
        state['by_commit']['%s@%s' % (br, c[:10])] = {'head': head, 'units': sorted(units), 'time': now()}
        line = 'AUTORETRY %s @ %s (id %s): %s [head %s]' % (br, c[:7], e['id'][-6:], reason, head[:7])
        if not dry:
            ledger(line)
        log(line)
        done += 1
    return done


# ------------------------------------------------------------------------------------------- last-mile hook

def lastmile_pass(entries, state, dry=False):
    """OFF unless notes/landq/config.json has "lastmile": true. After a ship (ships.json ok entry) not yet processed,
    and only while the queue is idle (no PENDING / RUNNING entry), start tools/lastmile_auto.sh <shipped sha> detached:
    cmp + `lastmile.py run --band 90` + `apply --commit --submit w/lmauto-<sha7>` in the worktree ../lr2-wt/lmauto."""
    cfg = load_json(CONFIG, {})
    if not isinstance(cfg, dict) or not cfg.get('lastmile'):
        return
    ok = [s for s in load_json(SHIPS, []) if s.get('ok')]
    if not ok:
        return
    sha = sorted(ok, key=lambda s: s.get('time', ''))[-1]['commit']
    if sha == state.get('lastmile_sha'):
        return
    if any(e.get('status') in ('PENDING', 'RUNNING') for e in entries):
        return   # not idle: try again next loop
    full = rev(sha) or sha
    log('lastmile: starting on shipped %s%s' % (sha, ' (dry)' if dry else ''))
    state['lastmile_sha'] = sha
    if dry:
        return
    flags = 0x00000008 | 0x00000200 if os.name == 'nt' else 0   # DETACHED_PROCESS | NEW_PROCESS_GROUP
    subprocess.Popen(['bash', os.path.join(ROOT, 'tools', 'lastmile_auto.sh'), full], stdin=subprocess.DEVNULL,
                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, creationflags=flags, cwd=ROOT)


# ------------------------------------------------------------------------------------------------- main

def settings(args):
    a = list(args)
    opt = lambda k, d, f=float: f(a[a.index(k) + 1]) if k in a else d
    s = {'every': opt('--every', 3, int), 'minutes': opt('--minutes', 45), 'push': '--push' in a,
         'loop': opt('--loop', 0), 'once': '--once' in a, 'ship': '--no-ship' not in a,
         'retry': '--no-retry' not in a, 'dry': '--dry-run' in a}
    return s


def live(s):
    c = load_json(CONFIG, {}).get('shipwatch', {}) if isinstance(load_json(CONFIG, {}), dict) else {}
    r = dict(s)
    for k in ('every', 'minutes', 'ship', 'retry'):
        if k in c:
            r[k] = c[k]
    return r


def cycle(s, state, last):
    entries = load_all()
    landed = sorted(e['id'] for e in entries if e.get('status') == 'LANDED')
    if s['retry'] and (landed != last.get('landed') or last.get('first', True)):
        retry_pass(entries, state, s['dry'])
        last['landed'] = landed
        last['first'] = False
        save_json(STATE, state)
    if s['ship']:
        if not ship_ready():
            if not last.get('told_lock'):
                log('not shipping: %s/tools/ship.py lacks the verify self-lock / no-double-ship check (lands with w/auto1)' % integrator())
                last['told_lock'] = True
            return
        sha, why = ship_plan(entries, load_json(SHIPS, []), s['push'], int(s['every']), float(s['minutes']), state)
        if why != last.get('why'):
            log(why)
            last['why'] = why
        if sha and not s['dry']:
            do_ship(sha, s['push'], state)
            save_json(STATE, state)
    lastmile_pass(entries, state, s['dry'])
    save_json(STATE, state)


def cmd_run(args):
    s = settings(args)
    if not acquire():
        h = lock_holder()
        print('shipwatch: already running (pid %s since %s)' % (h and h['pid'], h and h['since']))
        return 3
    stop = threading.Event()
    threading.Thread(target=heartbeat, args=(stop,), daemon=True).start()
    state = load_json(STATE, {})
    last = {}
    log('started (pid %d; every %d lands / %g min%s; loop %g s; retry %s; integrator %s)' % (
        os.getpid(), s['every'], s['minutes'], ', --push' if s['push'] else '', s['loop'], s['retry'], integrator()))
    try:
        while True:
            try:
                cycle(live(s), state, last)
            except Exception as ex:   # keep watching; report
                log('cycle error: %r' % (ex,))
            if s['once'] or not s['loop']:
                break
            time.sleep(s['loop'])
    finally:
        stop.set()
        release()
    return 0


def cmd_status(args):
    h = lock_holder()
    print('shipwatch: %s' % ('pid %s since %s %s' % (h['pid'], h['since'], h.get('log', '')) if h else 'not running'))
    s = live(settings(args))
    state = load_json(STATE, {})
    sha, why = ship_plan(load_all(), load_json(SHIPS, []), True, int(s['every']), float(s['minutes']), state)
    print('ship: %s%s' % (why, ' -> would ship %s now' % sha[:7] if sha else ''))
    print('ship.py self-lock in the integrator tree: %s' % ('yes' if ship_ready() else 'NO (shipwatch will not ship yet)'))
    for k, v in sorted(state.get('retried', {}).items(), key=lambda kv: kv[1])[-10:]:
        print('  retried %s at %s' % (k, v))
    return 0


def main():
    a = sys.argv[1:]
    f = {'run': cmd_run, 'status': cmd_status}.get(a[0]) if a else None
    if not f:
        print(__doc__)
        return 2
    return f(a[1:])


if __name__ == '__main__':
    sys.exit(main())
