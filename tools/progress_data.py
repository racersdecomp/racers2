"""Build the JSON files behind the progress dashboard.

Reads local analysis output (ghidra_out/functions.csv, notes/exe_strings.txt, notes/filelist.txt)
and the reccmp report (notes/reccmp.json, written by
`reccmp-reccmp --target LEGORACERS2 --json ../notes/reccmp.json --silent` from build/). Writes notes/progress/*.json.

Function set and rules (identical / equivalent / % similar): see tools/progress_common.py. summary.json
functions_matched and code_bytes_matched count identical functions of that set (no thunks, no library rows), so they
agree with treemap.json and verification.json. functions_found/functions_game/functions_library keep their older
meaning (all Ghidra functions; all non-library functions incl. thunks; library code).

usage: python tools/progress_data.py      (env LR2_PROGRESS_OUT redirects the output directory)
"""
import collections, csv, datetime, json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import progress_common

ROOT = progress_common.SHARED  # inputs live in the shared checkout
OUT = progress_common.OUT      # outputs: notes/progress, or $LR2_PROGRESS_OUT
TEXT_START, TEXT_SIZE = 0x401000, 0x12da08
REGION = 0x10000
LIB_START = 0x519e90  # first CRT function; game code is below this

# Hand-maintained. status: done | active | blocked | todo
MILESTONES = [
    ('Rip and unpack the disc', 'done', 'ISO extracted; installer, movies and music identified'),
    ('Identify the target binary', 'done', 'Unprotected Visual C++ 6.0 build, static CRT and D3DX8, no debug info or RTTI'),
    ('Reverse the GAMEDATA.GTC archive', 'done', 'Decompressor ported from the exe; every file extracts and sizes match the index'),
    ('Ghidra project and first-pass decompilation', 'done', 'Auto-analysis plus raw C export of every function found'),
    ('Obtain Visual C++ 6.0 and the DirectX 8.0 SDK', 'done', 'Portable VC6 plus the DX 8.0 SDK; the SDK libraries match the exe exactly'),
    ('CMake and reccmp scaffold', 'done', 'Builds with NMake; tools/cmp.sh rebuilds and compares against the original'),
    ('First byte-matching function', 'done', 'The archive decompressor at 0x4e7bb0'),
    ('Recover functions Ghidra missed', 'done', 'Function coverage of the code section went from 72% to 94%; 463 vtables catalogued'),
    ('Separate library code from game code', 'done', 'About 550 CRT and D3DX functions identified; game code ends at 0x519e90'),
    ('Match the file system and memory layer', 'done', 'cFile, cFileCat, chunk cache, memory manager, name strings, object list'),
    ('Reproduce the original toolchain', 'done', 'VC6 SP5: our build carries the same compiler and CRT build numbers as the game'),
    ('Parallel workflow', 'done', 'Workers in their own worktrees and branches; a dedicated integrator merges behind a verified full build'),
    ('Application object and DirectShow base classes', 'done', 'cLR2App, plus the statically linked DirectShow library compiled from SDK source'),
    ('Engine units and game code', 'done', 'Every hand-written game function is written: 5374 of them; the other 132 are compiler-generated, folded or split pieces that need no source of their own'),
    ('Decompile WinMain', 'done', 'The real entry point replaces the placeholder; the rebuilt exe starts on its own'),
    ('Run a build made only from our source', 'done', 'The rebuilt exe boots to the main menu and runs a scripted arcade race, compared frame by frame with the original'),
    ('Byte-match the remaining functions', 'active', '{IDENT} of {GAME} game functions are byte-identical; {NOTYET} are not yet. A per-function census of the differences shows most are instruction order, floating-point order or a few extra instructions; register choice is a small class, and 147 functions were a single difference away. From 2026-11-21 the exact count includes 198 one-byte paired thunks, which is the step in the history chart'),
    ('Compiler research', 'active', 'Worked out so far: the instruction scheduler, register tie-breaks, how identifier names decide the layout of uninitialised data, and the counter behind hidden static-initialisation guards. These feed the last functions and the naming pass'),
    ('Apply original identifier names', 'active', 'Dry run in progress: placeholder names are paired with original identifiers by kind (globals, types, functions, virtuals, members) and every match that moves is measured before anything is applied. A change shown to be correct is kept even where it costs a match elsewhere, so the exact count can dip during this pass'),
]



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
    os.makedirs(OUT, exist_ok=True)
    gdir = 'ghidra_out2' if os.path.exists(os.path.join(ROOT, 'ghidra_out2', 'functions.csv')) else 'ghidra_out'
    funcs = list(csv.DictReader(open(os.path.join(ROOT, gdir, 'functions.csv'))))
    for f in funcs:
        f['addr'] = int(f['address'], 16); f['size'] = int(f['size'])
    # Library code: everything from the start of the CRT onwards (CRT, D3DX, unwind funclets),
    # plus anything tools/libmatch.py attributed to a library below that (none expected).
    libaddrs = set()
    lp = os.path.join(ROOT, 'notes', 'library_functions.csv')
    if os.path.exists(lp):
        libaddrs = {int(r['address'], 16) for r in csv.DictReader(open(lp)) if r.get('match') in ('exact', 'near')}
    GAME_OPERATORS = {0x4a4190, 0x4a41b0}  # the game's own operator new/delete, named by libmatch
    library = [f for f in funcs if f['addr'] >= LIB_START or (f['addr'] in libaddrs and f['addr'] not in GAME_OPERATORS)]
    libset = {f['addr'] for f in library}
    game = [f for f in funcs if f['addr'] not in libset]
    # The canonical game-function set and identical/equivalent rules live in progress_common (see its docstring).
    gfns = progress_common.game_functions()
    scores = progress_common.current_scores()
    verdicts, _ = progress_common.equiv_verdicts()
    st = progress_common.classify(gfns, scores, verdicts)
    matched = [f for f in funcs if st.get(f['addr']) == 'identical']
    matched_addrs = {f['addr'] for f in matched}
    equiv_addrs = {a for a, k in st.items() if k == 'equivalent'}
    tl = progress_common.tally(gfns, scores, st)
    missing = progress_common.missing_functions(gfns, scores)
    fitted = progress_common.fitted_forms()

    strings = [l[9:].rstrip('\n') for l in open(os.path.join(ROOT, 'notes', 'exe_strings.txt'), encoding='utf-8')]
    classes = sorted({s for s in strings if re.fullmatch(r'c[A-Z][A-Za-z0-9]+', s)})

    files = []
    for l in open(os.path.join(ROOT, 'notes', 'filelist.txt')):
        off, size, name = l.rstrip('\n').split(None, 2)
        files.append((name, int(size)))

    covered = sum(f['size'] for f in funcs)
    summary = [{
        'updated': datetime.datetime.now(datetime.UTC).strftime('%Y-%m-%dT%H:%M:%SZ'),
        'functions_found': len(funcs),
        'functions_matched': len(matched),
        'functions_library': len(library),
        'functions_game': len(game),
        'game_code_bytes': sum(f['size'] for f in game),
        'code_bytes': TEXT_SIZE,
        'code_bytes_in_functions': covered,
        'code_bytes_matched': sum(f['size'] for f in matched),
        # canonical game-function set (progress_common): functions_matched / code_bytes_matched above use it too
        'game_set_functions': len(gfns),
        'game_set_bytes': tl['game_bytes'],
        'bytes_identical': tl['identical_bytes'],
        'bytes_equivalent': tl['equivalent_bytes'],
        'bytes_written': tl['written_bytes'],
        'functions_equivalent': tl['equivalent_functions'],
        'functions_written_with_source': tl['written_functions'],
        'similarity_pct': tl['similarity_pct'],
        'similarity_with_equivalent_pct': tl['similarity_with_equivalent_pct'],
        'identical_pct': tl['identical_bytes_pct'],
        'equivalent_pct': tl['equivalent_bytes_pct'],
        'functions_missing': len(missing),
        'bytes_missing': sum(missing.values()),
        'missing_functions': ['0x%06x' % a for a in sorted(missing)],
        'fitted_forms': sum(fitted.values()),
        'fitted_forms_detail': fitted,
        'class_names': len(classes),
        'asset_files': len(files),
        'asset_bytes': sum(s for _, s in files),
    }]

    regions = []
    by = collections.defaultdict(list)
    for f in funcs:
        by[f['addr'] // REGION].append(f)
    for r in sorted(by):
        lo = max(r * REGION, TEXT_START); hi = min((r + 1) * REGION, TEXT_START + TEXT_SIZE)
        infn = sum(f['size'] for f in by[r])
        regions.append({
            'region': f'{r * REGION:06X}',
            'functions': len(by[r]),
            'bytes': hi - lo,
            'bytes_in_functions': min(infn, hi - lo),
            'bytes_unassigned': max(hi - lo - infn, 0),
            'bytes_library': sum(f['size'] for f in by[r] if f['addr'] in libset),
            'bytes_matched': sum(f['size'] for f in by[r] if f['addr'] in matched_addrs),
            'bytes_equivalent': sum(f['size'] for f in by[r] if f['addr'] in equiv_addrs),
        })
        rg = {a: gfns[a] for a in (f['addr'] for f in by[r]) if a in gfns}
        regions[-1].update({k: v for k, v in progress_common.tally(rg, scores, st).items()
                            if k in ('game_bytes', 'identical_bytes', 'written_bytes', 'similarity_pct')})
        regions[-1]['equivalent_bytes'] = regions[-1]['bytes_equivalent']

    kinds = {'MIP': 'Textures (.MIP)', 'MD2': 'Models (.MD2)', 'AIF': 'Sounds (.AIF)', 'BCD': 'Brick data (.BCD)',
             'TXT': 'Scripts and config (.TXT)', 'BSA': 'Animations (.BSA)', 'BSB': 'Animations (.BSB)',
             'TDF': 'Terrain (.TDF)', 'WRL': 'Worlds (.WRL)', 'CCD': 'Car builds (.CCD)'}
    agg = collections.defaultdict(lambda: [0, 0])
    for name, size in files:
        base = name.rsplit('\\', 1)[-1]
        ext = base.rsplit('.', 1)[-1] if '.' in base else ''
        k = kinds.get(ext, 'Other')
        agg[k][0] += 1; agg[k][1] += size
    assets = [{'kind': k, 'files': v[0], 'bytes': v[1]} for k, v in sorted(agg.items(), key=lambda kv: -kv[1][1])]

    # counts in milestone text are computed (tl) so they cannot go stale; the text is public: counts and wording only
    mcounts = {'{IDENT}': str(tl['identical_functions']), '{GAME}': str(len(gfns)),
               '{NOTYET}': str(len(gfns) - tl['identical_functions'])}
    def mtext(t):
        for k, v in mcounts.items():
            t = t.replace(k, v)
        return t
    milestones = [{'order': i + 1, 'milestone': m, 'status': s, 'detail': mtext(d)} for i, (m, s, d) in enumerate(MILESTONES)]

    for name, rows in (('summary', summary), ('regions', regions), ('assets', assets), ('milestones', milestones)):
        with open(os.path.join(OUT, name + '.json'), 'w') as fh:
            json.dump(rows, fh, indent=1)
    print(json.dumps(summary[0], indent=1)); print(len(regions), 'regions;', assets)


if __name__ == '__main__':
    main()
