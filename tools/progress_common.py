"""Shared definitions for the dashboard data generators (progress_data/history/plan/treemap).

THE FUNCTION SET ("game functions"): every row of ghidra_out3/functions.csv (ghidra_out2 if out3 is absent; the two
differ only in import-thunk names) with address in 0x401000 .. 0x519e90 (exclusive), thunk == false, size > 0, and
no row in notes/library_functions.csv (any match kind). Everything on the dashboard that counts or sizes "game
functions" uses exactly this set. A split tail is not a row of its own: when Ghidra cut one function in several
contiguous rows and tools/orig_sizes.csv gives the first row the sum of their sizes (the extent reccmp compares), the
later rows are folded into the first (fold_split_tails); the byte total does not change.

THE RULES (per game function; reccmp results come from the `data` list of a reccmp JSON, entries of type 1, after
tools/reccmp_noise.normalize lifts known false drops):
  has source   an entry exists with a numeric `matching` and no `stub` flag. Otherwise the function is "nosource".
  identical    has source and matching == 1.0
  equivalent   has source, not identical, and the newest notes/equiv_full<N>.json judges it EQUIV*
  written      has source, neither of the above
  nosource     scores 0 in the similarity figure.

DEFINITIONS the dashboard page may quote
  % similar              = 100 * sum(size * score) / sum(size) over all game functions, where score is the reccmp
                           similarity (0..1) of the function and 0 when it has no source. Size is the function's
                           size in the ORIGINAL exe. Tested-equivalent functions keep their reccmp score.
  % identical by bytes   = 100 * bytes of identical functions / bytes of all game functions.
  % tested equivalent by bytes = 100 * bytes of equivalent functions (identical ones excluded) / bytes of all game functions.
Scores recorded before commit a1c52b1 (reccmp-project.yml gains tools/orig_sizes.csv) compared over OUR function's
length, so history rows before it carry similarity_comparable: false.

All inputs are optional-tolerant: a missing file or field is treated as "nothing there".
"""
import csv
import glob
import json
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SHARED = os.environ.get('LR2_SHARED') or ROOT
OUT = os.environ.get('LR2_PROGRESS_OUT') or os.path.join(SHARED, 'notes', 'progress')
GAME_START, GAME_END = 0x401000, 0x519E90
ORIG_SIZES_COMMIT = 'a1c52b1'   # first commit whose reccmp scores cover the full original extent


def equiv_names(notes):
    """notes/equiv_full<N>.json names, newest (highest N) first: the scripts use the first that exists"""
    found = []
    for p in glob.glob(os.path.join(notes, 'equiv_full*.json')):
        m = re.match(r'equiv_full(\d+)\.json$', os.path.basename(p))
        if m:
            found.append((int(m.group(1)), os.path.basename(p)))
    return [n for _, n in sorted(found, reverse=True)]


def ghidra_csv():
    for d in ('ghidra_out3', 'ghidra_out2', 'ghidra_out'):
        p = os.path.join(SHARED, d, 'functions.csv')
        if os.path.exists(p):
            return p
    raise FileNotFoundError('no ghidra_out*/functions.csv')


def all_functions():
    """every Ghidra function: {addr: (size, is_thunk)}"""
    out = {}
    for r in csv.DictReader(open(ghidra_csv())):
        out[int(r['address'], 16)] = (int(r['size']), r['thunk'] == 'true')
    return out


def library_addrs():
    p = os.path.join(SHARED, 'notes', 'library_functions.csv')
    if not os.path.exists(p):
        return set()
    return {int(r['address'], 16) for r in csv.DictReader(open(p))}


def game_functions():
    """{addr: size} of the game-function set (see module docstring)"""
    return fold_split_tails(game_rows(), orig_extents())


def game_rows():
    """{addr: size} of the Ghidra rows the game-function set is built from, split tails still separate"""
    lib = library_addrs()
    return {a: s for a, (s, t) in all_functions().items()
            if GAME_START <= a < GAME_END and not t and s > 0 and a not in lib}


