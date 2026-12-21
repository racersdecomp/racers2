#!/usr/bin/env python
"""Extra dashboard datasets: exe_score, causes, checks, names, endgame, layout, wholeexe, quality, wholeexe_history (counts and plain-word plan text only;
the dashboard is PUBLIC: no game content, file names, class names, addresses, header values or import names).

  python tools/progress_extra.py [--build DIR] [--json reccmp.json] [--src DIR] [--selftest]     (needs tools/env.sh)
  python tools/progress_extra.py --backfill      rebuild the old part of wholeexe_history.json (see below), nothing else

Runs tools/exe_score.py, tools/headline_audit.py, tools/diffsites.py --all and tools/counts.py on the build (default
$LR2_BUILD / build; reccmp results from <build>/reccmp.json, which has the paired-thunk list beside it, else
$LR2_SHARED/notes/reccmp.json), counts placeholder identifiers in src/, reads tools/rename_applied.tsv and
tools/repair_ledger.tsv, and writes <progress out>/{exe_score,causes,checks,names,endgame,layout}.json (progress_common.OUT,
i.e. $LR2_SHARED/notes/progress). Reads summary.json there (run progress_data.py first; tools/postship.py does).
wholeexe.json is the dashboard's main board (op306): functions exact, whole-file bytes, one row per area with a status
(exact = nothing left, close = CLOSE_PCT or more, open = less). quality.json counts the tagged source forms left (TAGS)
and the placeholder names. wholeexe_history.json gets one row per ship commit: {t, commit, <key>: [matched, total]} plus
bss_gap (ours minus original, bytes), forms, unsure; a key is absent where it was not measured. --backfill fills the rows
from before the file existed: the notes repo's history of exe_score / layout / checks.json, and the tag counts of the last
pushed ship of each day (git grep); rows written by a ship are kept.
Temp files go under <build>/progress_extra_tmp. tools/postship.py runs this after the other progress_*.py scripts.
The plan steps (ENDGAME) and the cause wording (CAUSES) are hand-maintained here.
"""
import datetime
import glob
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import builddir  # noqa: E402
import progress_common  # noqa: E402

SHARED = progress_common.SHARED
OUT = progress_common.OUT

