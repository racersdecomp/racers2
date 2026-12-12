#!/usr/bin/env python
"""titrate.py - inline-threshold titration (deep1-inl, 2026-11-23): at which k does an inline decision flip?

  python tools/titrate.py FUNC ANCHOR TEMPLATE K [K ...] [--unit display.cpp] [--dir DIR] [--header x.h ...]
                          [--count SUB] [--show]
  python tools/titrate.py --selftest | --selftest-full

(deep1's form `titrate.py DIR FUNC ANCHOR TEMPLATE K ...` is still accepted: DIR = --dir.)
Black box, unmodified cl via tools/inlprobe.py --calls. Takes the unit (src/UNIT, or DIR/UNIT with --dir: a directory
holding edited copies of the unit and/or headers), inserts TEMPLATE repeated k times (with {i} = 0..k-1) right after
ANCHOR in the unit (or in a header given as FILE:ANCHOR, e.g. display.h:ANCHOR), compiles, and prints how many calls
in the function whose decorated name contains FUNC contain SUB (default ??_H = the vector constructor iterator kept
out of line). --header x.h: paste that header into the unit (inlprobe --header), needed when ANCHOR is in a header.
Templates: a plain store (`m_x[{i}] = 7;`) adds caller IL size only; `inlsite{i}();` with an empty inline adds
candidate sites (a probe device, not source). \\n and \\t in ANCHOR / TEMPLATE are newline / tab.
Only the edited file(s) are copied, into build/work-titrate/ (LR2_WORK overrides); the rest resolves from src/.

Self-test (deep1-inl, re-measured on the git sides of b279's change ca65e449..2e8a5dc7, which gave cDisplay's
members their destructors): the cDisplay ctor 0x4ab9e0 keeps 4 ??_H calls before it and 3 after it (m_unk0x568[8] built by an
inline loop); quick = those two compiles; full = + the size titration on the pre side (k plain stores after the
m_unk0x4fc defaults: the count falls as k grows).
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-titrate')
os.makedirs(HERE, exist_ok=True)


def calls(func, unit, srcdir, headers=()):
    """-> list of call operand strings in FUNC, or SystemExit with the compiler's message"""
    cmd = [sys.executable, os.path.join(TOOLDIR, 'inlprobe.py'), unit, '--src', srcdir, '--calls', func]
    for h in headers:
        cmd += ['--header', h]
    r = subprocess.run(cmd, capture_output=True, text=True, errors='replace')
    if r.returncode:
        raise SystemExit((r.stdout + r.stderr)[-600:])
    return [l.strip() for l in r.stdout.splitlines() if l.startswith('  ')]


def titrate(func, anchor, tmpl, ks, unit='display.cpp', d=None, headers=(), count='??_H', out=print, show=False):
    """-> {k: count of SUB in FUNC's calls (None = compile failed)}"""
    d = d or os.path.join(ROOT, 'src')
    target = unit
    if ':' in anchor and anchor.split(':', 1)[0].endswith(('.h', '.cpp')):
        target, anchor = anchor.split(':', 1)
    anchor = anchor.replace('\\n', '\n').replace('\\t', '\t')
    tmpl = tmpl.replace('\\n', '\n').replace('\\t', '\t')
    res = {}
    for k in ks:
        w = tempfile.mkdtemp(prefix='titrate_', dir=HERE)
        try:
            for f in set([unit, target] + list(headers)):
                p = os.path.join(d, f)
                if not os.path.exists(p):
                    p = os.path.join(ROOT, 'src', f)
                if not os.path.exists(p):
                    sys.exit('titrate: no %s in %s or src/' % (f, d))
                shutil.copy(p, w)
            p = os.path.join(w, target)
            t = open(p, 'rb').read().decode('latin-1')
            a = anchor if anchor in t or '\r\n' not in t else anchor.replace('\n', '\r\n')
            if t.count(a) != 1:
                sys.exit('titrate: anchor found %d times in %s' % (t.count(a), target))
            ins = ''.join(tmpl.format(i=j) for j in range(k))
            t = t.replace(a, a + ins, 1)
            open(p, 'wb').write(t.encode('latin-1'))
            try:
                lines = calls(func, unit, w, headers)
            except SystemExit as e:
                out('k=%d FAILED %s' % (k, str(e)[-400:]))
                res[k] = None
                continue
            res[k] = sum(count in l for l in lines)
            out('k=%-3d %s=%d calls=%d' % (k, count, res[k], len(lines)))
            if show:
                for l in lines:
                    out('      ' + l)
        finally:
            shutil.rmtree(w, ignore_errors=True)
    return res


