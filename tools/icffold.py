#!/usr/bin/env python
"""Attribution of linker-folded functions (identical COMDAT folding, /OPT:ICF) for reccmp.

The original and our build both fold identical inline / template / compiler-generated functions into one body
(docs/toolchain/building.md "COMDAT folding"). reccmp pairs ONE original address with ONE recomp address, through
the annotation's source lines; after folding only the copy that survived (the "survivor") still has lines in the
PDB, so an annotation sitting on a folded-away copy resolves to nothing, and an original shared body that nobody
annotated can never be paired - every vtable slot and call that points at it then counts as a mismatch.

reccmp's supported fix is the FOLDED option: `// FUNCTION: LEGORACERS2 0x403910 FOLDED` may appear on any number
of functions; those that were folded away resolve silently to nothing, the survivor resolves to the shared body.
This tool finds where such an annotation is needed:

  1. pairs every vtable slot of the vtables reccmp matched (orig target A, our target R);
  2. keeps the A -> R pairs where R carries most of A's slots (and A most of R's): our body for A;
  3. reports A when its reccmp entry is missing or paired with another address, together with the
     survivor's source line at R (PDB line table) - that is where the FOLDED annotation goes.

usage: icffold.py [--build DIR] [--apply] [--min-slots N]
  --apply  inserts `// FUNCTION: LEGORACERS2 0xA FOLDED` above each survivor (src/*.h|*.cpp only, never
           stubs_auto.cpp) and adds FOLDED to the existing annotations of the same address, so that reccmp
           keeps all of them.  Re-run after the next build: the survivor can change when code changes.
Exit status 0; the report goes to stdout.  Needs <build>/reccmp.json, LEGORacers2.exe/.pdb from tools/cmp.sh."""
import argparse
import collections
import csv
import json
import os
import re
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHARED = os.environ.get('LR2_SHARED', ROOT)
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import lr2ann  # noqa: E402

ORIG_EXE = os.path.join(SHARED, 'iso', 'install', 'LEGO Racers 2.exe')
VTCSV = os.path.join(SHARED, 'ghidra_out2', 'vtables.csv')
CVDUMP = os.path.join(SHARED, '.venv', 'Lib', 'site-packages', 'reccmp', 'bin', 'cvdump.exe')


def image(path):
    import pefile
    pe = pefile.PE(path, fast_load=True)
    return pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase


def pdb_lines(pdb):
    """recomp address of each line block start -> (path, first line)"""
    out = subprocess.run([CVDUMP, '-l', pdb], capture_output=True, text=True, errors='replace').stdout
    res = {}
    cur = None
    head = re.compile(r'^\s+(\S.*?) \((?:None|\w+)\), 0001:([0-9A-F]{8})-')
    for line in out.splitlines():
        m = head.match(line)
        if m:
            cur = (m.group(1), int(m.group(2), 16) + 0x401000)
            continue
        if cur and re.match(r'^\s+\d+ [0-9A-F]{8}', line):
            ln = int(line.split()[0])
            res.setdefault(cur[1], (cur[0], ln))
            cur = None
    return res


def read_map(path):
    """function symbol -> address (public symbols; statics keyed with their object)"""
    res = {}
    stat = False
    for line in open(path, errors='replace'):
        if 'Static symbols' in line:
            stat = True
        m = re.match(r'\s*0001:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s+f\b.*?(\S+)\s*$', line)
        if m:
            res[(m.group(1), m.group(3)) if stat else m.group(1)] = int(m.group(2), 16)
    return res


