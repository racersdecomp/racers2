#!/usr/bin/env python
"""symsweep.py - symbol-count sweep: does adding k dead locals at the top of a function change its score?

  python tools/symsweep.py 0xADDR [0xADDR ...] [--addrs-file F] [--jobs N] [--tsv OUT] [--keep]
  python tools/symsweep.py --rng-all [--rng-min 0] [--rng-max 99.999]     (every function below 100% with a random-number
                                                                         inline site, from notes/diffsites.tsv + a source scan)
  python tools/symsweep.py --inline-sites (0xADDR ... | --addrs-file F) [--tsv OUT]
  python tools/symsweep.py --selftest
--at-end (op54): put the k pads before the last top-level `return` (else the closing brace) instead of after the opening
brace. Own symbols keep their ids; only the inline-expansion symbols (numbered after ALL own symbols) move by k. A row that
moves here but not at the top has an own-vs-expansion tie: the lever is the COUNT of own symbols (any natural local / named
intermediate / reference local), while a row that moves only at the top needs own symbols shifted against each other.

--inline-sites (son9): instead of dead locals, add N calls of an empty inline function at the END of the body (before the
last top-level `return`, else before the closing brace): extra candidate inline sites, i.e. the inliner-budget state of the
caller. Columns: decl (helper declared, 0 calls: the G10 control), then N = 1,2,3,4,6,8,10,12,16,20,24,32. A function that
moves here while `decl` does not is one inline-site count away: find the REAL accessors / operators that supply the sites
(the pads themselves are never a patch).

Why (tie1, notes/workers/tie1.md): the operand order of the random-number inline's `imul` (and other hash-decided
commutative compares) depends on the CALLING function's user-symbol count mod 8, so k = 0..7 extra dead `int` locals right
after the opening brace flip it with no other code change. This tool measures all eight k for each function and prints

    addr  unit  base  k0..k7  best_k  best  others_moved_at_best_k

k = 0 is the unchanged source (= base). `others` lists the OTHER functions of the unit whose score moved at the best k
(padding shifts symbol ids of that function only; a nonempty list means the unit's numbering shifted too).
The winning k is a measurement, not a patch: the matcher realises it as real named locals.

Build: tools/fscore.py's compile path (same command line, snapshot of the build dir, reccmp scorer, machine CPU budget via
tools/slots.py class build). Needs a successful tools/cmp.sh in the build dir. NEVER writes src/: variants are compiled from
text in a private scratch directory.
"""
import argparse
import csv
import os
import re
import sys
import time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import fscore  # noqa: E402  (installs the pairing hook, provides Compiler / Scoring / snapshot)

K_MAX = 8
SITE_NS = [None, -1, 1, 2, 3, 4, 6, 8, 10, 12, 16, 20, 24, 32]    # None = unchanged, -1 = helper declared, no call
RNG_RE = re.compile(r'cRandomFloat|cRandomInt|GetRandomWrapper|\bFUN_inline_Random|\bNextRandom|\bRand\s*\(|\bRandom(?:Float|Int)\b')
IDENT = re.compile(r'[A-Za-z_]')


def body_open(text, addr):
    """index just after the '{' that opens the body of the function annotated 0xADDR (or None / -1 for several)."""
    hits = [m for m in fscore.ANN.finditer(text) if int(m.group(1), 16) == addr]
    if len(hits) != 1:
        return None
    i = text.index('\n', hits[0].end()) + 1
    depth = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c == '/' and text[i:i + 2] == '//':
            i = text.find('\n', i)
            if i < 0:
                return None
            continue
        if c == '/' and text[i:i + 2] == '/*':
            i = text.find('*/', i)
            if i < 0:
                return None
            i += 2
            continue
        if c == '"' or c == "'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == '\\' else 1
            i = j + 1
            continue
        if c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
        elif c == ';' and depth == 0:
            return None            # declaration, not a definition
        elif c == '{' and depth == 0:
            return i + 1
        i += 1
    return None


