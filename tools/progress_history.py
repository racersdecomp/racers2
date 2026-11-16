#!/usr/bin/env python
"""Build the dashboard's time-series and verification datasets.

history.json   one row per verified push of origin/main: when, exact matches, functions written
                (FUNCTION-annotated game functions at that commit) and functions still to write.
verification.json  how the game's functions split today: byte-identical, proven equivalent by
                tools/equiv.py, rounding-only, flagged different, not judged, compiler-generated.
Counts only - no game content. Inputs are local (git history, Ghidra function list, equiv JSON).
"""
import bisect
import csv
import json
import os
import re
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHARED = os.environ.get('LR2_SHARED', ROOT)
OUT = os.path.join(SHARED, 'notes', 'progress')
GAME_END = 0x519E90

# Seed for the ledger notes/progress/ships.json (written by tools/ship.sh; this table is only used to create it).
# (commit, exact game matches verified by the coordinator's clean build at that push)
SEED_PUSHES = [
    ('d2ba7a4', 546), ('4e2c75c', 769), ('fc76273', 1086), ('6645cbe', 1213), ('a0ce98e', 1468),
    ('d958d9a', 2051), ('9939f91', 2545), ('25778c4', 2588), ('1d0acce', 2671), ('942f031', 2672),
    ('66335cc', 2690), ('e662479', 2708), ('8f8ede2', 2710), ('30965ab', 2718), ('bebd2fb', 2723),
]
LEDGER = os.path.join(OUT, 'ships.json')



def equiv_names(notes):
    """notes/equiv_full<N>.json names, newest (highest N) first: the scripts use the first that exists"""
    import glob
    found = []
    for p in glob.glob(os.path.join(notes, 'equiv_full*.json')):
        m = re.match(r'equiv_full(\d+)\.json$', os.path.basename(p))
        if m:
            found.append((int(m.group(1)), os.path.basename(p)))
    return [n for _, n in sorted(found, reverse=True)]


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


def git(*a):
    return subprocess.run(['git', '-C', SHARED] + list(a), capture_output=True, text=True).stdout


def game_functions():
    lib = set()
    lp = os.path.join(SHARED, 'notes', 'library_functions.csv')
    if os.path.exists(lp):
        lib = {int(r['address'], 16) for r in csv.DictReader(open(lp))}
    fns = {}
    for r in csv.DictReader(open(os.path.join(SHARED, 'ghidra_out2', 'functions.csv'))):
        a = int(r['address'], 16)
        if 0x401000 <= a < GAME_END and r['thunk'] != 'true' and a not in lib:
            fns[a] = int(r['size'])
    return fns


def annotated(ref, kinds=('FUNCTION',)):
    out = git('grep', '-hoE', '(%s): LEGORACERS2 0x[0-9a-f]+' % '|'.join(kinds), ref, '--', 'src')
    return {int(m, 16) for m in re.findall(r'0x[0-9a-f]+', out)}


def main():
    fns = game_functions()
    total = len(fns)
    total_bytes = sum(fns.values())
    hist = []
    PUSHES = load_pushes()
    for commit, exact in PUSHES:
        when = git('show', '-s', '--format=%cI', commit).strip()
        if not when:
            continue
        done = annotated(commit) & set(fns)
        written_bytes = sum(fns[a] for a in done)
        hist.append({
            'time': when, 'commit': commit, 'exact_matches': exact,
            'functions_written': len(done), 'functions_to_write': total - len(done),
            'bytes_written': written_bytes, 'bytes_to_write': total_bytes - written_bytes,
            'pct_written_bytes': round(100.0 * written_bytes / total_bytes, 1),
        })
    # Burndown towards the real goal: hand-written functions (the latest written count) not yet byte-identical.
    target = hist[-1]['functions_written'] if hist else 0
    for r in hist:
        r['functions_to_match'] = max(0, target - r['exact_matches'])
    json.dump(hist, open(os.path.join(OUT, 'history.json'), 'w'), indent=1)

    # verification split, today
    head = PUSHES[-1]
    exact = head[1]
    eq = {}
    exact_now = set()
    rc = os.path.join(SHARED, 'notes', 'reccmp.json')
    if os.path.exists(rc):
        import reccmp_noise
        for e in reccmp_noise.normalize(json.load(open(rc))['data']):
            if e.get('matching') == 1.0 and not e.get('stub'):
                exact_now.add(int(e['address'], 16))
    for name in equiv_names(os.path.join(SHARED, 'notes')):
        p = os.path.join(SHARED, 'notes', name)
        if os.path.exists(p):
            raw = json.load(open(p))
            rows = raw.get('functions', raw.get('results', raw)) if isinstance(raw, dict) else raw
            if isinstance(rows, dict):
                rows = [dict(v, address=k) for k, v in rows.items()]
            for r in rows:
                a = r.get('address', r.get('addr'))
                a = int(a, 16) if isinstance(a, str) else a
                v = str(r.get('verdict', r.get('status', ''))).upper()
                if a in fns and a not in exact_now:   # a function that matches byte-for-byte today counts once, as exact
                    eq[a] = v
            break
    count = lambda pred: sum(1 for v in eq.values() if pred(v))
    equivalent = count(lambda v: v.startswith('EQUIV'))
    rounding = count(lambda v: v.startswith('ROUND') or v.startswith('NAN'))
    different = count(lambda v: v.startswith('DIFF'))
    skipped = count(lambda v: v.startswith('SKIP'))
    written_now = hist[-1]['functions_written'] if hist else 0
    other_written = max(0, written_now - exact - equivalent - rounding - different - skipped)
    ver = [
        {'order': 1, 'status': 'Byte-identical', 'functions': exact},
        {'order': 2, 'status': 'Tested equivalent', 'functions': equivalent},
        {'order': 3, 'status': 'Rounding or NaN only', 'functions': rounding},
        {'order': 4, 'status': 'Flagged different, under triage', 'functions': different},
        {'order': 5, 'status': 'Written, not yet judged', 'functions': skipped + other_written},
        {'order': 6, 'status': 'Compiler-generated, folded or split', 'functions': total - written_now},
    ]
    for r in ver:
        r['share_pct'] = round(100.0 * r['functions'] / total, 1)
    json.dump(ver, open(os.path.join(OUT, 'verification.json'), 'w'), indent=1)
    print('history rows', len(hist), '| total game functions (non-thunk)', total)
    for r in hist:
        print(r['time'][:16], r['commit'], r['exact_matches'], r['functions_written'], r['functions_to_write'], r['pct_written_bytes'])
    for r in ver:
        print(r)


if __name__ == '__main__':
    main()
