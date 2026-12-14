#!/usr/bin/env python
"""Build the dashboard's time-series and verification datasets.

history.json   one row per verified push of origin/main: when, exact matches, functions written
                (FUNCTION-annotated game functions at that commit) and functions still to write.
verification.json  how the game's functions split today: byte-identical, proven equivalent by
                tools/equiv.py, rounding-only, flagged different, not judged, compiler-generated.
Counts and bytes only - no game content. Inputs are local (git history, Ghidra function list, equiv JSON,
notes/reccmp_cache/<sha>.json per-commit reccmp results).
Function set and rules (identical, equivalent, % similar): tools/progress_common.py - the same set every dataset uses.

CHART STEP (dataset note for the dashboard): from 2026-11-21 exact_matches / identical_functions include 198 one-byte
paired thunks (byte-identical atexit destructor thunks our build pairs with the original's; user decision, see
progress_common.thunk_exact). That is the step in the exact-match line on that date, not a burst of new matches.

history.json rows gain, where notes/reccmp_cache/<commit>.json exists (else null):
  similarity_pct        size-weighted mean reccmp similarity over all game-function bytes (nosource = 0)
  identical_bytes_pct   bytes of byte-identical functions / game-function bytes
  identical_bytes       bytes of byte-identical functions
  identical_functions   byte-identical functions by the common rule (exact_matches then also uses it; the ledger's
                        own figure is kept as exact_matches_ledger)
  similarity_comparable false for commits before a1c52b1 (scores then covered only our function's length,
                        not the original's, so they are not comparable with later ones), else true
"""
import bisect
import csv
import glob
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import progress_common

ROOT = progress_common.ROOT
SHARED = progress_common.SHARED
OUT = progress_common.OUT
GAME_END = 0x519E90

# Seed for the ledger notes/progress/ships.json (written by tools/ship.sh; this table is only used to create it).
# (commit, exact game matches verified by the coordinator's clean build at that push)
SEED_PUSHES = [
    ('d2ba7a4', 546), ('4e2c75c', 769), ('fc76273', 1086), ('6645cbe', 1213), ('a0ce98e', 1468),
    ('d958d9a', 2051), ('9939f91', 2545), ('25778c4', 2588), ('1d0acce', 2671), ('942f031', 2672),
    ('66335cc', 2690), ('e662479', 2708), ('8f8ede2', 2710), ('30965ab', 2718), ('bebd2fb', 2723),
]
LEDGER = os.path.join(OUT, 'ships.json')



equiv_names = progress_common.equiv_names


def ensure_ledger():
    """Create the ledger from SEED_PUSHES if it does not exist yet (tools/ship.py calls this too)."""
    if not os.path.exists(LEDGER):
        rows = []
        for c, n in SEED_PUSHES:
            when = subprocess.run(['git', '-C', SHARED, 'show', '-s', '--format=%cI', c], capture_output=True, text=True).stdout.strip()
            rows.append({'time': when, 'commit': c, 'implemented': None, 'annotated': None, 'exact': n, 'ok': True, 'pushed': True, 'regressions': 0})
        os.makedirs(OUT, exist_ok=True)
        json.dump(rows, open(LEDGER, 'w'), indent=1)


def load_pushes():
    """(commit, exact matches) of every pushed, verified ship in the ledger."""
    ensure_ledger()
    rows = json.load(open(LEDGER))
    return [(e['commit'], e['exact']) for e in rows if e.get('ok') and e.get('pushed') and e.get('exact') is not None]


import lr2common  # the shared helpers (sco36)


def git(*a):
    return lr2common.git(*a, cwd=SHARED, check=False)
game_functions = progress_common.game_functions


def comparable(commit):
    """True when the commit contains a1c52b1 (scores over the original's function extent); falls back to None if git cannot tell"""
    r = subprocess.run(['git', '-C', SHARED, 'merge-base', '--is-ancestor', progress_common.ORIG_SIZES_COMMIT, commit])
    return True if r.returncode == 0 else (False if r.returncode == 1 else None)


def cache_scores(commit):
    """{addr: score} from notes/reccmp_cache/<full sha>.json, or None when this commit has no cached result"""
    full = git('rev-parse', '--verify', '-q', commit + '^{commit}').strip() or commit
    p = os.path.join(SHARED, 'notes', 'reccmp_cache', full + '.json')
    if not os.path.exists(p):
        g = glob.glob(os.path.join(SHARED, 'notes', 'reccmp_cache', commit + '*.json'))
        if not g:
            return None
        p = g[0]
    s = progress_common.load_scores(p)
    return s or None


def annotated(ref, kinds=('FUNCTION',)):
    out = git('grep', '-hoE', '(%s): LEGORACERS2 0x[0-9a-f]+' % '|'.join(kinds), ref, '--', 'src')
    return {int(m, 16) for m in re.findall(r'0x[0-9a-f]+', out)}


