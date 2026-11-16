#!/usr/bin/env python
"""tiepredict.py - show how VC6 c2 orders the operands of commutative operations in a unit, and which orders are
decided by a NUMBERING TIE (notes/vc6_numbering.md section 9, matching_rules X15/X16).

usage:
  python tools/tiepredict.py src/unit.cpp [--fn SUBSTR | --fn 0xADDR] [--all] [--raw]

c2 sorts the operand list of every commutative tuple (int/float + * & | ^) with the comparator FUN_1070f6ae
(0x1070f6b4: unsigned compare of the operand rank key at node+0xc); the operand with the LARGER key is evaluated /
loaded first (`fld [a]; fmul [b]`, `mov r,[a]; imul r,[b]`); equal keys keep the list order. The key is
  height << 24 | count << 16 | hash16
and hash16 of a memory operand [base+disp] is (disp + op - 0x145 + 0x100 * hash(base)) & 0xffff, with
hash(user symbol) = id << 5 and hash(optimizer temp) = id << 6 - so between two same-shape memory operands only the
base symbols' ids MOD 8 (user symbols: params, locals, inline-expansion symbols) or MOD 4 (optimizer temps) decide.

This tool compiles the unit with the build's real cl.exe and flags under a breakpoint logger (no source change) and
prints, per function, every operand compare: both keys decoded, the operands (kind, displacement, base symbol and its
id), the order c2 chose, and for hash-decided compares what id change would flip it. Pick the function with --fn
(substring of the decorated name, or an original address whose `// FUNCTION:` annotation is in the unit).
Only compares whose two keys share the high 16 bits (same shape) are printed unless --all.
"""
import argparse
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
SHARED = os.environ.get('LR2_SHARED', ROOT)
BIN = os.path.join(SHARED, 'tools', 'msvc600-sp5', 'VC98', 'Bin')
CMP_FN = 0x1070f6ae      # operand rank comparator (ecx, edx = operand nodes)
FN_START = 0x1071b95b    # per-function compile start, before any operand sort (ecx = function symbol; [ecx+0x18] = name)


def build_dbg():
    out = os.path.join(ROOT, 'build', 'tiepredict')
    os.makedirs(out, exist_ok=True)
    exe = os.path.join(out, 'dbg.exe')
    src = os.path.join(HERE, 'tiepredict_dbg.c')
    if not os.path.exists(exe) or os.path.getmtime(exe) < os.path.getmtime(src):
        env = dict(os.environ)
        vc = os.path.join(SHARED, 'tools', 'msvc600-sp5', 'VC98')
        env['INCLUDE'] = os.path.join(vc, 'Include')
        env['LIB'] = os.path.join(vc, 'Lib')
        env['PATH'] = BIN + os.pathsep + os.path.join(SHARED, 'tools', 'msvc600-sp5', 'Common', 'MSDev98', 'Bin') + \
            os.pathsep + env.get('PATH', '')
        r = subprocess.run([os.path.join(BIN, 'cl.exe'), '-nologo', '-Fe' + exe, '-Fo' + os.path.join(out, 'dbg.obj'),
                            src], capture_output=True, text=True, env=env, cwd=out, timeout=300)
        if not os.path.exists(exe):
            sys.exit('cannot build %s:\n%s%s' % (exe, r.stdout, r.stderr))
    return exe


def flags():
    fm = os.path.join(ROOT, 'build', 'CMakeFiles', 'lr2.dir', 'flags.make')
    if not os.path.exists(fm):
        sys.exit('no build/CMakeFiles/lr2.dir/flags.make: run tools/cmp.sh once')
    t = open(fm).read()
    inc = re.search(r'^CXX_INCLUDES = (.*)$', t, re.M).group(1).split()
    fl = re.search(r'^CXX_FLAGS = (.*)$', t, re.M).group(1).split()
    fl = [f for f in fl if f not in ('/Z7',)]
    return fl + inc


def fn_filter(unit, fn):
    if not fn:
        return None
    if re.match(r'^0x[0-9a-fA-F]+$', fn):
        src = open(unit, encoding='latin-1').read().split('\n')
        for i, l in enumerate(src):
            if re.search(r'//\s*FUNCTION:\s*LEGORACERS2\s+%s\b' % fn, l, re.I):
                for l2 in src[i + 1:i + 4]:
                    m = re.search(r'(\w+)\s*\(', l2)
                    if m:
                        name = m.group(1)
                        cls = re.search(r'(\w+)::' + name, l2)
                        return (name, cls.group(1) if cls else None)
        sys.exit('no // FUNCTION: %s in %s' % (fn, unit))
    return (fn, None)


def words(s):
    try:
        return [int(x, 16) for x in s.split()]
    except ValueError:
        return []


def dstr(ws):
    b = b''.join(w.to_bytes(4, 'little') for w in ws)
    return b.split(b'\0')[0].decode('latin-1')


