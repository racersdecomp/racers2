#!/usr/bin/env python
"""Dashboard datasets for the plan view: roadmap.json and similarity.json.

Run after progress_data.py and progress_history.py (it reads their output). Counts and plan text only.
  roadmap.json     one row per phase of the plan: status, progress 0-100 (or null) and what the number measures.
  similarity.json  written game functions that are not yet byte-identical, by reccmp similarity band.
Runtime coverage comes from notes/progress/runtime.json (rows appended by hand or by tools/rt.sh):
  [{"scenario", "reached", "functions_hooked", "functions_hit", "units_hooked", "units_hit", "time"}]
"""
import csv
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHARED = os.environ.get('LR2_SHARED', ROOT)
OUT = os.path.join(SHARED, 'notes', 'progress')
GAME_END = 0x519E90
BANDS = [(0.99, 1.0, '99% to under 100%'), (0.95, 0.99, '95-99%'), (0.90, 0.95, '90-95%'), (0.80, 0.90, '80-90%'),
         (0.60, 0.80, '60-80%'), (0.0, 0.60, 'under 60%')]



def equiv_names(notes):
    """notes/equiv_full<N>.json names, newest (highest N) first: the scripts use the first that exists"""
    import glob
    found = []
    for p in glob.glob(os.path.join(notes, 'equiv_full*.json')):
        m = re.match(r'equiv_full(\d+)\.json$', os.path.basename(p))
        if m:
            found.append((int(m.group(1)), os.path.basename(p)))
    return [n for _, n in sorted(found, reverse=True)]


def load(name, default=None):
    p = os.path.join(OUT, name)
    return json.load(open(p)) if os.path.exists(p) else default


def main():
    lib = set()
    lp = os.path.join(SHARED, 'notes', 'library_functions.csv')
    if os.path.exists(lp):
        lib = {int(r['address'], 16) for r in csv.DictReader(open(lp))}
    equiv = {}
    for name in equiv_names(os.path.join(SHARED, 'notes')):
        p = os.path.join(SHARED, 'notes', name)
        if os.path.exists(p):
            for e in json.load(open(p))['results']:
                equiv[int(e['address'], 16)] = str(e.get('verdict', '')).upper()
            break
    bands = [{'order': i + 1, 'band': b[2], 'functions': 0, 'tested_equivalent': 0} for i, b in enumerate(BANDS)]
    for e in json.load(open(os.path.join(SHARED, 'notes', 'reccmp.json')))['data']:
        a = int(e['address'], 16)
        m = e.get('matching')
        if e.get('library') or e.get('stub') or a in lib or a >= GAME_END or e.get('type') != 1 or m is None or m >= 1.0:
            continue
        for i, (lo, hi, _) in enumerate(BANDS):
            if lo <= m < hi:
                bands[i]['functions'] += 1
                if equiv.get(a, '').startswith('EQUIV'):
                    bands[i]['tested_equivalent'] += 1
                break
    json.dump(bands, open(os.path.join(OUT, 'similarity.json'), 'w'), indent=1)

    ver = {r['order']: r['functions'] for r in load('verification.json', [])}
    total = sum(ver.values()) or 1
    exact, eq = ver.get(1, 0), ver.get(2, 0)
    written = total - ver.get(6, 0)
    rt = load('runtime.json', [])
    rt = [r for r in rt if r.get('functions_hit') is not None and r.get('functions_hooked')]
    best = max(rt, key=lambda r: r['functions_hit']) if rt else None
    pct = lambda a, b: round(100.0 * a / b, 1) if b else None
    phases = [
        ('Unpack the disc and reproduce the original compiler', 'done', 100.0,
         'Archive format reversed; our build carries the same compiler and runtime build numbers as the game'),
        ('Write every hand-written game function', 'done', 100.0,
         '%d functions written; the %d left are compiler-generated, folded or split pieces that need no source of their own'
         % (written, ver.get(6, 0))),
        ('Check each function against the original', 'active', pct(exact + eq, written),
         'Share of written functions that are byte-identical or tested equivalent under emulation'),
        ('Run our code inside the original game', 'active', pct(best['functions_hit'], best['functions_hooked']) if best else None,
         ('Share of our hooked functions that have actually executed; furthest point so far: %s' % best['reached']) if best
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
    rows = [{'order': i + 1, 'phase': p, 'status': s, 'progress': g, 'measure': m} for i, (p, s, g, m) in enumerate(phases)]
    json.dump(rows, open(os.path.join(OUT, 'roadmap.json'), 'w'), indent=1)
    for r in rows:
        print(r['order'], r['status'], r['progress'], r['phase'])
    for b in bands:
        print(b)


if __name__ == '__main__':
    main()
