#!/usr/bin/env python
"""Expected drops of a correct-over-percent change (hdr1, 2026-11-22).

A branch whose change is shown RIGHT by the original listing / PS2 symbols may knock other functions off 100% (G10 symbol
count, D10 bucket, COMDAT fold, inline budget). It lists each such function in a TSV file committed on the branch, e.g.
tools/expected_drops/<tag>.tsv, and submits with `tools/queue.sh submit BRANCH --expect-drops FILE`:

  # address  old   mechanism                       evidence of correctness
  0x4a1230   100   G10 symbol count (+1 member)    PS2 cFoo.h declares Bar(); original listing calls it
  vtable 0x534814 100  ...                         (vtables: write `vtable 0x...` or just the address)

Columns are TAB-separated (runs of 2+ spaces also work); '#' starts a comment. Address is required, mechanism and
evidence must not be empty (a drop with no evidence is reverted, not listed).

land.py check e then reports listed drops as INFO and FAILS only on unlisted ones; the landing line records the count; every
accepted drop is appended to tools/repair_ledger.tsv (address, function, old, new, landing, mechanism, evidence) in the land
commit. precheck.py --expect-drops FILE does the same split locally.

Accepted drops must also pass verification at land time (sco13): equiv.py on every listed score drop from 100, and a real
PASS of the hooked race divergence check when a physics / collision unit (tools/race_units.tsv) is involved.
tools/gate_waivers.tsv holds the rows that are never a regression (library pairing artefacts).
tools/g10watch.txt (son212): a score change or 100 <-> 100* flip of a watch row is never a regression and is not listed;
a watch row that is removed or stubbed still is.

  python tools/expected_drops.py FILE        validate a file (exit 1 on a bad row)
  python tools/expected_drops.py --verify FILE   equiv on FILE's addresses + which physics units it touches (needs a
                                             cmp.sh build; what land.py will run)
  python tools/expected_drops.py --dedupe    dedupe tools/repair_ledger.tsv (key: address + mechanism); appends dedupe too
  python tools/expected_drops.py --selftest
"""
import fnmatch
import json
import os
import re
import subprocess
import sys
import lr2paths

FOLD_HINT_PREFIX = 'fold group survivor changed'
LEDGER = os.path.join('tools', 'repair_ledger.tsv')
LEDGER_HEAD = '# address\tfunction\told\tnew\tlanding\tmechanism\tevidence\n'
_ADDR = re.compile(r'^(?:vtable\s+)?(0x[0-9a-fA-F]+)\b')


def parse_text(text):
    """-> ({address int: {'old', 'mechanism', 'evidence'}}, [error lines])"""
    rows, errs = {}, []
    for n, line in enumerate(text.splitlines(), 1):
        s = line.split('#', 1)[0].rstrip() if not line.lstrip().startswith('#') else ''
        if not s.strip():
            continue
        cols = [c.strip() for c in (s.split('\t') if '\t' in s else re.split(r'\s{2,}', s.strip()))]
        cols = [c for c in cols if c != '']
        m = _ADDR.match(cols[0]) if cols else None
        if not m:
            errs.append('line %d: no address: %s' % (n, line.strip()[:80]))
            continue
        if len(cols) < 4:
            errs.append('line %d: need address, old score, mechanism, evidence (%d columns)' % (n, len(cols)))
            continue
        rows[int(m.group(1), 16)] = {'old': cols[1], 'mechanism': cols[2], 'evidence': ' '.join(cols[3:])}
    return rows, errs


def load(path):
    return parse_text(open(path, errors='replace').read())


def drop_addr(line):
    m = _ADDR.match(line.strip())
    return int(m.group(1), 16) if m else None


def split(details, expected):
    """details: the check e detail lines; -> (expected lines, unexpected lines). The fold-survivor hint line is dropped
    when every drop is listed (it only explains the drops above it)."""
    exp, unexp = [], []
    for d in details:
        if d.startswith(FOLD_HINT_PREFIX):
            continue
        a = drop_addr(d)
        (exp if a is not None and a in expected else unexp).append(d)
    if unexp and any(d.startswith(FOLD_HINT_PREFIX) for d in details):
        unexp += [d for d in details if d.startswith(FOLD_HINT_PREFIX)]
    return exp, unexp


def ledger_rows(exp_lines, expected, landing):
    """-> TSV rows for tools/repair_ledger.tsv"""
    out = []
    for d in exp_lines:
        a = drop_addr(d)
        r = expected[a]
        m = re.match(r'^(?:vtable\s+)?0x[0-9a-fA-F]+\s+(.*?):\s+100%\s+->\s+(.*)$', d.strip())
        name, new = (m.group(1), m.group(2)) if m else ('', d.strip())
        out.append('\t'.join(['0x%x' % a, name, r['old'], new, landing, r['mechanism'], r['evidence']]).replace('\n', ' ') + '\n')
    return out