def pad_text(text, addr, k, at_end=False):
    """text with k dead initialised int locals inserted on the SAME line after the function's opening brace
    (no line numbers move). k = 0 -> unchanged. Returns None when the body cannot be located."""
    if k == 0:
        return text
    at = body_open(text, addr)
    if at is None:
        return None
    pads = ' '.join('int symsweep_pad%d = 0;' % i for i in range(k))
    if at_end:
        where = body_end(text, at)
        if where is None:
            return None
        return text[:where] + pads + ' ' + text[where:]
    return text[:at] + ' ' + pads + text[at:]


def body_end(text, at):
    """index of the last top-level `return` of the body opened at `at`, else of its closing brace (None if unbalanced)."""
    depth, last_ret, end = 1, None, None
    token = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]|\breturn\b', re.S)
    for m in token.finditer(text, at):
        t = m.group(0)
        if t == '{':
            depth += 1
        elif t == '}':
            depth -= 1
            if depth == 0:
                end = m.start()
                break
        elif t == 'return' and depth == 1:
            last_ret = m.start()
    if end is None:
        return None
    return last_ret if last_ret is not None else end


def site_text(text, addr, n):
    """--inline-sites variant: n = None unchanged; -1 helper only; n>0 n calls at the end of the body."""
    if n is None:
        return text
    at = body_open(text, addr)
    if at is None:
        return None
    where = body_end(text, at)
    if where is None:
        return None
    calls = 'symsweep_site(); ' * max(n, 0)
    ann = [m for m in fscore.ANN.finditer(text) if int(m.group(1), 16) == addr][0]
    line = text.rfind('\n', 0, ann.start()) + 1
    return (text[:line] + 'static inline void symsweep_site() {}\n' + text[line:where] + calls + text[where:])


def sweep_unit(unit, addrs, a, snap, base_text, comp, sc):
    """-> list of rows (dict) for the addresses of one unit"""
    jobs = []      # (addr, k, text)
    nk = len(SITE_NS) if a.inline_sites else K_MAX
    rows = {ad: {'addr': ad, 'unit': unit, 'scores': [None] * nk, 'note': ''} for ad in addrs}
    for ad in addrs:
        for k in range(nk):
            t = site_text(base_text, ad, SITE_NS[k]) if a.inline_sites else pad_text(base_text, ad, k, a.at_end)
            if t is None:
                rows[ad]['note'] = 'body not found'
                break
            jobs.append((ad, k, t))
    nj = max(1, min(a.jobs, len(jobs)))
    with fscore.cpu_hold(nj):
        with ThreadPoolExecutor(nj) as ex:
            objs = list(ex.map(lambda j: comp.compile(unit, j[2]), jobs))
    from permuter import coff
    allf = fscore.unit_funcs(base_text)
    objc = {}
    for (ad, k, _t), (obj, log) in zip(jobs, objs):
        if obj is None:
            rows[ad]['scores'][k] = -2.0          # compile failed
            continue
        o = coff.Obj(obj)
        objc[(ad, k)] = (obj, o)
        r = sc.score(ad, unit, obj, o)
        rows[ad]['scores'][k] = (r['ratio'] * 100 if r and r['ratio'] >= 0 else -1.0)
    for ad, row in rows.items():
        s = row['scores']
        if s[0] is None:
            continue
        row['base'] = s[0]
        best = max(range(nk), key=lambda k: (-9 if s[k] is None else s[k], -k))   # lowest k wins ties
        row['best_k'] = best
        row['best'] = s[best]
        row['others'] = []
        if best != 0 and (ad, best) in objc and (ad, 0) in objc:
            o0, ob = objc[(ad, 0)][1], objc[(ad, best)][1]
            for ox in allf:
                if ox == ad:
                    continue
                r0 = sc.score(ox, unit, objc[(ad, 0)][0], o0)
                r1 = sc.score(ox, unit, objc[(ad, best)][0], ob)
                if r0 and r1 and abs(r0['ratio'] - r1['ratio']) > 1e-9:
                    row['others'].append('%x:%.2f>%.2f' % (ox, 100 * r0['ratio'], 100 * r1['ratio']))
    return [rows[ad] for ad in addrs]