def fold_members(bd):
    """ICF address -> [(source path, line)] of every function the linker folded there, from a /OPT:NOICF relink."""
    out = os.path.abspath(os.path.join(bd, 'icffold-noicf'))  # the link runs with cwd=bd
    os.makedirs(out, exist_ok=True)
    mk = open(os.path.join(bd, 'CMakeFiles', 'lr2.dir', 'build.make'), errors='replace').read()
    m = re.search(r'LINK\.EXE /nologo @(\S+objects1\.rsp) @<<\s*\n(.*?)\n<<', mk, re.S)
    args = m.group(2).split()
    keep = [x for x in args if not re.match(r'(?i)/(out|implib|pdb|opt|map)\b', x)]
    exe = os.path.join(out, 'noicf.exe')
    cmd = ['link', '/nologo', '@' + m.group(1)] + keep + ['/out:' + exe, '/pdb:' + os.path.join(out, 'noicf.pdb'),
                                                         '/OPT:REF', '/OPT:NOICF', '/MAP:' + os.path.join(out, 'noicf.map')]
    r = subprocess.run(cmd, cwd=bd, capture_output=True, text=True)
    if r.returncode:
        sys.exit('relink failed: ' + r.stdout[-2000:])
    icf = read_map(os.path.join(bd, 'LEGORacers2.map'))
    noicf = read_map(os.path.join(out, 'noicf.map'))
    lines = pdb_lines(os.path.join(out, 'noicf.pdb'))
    res = collections.defaultdict(list)
    for sym, addr in icf.items():
        src = lines.get(noicf.get(sym))
        if src:
            res[addr].append((os.path.normpath(os.path.join(bd, src[0])), src[1]))
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--build', default=os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build')))
    ap.add_argument('--apply', action='store_true')
    ap.add_argument('--min-slots', type=int, default=2)
    ap.add_argument('--members', action='store_true',
                    help='annotate every member of each fold group, not only the survivor: relinks the objects of the build '
                         'with /OPT:NOICF into <build>/icffold-noicf to find the source line of each folded copy')
    a = ap.parse_args()
    bd = a.build
    data = json.load(open(os.path.join(bd, 'reccmp.json')))['data']
    funcs = {int(e['address'], 16): e for e in data if e.get('type') == 1}
    oi, ob = image(ORIG_EXE)
    ri, rb = image(os.path.join(bd, 'LEGORacers2.exe'))
    nslots = {int(r['address'], 16): int(r['slots']) for r in csv.DictReader(open(VTCSV))}
    a2r = collections.defaultdict(collections.Counter)
    r2a = collections.defaultdict(collections.Counter)
    for e in data:
        if e.get('type') != 5 or not e.get('recomp'):
            continue
        oa, ra = int(e['address'], 16), int(e['recomp'], 16)
        for i in range(nslots.get(oa, 0)):
            A = struct.unpack_from('<I', oi, oa - ob + 4 * i)[0]
            R = struct.unpack_from('<I', ri, ra - rb + 4 * i)[0]
            if 0x401000 <= A < 0x519e90:
                a2r[A][R] += 1
                r2a[R][A] += 1
    lines = pdb_lines(os.path.join(bd, 'LEGORacers2.pdb'))
    nsym = collections.Counter()   # recomp address -> number of function symbols the linker put there
    for line in open(os.path.join(bd, 'LEGORacers2.map'), errors='replace'):
        m = re.match(r'\s*0001:[0-9a-f]+\s+\S+\s+([0-9a-f]{8})\s+f\b', line)
        if m:
            nsym[int(m.group(1), 16)] += 1
    members = {}
    if a.members:
        members = fold_members(bd)
    anns = collections.defaultdict(list)
    for p, n, kind, addr, rest in lr2ann.scan([os.path.join(ROOT, 'src'), os.path.join(ROOT, 'third_party')]):
        if kind in ('FUNCTION', 'STUB', 'SYNTHETIC', 'TEMPLATE', 'LIBRARY'):
            anns[addr].append((p, n, kind, rest))
    todo = []
    multi = []
    for A, rc in sorted(a2r.items()):
        R, n = rc.most_common(1)[0]
        if n < a.min_slots or r2a[R].most_common(1)[0][0] != A:
            continue
        if len(rc) > 1:
            multi.append((A, rc))
        e = funcs.get(A)
        if e and e.get('recomp') and int(e['recomp'], 16) == R:
            continue
        src = lines.get(R)
        todo.append((A, R, n, e, src))
    print('original bodies paired with one of our bodies through vtable slots: %d' % len(todo))
    edits = collections.defaultdict(list)   # path -> [(line, A)]
    for A, R, n, e, src in todo:
        state = 'unannotated' if not e else ('no recomp' if not e.get('recomp') else 'paired with %s' % e['recomp'])
        where = '%s:%d' % (os.path.normpath(os.path.join(bd, src[0])), src[1]) if src else 'no line info at R'
        print('  0x%x -> 0x%x (%d slots) %s; survivor %s; annotated at %s' % (
            A, R, n, state, where, ', '.join('%s:%d %s' % (os.path.relpath(p, ROOT), ln, k) for p, ln, k, _ in anns.get(A, [])) or '-'))
        # Only where reccmp has no pairing for A (an existing pairing is kept) and R is a fold group in our link.
        if src and (not e or not e.get('recomp')) and nsym.get(R, 0) >= 2:
            path = os.path.normpath(os.path.join(bd, src[0]))
            if os.path.basename(path) != 'stubs_auto.cpp' and path.startswith(os.path.join(ROOT, 'src')):
                edits[path].append((src[1], A))
            for mpath, mline in members.get(R, ()):
                if os.path.basename(mpath) != 'stubs_auto.cpp' and mpath.startswith(os.path.join(ROOT, 'src')):
                    edits[mpath].append((mline, A))
    # Fold groups that already carry ONE annotated address on some member (e.g. sVec2::sVec2 0x409190, not in any
    # vtable): every other member gets it too, so the pairing survives whichever copy the linker keeps.
    if members:
        at = {}
        for d in (1, 2):   # the PDB line of a function is its head (n + 1) or the `{` below it (n + 2)
            for A, lst in anns.items():
                for p, n, kind, rest in lst:
                    if kind == 'FUNCTION':
                        at.setdefault((os.path.normcase(p), n + d), A)
        mixed = 0
        for R, mem in members.items():
            if len(mem) < 2:
                continue
            got = {at[(os.path.normcase(p), ln)] for p, ln in mem if (os.path.normcase(p), ln) in at}
            if len(got) > 1:
                mixed += 1
                print('  fold group 0x%x carries several annotated addresses (we fold what the original kept apart): %s'
                      % (R, ' '.join('0x%x' % x for x in sorted(got))))
            elif len(got) == 1:
                A = got.pop()
                if set(r2a.get(R, ())) - {A}:
                    # vtables say the original points some of these copies elsewhere: we over-fold, leave it
                    print('  fold group 0x%x (annotated 0x%x) also serves original %s: not propagated' % (
                        R, A, ' '.join('0x%x' % x for x in sorted(set(r2a[R]) - {A}))))
                    continue
                for mpath, mline in mem:
                    if os.path.basename(mpath) != 'stubs_auto.cpp' and mpath.startswith(os.path.join(ROOT, 'src')):
                        edits[mpath].append((mline, A))
    if multi:
        print('original bodies served by several of our bodies (out-of-line copies that the original had inline; '
              'make them inline so they fold): %d' % len(multi))
        for A, rc in multi[:40]:
            print('  0x%x: %s' % (A, ' '.join('0x%x:%d' % kv for kv in rc.most_common())))
    if not a.apply:
        return 0
    pdb_time = os.path.getmtime(os.path.join(bd, 'LEGORacers2.pdb'))
    stale = [p for p in lr2ann.source_files([os.path.join(ROOT, 'src')]) if os.path.getmtime(p) > pdb_time]
    if stale:
        sys.exit('--apply: %d source file(s) changed after the last build (%s ...): the PDB line numbers are stale. '
                 'Run tools/cmp.sh first.' % (len(stale), os.path.relpath(stale[0], ROOT)))
    # existing annotations of the same addresses get FOLDED, so reccmp keeps all of them
    fold_addrs = {A for v in edits.values() for _, A in v}
    for A in fold_addrs:
        for p, n, kind, rest in anns.get(A, []):
            if kind == 'FUNCTION' and 'FOLDED' not in rest.upper():
                edits.setdefault(p, [])
                edits[p].append((-n, A))   # negative: mark the existing annotation line n
    for path, ops in edits.items():
        raw = open(path, 'rb').read()
        crlf = b'\r\n' in raw
        text = raw.decode('latin-1').replace('\r\n', '\n').split('\n')
        for ln, A in sorted(ops, key=lambda x: -abs(x[0])):
            if ln < 0:
                i = -ln - 1
                text[i] = re.sub(r'(LEGORACERS2 0x[0-9a-fA-F]+)\s*$', r'\1 FOLDED', text[i])
                continue
            i = ln - 1
            if text[i].strip().startswith('{') and i > 0 and '(' in text[i - 1]:
                i -= 1   # the PDB names the `{` line of a multi-line definition: annotate its head
            prev = text[i - 1] if i > 0 else ''
            if re.search(r'// (FUNCTION|STUB|SYNTHETIC|TEMPLATE|LIBRARY): LEGORACERS2 0x', prev):
                continue   # already annotated (this address, or another one: then left to a human)
            if '(' not in text[i] or text[i].lstrip().startswith(('{', '//', ':')):
                print('  skipped %s:%d (not a function head: %s)' % (os.path.relpath(path, ROOT), ln, text[i].strip()[:60]))
                continue
            indent = re.match(r'\s*', text[i]).group(0)
            text.insert(i, '%s// FUNCTION: LEGORACERS2 0x%x FOLDED' % (indent, A))
        out = '\n'.join(text)
        if crlf:
            out = out.replace('\n', '\r\n')
        if out.encode('latin-1') == raw:
            continue   # perfB: nothing to change -> do not touch the file (an mtime bump recompiles every includer and reruns reccmp)
        open(path, 'wb').write(out.encode('latin-1'))
        print('edited', os.path.relpath(path, ROOT), len(ops))
    return 0


if __name__ == '__main__':
    sys.exit(main())
