#!/usr/bin/env python
"""Dashboard dataset for the code treemap: one row per game function (thunks and library code excluded).

Columns: unit (start address of the compilation unit the function sits in), addr, size (bytes in the original),
status (identical | equivalent | written | nosource) and score (reccmp similarity 0-100, null when there is none).
Addresses, sizes and scores only - no names and no game content. Output: notes/progress/treemap.json.
"""
import bisect
import csv
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHARED = os.environ.get('LR2_SHARED', ROOT)
OUT = os.path.join(SHARED, 'notes', 'progress')
GAME_END = 0x519E90



def equiv_names(notes):
    """notes/equiv_full<N>.json names, newest (highest N) first: the scripts use the first that exists"""
    import glob
    found = []
    for p in glob.glob(os.path.join(notes, 'equiv_full*.json')):
        m = re.match(r'equiv_full(\d+)\.json$', os.path.basename(p))
        if m:
            found.append((int(m.group(1)), os.path.basename(p)))
    return [n for _, n in sorted(found, reverse=True)]


def main():
    lib = set()
    lp = os.path.join(SHARED, 'notes', 'library_functions.csv')
    if os.path.exists(lp):
        lib = {int(r['address'], 16) for r in csv.DictReader(open(lp))}
    starts = sorted(int(l.split()[0], 16) for l in open(os.path.join(SHARED, 'notes', 'unit_starts.txt')))
    score, exact = {}, set()
    for e in json.load(open(os.path.join(SHARED, 'notes', 'reccmp.json')))['data']:
        a = int(e['address'], 16)
        m = e.get('matching')
        if e.get('type') != 1 or e.get('stub') or m is None:
            continue
        score[a] = m
        if m == 1.0:   # exact only, the same rule as the headline count
            exact.add(a)
    equiv = set()
    for name in equiv_names(os.path.join(SHARED, 'notes')):
        p = os.path.join(SHARED, 'notes', name)
        if os.path.exists(p):
            for e in json.load(open(p))['results']:
                if str(e.get('verdict', '')).upper().startswith('EQUIV'):
                    equiv.add(int(e['address'], 16))
            break
    rows = []
    for r in csv.DictReader(open(os.path.join(SHARED, 'ghidra_out2', 'functions.csv'))):
        a, size = int(r['address'], 16), int(r['size'])
        if not (0x401000 <= a < GAME_END) or r['thunk'] == 'true' or a in lib or size <= 0:
            continue
        i = bisect.bisect_right(starts, a) - 1
        unit = starts[i] if i >= 0 else 0x401000
        if a in exact:
            st = 'identical'
        elif a in score and a in equiv:
            st = 'equivalent'
        elif a in score:
            st = 'written'
        else:
            st = 'nosource'
        rows.append({'unit': '%06X' % unit, 'addr': '%06X' % a, 'size': size, 'status': st,
                     'score': round(score[a] * 100, 1) if a in score else None})
    json.dump(rows, open(os.path.join(OUT, 'treemap.json'), 'w'), separators=(',', ':'))
    by = {}
    for r in rows:
        by[r['status']] = by.get(r['status'], 0) + 1
    print(len(rows), 'functions in', len({r['unit'] for r in rows}), 'units', by,
          'bytes identical %.1f%%' % (100.0 * sum(r['size'] for r in rows if r['status'] == 'identical') / sum(r['size'] for r in rows)))


if __name__ == '__main__':
    main()
