#!/usr/bin/env python
"""ctxsweep.py - context sweep: shift a unit's symbol count by k at one POSITION and score EVERY function of it.

  python tools/ctxsweep.py UNIT.cpp [UNIT.cpp ...] [--pos inc|top|at:0xADDR] [--mod 8|64] [--kind K] [--tsv OUT]
  python tools/ctxsweep.py --all [--pos inc] [--budget-min 60] [--tsv OUT] [--resume]   (units with the most
                                                                       non-exact functions first)
  python tools/ctxsweep.py --header H.h [UNIT.cpp ...] [--mod 8]         shift at the top of header H (after its include
                                                                       guard); every unit that includes H (or the
                                                                       units given) is rebuilt and scored; sums per k
  python tools/ctxsweep.py --kinds UNIT.cpp                              which declaration kinds count: the same unit
                                                                       shifted with extern / typedef / struct tag /
                                                                       enum / inline function; patterns compared at
                                                                       the predicted symbol count
  python tools/ctxsweep.py --summarize TSV [TSV ...]                     verdicts (FREE / CONFLICTED / NONE), totals,
                                                                       per-unit constraint view (one top shift or not)
  python tools/ctxsweep.py --selftest

Why (rules G10 / G111; notes/vc6_g10.md, notes/ctxsweep.md): a function's bytes can depend on the count of symbols
declared before it in the translation unit (headers included). symsweep.py shifts ONE function's own local count;
g10predict.py --scan lists the tie-sensitive functions of 64 shifts under the c2 logger. This tool asks the matcher's
question for a whole unit: for each k, which functions leave 100, which reach 100 or improve.
Positions (the pad text is k declarations of --kind, default `extern int ctxpad_N;` = 1 symbol each):
  top   before the first line of the .cpp (moves every symbol of the unit, header-declared ones too)
  inc   after the last #include of the .cpp (moves what the unit body declares: its globals, strings, statics)
  at:0xADDR  on the annotation line of that function (moves only that function and the ones after it)
  body:0xADDR  inside that function after its opening brace (block scope, symsweep.py's place; any --kind but inline)
  --header H  after H's include guard (moves everything declared after that point in every unit including H)
Line numbers never move: `top` / `inc` / header pads are followed by `#line N`, `at:` pads share the annotation line.
k = 0 is the unchanged source and must reproduce the build's score for each function (functions that do not are
reported as BASEMISMATCH and left out of verdicts). Scores: tools/fscore.py compile path + reccmp scorer (the
build's command line, a snapshot of the build dir; CPU via tools/slots.py class build). A function whose bytes and
relocations equal k = 0's is not rescored. NEVER writes src/: every variant is text in a private scratch directory.

TSV (one row per unit x position x function): unit pos header addr base build k0..kN ; --summarize reads it.
"""
import argparse
import os
import re
import sys
import time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import fscore  # noqa: E402  (pairing hook, Compiler / Scoring / snapshot / cpu_hold)

SRC = os.path.join(ROOT, 'src')
EXACT = 99.995
INC_RE = re.compile(r'^\s*#\s*include\s*[<"]([^">]+)[">]', re.M)

# declaration kinds: (text of the n-th declaration, symbols per declaration as recorded by g10predict --weights)
KINDS = {
    'extern': (lambda n: 'extern int ctxpad_%d;' % n, 1),
    'typedef': (lambda n: 'typedef int ctxpad_t%d;' % n, 1),
    'tag': (lambda n: 'struct ctxpad_s%d;' % n, 1),
    'proto': (lambda n: 'int ctxpad_f%d();' % n, 1),
    'inline': (lambda n: 'inline int ctxpad_i%d() { return 0; }' % n, 2),
    'local': (lambda n: 'int ctxpad_l%d = 0;' % n, 1),           # symsweep.py's dead local (block scope only)
    'static': (lambda n: 'static int ctxpad_g%d;' % n, 1),
    'ulocal': (lambda n: 'int ctxpad_u%d;' % n, 1),                # uninitialised dead local (block scope only)
}


