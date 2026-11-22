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

  python tools/expected_drops.py FILE        validate a file (exit 1 on a bad row)
  python tools/expected_drops.py --dedupe    dedupe tools/repair_ledger.tsv (key: address + mechanism); appends dedupe too
  python tools/expected_drops.py --selftest
"""
import os
import re
import sys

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