# PUBLIC TEXT: the ENDGAME plan list and the CAUSES wording below go to the public dashboard. Plain words only: no
# worker tags, class names, file names or addresses.
ENDGAME = [
    ('Matching flags and compiler setup', 'done',
     'The build flags and compiler settings that decide how the code is laid out now match the original, so later steps are '
     'measured against the right baseline.'),
    ('Definition order and wrong-object fixes', 'active',
     'Functions defined in a different order, or in a different source file, than the original move the whole address map. '
     'Most of these are done; a small remainder and the functions whose position has no source lever are left.'),
    ('Restore original names and clean up shared declarations', 'active',
     'Identifiers get their original names and devices that exist only to force a match are replaced by the real '
     'declarations. The rename and header window is in progress; a header change can move code in every file that includes '
     'it, so these land one at a time.'),
    ('Rewrite wrongly shaped functions and fix instruction order', 'done',
     'Per-function work from the original listing. Every function reached the original bytes on 2026-12-20.'),
    ('Final layout solve', 'active',
     'Place code and data at the original addresses: declaration counts, variable order and link order solved as one '
     'system.'),
    ('The tail: equivalence and runtime', 'todo',
     'Whatever still differs stays tested equivalent, backed by wider runtime tests inside the original game.'),
]
CAUSES = [  # diffsites class -> plain words
    ('EXTRA', 'Different code shape: extra or missing instructions'),
    ('SCHED', 'Same instructions in a different order'),
    ('X87', 'Floating-point stack order'),
    ('REG', 'Different register chosen'),
    ('SPILL', 'Different value kept in memory'),
    ('CONST-DATA', 'Different constant or data reference'),
    ('FRAME', 'Different stack frame size'),
    ('OPERAND-ORDER', 'Operands swapped'),
    ('BRANCH', 'Different branch layout'),
    ('CALL-INLINE', 'A function call on one side, copied-in code on the other'),
    ('NODIFF', 'No instruction difference found (size or padding only)'),
    ('OTHER', 'Other'),
]
EXE_ROWS = [
    ('Virtual-function tables identical, slot for slot', 'vtables_slot_identical', ''),
    ('Virtual-function slots pointing at the right function', 'vtable_slots_matching', ''),
    ('Paired global variables with identical starting contents', 'globals_content_identical', ''),
    ('Text strings of the original present in ours', 'strings_present', ''),
    ('Read-only data accounted for by a paired variable', 'rdata_bytes_covered', 'bytes'),
    ('Initialised data accounted for by a paired variable', 'data_bytes_covered', 'bytes'),
    ('Uninitialised data accounted for by a paired variable', 'bss_bytes_covered', 'bytes'),
    ('Uninitialised variables kept in the original order', 'bss_adjacent_order_kept', ''),
    ('Embedded resources identical', 'resources_identical', ''),
    ('Function code identical at the original address', 'fn_bytes_identical_in_place', 'bytes'),
]
KINDS = [
    ('functions', re.compile(r'^FUN_[0-9a-fA-F]{8}$')),
    ('vtable slots', re.compile(r'^VTable0x[0-9a-fA-F]+$')),
    ('classes', re.compile(r'^([cs]Unk\w*|cGmObj\w*|sFeObj\w*)$')),
    ('members', re.compile(r'^m_unk\w*$')),
    ('statics', re.compile(r'^s_([0-9a-f]{6}|unk\w*)$')),
    ('globals', re.compile(r'^(g_unk\w*|g_k0x\w*|c_unk\w*|g_\w*0x[0-9a-fA-F]+\w*)$')),
]
# The whole-exe board. (key, group, area, unit, exe_score json key or None = computed in whole_rows)
CLOSE_PCT = 95.0
WHOLE = [
    ('place', 'Code', 'Function code at the original address', 'bytes', 'fn_bytes_identical_in_place'),
    ('modulo', 'Code', 'Function code identical once addresses are set aside', 'bytes', 'fn_bytes_identical_modulo_placement_and_content'),
    ('order', 'Code', 'Functions in the original order', '', None),
    ('vtables', 'Data', 'Virtual-function tables, slot for slot', '', 'vtables_slot_identical'),
    ('rdata', 'Data', 'Read-only data accounted for by a paired variable', 'bytes', 'rdata_bytes_covered'),
    ('data', 'Data', 'Initialised data accounted for by a paired variable', 'bytes', 'data_bytes_covered'),
    ('bss', 'Data', 'Uninitialised data accounted for by a paired variable', 'bytes', 'bss_bytes_covered'),
    ('bss_size', 'Data', 'Uninitialised data size', 'bytes', None),
    ('bss_order', 'Data', 'Uninitialised variables next to their original neighbour, in order', '', 'bss_adjacent_order_kept'),
    ('strings', 'Data', 'Text strings present', '', 'strings_present'),
    ('imports', 'File', 'Imported system functions', '', 'imports_matching'),
    ('resources', 'File', 'Embedded resources', '', 'resources_identical'),
    ('header', 'File', 'File header fields', '', 'pe_header_fields_equal'),
    ('sections', 'File', 'Section table entries', '', 'pe_sections_equal'),
    ('file_size', 'File', 'File size', 'bytes', None),
    ('rich', 'File', 'Object files recorded by the linker, per compiler build', '', 'rich_objects'),
]
# Tagged source forms: (key, plain words, what it is, regex on the comment). First match wins, one per comment line.
TAGS = [
    ('standin', 'Stand-ins for lost code', 'Code that replaces something the original compiled and then threw away', r'\bSTAND-IN\b'),
    ('debug', 'Compiled-out debug code', 'Empty blocks where debug code most likely was', r'\bDEAD-DEBUG-PAD\b'),
    ('pads', 'Padding', 'Declarations or empty calls that only shift the compiler\'s counters', r'\b(?:TEMP-HEADER|UNIT-COUNT|INLINE)-PAD\b'),
    ('matchonly', 'Other match-only forms', 'Written this way only because the bytes need it', r'\bmatch-only\b|\bDOUBLE-AUTHOR\b'),
    ('unsure', 'Unsure forms', 'Plausible spelling, type or scope, not confirmed', r'\bUNSURE-(?!NAME\b)[A-Z]+\b'),
    ('unsure_name', 'Unsure names', 'Best-guess names with no direct evidence', r'\bUNSURE-NAME\b'),
]
FITTED = ('standin', 'debug', 'pads', 'matchonly')      # history series "forms"; "unsure" is its own series
TAG_GREP = r'(//|/\*).*(match-only|STAND-IN|DOUBLE-AUTHOR|UNSURE-[A-Z]+|[A-Z]-PAD)'
HISTORY = 'wholeexe_history.json'
TOK = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[A-Za-z_]\w*', re.S)
TOT_RE = re.compile(r'(\d+) game functions below 100%.*?(\d+) original bytes, (\d+) unmatched bytes')
CLS_RE = re.compile(r'^\| ([A-Z0-9-]+) \| (\d+) \| (\d+) \| \d+ \|$', re.M)