def fmt(row):
    if 'base' not in row:
        return '0x%x %-24s %s' % (row['addr'], row['unit'], row['note'] or 'no result')
    s = ' '.join('%6.2f' % x if x is not None and x >= 0 else '  FAIL' for x in row['scores'])
    verdict = 'PERFECT' if row['best'] >= 99.995 else ''
    return '0x%x %-24s base %6.2f | %s | best k=%d %6.2f %s others: %s' % (
        row['addr'], row['unit'], row['base'], s, row['best_k'], row['best'], verdict,
        ' '.join(row['others']) or '-')


def classify(row):
    """A = reaches 100 at some k, B = improves (>base+0.005) but not 100, C = no response"""
    if 'base' not in row:
        return 'X'
    if row['best'] >= 99.995 and row['base'] < 99.995:
        return 'A'
    if row['best'] > row['base'] + 0.005:
        return 'B'
    return 'C'


def run(a):
    bdir = os.path.abspath(a.build or os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build')))
    srcdir = os.path.join(ROOT, 'src')
    addrs = [int(x, 16) for x in a.addr]
    if a.addrs_file:
        addrs += [int(w, 16) for w in open(a.addrs_file).read().split() if re.match(r'^0x[0-9a-fA-F]+$', w)]
    if a.rng_all:
        ds = os.path.join(fscore.shared(), 'notes', 'diffsites.tsv')
        addrs += rng_candidates(srcdir, ds, a.rng_min, a.rng_max)
    addrs = list(dict.fromkeys(addrs))
    if not addrs:
        print('symsweep: no addresses')
        return 2
    by_unit = {}
    for ad in addrs:
        u = fscore.find_unit(ad, srcdir)
        if not u:
            print('symsweep: 0x%x has no annotation in src/*.cpp (skipped)' % ad)
            continue
        by_unit.setdefault(u[0], []).append(ad)
    snap = fscore.snapshot(bdir)
    comp = fscore.Compiler(snap)
    sc = fscore.Scoring(snap)
    rows = []
    t0 = time.time()
    try:
        for unit, ads in sorted(by_unit.items()):
            bad = fscore.baseline_check(sc, unit, ads)
            if bad and not a.force:
                for b in bad:
                    print('symsweep: REFUSING %s: %s' % (unit, b))
                continue
            base_text = fscore.read_text(os.path.join(srcdir, unit))
            for r in sweep_unit(unit, ads, a, snap, base_text, comp, sc):
                rows.append(r)
                print(fmt(r), flush=True)
    finally:
        if not a.keep:
            comp.cleanup()
    print('symsweep: %d functions in %d units, %.0f s; A=%d B=%d C=%d' % (
        len(rows), len(by_unit), time.time() - t0, *(sum(1 for r in rows if classify(r) == c) for c in 'ABC')),
        file=sys.stderr)
    if a.tsv:
        with open(a.tsv, 'w', newline='') as f:
            w = csv.writer(f, delimiter='\t')
            cols = ['n%s' % ('base' if n is None else 'decl' if n < 0 else n) for n in SITE_NS] if a.inline_sites else \
                ['k%d' % k for k in range(K_MAX)]
            w.writerow(['addr', 'unit', 'base'] + cols + ['best_k', 'best', 'class', 'others'])
            for r in rows:
                if 'base' in r:
                    w.writerow(['0x%x' % r['addr'], r['unit'], '%.2f' % r['base']] + ['%.2f' % x for x in r['scores']] +
                               [r['best_k'], '%.2f' % r['best'], classify(r), ' '.join(r['others'])])
    return 0


def selftest():
    ok = True

    def check(name, cond):
        nonlocal ok
        print('selftest %-40s %s' % (name, 'ok' if cond else 'FAIL'))
        ok = ok and cond
    src = ('// FUNCTION: LEGORACERS2 0x401000\nint A::f(int a,\n  int b = \"{\")\n{ // c {\n\treturn a;\n}\n\n'
           '// FUNCTION: LEGORACERS2 0x401010\nvoid g();\n// FUNCTION: LEGORACERS2 0x401020\nvoid B::h() {\n}\n')
    p = pad_text(src, 0x401000, 2)
    check('insert after brace, same line', p is not None and '{ int symsweep_pad0 = 0; int symsweep_pad1 = 0; // c {' in p)
    check('line count unchanged', p is not None and p.count('\n') == src.count('\n'))
    check('k=0 unchanged', pad_text(src, 0x401000, 0) == src)
    check('inline brace', '{ int symsweep_pad0 = 0;\n}' in (pad_text(src, 0x401020, 1) or ''))
    check('declaration refused', pad_text(src, 0x401010, 1) is None)
    check('unknown addr refused', pad_text(src, 0x409999, 1) is None)
    check('RNG regex', bool(RNG_RE.search('x = FUN_inline_RandomFloat(r);')) and not RNG_RE.search('int x = 1;'))
    # classification
    check('classify A', classify({'base': 97.1, 'best': 100.0}) == 'A')
    check('classify B', classify({'base': 97.1, 'best': 98.0}) == 'B')
    check('classify C', classify({'base': 97.1, 'best': 97.1}) == 'C')
    # live: sweep a function of the current build; k=0 must equal the build's score and src/ must be untouched
    bdir = os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build'))
    if os.path.exists(os.path.join(bdir, 'reccmp.json')):
        import json
        srcdir = os.path.join(ROOT, 'src')
        before = {n: os.path.getmtime(os.path.join(srcdir, n)) for n in os.listdir(srcdir)}
        d = json.load(open(os.path.join(bdir, 'reccmp.json')))['data']
        pick = None
        for e in d:
            ad = int(e['address'], 16)
            if e.get('type', 1) == 1 and e.get('matching') is not None and 0.5 < e['matching'] < 1.0 and fscore.find_unit(ad, srcdir):
                pick = ad
                break
        if pick:
            ns = argparse.Namespace(addr=['0x%x' % pick], addrs_file=None, rng_all=False, inline_sites=False, at_end=False, jobs=4, build=None, force=False,
                                    tsv=None, keep=False, rng_min=0, rng_max=99.999)
            import io
            import contextlib
            buf = io.StringIO()
            with contextlib.redirect_stdout(buf):
                rc = run(ns)
            line = buf.getvalue().strip().splitlines()[-1] if buf.getvalue().strip() else ''
            m = re.search(r'base\s+([\d.]+)', line)
            bm = [e['matching'] for e in d if int(e['address'], 16) == pick][0] * 100
            check('live sweep 0x%x k=0 == build' % pick, rc == 0 and m is not None and abs(float(m.group(1)) - bm) < 0.006)
            after = {n: os.path.getmtime(os.path.join(srcdir, n)) for n in os.listdir(srcdir)}
            check('src/ untouched', before == after)
        else:
            print('selftest live part skipped: no partial function found')
    else:
        print('selftest live part skipped: no build/reccmp.json')
    print('selftest', 'PASSED' if ok else 'FAILED')
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr', nargs='*')
    ap.add_argument('--addrs-file')
    ap.add_argument('--rng-all', action='store_true')
    ap.add_argument('--inline-sites', action='store_true')
    ap.add_argument('--at-end', action='store_true')
    ap.add_argument('--rng-min', type=float, default=0.0)
    ap.add_argument('--rng-max', type=float, default=99.999)
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--build')
    ap.add_argument('--tsv')
    ap.add_argument('--keep', action='store_true')
    ap.add_argument('--force', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    return run(a)


if __name__ == '__main__':
    sys.exit(main())