def describe(n, base, bsym, sym, name):
    """n: operand node dwords; base: [n+0x28] node; bsym: base node's symbol; sym: [n+0x14] (symbol of a leaf);
    name: the leaf symbol's name (symbol +0x18). Returns (text, (form, kind, id))."""
    if len(n) < 11:
        return '?', None
    kind = n[2] & 0xff
    if kind == 6 and len(base) > 2:                         # indirect memory [base + disp]
        bk = base[2] & 0xff
        disp = n[9] - (1 << 32) if n[9] & 0x80000000 else n[9]
        if bk in (1, 2) and len(bsym) > 7:
            t = 'tmp' if (bsym[1] & 0xff) == 3 else 'sym'
            return '[%s#%x%+#x]' % (t, bsym[7], disp), ('mem', t, bsym[7])
        return '[expr%+#x]' % disp, None
    if kind in (1, 2) and len(sym) > 7:
        t = 'tmp' if (sym[1] & 0xff) == 3 else 'sym'
        nm = dstr(name) if name else ''
        nm = nm if nm and all(32 < ord(c) < 127 for c in nm) else ''
        off = ''
        return '%s#%x%s%s' % (t, sym[7], off, ('(' + nm + ')') if nm else ''), ('leaf', t, sym[7])
    if kind == 7:
        return 'const', None
    return 'expr(op %x)' % n[1], None


def flip_hint(a, b):
    """a, b = (form, kind, id) of two same-shape operands: which number decides."""
    if not a or not b:
        return ''
    if a[0] == 'mem' and b[0] == 'mem':
        def v(x):
            return (x[2] & 7) if x[1] == 'sym' else 2 * (x[2] & 3)
        return 'base fields %d vs %d (user sym: id&7, temp: 2*(id&3))' % (v(a), v(b))
    if a[0] == 'leaf' and b[0] == 'leaf':
        return 'leaf hash: id<<5 (user) / id<<6 (temp), low 16 bits: the larger goes first'
    return ''


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('--fn')
    ap.add_argument('--all', action='store_true', help='also print compares decided by shape (height/count)')
    ap.add_argument('--raw', action='store_true')
    a = ap.parse_args()
    unit = os.path.abspath(a.unit)
    filt = fn_filter(unit, a.fn)
    dbg = build_dbg()
    tmp = tempfile.mkdtemp(prefix='tiepredict-', dir=os.path.join(ROOT, 'build', 'tiepredict'))
    bp = os.path.join(tmp, 'bp.txt')
    open(bp, 'w').write(
        '%x [ecx+0x18]+0:24\n' % FN_START +
        '%x ecx+0:12 edx+0:12 [ecx+0x28]+0:8 [edx+0x28]+0:8 [[ecx+0x28]+0x14]+0:8 [[edx+0x28]+0x14]+0:8 '
        '[ecx+0x14]+0:8 [edx+0x14]+0:8 [[ecx+0x14]+0x18]+0:6 [[edx+0x14]+0x18]+0:6\n' % CMP_FN)   # logger: <= 12 dumps
    log = os.path.join(tmp, 'log.txt')
    env = dict(os.environ)
    env['DBG_OUT'] = log
    vc = os.path.join(SHARED, 'tools', 'msvc600-sp5', 'VC98')
    env['INCLUDE'] = os.path.join(vc, 'Include')
    env['PATH'] = BIN + os.pathsep + env.get('PATH', '')
    cmd = [dbg, bp, os.path.join(BIN, 'cl.exe'), '/nologo', '/c'] + flags() + \
        ['/Fo' + os.path.join(tmp, 'u.obj'), '/FAs', '/Fa' + os.path.join(tmp, 'u.asm'), unit]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=900)
    if not os.path.exists(log):
        sys.exit('no log: %s %s' % (r.stdout, r.stderr))
    cur = '?'
    shown = 0
    seen = set()
    for line in open(log, encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        ds = [words(p.partition(':')[2]) for p in parts[1:]]
        if addr == FN_START:
            cur = dstr(ds[0]) if ds else '?'
            continue
        if filt:
            name, cls = filt
            if name not in cur or (cls and cls not in cur):
                continue
        if len(ds) < 8 or len(ds[0]) < 12 or len(ds[1]) < 12:
            continue
        na, nb = ds[0], ds[1]
        ka, kb = na[3], nb[3]
        same_shape = (ka >> 16) == (kb >> 16)
        if not same_shape and not a.all:
            continue
        da, ida = describe(na, ds[2], ds[4], ds[6], ds[8] if len(ds) > 8 else [])
        db, idb = describe(nb, ds[3], ds[5], ds[7], ds[9] if len(ds) > 9 else [])
        first = da if ka > kb else db if kb > ka else 'list order (tie: %s stays first)' % da
        x, y = sorted([(da, ka), (db, kb)])
        key = (cur, x, y)
        if key in seen and not a.raw:      # the same pair is compared again by later sort passes
            continue
        seen.add(key)
        print('%-40s %s %08x vs %s %08x  -> %s first%s%s' % (
            cur[:40], da, ka, db, kb, first,
            '  [hash]' if same_shape else '  [shape]',
            ('  ' + flip_hint(ida, idb)) if same_shape else ''))
        if a.raw:
            print('   ', line.strip()[:400])
        shown += 1
    if not shown:
        print('no operand compares%s (function not compiled by the global optimizer, no commutative operands, or '
              'name filter %r did not match: decorated names seen are in %s)' % ('' if a.all else ' of equal shape',
                                                                                 filt, log))
    print('log: %s' % log)


if __name__ == '__main__':
    main()
