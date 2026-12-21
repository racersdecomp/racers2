"""Build the JSON files behind the progress dashboard.

Reads local analysis output (ghidra_out/functions.csv, notes/exe_strings.txt, notes/filelist.txt)
and the reccmp report (written by
`reccmp-reccmp --target LEGORACERS2 --json ../notes/reccmp.json --silent` from build/). Writes notes/progress/*.json.

Function set and rules (identical / equivalent / % similar): see tools/progress_common.py. summary.json
functions_matched and code_bytes_matched count identical functions of that set (no thunks, no library rows), so they
agree with treemap.json and verification.json. functions_found/functions_game/functions_library keep their older
meaning (all Ghidra functions; all non-library functions incl. thunks; library code).

usage: python tools/progress_data.py [--closure | --register [--md] | --parked [--check]]      (env LR2_PROGRESS_OUT redirects the output directory)
"""
import collections, csv, datetime, json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import progress_common
import lr2paths

ROOT = progress_common.SHARED  # inputs live in the shared checkout
OUT = progress_common.OUT      # outputs: notes/progress, or $LR2_PROGRESS_OUT
TEXT_START, TEXT_SIZE = 0x401000, 0x12da08
REGION = 0x10000
LIB_START = 0x519e90  # first CRT function; game code is below this

