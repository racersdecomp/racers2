#!/usr/bin/env python
"""Which member of an identical-code (/OPT:ICF) fold group survives in LINK 6.00 -- predictor (lay10).

Rule (black-box toys and real-object links, build/scratch-lay10; notes/layout_rules.md "ICF survivor (lay10)"):
  1. Population. The linker builds one list of code sections in link order: command-line objects in order, then
     library members in the order they are pulled, each object's sections in section order. In the list:
       - every .text COMDAT, also those /OPT:REF drops later, and static / inline / pick-any ones; of an
         external COMDAT symbol only the first object's copy (later copies are discarded before this step);
       - the EH funclet sections .text$x (associative COMDATs of their function);
       - the import thunk of every function member pulled from an import library whose thunks are COMDATs
         (DX8 SDK libs and VC6's oleaut32 / odbc32 / odbccp32; the other VC6 import libs have non-COMDAT
         thunks), at the position where the member is pulled;
     but NOT the `_$E` dynamic-initializer functions and no non-COMDAT section.
  2. It sorts the list by (section size, number of relocations) with an unstable quicksort: median-of-three on
     (lo, mid, hi), the pivot is followed by index while it moves, equal-to-pivot runs next to the split are
     skipped, ranges of 8 or fewer are finished by a selection sort that swaps the maximum to the end (first
     maximum wins on ties). Checksum and name play no part.
  3. Walking the sorted list, the first member of each identical group is the survivor; the rest fold into it, and
     /VERBOSE lists the group in that sorted order.
The quicksort is the `qsort` of the MSVCRT that LINK.EXE runs on (op286): the partition above is Windows 11's. The
2001-era one (VC98/CRT/SRC/QSORT.C; tools/oldlink.py) swaps the plain middle element to the front instead. --crt
picks the algorithm; `old` also relinks with the private linker, so model and link always agree.
So the survivor depends on the size, relocation count and position of EVERY code section of the image.
A `??_E` vector deleting destructor is a weak alias of `??_G`; /VERBOSE names it from the aliasing object.

usage:
  icfsurv.py [--build DIR] [--report] [--crt old|new]    relinks the build's objects with /VERBOSE (same options), reads the
        population (dumpbin; library members extracted with lib), predicts every fold group (survivor and full
        member order) and compares with the linker's own "Selected symbol" lines.
  icfsurv.py --selftest                  checks the sort model and the population rules on recorded cases.
Outputs go to <build>/icfsurv/ (survivors.tsv: group, predicted, actual, members, ok)."""
import argparse
import glob
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))      # tools/
ENV = dict(os.environ, MSYS2_ARG_CONV_EXCL='*')


# ---------------------------------------------------------------- the sort model (written from the toys)

def _selsort(a, lo, hi, key):
    while hi > lo:
        mx = lo
        for p in range(lo + 1, hi + 1):
            if key(a[p]) > key(a[mx]):
                mx = p
        a[mx], a[hi] = a[hi], a[mx]
        hi -= 1


# which qsort sort_model follows: 'old' (2001, what tools/liblink.py links with) or 'new' (Windows 11)
CRT = 'new' if os.environ.get('LR2_OLDLINK') == '0' else 'old'


def sort_old(items, key, cutoff=8):
    """VC98/CRT/SRC/QSORT.C: the middle element is swapped to lo and is the pivot"""
    a = list(items)
    stack = [(0, len(a) - 1)]
    while stack:
        lo, hi = stack.pop()
        if hi <= lo:
            continue
        if hi - lo + 1 <= cutoff:
            _selsort(a, lo, hi, key)
            continue
        mid = lo + (hi - lo + 1) // 2
        a[mid], a[lo] = a[lo], a[mid]
        p = key(a[lo])
        lg, hg = lo, hi + 1
        while True:
            lg += 1
            while lg <= hi and key(a[lg]) <= p:
                lg += 1
            hg -= 1
            while hg > lo and key(a[hg]) >= p:
                hg -= 1
            if hg < lg:
                break
            a[lg], a[hg] = a[hg], a[lg]
        a[lo], a[hg] = a[hg], a[lo]
        stack.append((lo, hg - 1))
        stack.append((lg, hi))
    return a


