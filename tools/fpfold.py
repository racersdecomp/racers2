#!/usr/bin/env python
"""fpfold.py - list functions whose float CONSTANT arithmetic differs from the original's (fb1, 2026-12-06).

  python tools/fpfold.py [--json build/reccmp.json] [--all] [0xADDR ...]

Rule FLOAT-PAREN-BARRIER (notes/state_of_the_art.md): c2 flattens `(x * c1) * c2` / `(x + c1) + c2` into one n-ary
node and folds the constants, and factors `x * k + k` into `(x + 1) * k`, UNLESS a float paren layer (c1 op_59) sits
between the two operations. So where the original performs two constant operations and ours one with a constant the
original never loads, the original's source had grouping parentheses (`((x * c1) * c2) + c3`); where ours has more
constant operations than the original, ours has a paren layer (or a named constant) the original did not have.

Reads the instruction diffs of the last tools/cmp.sh build (build/reccmp.json) and compares, per function below 100%,
the float constants used as x87 memory operands (fadd / fsub / fmul / fdiv / fld / fcom ...). Output per function:
  0xADDR score  CLASS  orig-only: [..]  ours-only: [..]
CLASS:
  MUL-FOLD   an ours-only constant equals the product of two orig-only constants     -> add grouping parens
  ADD-FOLD   an ours-only constant equals the sum / difference of two orig-only ones   -> add grouping parens
  FACTOR     orig `fmul k` + `fadd k` (k orig-side count higher) vs ours `fadd 1.0`    -> parens around the product
  UNFOLD     the reverse of MUL-FOLD / ADD-FOLD: the ORIGINAL folded, ours did not     -> remove parens / named constant
  CONST      constant sets differ in some other way (wrong constant, double vs float, different expression)
Functions whose constant multisets are equal are not listed (use --all to print them as SAME).
"""
import argparse
import itertools
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SHARED = os.environ.get('LR2_SHARED', ROOT)
EXE = os.path.join(SHARED, 'iso', 'install', 'LEGO Racers 2.exe')

FOP = re.compile(r'^(f\w+) (dword|qword) ptr \[([^\]]+)\]')
_exe = None
_secs = None


def exe_float(addr, size):
    """Value of a float / double constant at an original address (None outside the image)."""
    global _exe, _secs
    if _exe is None:
        _exe = open(EXE, 'rb').read()
        pe = struct.unpack_from('<I', _exe, 0x3c)[0]
        n = struct.unpack_from('<H', _exe, pe + 6)[0]
        opt = struct.unpack_from('<H', _exe, pe + 20)[0]
        base = struct.unpack_from('<I', _exe, pe + 52)[0]
        _secs = []
        for i in range(n):
            o = pe + 24 + opt + 40 * i
            vsz, va, rsz, ro = struct.unpack_from('<IIII', _exe, o + 8)
            _secs.append((base + va, rsz, ro))
    for va, rsz, ro in _secs:
        if va <= addr < va + rsz:
            off = ro + addr - va
            return struct.unpack_from('<f' if size == 'dword' else '<d', _exe, off)[0]
    return None


def const_of(line):
    """(mnemonic, value) for an x87 instruction with a constant memory operand, else None."""
    m = FOP.match(line.split('\t')[0].strip())
    if not m:
        return None
    op, size, tok = m.groups()
    tok = tok.strip()
    v = None
    mm = re.match(r'^(-?[0-9.eE+\-]+|inf|-inf|nan) \(FLOAT\)$', tok)
    if mm:
        try:
            v = float(mm.group(1))
        except ValueError:
            return None
    else:
        mm = re.match(r'^(?:s_|g_unk0x|_?real_|0x)([0-9a-fA-F]{6,8})(?: \(DATA\))?$', tok)
        if mm:
            v = exe_float(int(mm.group(1), 16), size)
            # a named DATA symbol that is not a small constant is a variable, not a literal
            if v is None or v != v or (v != 0.0 and not (1e-9 < abs(v) < 1e9)):
                return None
        else:
            return None
    return op, round(v, 9) if abs(v) < 1e6 else v


def collect(diff):
    orig, ours = [], []
    for hunk in diff:
        for blk in hunk[1]:
            for row in blk.get('both', []):
                c = const_of(row[1])
                if c:
                    orig.append(c)
                    ours.append(c)
            for row in blk.get('orig', []):
                c = const_of(row[1])
                if c:
                    orig.append(c)
            for row in blk.get('recomp', []):
                c = const_of(row[1])
                if c:
                    ours.append(c)
    return orig, ours


def close(a, b):
    return abs(a - b) <= 1e-6 * max(1.0, abs(a), abs(b))


def msub(a, b):
    """Multiset difference a - b on values."""
    b = list(b)
    out = []
    for x in a:
        for i, y in enumerate(b):
            if close(x, y):
                del b[i]
                break
        else:
            out.append(x)
    return out


def classify(orig, ours):
    ov = [v for _, v in orig]
    rv = [v for _, v in ours]
    oo, ro = msub(ov, rv), msub(rv, ov)
    if not oo and not ro:
        return 'SAME', oo, ro
    for c in ro:
        for a, b in itertools.combinations(oo, 2):
            if close(a * b, c):
                return 'MUL-FOLD', oo, ro
            if close(a + b, c) or close(a - b, c) or close(b - a, c):
                return 'ADD-FOLD', oo, ro
    for c in oo:
        for a, b in itertools.combinations(ro, 2):
            if close(a * b, c) or close(a + b, c) or close(a - b, c) or close(b - a, c):
                return 'UNFOLD', oo, ro
    if any(close(c, 1.0) for c in ro) and oo and not any(close(c, 1.0) for c in oo):
        omul = [v for op, v in orig if op.startswith('fmul')]
        oadd = [v for op, v in orig if op.startswith(('fadd', 'fsub'))]
        if any(close(k, c) for k in oo for c in omul) and any(close(k, c) for k in oo for c in oadd):
            return 'FACTOR', oo, ro
    return 'CONST', oo, ro


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--json', default=os.path.join(ROOT, 'build', 'reccmp.json'))
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    want = {int(x, 16) for x in a.addrs}
    data = json.load(open(a.json))['data']
    rows = []
    for e in data:
        if float(e.get('matching', 1)) >= 1.0 or not e.get('diff'):
            continue
        addr = int(e['address'], 16)
        if want and addr not in want:
            continue
        orig, ours = collect(e['diff'])
        cls, oo, ro = classify(orig, ours)
        if cls == 'SAME' and not a.all:
            continue
        rows.append((cls, addr, float(e['matching']) * 100, e['name'], oo, ro))
    order = {'MUL-FOLD': 0, 'ADD-FOLD': 1, 'FACTOR': 2, 'UNFOLD': 3, 'CONST': 4, 'SAME': 5}
    rows.sort(key=lambda r: (order[r[0]], r[1]))
    for cls, addr, sc, name, oo, ro in rows:
        print('%#x %6.2f  %-8s %-44s orig-only: %s  ours-only: %s' % (
            addr, sc, cls, name[:44], ['%g' % v for v in oo], ['%g' % v for v in ro]))
    n = {}
    for r in rows:
        n[r[0]] = n.get(r[0], 0) + 1
    print('summary: ' + ', '.join('%s %d' % kv for kv in sorted(n.items())), file=sys.stderr)


if __name__ == '__main__':
    main()