# Hand-maintained. status: done | active | blocked | todo
# The page is PUBLIC: plain words and counts, no file, class or function names, no addresses (progress_extra.py docstring).
MILESTONES = [
    ('Rip and unpack the disc', 'done', 'Disc image extracted; installer, movies and music identified'),
    ('Identify the target program', 'done', 'Unprotected Visual C++ 6.0 build with static libraries and no debug information'),
    ('Reverse the game archive', 'done', 'Decompressor ported from the original program; every file extracts and the sizes match the index'),
    ('First-pass decompilation', 'done', 'Automatic analysis plus a raw C export of every function found'),
    ('Obtain the original compiler and SDK', 'done', 'Visual C++ 6.0 and the DirectX 8.0 SDK; the SDK libraries match the original exactly'),
    ('Build and compare scaffold', 'done', 'One command rebuilds and compares against the original'),
    ('First byte-matching function', 'done', 'The archive decompressor'),
    ('Recover functions the analysis missed', 'done', 'Function coverage of the code section went from 72% to 94%; 463 virtual-function tables catalogued'),
    ('Separate library code from game code', 'done', 'About 550 compiler and graphics library functions identified'),
    ('Match the file system and memory layer', 'done', 'Archive access, caching, memory management and name strings'),
    ('Reproduce the original toolchain', 'done', 'Service Pack 5: our build carries the same compiler and library build numbers as the game'),
    ('Parallel workflow', 'done', 'Many workers on separate branches; merges only land behind a verified full build'),
    ('Application start-up and video playback library', 'done', 'The video library is compiled from its SDK source'),
    ('Engine and game code', 'done', 'Every hand-written game function is written; the rest are compiler-generated, folded or split pieces that need no source of their own'),
    ('Decompile the entry point', 'done', 'The real entry point replaces the placeholder; the rebuilt program starts on its own'),
    ('Run a build made only from our source', 'done', 'The rebuilt game boots to the main menu and runs a scripted arcade race, compared frame by frame with the original'),
    ('All functions byte-exact (2026-12-20)', 'done', 'Game and library functions together. Layout work can briefly move a function off again; the count at the top is always the current build'),
    ('Whole program byte-identical', 'active', 'What is left: code and data at their original addresses, and the last few header fields'),
    ('Compiler research', 'active', 'Worked out so far: the instruction scheduler, register tie-breaks, how identifier names decide the layout of uninitialised data, and the counter behind hidden static-initialisation guards'),
    ('Apply original identifier names', 'active', 'Most placeholder names are replaced; the ones left are counted under source quality'),
    ('Source clean-up', 'active', 'Replace the forms that are only there to make the bytes match with what the original most likely said'),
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
    tails = progress_common.split_tails()  # the byte sums over Ghidra rows below count a tail with its head
    matched_addrs = {f['addr'] for f in matched}
    matched_addrs.update(t for t, h in tails.items() if st.get(h) == 'identical')
    equiv_addrs = {a for a, k in st.items() if k == 'equivalent'}
    equiv_addrs.update(t for t, h in tails.items() if st.get(h) == 'equivalent')
    tl = progress_common.tally(gfns, scores, st)
    missing = progress_common.missing_functions(gfns, scores)
    fitted = progress_common.fitted_forms()

    if not os.path.exists(os.path.join(ROOT, 'notes', 'exe_strings.txt')): raise SystemExit('progress_data.py: needs ' + os.path.join(ROOT, 'notes', 'exe_strings.txt') + ' (local notes data, not in the repo)')
    strings = [l[9:].rstrip('\n') for l in open(os.path.join(ROOT, 'notes', 'exe_strings.txt'), encoding='utf-8')]
    classes = sorted({s for s in strings if re.fullmatch(r'c[A-Z][A-Za-z0-9]+', s)})

    files = []
    if not os.path.exists(os.path.join(ROOT, 'notes', 'filelist.txt')): raise SystemExit('progress_data.py: needs ' + os.path.join(ROOT, 'notes', 'filelist.txt') + ' (local notes data, not in the repo)')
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
        'code_bytes_matched': sum(f['size'] for f in funcs if f['addr'] in matched_addrs),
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


# ---------------------------------------------------------------------------------------------
# --closure: PLAN 12-16 per-file closure checklist (plan_1216 4.2). One row per src/*.cpp.
#   python tools/progress_data.py --closure [--file F] [--md] [--json]   (F = stem or file name)
# Columns (all machine checks, rough regexes; a number is the count of open items, 0 = pass):
#   1 rows   rows below 100 in this file that are not effective and not parked (build/reccmp.json, else the
#            main checkout's notes/reccmp.json; parked = a row of notes/parked.md not marked "unparked")
#   2 raw    raw offset accesses / cast views in the .cpp and its own .h (comments and strings stripped):
#              R1 '(char*)' or '(unsigned char*)' cast followed by '+ <number>' in the same statement
#              R2 '*(T*)((char*)' style: a deref of a cast of a char-pointer expression
#              R3 '(T*)&m_unk0x<hex>' reinterpretation (the 'm_unk0x<hex> +/- n' arithmetic part was dropped by op157: 1 of 12 sampled hits real)
#              R4 '(int)x + <number>' / '(unsigned)x + <number>' address arithmetic
#              V1 '*(T*) expr', '*((int*) p + n)': deref of a pointer cast (any T; includes '*(int*) &m', '*(Vector*) p')
#              V2 '((int*) x)[n]' (primitive T only): cast then index
#              V3 '(T*) &x' (T not void): the address of an object viewed as another type
#              V4 '(T&) x' / reinterpret_cast<>: reference / reinterpret views
#              V5 '(T*)(int) x': double cast through an integer
#              V6 every use of a src/ function-like macro whose body hits one of the rules above (AT(), FLOAT_BITS())
#              S1 stand-in cast (son223, plan_1217 item 12): '(T*)' / '(T&)' where T's name marks a stand-in (*View*, *Stand,
#                 *StandIn*, cUnk*, sUnk*) or is a *Desc struct declared with no base (a desc twin), member deref or not
#            Plain pointer downcasts ('(cFoo*) GetObject()', '((cFoo*) p)->m') are NOT counted. Overlapping matches of
#            several rules count once. COM out-params '(void**) &p' are not counted; other legit hits go in the ledger.
#            AUTO-EXEMPT (op157, _AUTO/_auto below): clear inherent shapes print as 'auto' and do not count (xor swap, float
#            sign/abs bit test, colour pun, p_desc downcast deref, literal-free stride walk, SDK call-argument cast, char byte view,
#            deref of a downcast call result, same-type temporary, allocator return, the view macro's own #define line).
#   3 enum   numeric state labels (son97 census, rough): every 'case <int>:' except 0/1/-1, plus '==' / '!='
#            compares of a member/variable against an integer literal other than 0, 1, -1, minus names that are
#            plainly not states (loop index / count / size / width / bits / result codes). Enumerators never count.
#   4 pads   INLINE-PAD calls (FUN_inline_Pad*();) on a line with no window comment (needs 'window', 'k >=', 'k 6',
#            an 'a..b' range or 'inltrace' on the same line), plus UNIT-COUNT-PAD / TEMP-HEADER-PAD tag lines with no number
#   5 decl   PS2-DECL / UNSURE-SIG lines in the file's own header (src/<stem>.h); block-marker lines and lines that
#            say 'absent from PS2 function list' are not counted. Every PS2-DECL line counts as open until its tag goes.
#   6 desc   init/desc hierarchy: 'n/a | done | open' from a 'desc' entry of tools/closure_reviewed.tsv; with no entry,
#            'n/a' when the .cpp and its .h name no init / desc struct (_DESCUSE), else '?'
#   7 debt   known structure debts: the 'debt' rows of tools/closure_reviewed.tsv for this file
# CLOSED = columns 1-5 and 7 all 0 and desc 'n/a' or 'done' ('open' and '?' block).
# REVIEWED HITS (tools/closure_reviewed.tsv, tab separated, '#' comments): a card that classified a regex hit as NOT a
#   state / NOT a raw offset records it here and the hit stops counting; reviewed counts print separately.
#     file<TAB>item<TAB>line-or-pattern<TAB>reason<TAB>card tag
#   file     the .cpp name (also covers hits in its own .h)
#   item     enum | raw | inherent (raw-offset arithmetic that is the real shape, e.g. vertex-stride math; shown as 'inh')
#            | debt (a structure debt: a stand-in / twin / desc cast that has a real type. 3rd col = regex on the source
#            line, '-' when no hit shows it; the reason names the real type and the owner. Its hits stop counting as
#            raw / enum but the row keeps the file open until it is removed)
#            | desc (3rd column is then n/a, done or open)
#            | unsure-type (a view cast on an evidenced distinct record whose member type is unknown; reviewed like
#            inherent and shown as 'inh'; plan_1218 ledger label, op177)
#   3rd col  a line number or 'a-b' line range (fragile), a regex searched in the hit's source line, '*' = every hit of that item in the
#            file, or '*N' = every hit while there are <= N of them (extra hits stay open). A bare '*' is REJECTED (its
#            hits stay open); line-number rows are flagged (they rot). Both print as warnings, as does a debt row whose
#            pattern matches nothing (fixed? drop the row).
# ---------------------------------------------------------------------------------------------
def _strip(t):
    t = re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', '', m.group()), t, flags=re.S)
    t = re.sub(r'//[^\n]*', '', t)
    t = re.sub(r'"(\\.|[^"\\\n])*"', '""', t)
    t = re.sub(r"'(\\.|[^'\\\n])*'", "'c'", t)
    return t


_NUM = r'(?:0[xX][0-9a-fA-F]+|\d+)'
_TYPE = r'(?:(?:const|volatile|unsigned|signed|struct|class)\s+)*[A-Za-z_]\w*(?:\s*::\s*\w+)*(?:\s+(?:char|short|int|long))*'
_PTR = _TYPE + r'(?:\s*\*\s*(?:const\s*)?)+'
_PRIMPTR = (r'(?:(?:const|volatile)\s+)*(?:(?:unsigned|signed)\s+)?(?:char|short|int|long|float|double|unsigned|BYTE|WORD|DWORD|'
            r'u8|u16|u32|s8|s16|s32)(?:\s*\*)+\s*')
_RAW = [re.compile(p) for p in (
    r'\(\s*(?:unsigned\s+)?char\s*\*\s*\)[^;{}]*\+\s*' + _NUM,                                  # R1
    r'\*\s*\(\s*[A-Za-z_][\w\s:]*\*\s*\)\s*\(+\s*(?:\(\s*)?(?:unsigned\s+)?char\s*\*',            # R2
    r'\(\s*[A-Za-z_][\w\s:]*\*\s*\)\s*&\s*m_unk0x[0-9a-fA-F]+',                                # R3 (op157: arithmetic part dropped)
    r'\(\s*(?:int|unsigned(?:\s+int)?|DWORD|uintptr_t)\s*\)\s*[\w>.\-]+\s*\+\s*' + _NUM,        # R4
    r'\*\s*\(+\s*' + _PTR + r'\)',                                                                # V1
    r'\(\s*\(\s*' + _PRIMPTR + r'\)(?:[^()\[\];{}]|\([^()]*\))*\)\s*\[',                          # V2
    r'\((?!\s*(?:const\s+)?(?:void|LPVOID)\b)\s*' + _PTR + r'\)\s*&(?!&)\s*(?=[A-Za-z_(])',          # V3
    r'(?<![\w>])\(\s*' + _TYPE + r'\s*[\s*]*&\s*\)\s*(?!const\b|throw\b)(?=[A-Za-z_(*])|\breinterpret_cast\s*<',  # V4
    r'\(\s*' + _PTR + r'\)\s*\(\s*(?:int|unsigned(?:\s+int)?|DWORD)\s*\)',                            # V5
)]
# op157 auto-exemptions: a raw/view hit whose match plus the rest of its line fits one of these is INHERENT and is
# counted as 'auto' (not open, not in the ledger). Calibrated on a 140-hit stratified sample.
_AUTO = [(n, re.compile(p)) for n, p in (
    ('sdk-out', r'^\(\s*(?:const\s+)?(?:BYTE|LPBYTE|I[A-Z][A-Za-z]*\d*[A-Za-z]*)\s*\*+\s*\)\s*&'),   # (BYTE*) &v, (IDirect3DTexture8**) &p
    ('desc-downcast', r'^\*\s*\(+\s*(?:const\s+)?\w+\s*\*\s*\)\s*p_desc\b(?!\s*(?:->|\.|\[|\+|-))'),  # *(sInitFoo*) p_desc: real subclass
    ('stride', r'^\*\s*\(+\s*[\w\s:]+(?:\*\s*)+\)\s*\((?=[^()]*\+)[^()0-9]*\)'),                          # *(T*) (base + stride * i + off), no literal
    ('float-sign', r'^\*\s*\(+\s*(?:unsigned\s+)?int\s*\*\s*\)\s*&[^;]*?&=?\s*\(?\s*0x(?:7[fF]{7}|80000000)\b'),  # fabs / sign-bit test
    ('byte-view', r'^\(\s*\(\s*(?:(?:const|volatile)\s+)?(?:(?:unsigned|signed)\s+)?char\s*\*\s*\)\s*&'),   # ((unsigned char*) &v)[n]
    ('colour-pun', r'^\*\s*\(+\s*(?:const\s+)?(?:unsigned\s+int|int|DWORD)\s*\*\s*\)\s*&?\s*[\w.\->\[\]]*?col'),  # *(unsigned int*) &colour
    ('alloc-return', r'^\(\s*\w+\s*\*\s*\)\s*(?:cMemorySystem::GetMemorySys\(\)->)?GetMemory\w*\s*\('),   # (cFoo*) ...GetMemory(n, why)
    ('same-type-temp', r'^\(\s*(?:const\s+)?(\w+)\s*&\s*\)\s*\1\s*\('),                              # (const String24&) String24(x)
    ('deref-call', r'^\*\s*\(\s*\(\s*[\w\s:]+\*\s*\)\s*[\w.\->]+(?:\([^()]*\))?\s*\)\s*->\s*\w+\s*\('),  # *((cFoo*) p)->GetPos(): downcast, deref of a call result
)]


_INT = r'(-?' + _NUM + r')[uUlL]*'
_CMP = re.compile(r'([A-Za-z_]\w*(?:\s*(?:->|\.|::)\s*[A-Za-z_]\w*|\s*\[[^\]\n]*\])*)(?:\(\))?\s*(==|!=)\s*' + _INT + r'(?![\w.])')
_CASE = re.compile(r'\bcase\s+' + _INT + r'\s*:')
_NOTSTATE = re.compile(r'(?:^|[>.:_])(?:i|j|k|n|idx|index|count|cnt|size|len|length|num|width|height|bits|bpp|hr|res|result|'
                       r'ret|rc|msg|key|code|err|error|ch|c|x|y|z|w|h|id|mask|flags?)\d*$|Count$|Size$|Index$|Num$|Width$|Height$', re.I)
_PADCALL = re.compile(r'\bFUN_inline_Pad\w*\s*\(\s*\)\s*;')
_PADDEF = re.compile(r'\bFUN_inline_Pad\w*\s*\(\s*\)\s*\{')
_WINDOW = re.compile(r'window|inltrace|\bk\s*(?:>=|<=|=|\d)|\d+\s*\.\.\s*\d+', re.I)


def _shared_root():
    try:
        import subprocess
        g = subprocess.check_output(['git', '-C', ROOT, 'rev-parse', '--path-format=absolute', '--git-common-dir'],
                                    text=True).strip()
        return os.path.dirname(g)
    except Exception:
        return ROOT


def _read(p):
    return open(p, encoding='latin1', errors='replace').read()


def _load_reviewed():
    ent = collections.defaultdict(list)
    p = os.path.join(ROOT, 'tools', 'closure_reviewed.tsv')
    if os.path.exists(p):
        for l in open(p, encoding='utf-8', errors='replace'):
            if not l.strip() or l.lstrip().startswith('#'):
                continue
            c = l.rstrip('\n').split('\t')
            if len(c) >= 3:
                ent[c[0]].append((c[1].strip(), c[2].strip()))
    return ent


_DESCUSE = re.compile(r'\bs(?:Init\w+|ObjectDesc|\w*Desc(?:ription)?)\b|\bp_desc\b')
_LINEROW = re.compile(r'\d+(?:-\d+)?$')


def _review(hits, pats):
    """hits = [(line_no, source_line)]; pats = third-column values. Returns (open, reviewed)."""
    if not pats:
        return len(hits), 0
    if any(re.fullmatch(r'\*\d+', p) and len(hits) <= int(p[1:]) for p in pats):
        return 0, len(hits)
    rev = 0
    for ln, tx in hits:
        for p in pats:
            if p.startswith('*'):
                continue
            rg = re.fullmatch(r'(\d+)-(\d+)', p)
            if (p.isdigit() and int(p) == ln) or (rg and int(rg.group(1)) <= ln <= int(rg.group(2))) or (
                    not p.isdigit() and not rg and re.search(p, tx)):
                rev += 1
                break
    return len(hits) - rev, rev


def _merge(spans):
    """overlapping match spans (several rules on one expression) -> one hit each"""
    out = []
    for a, b in sorted(spans):
        if out and a < out[-1][1]:
            out[-1][1] = max(out[-1][1], b)
        else:
            out.append([a, b])
    return out


def _auto(stripped, a, b):
    """op157: auto-exemption name for the merged hit stripped[a:b], or None (see _AUTO)"""
    eol = stripped.find('\n', a)
    rest = stripped[a:eol if eol >= 0 else len(stripped)]
    before = stripped[:a].rstrip()[-1:]
    line = stripped[stripped.rfind('\n', 0, a) + 1:eol if eol >= 0 else len(stripped)]
    if re.search(r'\b(?:XorSwap|SWAP_BITS)\s*\(', line) or re.match(r'\*\s*\(\s*(?:unsigned\s+)?int\s*\*\s*\)\s*&[^;=]*\^=', rest):
        return 'xor-swap'                                      # xor swap of floats / pointers through int: the cast is the idiom
    if re.match(r'\s*#\s*define\b', stripped[stripped.rfind('\n', 0, a) + 1:a + 1]):
        return 'macro-def'                                     # the view macro's own #define line: its uses count (V6)
    for n, rx in _AUTO:
        if rx.match(rest) and (not n.startswith('sdk') or before in '(,'):     # SDK casts only as call arguments
            return n
    return None


def _hits(stripped, raw, rxs, auto=None):
    """[(line_no, source_line)] of open hits; auto-exempt hits go to the 'auto' Counter when one is given"""
    lines = raw.split('\n')
    out = []
    for a, b in _merge([m.span() for rx in rxs for m in rx.finditer(stripped)]):
        n = _auto(stripped, a, b)
        if n:
            if auto is not None:
                auto[n] += 1
            continue
        ln = stripped.count('\n', 0, a) + 1
        out.append((ln, lines[ln - 1] if ln <= len(lines) else ''))
    return out


def _view_macros(src):
    """regex matching uses of function-like macros that wrap a raw access / cast view (not their #define lines)"""
    names = set(); defs = []
    for f in lr2paths.src_names(srcdir=src):
        if f.endswith(('.cpp', '.h')):
            for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)\([^)\n]*\)((?:.*\\\n)*.*)',
                                 _strip(_read(lr2paths.srcfile(f, src)).replace('\r\n', '\n')), re.M):
                defs.append((m.group(1), m.group(2)))
    grew = True
    while grew:                                                  # op157: transitive (F(T, off) = AT(T, this, off))
        grew = False
        for n, body in defs:
            if n not in names and (any(rx.search(body) for rx in _RAW) or
                                   any(re.search(r'\b%s\s*\(' % k, body) for k in names)):
                names.add(n); grew = True
    return [re.compile(r'(?<!define )\b(?:%s)\s*\(' % '|'.join(sorted(names)))] if names else []