def _key(row):
    c = row.rstrip('\n').split('\t')
    return (c[0].lower(), c[5].strip().lower()) if len(c) > 5 and not c[0].startswith('#') else None


def dedupe_rows(rows, seen=None):
    """drop rows whose (address, mechanism) key was seen already (tools21: every landing re-listed the carried rows)"""
    seen = set() if seen is None else seen
    out = []
    for r in rows:
        k = _key(r)
        if k is None or k not in seen:
            out.append(r)
            if k is not None:
                seen.add(k)
    return out


def append_ledger(root, rows):
    p = os.path.join(root, LEDGER)
    new = not os.path.exists(p)
    old = [] if new else open(p, errors='replace').read().splitlines(True)
    rows = dedupe_rows(rows, {k for k in map(_key, old) if k})
    with open(p, 'a', newline='\n') as f:
        if new:
            f.write(LEDGER_HEAD)
        f.writelines(rows)
    return p


def dedupe_file(root):
    """rewrite the ledger without duplicate (address, mechanism) rows; -> (lines before, after)"""
    p = os.path.join(root, LEDGER)
    lines = open(p, errors='replace').read().splitlines(True)
    keep = dedupe_rows(lines)
    with open(p, 'w', newline='\n') as f:
        f.writelines(keep)
    return len(lines), len(keep)


WAIVERS = os.path.join('tools', 'gate_waivers.tsv')
TIES = os.path.join('tools', 'tie_rows.tsv')
WATCH = os.path.join('tools', 'g10watch.txt')
RACE_UNITS = os.path.join('tools', 'race_units.tsv')
_SCORE_DROP = re.compile(r':\s+100%\s+->\s+[\d.]+%$')
_MARK = re.compile(r'//\s*(?:FUNCTION|STUB|SYNTHETIC|TEMPLATE):\s*\w+\s+(0x[0-9a-fA-F]+)')


def _rows(path):
    """first tab/space column of every non-comment line"""
    try:
        lines = open(path, errors='replace').read().splitlines()
    except OSError:
        return []
    return [l.split()[0] for l in lines if l.strip() and not l.lstrip().startswith('#')]


def waived(root):
    """{address}: tools/gate_waivers.tsv, never counted as a regression (precheck check e, ship.py)"""
    return {int(t, 16) for t in _rows(os.path.join(root, WAIVERS))}


def tied(root):
    """{address}: tools/tie_rows.tsv, rows that flip on unrelated header edits (the shared tie set, sco20)"""
    return {int(t, 16) for t in _rows(os.path.join(root, TIES))}


def watched(root):
    """{address}: tools/g10watch.txt, the header-count rows whose score may move (precheck check e, ship.py)"""
    return {int(t, 16) for t in _rows(os.path.join(root, WATCH))}


def watch_split(root, drops):
    """(watch, rest): a score drop (percent or effective-only) of a watch row; removed / stubbed rows and vtables stay."""
    rows, ok, rest = watched(root), [], []
    for d in drops:
        a = None if d.startswith('vtable') or 'not compared' in d or not d.startswith('0x') else drop_addr(d)
        (ok if a in rows else rest).append(d)
    return ok, rest


def tie_split(root, drops, changed):
    """(accepted, rest): a score drop of a tie-set row whose own .cpp the branch did not change is accepted.
    `changed`: repo-relative paths. Removed / stubbed rows are never accepted."""
    ties, ok, rest = tied(root), [], []
    for d in drops:
        a = None if d.startswith('vtable') or 'not compared' in d or not d.startswith('0x') else drop_addr(d)
        if a in ties and not any(u in {os.path.basename(c) for c in changed} for u in units_of(root, {a}) if u.endswith('.cpp')):
            ok.append(d)
        else:
            rest.append(d)
    return ok, rest


def units_of(root, addrs):
    """{file name under src/} that annotates one of the addresses"""
    out, src = set(), os.path.join(root, 'src')
    for f in lr2paths.src_names(srcdir=src):
        if f.endswith(('.cpp', '.h')) and f != 'stubs_auto.cpp':
            text = open(lr2paths.srcfile(f, src), errors='replace').read()
            if any(int(m.group(1), 16) in addrs for m in _MARK.finditer(text)):
                out.add(f)
    return out