def sort_model(items, key, cutoff=8, crt=None):
    if (crt or CRT) == 'old':
        return sort_old(items, key, cutoff)
    a = list(items)
    stack = [(0, len(a) - 1)]
    while stack:
        lo, hi = stack.pop()
        if hi <= lo:
            continue
        size = hi - lo + 1
        if size <= cutoff:
            _selsort(a, lo, hi, key)
            continue
        mid = lo + size // 2
        if key(a[lo]) > key(a[mid]):
            a[lo], a[mid] = a[mid], a[lo]
        if key(a[lo]) > key(a[hi]):
            a[lo], a[hi] = a[hi], a[lo]
        if key(a[mid]) > key(a[hi]):
            a[mid], a[hi] = a[hi], a[mid]
        lg, hg = lo, hi
        while True:
            if mid > lg:
                lg += 1
                while lg < mid and key(a[lg]) <= key(a[mid]):
                    lg += 1
            if mid <= lg:
                lg += 1
                while lg <= hi and key(a[lg]) <= key(a[mid]):
                    lg += 1
            hg -= 1
            while hg > mid and key(a[hg]) > key(a[mid]):
                hg -= 1
            if hg < lg:
                break
            a[lg], a[hg] = a[hg], a[lg]
            if mid == hg:
                mid = lg
        hg += 1
        if mid < hg:
            hg -= 1
            while hg > mid and key(a[hg]) == key(a[mid]):
                hg -= 1
        if mid >= hg:
            hg -= 1
            while hg > lo and key(a[hg]) == key(a[mid]):
                hg -= 1
        stack.append((lo, hg))
        stack.append((lg, hi))
    return a


def key_of(it):
    """sort key of a population item (id, size, nrel)"""
    return (it[1], it[2])


def rank(items):
    """items [(id, size, nrel)] in link order -> {item id: position in the linker's sorted order}"""
    out = sort_model(list(range(len(items))), key=lambda i: key_of(items[i]))
    return {items[i][0]: r for r, i in enumerate(out)}


def predict_groups(items, ident):
    """items: [(id, size, nrel)] in link order; ident: id -> fold class.  Returns [[survivor, folded...]]."""
    r = rank(items)
    by = {}
    for it in items:
        c = ident.get(it[0])
        if c is not None:
            by.setdefault(c, []).append(it[0])
    return [sorted(m, key=lambda x: r[x]) for m in by.values() if len(m) > 1]


def population(objects, thunks=None):
    """objects: [(tag, [(symbol, secname, size, selection, sectnum, external, nrelocs, checksum)])] in link order
    (comdats_of records); thunks: {tag: (symbol, size, nrelocs)} for pulled import-library function members whose
    thunk is a COMDAT (their tag stands in `objects` at the pull position, with an empty record list).
    Returns the linker's list [(id, size, nrel)], id = (symbol, tag) or (symbol, tag, n) for the n-th repeat."""
    thunks = thunks or {}
    seen = set()
    items = []
    count = {}

    def add(sym, tag, size, nrel):
        k = (sym, tag)
        count[k] = count.get(k, 0) + 1
        items.append((k if count[k] == 1 else k + (count[k],), size, nrel))
    for tag, recs in objects:
        if tag in thunks:
            add(thunks[tag][0], tag, thunks[tag][1], thunks[tag][2])
        for sym, sec, size, sel, sn, ext, nrel, cks in recs:
            if sel == 5 and sec.startswith('.text$x'):
                add('%s#%d' % (sec, sn), tag, size, nrel)      # EH funclet
                continue
            if sel in (0, 5) or not sec.startswith('.text'):
                continue
            if sym.startswith('_$E'):
                continue
            if ext and sym in seen:
                continue
            seen.add(sym)
            add(sym, tag, size, nrel)
    return items