def _standin_cast(src):
    """S1: regex for casts to a stand-in type (by name; *Desc only when the struct has no base)"""
    twins = set()
    for f in lr2paths.src_names(srcdir=src):
        if f.endswith(('.cpp', '.h')):
            twins.update(re.findall(r'^[ \t]*(?:struct|class)[ \t]+(\w*Desc)\s*\{', _strip(_read(lr2paths.srcfile(f, src))), re.M))
    names = [r'\w*View\w*', r'\w*StandIn\w*', r'\w*Stand', r'[cs]Unk\w*'] + sorted(twins - {'sObjectDesc'})
    return re.compile(r'\(\s*(?:const\s+)?(?:%s)\s*(?:\*+\s*(?:const\s*)?|&\s*)\)\s*(?!const\b|throw\b)(?=[A-Za-z_(&*])'
                      % '|'.join(names))


def closure_rows(only=None):
    reviewed = _load_reviewed()
    shared = _shared_root()
    src = os.path.join(ROOT, 'src')
    rc = os.path.join(ROOT, 'build', 'reccmp.json')
    if not os.path.exists(rc):
        rc = os.path.join(shared, 'notes', 'reccmp.json')
    pk = os.path.join(shared, 'notes', 'parked.md')
    cpps = sorted(f for f in lr2paths.src_names(srcdir=src) if f.endswith('.cpp'))
    a2f = {}
    for f in cpps:
        for l in open(lr2paths.srcfile(f, src), encoding='latin1', errors='replace'):
            m = re.search(r'FUNCTION: LEGORACERS2 (0x[0-9a-fA-F]+)', l)
            if m:
                a2f.setdefault(int(m.group(1), 16), f)
    parked = set(); sec = 'P'
    if os.path.exists(pk):
        for line in open(pk, encoding='utf-8', errors='replace'):
            if line.startswith('## Class queues'):
                sec = 'Q'
            m = re.match(r'\|\s*(0x[0-9a-fA-F]{6})', line)
            if m and sec == 'P' and 'unparked' not in line:
                parked.add(int(m.group(1), 16))
    open_rows = collections.Counter(); addrs = collections.defaultdict(list)
    if os.path.exists(rc):
        for r in json.load(open(rc))['data']:
            if r.get('type') != 1 or r.get('library') or r['matching'] >= 1.0:
                continue
            a = int(r['address'], 16)
            if a >= 0x519000 or a in parked or r.get('effective'):
                continue
            f = a2f.get(a, '?')
            open_rows[f] += 1; addrs[f].append('0x%x' % a)
    rxs = _RAW + _view_macros(src) + [_standin_cast(src)]
    out = []
    warns = []
    for f in cpps:
        stem = f[:-4]
        if only and only not in (stem, f):
            continue
        raw = _read(lr2paths.srcfile(f, src)); t = _strip(raw)
        hp = lr2paths.srcfile(stem + '.h', src)
        hraw = _read(hp) if os.path.exists(hp) else ''
        ht = _strip(hraw)
        ents = reviewed.get(f, [])
        pat = lambda *items: [e[1] for e in ents if e[0] in items and e[1] not in ('*', '-')]
        debts = pat('debt') + [e[1] for e in ents if e == ('debt', '-')]
        for item, p in ents:
            if p == '*':
                warns.append('%s %s: unbounded * row REJECTED (use *N)' % (f, item))
            elif item != 'desc' and _LINEROW.match(p):
                warns.append('%s %s %s: line-number row (use a regex)' % (f, item, p))
            elif item == 'debt' and p != '-' and not any(re.search(p, l) for l in (raw + '\n' + hraw).split('\n')):
                warns.append('%s debt %s: matches nothing (fixed? drop the row)' % (f, p))
        rawn = rawrev = inh_n = debt_n = 0; auto = collections.Counter()
        for st, rw in ((t, raw), (ht, hraw)):
            hl = _hits(st, rw, rxs, auto)
            o, r = _review(hl, pat('raw', 'inherent', 'unsure-type', 'debt'))
            rawn += o; rawrev += r
            inh_n += _review(hl, pat('inherent', 'unsure-type'))[1]
            debt_n += _review(hl, pat('debt'))[1]
        lines = raw.split('\n')
        enumh = []
        for rx, ok in ((_CASE, lambda m: m.group(1) not in ('0', '1', '-1')),
                       (_CMP, lambda m: m.group(3) not in ('0', '1', '-1') and not _NOTSTATE.search(m.group(1)))):
            for m in rx.finditer(t):
                if ok(m):
                    ln = t.count('\n', 0, m.start()) + 1
                    enumh.append((ln, lines[ln - 1]))
        enum, enumrev = _review(enumh, pat('enum', 'debt'))
        enumdebt = _review(enumh, pat('debt'))[1]
        desc = next((e[1] for e in ents if e[0] == 'desc' and e[1] in ('n/a', 'done', 'open')),
                    '?' if _DESCUSE.search(t + '\n' + ht) else 'n/a')
        pads = 0
        for l in raw.split('\n'):
            if 'FUN_inline_Pad' not in l and 'COUNT-PAD' not in l and 'HEADER-PAD' not in l:
                continue
            if _PADDEF.search(l):
                continue
            if _PADCALL.search(l):
                if not _WINDOW.search(l):
                    pads += len(_PADCALL.findall(l))
            elif ('UNIT-COUNT-PAD' in l or 'TEMP-HEADER-PAD' in l) and not re.search(
                    r'\d', re.sub(r'(?:UNIT-COUNT|TEMP-HEADER)-PAD', '', l)):
                pads += 1
        decl = sum(1 for l in hraw.split('\n')
                   if 'PS2-DECL block' not in l and 'absent from PS2' not in l and ('PS2-DECL' in l or 'UNSURE-SIG' in l))
        row = dict(file=f, rows=open_rows.get(f, 0), raw=rawn, enum=enum, pads=pads, decl=decl, debt=len(debts),
                   desc=desc, rv_raw=rawrev - inh_n - debt_n, rv_inh=inh_n, rv_enum=enumrev - enumdebt, rv_auto=sum(auto.values()), auto=dict(auto))
        row['closed'] = not (row['rows'] or rawn or enum or pads or decl or debts) and desc in ('n/a', 'done')
        row['addrs'] = addrs.get(f, [])
        out.append(row)
    if not only:
        for f in sorted(set(reviewed) - set(cpps)):
            warns.append('%s: ledger rows for a file that does not exist' % f)
    for w in warns:
        print('closure ledger WARNING: ' + w, file=sys.stderr)
    return out