def run(*a):
    r = subprocess.run([sys.executable] + list(a), capture_output=True, text=True, errors='replace')
    if r.returncode:
        print('FAILED', a, r.stderr[-400:])
    return r.stdout


def placeholders(src):
    seen = {k: set() for k, _ in KINDS}
    for f in glob.glob(os.path.join(src, '**', '*.[ch]*'), recursive=True):
        for t in TOK.findall(open(f, encoding='latin-1').read()):
            if t[0] in '/"\'':
                continue
            for k, r in KINDS:
                if r.match(t):
                    seen[k].add(t)
                    break
    return {k: len(v) for k, v in seen.items()}


def applied():
    n = {}
    for l in open(os.path.join(HERE, 'rename_applied.tsv'), encoding='utf-8'):
        if l.startswith('#') or '\t' not in l:
            continue
        st = l.split('\t')[0].split(':')[-1]
        n[st] = n.get(st, 0) + 1
    return n


def ledger():
    p = os.path.join(HERE, 'repair_ledger.tsv')
    if not os.path.exists(p):
        return 0
    return len({l.split('\t')[0] for l in open(p, encoding='utf-8') if l.startswith('0x')})


def parse_diffsites(md):
    """diffsites.md text -> (functions, original_bytes, differing_bytes, {class: (functions, bytes)})"""
    tot = TOT_RE.search(md)
    if not tot:
        raise ValueError('diffsites.md: totals line not found')
    cls = {r[0]: (int(r[1]), int(r[2])) for r in CLS_RE.findall(md)}
    return int(tot.group(1)), int(tot.group(2)), int(tot.group(3)), cls


def cause_rows(total, cls):
    crow = [{'order': i + 1, 'cause': w, 'functions': cls.get(c, (0, 0))[0], 'bytes_differing': cls.get(c, (0, 0))[1]}
            for i, (c, w) in enumerate(CAUSES)]
    assert sum(r['functions'] for r in crow) == total, 'cause rows do not sum to the census total (%d; classes with no row: %s)' % (
        total, ', '.join(sorted(set(cls) - {c for c, _ in CAUSES})) or 'none')
    return crow


def exe_rows(e):
    return [{'order': i + 1, 'area': a, 'matched': e[k][0], 'total': e[k][1], 'unit': u,
             'pct': round(100.0 * e[k][0] / e[k][1], 1) if e[k][1] else None} for i, (a, k, u) in enumerate(EXE_ROWS)]


def names_rows(ph):
    return [
        {'order': 1, 'kind': 'Functions', 'placeholder': ph['functions']},
        {'order': 2, 'kind': 'Global and static variables', 'placeholder': ph['globals'] + ph['statics']},
        {'order': 3, 'kind': 'Class members', 'placeholder': ph['members']},
        {'order': 4, 'kind': 'Classes', 'placeholder': ph['classes']},
    ]


def endgame_rows():
    return [{'order': i + 1, 'step': s_, 'status': st, 'detail': d} for i, (s_, st, d) in enumerate(ENDGAME)]


def layout_rows(L):
    """layoutscore --json (counts only) -> dashboard rows: {order, measure, value, total, unit}."""
    c, d, i = L['code'], L['data'], L['init']
    return [
        {'order': 1, 'measure': 'Paired functions in the original order', 'value': c['in_original_order'], 'total': c['paired'], 'unit': ''},
        {'order': 2, 'measure': 'Paired functions displaced from the original order', 'value': c['displaced'], 'total': c['paired'], 'unit': ''},
        {'order': 3, 'measure': 'Uninitialised data short of the original size', 'value': max(0, d['.bss']['size_original'] - d['.bss']['size_ours']),
         'total': d['.bss']['size_original'], 'unit': 'bytes'},
        {'order': 4, 'measure': 'Extra start-up initialisers over the original', 'value': max(0, i['our_initialisers'] - i['original_initialisers']),
         'total': i['original_initialisers'], 'unit': ''},
    ]


