#!/usr/bin/env python
"""c2replay_rows.py - for a list of functions: is there ONE forced allocator decision that gives the original bytes?

  python tools/c2replay_rows.py OUTDIR [--jobs N] [--max K] 0xADDR[=LABEL] ...

For each function (unit found from its `// FUNCTION: LEGORACERS2 0x...` line; the unit is captured if it has no saved
set) runs `c2replay.py force --search` for the three sites pick, assign, cursor (first K decision points of pick and K / 2 of the two others, all
alternative registers), stopping a site at the first 100. One worker process per unit, N at a time. Writes
OUTDIR/<unit>.tsv (every run) and prints one summary line per function:
  addr label unit baseline | pick: best | assign: best | cursor: best
"""
import argparse
import concurrent.futures
import glob
import os
import re
import atexit
import signal
import subprocess
import sys
import threading

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)


_children = []
_clock = threading.Lock()


def _kill_tree(p):
    if p.poll() is not None:
        return
    if os.name == 'nt':
        subprocess.run(['taskkill', '/F', '/T', '/PID', str(p.pid)], capture_output=True)
    else:
        p.terminate()


def _kill_children(*_):
    with _clock:
        for p in _children:
            _kill_tree(p)


def _job_kill_on_close():
    """Windows: put this process in a job object that kills every member when the last handle closes, so the workers (and
    their compiler/replay children) die with this process even if it is killed without running any cleanup."""
    if os.name != 'nt':
        return
    import ctypes
    from ctypes import wintypes
    k = ctypes.WinDLL('kernel32', use_last_error=True)
    k.CreateJobObjectW.restype = wintypes.HANDLE
    k.CreateJobObjectW.argtypes = [ctypes.c_void_p, wintypes.LPCWSTR]
    k.SetInformationJobObject.argtypes = [wintypes.HANDLE, ctypes.c_int, ctypes.c_void_p, wintypes.DWORD]
    k.AssignProcessToJobObject.argtypes = [wintypes.HANDLE, wintypes.HANDLE]
    k.GetCurrentProcess.restype = wintypes.HANDLE

    class BASIC(ctypes.Structure):
        _fields_ = [('a', ctypes.c_int64), ('b', ctypes.c_int64), ('LimitFlags', wintypes.DWORD), ('c', ctypes.c_size_t),
                    ('d', ctypes.c_size_t), ('e', wintypes.DWORD), ('f', ctypes.c_size_t), ('g', wintypes.DWORD), ('h', wintypes.DWORD)]

    class IOC(ctypes.Structure):
        _fields_ = [('x%d' % i, ctypes.c_uint64) for i in range(6)]

    class EXT(ctypes.Structure):
        _fields_ = [('Basic', BASIC), ('Io', IOC), ('p', ctypes.c_size_t), ('j', ctypes.c_size_t), ('pk', ctypes.c_size_t),
                    ('jk', ctypes.c_size_t)]
    h = k.CreateJobObjectW(None, None)
    if not h:
        return
    info = EXT()
    info.Basic.LimitFlags = 0x2000   # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
    if k.SetInformationJobObject(h, 9, ctypes.byref(info), ctypes.sizeof(info)):
        k.AssignProcessToJobObject(h, k.GetCurrentProcess())
    _job_kill_on_close.h = h     # keep the handle open for the life of the process


def unit_of(addr):
    pat = re.compile(r'//\s*FUNCTION:\s*LEGORACERS2\s+0x0*%x\b' % addr, re.I)
    for p in sorted(glob.glob(os.path.join(HERE, '..', 'src', '*.cpp'))):
        if pat.search(open(p, encoding='latin-1').read()):
            return os.path.basename(p)
    return None


def one_unit(unit, rows, outdir, maxk):
    import c2replay as C
    import c2replay_force as FO
    if not os.path.isdir(C.set_dir(unit)):
        C.capture(unit, quiet=True)
    sc = C.Score()
    out = open(os.path.join(outdir, unit + '.tsv'), 'w')
    for fn, label in rows:
        parts = []
        base = None
        try:
            for site in ('pick', 'assign', 'cursor'):
                base, res = FO.search(C, unit, fn, site, sc, maxk if site == 'pick' else max(maxk // 2, 1), out)
                ok = [r for r in res if r[5] is not None]
                if not res:
                    parts.append('%s: none' % site)
                    continue
                best = max(ok, key=lambda r: r[5]) if ok else None
                parts.append('%s: %d tried, %d c2 failures, best %s' % (
                    site, len(res), sum(1 for r in res if r[3] != 0),
                    '-' if best is None else '%.2f (%s %d: %s -> %s)' % (best[5], site, best[0], best[1], best[2])))
                if (best is not None and best[5] >= 99.995) or (base is not None and base >= 99.995):
                    break                   # solved by one decision (or already equal): the other sites are not needed
        except Exception as e:      # one bad row must not lose the others
            parts.append('ERROR %s: %s' % (type(e).__name__, e))
        print('%s %s %s baseline %s | %s' % (fn, label, unit, '-' if base is None else '%.2f' % base,
                                             ' | '.join(parts)), flush=True)
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('outdir')
    ap.add_argument('rows', nargs='*')
    ap.add_argument('--jobs', type=int, default=3)
    ap.add_argument('--max', type=int, default=60)
    ap.add_argument('--unit')
    a = ap.parse_args()
    os.makedirs(a.outdir, exist_ok=True)
    rows = [(r.split('=')[0], r.partition('=')[2]) for r in a.rows]
    if a.unit:
        return one_unit(a.unit, rows, a.outdir, a.max)
    groups = {}
    for fn, label in rows:
        u = unit_of(int(fn, 16))
        if u is None:
            print('%s %s: no unit' % (fn, label), flush=True)
            continue
        groups.setdefault(u, []).append((fn, label))

    def work(item):
        u, rs = item
        with _clock:
            p = subprocess.Popen([sys.executable, os.path.abspath(__file__), a.outdir, '--unit', u, '--max', str(a.max)] +
                                 ['%s=%s' % x for x in rs], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            _children.append(p)
        out, err = p.communicate()
        lines = [l for l in out.splitlines() if l.startswith('0x')]
        if p.returncode or not lines:
            lines.append('%s: worker rc %s %s' % (u, p.returncode, err[-300:].replace(chr(10), ' | ')))
        return lines
    # clean cancel: Ctrl-C / termination / normal exit all kill the worker process trees (and the job object covers a hard kill)
    _job_kill_on_close()
    atexit.register(_kill_children)
    signal.signal(signal.SIGTERM, lambda *_: (_kill_children(), os._exit(143)))
    if hasattr(signal, 'SIGBREAK'):
        signal.signal(signal.SIGBREAK, lambda *_: (_kill_children(), os._exit(143)))
    ex = concurrent.futures.ThreadPoolExecutor(a.jobs)
    try:
        for lines in ex.map(work, list(groups.items())):
            for l in lines:
                print(l, flush=True)
    except KeyboardInterrupt:
        _kill_children()
        ex.shutdown(wait=False, cancel_futures=True)
        print('c2replay_rows: cancelled, workers killed', file=sys.stderr)
        return 130
    finally:
        _kill_children()
    ex.shutdown(wait=True)
    return 0


if __name__ == '__main__':
    sys.exit(main())
