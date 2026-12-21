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

--census (sco14, plan 12-13 S2): per row, k = 1..--kmax empty inline sites at the end of the body AND (for a sample of
statement boundaries, sitehunt.boundaries) at earlier positions; reports the k window at the best score, where the sites
may sit, and whether the calls the original makes and we do not (inlinescan diff) come back in the variant object.
--rows FILE: one address per line, optional notes after '#'. --tsv writes notes/research/inline_sites.tsv format.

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
import lr2paths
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
            base_text = fscore.read_text(lr2paths.srcfile(unit, srcdir))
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


# ---------------------------------------------------------------- census (sco14)
CENSUS_ALIAS = {0x50a110: 'InsertSortedArray', 0x4dede0: 'FUN_004dede0', 0x4e0d40: 'FUN_004e0d40',   # no copy in ours
                0x44bda0: 'cRGBA'}


def short_name(mangled):
    """class::method of a mangled symbol (the symbol itself when it cannot be demangled)"""
    try:
        import msvcdemangle
        h = msvcdemangle.parse(mangled).definition_head()
        h = h.split('(')[0]
        return h.split()[-1]
    except Exception:  # pylint: disable=broad-except
        return mangled


def calls_in(obj, mangled):
    """Counter of REL32 call/jmp targets of one function of a COFF object"""
    import collections
    from permuter import coff
    c = collections.Counter()
    f = obj.function(mangled)
    if f is None:
        return c
    body, relocs, _sec = f
    for off, typ, sym in relocs:
        if typ == coff.REL_REL32 and sym is not None:
            c[sym.name] += 1
    return c


def wanted_matches(wanted, scan, gained):
    """wanted = [(orig addr, n)] -> (found, missing): which missing calls appear among the gained symbols"""
    pool = dict(gained)
    missing = []
    found = 0
    for addr, n in wanted:
        ra = scan.o2r.get(addr)
        ours = scan.rname.get(ra, '') if ra else ''
        alias = CENSUS_ALIAS.get(addr)
        label = scan.onames.get(addr, '')
        e = scan.rec.get(addr)
        if e and e.get('name'):
            label = e['name']
        lab = label.split('(')[0]
        got = 0
        for sym in list(pool):
            if pool[sym] <= 0:
                continue
            if sym == ours or (alias and alias in sym) or (lab and short_name(sym) == lab) or ('%06x' % addr) in sym.lower():
                take = min(pool[sym], n - got)
                pool[sym] -= take
                got += take
            if got >= n:
                break
        found += got
        if got < n:
            missing.append('0x%x x%d' % (addr, n - got))
    return found, missing


def body_info(text, addr):
    """(annotation line, '{' line, closing '}' line), 0-based, of the function annotated 0xADDR"""
    hits = [m for m in fscore.ANN.finditer(text) if int(m.group(1), 16) == addr]
    at = body_open(text, addr)
    depth = 1
    token = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]', re.S)
    for m in token.finditer(text, at):
        depth += {'{': 1, '}': -1}.get(m.group(0), 0)
        if depth == 0:
            return (text.count('\n', 0, hits[0].start()), text.count('\n', 0, at - 1), text.count('\n', 0, m.start()))
    raise ValueError('unbalanced body 0x%x' % addr)


def at_line_text(base_text, lines, ann, k, n):
    """n site calls appended after source line k (0-based) of the unit; helper declared before the annotation"""
    out = list(lines)
    out[k] = out[k] + ' ' + 'symsweep_site(); ' * n
    start = 0
    out[ann] = 'static inline void symsweep_site() {}\n' + out[ann]
    return '\n'.join(out)


def ranges(ks):
    out, ks = [], sorted(ks)
    for k in ks:
        if out and k == out[-1][1] + 1:
            out[-1][1] = k
        else:
            out.append([k, k])
    return ','.join('%d' % a if a == b else '%d..%d' % (a, b) for a, b in out)