def status(m, t, equal=True):
    if m == t and equal:
        return 'exact'
    return 'close' if t and 100.0 * m / t >= CLOSE_PCT else 'open'


def size_pair(ours, orig):
    """a size as matched / total: the total is the original, every byte too many or too few counts as unmatched"""
    return [max(0, orig - abs(ours - orig)), orig]


def whole_rows(e, order):
    """exe_score --json-row dict + [functions in order, functions] -> dashboard rows. A figure exe_score did not give is left out."""
    calc = {'order': order, 'bss_size': size_pair(*e['bss_size']), 'file_size': size_pair(*e['file_size']) if 'file_size' in e else None}
    out = []
    for key, group, area, unit, src in WHOLE:
        mt = e.get(src) if src else calc[key]
        if not mt or not mt[1]:
            continue
        eq = {'imports': e.get('imports_equal') and e.get('imports_same_order'), 'rich': e.get('rich_equal')}.get(key, True)
        row = {'key': key, 'group': group, 'area': area, 'matched': mt[0], 'total': mt[1], 'unit': unit,
               'pct': 100.0 * mt[0] / mt[1], 'status': status(mt[0], mt[1], eq)}
        if key in ('bss_size', 'file_size'):
            row['difference'] = e[key][0] - e[key][1]
        out.append(row)
    return out


def function_counts(doc):
    """reccmp json -> every annotated function (game and library): total, exact, unscored. The unscored ones are in the
    comparison but get no row; they count as neither exact nor different."""
    rows = [x for x in doc['data'] if x.get('type') == 1 and isinstance(x.get('matching'), (int, float)) and not x.get('stub')]
    total = max(doc.get('function_count') or 0, len(rows))
    exact = sum(1 for x in rows if x['matching'] == 1.0 and not x.get('effective'))
    return {'total': total, 'exact': exact, 'unscored': total - len(rows), 'different': len(rows) - exact}


def tag_counts(lines):
    rx = [(k, re.compile(r)) for k, _, _, r in TAGS]
    n = dict.fromkeys((k for k, _ in rx), 0)
    for l in lines:
        m = re.search(r'//|/\*', l)
        for k, r in rx if m else ():
            if r.search(l, m.start()):
                n[k] += 1
                break
    return n


def src_lines(src):
    for f in glob.glob(os.path.join(src, '**', '*.[ch]*'), recursive=True):
        with open(f, encoding='latin-1') as fh:
            yield from fh


def quality_rows(n, ph):
    rows = [{'order': i + 1, 'form': w, 'detail': d, 'count': n[k], 'group': 'forms' if k in FITTED else 'unsure'}
            for i, (k, w, d, _) in enumerate(TAGS)]
    return rows + [{'order': len(rows) + 1, 'form': 'Placeholder names', 'detail': 'Functions, variables, members and classes still without a real name',
                    'count': sum(ph.values()) - ph['vtable slots'], 'group': 'unsure'}]


def tag_series(n):
    return {'forms': sum(n[k] for k in FITTED), 'unsure': sum(n.values()) - sum(n[k] for k in FITTED)}


def history_row(t, commit, rows, bss_size, n):
    r = {'t': t, 'commit': commit}
    r.update({x['key']: [x['matched'], x['total']] for x in rows if x['key'] != 'bss_size'})
    r['bss_gap'] = bss_size[0] - bss_size[1]
    r.update(tag_series(n))
    return r


def merge_history(old, new):
    """one row per commit, newest measurement wins; sorted by time (compared as instants)"""
    by = {r['commit']: r for r in old}
    by.update({r['commit']: r for r in new})
    return sorted(by.values(), key=lambda r: datetime.datetime.fromisoformat(r['t']))


def write_history(new):
    p = os.path.join(OUT, HISTORY)
    old = []
    if os.path.exists(p):
        with open(p, encoding='utf-8') as f:    # an unreadable file stops here: never replace the history with one row
            old = json.load(f)
    rows = merge_history(old, new)
    with open(p + '.tmp', 'w', encoding='utf-8') as f:
        f.write('[\n' + ',\n'.join(json.dumps(r) for r in rows) + '\n]\n')
    os.replace(p + '.tmp', p)
    print(HISTORY, len(rows), 'rows')


