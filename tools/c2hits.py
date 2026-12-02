#!/usr/bin/env python
"""c2hits.py - which c2.dll functions run a different number of times for two source variants (ivb1, 2026-12-02).

  python tools/c2hits.py A.cpp B.cpp --fn NAME [--range LO:HI] [--bp EXTRA_BP_LINE ...] [--show N] [--log]

Breakpoints (tools/tiepredict_dbg.c logger, the same one regprio / reglog use; fast, no single-stepping) on the
entry of every c2 function in [LO, HI) (function starts from build-c2log/ghidra/out/decomp.c; batches of 240),
counted only while c2 compiles the function whose decorated name contains NAME (FN_START 0x1071b95b). Prints the
functions whose hit counts differ between A and B, smallest address first: the decision is in one of the first
rows or their callers. --bp adds raw logger lines (`<hexaddr> [maxhits] dumps`, see tiepredict_dbg.c); with --log
their hit lines inside the function are printed for both variants. Compiles with the build's cl flags (tp.flags()).
"""
import argparse
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tiepredict as tp      # noqa: E402

DECOMP = os.path.join(tp.SHARED, 'build-c2log', 'ghidra', 'out', 'decomp.c')


def fn_starts(lo, hi):
    out = []
    for line in open(DECOMP, errors='replace'):
        m = re.match(r'// ===== FUNCTION ([0-9a-f]+) ', line)
        if m:
            a = int(m.group(1), 16)
            if lo <= a < hi:
                out.append(a)
    return out


def name_of(dumps):
    words = re.findall(r'[0-9a-f]{8}', dumps)
    b = b''.join(int(w, 16).to_bytes(4, 'little') for w in words)
    return b.split(b'\0')[0].decode('latin-1')


def run(src, bps, extra, fn):
    dbg = tp.build_dbg()
    base = os.path.join(tp.ROOT, 'build', 'c2hits')
    os.makedirs(base, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='h-', dir=base)
    bp = os.path.join(tmp, 'bp.txt')
    open(bp, 'w').write('%x [ecx+0x18]+0:24\n' % tp.FN_START + ''.join('%x\n' % a for a in bps) +
                        ''.join(e + '\n' for e in extra))
    log = os.path.join(tmp, 'log.txt')
    env = dict(os.environ)
    env['DBG_OUT'] = log
    vc = os.path.join(tp.SHARED, 'tools', 'msvc600-sp5', 'VC98')
    env['INCLUDE'] = os.path.join(vc, 'Include')
    env['PATH'] = tp.BIN + os.pathsep + env.get('PATH', '')
    cmd = [dbg, bp, os.path.join(tp.BIN, 'cl.exe'), '/nologo', '/c'] + tp.flags() + \
        ['/Fo' + os.path.join(tmp, 'u.obj'), '/FAs', '/Fa' + os.path.join(tmp, 'u.asm'), os.path.abspath(src)]
    subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=900)
    counts, lines, on = {}, [], False
    for l in open(log, errors='replace'):
        m = re.match(r'BP ([0-9a-f]+) ', l)
        if not m:
            continue
        a = int(m.group(1), 16)
        if a == tp.FN_START:
            on = fn in name_of(l.split('|', 1)[1] if '|' in l else '')
            continue
        if on:
            counts[a] = counts.get(a, 0) + 1
            lines.append(l.rstrip())
    return counts, lines, tmp


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('a')
    ap.add_argument('b')
    ap.add_argument('--fn', required=True)
    ap.add_argument('--range', default='0x10745000:0x10756000')
    ap.add_argument('--bp', action='append', default=[])
    ap.add_argument('--show', type=int, default=40)
    ap.add_argument('--log', action='store_true')
    ap.add_argument("--list", action="store_true", help="print every hit function with both counts")
    o = ap.parse_args()
    lo, hi = (int(x, 16) for x in o.range.split(':'))
    starts = fn_starts(lo, hi) if lo < hi else []
    batches = [starts[i:i + 240] for i in range(0, len(starts), 240)] or [[]]
    ca, cb, la, lb = {}, {}, [], []
    for i, bt in enumerate(batches):
        extra = o.bp if i == 0 else []
        x, lx, _ = run(o.a, bt, extra, o.fn)
        y, ly, _ = run(o.b, bt, extra, o.fn)
        ca.update(x)
        cb.update(y)
        if i == 0:
            la, lb = lx, ly
    diff = sorted(a for a in set(ca) | set(cb) if ca.get(a, 0) != cb.get(a, 0))
    if o.list:
        diff = sorted(set(ca) | set(cb))
    print('functions hit: A %d B %d; differing %d' % (len(ca), len(cb), len(diff)))
    for a in diff[:o.show]:
        print('  %08x  A %6d  B %6d' % (a, ca.get(a, 0), cb.get(a, 0)))
    if o.log:
        keep = set(int(e.split()[0], 16) for e in o.bp)
        for tag, ls in (('A', la), ('B', lb)):
            print('--- %s' % tag)
            for l in ls:
                if int(l.split()[1], 16) in keep:
                    print(l[:300])


if __name__ == '__main__':
    main()