def _rv(a, inh=0, lab=''):
    out = ''
    if a:
        out += ' %s%d rev' % (lab, a)
    if inh:
        out += ' %s%d inh' % (lab if not a else '', inh)
    return (' (' + out.strip() + ')') if out and not lab else out


def closure_main(argv):
    only = None
    if '--file' in argv:
        only = os.path.basename(argv[argv.index('--file') + 1])
        only = only[:-4] if only.endswith('.cpp') else only
    rows = closure_rows(only)
    n = len(rows); closed = sum(1 for r in rows if r['closed'])
    cols = ('rows', 'raw', 'enum', 'pads', 'decl', 'debt')
    if '--json' in argv:
        os.makedirs(OUT, exist_ok=True)
        json.dump({'files': n, 'closed': closed, 'rows': rows}, open(os.path.join(OUT, 'closure.json'), 'w'), indent=1)
    if '--md' in argv:
        print('**Files closed (machine checks 1-5, no debt, desc n/a or done): %d of %d**  (reviewed hits: tools/closure_reviewed.tsv)\n' % (closed, n))
        print('| file | open rows | raw offsets | numeric states | pads w/o window | PS2-DECL open | debts | desc | closed |')
        print('|---|---|---|---|---|---|---|---|---|')
        for r in rows:
            print('| %s | %d | %d%s | %d%s | %d | %d | %d | %s | %s |' % (
                r['file'], r['rows'], r['raw'], _rv(r['rv_raw'], r['rv_inh']), r['enum'], _rv(r['rv_enum']),
                r['pads'], r['decl'], r['debt'], r['desc'], 'yes' if r['closed'] else 'no'))
        return
    print('%-26s %5s %5s %5s %5s %5s %5s %5s  %s' % ('file', 'rows', 'raw', 'enum', 'pads', 'decl', 'debt', 'desc', 'CLOSED'))
    for r in rows:
        print('%-26s %5d %5d %5d %5d %5d %5d %5s  %s%s%s' % (r['file'], r['rows'], r['raw'], r['enum'], r['pads'], r['decl'], r['debt'], r['desc'],
              'yes' if r['closed'] else 'no', ('  ' + ' '.join(r['addrs'])) if only and r['addrs'] else '',
              ('  reviewed:' + _rv(r['rv_raw'], r['rv_inh'], 'raw ') + _rv(r['rv_enum'], 0, 'enum ')) if (
                  r['rv_raw'] or r['rv_inh'] or r['rv_enum']) else ''))
    if not only:
        print('\nfiles closed (checks 1-5, no debt, desc n/a or done) of %d: %d' % (n, closed))
        ac = collections.Counter()
        for r in rows:
            ac.update(r['auto'])
        print('auto-exempt raw hits (inherent patterns, not counted): %d  (%s)' % (
            sum(ac.values()), ', '.join('%s %d' % kv for kv in ac.most_common())))
        print('reviewed hits (not counted): raw %d, inherent %d, enum %d; desc n/a %d done %d open %d unrecorded %d' % (
            sum(r['rv_raw'] for r in rows), sum(r['rv_inh'] for r in rows), sum(r['rv_enum'] for r in rows),
            *(sum(1 for r in rows if r['desc'] == d) for d in ('n/a', 'done', 'open', '?'))))
        print('open items: ' + ', '.join('%s %d (%d files)' % (c, sum(r[c] for r in rows), sum(1 for r in rows if r[c]))
                                         for c in cols))
        print('desc to look at (?): %d files' % sum(1 for r in rows if r['desc'] == '?'))
        print('top 10 open by count:')
        for r in sorted(rows, key=lambda r: -sum(r[c] for c in cols))[:10]:
            print('  %-24s %4d  (rows %d raw %d enum %d pads %d decl %d debt %d)' % (
                r['file'], sum(r[c] for c in cols), r['rows'], r['raw'], r['enum'], r['pads'], r['decl'], r['debt']))