def selftest(full=False):
    import iltools_selftest as S
    rd = S.run_dir(HERE, 'titrate')
    ok = True
    # b279's change is two commits (ca65e449 wip: d3dbuffer.h / display.h / display.cpp, then 2e8a5dc7): pre =
    # ca65e449~1, post = 2e8a5dc7, all three files; the two headers are pasted into the unit (inlprobe --header)
    first, last = S.PIN_DISPLAY_DTORS
    files = ('display.cpp', 'display.h', 'd3dbuffer.h')
    sides = dict(pre=os.path.join(rd, 'pre'), post=os.path.join(rd, 'post'))
    for side, rev in (('pre', first + '~1'), ('post', last)):
        os.makedirs(sides[side], exist_ok=True)
        S._headers(rev, sides[side])
        for f in files:
            open(os.path.join(sides[side], f), 'wb').write(S.git_show(rev, 'src/' + f))
    hdrs = files[1:]
    got = {}
    for side in ('pre', 'post'):
        try:
            got[side] = sum('??_H' in l for l in calls('??0cDisplay@@QAE@XZ', 'display.cpp', sides[side], hdrs))
        except SystemExit as e:
            print('%s side does not compile (re-pin needed?): %s' % (side, str(e)[-300:]))
            got[side] = None
    good = got['pre'] == 4 and got['post'] == 3
    ok = ok and good
    print('0x4ab9e0 cDisplay ctor ??_H calls: before %s %s, after %s %s (want 4 -> 3) : %s' % (
        first, got['pre'], last, got['post'], 'OK' if good else 'FAIL'))
    if full:
        ks = [0, 4, 6, 12]
        r = titrate('??0cDisplay@@QAE@XZ', 'm_unk0x4fc[8] = 2;\n', '\tm_unk0x22cdc[{i}] = 7;\n', ks, d=sides['pre'],
                    headers=hdrs, out=lambda *x: None)
        seq = [r[k] for k in ks]
        mono = None not in seq and all(a >= b for a, b in zip(seq, seq[1:])) and seq[0] == 4 and seq[-1] < 4
        ok = ok and mono
        print('size titration on the pre side (k stores %s): ??_H %s (deep1: 4 4 3 2; want 4 first, falling) : %s' % (
            ks, seq, 'OK' if mono else 'FAIL'))
    if ok:
        S.done_dir(rd)
    print('SELFTEST', 'PASS' if ok else 'FAIL (kept %s)' % rd)
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('pos', nargs='*', metavar='FUNC ANCHOR TEMPLATE K', help='function, anchor, template, k values')
    ap.add_argument('--unit', default='display.cpp')
    ap.add_argument('--dir', help='directory with edited copies of the unit / headers (default src/)')
    ap.add_argument('--header', action='append', default=[])
    ap.add_argument('--count', default='??_H')
    ap.add_argument('--show', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--selftest-full', action='store_true')
    a = ap.parse_args()
    if a.selftest or a.selftest_full:
        return selftest(a.selftest_full)
    if len(a.pos) < 4:
        ap.print_help()
        return 2
    if os.path.isdir(a.pos[0]) and len(a.pos) >= 5:      # deep1's form: DIR FUNC ANCHOR TEMPLATE K...
        a.dir = a.dir or a.pos[0]
        a.pos = a.pos[1:]
    func, anchor, tmpl = a.pos[:3]
    titrate(func, anchor, tmpl, [int(k) for k in a.pos[3:]], a.unit, a.dir, a.header, a.count, show=a.show)
    return 0


if __name__ == '__main__':
    sys.exit(main())
