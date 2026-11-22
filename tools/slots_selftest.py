"""Self-test of the slot scheduler (tools/slots.py): `python tools/slots.py selftest` (or tools/slots.sh selftest).

Simulates waiters and holders with fake tickets in a private state directory (LR2_SLOTS_DIR, never the real one) and
checks the grant rules, including the 2026-11-15 deadlock (an older lower-class waiter vs a newer higher-class
waiter in one pool, each deferring to the other) and its mirror images across pools and classes, plus the stall
watchdog. Exit 0 = all passed.
"""
import json
import os
import shutil
import sys
import tempfile
import time

_seq = [0]


def run():
    tmp = tempfile.mkdtemp(prefix='slots-selftest-')
    os.environ['LR2_SLOTS_DIR'] = tmp
    os.environ['LR2_SLOTS_NOLIVE'] = '1'
    os.environ['LR2_CPU_BUDGET'] = '20'
    os.environ.pop('LR2_SLOTS_STALL_S', None)
    import slots
    fails = []
    n = [0]

    def check(name, cond):
        n[0] += 1
        if not cond:
            fails.append(name)
            print('FAIL', name)

    def reset():
        for sub in os.listdir(tmp):
            shutil.rmtree(os.path.join(tmp, sub), ignore_errors=True)
            if os.path.isfile(os.path.join(tmp, sub)):
                os.remove(os.path.join(tmp, sub))

    def mk(pool, mx, w, cpu, cls, kind='w', label='', age=500):
        """A fake waiter ('w') or holder ('h') with a live pid (this process) and a fresh heartbeat."""
        _seq[0] += 1
        ident = '%d-%s%d' % (os.getpid(), label, _seq[0])
        me = {'id': ident, 'pid': os.getpid(), 'weight': w, 'cmd': 'fake ' + label, 'cwd': 'x', 'since': time.time() - age,
              'seq': 1000 + _seq[0], 'cpu': cpu, 'cls': cls, 'rank': slots.RANKS[cls], 'pool': pool, 'max': mx}
        dirs = ([slots.pool_dir(pool)] if pool != '-' else []) + ([slots.pool_dir(slots.CPU_POOL)] if cpu else [])
        for d in dirs:
            with open(os.path.join(d, '%s-%s.json' % (kind, ident)), 'w') as f:
                json.dump(me, f)
        return me, 'w-%s.json' % ident

    def retime(me, age):
        """Rewrite a fake waiter's `since` on disk (the scheduler reads the ticket files)."""
        me['since'] = time.time() - age
        for sub in os.listdir(tmp):
            fp = os.path.join(tmp, sub, 'w-%s.json' % me['id'])
            if os.path.isfile(fp):
                json.dump(me, open(fp, 'w'))

    def release(paths):
        for p in paths or []:
            os.remove(p)

    def take(me, ticket, force=False):
        p = slots.try_take(None if me['pool'] == '-' else slots.pool_dir(me['pool']), me['max'], me['weight'], me, ticket, force)
        return p

    def granted(me, ticket):
        p = take(me, ticket)
        release(p)
        return p is not None

    # 1. the deadlock: older build waiter A, newer verify waiter V, same pool, nothing held
    reset()
    a, ta = mk('build', 8, 1, 2, 'build', label='A')
    v, tv = mk('build', 8, 4, 4, 'verify', label='V')
    check('deadlock: newer verify is granted', granted(v, tv))
    check('deadlock: older build waits for the verify waiter', not granted(a, ta))
    # 2. mirror: older verify, newer build
    reset()
    v, tv = mk('build', 8, 4, 4, 'verify', label='V')
    a, ta = mk('build', 8, 1, 2, 'build', label='A')
    check('mirror: older verify granted', granted(v, tv))
    check('mirror: newer build waits for the verify waiter', not granted(a, ta))
    # 3. same class is FIFO
    reset()
    a, ta = mk('build', 8, 2, 2, 'build', label='A')
    b, tb = mk('build', 8, 2, 2, 'build', label='B')
    check('fifo: newer same-class waits for the older one', not granted(b, tb))
    check('fifo: older same-class granted', granted(a, ta))
    # 4. across pools: older build waiter in pool x, newer verify in pool build
    reset()
    a, ta = mk('x', 8, 1, 2, 'build', label='A')
    v, tv = mk('build', 8, 4, 4, 'verify', label='V')
    check('cross-pool: newer verify granted', granted(v, tv))
    check('cross-pool: older build waits for a verify waiter that can run', not granted(a, ta))
    # 5. across pools, mirror
    reset()
    v, tv = mk('x', 8, 4, 4, 'verify', label='V')
    a, ta = mk('build', 8, 1, 2, 'build', label='A')
    check('cross-pool mirror: older verify granted', granted(v, tv))
    check('cross-pool mirror: newer build waits', not granted(a, ta))
    # 6. a higher class that cannot run (its pool is full) does not block a lower one
    reset()
    mk('x', 4, 4, 0, 'build', kind='h', label='H')           # pool x full
    v, tv = mk('x', 4, 2, 2, 'verify', label='V')
    a, ta = mk('build', 8, 1, 2, 'build', label='A')
    check('higher class stuck on a full pool does not block others', granted(a, ta))
    # 7. three classes, oldest is the lowest
    reset()
    p, tp = mk('build', 8, 1, 2, 'game', label='P')
    a, ta = mk('build', 8, 1, 2, 'build', label='A')
    v, tv = mk('build', 8, 1, 2, 'verify', label='V')
    check('three classes: verify first', not granted(p, tp) and not granted(a, ta) and granted(v, tv))
    # 8. capacity
    reset()
    mk('build', 8, 8, 4, 'build', kind='h', label='H')
    a, ta = mk('build', 8, 1, 2, 'build', label='A')
    check('full pool: nobody is granted', not granted(a, ta))
    reset()
    mk('-', 0, 0, 19, 'build', kind='h', label='H')           # budget nearly used up
    a, ta = mk('build', 8, 1, 2, 'build', label='A')
    check('budget exhausted: not granted', not granted(a, ta))

    # watchdog
    def stamp(age):
        p = os.path.join(tmp, 'last_grant')
        open(p, 'a').close()
        os.utime(p, (time.time() - age, time.time() - age))
    os.environ['LR2_SLOTS_STALL_S'] = '120'
    reset()
    a, ta = mk('build', 8, 1, 2, 'build', label='A')
    v, tv = mk('build', 8, 4, 4, 'verify', label='V')
    d = slots.pool_dir('build')
    stamp(5)
    hq, _ = mk('build', 8, 1, 0, 'build', kind='h', label='Q')   # a live holder: the pool is making progress
    check('watchdog: quiet while grants are recent', slots.break_stall(d, 8, 4, v, tv, 500) is None)
    os.remove(os.path.join(d, 'h-' + hq['id'] + '.json'))
    stamp(1000)
    check('watchdog: quiet before we have waited long enough', slots.break_stall(d, 8, 4, v, tv, 10) is None)
    check('watchdog: lower class does not jump ahead of the verify waiter', slots.break_stall(d, 8, 1, a, ta, 500) is None)
    p = slots.break_stall(d, 8, 4, v, tv, 500)
    check('watchdog: highest-priority waiter is granted after the stall', p is not None)
    release(p)
    log = os.path.join(tmp, 'stalls.log')
    check('watchdog: stalls.log has the loud line', os.path.exists(log) and 'broke a stall' in open(log).read())

    # end to end: acquire() with the normal rules broken (always refuses) is rescued by the watchdog
    reset()
    os.environ['LR2_SLOTS_STALL_S'] = '1'
    orig = slots.try_take
    slots.try_take = lambda d_, mx, w, me, ticket, force=False: orig(d_, mx, w, me, ticket, True) if force else None
    stamp(1000)
    t0 = time.time()
    h = slots.acquire('build', 8, 1, 2, 'build', timeout=30, quiet=True, cmd='selftest')
    slots.try_take = orig
    check('acquire: stalled waiter is rescued by the watchdog', h is not None and time.time() - t0 < 15)
    if h:
        h.release()

    # status prints the STALL warning
    reset()
    import io
    a, ta = mk('build', 8, 1, 2, 'build', label='A')
    buf, old = io.StringIO(), sys.stdout
    sys.stdout = buf
    try:
        slots.cmd_status([])
    finally:
        sys.stdout = old
    check('status: STALL warning for waiters with no holder', 'STALL' in buf.getvalue())

    # perfB (2026-11-16): an older SAME-class waiter whose POOL is full must not block a newer one that fits. The pool
    # rule already lets a small job pass a big one that does not fit; the cpu same-class rule (older + cpu fits) did not
    # look at the pool and held the whole class (stalls.log 03:35: build w1 waited 399 s behind build w4, verify w4).
    reset()
    os.environ.pop('LR2_SLOTS_STALL_S', None)
    mk('build', 8, 6, 0, 'build', kind='h', label='H')         # pool build: 6 of 8 units held (e.g. an old-code holder, no cpu)
    a, ta = mk('build', 8, 4, 4, 'build', label='A')           # older, needs 4 units: cannot run
    b, tb = mk('build', 8, 1, 2, 'build', label='B')           # newer, needs 1 unit: fits pool and budget
    check('same class: older waiter stuck on a full pool does not block a newer one that fits', granted(b, tb))
    check('same class: the stuck older waiter is still not granted', not granted(a, ta))
    reset()
    mk('x', 4, 4, 0, 'build', kind='h', label='H')             # pool x full
    a, ta = mk('x', 4, 2, 2, 'build', label='A')               # older same-class waiter in the full pool
    b, tb = mk('build', 8, 1, 2, 'build', label='B')           # newer, other pool, fits
    check('same class across pools: waiter stuck on its full pool does not block another pool', granted(b, tb))

    # perfB2 (2026-11-16, coordinator decision "the merge pipeline wins"): a new GAME-class (or lower) launch waits
    # while a verify (land/ship) CPU waiter is queued, even when that verify waiter is blocked on its own pool, and the
    # stall watchdog does not force a game launch past it either; a game waiter older than LR2_SLOTS_VERIFY_HOLD_S
    # (default 600 s) is no longer held back (no starvation).
    os.environ.pop('LR2_SLOTS_STALL_S', None)
    os.environ.pop('LR2_SLOTS_VERIFY_HOLD_S', None)
    reset()
    mk('-', 0, 0, 18, 'game', kind='h', label='G')             # game launches hold 18 of 20
    mk('build', 8, 8, 0, 'build', kind='h', label='B')         # pool build full (verify cannot take it yet)
    v, tv = mk('build', 8, 4, 4, 'verify', label='V')          # land precheck build waiting
    g, tg = mk('-', 0, 0, 2, 'game', label='N')                # new game launch: 2 threads, they are free
    g['since'] = time.time() - 10
    check('verify hold: a new game launch waits while a verify waiter is queued', not granted(g, tg))
    b, tb = mk('-', 0, 0, 2, 'build', label='C')
    check('verify hold: build class is not affected', granted(b, tb))
    os.remove(os.path.join(slots.pool_dir(slots.CPU_POOL), tb))   # its ticket would hold the game waiter (higher class)
    g['since'] = time.time() - 1000
    check('verify hold: a game waiter older than the guard is granted', granted(g, tg))
    # the watchdog must not force a game launch past a queued verify waiter (game class only, as decided; the forced
    # grants in stalls.log 03:48-04:28 were BUILDS past verify 97108 / 74124, which this rule does not cover)
    reset()
    os.environ['LR2_SLOTS_STALL_S'] = '120'
    mk('-', 0, 0, 18, 'game', kind='h', label='G')
    v, tv = mk('-', 0, 0, 4, 'verify', label='V')              # needs 4, only 2 free
    g, tg = mk('-', 0, 0, 2, 'game', label='N')
    g['since'] = time.time() - 300
    stamp(1000)
    check('verify hold: watchdog does not force a game launch past the verify waiter', slots.break_stall(None, 0, 0, g, tg, 300) is None)
    g['since'] = time.time() - 1000
    p = slots.break_stall(None, 0, 0, g, tg, 1000)
    check('verify hold: watchdog still rescues a game waiter older than the guard', p is not None)
    release(p)
    os.environ.pop('LR2_SLOTS_STALL_S', None)

    # b232: an older waiter whose cpu request cannot fit must not block younger ones that can (head-of-line), with an
    # aging bound; dead waiters/holders are reaped; the watchdog works per pool (grants elsewhere do not reset its clock)
    reset()
    os.environ['LR2_SLOTS_FAIR_S'] = '300'
    mk('-', 0, 0, 17, 'game', kind='h', label='G')             # 3 of 20 threads free
    x, tx = mk('build', 8, 4, 18, 'build', label='X', age=10)  # older, weight 4 fits the pool, 18 cpu does not
    y, ty = mk('build', 8, 1, 2, 'build', label='Y', age=5)    # younger, fits
    check('b232: a younger waiter that fits is not blocked by an older one whose cpu does not fit', granted(y, ty))
    retime(x, 1000)
    check('b232 fairness: once the older waiter has aged, the younger one waits behind it', not granted(y, ty))
    os.environ['LR2_SLOTS_FAIR_S'] = '0'                        # the old behaviour: always blocks
    retime(x, 10)
    check('b232 repro (aging 0 = old rule): the younger waiter was blocked', not granted(y, ty))
    os.environ['LR2_SLOTS_FAIR_S'] = '300'
    # a dead older waiter and a dead holder are reaped
    reset()
    dead = 2 ** 22 + 12345
    x, tx = mk('build', 8, 4, 2, 'build', label='X')
    z, tz = mk('build', 8, 8, 0, 'build', kind='h', label='Z')   # holder filling the pool
    y, ty = mk('build', 8, 1, 2, 'build', label='Y')
    check('reap: pool full by a live holder -> not granted', not granted(y, ty))
    for sub in ('build', slots.CPU_POOL):
        for fn in os.listdir(slots.pool_dir(sub)):
            if fn.endswith('.json') and ('-Z' in fn or '-X' in fn or 'Z' in fn.split('-', 1)[1][:2] or 'X' in fn.split('-', 1)[1][:2]):
                fp = os.path.join(slots.pool_dir(sub), fn)
                j = json.load(open(fp))
                j['pid'] = dead
                json.dump(j, open(fp, 'w'))
    check('reap: dead holder and dead older waiter no longer block', granted(y, ty))
    # watchdog: grants in OTHER pools keep the machine-wide clock fresh, a pool without a live holder still recovers
    reset()
    os.environ['LR2_SLOTS_STALL_S'] = '120'
    stamp(5)
    x, tx = mk('build', 8, 1, 2, 'build', label='X')
    d = slots.pool_dir('build')
    check('watchdog per pool: idle pool, recent grants elsewhere, short wait -> quiet', slots.break_stall(d, 8, 1, x, tx, 30) is None)
    p = slots.break_stall(d, 8, 1, x, tx, 130)
    check('watchdog per pool: idle pool, recent grants elsewhere, waited past the threshold -> granted', p is not None)
    release(p)
    os.environ.pop('LR2_SLOTS_STALL_S', None)
    os.environ.pop('LR2_SLOTS_FAIR_S', None)

    shutil.rmtree(tmp, ignore_errors=True)
    print('slots selftest: %d checks, %d failed' % (n[0], len(fails)))
    return 1 if fails else 0