# ---------------------------------------------------------------- selftest: recorded observations

# sort model: (sizes [, nrel] of the function COMDATs in link order, last = main; letters = identical groups,
# '.' = unique) -> /VERBOSE order of each group, as indices into the list.  Toys in build/scratch-lay10
# (d1.jsonl: sizes; d2.jsonl: equal sizes, relocation counts 0 / 2).
# (keys in list order, order with the old sort, order with the new one): model output, recorded after it equalled the
# 163 import slots of two real links for each MSVCRT (op286)
OLDTOY = ([0, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1],
          [19, 1, 2, 21, 20, 0, 18, 17, 16, 15, 14, 12, 23, 13, 22, 24, 8, 9, 5, 4, 3, 10, 7, 11, 6],
          [0, 1, 2, 15, 16, 21, 20, 19, 18, 17, 14, 12, 13, 23, 22, 24, 10, 9, 8, 7, 6, 5, 4, 3, 11])

SELFTEST = [
    ('S|S', [(0x20, 'a'), (0x20, 'a'), (0x10, '.')], [[1, 0]]),
    ('S|S|S|S', [(0x20, 'a')] * 4 + [(0x10, '.')], [[2, 3, 1, 0]]),
    ('S x7', [(0x20, 'a')] * 7 + [(0x10, '.')], [[2, 3, 4, 5, 6, 1, 0]]),
    ('S x8', [(0x20, 'a')] * 8 + [(0x10, '.')], [[1, 2, 3, 4, 5, 6, 7, 0]]),
    ('S x24', [(0x20, 'a')] * 24 + [(0x10, '.')], [list(range(1, 24)) + [0]]),
    ('G1,G4,G1|U3,U3|U2,G3,G1', [(0x20, 'a'), (0x30, '.'), (0x20, 'a'), (0x30, '.'), (0x30, '.'), (0x30, '.'),
                                 (0x30, '.'), (0x20, 'a'), (0x10, '.')], [[7, 2, 0]]),
    ('G2|G3,G2|G2', [(0x20, 'a'), (0x30, '.'), (0x20, 'a'), (0x20, 'a'), (0x10, '.')], [[2, 3, 0]]),
    ('G4,G4|G4,G4|G3,U3', [(0x30, 'a')] * 4 + [(0x30, '.'), (0x30, '.'), (0x10, '.')], [[2, 3, 1, 0]]),
    ('G1|G1|G2|G2', [(0x20, 'a'), (0x20, 'a'), (0x20, 'b'), (0x20, 'b'), (0x10, '.')], [[2, 3], [1, 0]]),
    ('unref first (u0 unreferenced, kept in the list)', [(0x20, '.')] + [(0x20, 'a')] * 4 + [(0x10, '.')],
     [[2, 3, 4, 1]]),
    ('d2 R1|Q1,Q1,S|Q1,R0,R0|R0|Q1|R1|Q1,Q0 (nrel breaks size ties)',
     [(0x20, '.', 2), (0x20, 'q', 2), (0x20, 'q', 2), (0x20, '.', 2), (0x20, 'q', 2), (0x20, '.', 0),
      (0x20, '.', 0), (0x20, '.', 0), (0x20, 'q', 2), (0x20, '.', 2), (0x20, 'q', 2), (0x20, '.', 0),
      (0x10, '.', 1)], [[2, 8, 10, 1, 4]]),
    ('d2 R1,R1|Q1,Q1,R1|R0,R1,R0', [(0x20, '.', 2), (0x20, '.', 2), (0x20, 'q', 2), (0x20, 'q', 2), (0x20, '.', 2),
                                    (0x20, '.', 0), (0x20, '.', 2), (0x20, '.', 0), (0x10, '.', 1)], [[3, 2]]),
]

