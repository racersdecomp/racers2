"""feprobe.py - compile a small C++ probe through the VC6 front end only and print each function's IL compactly
(fe1, 2026-11-28; the measuring instrument behind notes/workers/fe1.md).

  python tools/feprobe.py PROBE.cpp [--fn SUBSTR ...] [--unit random.cpp] [--raw] [--keep DIR]
  python tools/feprobe.py --diff A.cpp B.cpp [--fn SUBSTR ...]     statement diff of the two front-end outputs

The probe is compiled with the build's cl arguments in place of --unit (default random.cpp: any unit works, it only
supplies the flags), front end only (c2replay.capture fe_only, ~1.5 s). Output per function:
  syms: one entry per sy record in record order: key name/class (c3 = parameter, c1 = local, c7 = static, lab = label)
  then one IL statement per line (a statement ends at assign 0x4b, jumps, labels, block marks), tokens in postfix,
  keys printed as k<key>[name]; compiler-made symbols print as k<key>[?] (no sy record, no global name), and the key
  delta from the function's own key is shown as +N so numbering is readable across functions.
"""
import argparse
import os
import sys
import difflib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import c2replay as C  # noqa: E402
import c2replay_il as IL  # noqa: E402

ENDS = (0x4b, 0x38, 0x3b, 0x3a, 0x29, 0x53, 0x54)
SKIP_PRAGMA = (1, 2, 17, 18, 31, 32, 35)


def capture(src, unit, out):
    return C.capture(unit, src=src, out=out, quiet=True, fe_only=True)


def fn_text(u, frec, raw=False, rel=True):
    toks, syms = u.body(frec)
    base = frec.f['key']
    names = dict(u.names)
    local = {}
    srec = []
    for rec in syms:
        f = rec.f
        if rec.kind in (1, 2):
            local[f['key']] = f['name'] or '?'
            srec.append('%s%s:%s/c%d' % ('k', f['key'] - base if rel else f['key'], f['name'] or '?', f['class']))
        elif rec.kind == 3:
            local[f['key']] = 'lab'
            srec.append('k%s:lab' % (f['key'] - base if rel else f['key']))
        elif rec.kind == 7:
            local[f['key']] = f.get('name', '?')
            srec.append('k%s:%s/static' % (f['key'] - base if rel else f['key'], f.get('name', '?')))
        elif rec.kind == 13:
            srec.append({1: '{', 2: '}'}.get(f['scope'], '?'))
    out = ['== %s' % frec.f['name'], '  syms: ' + ' '.join(srec)]
    cur = []

    def kstr(v):
        if v in local:
            return 'k%s[%s]' % (v - base if rel else v, local[v])
        nm = names.get(v)
        if nm:
            return '[%s]' % IL_short(nm)
        return 'k%s[?]' % (v - base if rel else v)

    def tstr(t):
        name = IL.OPN.get(t.op, 'op_%02x' % t.op)
        ops = []
        for kind, _, v in t.prims[(1 if t.op == 0x4f else 0):]:
            if kind == 'K':
                ops.append(kstr(v))
            elif kind == 'R':
                ops.append(v.hex())
            elif raw:
                ops.append('%s:%s' % (kind.lower(), v))
            elif t.op == 0x33:
                ops.append(str(v))
        if t.op == 0x4f:
            name = 'pragma.%s' % t.sub
        return name + ('(' + ','.join(ops) + ')' if ops else '')

    for t in toks:
        if t.op == 0x4f and t.sub in SKIP_PRAGMA and not raw:
            continue
        cur.append(tstr(t))
        if t.op in ENDS:
            out.append('  ' + ' '.join(cur))
            cur = []
    if cur:
        out.append('  ' + ' '.join(cur))
    return '\n'.join(out)


def IL_short(nm):
    if nm.startswith('?'):
        s = nm[1:].split('@@')[0]
        return s
    return nm[:30]


def listing(d, fns, raw=False):
    u = IL.Unit(d)
    res = []
    for frec in u.funcs:
        if fns and not any(s in frec.f['name'] for s in fns):
            continue
        res.append(fn_text(u, frec, raw))
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('src', nargs='+')
    ap.add_argument('--fn', action='append', default=[])
    ap.add_argument('--unit', default='random.cpp')
    ap.add_argument('--raw', action='store_true')
    ap.add_argument('--diff', action='store_true')
    ap.add_argument('--keep')
    a = ap.parse_args()
    work = a.keep or os.path.join(C.project().bdir if hasattr(C.project(), 'bdir') else 'build', 'scratch-feprobe')
    outs = []
    for i, s in enumerate(a.src):
        d = capture(os.path.abspath(s), a.unit, os.path.join(work, 'p%d_%d' % (os.getpid(), i)))
        outs.append(listing(d, a.fn, a.raw))
    if a.diff and len(outs) == 2:
        for x, y in zip(outs[0], outs[1]):
            if x == y:
                continue
            for line in difflib.unified_diff(x.splitlines(), y.splitlines(), lineterm='', n=1):
                print(line)
    else:
        for o in outs:
            print('\n'.join(o))


if __name__ == '__main__':
    main()