# ---------------------------------------------------------------------------------------------
# --register: plan_1218 decision 9, the "not known to be author code" list (son277).
#   python tools/progress_data.py --register          (print it)
#   python tools/progress_data.py --register --md     (write notes/register.md in the main checkout)
#   python tools/progress_data.py --register --selftest
# One entry per tagged line of src/**/*.{c,cpp,h} (a line with several tags is one entry, counted under each) plus one
# per 'debt' row of tools/closure_reviewed.tsv. Tags: every UNSURE-* except UNSURE-NAME (lines counted only), DOUBLE-AUTHOR,
# match-only, NAME-FIT, PS2-DECL, INLINE-PAD / DEAD-DEBUG-PAD (a 'match-only <pad>' tag or a FUN_inline_Pad*() call; prose
# about removed pads does not count), UNIT-COUNT-PAD / TEMP-HEADER-PAD (the tag opening a comment).
# The reason is the source comment on / around the line, cut to _REASON characters.
# ---------------------------------------------------------------------------------------------
_REG_PLAIN = [('DOUBLE-AUTHOR', re.compile(r'\bDOUBLE-AUTHOR\b')),
              ('match-only', re.compile(r'\bmatch-only\b', re.I)),
              ('NAME-FIT', re.compile(r'\bNAME-FIT\b')),
              ('PS2-DECL', re.compile(r'\bPS2-DECL\b'))]