# population rules: records as comdats_of gives them -> expected ids in the list
_R = lambda sym, sel, ext=True, sec='.text', sn=1, size=0x10, nrel=0: (sym, sec, size, sel, sn, ext, nrel, 0)
POPTEST = [
    ('funclet in, $E out, data out, non-COMDAT out, second external copy out, static kept twice',
     [('a.obj', [_R('?f@@YAXXZ', 2), _R('.text$x', 5, False, '.text$x', 7), _R('_$E1', 1, False),
                 _R('?d@@3HA', 2, sec='.data'), _R('.text', 0, False), _R('_s', 1, False)]),
      ('b.obj', [_R('?f@@YAXXZ', 2), _R('_s', 1, False)])], {},
     [('?f@@YAXXZ', 'a.obj'), ('.text$x#7', 'a.obj'), ('_s', 'a.obj'), ('_s', 'b.obj')]),
    ('import thunk at its pull position',
     [('a.obj', [_R('?f@@YAXXZ', 2)]), ('d3d8.lib(d3d8.dll)', []), ('libcmt.lib(x.obj)', [_R('_g', 1)])],
     {'d3d8.lib(d3d8.dll)': ('_Direct3DCreate8@4', 6, 1)},
     [('?f@@YAXXZ', 'a.obj'), ('_Direct3DCreate8@4', 'd3d8.lib(d3d8.dll)'), ('_g', 'libcmt.lib(x.obj)')]),
]


def selftest():
    global CRT
    CRT = 'new'      # the toy links below were made on Windows 11's msvcrt
    bad = 0
    # recorded: the import slots LINK gave 20 equal-DLL runs' members on the old msvcrt (toy list, DLL ids as keys)
    for crt, exp in (('old', OLDTOY[1]), ('new', OLDTOY[2])):
        got = sort_model(list(range(len(OLDTOY[0]))), key=lambda i: OLDTOY[0][i], crt=crt)
        if got != exp:
            bad += 1
            print('FAIL sort', crt, got)
    for case in SELFTEST:
        name, spec, exp = case
        items = [(i, s[0], s[2] if len(s) > 2 else 0) for i, s in enumerate(spec)]
        ident = {i: s[1] for i, s in enumerate(spec) if s[1] != '.'}
        got = predict_groups(items, ident)
        if sorted(got) != sorted(exp):
            bad += 1
            print('FAIL', name, 'got', got, 'expected', exp)
    for name, objs, th, exp in POPTEST:
        got = [it[0] for it in population(objs, th)]
        if got != exp:
            bad += 1
            print('FAIL', name, 'got', got, 'expected', exp)
    n = len(SELFTEST) + len(POPTEST) + 2
    print('selftest: %d/%d OK' % (n - bad, n))
    return 1 if bad else 0


# ---------------------------------------------------------------- real build

def relink(bd, out, objs=None):
    """relink as the build does (tools/liblink.py: command-line objects + strmbase.lib + engine.lib) with /VERBOSE.
    objs: optional replacement list of the command-line objects (paths relative to bd)"""
    saved = json.load(open(os.path.join(bd, 'liblink_cmd.json')))
    built = [x.strip('"') for x in open(os.path.join(bd, 'liblink_objects.rsp')).read().split()]
    libs = [x for x in built if x.lower().endswith('.lib')]      # unless liblink.py --after placed them further back
    if objs is None:
        objs = built
    objs = [o for o in objs if o.lower().endswith('.obj')]
    rsp = out + '/objects.rsp'
    open(rsp, 'w').write('\n'.join('"%s"' % o for o in objs) + '\n')
    keep = [x for x in saved['args'] if not re.match(r'(?i)[/-](out|implib|pdb|map)(:|$)', x) and not x.startswith('@')]
    link = saved['link']
    if CRT == 'old':
        import oldlink
        link = os.path.join(oldlink.prepare(os.path.dirname(link), os.path.join(bd, 'oldlink')), 'LINK.EXE')
    cmd = [link, '/nologo', '@' + rsp] + libs + keep + ['/out:' + out + '/v.exe', '/pdb:' + out + '/v.pdb',
                                                 '/MAP:' + out + '/v.map', '/verbose']
    env = dict(ENV, LIB=saved['LIB'], PATH=os.path.dirname(link) + os.pathsep + saved['PATH'])
    r = subprocess.run(cmd, cwd=bd, capture_output=True, text=True, env=env, errors='replace')
    if r.returncode:
        sys.exit('relink failed: ' + r.stdout[-2000:])
    return objs, r.stdout


