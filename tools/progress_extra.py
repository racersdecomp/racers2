#!/usr/bin/env python
"""Extra dashboard datasets: exe_score, causes, checks, names, endgame, layout (counts and plain-word plan text only;
the dashboard is PUBLIC: no game content, file names, class names, addresses, header values or import names).

  python tools/progress_extra.py [--build DIR] [--json reccmp.json] [--src DIR] [--selftest]     (needs tools/env.sh)

Runs tools/exe_score.py, tools/headline_audit.py, tools/diffsites.py --all and tools/counts.py on the build (default
$LR2_BUILD / build; reccmp results from <build>/reccmp.json, which has the paired-thunk list beside it, else
$LR2_SHARED/notes/reccmp.json), counts placeholder identifiers in src/, reads tools/rename_applied.tsv and
tools/repair_ledger.tsv, and writes <progress out>/{exe_score,causes,checks,names,endgame,layout}.json (progress_common.OUT,
i.e. $LR2_SHARED/notes/progress). Reads summary.json there (run progress_data.py first; tools/postship.py does).
Temp files go under <build>/progress_extra_tmp. tools/postship.py runs this after the other progress_*.py scripts.
The plan steps (ENDGAME) and the cause wording (CAUSES) are hand-maintained here from notes/endgame_plan.md.
"""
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
    ('Rewrite wrongly shaped functions and fix instruction order', 'active',
     'Per-function work from the original listing: the largest share of the bytes left. Functions with the right '
     'instructions in a different order wait for research into how the compiler breaks ties.'),
    ('Final layout solve', 'todo',
     'Once declarations stop changing, place code and data at the original addresses: declaration counts, variable '
     'order and link order solved as one system.'),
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
    a = ap.parse_args(argv)
    if a.selftest:
        return selftest()
    bdir = os.path.abspath(a.build)
    builddir.say(bdir)
    tmp = os.path.join(bdir, 'progress_extra_tmp')
    os.makedirs(tmp, exist_ok=True)
    js = a.json or next((p for p in (os.path.join(bdir, 'reccmp.json'), os.path.join(SHARED, 'notes', 'reccmp.json'))
                         if os.path.exists(p)), os.path.join(bdir, 'reccmp.json'))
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
    if os.path.exists(lj):
        dump('layout', layout_rows(json.load(open(lj))))
    else:
        print('layout: layoutscore produced no json; dataset skipped')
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
    chk(placeholders(os.path.join(ROOT, 'src')).keys() == {k for k, _ in KINDS}, 'placeholder kinds')
    chk(os.path.exists(os.path.join(HERE, 'rename_applied.tsv')) and isinstance(applied(), dict) and ledger() >= 0, 'tsv readers')
    print('selftest: %d failures' % bad)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
