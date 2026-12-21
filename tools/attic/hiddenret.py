#!/usr/bin/env python
"""hiddenret.py - find HIDDEN RETURN SLOTS written as out-pointer parameters (fr1, 2026-11-28).

  python tools/hiddenret.py [--scores build/cmp_summary.txt] [--all]

VC6 returns a class by value through a hidden pointer: the caller passes the address of a stack temporary as the
first stack argument and the callee returns that address in eax. Our source often spells this as `T* F(T* p_out,
...) { ...; return p_out; }` with a named buffer in the caller. The bytes of the CALLEE are the same, but the
caller's frame is not: a named buffer is one address-taken local that lives (and interferes) for its whole scope,
while the original's return temporaries are separate objects whose life ends with the full expression or with the
inline helper call they are passed into. That decides slot sharing (rule F23; 0x490e50 / 0x4914b0 98 -> 100,
0x45e520 96.6 -> 100*: the temporary shares a dead parameter slot only as a temporary).

For each function in src/ whose body returns its first parameter, the tool prints the PS2 signature
(notes/ps2_names.md, via the main checkout) - one parameter fewer there = by-value return (strong evidence) - and
every caller in src/ with its current score (from the cmp.sh summary, default: the newest build/scratch-*/ r*.txt
or build's reccmp log if given). `--all` also lists callees whose callers are all at 100.
Fix recipe (F23): give the class a user-declared inline constructor if it is <= 8 bytes (else VC6 returns POD
structs in eax:edx), make the function return it by value, and pass the call straight into an inline helper by
const reference (`SetBGRA(dst, g_renderer->Convert(..))`) or take the member of the temporary; a `const T&` local
bound to the temporary lets c2 forward the copy (0x45e520 drops to 93.66).
"""
import glob
import io
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
MAIN = (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')))

DEF_RE = re.compile(r'^([A-Za-z_][\w:<>* ]*?[\w>*&])\s*\b(?:(\w+)::)?(\w+)\s*\(([^)]*)\)\s*$')
FUN_RE = re.compile(r'//\s*FUNCTION:\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)')
SCORE_RE = re.compile(r'\((0x[0-9a-f]+)\) is ([0-9.]+%\*?)')


def read(p):
    return io.open(p, encoding='utf-8', errors='replace').read().replace('\r', '')


def functions(path):
    """yield (addr, cls, name, params, body_lines, first_line_no) for annotated functions in a .cpp"""
    lines = read(path).split('\n')
    i = 0
    while i < len(lines):
        m = FUN_RE.search(lines[i])
        if m and i + 1 < len(lines):
            d = DEF_RE.match(lines[i + 1].strip())
            if d and i + 2 < len(lines) and lines[i + 2].startswith('{'):
                j = i + 3
                while j < len(lines) and not lines[j].startswith('}'):
                    j += 1
                yield m.group(1).lower(), d.group(2), d.group(3), d.group(4), lines[i + 3:j], i + 1
                i = j
        i += 1


def ps2_table():
    p = os.path.join(MAIN, 'notes', 'ps2_names.md')
    t = {}
    if not os.path.exists(p):
        return t
    for l in read(p).split('\n'):
        c = [x.strip() for x in l.split('|')]
        if len(c) > 5 and re.match(r'0x[0-9a-f]{6}$', c[1]):
            t[c[1]] = (c[3], c[5])
    return t


def nparams(sig):
    m = re.search(r'\((.*)\)', sig)
    if not m:
        return None
    s = m.group(1).strip()
    return 0 if s in ('', 'void') else s.count(',') + 1


def scores(path):
    s = {}
    if path and os.path.exists(path):
        for m in SCORE_RE.finditer(read(path)):
            s[m.group(1)] = m.group(2)
    return s


def main():
    args = sys.argv[1:]
    sp = None
    if '--scores' in args:
        sp = args[args.index('--scores') + 1]
    else:
        cands = sorted(glob.glob(os.path.join(ROOT, 'build', 'scratch-*', 'r*.txt')) +
                       glob.glob(os.path.join(ROOT, 'build', 'scratch-*', 'base*.txt')), key=os.path.getmtime)
        sp = cands[-1] if cands else None
    sc = scores(sp)
    ps2 = ps2_table()
    srcs = sorted(glob.glob(os.path.join(ROOT, 'src', '*.cpp')))
    allfn = []
    for p in srcs:
        for f in functions(p):
            allfn.append((os.path.basename(p),) + f)
    callees = []
    for unit, addr, cls, name, params, body, ln in allfn:
        ps = [x.strip() for x in params.split(',') if x.strip() and x.strip() != 'void']
        if not ps or '*' not in ps[0]:
            continue
        pname = re.findall(r'(\w+)\s*$', ps[0])
        if not pname:
            continue
        pn = pname[0]
        if not any(re.match(r'\s*return\s*(\([^)]*\)\s*)?' + pn + r'\s*;', b) for b in body):
            continue
        callees.append((unit, addr, cls, name, len(ps), pn))
    print('# hiddenret: %d callees return their first (pointer) parameter; scores from %s' % (len(callees), sp))
    for unit, addr, cls, name, n, pn in callees:
        sig, conf = ps2.get(addr, ('', ''))
        k = nparams(sig) if sig else None
        verdict = 'PS2 BY-VALUE' if (k is not None and k == n - 1) else ('PS2 same arity' if k == n else 'no PS2')
        callers = []
        pat = re.compile(r'\b' + re.escape(name) + r'\s*\(')
        for cu, caddr, ccls, cname, cparams, cbody, cln in allfn:
            if caddr == addr:
                continue
            if any(pat.search(b) for b in cbody):
                callers.append((caddr, cu, sc.get(caddr, '?')))
        open_ = [c for c in callers if not c[2].startswith('100.00%') or c[2].endswith('*')]
        if not open_ and '--all' not in args:
            continue
        print('%s %s %s::%s (%d params, returns %s)  %s %s %s' % (addr, unit, cls, name, n, pn, verdict, sig, conf))
        for caddr, cu, s in callers:
            print('    caller %s %-22s %s' % (caddr, cu, s))


if __name__ == '__main__':
    main()