def own_libs(bd):
    """lower-case 'lib(member)' -> object path, for the static libraries tools/liblink.py makes from build objects"""
    d = {}
    for rsp in glob.glob(os.path.join(bd, '*.lib.rsp')):
        for o in open(rsp).read().split():
            o = o.strip('"')
            d[('%s(%s)' % (os.path.basename(rsp)[:-4], os.path.basename(o))).lower()] = os.path.join(bd, o)
    return d


def parse_verbose(txt):
    loaded = []      # (lib path, member basename)
    groups = []      # [(decorated, from)] selected first
    lib = None
    cur = None
    for line in txt.splitlines():
        m = re.match(r'\s+Searching (.+\.lib):', line, re.I)
        if m:
            lib = m.group(1)
            continue
        m = re.match(r'\s+Loaded (\S+?)\((.+)\)\s*$', line)
        if m:
            loaded.append((lib, m.group(2)))
            continue
        if 'Selected symbol' in line:
            cur = []
            groups.append(cur)
            continue
        m = re.search(r'\((\S+)\) from (.+?)\s*$', line) or re.search(r'"(\S+)" from (.+?)\s*$', line)
        if m and cur is not None:
            cur.append((m.group(1), m.group(2)))
            continue
        if line.strip() and 'Replaced symbol' not in line and not line.startswith('        '):
            cur = None
    return loaded, groups


def comdats_of(paths, cwd):
    """path -> [(symbol, secname, size, selection, sectnum, external, nrelocs, checksum)] in section order, for
    every section with a section-definition record (selection 0 = not a COMDAT, 5 = associative).
    A COMDAT with no symbol of its own (static C function) is named after its section (".text")."""
    res = {}
    for i in range(0, len(paths), 40):
        batch = paths[i:i + 40]
        r = subprocess.run(['dumpbin', '/symbols'] + batch, cwd=cwd, capture_output=True, text=True, env=ENV,
                           errors='replace')
        cur = None
        lines = r.stdout.splitlines()
        pend = {}

        def flush():
            for _, pv in sorted(pend.items(), key=lambda kv: kv[1][3]):
                cur.append((pv[0], pv[0], pv[1], pv[2], pv[3], False, pv[4], pv[5]))
            pend.clear()
        for j, line in enumerate(lines):
            m = re.match(r'Dump of file (.+)$', line)
            if m:
                if cur is not None:
                    flush()
                cur = []
                res[os.path.normcase(os.path.normpath(os.path.join(cwd, m.group(1).strip())))] = cur
                continue
            m = re.match(r'[0-9A-F]{3,} [0-9A-F]{8} SECT([0-9A-F]+)\s+\S+(?:\s+\(\))?\s+(Static|External)\s+\|\s+(\S+)',
                         line)
            if not m or cur is None:
                continue
            sect, cls, name = m.group(1), m.group(2), m.group(3)
            nxt = lines[j + 1] if j + 1 < len(lines) else ''
            a = re.search(r'Section length\s+([0-9A-F]+), #relocs\s+([0-9A-F]+),.*checksum\s+([0-9A-F]+)'
                          r'(?:, selection\s+(\d+))?', nxt)
            if cls == 'Static' and a:
                flush()
                sel = int(a.group(4) or 0)
                rec = [name, int(a.group(1), 16), sel, int(sect, 16), int(a.group(2), 16), int(a.group(3), 16)]
                if sel in (0, 5):
                    cur.append((name, name, rec[1], sel, rec[3], False, rec[4], rec[5]))
                else:
                    pend[sect] = rec
                continue
            if sect in pend:
                p = pend.pop(sect)
                cur.append((name, p[0], p[1], p[2], p[3], cls == 'External', p[4], p[5]))
        if cur is not None:
            flush()
    return res


