#!/usr/bin/env python
"""Dashboard datasets for the plan view: roadmap.json and similarity.json.

Run after progress_data.py and progress_history.py (it reads their output). Counts, bytes and plan text only. Function set and rules: tools/progress_common.py.
  Each similarity band row also has bytes / tested_equivalent_bytes; each roadmap row has progress_bytes (null when the
  phase is not a function share).
  roadmap.json     one row per phase of the plan: status, progress 0-100 (or null) and what the number measures.
  similarity.json  written game functions that are not yet byte-identical, by reccmp similarity band.
Runtime coverage comes from notes/progress/runtime.json (rows appended by hand or by tools/rt.sh):
  [{"scenario", "reached", "functions_hooked", "functions_hit", "units_hooked", "units_hit", "time"}]
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import progress_common

SHARED = progress_common.SHARED
OUT = progress_common.OUT
GAME_END = 0x519E90
BANDS = [(0.99, 1.0, '99% to under 100%'), (0.95, 0.99, '95% to under 99%'), (0.90, 0.95, '90% to under 95%'), (0.80, 0.90, '80% to under 90%'),
         (0.60, 0.80, '60% to under 80%'), (0.0, 0.60, 'under 60%')]



def load(name, default=None):
    p = os.path.join(OUT, name)
    return json.load(open(p)) if os.path.exists(p) else default


def union_coverage():
    """Number of distinct hooked functions that ran in any stored passing scenario run, or None when none are stored."""
    d = os.path.join(SHARED, 'build-hook', 'rtcov')
    hit = set()
    found = False
    for f in sorted(os.listdir(d)) if os.path.isdir(d) else []:
        if not f.endswith('.json'):
            continue
        try:
            rec = json.load(open(os.path.join(d, f)))
        except ValueError:
            continue
        if rec.get('verdict') == 'pass':
            found = True
            hit.update(rec.get('hits', {}))
    return len(hit) if found else None


def main():
    os.makedirs(OUT, exist_ok=True)
    fns = progress_common.game_functions()          # the same function set as every other dataset
    scores = progress_common.current_scores()
    equiv, _ = progress_common.equiv_verdicts()
    bands = [{'order': i + 1, 'band': b[2], 'functions': 0, 'tested_equivalent': 0, 'bytes': 0, 'tested_equivalent_bytes': 0}
             for i, b in enumerate(BANDS)]
    for a, size in fns.items():
        m = scores.get(a)
        if m is None or m >= 1.0:
            continue
        for i, (lo, hi, _) in enumerate(BANDS):
            if lo <= m < hi:
                bands[i]['functions'] += 1
                bands[i]['bytes'] += size
                if equiv.get(a, '').startswith('EQUIV'):
                    bands[i]['tested_equivalent'] += 1
                    bands[i]['tested_equivalent_bytes'] += size
                break
    json.dump(bands, open(os.path.join(OUT, 'similarity.json'), 'w'), indent=1)

    vrows = load('verification.json', [])
    ver = {r['order']: r['functions'] for r in vrows}
    verb = {r['order']: r.get('bytes', 0) or 0 for r in vrows}
    totalb = sum(verb.values()) or 1
    writtenb = totalb - verb.get(6, 0)
    total = sum(ver.values()) or 1
    exact, eq = ver.get(1, 0), ver.get(2, 0)
    written = total - ver.get(6, 0)
    rt = load('runtime.json', [])
    rt = [r for r in rt if r.get('functions_hit') is not None and r.get('functions_hooked')]
    best = max(rt, key=lambda r: r['functions_hit']) if rt else None
    # The row shows UNION coverage: functions that ran in at least one scenario (stored hit sets, one per scenario, newest
    # passing run each) over the hooked count. The best single scenario (runtime.json) is the fallback and a lower bound.
    union_hit = union_coverage()
    hooked = max((r['functions_hooked'] for r in rt), default=0)
    pct = lambda a, b: round(100.0 * a / b, 1) if b else None
    phases = [
        ('Unpack the disc and reproduce the original compiler', 'done', 100.0,
         'Archive format reversed; our build carries the same compiler and runtime build numbers as the game'),
        ('Write every hand-written game function', 'done', 100.0,
         '%d functions written; the %d left are compiler-generated, folded or split pieces that need no source of their own'
         % (written, ver.get(6, 0))),
        ('Check each function against the original', 'active', pct(exact + eq, written),
         'Share of written functions that are byte-identical or tested equivalent under emulation'),
        ('Run our code inside the original game', 'active',
         pct(union_hit, hooked) if union_hit and hooked else (pct(best['functions_hit'], best['functions_hooked']) if best else None),
         'Share of our hooked functions that have executed in at least one of the test runs (all runs combined); '
         'the single run that reached the most code is lower' if union_hit and hooked
         else 'Our functions swapped into the running game; share that have actually executed'),
        ('Boot a build made only from our source', 'done', 100.0,
         'The rebuilt exe runs on its own: window, intro, main menu and a scripted arcade race, compared frame by frame with the original'),
        ('Every function byte-identical', 'active', pct(exact, total),
         'Share of all game functions whose compiled bytes equal the original'),
        ('Clarity pass that keeps the match', 'todo', None,
         'Meaningful names, folders and comments; every change re-checked against the byte match'),
        ('Separate modern codebase', 'todo', None,
         'A fork for clean-up or a port, and for changes such as widescreen and network play'),
    ]
    # progress by code size, only for the phases whose progress is a function share (phases 3 and 6)
    PB = {3: pct(verb.get(1, 0) + verb.get(2, 0), writtenb), 6: pct(verb.get(1, 0), totalb)}
    rows = [{'order': i + 1, 'phase': p, 'status': s, 'progress': g, 'progress_bytes': PB.get(i + 1), 'measure': m} for i, (p, s, g, m) in enumerate(phases)]
    json.dump(rows, open(os.path.join(OUT, 'roadmap.json'), 'w'), indent=1)
    for r in rows:
        print(r['order'], r['status'], r['progress'], r['phase'])
    for b in bands:
        print(b)


if __name__ == '__main__':
    main()
