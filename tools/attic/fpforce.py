#!/usr/bin/env python
"""fpforce.py (x87m1, 2026-12-02) - x87 residency what-if: force c2's residency test (FUN_107645d8, the result at
0x107646cb that tools/fpres.py logs) to REJECT (or accept) the K-th candidate tried in one function, then score.

  python tools/fpforce.py UNIT.cpp --fn 0xADDR --list           candidates tried in the function (global hit numbers)
  python tools/fpforce.py UNIT.cpp --fn 0xADDR --force K=0 [K=1 ...] [--keep]
                                                                K counts the tries of the function from 1; 0 = MEM
  python tools/fpforce.py UNIT.cpp --fn 0xADDR --each           every single flip, scored

A forced MEM is always valid code (the value just lives in its memory home); a forced STACK skips the nesting test and
can be wrong. Use: confirm that the original's extra store/reload (sub-pattern M) is ONE residency rejection.
"""
import argparse, os, sys, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import c2replay as C
import c2replay_il as IL
import c2replay_force as F

BP_RES = 0x107646cb


def tries(d, name):
    d2, meta = C.load(d)
    bp = os.path.join(d2, 'fpf-bp.txt'); log = os.path.join(d2, 'fpf-log.txt')
    open(bp, 'w').write('%x [ecx+0x18]+0:24\n%x\n' % (F.FN_START, BP_RES))
    rc, obj, out, w = C.run(d, wrap=[F.debugger(C), bp], env_extra={'DBG_OUT': log}, tag='fpf', timeout=1800)
    ev, _ = F.parse_log(log)
    import struct
    cur, res = None, []
    for addr, hit, regs, ds in ev:
        if addr == F.FN_START:
            cur = b''.join(struct.pack('<I', x) for x in ds[0]).split(b'\0')[0].decode('latin-1')
        elif addr == BP_RES and cur == name:
            res.append((hit, regs['eax'] & 0xff))
    shutil.rmtree(w, ignore_errors=True)
    return res


def run_forced(d, writes, keep=False):
    d2, meta = C.load(d)
    bp = os.path.join(d2, 'fpf-bp-%d.txt' % os.getpid()); log = os.path.join(d2, 'fpf-log-%d.txt' % os.getpid())
    last = max(h for h, v in writes)
    open(bp, 'w').write('%x [ecx+0x18]+0:24\n%x [ebp+0]+0:8 %s\n%x ebp+0:20\n' % (
        F.FN_START, BP_RES, ' '.join('w%d:eax=%x' % (h, v) for h, v in writes), 0x107646c6))
    rc, obj, out, w = C.run(d, wrap=[F.debugger(C), bp], env_extra={'DBG_OUT': log}, tag='fpf', timeout=1800)
    ev, wr = F.parse_log(log) if os.path.exists(log) else ([], [])
    if os.environ.get('FPF_V'):
        print('   writes:', wr)
        print('   tries after:', ' '.join('%d:%d' % (hh, r['eax'] & 0xff) for aa, hh, r, x in ev if aa == BP_RES and last - 3 <= hh <= last + 12))
        print('   n tries in run:', sum(1 for aa, hh, r, x in ev if aa == BP_RES))
        for aa, hh, r, x in ev:
            if aa == 0x107646c6 and hh >= last - 3:
                print('    try', hh, ' '.join('%x' % v for v in x[0][:10]))
    return obj, w


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit'); ap.add_argument('--fn', required=True)
    ap.add_argument('--list', action='store_true'); ap.add_argument('--each', action='store_true')
    ap.add_argument('--force', nargs='*', default=[]); ap.add_argument('--keep', action='store_true')
    a = ap.parse_args()
    d = C.ensure(os.path.basename(a.unit))
    u = IL.Unit(d)
    name = F.fn_name(u, a.fn)
    addr = int(a.fn, 16)
    t = tries(d, name)
    sc = IL.scorer()
    unitname = C.load(d)[1]['unit']
    print('%s: %d residency tries' % (name, len(t)))
    for i, (h, v) in enumerate(t, 1):
        print('  try %d (hit %d) -> %s' % (i, h, 'STACK' if v else 'MEM'))
    base_obj, w = run_forced(d, [(t[0][0], t[0][1])])
    shutil.copy(base_obj, os.path.join(C.load(d)[0], 'fpf-control.obj'))
    print('control (no change): %.2f' % sc.score(addr, unitname, base_obj))
    shutil.rmtree(w, ignore_errors=True)
    plans = []
    if a.each:
        plans = [[(i, 1 - v)] for i, (h, v) in enumerate(t, 1)]
    if a.force:
        plans.append([(int(x.split('=')[0]), int(x.split('=')[1])) for x in a.force])
    for p in plans:
        obj, w = run_forced(d, [((t[k - 1][0] if k <= len(t) else t[-1][0] + k - len(t)), v) for k, v in p])
        if not obj:
            print('force %s: c2 failed (no object)' % ' '.join('%d=%d' % kv for kv in p))
            continue
        print('force %s: %.2f%s' % (' '.join('%d=%d' % kv for kv in p), sc.score(addr, unitname, obj), '' if not C.same_obj(os.path.join(C.load(d)[0], 'fpf-control.obj'), obj) else '  (object identical to control)'))
        if a.keep:
            shutil.copy(obj, 'forced.obj')
        shutil.rmtree(w, ignore_errors=True)


main()