def git(cwd, *a):
    r = subprocess.run(['git', '-C', cwd] + list(a), capture_output=True, text=True, encoding='utf-8', errors='replace')
    return r.stdout if r.returncode == 0 else ''


def backfill():
    notes = os.path.join(SHARED, 'notes')
    key = {a: next((w[0] for w in WHOLE if w[4] == k), None) for a, k, _ in EXE_ROWS}
    out, last = [], None

    def at(h, name):
        try:
            return json.loads(git(notes, 'show', '%s:progress/%s.json' % (h, name)))
        except ValueError:
            return None
    for l in reversed(git(notes, 'log', '--format=%H %cI', '--', 'progress/exe_score.json').splitlines()):
        h, t = l.split()
        rows = at(h, 'exe_score')
        if not rows:
            continue
        r = {key[x['area']]: [x['matched'], x['total']] for x in rows if key.get(x['area']) and x['total']}
        c, lay = at(h, 'checks'), at(h, 'layout')
        if c and 'bss_ours' in c[0]:
            r['bss_gap'] = c[0]['bss_ours'] - c[0]['bss_original']
        if lay:
            r['order'] = [lay[0]['value'], lay[0]['total']]
        pairs = r.get('bss_order', [0, 0])[1]
        if last and pairs < last.get('bss_order', [0, 0])[1] / 2:
            continue            # a run whose variable pairing broke (2026-11-28 11:43: 593 pairs, 4250 before and after)
        if r != last:
            out.append(dict({'t': t, 'commit': 'notes-' + h[:10]}, **r))
            last = r
    days = {}
    for e in json.load(open(os.path.join(OUT, 'ships.json'))):
        if e.get('ok') and e.get('pushed'):
            days[e['time'][:10]] = e
    for e in days.values():
        n = tag_counts(git(ROOT, 'grep', '-hE', TAG_GREP, e['commit'], '--', 'src').splitlines())
        if sum(n.values()):
            t = git(ROOT, 'show', '-s', '--format=%cI', e['commit']).strip()
            out.append(dict({'t': t, 'commit': 'tags-' + e['commit']}, **tag_series(n)))
    write_history(out)


def dump(name, rows):
    json.dump(rows, open(os.path.join(OUT, name + '.json'), 'w'), indent=1)
    print(name, json.dumps(rows)[:300])


