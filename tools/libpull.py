#!/usr/bin/env python
"""Library pull simulation: which order would LINK 6 give our objects if some of them came from static libraries?

  python tools/libpull.py [--cmd LAST_CMD_OBJ] [--lib FIRST_OBJ ...] [--why] [--diff]

Model (op203, MEASURED by manual relinks in build/scratch-op203: e2/e4 maps): LINK loads the command-line objects in
order, keeping one list of undefined externals in order of first appearance (object order, then each object's symbol
table order); the entry symbol is added after the last command-line object (so LIBCMT's wincrt0 is pulled after every
CRT member a command-line object references directly, and before the ones only library members reference). Then
each library in turn walks that list front to back (BFS): an entry still undefined that the library defines pulls
the defining member, whose own undefined externals are appended. This reproduced the real link order of a two-library
link (strmbase lib, then engine lib) exactly.

Defaults: objects up to and including Load_World.cpp.obj on the command line, then a library of the next seven strmbase
objects (renbase .. mtype), then one library with everything else (engine + the rest of strmbase + Xiph). The objects
and their order come from build/CMakeFiles/lr2.dir/objects1.rsp; symbol tables (dumpbin /symbols) are cached in
build/libpull_syms/.

--why   print the symbol that pulled each member and the object that first referenced it
--diff  compare the simulated order of the library members with their current (command-line) order
"""
import argparse
import difflib
import os
import re
import subprocess
import lr2paths

RX = re.compile(r'^[0-9A-F]{3,} ([0-9A-F]{8}) (SECT[0-9A-F]+|UNDEF|ABS)\s.*External\s+\| (\S+)')


def objects(build):
    txt = open(os.path.join(build, 'CMakeFiles', 'lr2.dir', 'objects1.rsp')).read()
    return [p for p in txt.split() if p.endswith('.obj')]


def symbols(build, path):
    cache = os.path.join(build, 'libpull_syms')
    os.makedirs(cache, exist_ok=True)
    out = os.path.join(cache, os.path.basename(path) + '.txt')
    full = path if os.path.isabs(path) else os.path.join(build, path)
    if not os.path.exists(out) or os.path.getmtime(out) < os.path.getmtime(full):
        txt = subprocess.run(['dumpbin', '-nologo', '-symbols', full], capture_output=True, text=True,
                             errors='replace').stdout
        open(out, 'w').write(txt)
    d, u = [], []
    for line in open(out, errors='replace'):
        m = RX.match(line)
        if not m:
            continue
        if m.group(2) == 'UNDEF' and int(m.group(1), 16) == 0:
            u.append(m.group(3))
        else:
            d.append(m.group(3))  # section/absolute definitions and communals
    return d, u


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--build', default='build')
    ap.add_argument('--cmd', default='Load_World.cpp.obj', help='last command-line object')
    ap.add_argument('--lib', action='append', help='first object of each library (default: renbase, name)')
    ap.add_argument('--why', action='store_true')
    ap.add_argument('--diff', action='store_true')
    a = ap.parse_args()
    paths = objects(a.build)
    names = [os.path.basename(p) for p in paths]
    D, U = {}, {}
    for p, n in zip(paths, names):
        D[n], U[n] = symbols(a.build, p)
    ncmd = names.index(a.cmd) + 1
    firsts = a.lib or ['renbase.cpp.obj', 'Misc.cpp.obj']
    cuts = [names.index(f) for f in firsts[1:]] + [len(names)]
    libs, s = [], ncmd
    for c in cuts:
        libs.append(names[s:c])
        s = c
    defined, undef, seen, who = set(), [], set(), {}

    def load(o):
        defined.update(D[o])
        for x in U[o]:
            if x not in defined and x not in seen:
                undef.append(x)
                seen.add(x)
                who[x] = o

    for o in names[:ncmd]:
        load(o)
    pulled = []
    for lib in libs:
        idx = {}
        for o in lib:
            for x in D[o]:
                idx.setdefault(x, o)
        i = 0
        while i < len(undef):
            x = undef[i]
            i += 1
            if x in defined or x not in idx:
                continue
            o = idx[x]
            if o in pulled:
                continue
            pulled.append(o)
            load(o)
            if a.why:
                print(f'{o:32} <- {x}  (first referenced by {who[x]})')
    dropped = [o for lib in libs for o in lib if o not in pulled]
    if not a.why:
        if a.diff:
            cur = [o for o in names[ncmd:] if o in pulled]
            sm = difflib.SequenceMatcher(None, cur, pulled, autojunk=False)
            for tag, i1, i2, j1, j2 in sm.get_opcodes():
                if tag != 'equal':
                    print(f'{tag:8} current #{i1}: {" ".join(cur[i1:i2]) or "-"}  ->  simulated #{j1}: '
                          f'{" ".join(pulled[j1:j2]) or "-"}')
        else:
            print('\n'.join(pulled))
    for o in dropped:
        print(f'NOT PULLED: {o}')


if __name__ == '__main__':
    main()