def split_tails():
    """{tail addr: head addr} for the rows game_functions folds away (for code that walks the Ghidra rows)"""
    rows = game_rows()
    heads = fold_split_tails(rows, orig_extents())
    return {t: max(a for a in heads if a < t) for t in rows if t not in heads}


def orig_extents():
    """{addr: size} of tools/orig_sizes.csv, the original extents reccmp compares over ({} when absent)"""
    p = os.path.join(HERE, 'orig_sizes.csv')
    if not os.path.exists(p):
        return {}
    return {int(r['address'], 16): int(r['size']) for r in csv.DictReader(open(p))}


def fold_split_tails(fns, extents):
    """{addr: size} with every split tail added to its head: the rows that follow the head without a gap and add up
    to exactly the head's original extent. Anything else is left as it is."""
    out = dict(fns)
    for a in sorted(fns):
        want = extents.get(a, 0)
        if a not in out or out[a] >= want:
            continue
        total, tails = out[a], []
        while total < want and a + total in out:
            tails.append(a + total)
            total += out[a + total]
        if tails and total == want:
            out[a] = total
            for t in tails:
                del out[t]
    return out


def scores_from_entries(data):
    """reccmp `data` list -> {addr: similarity 0..1} for entries that have source (type 1, numeric matching, no stub)"""
    try:
        import reccmp_noise
        data = reccmp_noise.normalize(data)
    except Exception:
        pass
    out = {}
    for e in data or []:
        m = e.get('matching')
        if e.get('type', 1) != 1 or e.get('stub') or not isinstance(m, (int, float)):
            continue
        try:
            out[int(e['address'], 16)] = float(m)
        except (KeyError, ValueError, TypeError):
            continue
    return out


def load_scores(path):
    try:
        return scores_from_entries(json.load(open(path)).get('data'))
    except Exception:
        return {}


def thunk_exact(path=None):
    """{addr: 1.0} for the byte-identical atexit destructor thunks our build pairs (user decision 2026-11-21: they
    count as exact matches). notes/reccmp_thunks.txt is the build's staticpairs_thunks.txt ("hexaddr size" lines,
    written by tools/staticpairs.py, copied next to notes/reccmp.json by tools/ship.py). Only addresses that are game
    functions of the same size count; unpaired or different thunks stay nosource."""
    path = path or os.path.join(SHARED, 'notes', 'reccmp_thunks.txt')
    if not os.path.exists(path):
        return {}
    fns = all_functions()
    out = {}
    for ln in open(path):
        p = ln.split()
        if len(p) == 2:
            a, sz = int(p[0], 16), int(p[1])
            if a in fns and fns[a][0] == sz and not fns[a][1] and GAME_START <= a < GAME_END:
                out[a] = 1.0
    return out


def current_scores():
    sc = load_scores(os.path.join(SHARED, 'notes', 'reccmp.json'))
    for a, v in thunk_exact().items():
        sc.setdefault(a, v)
    return sc


def equiv_verdicts():
    """{addr: VERDICT upper-case} from the newest equiv_full<N>.json ({} when none)"""
    notes = os.path.join(SHARED, 'notes')
    for name in equiv_names(notes):
        p = os.path.join(notes, name)
        if not os.path.exists(p):
            continue
        raw = json.load(open(p))
        rows = raw.get('functions', raw.get('results', raw)) if isinstance(raw, dict) else raw
        if isinstance(rows, dict):
            rows = [dict(v, address=k) for k, v in rows.items()]
        out = {}
        for r in rows:
            a = r.get('address', r.get('addr'))
            a = int(a, 16) if isinstance(a, str) else a
            if a is not None:
                out[a] = str(r.get('verdict', r.get('status', ''))).upper()
        return out, name
    return {}, None


# Missing originals the source cannot annotate (compiler-generated, no marker): the cLegoCar adjustor thunk.
MISSING_UNANNOTATED = (0x445bc0,)