_REG_PAD = [('INLINE-PAD', re.compile(r'match-only INLINE-PAD\b', re.I)),
            ('DEAD-DEBUG-PAD', re.compile(r'match-only DEAD-DEBUG-PAD\b', re.I)),
            ('UNIT-COUNT-PAD', re.compile(r'//\s*(?:match-only\s+)?UNIT-COUNT-PAD\b')),
            ('TEMP-HEADER-PAD', re.compile(r'//\s*(?:match-only\s+)?TEMP-HEADER-PAD\b'))]
_EMPTY_DTOR = re.compile(r'~\w+\(\)\s*\{\s*\}')   # fab11 section 3: wrapper types whose only job is an empty destructor
_REG_UNSURE = re.compile(r'\bUNSURE-[A-Z0-9]+(?:-[A-Z0-9]+)*')
_REG_ORDER = ('UNSURE-FORM', 'UNSURE-TYPE', 'UNSURE-INIT', 'UNSURE-SIG', 'UNSURE-REF', 'DOUBLE-AUTHOR', 'match-only',
              'NAME-FIT', 'PS2-DECL', 'EMPTY-DTOR', 'HELPER-FIT', 'INLINE-PAD', 'DEAD-DEBUG-PAD', 'UNIT-COUNT-PAD', 'TEMP-HEADER-PAD', 'debt')
_ANNOT = re.compile(r'^\s*//\s*(?:FUNCTION|GLOBAL|STUB|VTABLE|SIZE|SYNTHETIC|TEMPLATE|LIBRARY|STRING)\b')
_REASON = 300


def _comment_of(line):
    # the // comment of a source line ('' if none); string literals are blanked so a "//" inside one is ignored
    blank = re.sub(r'"(\\.|[^"\\])*"' + r"|'(\\.|[^'\\])*'", lambda m: '_' * len(m.group()), line)
    i = blank.find('//')
    return line[i + 2:].strip() if i >= 0 else ''


def _reason(lines, i):
    def whole(j):
        return 0 <= j < len(lines) and lines[j].lstrip().startswith('//') and not _ANNOT.match(lines[j])

    def block(a, b):
        while whole(a - 1):
            a -= 1
        while whole(b + 1):
            b += 1
        return [_comment_of(lines[j]) for j in range(a, b + 1)], a

    def bare(t):  # tags and punctuation only: states no reason
        return len(re.sub(r'\b(?:UNSURE-[A-Z0-9-]+|DOUBLE-AUTHOR|match-only|NAME-FIT)\b|\W', '', t)) < 12

    own = _comment_of(lines[i])
    if whole(i):
        parts, a = block(i, i)
        text = ' '.join(parts)
        if len(text) > _REASON:  # long block: start at the sentence that holds the tag line (the one before if bare)
            at = len(' '.join(parts[:i - a])) + (1 if i > a else 0)
            dot = text.rfind('. ', 0, at + 1)
            if dot >= 0 and bare(text[dot + 2:]):
                dot = text.rfind('. ', 0, dot)
            text = text[dot + 2 if dot >= 0 else 0:]
    else:
        text = own
    if bare(text):  # the comment above (past annotation lines), else the code
        j = i - 1
        while j >= 0 and _ANNOT.match(lines[j]):
            j -= 1
        above = ' '.join(block(j, j)[0]) if whole(j) and not (whole(i) and j == i - 1) else ''
        if not above:
            k = i
            while k < len(lines) - 1 and lines[k].lstrip().startswith('//'):
                k += 1
            above = '| code: ' + lines[k].split('//')[0].strip()
        text = text + ' ' + above
    text = ' '.join(text.split())
    return text if len(text) <= _REASON else text[:_REASON - 3].rstrip() + '...'


def _rel(name, root):
    return lr2paths.srcrel(name, os.path.join(root, 'src'))


def _line_kinds(line):
    cm = _comment_of(line)
    kinds = [k for k in _REG_UNSURE.findall(cm) if k != 'UNSURE-NAME']
    kinds += [k for k, rx in _REG_PLAIN if rx.search(cm)]
    for k, rx in _REG_PAD:
        if rx.search(line):
            kinds.append(k)
    if _EMPTY_DTOR.search(line.split('//')[0]):
        kinds.append('EMPTY-DTOR')
    if 'INLINE-PAD' not in kinds and _PADCALL.search(line.split('//')[0]) and not _PADDEF.search(line):
        kinds.append('INLINE-PAD')
    return list(dict.fromkeys(kinds))