def main():
    os.makedirs(OUT, exist_ok=True)
    fns = game_functions()
    total = len(fns)
    total_bytes = sum(fns.values())
    hist = []
    PUSHES = load_pushes()
    try:
        prev = {r['commit']: r for r in json.load(open(os.path.join(OUT, 'history.json')))}
    except Exception:
        prev = {}
    for commit, exact in PUSHES:
        when = git('show', '-s', '--format=%cI', commit).strip()
        if not when:
            continue
        done = annotated(commit, ('FUNCTION', 'SYNTHETIC')) & set(fns)
        written_bytes = sum(fns[a] for a in done)
        hist.append({
            'time': when, 'commit': commit, 'exact_matches': exact,
            'functions_written': len(done), 'functions_to_write': total - len(done),
            'bytes_written': written_bytes, 'bytes_to_write': total_bytes - written_bytes,
            'pct_written_bytes': round(100.0 * written_bytes / total_bytes, 1),
            'similarity_pct': None, 'identical_bytes_pct': None, 'identical_bytes': None, 'identical_functions': None,
            'similarity_comparable': comparable(commit),
        })
        old = prev.get(commit)
        if old and old.get('similarity_pct') is not None and old.get('game_bytes') == total_bytes and not os.environ.get('LR2_HISTORY_FULL'):
            t = old   # already computed for this game-function set: skip reloading the large cache JSON
            hist[-1]['exact_matches_ledger'] = old.get('exact_matches_ledger', exact)
            hist[-1]['game_bytes'] = total_bytes
            hist[-1].update({k: t[k] for k in ('similarity_pct', 'identical_bytes_pct', 'identical_bytes', 'identical_functions')})
            hist[-1]['exact_matches'] = t['identical_functions']
            continue
        sc = cache_scores(commit)
        if sc is not None:
            hist[-1]['game_bytes'] = total_bytes
            t = progress_common.tally(fns, sc)
            hist[-1].update({k: t[k] for k in ('similarity_pct', 'identical_bytes_pct', 'identical_bytes', 'identical_functions')})
            hist[-1]['exact_matches_ledger'] = exact
            hist[-1]['exact_matches'] = t['identical_functions']
    # Today's sets. 'Written' = has a FUNCTION/SYNTHETIC annotation OR byte-matches today (a folded twin or split piece
    # that matches is covered by source without an annotation of its own). The rest needs no source of its own.
    # The six verification groups below partition the game-function set: they sum to `total`.
    scores = progress_common.current_scores()
    exact_now = {a for a in fns if scores.get(a, 0.0) >= 1.0}
    exact = len(exact_now)                      # same rule and set as summary.json and treemap.json
    scored = {a for a in fns if scores.get(a) is not None}   # reccmp scored it = some source claims it
    written_set = exact_now | scored    # same rule as summary.json's functions_written_with_source (tally)
    nosource = set(fns) - written_set
    # Burndown towards the real goal: functions in today's written set not yet byte-identical at each push.
    # A push's written count is at least its byte-identical count (matching pieces count as written).
    target = len(written_set)
    for r in hist:
        r['functions_to_match'] = max(0, target - r['exact_matches'])
        r['functions_written'] = min(target, max(r['functions_written'], r['exact_matches']))
        r['functions_to_write'] = total - r['functions_written']
    json.dump(hist, open(os.path.join(OUT, 'history.json'), 'w'), indent=1)

    eq = {}
    verdicts, _ = progress_common.equiv_verdicts()
    for a, v in verdicts.items():
        if a in fns and a not in exact_now:     # a function that matches byte-for-byte today counts once, as exact
            eq[a] = v
    sel = lambda pred: [a for a, v in eq.items() if pred(v)]
    eq_l = sel(lambda v: v.startswith('EQUIV'))
    rd_l = sel(lambda v: v.startswith('ROUND') or v.startswith('NAN'))
    df_l = sel(lambda v: v.startswith('DIFF'))
    sk_l = sel(lambda v: v.startswith('SKIP'))
    # a verdict only counts for a written function (one on a no-source piece is ignored)
    eq_l, rd_l, df_l, sk_l = ([a for a in l if a in written_set] for l in (eq_l, rd_l, df_l, sk_l))
    equivalent, rounding, different, skipped = len(eq_l), len(rd_l), len(df_l), len(sk_l)
    judged = set(eq_l) | set(rd_l) | set(df_l) | set(sk_l)
    other_l = [a for a in written_set if a not in exact_now and a not in judged]
    other_written = len(other_l)
    by_ = lambda l: sum(fns[a] for a in l)
    exact_b = by_(exact_now)
    other_b = by_(other_l)
    ver = [
        {'order': 1, 'status': 'Byte-identical', 'functions': exact, 'bytes': exact_b},
        {'order': 2, 'status': 'Tested equivalent', 'functions': equivalent, 'bytes': by_(eq_l)},
        {'order': 3, 'status': 'Rounding or NaN only', 'functions': rounding, 'bytes': by_(rd_l)},
        {'order': 4, 'status': 'Flagged different, under triage', 'functions': different, 'bytes': by_(df_l)},
        {'order': 5, 'status': 'Written, not yet judged', 'functions': skipped + other_written, 'bytes': by_(sk_l) + other_b},
        {'order': 6, 'status': 'Compiler-generated, folded or split', 'functions': len(nosource), 'bytes': by_(nosource)},
    ]
    assert sum(r['functions'] for r in ver) == total, [r['functions'] for r in ver]
    for r in ver:
        r['share_pct'] = round(100.0 * r['functions'] / total, 1)
        r['bytes_pct'] = round(100.0 * r['bytes'] / total_bytes, 1)
    json.dump(ver, open(os.path.join(OUT, 'verification.json'), 'w'), indent=1)
    print('history rows', len(hist), '| total game functions (non-thunk)', total)
    for r in hist:
        print(r['time'][:16], r['commit'], r['exact_matches'], r['functions_written'], r['functions_to_write'], r['pct_written_bytes'])
    for r in ver:
        print(r)


if __name__ == '__main__':
    main()