def missing_functions(fns, scores, root=None):
    """{addr: size}: original game functions our build should contain and does not (plan_1213b decision 7): the source
    of this tree annotates the address (FUNCTION / SYNTHETIC / TEMPLATE) or it is in MISSING_UNANNOTATED, and the
    comparison has no counterpart. They are not in any percentage of the written code, so they are reported apart."""
    import lr2ann
    ann = {a for _, _, kind, a, _ in lr2ann.scan([os.path.join(root or ROOT, 'src')])
           if kind in ('FUNCTION', 'SYNTHETIC', 'TEMPLATE')}
    ann.update(MISSING_UNANNOTATED)
    return {a: s for a, s in fns.items() if a in ann and a not in scores}


def fitted_forms(root=None):
    """Counts of source forms chosen to fit the bytes (plan_1214 decision 5), from the running tree's src/ and tools/:
    pad_calls (FUN_inline_Pad* calls), dead_debug_blocks (match-only DEAD-DEBUG-PAD), header_pads (UNIT-COUNT-PAD),
    fitted_helpers (rows of tools/helperfit.tsv), unsure_forms (UNSURE-FORM)."""
    root = root or ROOT
    n = dict.fromkeys(('pad_calls', 'dead_debug_blocks', 'header_pads', 'fitted_helpers', 'unsure_forms'), 0)
    for p in glob.glob(os.path.join(root, 'src', '*.cpp')) + glob.glob(os.path.join(root, 'src', '*.h')):
        for line in open(p, encoding='utf-8', errors='replace'):
            code, _, comment = line.partition('//')
            n['pad_calls'] += len(re.findall(r'(?<!void )\bFUN_inline_Pad\w*\s*\(', code))
            comment = comment.strip()
            n['dead_debug_blocks'] += comment.startswith('match-only DEAD-DEBUG-PAD')
            n['header_pads'] += comment.startswith('UNIT-COUNT-PAD')
            n['unsure_forms'] += comment.startswith('UNSURE-FORM')
    tsv = os.path.join(root, 'tools', 'helperfit.tsv')
    if os.path.exists(tsv):
        n['fitted_helpers'] = sum(1 for l in open(tsv, encoding='utf-8') if l.strip() and not l.startswith('#'))
    return n


def classify(fns, scores, verdicts):
    """{addr: 'identical'|'equivalent'|'written'|'nosource'} for every game function"""
    st = {}
    for a in fns:
        if a not in scores:
            st[a] = 'nosource'
        elif scores[a] >= 1.0:
            st[a] = 'identical'
        elif verdicts.get(a, '').startswith('EQUIV'):
            st[a] = 'equivalent'
        else:
            st[a] = 'written'
    return st


def tally(fns, scores, st=None):
    """headline numbers for a set of game functions (fns {addr: size}) under scores (and optional status map)"""
    tot = sum(fns.values()) or 1
    sim = sum(s * scores.get(a, 0.0) for a, s in fns.items())
    ident = sum(s for a, s in fns.items() if scores.get(a, 0.0) >= 1.0)
    out = {'game_bytes': sum(fns.values()), 'identical_bytes': ident,
           'similarity_pct': round(100.0 * sim / tot, 2), 'identical_bytes_pct': round(100.0 * ident / tot, 2),
           'identical_functions': sum(1 for a in fns if scores.get(a, 0.0) >= 1.0),
           'written_functions': sum(1 for a in fns if a in scores),
           'written_bytes': sum(s for a, s in fns.items() if a in scores)}
    if st is not None:
        eq = sum(s for a, s in fns.items() if st[a] == 'equivalent')
        out['equivalent_bytes'] = eq
        out['equivalent_functions'] = sum(1 for a in fns if st[a] == 'equivalent')
        out['equivalent_bytes_pct'] = round(100.0 * eq / tot, 2)
        # similarity with tested-equivalent functions counted as 1.0
        out['similarity_with_equivalent_pct'] = round(100.0 * (sim + sum(s * (1 - scores[a]) for a, s in fns.items()
                                                      if st[a] == 'equivalent')) / tot, 2)
    return out


def pct(a, b, nd=1):
    return round(100.0 * a / b, nd) if b else None