def pads(k, kind='extern'):
    """k declarations of the kind (k = count of DECLARATIONS); 'enum' = ONE enum with k-1 enumerators (k symbols)"""
    if k <= 0:
        return ''
    if kind == 'enum':
        return 'enum ctxpad_e { %s };' % ', '.join('ctxpad_e%d' % i for i in range(k - 1)) if k > 1 else \
            'enum ctxpad_e { ctxpad_eonly };'   # k=1 cannot be expressed (an empty enum is 1 symbol + 0); caller avoids
    f = KINDS[kind][0]
    return ' '.join(f(i) for i in range(k))


# ---------------------------------------------------------------- text positions (line numbers preserved)
def at_top(text, padtext):
    if not padtext:
        return text
    return padtext + '\n#line 1\n' + text


def at_inc(text, padtext):
    if not padtext:
        return text
    lines = text.split('\n')
    inc = [i for i, l in enumerate(lines) if re.match(r'\s*#\s*include', l)]
    at = (inc[-1] + 1) if inc else 0
    return '\n'.join(lines[:at] + [padtext, '#line %d' % (at + 1)] + lines[at:])


def at_fn(text, addr, padtext):
    if not padtext:
        return text
    hits = [m for m in fscore.ANN.finditer(text) if int(m.group(1), 16) == addr]
    if len(hits) != 1:
        return None
    s = text.rfind('\n', 0, hits[0].start()) + 1
    return text[:s] + padtext + ' ' + text[s:]


def at_body(text, addr, padtext):
    """inside the function: right after its opening brace, same line (block scope; symsweep.py's position)"""
    if not padtext:
        return text
    import symsweep
    at = symsweep.body_open(text, addr)
    if at is None or at < 0:
        return None
    return text[:at] + ' ' + padtext + text[at:]


def at_header(text, padtext):
    """after the include guard (#define GUARD / #pragma once in the first 40 lines), else at the top"""
    if not padtext:
        return text
    lines = text.split('\n')
    for i, l in enumerate(lines[:40]):
        if re.match(r'\s*#\s*(define\s+\w+\s*$|pragma\s+once)', l):
            return '\n'.join(lines[:i + 1] + [padtext, '#line %d' % (i + 2)] + lines[i + 1:])
    return padtext + '\n#line 1\n' + text


def place(text, pos, padtext):
    if pos == 'top':
        return at_top(text, padtext)
    if pos == 'inc':
        return at_inc(text, padtext)
    if pos.startswith('at:'):
        return at_fn(text, int(pos[3:], 16), padtext)
    if pos.startswith('body:'):
        return at_body(text, int(pos[5:], 16), padtext)
    raise ValueError(pos)


# ---------------------------------------------------------------- include graph
def includes_of(name, cache={}):
    if name not in cache:
        p = os.path.join(SRC, name)
        cache[name] = INC_RE.findall(fscore.read_text(p)) if os.path.exists(p) else []
    return cache[name]


def closure(unit):
    seen, todo = set(), [unit]
    while todo:
        n = todo.pop()
        for h in includes_of(n):
            h = os.path.basename(h)
            if h not in seen and os.path.exists(os.path.join(SRC, h)):
                seen.add(h)
                todo.append(h)
    return seen


def units():
    return sorted(n for n in os.listdir(SRC) if n.endswith('.cpp'))


def header_users(h):
    return [u for u in units() if h in closure(u)]


def header_ranking():
    cnt = {}
    for u in units():
        for h in closure(u):
            cnt[h] = cnt.get(h, 0) + 1
    return sorted(cnt.items(), key=lambda x: (-x[1], x[0]))