def register_rows(root=None):
    # -> (rows, unsure_name_lines); row = dict(file, line (0 = no hit), kinds, reason)
    root = root or ROOT
    rows = []; names = 0; texts = {}
    for d, subs, files in os.walk(os.path.join(root, 'src')):
        subs.sort()
        for f in sorted(files):
            if not f.endswith(('.c', '.cpp', '.h')):
                continue
            p = os.path.join(d, f)
            rel = os.path.relpath(p, root).replace('\\', '/')
            lines = texts[rel] = _read(p).split('\n')
            for i, l in enumerate(lines):
                if 'UNSURE-NAME' in l:
                    names += 1
                kinds = _line_kinds(l)
                if kinds:
                    rows.append(dict(file=rel, line=i + 1, kinds=kinds, reason=_reason(lines, i)))
    hf = os.path.join(root, 'tools', 'helperfit.tsv')   # fitted file-local helpers (fab11 section 3)
    if os.path.exists(hf):
        for l in open(hf, encoding='utf-8', errors='replace'):
            c = l.rstrip('\r\n').split('\t')
            if l.lstrip().startswith('#') or len(c) < 3:
                continue
            rel = _rel(c[1].strip(), root)
            rx = re.compile(r'^\w.*\b%s\s*\(' % re.escape(c[0].strip()))
            n = next((i + 1 for i, t in enumerate(texts.get(rel, ())) if rx.match(t)), 0)
            hit = next((r for r in rows if n and r['file'] == rel and r['line'] == n), None)
            if hit:
                hit['kinds'].append('HELPER-FIT')
            else:
                rows.append(dict(file=rel, line=n, kinds=['HELPER-FIT'],
                                 reason=c[0].strip() + ': ' + ' '.join(c[2].split())))
    tsv = os.path.join(root, 'tools', 'closure_reviewed.tsv')
    if os.path.exists(tsv):
        for l in open(tsv, encoding='utf-8', errors='replace'):
            c = l.rstrip('\r\n').split('\t')
            if l.lstrip().startswith('#') or len(c) < 4 or c[1].strip() != 'debt':
                continue
            pat = c[2].strip()
            hit = (_rel(c[0], root), 0)
            if pat not in ('-', '*'):
                for rel in (_rel(c[0], root), _rel(c[0][:-4] + '.h', root)):
                    n = next((i + 1 for i, s in enumerate(texts.get(rel, ())) if (
                        _LINEROW.match(pat) and str(i + 1) == pat.split('-')[0]) or (
                        not _LINEROW.match(pat) and re.search(pat, s))), 0)
                    if n:
                        hit = (rel, n)
                        break
            rows.append(dict(file=hit[0], line=hit[1], kinds=['debt'],
                             reason=' '.join(c[3].split()) + (' [%s]' % c[4].strip() if len(c) > 4 else '')))
    return rows, names


def register_counts(rows):
    c = collections.Counter(k for r in rows for k in r['kinds'])
    order = [k for k in _REG_ORDER if k in c or k != 'TEMP-HEADER-PAD']
    order[5:5] = sorted(k for k in c if k not in _REG_ORDER)  # other UNSURE-* after the usual ones
    return [(k, c[k]) for k in order]


def _where(r):
    return '%s:%d' % (r['file'], r['line']) if r['line'] else r['file']


def register_md(rows, names):
    out = ['# Open-question register: what is not known to be author code', '',
           'Generated by `python tools/progress_data.py --register --md` (plan_1218 decision 9). Do not edit.', '',
           '| kind | lines |', '|---|---|']
    out += ['| %s | %d |' % kv for kv in register_counts(rows)]
    out += ['| UNSURE-NAME (counted, not listed) | %d |' % names, '',
            '%d entries below (a line with several tags is one entry, counted under each kind).' % len(rows), '',
            '| file:line | kind | reason |', '|---|---|---|']
    out += ['| %s | %s | %s |' % (_where(r), ', '.join(r['kinds']), r['reason'].replace('|', '\\|')) for r in rows]
    return '\n'.join(out) + '\n'


def register_selftest():
    import shutil, tempfile
    d = tempfile.mkdtemp(prefix='register_st_')
    try:
        os.makedirs(os.path.join(d, 'src')); os.makedirs(os.path.join(d, 'tools'))
        src = ['// Long story about the form.', '// UNSURE-FORM: not evidenced.', '// FUNCTION: LEGORACERS2 0x401000',
               'int m_a; // UNSURE-NAME', 'const char* s = "// UNSURE-TYPE";', '// match-only INLINE-PAD: stands in.',
               'static inline void FUN_inline_PadSites() {}', '\tFUN_inline_PadSites(); FUN_inline_PadSites();',
               '// the old INLINE-PADs stood for this', 'double inv; // DOUBLE-AUTHOR', 'sStandIn* p;',
               '// UNIT-COUNT-PAD: 4 symbols.']
        with open(os.path.join(d, 'src', 'a.cpp'), 'w') as fh:
            fh.write('\n'.join(src) + '\n')
        with open(os.path.join(d, 'tools', 'closure_reviewed.tsv'), 'w') as fh:
            fh.write('a.cpp\tdebt\tsStandIn\thas a real type\tt1\na.cpp\tenum\t*1\tnot a state\tt1\n')
        rows, names = register_rows(d)
        got = [(r['line'], r['kinds']) for r in rows]
        want = [(2, ['UNSURE-FORM']), (6, ['match-only', 'INLINE-PAD']), (8, ['INLINE-PAD']), (10, ['DOUBLE-AUTHOR']),
                (12, ['UNIT-COUNT-PAD']), (11, ['debt'])]
        assert got == want, got
        assert names == 1, names
        assert rows[0]['reason'].startswith('Long story about the form. UNSURE-FORM'), rows[0]['reason']
        assert rows[3]['reason'] == 'DOUBLE-AUTHOR the old INLINE-PADs stood for this', rows[3]['reason']
        c = dict(register_counts(rows))
        assert c['INLINE-PAD'] == 2 and c['debt'] == 1 and c['UNSURE-TYPE'] == 0, c
        md = register_md(rows, names)
        assert '| src/a.cpp:2 | UNSURE-FORM |' in md and '\\| code:' in md, md
    finally:
        shutil.rmtree(d, ignore_errors=True)
    print('register selftest: OK')


def register_main(argv):
    if '--selftest' in argv:
        return register_selftest()
    rows, names = register_rows()
    if '--md' in argv:
        p = os.path.join(_shared_root(), 'notes', 'register.md')
        with open(p, 'w', encoding='utf-8', newline='\n') as fh:
            fh.write(register_md(rows, names))
        print('wrote %s (%d entries)' % (p, len(rows)))
    else:
        sys.stdout.reconfigure(errors='replace')
        for r in rows:
            print('%s  %s  %s' % (_where(r), ','.join(r['kinds']), r['reason']))
        print()
    for k, n in register_counts(rows):
        print('%-18s %5d' % (k, n))
    print('%-18s %5d  (counted, not listed)' % ('UNSURE-NAME', names))


