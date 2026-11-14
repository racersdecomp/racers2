"""Build the JSON files behind the progress dashboard.

Reads local analysis output (ghidra_out/functions.csv, notes/exe_strings.txt, notes/filelist.txt)
and the reccmp report (notes/reccmp.json, written by
`reccmp-reccmp --target LEGORACERS2 --json ../notes/reccmp.json --silent` from build/). Writes notes/progress/*.json.

usage: python tools/progress_data.py
"""
import collections, csv, datetime, json, os, re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'notes', 'progress')
TEXT_START, TEXT_SIZE = 0x401000, 0x12da08
REGION = 0x10000

# Hand-maintained. status: done | active | blocked | todo
MILESTONES = [
    ('Rip and unpack the disc', 'done', 'ISO extracted; installer, movies and music identified'),
    ('Identify the target binary', 'done', 'Unprotected Visual C++ 6.0 build, static CRT and D3DX8, no debug info or RTTI'),
    ('Reverse the GAMEDATA.GTC archive', 'done', 'Decompressor ported from the exe; every file extracts and sizes match the index'),
    ('Ghidra project and first-pass decompilation', 'done', 'Auto-analysis plus raw C export of every function found'),
    ('Obtain Visual C++ 6.0 and the DirectX 8.0 SDK', 'done', 'Portable VC6 (original release, build 8168) and the DX 8.0 SDK; the SDK libraries match the exe exactly'),
    ('CMake and reccmp scaffold', 'done', 'Builds with NMake; tools/cmp.sh rebuilds and compares against the original'),
    ('First byte-matching function', 'done', 'The archive decompressor at 0x4e7bb0'),
    ('Recover functions Ghidra missed', 'todo', 'Part of the code section is not yet assigned to any function'),
    ('Name classes and functions from strings', 'todo', 'Allocator tags and object-factory class names are the main naming aid'),
    ('Separate library code from game code', 'todo', 'CRT and D3DX8 can now be identified from the original libraries'),
    ('Service-pack compiler', 'todo', 'The game was built with a later VC6 build than the one in use; needed if functions refuse to match'),
    ('Match the file system layer (cFileCat)', 'todo', 'Natural next target: it calls the decompressor already matched'),
]


def main():
    os.makedirs(OUT, exist_ok=True)
    funcs = list(csv.DictReader(open(os.path.join(ROOT, 'ghidra_out', 'functions.csv'))))
    for f in funcs:
        f['addr'] = int(f['address'], 16); f['size'] = int(f['size'])
    library = [f for f in funcs if not f['name'].startswith(('FUN_', 'thunk_FUN_', 'Unwind@', 'entry'))]
    matched = []
    rc = os.path.join(ROOT, 'notes', 'reccmp.json')
    if os.path.exists(rc):
        by_addr = {f['addr']: f for f in funcs}
        for e in json.load(open(rc))['data']:
            f = by_addr.get(int(e['address'], 16))
            if f and e.get('matching') == 1.0 and not e.get('stub'):
                matched.append(f)
    matched_addrs = {f['addr'] for f in matched}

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
        'code_bytes': TEXT_SIZE,
        'code_bytes_in_functions': covered,
        'code_bytes_matched': sum(f['size'] for f in matched),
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
            'bytes_matched': sum(f['size'] for f in by[r] if f['addr'] in matched_addrs),
        })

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

    milestones = [{'order': i + 1, 'milestone': m, 'status': s, 'detail': d} for i, (m, s, d) in enumerate(MILESTONES)]

    for name, rows in (('summary', summary), ('regions', regions), ('assets', assets), ('milestones', milestones)):
        with open(os.path.join(OUT, name + '.json'), 'w') as fh:
            json.dump(rows, fh, indent=1)
    print(json.dumps(summary[0], indent=1)); print(len(regions), 'regions;', assets)


if __name__ == '__main__':
    main()
