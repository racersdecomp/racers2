#!/usr/bin/env python
"""g10hdr.py - before landing a HEADER change: which functions in other units does it disturb (G10 / G10H, g10x)?

RULE (g10x, proposed G10H in notes/workers/g10x.md). A header edit changes the front-end symbol count of every
unit that includes it (directly or through another header) by a fixed delta D at the include point. c2 reads that
count only as the KEY mod 64 of each function's address constants (strings, statics, `$E` thunks: rule G60), so a
function is disturbed exactly when D moves one of its FREED address constants across another freed constant's
bucket (its G10 signature changes) and the colouring it decides was an exact tie. Functions whose signature stays
the same keep identical code (sound: signature -> code is a function, g10predict --scan checks it per unit).
Seen weights: renaming a member function `FUN_x(const T&)` to `operator=(const T&)` is D = -1 (hdr26: 0x4360d0
95.17 -> 91.51, 0x4c5bb0 99.56 -> 99.38). Other weights: rule G57, `g10predict.py --weights`.
REPAIR: a natural edit of -D symbols in the disturbed unit between the last tie-sensitive function that must keep
its state and the disturbed function (drop a member the layout does not need, reuse one loop counter, drop a
match-only named local, ...: weights G55), or pick a better residue from `g10predict.py --scan UNIT`.

This tool MEASURES (no model): each affected unit's CURRENT .cpp is compiled twice under the c2 logger, once with
the base revision's headers and once with the working tree's, and per function it compares
  - the code (listing hash; call/data symbol names normalised, so a pure rename is not reported),
  - the G10 signature (ids of the freed constants in free order) and the symbol-number delta D.

usage:
  python tools/g10hdr.py [--base integration] [--jobs 6] [--units a.cpp,b.cpp] [--headers maths.h,...] [-v]
    default headers = `git diff --name-only BASE -- src` (*.h / *.inl, working tree included); default units =
    every src/*.cpp that includes one of them (transitively). Takes a `build` slot itself (tools/slots.sh).
Exit 1 when some function's code changes (list = what to re-check with cmp.sh / repair), 0 otherwise.
"""
import argparse
import hashlib
import os
import re
import subprocess
import sys
import lr2paths
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
SRC = os.path.join(ROOT, 'src')
sys.path.insert(0, HERE)
import g10predict as g  # noqa: E402

INC = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)
ANN = re.compile(r'//\s*FUNCTION:\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)\s*\n([^\n]*)')


import lr2common  # the shared helpers (sco36)


def git(*a):
    return lr2common.git(*a, cwd=ROOT, check=False)
def changed_headers(base):
    out = git('diff', '--name-only', base, '--', 'src')
    return [os.path.basename(p) for p in out.splitlines() if p.endswith(('.h', '.inl'))]


def affected_units(headers):
    inc = {}
    for f in lr2paths.src_names():
        if f.endswith(('.h', '.inl', '.cpp')):
            inc[f] = set(os.path.basename(x) for x in INC.findall(g.read(lr2paths.srcfile(f))))
    hit = set(headers)
    grow = True
    while grow:
        grow = False
        for f, s in inc.items():
            if f not in hit and not f.endswith('.cpp') and s & hit:
                hit.add(f)
                grow = True
    return sorted(f for f, s in inc.items() if f.endswith('.cpp') and s & hit)


def norm_hashes(asm):
    """listing hash per function with every decorated symbol name replaced (a rename alone is not a change)."""
    out, cur, buf = {}, None, []
    for l in open(asm, errors='replace'):
        l = l.rstrip('\n')
        if l.startswith('; File') or re.match(r'^; \d+ ', l) or l.startswith('; Line') or l.startswith('\tTITLE'):
            continue
        m = re.match(r'^(\S+)\s+PROC', l)
        if m:
            cur, buf = m.group(1), []
            continue
        if cur and re.match(r'^(\S+)\s+ENDP', l):
            out[cur] = hashlib.md5('\n'.join(buf).encode()).hexdigest()[:10]
            cur = None
            continue
        if cur:
            l = re.sub(r'\$([A-Za-z]*)\d+', r'$\1N', l)
            l = re.sub(r'\?[^\s,\]\)]+', '?S', l)
            l = re.sub(r'\s*;.*$', '', l)      # listing comments name the callee (a rename is not a change)
            buf.append(l)
    return out


def measure(unit, headers):
    p = g.variant(unit, 0, headers)
    tmp = None
    try:
        tmp = g.compile_logged(p)
        fns = g.parse(os.path.join(tmp, 'log.txt'))
        ah = norm_hashes(os.path.join(tmp, 'u.asm'))
        for f in fns:
            f.asm = ah.get(f.name)
        return {f.name: f for f in fns}
    finally:
        import shutil
        shutil.rmtree(os.path.dirname(p), ignore_errors=True)
        if tmp:
            shutil.rmtree(tmp, ignore_errors=True)


