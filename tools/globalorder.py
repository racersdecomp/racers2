#!/usr/bin/env python
"""globalorder.py - predict the .bss order of file-scope and class-static variables under renames (rule D10).

usage: python tools/globalorder.py BUILD [--names FILE_OR_DIR] [--units a.cpp,b.cpp] [-v]

For every object with .bss variables: the original address of each variable comes from its `// GLOBAL:` annotation
in src (identifier on the declaration line below it); VC6 emits a unit's .bss in ascending hash bucket of the key
(plain variables: the bare identifier; class statics: the decorated name; same bucket: later declaration first).
Prints, per unit, adjacent pairs (in original-address order) whose buckets ascend: now, and with the renames of
FILE (old=new lines, tools/ps2/nametable.py names_*/<unit>.names or one file for all units). A unit "fits" when
every pair ascends. Pairs of equal bucket count as fitting (declaration order decides them; not modelled).
MEASURED inputs (objects, annotations); the prediction itself is the D10 model.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import staticorder as so  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DECL = re.compile(r'([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*(?:=[^;]*)?;')


def annotations():
    """{identifier: original address} from `// GLOBAL:` lines"""
    res = {}
    src = os.path.join(ROOT, 'src')
    for f in os.listdir(src):
        if not f.endswith(('.cpp', '.h')):
            continue
        lines = open(os.path.join(src, f), encoding='latin-1').read().split('\n')
        for i, ln in enumerate(lines):
            m = re.match(r'\s*//\s*GLOBAL:\s*LEGORACERS2\s+0x([0-9a-fA-F]+)', ln)
            if m and i + 1 < len(lines):
                d = lines[i + 1].split('//')[0]
                d = re.sub(r'\([^)]*\)', '', d)  # constructor arguments
                dm = DECL.search(d)
                if dm:
                    ident = dm.group(1)
                    q = re.search(r'(\w+)::' + ident, d)
                    res[(q.group(1) + '::' if q else '') + ident] = int(m.group(1), 16)
    return res


def check(rows):
    good = tot = 0
    for (a1, b1, n1), (a2, b2, n2) in zip(rows, rows[1:]):
        tot += 1
        good += b1 <= b2
    return good, tot


def main(argv):
    build = argv[0]
    names = argv[argv.index('--names') + 1] if '--names' in argv else None
    units = set(argv[argv.index('--units') + 1].split(',')) if '--units' in argv else None
    verbose = '-v' in argv
    ann = annotations()
    fit_now = fit_new = n_units = broken = fixed = 0
    for p in so.find_objs(build):
        unit = os.path.basename(p)[:-4] if p.endswith('.cpp.obj') else os.path.basename(p).replace('.obj', '.cpp')
        if units and unit not in units:
            continue
        rows = []
        for sec, off, key, ident, scope in so.obj_symbols(p, globals_too=True):
            if sec != '.bss' or so.LOCAL_RE.match(key):   # function-local statics: tools/staticorder.py solve
                continue
            q = (scope.split('@')[0] + '::' if scope else '') + ident
            orig = ann.get(q) or (ann.get(ident) if not scope else None)
            if orig:
                rows.append((orig, key, ident))
        if len(rows) < 2:
            continue
        rows.sort()
        nf = names
        if names and os.path.isdir(names):
            nf = os.path.join(names, unit.replace('.cpp', '.names'))
        subs = so.load_names(nf) if nf else {}
        now = [(o, so.bucket(k), i) for o, k, i in rows]
        new = []
        for o, k, i in rows:
            k2 = subs.get(k, k) if not k.startswith('?') else so.rekey(k, subs)[0]
            new.append((o, so.bucket(k2), subs.get(i, i)))
        g0, t = check(now)
        g1, _ = check(new)
        n_units += 1
        fit_now += g0 == t
        fit_new += g1 == t
        broken += g0 == t and g1 != t
        fixed += g0 != t and g1 == t
        if verbose or g0 != g1:
            print('%-22s %2d vars  ascending pairs now %d/%d, with names %d/%d%s' % (
                unit, len(rows), g0, t, g1, t, '  BREAKS' if g0 == t and g1 != t else ('  FIXES' if g1 == t and g0 != t else '')))
            if verbose:
                for (o, b0, i0), (_, b1, i1) in zip(now, new):
                    print('    %x  %03x %-28s -> %03x %s' % (o, b0, i0, b1, i1))
    print('%d units with 2+ annotated .bss variables: in hash order now %d, with names %d (fixed %d, broken %d)' % (
        n_units, fit_now, fit_new, fixed, broken))


if __name__ == '__main__':
    main(sys.argv[1:])
