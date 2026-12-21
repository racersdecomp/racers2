#!/usr/bin/env python
"""Dashboard dataset for the code treemap: one row per game function (thunks and library code excluded).

Columns: unit (start address of the compilation unit the function sits in), addr, size (bytes in the original),
status (identical | equivalent | written | nosource) and score (reccmp similarity 0-100, null when there is none).
Addresses, sizes and scores only - no names and no game content. Output: notes/progress/treemap.json.
Function set and rules: tools/progress_common.py (the same set and 'identical' rule as every other dataset).
score is null exactly for status nosource; every other row carries the reccmp similarity 0-100.
"""
import bisect
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import progress_common

SHARED = progress_common.SHARED
OUT = progress_common.OUT


def main():
    if not os.path.exists(os.path.join(SHARED, 'notes', 'unit_starts.txt')): raise SystemExit('progress_treemap.py: needs ' + os.path.join(SHARED, 'notes', 'unit_starts.txt') + ' (local notes data, not in the repo)')
    starts = sorted(int(l.split()[0], 16) for l in open(os.path.join(SHARED, 'notes', 'unit_starts.txt')))
    fns = progress_common.game_functions()
    scores = progress_common.current_scores()
    verdicts, _ = progress_common.equiv_verdicts()
    st = progress_common.classify(fns, scores, verdicts)
    rows = []
    for a in sorted(fns):
        i = bisect.bisect_right(starts, a) - 1
        unit = starts[i] if i >= 0 else 0x401000
        rows.append({'unit': '%06X' % unit, 'addr': '%06X' % a, 'size': fns[a], 'status': st[a],
                     'score': round(scores[a] * 100, 1) if a in scores else None})
    os.makedirs(OUT, exist_ok=True)
    json.dump(rows, open(os.path.join(OUT, 'treemap.json'), 'w'), separators=(',', ':'))
    by = {}
    for r in rows:
        by[r['status']] = by.get(r['status'], 0) + 1
    print(len(rows), 'functions in', len({r['unit'] for r in rows}), 'units', by,
          'bytes identical %.1f%%' % (100.0 * sum(r['size'] for r in rows if r['status'] == 'identical') / sum(r['size'] for r in rows)))


if __name__ == '__main__':
    main()