def census(a):
    import collections
    import sitehunt
    import inlinescan
    from permuter import coff
    bdir = os.path.abspath(a.build or os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build')))
    srcdir = os.path.join(ROOT, 'src')
    scan = inlinescan.Scan(bdir)
    addrs = [int(x, 16) for x in a.addr]
    if a.rows:
        for ln in open(a.rows):
            w = ln.split('#')[0].split()
            addrs += [int(x, 16) for x in w]
    addrs = list(dict.fromkeys(addrs))
    snap = fscore.snapshot(bdir)
    comp = fscore.Compiler(snap)
    sc = fscore.Scoring(snap)
    out = []
    cols = ['addr', 'unit', 'function', 'pads_now', 'orig_calls_more', 'ours_calls_more', 'base', 'decl', 'best',
            'k_window_end', 'position', 'k_window_pos', 'restored', 'still_missing', 'gained_calls', 'lost_calls', 'k_curve']
    fh = open(a.tsv, 'w', newline='') if a.tsv else None
    w = csv.writer(fh, delimiter='\t') if fh else None
    if w:
        w.writerow(cols)
    try:
        for ad in addrs:
            u = fscore.find_unit(ad, srcdir)
            if not u:
                print('census: 0x%x has no annotation (skipped)' % ad)
                continue
            unit = u[0]
            bad = fscore.baseline_check(sc, unit, [ad])
            if bad and not a.force:
                print('census: REFUSING 0x%x: %s' % (ad, '; '.join(bad)))
                continue
            base_text = fscore.read_text(lr2paths.srcfile(unit, srcdir)).replace('\r\n', '\n')
            ann, lo, hi = body_info(base_text, ad)
            lines = base_text.split('\n')
            body = '\n'.join(lines[ann:hi + 1])
            pads = len(re.findall(r'FUN_inline_Pad\w*\(', body))
            diff = scan.diff(ad) or []
            wanted = [(r[0], r[2]) for r in diff if r[1] == 'b' and isinstance(r[0], int)]
            surplus = [(r[0], r[2]) for r in diff if r[1] == 'a']
            label = lambda k: scan.label(k).split(' [')[0]
            t = sc.sc.target_for(ad, sc.base_obj(unit))

            def measure(jobs):
                """jobs = [(key, text)] -> {key: (score, calls)}"""
                if not jobs:
                    return {}
                nj = max(1, min(a.jobs, len(jobs)))
                with fscore.cpu_hold(nj):
                    with ThreadPoolExecutor(nj) as ex:
                        objs = list(ex.map(lambda j: comp.compile(unit, j[1]), jobs))
                res = {}
                for (key, _t), (obj, _log) in zip(jobs, objs):
                    if obj is None:
                        res[key] = (-2.0, collections.Counter())
                        continue
                    o = coff.Obj(obj)
                    r = sc.score(ad, unit, obj, o)
                    res[key] = (r['ratio'] * 100 if r and r['ratio'] >= 0 else -1.0, calls_in(o, t.mangled))
                    os.remove(obj)
                return res

            jobs = [('base', base_text), ('decl', site_text(base_text, ad, -1))]
            jobs += [(k, site_text(base_text, ad, k)) for k in range(1, a.kmax + 1)]
            jobs = [j for j in jobs if j[1] is not None]
            res = measure(jobs)
            base, bcalls = res['base']
            decl = res.get('decl', (None,))[0]
            curve = [res[k][0] if k in res else None for k in range(1, a.kmax + 1)]
            end_best = max([x for x in curve if x is not None] + [base])
            end_ks = [k for k in range(1, a.kmax + 1) if curve[k - 1] is not None and curve[k - 1] >= end_best - 0.005]

            # positions: an even sample of statement ends, always with the first and last
            bs = sitehunt.boundaries(lines, lo, hi)
            if len(bs) > a.positions:
                step = (len(bs) - 1) / float(a.positions - 1)
                bs = sorted(set(bs[int(round(i * step))] for i in range(a.positions)))
            pks = set([1, 2, 3, 4, 6, 8, 12, 16, 20, 24, 32])
            if end_best > base + 0.005 and end_ks:
                pks |= {end_ks[0], end_ks[0] + 1, end_ks[-1], (end_ks[0] + end_ks[-1]) // 2}
            if a.pos_kmax:
                pks |= set(range(1, a.pos_kmax + 1))
            pks = sorted(k for k in pks if 1 <= k <= a.kmax)
            pres = measure([((b, k), at_line_text(base_text, lines, ann, b, k)) for b in bs for k in pks])
            best = max([end_best] + [v[0] for v in pres.values()])
            improves = best > base + 0.005
            good_ks = sorted(set(end_ks) if end_best >= best - 0.005 and improves else set())
            good_pos = collections.defaultdict(list)
            for (b, k), v in pres.items():
                if improves and v[0] >= best - 0.005:
                    good_pos[b].append(k)
            # representative best variant: end sweep if it reaches best, else the earliest position
            rep = None
            if improves:
                if good_ks:
                    rep = res[good_ks[0]]
                elif good_pos:
                    b0 = min(good_pos)
                    rep = pres[(b0, min(good_pos[b0]))]
            position = 'none'
            pos_ks = []
            if improves:
                if good_pos:
                    bl = sorted(good_pos)
                    failing = [b for b in bs if b not in good_pos]
                    first, last = bl[0], bl[-1]
                    pos_ks = sorted(set(k for b in bl for k in good_pos[b]))
                    contig = all(b in good_pos for b in bs if first <= b <= last)
                    stmt = lines[first].strip()[:60]
                    if not failing:
                        position = 'anywhere (all %d sampled)' % len(bs)
                    elif contig and last == bs[-1]:
                        position = 'after L%d `%s` (of %d..%d)' % (first + 1, stmt, lo + 1, hi + 1)
                    else:
                        position = '%s L%s `%s` (of %d..%d)' % ('between' if contig else 'scattered',
                                                              ','.join(str(b + 1) for b in bl), stmt, lo + 1, hi + 1)
                else:
                    position = 'end only'
            gained = lost = collections.Counter()
            restored, missing = '-', []
            if rep is not None:
                gained = rep[1] - bcalls
                lost = bcalls - rep[1]
            if wanted:
                found, missing = wanted_matches(wanted, scan, gained if rep is not None else {})
                total = sum(n for _a, n in wanted)
                restored = 'y' if found == total else ('partial %d/%d' % (found, total) if found else 'n')
            row = [hex(ad), unit, scan.rec[ad].get('name', '?'), pads,
                   '; '.join('%s x%d' % (label(k), n) for k, n in wanted) or '-',
                   '; '.join('%s x%d' % (label(k), n) for k, n in surplus) or '-',
                   '%.2f' % base, '%.2f' % decl if decl is not None else '-', '%.2f' % best,
                   ranges(good_ks) or '-', position, ranges(pos_ks) or '-', restored, '; '.join(missing) or '-',
                   '; '.join('%s x%d' % (short_name(k), n) for k, n in gained.items()) or '-',
                   '; '.join('%s x%d' % (short_name(k), n) for k, n in lost.items()) or '-',
                   ' '.join('%.2f' % x if x is not None else '-' for x in curve)]
            out.append(row)
            if w:
                w.writerow(row)
                fh.flush()
            print('%s %-28s base %s decl %s best %s k_end %s pos %s k_pos %s restored %s missing %s' % (
                row[0], row[2][:28], row[6], row[7], row[8], row[9], row[10], row[11], row[12], row[13]), flush=True)
    finally:
        comp.cleanup()
        if fh:
            fh.close()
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
        before = {n: os.path.getmtime(lr2paths.srcfile(n, srcdir)) for n in lr2paths.src_names(srcdir=srcdir)}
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
            after = {n: os.path.getmtime(lr2paths.srcfile(n, srcdir)) for n in lr2paths.src_names(srcdir=srcdir)}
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
    ap.add_argument('--census', action='store_true')
    ap.add_argument('--rows')
    ap.add_argument('--kmax', type=int, default=40)
    ap.add_argument('--positions', type=int, default=16)
    ap.add_argument('--pos-kmax', type=int, default=0, help='--census: try EVERY k up to N at each position (dense pass)')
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
    if a.census:
        return census(a)
    return run(a)


if __name__ == '__main__':
    sys.exit(main())