def libmembers(loaded, out):
    """extract each loaded library member (COFF only) -> list of file paths in pull order"""
    lists = {}
    paths = []
    os.makedirs(os.path.join(out, 'libobj'), exist_ok=True)
    for k, (lib, mem) in enumerate(loaded):
        if mem.lower().endswith('.dll'):
            continue
        if lib not in lists:
            r = subprocess.run(['lib', '/nologo', '/list', lib], capture_output=True, text=True, env=ENV,
                               errors='replace')
            lists[lib] = [x.strip() for x in r.stdout.splitlines() if x.strip()]
        full = [x for x in lists[lib] if os.path.basename(x.replace('\\', '/')).lower() == mem.lower()]
        if not full:
            continue
        dst = os.path.join(out, 'libobj', '%04d_%s' % (k, mem))
        if not os.path.exists(dst):
            subprocess.run(['lib', '/nologo', '/extract:' + full[0], '/out:' + dst, lib], capture_output=True,
                           env=ENV)
        if os.path.exists(dst):
            paths.append((dst, '%s(%s)' % (os.path.basename(lib.replace('\\', '/')), mem)))
    return paths


def found_symbols(txt):
    """the 'Found X' symbol that made each library member be pulled, parallel to parse_verbose's `loaded`"""
    out = []
    f = None
    for line in txt.splitlines():
        m = re.match(r'\s+Found (\S+)', line)
        if m:
            f = m.group(1)
        if re.match(r'\s+Loaded (\S+?)\((.+)\)\s*$', line):
            out.append(f)
    return out


_THUNKS = {}


def comdat_thunks(lib):
    """symbol -> (size, nrelocs) of every .text COMDAT of an import library (its thunks, if they are COMDATs)"""
    if lib not in _THUNKS:
        r = subprocess.run(['dumpbin', '/headers', lib], capture_output=True, text=True, env=ENV, errors='replace')
        d = {}
        name = size = nrel = None
        for line in r.stdout.splitlines():
            m = re.match(r'\s*(\S+) name$', line)
            if m:
                name, size, nrel = m.group(1), None, None
                continue
            m = re.match(r'\s*([0-9A-F]+) size of raw data', line)
            if m:
                size = int(m.group(1), 16)
            m = re.match(r'\s*([0-9A-F]+) number of relocations', line)
            if m:
                nrel = int(m.group(1), 16)
            m = re.match(r'\s+Communal; sym= (\S+)', line)
            if m and name == '.text':
                d[m.group(1)] = (size, nrel)
        _THUNKS[lib] = d
    return _THUNKS[lib]


def libtag(lib, mem):
    return ('%s(%s)' % (os.path.basename(lib.replace('\\', '/')), mem)).lower()


def gkey(sym, frm, first):
    """/VERBOSE (symbol, from) -> population id; ??_E (weak alias of ??_G) resolves to ??_G's first copy"""
    t = os.path.basename(frm).lower() if '(' not in frm else frm.lower()
    if sym.startswith('??_E') and sym not in first and '??_G' + sym[4:] in first:
        sym = '??_G' + sym[4:]
        t = first[sym]
    return (sym, t)