def race_hits(root, changed, drop_addrs):
    """the changed files / dropped functions' units that tools/race_units.tsv lists as physics / collision"""
    pats = _rows(os.path.join(root, RACE_UNITS))
    names = {os.path.basename(c) for c in changed if c.startswith('src/')} | units_of(root, drop_addrs)
    return sorted(n for n in names if any(fnmatch.fnmatch(n, p) for p in pats))


def equiv_drops(root, exp_lines, build='build', timeout=None):
    """tools/equiv.py on every listed function that dropped from 100 in score -> (problems, note). DIFFERENT fails unless
    the class is hand-judged in tools/equiv_known.txt; anything equiv cannot decide is reported, not failed."""
    addrs = sorted({drop_addr(d) for d in exp_lines if _SCORE_DROP.search(d.strip()) and not d.startswith('vtable')})
    if not addrs:
        return [], ''
    import equiv_class
    exempt = equiv_class.no_result_exempt(os.path.join(root, 'tools', 'equiv_known.txt'))
    for a in addrs:
        if '0x%x' % a in exempt:
            print('  drop-equiv 0x%x not run: class=no-result in tools/equiv_known.txt' % a, flush=True)
    addrs = [a for a in addrs if '0x%x' % a not in exempt]
    if not addrs:
        return [], 'drop-equiv: only exempt rows'
    out = os.path.join(root, build, 'drop_equiv.json')
    if os.path.exists(out):
        os.remove(out)
    cmd = [sys.executable, os.path.join(root, 'tools', 'equiv.py'), '--build', os.path.join(root, build),
           '--json', out] + ['0x%x' % a for a in addrs]
    timeout = timeout or float(os.environ.get('LR2_LAND_EQUIV_TIMEOUT', '3600'))
    try:
        subprocess.run(cmd, cwd=root, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=timeout)
    except subprocess.TimeoutExpired:
        pass
    if not os.path.exists(out):
        return ['equiv on %d expected drops produced no result (run: python tools/equiv.py %s)' % (
            len(addrs), ' '.join('0x%x' % a for a in addrs[:8]))], 'drop-equiv NO-RESULT'
    res = json.load(open(out))
    res = res['results'] if isinstance(res, dict) else res
    known = equiv_class.load_known(os.path.join(root, 'tools', 'equiv_known.txt'))
    bad, counts = [], {}
    for r in res:
        v = r.get('verdict', '?')
        counts[v] = counts.get(v, 0) + 1
        desc = r.get('description', r.get('reason', ''))
        if v == 'DIFFERENT' and (r.get('class') or equiv_class.diff_class(desc)) not in known.get(str(r.get('address')).lower(), ()):
            bad.append('%s %s: %s' % (r.get('address'), r.get('name', ''), desc))
        elif v != 'EQUIVALENT':
            print('  drop-equiv %s %s: %s %s' % (r.get('address'), r.get('name', ''), v, desc[:200]), flush=True)
    note = 'drop-equiv %d: %s' % (len(addrs), ', '.join('%s %d' % kv for kv in sorted(counts.items())))
    if bad:
        return ['equiv DIFFERENT on expected drop(s) (read each; an artefact goes into tools/equiv_known.txt): '
                + ' / '.join(bad)[:900]], note
    return [], note


def race_verdict(root, changed, exp_lines, word):
    """word: the hooked race verdict of this land (PASS / FAIL / NO-VERDICT / None) -> (problems, note). A physics /
    collision change with accepted drops needs a real PASS (a plain land lets NO-VERDICT through)."""
    hits = race_hits(root, changed, {drop_addr(d) for d in exp_lines})
    if not exp_lines or not hits:
        return [], ''
    note = 'race-div needed (%s): %s' % (', '.join(hits[:4]) + (', ...' if len(hits) > 4 else ''), word or 'not run')
    if word == 'PASS' or word == 'FAIL':   # FAIL is already a land problem
        return [], note
    if word is None and os.environ.get('LR2_LAND_RTSMOKE') == '0':
        return [], note + ' (LR2_LAND_RTSMOKE=0)'
    return ['expected drops in physics / collision code (%s) need a hooked race divergence PASS, got %s '
            '(tools/rtgate.sh --race-div)' % (', '.join(hits[:6]), word or 'no run')], note