def main(argv):
    import argparse
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', default=builddir.default())
    ap.add_argument('--json', help='reccmp.json (default: <build>/reccmp.json, else $LR2_SHARED/notes/reccmp.json)')
    ap.add_argument('--src', default=os.path.join(ROOT, 'src'))
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--backfill', action='store_true')
    a = ap.parse_args(argv)
    if a.selftest:
        return selftest()
    if a.backfill:
        return backfill()
    bdir = os.path.abspath(a.build)
    builddir.say(bdir)
    tmp = os.path.join(bdir, 'progress_extra_tmp')
    os.makedirs(tmp, exist_ok=True)
    js = a.json or next((p for p in (os.path.join(bdir, 'reccmp.json'), os.path.join(SHARED, 'notes', 'reccmp.json'))
                         if os.path.exists(p)), os.path.join(bdir, 'reccmp.json'))
    for f in ('exe.json', 'audit.json', 'layout.json'):       # a failed tool must not pass off the previous ship's figures
        if os.path.exists(os.path.join(tmp, f)):
            os.remove(os.path.join(tmp, f))
    ej, aj = os.path.join(tmp, 'exe.json'), os.path.join(tmp, 'audit.json')
    T = os.path.join(HERE)
    run(os.path.join(T, 'exe_score.py'), '--build', bdir, '--out', os.path.join(tmp, 'exe_score.md'), '--json-row', ej)
    run(os.path.join(T, 'headline_audit.py'), '--build', bdir, '--out', os.path.join(tmp, 'headline_audit.md'), '--json', aj)
    print(run(os.path.join(T, 'diffsites.py'), '--all', '--json', js).strip()[-200:])
    counts = run(os.path.join(T, 'counts.py'), js)
    m = re.search(r'at 100%: (\d+) of (\d+).*100%\* (\d+)', counts)
    headline, game, starred = int(m.group(1)), int(m.group(2)), int(m.group(3))

    e = json.load(open(ej))
    dump('exe_score', exe_rows(e))

    if not os.path.exists(os.path.join(SHARED, 'notes', 'diffsites.md')): raise SystemExit('progress_extra.py: needs ' + os.path.join(SHARED, 'notes', 'diffsites.md') + ' (local notes data, not in the repo)')
    md = open(os.path.join(SHARED, 'notes', 'diffsites.md'), encoding='utf-8').read()
    nfun, nbytes, dbytes, cls = parse_diffsites(md)
    dump('causes', cause_rows(nfun, cls))

    au = json.load(open(aj))['counts']
    g = lambda r, c: au.get('%s/%s' % (r, c), 0)
    ap_, ph = applied(), placeholders(a.src)
    s = json.load(open(os.path.join(OUT, 'summary.json')))[0]
    dump('checks', [{
        'headline': headline, 'game_functions': game, 'starred': starred,
        'audit_raw': g('100', 'RAW'), 'audit_paired': g('100', 'MASK-PAIRED'), 'audit_content': g('100', 'MASK-CONTENT'),
        'audit_unpaired': g('100', 'MASK-UNPAIRED'), 'audit_different': g('100', 'DIFFERENT') + g('100', 'NO-PAIR'),
        'audit_confirmed': g('100', 'RAW') + g('100', 'MASK-PAIRED') + g('100', 'MASK-CONTENT'),
        'below_identical': g('below', 'RAW') + g('below', 'MASK-PAIRED') + g('below', 'MASK-CONTENT'),
        'nonexact_functions': nfun, 'nonexact_bytes': nbytes, 'differing_bytes': dbytes,
        'differing_pct': round(100.0 * dbytes / s['game_set_bytes'], 1),
        'expected_drops': ledger(), 'names_applied': sum(ap_.values()),
        'imports_equal': 'yes' if e['imports_equal'] else 'no', 'header_field_diffs': e['pe_header_field_diffs'],
        'bss_ours': e['bss_size'][0], 'bss_original': e['bss_size'][1],
    }])
    dump('names', names_rows(ph))
    dump('endgame', endgame_rows())
    lj = os.path.join(tmp, 'layout.json')
    run(os.path.join(T, 'layoutscore.py'), '--build', bdir, '--json', lj)
    order = None
    if os.path.exists(lj):
        L = json.load(open(lj))
        dump('layout', layout_rows(L))
        order = [L['code']['in_original_order'], L['code']['paired']]
    else:
        print('layout: layoutscore produced no json; dataset skipped')
    n, rows = tag_counts(src_lines(a.src)), whole_rows(e, order)
    now = datetime.datetime.now().astimezone().isoformat(timespec='seconds')
    dump('wholeexe', {'updated': now, 'file_bytes': e['file_bytes_identical'], 'functions': function_counts(json.load(open(js))),
                      'close_pct': CLOSE_PCT, 'rows': rows})
    dump('quality', quality_rows(n, ph))
    hr = history_row(now, git(ROOT, 'rev-parse', '--short=7', 'HEAD').strip(), rows, e['bss_size'], n)
    hr['file'] = e['file_bytes_identical']
    write_history([hr])
    return 0