# --parked: notes/parked.md is generated (user/D8 2026-12-17, son290).
#   python tools/progress_data.py --parked                regenerate notes/parked.md (current score from build/reccmp.json,
#                                                         else the main checkout's notes/reccmp.json; --reccmp PATH overrides)
#   python tools/progress_data.py --parked --check        print what would change (stale rows, merges), write nothing
#   python tools/progress_data.py --parked --import       one-off: parse the existing parked.md into parked.tsv
#   python tools/progress_data.py --parked --selftest
# parked.tsv: one record per line, TAB separated, first field the kind:
#   H<TAB>text            preamble line (before the table)           L<TAB>text   history line (after the tables)
#   R<TAB>0xADDR<TAB>text a parked row; text = the row's cells after the address joined with " | " (reason/verdict)
#   QH<TAB>text           class-queue section line                   Q<TAB>0xADDR<TAB>text  a class-queue row
# Rows of one address (one section) are merged into one table row, texts joined by " || ". A row whose function is now
# 100% is dropped from the table and listed under "Removed (now 100)". Edit parked.tsv, never parked.md.
def _parked_score_path():
    for p in (os.path.join(ROOT, 'build', 'reccmp.json'), os.path.join(_shared_root(), 'notes', 'reccmp.json')):
        if os.path.exists(p):
            return p
    return None


def parked_import(md_text):
    recs, sec, seen_row = [], 'P', False
    for line in md_text.split('\n'):
        if line.startswith('## Class queues'):
            sec = 'Q'
        m = re.match(r'\|\s*(0x[0-9a-fA-F]{6})\s*\|?(.*)$', line)
        if m:
            cells = [c.strip() for c in m.group(2).rstrip().rstrip('|').split('|')]
            recs.append(('R' if sec == 'P' else 'Q', '0x' + m.group(1)[2:].lower(), ' | '.join(c for c in cells if c)))
            seen_row = True
        elif re.match(r'\|\s*(addr|---)', line):
            continue
        elif sec == 'Q':
            recs.append(('QH', line))
        else:
            recs.append(('L' if seen_row else 'H', line))
    return recs


def parked_load(path):
    recs = []
    for ln in open(path, encoding='utf-8').read().split('\n'):
        if not ln:
            continue
        p = ln.split('\t')
        recs.append(tuple(p) if p[0] in ('R', 'Q') else (p[0], '\t'.join(p[1:])))
    return recs


def parked_render(recs, scores):
    """-> (md text, info dict). scores: {addr: fraction 0..1}."""
    info = {'merged': [], 'dropped': [], 'rows': 0}

    def table(kind):
        by = collections.OrderedDict()
        for r in recs:
            if r[0] == kind:
                by.setdefault(int(r[1], 16), []).append(r[2])
        rows, gone = [], []
        for a, texts in by.items():
            if len(texts) > 1:
                info['merged'].append('0x%x x%d' % (a, len(texts)))
            s = scores.get(a)
            if s is not None and s >= 1.0:
                gone.append((a, texts))
                continue
            now = '-' if s is None else '%.2f' % (100 * s)
            rows.append((a, now, ' || '.join(t for t in texts if t)))
        rows.sort()
        info['dropped'] += ['0x%x' % a for a, _ in gone]
        info['rows'] += len(rows)
        out = ['| addr | now | reason / verdict (as parked) |', '|---|---|---|']
        out += ['| 0x%x | %s | %s |' % r for r in rows]
        return out, gone

    out = [r[1] for r in recs if r[0] == 'H']
    t, gone = table('R')
    out += t
    if gone:
        out += ['', 'Removed (now 100, dropped from the table by `progress_data.py --parked`): ' +
                ', '.join('0x%x' % a for a, _ in gone)]
    q = [r for r in recs if r[0] in ('QH', 'Q')]
    if q:
        out += [''] + [r[1] for r in q if r[0] == 'QH']
        t, gone = table('Q')
        out += t
        if gone:
            out += ['', 'Removed (now 100): ' + ', '.join('0x%x' % a for a, _ in gone)]
    out += [''] + [r[1] for r in recs if r[0] == 'L']
    return '\n'.join(out).rstrip('\n') + '\n', info


def parked_main(argv):
    nd = os.path.join(_shared_root(), 'notes')
    tsv, md = os.path.join(nd, 'parked.tsv'), os.path.join(nd, 'parked.md')
    if '--selftest' in argv:
        src = ('# P\n\nintro\n\n| addr | a |\n|---|---|\n| 0x400010 | x | reason one |\n| 0x400020 | y | gone |\n'
               '| 0x400010 | x2 | reason two |\nUnparked note\n\n## Class queues\nqq\n\n| addr | c |\n|---|---|\n| 0x400030 | lab |\n')
        text, info = parked_render(parked_import(src), {0x400020: 1.0, 0x400010: 0.5})
        assert '| 0x400010 | 50.00 | x | reason one || x2 | reason two |' in text, text
        assert '| 0x400020 |' not in text and 'Removed (now 100, dropped' in text and info['merged'] == ['0x400010 x2']
        assert text.index('Class queues') < text.index('0x400030') and text.index('Unparked note') > text.index('0x400010')
        print('parked selftest: OK')
        return
    if '--import' in argv:
        recs = parked_import(open(md, encoding='utf-8').read())
        with open(tsv, 'w', encoding='utf-8', newline='\n') as fh:
            for r in recs:
                fh.write('\t'.join(r) + '\n')
        print('wrote %s (%d records)' % (tsv, len(recs)))
        return
    sp = argv[argv.index('--reccmp') + 1] if '--reccmp' in argv else _parked_score_path()
    sc = progress_common.load_scores(sp) if sp else {}
    if not sc:
        sys.exit('no scores: build first or pass --reccmp PATH')
    text, info = parked_render(parked_load(tsv), sc)
    print('scores from %s; %d rows; merged: %s; dropped (now 100): %s' % (
        sp, info['rows'], ', '.join(info['merged']) or '-', ', '.join(info['dropped']) or '-'))
    if '--check' not in argv:
        with open(md, 'w', encoding='utf-8', newline='\n') as fh:
            fh.write(text)
        print('wrote %s' % md)


if __name__ == '__main__':
    if '--parked' in sys.argv:
        parked_main(sys.argv)
    elif '--register' in sys.argv:
        register_main(sys.argv)
    elif '--closure' in sys.argv:
        closure_main(sys.argv)
    else:
        main()