def addr_of(unit, mangled):
    m = re.match(r'\?\?([01])([^@]+)@@', mangled)     # constructor / destructor
    if m:
        cls = m.group(2)
        meth = ('~' if m.group(1) == '1' else '') + cls
    else:
        m = re.match(r'\?([^@?]+)@([^@]+)@@', mangled) or re.match(r'\?([^@?]+)@@', mangled)
        if not m:
            return ''
        meth = m.group(1)
        cls = m.group(2) if m.lastindex and m.lastindex > 1 else None
    pat = (cls + '::' if cls else '') + meth + '('
    for a, line in ANN.findall(g.read(g.src_path(unit))):
        if pat in line or (not cls and re.search(r'\b' + re.escape(meth) + r'\(', line)):
            return a.lower()
    return ''


def delta(fa, fb):
    """median symbol-number change of the address constants both compiles share (by symbol name)."""
    na = {}
    for c in fa.consts:
        if c.get('num') is not None:
            na.setdefault(c['sym'], c['num'])
    ds = sorted(c['num'] - na[c['sym']] for c in fb.consts if c.get('num') is not None and c['sym'] in na)
    return ds[len(ds) // 2] if ds else None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--base', default='integration')
    ap.add_argument('--headers')
    ap.add_argument('--units')
    ap.add_argument('--jobs', type=int, default=6)
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    hdrs = a.headers.split(',') if a.headers else changed_headers(a.base)
    if not hdrs:
        print('g10hdr: no header differs from %s' % a.base)
        return 0
    units = a.units.split(',') if a.units else affected_units(hdrs)
    g.in_slot()
    base = {}
    for h in hdrs:
        t = subprocess.run(['git', 'show', lr2paths.src_rev(a.base, h)], cwd=ROOT, capture_output=True, text=True,
                           errors='replace')
        base[h] = t.stdout.replace('\r\n', '\n') if t.returncode == 0 else ''   # new header: empty at base
    cur = {'__all_headers__': ''}
    print('g10hdr: headers %s vs %s; %d units' % (','.join(hdrs), a.base, len(units)), flush=True)

    work = os.path.join(ROOT, 'build', 'g10hdr')
    os.makedirs(work, exist_ok=True)

    def base_copy(u):
        """the unit as it is at the base revision (its call sites may follow the header change, e.g. a rename)."""
        d = os.path.join(work, 'base-' + u.replace('.cpp', ''))
        os.makedirs(d, exist_ok=True)
        t = subprocess.run(['git', 'show', lr2paths.src_rev(a.base, u)], cwd=ROOT, capture_output=True, text=True,
                           errors='replace')
        if t.returncode:
            raise RuntimeError('no %s at %s' % (u, a.base))
        p = os.path.join(d, u)
        open(p, 'w', newline='').write(t.stdout.replace('\r\n', '\n'))
        return p

    def one(u):
        note = ''
        try:
            fh = measure(u, cur)
            try:
                fb = measure(u, base)
            except Exception:  # noqa: BLE001  current .cpp needs the new headers: compare against the base .cpp
                fb = measure(base_copy(u), base)
                note = ' (base .cpp: unit edited with the header)'
            return u, fb, fh, None, note
        except Exception as e:  # noqa: BLE001
            return u, None, None, ' '.join(str(e).split())[:300], note

    bad = 0
    with ThreadPoolExecutor(a.jobs) as ex:
        for u, fb, fh, err, note in ex.map(one, units):
            if err:
                print('%-22s COMPILE FAILED (%s)' % (u, err))
                continue
            ds = set()
            rows = []
            for name, f in fh.items():
                o = fb.get(name)
                if o is None:
                    continue
                d = delta(o, f)
                if d is not None:
                    ds.add(d)
                sig = tuple(o.signature()) != tuple(f.signature())
                code = o.asm != f.asm
                if code or (a.v and sig):
                    rows.append((name, d, sig, code))
            dtxt = ','.join('%+d' % d for d in sorted(ds)) or '0'
            if rows or a.v:
                print('%-22s D=%s%s' % (u, dtxt, note))
            for name, d, sig, code in rows:
                bad += code
                print('   %-10s %-6s %-9s D=%s  %s' % (addr_of(u, name) or '?', 'CODE' if code else 'same',
                                                      'SIG' if sig else '-', '%+d' % d if d is not None else '?',
                                                      name[:90]), flush=True)
    print('g10hdr: %d function(s) change code; repair each with a natural -D symbol edit in its unit before it '
          '(g10predict.py --scan UNIT shows every residue), or confirm with cmp.sh that nothing drops' % bad)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