def selftest():
    bad = 0

    def chk(ok, what):
        nonlocal bad
        if not ok:
            bad += 1
            print('SELFTEST FAIL', what)
    md = ('x\n\n12 game functions below 100% (reccmp.json q), 3456 original bytes, 789 unmatched bytes (size x (100-score)).\n\n'
          '| class | functions | bytes | other |\n|---|---|---|---|\n'
          '| EXTRA | 5 | 100 | 7 |\n| SCHED | 4 | 50 | 1 |\n| X87 | 2 | 9 | 0 |\n| OTHER | 1 | 3 | 0 |\n')
    n, ob, db, cls = parse_diffsites(md)
    chk((n, ob, db) == (12, 3456, 789), 'totals %s' % ((n, ob, db),))
    chk(cls.get('EXTRA') == (5, 100) and cls.get('X87') == (2, 9) and 'class' not in cls, 'class rows %s' % cls)
    cr = cause_rows(n, cls)
    chk(sum(r['functions'] for r in cr) == 12 and len(cr) == len(CAUSES), 'cause rows sum')
    chk(all(set(r) == {'order', 'cause', 'functions', 'bytes_differing'} for r in cr), 'cause shape')
    try:
        cause_rows(13, cls)
        chk(False, 'mismatched census total not caught')
    except AssertionError:
        pass
    import diffsites
    keys = [c for c, _ in CAUSES]
    chk(len(keys) == len(set(keys)) and set(keys) == set(diffsites.CLASSES) | {'NODIFF'},
        'every diffsites class needs exactly one cause row: %s' % sorted(set(keys) ^ (set(diffsites.CLASSES) | {'NODIFF'})))
    e = {k: [1, 4] for _, k, _ in EXE_ROWS}
    e[EXE_ROWS[0][1]] = [0, 0]
    xr = exe_rows(e)
    chk(xr[1]['pct'] == 25.0 and xr[0]['pct'] is None and set(xr[0]) == {'order', 'area', 'matched', 'total', 'unit', 'pct'}, 'exe shape')
    nr = names_rows({k: 2 for k, _ in KINDS})
    chk([r['placeholder'] for r in nr] == [2, 4, 2, 2] and set(nr[0]) == {'order', 'kind', 'placeholder'}, 'names shape')
    er = endgame_rows()
    chk(len(er) == len(ENDGAME) and set(er[0]) == {'order', 'step', 'status', 'detail'}
        and {r['status'] for r in er} <= {'done', 'active', 'todo'}, 'endgame shape')
    lr = layout_rows({'code': {'in_original_order': 5, 'paired': 8, 'displaced': 3},
                      'data': {'.bss': {'size_original': 100, 'size_ours': 40}}, 'init': {'original_initialisers': 9, 'our_initialisers': 12}})
    chk([r['value'] for r in lr] == [5, 3, 60, 3] and set(lr[0]) == {'order', 'measure', 'value', 'total', 'unit'}, 'layout shape')
    e2 = {k: [1, 4] for *_, k in WHOLE if k}
    e2.update(bss_size=[96, 100], file_size=[104, 100], rich_objects=[5, 5], rich_equal=False, resources_identical=[5, 5])
    wr = {x['key']: x for x in whole_rows(e2, [5, 8])}
    chk(len(wr) == len(WHOLE) and wr['bss_size']['matched'] == 96 and wr['bss_size']['difference'] == -4 and wr['file_size']['matched'] == 96
        and wr['bss_size']['status'] == 'close' and wr['rich']['status'] == 'close' and wr['resources']['status'] == 'exact'
        and wr['order']['status'] == 'open', 'whole rows')
    chk('order' not in {x['key'] for x in whole_rows(e2, None)}, 'an unmeasured area is left out')
    fc = function_counts({'function_count': 5, 'data': [{'type': 1, 'matching': 1.0}, {'type': 1, 'matching': 0.99, 'effective': True},
                                                        {'type': 1, 'matching': 1.0}, {'type': 5, 'matching': 0.5}]})
    chk(fc == {'total': 5, 'exact': 2, 'unscored': 2, 'different': 1}, 'function counts %s' % fc)
    tc = tag_counts(['int a; // UNSURE-NAME UNSURE-TYPE', 'x(); // match-only DEAD-DEBUG-PAD', '// UNSURE-NAME', 's = "STAND-IN";', '/* INLINE-PAD */'])
    chk(tc == {'standin': 0, 'debug': 1, 'pads': 1, 'matchonly': 0, 'unsure': 1, 'unsure_name': 1}, 'tags %s' % tc)
    chk(tag_series(tc) == {'forms': 2, 'unsure': 2}, 'tag series')
    mh = merge_history([{'t': '2026-01-02T00:00:00+00:00', 'commit': 'b', 'v': 1}], [{'t': '2026-01-01T23:00:00-05:00', 'commit': 'c'},
                       {'t': '2026-01-01T00:00:00+00:00', 'commit': 'a'}, {'t': '2026-01-02T00:00:00+00:00', 'commit': 'b', 'v': 2}])
    chk([r['commit'] for r in mh] == ['a', 'b', 'c'] and mh[1]['v'] == 2, 'history merge')
    chk(placeholders(os.path.join(ROOT, 'src')).keys() == {k for k, _ in KINDS}, 'placeholder kinds')
    chk(os.path.exists(os.path.join(HERE, 'rename_applied.tsv')) and isinstance(applied(), dict) and ledger() >= 0, 'tsv readers')
    print('selftest: %d failures' % bad)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
