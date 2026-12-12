#!/usr/bin/env python
"""Unit-level dependency graph of the original exe, for sequencing decompilation work.

For every compilation unit (notes/unit_starts.txt) this finds which other units it depends on:
  * direct calls / tail jumps into another unit's functions,
  * references to vtables whose slots point into another unit (class use and inheritance).
It then reports, per unit, how much of each dependency already exists in a given git ref (annotated
FUNCTION, not STUB), and prints a suggested order: units whose dependencies are mostly available first.

usage: python tools/unit_deps.py [--ref integration] [--extra-ref w/ci-game ...] [--out notes/unit_deps.txt]
Inputs are local-only (the original exe, Ghidra exports, notes); nothing here is game content.
"""
import argparse
import bisect
import collections
import csv
import os
import re
import struct
import subprocess

import capstone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHARED = os.environ.get('LR2_SHARED', ROOT)
EXE = os.path.join(SHARED, 'iso', 'install', 'LEGO Racers 2.exe')
BASE = 0x400000
GAME_END = 0x519E90
# Linker-folded trivial bodies: everything calls them, so they say nothing about dependencies.
FOLDED = {0x4038D0, 0x403900, 0x403910, 0x403920, 0x403930, 0x4038E0, 0x4038F0, 0x40EC90, 0x479030, 0x409190, 0x4BCEF0}


def annotated(ref, kinds):
    pat = '(%s): LEGORACERS2 0x[0-9a-f]+' % '|'.join(kinds)
    out = subprocess.run(['git', '-C', SHARED, 'grep', '-hoE', pat, ref, '--', 'src', 'third_party'],
                         capture_output=True, text=True).stdout
    return {int(m, 16) for m in re.findall(r'0x[0-9a-f]+', out)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--ref', default='integration')
    ap.add_argument('--extra-ref', action='append', default=[])
    ap.add_argument('--out', default=os.path.join(SHARED, 'notes', 'unit_deps.txt'))
    args = ap.parse_args()

    data = open(EXE, 'rb').read()
    starts = sorted(int(l.split()[0], 16) for l in open(os.path.join(SHARED, 'notes', 'unit_starts.txt')))
    funcs = []
    for r in csv.DictReader(open(os.path.join(SHARED, 'ghidra_out2', 'functions.csv'))):
        a = int(r['address'], 16)
        if 0x401000 <= a < GAME_END:
            funcs.append((a, int(r['size']), r['thunk'] == 'true'))
    funcs.sort()
    fstarts = [f[0] for f in funcs]
    fset = set(fstarts)
    lib = set()
    lp = os.path.join(SHARED, 'notes', 'library_functions.csv')
    if os.path.exists(lp):
        lib = {int(r['address'], 16) for r in csv.DictReader(open(lp))}

    def unit_of(a):
        i = bisect.bisect_right(starts, a) - 1
        return starts[i] if i >= 0 else None

    # vtable address -> set of units its slots point into
    vt = {}
    for r in csv.DictReader(open(os.path.join(SHARED, 'ghidra_out2', 'vtables.csv'))):
        slots = [int(x, 16) for x in r['functions'].split(';') if x]
        vt[int(r['address'], 16)] = {unit_of(s) for s in slots if s not in FOLDED and s < GAME_END and s not in lib}

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = False
    deps = collections.defaultdict(collections.Counter)   # unit -> Counter(dep unit -> edge count)
    imm = re.compile(r'0x[0-9a-f]{6}')
    for a, size, thunk in funcs:
        if a in lib:
            continue
        u = unit_of(a)
        code = data[a - BASE:a - BASE + size]
        for ins in md.disasm(code, a):
            if ins.mnemonic in ('call', 'jmp') and ins.op_str.startswith('0x'):
                t = int(ins.op_str, 16)
                if t in fset and t not in FOLDED and t not in lib:
                    v = unit_of(t)
                    if v is not None and v != u:
                        deps[u][v] += 1
            elif ins.mnemonic in ('mov', 'push'):
                for m in imm.findall(ins.op_str):
                    t = int(m, 16)
                    if t in vt:
                        for v in vt[t]:
                            if v is not None and v != u:
                                deps[u][v] += 1

    per_unit = collections.defaultdict(list)
    for a, size, thunk in funcs:
        if not thunk and a not in lib:
            per_unit[unit_of(a)].append((a, size))

    have = annotated(args.ref, ['FUNCTION'])
    extra = {r: annotated(r, ['FUNCTION']) for r in args.extra_ref}

    def cover(u, s):
        fs = per_unit.get(u, [])
        return (sum(1 for a, _ in fs if a in s) / len(fs)) if fs else 1.0

    rows = []
    for u in starts:
        fs = per_unit.get(u, [])
        if not fs:
            continue
        own = cover(u, have)
        d = deps[u]
        tot = sum(d.values()) or 1
        ready = sum(n for v, n in d.items() if cover(v, have) >= 0.5) / tot
        missing = sorted(((n, v) for v, n in d.items() if cover(v, have) < 0.5), reverse=True)
        best_extra = ''
        if missing and extra:
            score = {r: sum(n for n, v in missing if cover(v, s) >= 0.5) for r, s in extra.items()}
            r = max(score, key=score.get)
            if score[r]:
                best_extra = '%s(+%d%%)' % (r, 100 * score[r] // tot)
        rows.append((u, len(fs), sum(s for _, s in fs), own, ready, missing, best_extra))

    with open(args.out, 'w') as f:
        f.write('# unit deps vs %s. own=share of the unit\'s functions implemented there; ready=share of its outgoing\n' % args.ref)
        f.write('# references whose target unit is at least half implemented; missing=top unimplemented dependency units (refs).\n')
        f.write('# Sorted: least-finished units first, then by readiness (do ready ones first).\n')
        for u, n, b, own, ready, missing, be in sorted(rows, key=lambda r: (r[3] >= 0.8, -r[4], -r[2])):
            ms = ' '.join('0x%06x(%d)' % (v, c) for c, v in missing[:5])
            f.write('0x%06x funcs=%-3d bytes=%-6d own=%3d%% ready=%3d%% %s missing: %s\n' % (u, n, b, own * 100, ready * 100, be, ms))
    todo = [r for r in rows if r[3] < 0.8]
    print('%d units, %d not yet 80%% implemented in %s' % (len(rows), len(todo), args.ref))
    for lo, hi in ((0.8, 1.01), (0.5, 0.8), (0.0, 0.5)):
        sel = [r for r in todo if lo <= r[4] < hi]
        print('  ready %3d-%3d%%: %3d units, %5d functions, %7d bytes' % (lo * 100, min(hi, 1) * 100, len(sel), sum(r[1] for r in sel), sum(r[2] for r in sel)))
    # most-depended-on unfinished units: finishing these unblocks the most
    need = collections.Counter()
    for r in todo:
        for c, v in r[5]:
            need[v] += 1
    print('most-needed unfinished units (number of unfinished units that reference them):')
    for v, c in need.most_common(12):
        print('  0x%06x needed by %d units (own %d%%)' % (v, c, cover(v, have) * 100))


if __name__ == '__main__':
    main()