# ---------------------------------------------------------------- compile + score
class Sweeper:
    def __init__(self, jobs=8, build=None):
        bdir = os.path.abspath(build or os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build')))
        self.snap = fscore.snapshot(bdir)
        self.comp = fscore.Compiler(self.snap)
        self.sc = fscore.Scoring(self.snap)
        self.jobs = jobs

    def close(self):
        self.comp.cleanup()

    def compile_many(self, items):
        """items = [(unit, text, headers)] -> [(obj or None, log)]"""
        nj = max(1, min(self.jobs, len(items)))
        with fscore.cpu_hold(nj):
            with ThreadPoolExecutor(nj) as ex:
                return list(ex.map(lambda it: self.comp.compile(it[0], it[1], it[2]), items))

    def fingerprint(self, unit, addr, o):
        try:
            t = self.sc.sc.target_for(addr, self.sc.base_obj(unit))
        except LookupError:
            return None
        f = o.function(t.mangled)
        if f is None:
            return None
        body, rel, _ = f
        return body, tuple((va, ty, s.name if s is not None else None) for va, ty, s in rel)

    def score_variants(self, unit, addrs, objs):
        """objs[k] = obj path or None -> {addr: [score or None per k]}; bytes-equal functions reuse k=0's score"""
        from permuter import coff
        out = {a: [None] * len(objs) for a in addrs}
        fp0 = {}
        for k, obj in enumerate(objs):
            if obj is None:
                for a in addrs:
                    out[a][k] = -2.0
                continue
            o = coff.Obj(obj)
            for a in addrs:
                fp = self.fingerprint(unit, a, o)
                if k and fp is not None and fp == fp0.get(a) and out[a][0] is not None:
                    out[a][k] = out[a][0]
                    continue
                r = self.sc.score(a, unit, obj, o)
                out[a][k] = (r['ratio'] * 100 if r and r['ratio'] >= 0 else -1.0) if r else None
                if k == 0:
                    fp0[a] = fp
        return out

    def build_score(self, a):
        e = self.sc.build.get(a)
        return None if not e or e.get('matching') is None else e['matching'] * 100

    def sweep_unit(self, unit, pos='inc', kmax=8, kind='extern', header=None, htext=None, step=1):
        """-> (rows, seconds). rows = [dict(addr, base, build, scores[k])]; header: pads go into header text"""
        t0 = time.time()
        text = fscore.read_text(os.path.join(SRC, unit))
        addrs = fscore.unit_funcs(text)
        items = []
        for k in range(kmax):
            pt = pads(k * step, kind) if kind != 'enum' or k != 1 else None
            if pt is None:
                items.append(None)
                continue
            if header:
                items.append((unit, text, {header: at_header(htext, pt)} if pt else None))
            else:
                t = place(text, pos, pt)
                items.append(None if t is None else (unit, t, None))
        idx = [i for i, it in enumerate(items) if it is not None]
        res = self.compile_many([items[i] for i in idx])
        objs = [None] * kmax
        logs = {}
        for i, (obj, log) in zip(idx, res):
            objs[i] = obj
            logs[i] = log
        if objs[0] is None:
            return [], time.time() - t0, 'k=0 does not compile: %s' % (logs.get(0, '')[-300:])
        sc = self.score_variants(unit, addrs, objs)
        rows = []
        for a in addrs:
            s = sc[a]
            if s[0] is None:
                continue                      # not paired (stub / not compared)
            for i in range(kmax):
                if items[i] is None:
                    s[i] = None
            rows.append(dict(unit=unit, addr=a, base=s[0], build=self.build_score(a), scores=s))
        err = None
        fails = [i for i in idx if objs[i] is None]
        if fails:
            err = 'k=%s failed to compile: %s' % (','.join(map(str, fails)), logs[fails[0]][-200:].strip())
        return rows, time.time() - t0, err


# ---------------------------------------------------------------- analysis
def valid(r):
    return r['build'] is not None and r['base'] >= 0 and abs(r['base'] - r['build']) < 0.006


def per_k(rows):
    """-> list per k: dict(lose=[addr], reach=[addr], up=[(addr, d)], down=[(addr, d)], delta=sum)"""
    rows = [r for r in rows if valid(r)]
    if not rows:
        return []
    kmax = len(rows[0]['scores'])
    out = []
    for k in range(kmax):
        e = dict(k=k, lose=[], reach=[], up=[], down=[], delta=0.0, na=False)
        for r in rows:
            s = r['scores'][k]
            if s is None:
                e['na'] = True
                continue
            if s < 0:
                s = 0.0
            d = s - r['base']
            if abs(d) < 0.005:
                continue
            e['delta'] += d
            if r['base'] >= EXACT and s < EXACT:
                e['lose'].append(r['addr'])
            elif r['base'] < EXACT and s >= EXACT:
                e['reach'].append(r['addr'])
            elif d > 0:
                e['up'].append((r['addr'], d))
            else:
                e['down'].append((r['addr'], d))
        out.append(e)
    return out


def verdict(rows):
    """-> (verdict, best entry or None). FREE: some k gains (reach / up) with no function leaving 100; CONFLICTED: gains
    only with losses; NONE: no k gains. best = FREE: most reach, then sum delta; CONFLICTED: most reach - lose."""
    ks = [e for e in per_k(rows) if e['k'] and not e['na']]
    gain = [e for e in ks if e['reach'] or e['up']]
    free = [e for e in gain if not e['lose']]
    if free:
        return 'FREE', max(free, key=lambda e: (len(e['reach']), e['delta'], -e['k']))
    if gain:
        return 'CONFLICTED', max(gain, key=lambda e: (len(e['reach']) - len(e['lose']), e['delta'], -e['k']))
    return 'NONE', None


def constraint_view(rows):
    """per-function constraint sets: K_f = the k that give f its best score (only functions that respond). One top shift
    satisfies the unit iff the sets of all responding functions intersect (exact functions: the k keeping 100)."""
    sets = {}
    for r in rows:
        if not valid(r):
            continue
        s = [(-9 if x is None else max(x, 0.0)) for x in r['scores']]
        if max(s) - min(x for x in s if x > -9) < 0.005:
            continue                                   # does not respond
        b = max(s)
        sets[r['addr']] = frozenset(k for k, x in enumerate(s) if x >= b - 0.005)
    if not sets:
        return sets, None
    inter = frozenset.intersection(*sets.values())
    return sets, inter


def fmt_unit(unit, pos, rows, secs, err=None, quiet=False):
    out = []
    v, best = verdict(rows)
    head = '%s pos=%s: %d functions, %.0f s' % (unit, pos, len(rows), secs)
    out.append(head + ('  ERROR %s' % err if err else ''))
    bad = [r for r in rows if not valid(r)]
    if bad:
        out.append('  BASEMISMATCH (left out): ' + ' '.join('0x%x(%.2f/build %s)' % (r['addr'], r['base'],
                   '-' if r['build'] is None else '%.2f' % r['build']) for r in bad))
    moved = [r for r in rows if valid(r) and any(x is not None and abs(max(x, 0) - r['base']) >= 0.005 for x in r['scores'])]
    if not quiet:
        for r in moved:
            out.append('  0x%x %s' % (r['addr'], ' '.join('  n/a ' if x is None else '%6.2f' % max(x, 0) for x in r['scores'])))
    for e in per_k(rows):
        if e['k'] == 0 or not (e['lose'] or e['reach'] or e['up'] or e['down']):
            continue
        out.append('  k=%-2d leave100: %s | reach100: %s | up: %s | down: %d | sum %+.2f' % (
            e['k'], ' '.join('0x%x' % a for a in e['lose']) or '-', ' '.join('0x%x' % a for a in e['reach']) or '-',
            ' '.join('0x%x%+.2f' % (a, d) for a, d in e['up']) or '-', len(e['down']), e['delta']))
    sets, inter = constraint_view(rows)
    if best:
        out.append('  VERDICT %s best k=%d: reach %d, leave %d, up %d, down %d, sum %+.2f' % (
            v, best['k'], len(best['reach']), len(best['lose']), len(best['up']), len(best['down']), best['delta']))
    else:
        out.append('  VERDICT NONE (no k gains%s)' % ('' if moved else '; nothing moved'))
    if sets:
        out.append('  constraints: %d responding functions; common k = %s' % (
            len(sets), ','.join(map(str, sorted(inter))) if inter else 'NONE (different functions need different shifts)'))
    return '\n'.join(out)


# ---------------------------------------------------------------- tsv
def tsv_write(path, rows, pos, header='-', append=True):
    new = not os.path.exists(path) or not append
    with open(path, 'a' if append else 'w', newline='\n') as f:
        if new:
            f.write('unit\tpos\theader\taddr\tbase\tbuild\tscores\n')
        for r in rows:
            f.write('\t'.join([r['unit'], pos, header or '-', '0x%x' % r['addr'], '%.4f' % r['base'],
                               '-' if r['build'] is None else '%.4f' % r['build'],
                               ' '.join('-' if x is None else '%.4f' % x for x in r['scores'])]) + '\n')


def tsv_read(paths):
    """-> {(unit, pos, header): [rows]}"""
    out = {}
    for p in paths:
        for line in open(p):
            if line.startswith('unit\t') or not line.strip():
                continue
            u, pos, h, a, b, bl, s = line.rstrip('\n').split('\t')
            out.setdefault((u, pos, h), []).append(dict(
                unit=u, addr=int(a, 16), base=float(b), build=None if bl == '-' else float(bl),
                scores=[None if x == '-' else float(x) for x in s.split(' ')]))
    return out


def compact(ks):
    """[0,1,2,5,7,8] -> '0-2,5,7-8'"""
    out, i = [], 0
    while i < len(ks):
        j = i
        while j + 1 < len(ks) and ks[j + 1] == ks[j] + 1:
            j += 1
        out.append(str(ks[i]) if i == j else '%d-%d' % (ks[i], ks[j]))
        i = j + 1
    return ','.join(out) or '-'


def hdrsum(headers, paths, top=10):
    """Header-level view from `top` rows: a shift at the top of H ~ the `top` shift of every unit including H (exact
    for constants numbered after H's first line, i.e. every function-local string / static / thunk; a freed constant
    declared in a header BEFORE H does not move: verify those with --header H --mod 64 on the sensitive units)."""
    data = tsv_read(paths)
    byu = {}
    for (u, pos, h), rows in data.items():
        if pos == 'top':
            byu[u] = rows
    if not headers:
        headers = [h for h, n in header_ranking()[:top]]
    for h in headers:
        us = header_users(h)
        rows = [r for u in us for r in byu.get(u, [])]
        miss = [u for u in us if u not in byu]
        resp = sorted(set(r['unit'] for r in rows if r['addr'] in constraint_view([r])[0]))
        print('%s: %d including units (%d without top rows%s); responding units: %s' % (
            h, len(us), len(miss), (': ' + ' '.join(miss[:8]) + (' ...' if len(miss) > 8 else '')) if miss else '',
            ' '.join(resp) or '-'))
        v, best = verdict(rows)
        free = [e for e in per_k(rows) if e['k'] and not e['lose'] and (e['reach'] or e['up'])]
        none_lose = [e['k'] for e in per_k(rows) if e['k'] and not e['lose']]
        print('  verdict %s%s; k keeping every exact function: %s; FREE k: %s' % (
            v, (' best k=%d (reach %s, leave %s, up %d, down %d, sum %+.2f)' % (
                best['k'], ','.join('0x%x' % a for a in best['reach']) or '-',
                ','.join('0x%x' % a for a in best['lose']) or '-', len(best['up']), len(best['down']), best['delta']))
            if best else '', compact(none_lose), compact([e['k'] for e in free])))
    return 0


def summarize(paths):
    data = tsv_read(paths)
    tot = dict(FREE=0, CONFLICTED=0, NONE=0)
    reach_free = []
    one_shift = multi = 0
    lines = []
    for (u, pos, h), rows in sorted(data.items()):
        v, best = verdict(rows)
        tot[v] += 1
        sets, inter = constraint_view(rows)
        if sets:
            if inter:
                one_shift += 1
            else:
                multi += 1
        if v == 'FREE':
            reach_free += ['0x%x' % a for a in best['reach']]
        for ad, ks in sorted(sets.items()):
            r = [x for x in rows if x['addr'] == ad][0]
            s = [max(x, 0) for x in r['scores'] if x is not None]
            lines.append('  %s %s 0x%x base %.2f range %.2f..%.2f best-k %s' % (
                u, pos, ad, r['base'], min(s), max(s), compact(sorted(ks))))
        if v != 'NONE':
            lines.append('%s %s %s: %s k=%d reach=%s leave=%s up=%d down=%d sum=%+.2f; constraints %d, common k %s' % (
                u, pos, h, v, best['k'], ','.join('0x%x' % a for a in best['reach']) or '-',
                ','.join('0x%x' % a for a in best['lose']) or '-', len(best['up']), len(best['down']), best['delta'],
                len(sets), ','.join(map(str, sorted(inter))) if inter else 'NONE'))
    print('\n'.join(lines))
    print('units: %d; FREE %d, CONFLICTED %d, NONE %d; functions reaching 100 under the best FREE shift: %d (%s)' % (
        len(data), tot['FREE'], tot['CONFLICTED'], tot['NONE'], len(reach_free), ' '.join(reach_free)))
    print('constraint view: %d units with responding functions; one common top shift %d, need different shifts %d' % (
        one_shift + multi, one_shift, multi))
    return 0


# ---------------------------------------------------------------- modes
def order_by_nonexact(sw):
    rank = []
    for u in units():
        a = fscore.unit_funcs(fscore.read_text(os.path.join(SRC, u)))
        n = sum(1 for x in a if sw.build_score(x) is not None and sw.build_score(x) < EXACT)
        rank.append((n, u))
    rank.sort(key=lambda x: (-x[0], x[1]))
    return rank


def run_units(sw, ulist, a, pos):
    t_all = time.time()
    done = set()
    if a.resume and a.tsv and os.path.exists(a.tsv):
        done = {u for (u, p, h) in tsv_read([a.tsv]) if p == pos}
    for u in ulist:
        if u in done:
            continue
        if a.budget_min and time.time() - t_all > a.budget_min * 60:
            print('ctxsweep: budget of %d min reached; stopped before %s' % (a.budget_min, u), flush=True)
            break
        rows, secs, err = sw.sweep_unit(u, pos=pos, kmax=a.kmax, kind=a.kind)
        print(fmt_unit(u, pos, rows, secs, err, quiet=a.quiet), flush=True)
        if a.tsv and rows:
            tsv_write(a.tsv, rows, pos)
    print('ctxsweep: %.0f s total' % (time.time() - t_all), flush=True)


def run_header(sw, h, ulist, a):
    htext = fscore.read_text(os.path.join(SRC, h))
    ulist = ulist or header_users(h)
    print('header %s: %d including units' % (h, len(ulist)), flush=True)
    t0 = time.time()
    allrows = []
    for u in ulist:
        rows, secs, err = sw.sweep_unit(u, kmax=a.kmax, kind=a.kind, header=h, htext=htext)
        print(fmt_unit(u, 'hdr:' + h, rows, secs, err, quiet=True), flush=True)
        allrows += rows
        if a.tsv and rows:
            tsv_write(a.tsv, rows, 'hdr', h)
    print('header %s SUM over %d units:' % (h, len(ulist)))
    for e in per_k(allrows):
        if e['k']:
            print('  k=%-2d leave100 %d reach100 %d up %d down %d sum %+.2f%s' % (
                e['k'], len(e['lose']), len(e['reach']), len(e['up']), len(e['down']), e['delta'],
                '  (reach %s; leave %s)' % (' '.join('0x%x' % x for x in e['reach']) or '-',
                                            ' '.join('0x%x' % x for x in e['lose']) or '-')))
    v, best = verdict(allrows)
    print('  HEADER VERDICT %s%s; %.0f s' % (v, (' best k=%d' % best['k']) if best else '', time.time() - t0))


def run_kinds(sw, unit, a):
    """Same unit, pads of each kind at --pos; compare each kind's score vectors with extern's at the predicted count."""
    kmax = a.kmax
    pos = a.pos
    ref = 'local' if pos.startswith('body:') else 'extern'
    ext, secs, _ = sw.sweep_unit(unit, pos=pos, kmax=kmax, kind=ref)
    base = {r['addr']: r['scores'] for r in ext}
    print(fmt_unit(unit, pos + ' ' + ref, ext, secs, quiet=a.quiet))
    ok_all = True
    others = ('ulocal', 'extern', 'typedef', 'tag', 'proto', 'enum', 'static') if ref == 'local' else \
        ('typedef', 'tag', 'proto', 'enum', 'static', 'inline')
    for kind in others:
        w = 1 if kind == 'enum' else KINDS[kind][1]
        n = kmax // w
        rows, secs, err = sw.sweep_unit(unit, pos=pos, kmax=n, kind=kind)
        agree = dis = 0
        vecs = []
        for r in rows:
            e = base.get(r['addr'])
            if e is None or not any(x is not None and abs(x - e[0]) >= 0.005 for x in e):
                continue                       # only functions that respond to the reference kind
            vecs.append('0x%x %s' % (r['addr'], ' '.join('  n/a ' if x is None else '%6.2f' % x for x in r['scores'])))
            for j in range(1, n):
                kk = j * w
                if kk >= kmax or r['scores'][j] is None or e[kk] is None:
                    continue
                if abs(r['scores'][j] - e[kk]) < 0.005:
                    agree += 1
                else:
                    dis += 1
        moved = sum(1 for r in rows if any(x is not None and abs(x - r['base']) >= 0.005 for x in r['scores']))
        print('kind %-8s (%d symbol(s) per declaration%s): %d functions moved; responding functions vs %s at the same '
              'count: %d agree, %d differ%s' % (kind, w, '; k = 1 enum + k-1 enumerators' if kind == 'enum' else '', moved,
                                                ref, agree, dis, ('  ERROR ' + err) if err else ''))
        for v in vecs:
            print('    ' + v)
        ok_all = ok_all and dis == 0
    print('kinds %s: %s' % (unit, 'every kind counts as predicted' if ok_all else 'SOME KIND DIFFERS (see above)'))
    return 0


def selftest():
    ok = True

    def check(name, cond):
        nonlocal ok
        print('selftest %-46s %s' % (name, 'ok' if cond else 'FAIL'))
        ok = ok and cond
    src = '// c\n#include "a.h"\n#include "b.h"\n\nint g;\n// FUNCTION: LEGORACERS2 0x401000\nvoid f() {\n}\n'
    t = at_inc(src, pads(2))
    check('inc: pads after the last include', '#include "b.h"\nextern int ctxpad_0; extern int ctxpad_1;\n#line 4\n\nint g;' in t)
    t = at_top(src, pads(1))
    check('top: pads first, #line 1', t.startswith('extern int ctxpad_0;\n#line 1\n// c\n'))
    t = at_fn(src, 0x401000, pads(1))
    check('at: same line, line count unchanged', t.count('\n') == src.count('\n') and
          'extern int ctxpad_0; // FUNCTION: LEGORACERS2 0x401000' in t)
    check('at: unknown addr -> None', at_fn(src, 0x409999, pads(1)) is None)
    check('k=0 unchanged at every position', all(place(src, p, pads(0)) == src for p in ('top', 'inc', 'at:0x401000')))
    h = '#ifndef X_H\n#define X_H\nint a;\n#endif\n'
    check('header: after guard + #line', at_header(h, pads(1)) == '#ifndef X_H\n#define X_H\nextern int ctxpad_0;\n#line 3\nint a;\n#endif\n')
    check('enum k=3 = one tag + 2 enumerators', pads(3, 'enum') == 'enum ctxpad_e { ctxpad_e0, ctxpad_e1 };')
    rows = [dict(unit='u', addr=1, base=100.0, build=100.0, scores=[100.0, 100.0, 90.0]),
            dict(unit='u', addr=2, base=90.0, build=90.0, scores=[90.0, 100.0, 100.0]),
            dict(unit='u', addr=3, base=80.0, build=80.0, scores=[80.0, 80.0, 80.0])]
    v, b = verdict(rows)
    check('verdict FREE at k=1', v == 'FREE' and b['k'] == 1 and b['reach'] == [2])
    rows[0]['scores'][1] = 95.0
    v, b = verdict(rows)
    check('verdict CONFLICTED', v == 'CONFLICTED' and b['lose'] == [1])
    sets, inter = constraint_view(rows)
    check('constraints: no common k', inter == frozenset() and sets[1] == frozenset([0]))
    check('verdict NONE', verdict([rows[2]])[0] == 'NONE')
    check('basemismatch left out', per_k([dict(unit='u', addr=4, base=50.0, build=60.0, scores=[50.0, 90.0])]) == [])
    check('include closure finds stubs.h-like headers', len(closure('obb.cpp')) > 0)
    t = at_body(src, 0x401000, pads(2, 'local'))
    check('body: after the brace, same line', t is not None and t.count('\n') == src.count('\n') and
          'void f() { int ctxpad_l0 = 0; int ctxpad_l1 = 0;\n}' in t)
    check('compact ranges', compact([0, 1, 2, 5, 7, 8]) == '0-2,5,7-8' and compact([]) == '-')
    check('kinds have weights', KINDS['inline'][1] == 2 and all(KINDS[k][1] == 1 for k in ('extern', 'typedef', 'tag')))
    # live: one small unit, k=0 == build for every function, k>0 compiles, src/ untouched
    bdir = os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build'))
    if os.path.exists(os.path.join(bdir, 'reccmp.json')):
        before = {n: os.path.getmtime(os.path.join(SRC, n)) for n in os.listdir(SRC)}
        sw = Sweeper(jobs=3)
        try:
            u = 'random.cpp' if os.path.exists(os.path.join(SRC, 'random.cpp')) else units()[0]
            rows, secs, err = sw.sweep_unit(u, pos='inc', kmax=3)
            check('live %s: rows, no error' % u, bool(rows) and err is None)
            check('live %s: k=0 == build for every function' % u, all(valid(r) for r in rows))
            check('live %s: k=1,2 scored' % u, all(r['scores'][1] is not None and r['scores'][2] is not None for r in rows))
            rows, secs, err = sw.sweep_unit(u, kmax=2, header='random.h' if u == 'random.cpp' else sorted(closure(u))[0],
                                            htext=fscore.read_text(os.path.join(SRC, 'random.h' if u == 'random.cpp' else sorted(closure(u))[0])))
            check('live header shift compiles', bool(rows) and err is None)
        finally:
            sw.close()
        after = {n: os.path.getmtime(os.path.join(SRC, n)) for n in os.listdir(SRC)}
        check('src/ untouched', before == after)
    else:
        print('selftest live part skipped: no build/reccmp.json')
    print('selftest', 'PASSED' if ok else 'FAILED')
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('units', nargs='*')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--pos', default='inc', help='top | inc | at:0xADDR | body:0xADDR (default inc)')
    ap.add_argument('--header')
    ap.add_argument('--mod', type=int, default=8, help='k = 0..MOD-1 (8 or 64)')
    ap.add_argument('--kind', default='extern', choices=sorted(KINDS) + ['enum'])
    ap.add_argument('--kinds', action='store_true')
    ap.add_argument('--jobs', type=int, default=8)
    ap.add_argument('--tsv')
    ap.add_argument('--resume', action='store_true')
    ap.add_argument('--budget-min', type=float, default=0)
    ap.add_argument('--quiet', action='store_true', help='no per-function matrix lines')
    ap.add_argument('--rank-headers', action='store_true', help='list headers by number of including units')
    ap.add_argument('--summarize', nargs='+', metavar='TSV')
    ap.add_argument('--hdrsum', metavar='H1,H2', help='with --summarize: header-level sums from the top rows '
                    '("" = the 10 most-included headers)')
    ap.add_argument('--build')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    a.kmax = a.mod
    if a.selftest:
        return selftest()
    if a.summarize and a.hdrsum is not None:
        return hdrsum([h for h in a.hdrsum.split(',') if h], a.summarize)
    if a.summarize:
        return summarize(a.summarize)
    if a.rank_headers:
        for h, n in header_ranking():
            print('%4d %s' % (n, h))
        return 0
    ul = [os.path.basename(u) for u in a.units]
    sw = Sweeper(jobs=a.jobs, build=a.build)
    try:
        if a.kinds:
            return run_kinds(sw, ul[0], a)
        if a.header:
            run_header(sw, os.path.basename(a.header), ul, a)
            return 0
        if a.all:
            rank = order_by_nonexact(sw)
            ul = [u for n, u in rank if n > 0] if not ul else ul
            print('ctxsweep --all: %d units with non-exact functions, most first' % len(ul), flush=True)
        if not ul:
            ap.error('UNIT.cpp, --all, --header or --summarize required')
        run_units(sw, ul, a, a.pos)
    finally:
        sw.close()
    return 0


if __name__ == '__main__':
    sys.exit(main())