def analyze(bd, out, objs=None):
    """relink (optionally with another object list) -> dict of the population, fold rows and inputs"""
    os.makedirs(out, exist_ok=True)
    objs, txt = relink(bd, out.replace('\\', '/'), objs)
    open(os.path.join(out, 'verbose.txt'), 'w').write(txt)
    loaded, groups = parse_verbose(txt)
    found = found_symbols(txt)
    objs = [o for o in objs if o.lower().endswith('.obj')]
    objpaths = [os.path.normcase(os.path.normpath(os.path.join(bd, o))) for o in objs]
    order = [(p, os.path.basename(o).lower()) for p, o in zip(objpaths, objs)]
    extracted = {}
    own = own_libs(bd)
    for tag, pth in own.items():
        extracted[tag] = [os.path.normcase(os.path.normpath(pth))]
    for pth, tag in libmembers([x for x in loaded if libtag(*x) not in own], out):
        extracted.setdefault(tag.lower(), []).append(os.path.normcase(os.path.normpath(pth)))
    thunks = {}
    pulled = set()
    nth = 0
    for k, (lib, mem) in enumerate(loaded):
        tag = libtag(lib, mem)
        if mem.lower().endswith('.dll'):
            sym = found[k][len('__imp_'):] if found[k].startswith('__imp_') else found[k]
            t = comdat_thunks(lib).get(sym)
            if t:
                nth += 1
                tt = '%s#%d' % (tag, nth)
                thunks[tt] = (sym, t[0], t[1])
                order.append((None, tt))
            continue
        if tag in pulled:
            continue
        pulled.add(tag)
        for p in extracted.get(tag, []):
            order.append((p, tag))
    cd = comdats_of([p for p, _ in order if p], bd)
    items = population([(tag, cd.get(p, []) if p else []) for p, tag in order], thunks)
    items = [((it[0][0], it[0][1].split('#')[0]) + it[0][2:],) + it[1:] if it[0][1] in thunks else it
             for it in items]
    count = {}
    first = {}
    for it in items:
        count[it[0][:2]] = count.get(it[0][:2], 0) + 1
        first.setdefault(it[0][0], it[0][1])
    r = rank(items)
    rows = []
    for gi, g in enumerate(groups):
        act = []
        for sym, frm in g:
            k = gkey(sym, frm, first)
            if k not in act:
                act.append(k)
        if len(act) < 2:
            continue
        scorable = all(count.get(k) == 1 for k in act)    # unnamed static C COMDATs repeat inside one object
        pred = sorted(act, key=lambda x: r[x]) if scorable else []
        rows.append((gi, pred, act, scorable))
    with open(os.path.join(out, 'survivors.tsv'), 'w') as f:
        f.write('group\tpredicted\tactual\tmembers\tsurvivor_ok\torder_ok\tall\n')
        for gi, pred, act, sc in rows:
            f.write('%d\t%s\t%s\t%d\t%s\t%s\t%s\n' % (
                gi, ' '.join(pred[0]) if sc else '?', ' '.join(act[0]), len(act),
                int(pred[0] == act[0]) if sc else '-', int(pred == act) if sc else '-',
                ' '.join('%s@%s' % k for k in act)))
    return dict(items=items, rows=rows, order=order, thunks=thunks, cd=cd, groups=groups, objpaths=objpaths,
                extracted=extracted, first=first, count=count, objs=objs)


def main():
    global CRT
    ap = argparse.ArgumentParser()
    ap.add_argument('--build', default=os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build')))
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--crt', choices=('old', 'new'), default=CRT, help='qsort of the MSVCRT the linker runs on')
    ap.add_argument('--report', action='store_true', help='print every mispredicted group')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    CRT = a.crt
    bd = os.path.abspath(a.build)
    R = analyze(bd, os.path.join(bd, 'icfsurv' if CRT == 'new' else 'icfsurv_old'))
    items, rows, objpaths, extracted, thunks = R['items'], R['rows'], R['objpaths'], R['extracted'], R['thunks']
    sc = [x for x in rows if x[3]]
    print('population: %d code sections (%d objects, %d library members, %d COMDAT import thunks, %d funclets); '
          '%d fold groups, %d unscorable' % (len(items), len(objpaths), sum(map(len, extracted.values())),
                                             len(thunks), sum(1 for it in items if it[0][0].startswith('.text$x')),
                                             len(rows), len(rows) - len(sc)))
    print('survivor predicted for %d of %d scorable groups; full member order for %d'
          % (sum(x[1][0] == x[2][0] for x in sc), len(sc), sum(x[1] == x[2] for x in sc)))
    if a.report:
        for gi, pred, act, s in sc:
            if pred != act:
                print('MISS group %d: predicted %s actual %s' % (gi, pred, act))
    return 0


if __name__ == '__main__':
    sys.exit(main())