def selftest():
    fails = []
    rows, errs = parse_text('# c\n0x401000\t100\tG10 symbol count\tPS2 header\n'
                            'vtable 0x534814  100  COMDAT fold  real vtable in listing\n0x402000\t100\t\n')
    if sorted(rows) != [0x401000, 0x534814] or len(errs) != 1:
        fails.append('parse %r %r' % (sorted(rows), errs))
    det = ['0x401000 A::f: 100% -> 90.00%', "vtable 0x534814 A::`vftable': 100% -> not compared",
           '0x403000 C::g: 100% -> 50.00%', FOLD_HINT_PREFIX + ': run tools/icffold.py']
    e, u = split(det, rows)
    if len(e) != 2 or len(u) != 2:
        fails.append('split %r %r' % (e, u))
    e, u = split(det[:2] + det[3:], rows)
    if len(e) != 2 or u:
        fails.append('split all listed %r' % (u,))
    lr = ledger_rows(e, rows, 'w/x@abc1234 2026-11-22')
    if not (lr[0].startswith('0x401000\tA::f\t100\t90.00%\tw/x@abc1234') and 'COMDAT fold' in lr[1]):
        fails.append('ledger %r' % lr)
    r1 = ['0x1\tA\t100\t90%\tw/a@1\tG10\te\n', '0x1\tA\t100\t90%\tw/b@2\tG10\te\n', '0x1\tA\t100\t90%\tw/b@2\tD10\te\n']
    if len(dedupe_rows(r1)) != 2:
        fails.append('dedupe')
    import tempfile
    d = tempfile.mkdtemp()
    os.makedirs(os.path.join(d, 'tools'))
    append_ledger(d, r1[:1])
    append_ledger(d, r1)
    if len(open(os.path.join(d, LEDGER)).read().splitlines()) != 3:   # header + 2 distinct
        fails.append('append dedupe')
    os.makedirs(os.path.join(d, 'src'))
    with open(os.path.join(d, 'src', 'legowheel.cpp'), 'w') as f:
        f.write('// FUNCTION: LEGORACERS2 0x44b3d0\n')
    with open(os.path.join(d, 'tools', 'race_units.tsv'), 'w') as f:
        f.write('# c\nlegowheel*\nmaths.h\n')
    with open(os.path.join(d, 'tools', 'gate_waivers.tsv'), 'w') as f:
        f.write('# c\n0x527486\treason\n')
    if waived(d) != {0x527486}:
        fails.append('waivers')
    drop = ['0x44b3d0 X::f: 100% -> 96.00%']
    if race_hits(d, ['src/hud.cpp'], {0x44b3d0}) != ['legowheel.cpp'] or race_hits(d, ['src/maths.h'], set()) != ['maths.h']:
        fails.append('race hits')
    if not race_verdict(d, [], drop, 'NO-VERDICT')[0] or race_verdict(d, [], drop, 'PASS')[0] or race_verdict(d, ['src/hud.cpp'], [], None)[0]:
        fails.append('race verdict')
    with open(os.path.join(d, 'tools', 'g10watch.txt'), 'w') as f:
        f.write('# c\n0x401000  a.cpp  A::f\n')
    lines = ['0x401000 A::f: 100% -> effective match only (100%*, no longer exact)', '0x401000 A::f: 100% -> 90.00%',
             '0x401000 A::f: 100% -> not compared (removed / stub)', '0x403000 C::g: 100% -> 50.00%']
    if watch_split(d, lines) != (lines[:2], lines[2:]):
        fails.append('watch split %r' % (watch_split(d, lines),))
    print('expected_drops selftest: %s' % ('ok' if not fails else 'FAIL ' + '; '.join(fails)))
    return 1 if fails else 0


def main():
    a = sys.argv[1:]
    if a == ['--selftest']:
        return selftest()
    if a == ['--dedupe']:
        b, n = dedupe_file(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
        print('repair_ledger: %d -> %d lines' % (b, n))
        return 0
    if len(a) == 2 and a[0] == '--verify':
        root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        rows, errs = load(a[1])
        lines = ['0x%x x: 100%% -> 0.00%%' % x for x in sorted(rows)]
        problems, note = equiv_drops(root, lines)
        changed = subprocess.run(['git', 'diff', '--name-only', 'integration...HEAD'], cwd=root, capture_output=True,
                                 text=True).stdout.splitlines()
        hits = race_hits(root, changed, set(rows))
        print(note)
        print('race-div needed (tools/rtgate.sh --race-div): %s' % (', '.join(hits) or 'no'))
        for p in errs + problems:
            print('expected_drops: ' + p)
        return 1 if errs or problems else 0
    if len(a) != 1:
        print(__doc__)
        return 2
    rows, errs = load(a[0])
    for e in errs:
        print('expected_drops: ' + e)
    print('expected_drops: %d rows%s' % (len(rows), ', %d bad' % len(errs) if errs else ''))
    return 1 if errs else 0


if __name__ == '__main__':
    sys.exit(main())
