#!/usr/bin/env python
"""g10budget.py - BEFORE a header edit: which symbol-count changes D are free, and which functions does a given D put
at risk (rule G10 / G10H, notes/vc6_g10.md section 8; fb3). No tables, nothing to go stale: everything is measured on
the working tree each run.

WHY A HEADER EDIT MOVES UNRELATED FUNCTIONS (the whole chain is in notes/vc6_g10.md): c1xx numbers every symbol of
the translation unit in declaration order; c2 keys each ADDRESS constant of a function (string literal, local static,
global, function, `$E` thunk) by that number mod 64 in its constant hash, frees the cheap constants in bucket order,
and the function's variables inherit the freed range ids, which are the last tie key of register colouring. So an
edit of D symbols is invisible to a function unless it changes the ORDER in which that function's freed constants
leave the hash (its G10 signature). Equal signature => byte-identical code (sound). D and D + 64 are the same edit.

What this tool does with that:
  --header H.h          every unit that includes H (transitively) is compiled twice under the c2 logger: as is, and
                        with ONE pad symbol at the top of H. That gives, per function, the bucket of every constant and
                        which constants the edit moves. The 64 possible D are then MODELLED (no more compiles):
                        D is SAFE for a function when its signature stays the same. Prints the header's safe D set
                        (intersection over all functions) and each constraining function with its own safe set.
  --d N[,N..]           for these D: the functions at risk (signature changes); with --compile the units that hold
                        them are compiled with N pads at the top of H and the listings compared, so the answer is the
                        exact list of functions whose code moves (at-risk but same code = a tie that does not matter).
                        For a moved function it also prints the unit-local repair counts e (symbols added, + or -,
                        right before the function body) that bring its signature back (estimate: assumes the
                        function-local constants, named `$SG..`/`$S..`/`$E..`/local statics, are the ones that move).
  --census              one logged compile of every unit (or --units): lists every function whose signature changes
                        for SOME uniform shift = the tree's watch list (upper bound of the tie-sensitive set); all
                        other functions cannot be moved by any pure declaration edit.
Symbol weights of declaration forms (how to turn an edit into D): `python tools/g10predict.py --weights` (accessor
3, setter 4, member function 1 + params, data member 1, class 8 + members, enum 1 + enumerators, #define 0).

usage:
  python tools/g10budget.py --header model.h [--d 4,7] [--compile] [--jobs 6] [-v]
  python tools/g10budget.py --census [--units a.cpp,b.cpp] [--jobs 6]
"""
import argparse
import json
import os
import re
import shutil
import sys
import lr2paths
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
SRC = os.path.join(ROOT, 'src')
sys.path.insert(0, HERE)
import g10predict as g  # noqa: E402
import g10hdr as gh     # noqa: E402

LOCAL = re.compile(r'^(\$SG|\$S\d|\$E\d|_?\$|\?\?_C@)|@\?[0-9A-Z]+\?\?')


def measure(unit, headers=None, k=0):
    p = g.variant(unit, k, headers)
    tmp = None
    try:
        tmp = g.compile_logged(p)
        fns = g.parse(os.path.join(tmp, 'log.txt'))
        ah = gh.norm_hashes(os.path.join(tmp, 'u.asm'))
        for f in fns:
            f.asm = ah.get(f.name)
        return fns
    finally:
        shutil.rmtree(os.path.dirname(p), ignore_errors=True)
        if tmp:
            shutil.rmtree(tmp, ignore_errors=True)


def sig_at(f, deltas, d, local_e=0, local=None):
    """model signature: constants keyed bucket + d * delta (+ local_e for function-local ones), buckets ascending,
    newest first; freed ones only; the last m (m = records re-used)."""
    fr = set(f.freed())
    rows = []
    for c, dl in zip(f.consts, deltas):
        b = c['bucket']
        if c['kind'] != 7:
            b = (b + d * dl + (local_e if local and local[c['ord']] else 0)) % 64
        rows.append((b, -c['ord'], c['rid']))
    rows.sort()
    out = [r[2] for r in rows if r[2] in fr]
    return tuple(out[-f.tail():]) if out else ()


def const_deltas(fb, fp):
    """per constant of fb: how far ONE pad moved its bucket (0 for immediates and for symbols declared before it)."""
    if len(fb.consts) != len(fp.consts):
        return None
    out = []
    for a, b in zip(fb.consts, fp.consts):
        if a['kind'] != b['kind']:
            return None
        out.append(0 if a['kind'] == 7 else (b['bucket'] - a['bucket']) % 64)
    return out


def runs(ok):
    """64 booleans -> '0-3,7,12-20'."""
    out, i = [], 0
    while i < 64:
        if ok[i]:
            j = i
            while j + 1 < 64 and ok[j + 1]:
                j += 1
            out.append('%d' % i if i == j else '%d-%d' % (i, j))
            i = j + 1
        else:
            i += 1
    return ','.join(out) or '-'


def moving(f, deltas):
    fr = set(f.freed())
    return [c for c, dl in zip(f.consts, deltas) if dl and c['rid'] in fr]


def cmd_header(a):
    h = a.header
    hp = lr2paths.srcfile(h)
    if not os.path.exists(hp):
        sys.exit('no src/%s' % h)
    units = a.units.split(',') if a.units else gh.affected_units([h])
    padded = {h: g.pad_header_top(g.read(hp), [g.PAD % 0])}
    asis = {'__all_headers__': ''}
    print('g10budget: %s, %d including units, 2 logged compiles each' % (h, len(units)), flush=True)

    def one(u):
        try:
            return u, measure(u, asis), measure(u, padded), None
        except Exception as e:  # noqa: BLE001
            return u, None, None, ' '.join(str(e).split())[:200]

    rows = []        # (unit, fn, deltas, ok[64])
    safe = [True] * 64
    nfn = 0
    with ThreadPoolExecutor(a.jobs) as ex:
        for u, fb, fp, err in ex.map(one, units):
            if err:
                print('%-22s COMPILE FAILED (%s)' % (u, err))
                continue
            pm = {f.name: f for f in fp}
            for f in fb:
                nfn += 1
                p = pm.get(f.name)
                if p is None or not f.freed():
                    continue
                dl = const_deltas(f, p)
                if dl is None:
                    print('%-22s %s: constants differ between the two compiles (not modelled)' % (u, f.name[:60]))
                    continue
                if not moving(f, dl):
                    continue
                base = sig_at(f, dl, 0)
                ok = [sig_at(f, dl, d) == base for d in range(64)]
                if p.asm != f.asm and ok[1]:
                    print('%-22s %s: code changed at D=1 with the same signature (MODEL MISS, report it)' % (u, f.name[:60]))
                if all(ok):
                    continue
                rows.append((u, f, dl, ok))
                safe = [x and y for x, y in zip(safe, ok)]
    print('functions seen: %d; constrained by %s: %d' % (nfn, h, len(rows)))
    print('SAFE D for %s (mod 64; no function anywhere changes signature): %s' % (h, runs(safe)))
    print('  (D = symbols added at the top of the header; a removal of n is D = 64 - n)')
    rows.sort(key=lambda r: sum(r[3]))
    for u, f, dl, ok in rows:
        if a.v or sum(ok) < 64:
            print('  %-20s %-9s safe %2d/64: %s   %s' % (u, gh.addr_of(u, f.name) or '?', sum(ok), runs(ok), f.name[:50]))
    if not a.d:
        return 0
    bad = 0
    for d in [int(x) % 64 for x in a.d.split(',')]:
        risk = [(u, f, dl, ok) for u, f, dl, ok in rows if not ok[d]]
        print('\nD = %+d: %d function(s) at risk in %d unit(s)' % (d, len(risk), len(set(r[0] for r in risk))))
        moved = {}
        if a.compile and risk:
            hd = {h: g.pad_header_top(g.read(hp), [g.PAD % n for n in range(d)])}
            us = sorted(set(r[0] for r in risk))
            with ThreadPoolExecutor(a.jobs) as ex:
                for u, fns in zip(us, ex.map(lambda x: measure(x, hd), us)):
                    moved[u] = {f.name: f.asm for f in fns}
        for u, f, dl, ok in risk:
            st = ''
            if a.compile:
                same = moved.get(u, {}).get(f.name) == f.asm
                st = 'same code (tie does not matter)' if same else 'CODE MOVES'
                bad += not same
            print('  %-20s %-9s %-32s %s' % (u, gh.addr_of(u, f.name) or '?', st, f.name[:50]))
            if st != 'same code (tie does not matter)':
                local = {c['ord']: bool(x and LOCAL.search(c['sym'] or '')) for c, x in zip(f.consts, dl)}
                base = sig_at(f, dl, 0)
                es = [e for e in list(range(1, 33)) + list(range(-1, -33, -1))
                      if sig_at(f, dl, d, e, local) == base]
                es.sort(key=abs)
                print('      unit-local repair (symbols right before the body, est.): %s' %
                      (' '.join('%+d' % e for e in es[:10]) or 'none in -32..+32 (non-uniform: g10solve.py)'))
    return 1 if bad else 0


def cmd_census(a):
    units = a.units.split(',') if a.units else sorted(f for f in lr2paths.src_names() if f.endswith('.cpp'))
    print('g10budget census: %d units, 1 logged compile each' % len(units), flush=True)

    def one(u):
        try:
            return u, measure(u), None
        except Exception as e:  # noqa: BLE001
            return u, None, ' '.join(str(e).split())[:200]

    out = {}
    nfn = nfree = 0
    with ThreadPoolExecutor(a.jobs) as ex:
        for u, fns, err in ex.map(one, units):
            if err:
                print('%-22s COMPILE FAILED (%s)' % (u, err))
                continue
            for f in fns:
                nfn += 1
                if not f.freed():
                    continue
                dl = [0 if c['kind'] == 7 else 1 for c in f.consts]
                if not moving(f, dl):
                    continue
                nfree += 1
                base = sig_at(f, dl, 0)
                sigs = [sig_at(f, dl, d) for d in range(64)]
                ok = [s == base for s in sigs]
                if all(ok):
                    continue
                out.setdefault(u, []).append(dict(addr=gh.addr_of(u, f.name), name=f.name, safe=sum(ok),
                                                  classes=len(set(sigs)), runs=runs(ok)))
    n = sum(len(v) for v in out.values())
    print('functions %d; with a freed address constant %d; signature can change (watch list) %d in %d units' %
          (nfn, nfree, n, len(out)))
    for u in sorted(out):
        for r in sorted(out[u], key=lambda r: r['safe']):
            print('  %-20s %-9s safe %2d/64 classes %2d: %s   %s' % (u, r['addr'] or '?', r['safe'], r['classes'],
                                                                   r['runs'], r['name'][:50]))
    os.makedirs(os.path.join(ROOT, 'build', 'g10budget'), exist_ok=True)
    json.dump(out, open(os.path.join(ROOT, 'build', 'g10budget', 'census.json'), 'w'), indent=1)
    return 0


def code_hashes(asm):
    """listing hash per function: instructions only (no source-line comments, no blank lines: /FAs puts a different
    number of blank lines around the source comments when line numbers change), symbol names and numbers replaced."""
    import hashlib
    out, cur, buf = {}, None, []
    for l in open(asm, errors='replace'):
        l = l.rstrip('\n')
        m = re.match(r'^(\S+)\s+PROC', l)
        if m:
            cur, buf = m.group(1), []
            continue
        if cur and re.match(r'^(\S+)\s+ENDP', l):
            out[cur] = hashlib.md5('\n'.join(buf).encode()).hexdigest()[:10]
            cur = None
            continue
        if cur:
            l = re.sub(r'\s*;.*$', '', l)
            if not l.strip():
                continue
            l = re.sub(r'\$([A-Za-z]*)\d+', r'$\1N', l)
            l = re.sub(r'\?[^\s,\]\)]+', '?S', l)
            buf.append(' '.join(l.split()))      # the listing's column padding is not stable
    return out


def compile_plain(cpp):
    """plain cl /FAs of a scratch unit -> normalised listing hash per function (no logger)."""
    import subprocess
    import tempfile
    tp = g.tp
    os.makedirs(g.WORK, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='p-', dir=g.WORK)
    try:
        env = dict(os.environ)
        env['INCLUDE'] = os.path.join(tp.SHARED, 'tools', 'msvc600-sp5', 'VC98', 'Include')
        env['PATH'] = tp.BIN + os.pathsep + env.get('PATH', '')
        cmd = [os.path.join(tp.BIN, 'cl.exe'), '/nologo', '/c'] + g.cl_flags() + \
            ['/Fo' + os.path.join(tmp, 'u.obj'), '/FAs', '/Fa' + os.path.join(tmp, 'u.asm'), os.path.abspath(cpp)]
        r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=900)
        if not os.path.exists(os.path.join(tmp, 'u.asm')):
            raise RuntimeError('compile failed: %s' % r.stdout[-300:])
        return code_hashes(os.path.join(tmp, 'u.asm'))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def plain_at(unit, d, pos='top', headers=None):
    p = g.variant(unit, d if pos == 'after' else 0, headers, top=d if pos == 'top' else 0)
    try:
        return compile_plain(p)
    finally:
        shutil.rmtree(os.path.dirname(p), ignore_errors=True)


SCAN = os.path.join(HERE, 'g10_scan.tsv')


def load_scan():
    """-> [(pos, unit, addr, shift string, name)]"""
    out = []
    if os.path.exists(SCAN):
        for l in open(SCAN):
            if l.startswith('#') or not l.strip():
                continue
            t = l.rstrip('\n').split('\t')
            if len(t) >= 6:
                out.append((t[0], t[1], t[2], t[4], t[5]))
    return out


def raw_scan_rows():
    if not os.path.exists(SCAN):
        return []
    return [ln.rstrip('\n') for ln in open(SCAN) if ln.strip() and not ln.startswith('#')]


def scan_origin_tag():
    import subprocess
    h = subprocess.run(['git', 'rev-parse', '--short=10', 'HEAD'], cwd=ROOT, capture_output=True,
                       text=True).stdout.strip()
    dirty = subprocess.run(['git', 'status', '--porcelain', '--', 'src'], cwd=ROOT, capture_output=True,
                           text=True).stdout.strip()
    return h + ('+dirty' if dirty else '')


def tree_hash():
    import hashlib
    m = hashlib.md5()
    for f in sorted(lr2paths.src_names()):
        if f.endswith(('.h', '.inl', '.cpp')):
            m.update(f.encode())
            m.update(open(lr2paths.srcfile(f), 'rb').read())
    return m.hexdigest()[:12]


def anchors(fns):
    """per function: [symbol, number, fingerprint] of its highest-numbered freed address constant (numbered at the
    function, so it moves with both pad positions; gtp1)."""
    out = {}
    for f in fns:
        fr = set(f.freed())
        cs = [c for c in f.consts if c['kind'] != 7 and c.get('num') is not None and c['rid'] in fr]
        if cs:
            c = max(cs, key=lambda c: c['num'])
            out[f.name] = [c['sym'], c['num'], f.fingerprint()]
    return out


def includers(h):
    return set(gh.affected_units([h]))


def cmd_plan(a):
    """--plan "model.h=+4,maths.h=-1": per tie-sensitive function (tools/g10_scan.tsv) the shift D its unit gets,
    the class the table predicts, and with --compile the measured answer (pads at the top of each header)."""
    spec = {}
    for part in a.plan.split(','):
        h, _, v = part.partition('=')
        spec[h.strip()] = int(v)
    rows = load_scan()
    if not rows:
        sys.exit('no tools/g10_scan.tsv: run --scan first (10 min for the whole tree)')
    inc = {h: includers(h) for h in spec}
    units = sorted(set(r[1] for r in rows))
    shift = {u: sum(d for h, d in spec.items() if u in inc[h]) for u in units}
    meas = {}
    if a.compile:
        if any(d < 0 for d in spec.values()):
            print('note: a removal is compiled as 64 - n pads')
        hd = {h: g.pad_header_top(g.read(lr2paths.srcfile(h)), [g.PAD.replace('%d', h.split('.')[0] + '_%d') % n
                                                                 for n in range(d % 64)]) for h, d in spec.items()}
        us = [u for u in units if shift[u] % 64]
        with ThreadPoolExecutor(a.jobs) as ex:
            for u, b0, b1 in zip(us, ex.map(lambda x: plain_at(x, 0, 'top', {'__all__': ''}), us),
                                 ex.map(lambda x: plain_at(x, 0, 'top', hd), us)):
                meas[u] = (b0, b1)
    bad = 0
    print('%-18s %-9s %-4s %-28s %s' % ('unit', 'addr', 'D', 'predicted (top / after)', 'measured / e = symbols before the body that give class A again'))
    seen = set()
    for ps, u, ad, s_, n in rows:
        if (u, n) in seen:
            continue
        seen.add((u, n))
        d = shift[u] % 64
        both = {r[0]: r[3] for r in rows if r[1] == u and r[4] == n}
        pred = ' / '.join('%s' % (both[k][d] if k in both else 'A') for k in ('top', 'after'))
        moves = any(both[k][d] != 'A' for k in both)
        m = ''
        if u in meas:
            same = meas[u][0].get(n) == meas[u][1].get(n)
            m = 'same code' if same else 'CODE MOVES'
            bad += not same
        elif not d:
            m = 'unit not shifted'
        rp = ''
        if moves or m == 'CODE MOVES':
            t = both.get('after') or both.get('top')
            es = sorted([e for e in range(-31, 33) if e and t[(d + e) % 64] == 'A'], key=abs)[:6]
            rp = '   e: ' + ' '.join('%+d' % e for e in es)
        print('%-18s %-9s %-4s %-28s %s%s' % (u, ad, '%+d' % shift[u], pred + ('  (moves)' if moves else ''), m, rp))
    return 1 if bad else 0


def load_scores(path):
    """cmp.sh summary text -> {addr: percent}; functions it does not list count as 100 (hard)."""
    out = {}
    if path and os.path.exists(path):
        for m in re.finditer(r'\((0x[0-9a-fA-F]+)\) is ([0-9.]+)% similar', open(path, errors='replace').read()):
            out[m.group(1).lower()] = float(m.group(2))
    return out


def free_set(h, rows, scores, inc=None, show=False):
    """-> (hard[64], all[64], n functions): D keeps every 100% function (hard) / every function (all)."""
    inc = includers(h) if inc is None else inc
    hard = [True] * 64
    soft = [True] * 64
    n = 0
    for ps, u, ad, s_, nm in rows:
        if u not in inc:
            continue
        n += 1
        ok = [c == 'A' for c in s_]
        is100 = scores.get(ad.lower(), 100.0) >= 100.0 if scores else True
        soft = [x and y for x, y in zip(soft, ok)]
        if is100:
            hard = [x and y for x, y in zip(hard, ok)]
        if show:
            print('  %-5s %-18s %-9s %-7s keeps its class at D = %s' %
                  (ps, u, ad, 'HARD' if is100 else '%.2f%%' % scores.get(ad.lower(), 0), runs(ok)))
    return hard, soft, n


def cmd_free(a):
    """--free H.h: the symbol-count changes D of this header alone that keep every tie-sensitive function's class.
    --free all: every header, one line (headers no sensitive unit includes are free for ANY declaration edit)."""
    rows = load_scan()
    scores = load_scores(a.cmp)
    if a.free != 'all':
        inc = includers(a.free)
        print('%s is included by %d units; tie-sensitive functions among them (HARD = at 100%%%s):' %
              (a.free, len(inc), '' if scores else '; no --cmp summary given, so all are treated as hard'))
        hard, soft, n = free_set(a.free, rows, scores, inc, show=True)
        print('FREE D for %s (mod 64), keeping every 100%% function : %s' % (a.free, runs(hard)))
        print('                         keeping every function too  : %s' % runs(soft))
        print('  weights: accessor 3, setter 4, member function 1 + params, data member 1 (g10predict.py --weights);')
        print('  a removal of n symbols is D = 64 - n; batch declarations so the total lands in the free set,')
        print('  or take any D and repair the listed functions: --plan "%s=+D" --compile' % a.free)
        return 0
    hs = sorted(f for f in lr2paths.src_names() if f.endswith(('.h', '.inl')))
    free, con = [], []
    for h in hs:
        hard, soft, n = free_set(h, rows, scores)
        (con if n else free).append((h, n, hard))
    print('headers: %d; no tie-sensitive unit includes them (ANY declaration edit is G10-free): %d' % (len(hs), len(free)))
    print('constrained headers: %d (free D keeping the 100%% functions)' % len(con))
    for h, n, hard in sorted(con, key=lambda r: (sum(r[2]), r[0])):
        print('  %-26s %2d fn  free D %2d/64: %s' % (h, n, sum(hard), runs(hard)))
    if a.v:
        print('G10-free headers: ' + ' '.join(h for h, _, _ in free))
    return 0


def cmd_scan(a):
    """exact: per unit, the 64 uniform shifts (pads at the top of the unit) are grouped by the signatures of its
    watch-list functions; one plain compile per group. Resumable (build/g10budget/scan/UNIT.json); --time limits a run."""
    import time
    t0 = time.time()
    units = a.units.split(',') if a.units else sorted(f for f in lr2paths.src_names() if f.endswith('.cpp'))
    pos = a.pos
    sd = os.path.join(ROOT, 'build', 'g10budget', 'scan-' + pos)
    os.makedirs(sd, exist_ok=True)

    def prep(u):
        try:
            fns = measure(u)
            moved = {f.name: f for f in measure(u, k=1)} if pos == 'after' else {}
        except Exception as e:  # noqa: BLE001
            return u, None, ' '.join(str(e).split())[:200]
        watch = []
        for f in fns:
            if not f.freed():
                continue
            dl = [0 if c['kind'] == 7 else 1 for c in f.consts]
            if pos == 'after':      # only what is numbered after the includes moves
                dl = const_deltas(f, moved[f.name]) if f.name in moved else None
                if dl is None:
                    continue
            if not moving(f, dl):
                continue
            sigs = [sig_at(f, dl, d) for d in range(64)]
            if len(set(sigs)) > 1:
                watch.append((f.name, sigs))
        rep = {}
        group = []
        for d in range(64):
            group.append(rep.setdefault(tuple(s[d] for _, s in watch), d))
        base = plain_at(u, 0, pos)       # the logger build's listing is not used for code: plain vs plain only
        state = dict(base=base, group=group, watch=[n for n, _ in watch], done={}, anchor=anchors(fns),
                     tree=tree_hash())
        jp = os.path.join(sd, u + '.json')
        if os.path.exists(jp):
            old = json.load(open(jp))
            # gtp1: reuse only on the same source tree (same code at shift 0 + same signature groups was not enough)
            if old.get('base') == base and old.get('group') == group and old.get('tree') == state['tree']:
                state['done'] = old.get('done', {})
        return u, state, None

    states = {}
    with ThreadPoolExecutor(a.jobs) as ex:
        for u, st, err in ex.map(prep, units):
            if err:
                print('%-22s COMPILE FAILED (%s)' % (u, err))
            else:
                states[u] = st
    extra = [(u, d) for u, st in sorted(states.items()) for d in a.verify
             if st['group'][d] != d and ('v%d' % d) not in st['done']] if a.verify else []
    tasks = [(u, d) for u, st in sorted(states.items()) for d in sorted(set(st['group']))
             if d and str(d) not in st['done']]
    total = sum(len(set(st['group'])) - 1 for st in states.values())
    print('g10budget scan: %d units, %d group compiles in all, %d still to do, %d verify compiles (prep %.0f s)' %
          (len(states), total, len(tasks), len(extra), time.time() - t0), flush=True)

    def run(t):
        u, d = t
        if time.time() - t0 > a.time:
            return u, d, None
        try:
            return u, d, plain_at(u, d, pos)
        except Exception as e:  # noqa: BLE001
            return u, d, {'__error__': str(e)[:100]}

    ndone = 0
    with ThreadPoolExecutor(a.jobs) as ex:
        for u, d, res in ex.map(run, tasks):
            if res is None:
                continue
            st = states[u]
            # keep only the functions whose code differs from shift 0
            st['done'][str(d)] = {n: h for n, h in res.items() if st['base'].get(n) != h}
            ndone += 1
        vbad = vok = 0
        for u, d, res in ex.map(run, extra):
            if res is None:
                continue
            st = states[u]
            r = st['group'][d]
            want = st['done'].get(str(r), {}) if r else {}
            got = {n: h for n, h in res.items() if st['base'].get(n) != h}
            st['done']['v%d' % d] = got
            if got != want:
                vbad += 1
                print('VERIFY MISS %s shift %d (group of %d): %s' % (u, d, r, sorted(set(got) ^ set(want))[:4]))
            else:
                vok += 1
    for u, st in states.items():
        json.dump(st, open(os.path.join(sd, u + '.json'), 'w'))
    left = len(tasks) - ndone
    print('compiled %d, left %d (%.0f s)' % (ndone, left, time.time() - t0))
    if a.verify:
        print('verify (a non-representative shift has the code of its group): %d ok, %d MISS' % (vok, vbad))
    if left:
        print('INCOMPLETE: run the same command again to continue')
        return 2
    rows = []
    miss = 0
    for u, st in sorted(states.items()):
        names = set()
        for d, ch in st['done'].items():
            if not d.startswith('v'):
                names |= set(ch)
        for n in sorted(names):
            if n == '__error__':
                print('%-22s compile error in a variant' % u)
                continue
            cls = {st['base'].get(n): 'A'}
            s = ''
            for d in range(64):
                r = st['group'][d]
                h = st['base'].get(n) if r == 0 else st['done'][str(r)].get(n, st['base'].get(n))
                s += cls.setdefault(h, chr(65 + min(len(cls), 57)))
            if n not in st['watch']:
                miss += 1
            hashes = ','.join('%s=%s' % (c, h) for h, c in sorted(cls.items(), key=lambda kv: kv[1]))
            an = st.get('anchor', {}).get(n) or ['-', -1, '-']
            rows.append((u, gh.addr_of(u, n), n, s, n in st['watch'], '%d:%s' % (an[1], an[0]), an[2], hashes))
    origin = scan_origin_tag()
    keep = [ln for ln in raw_scan_rows() if not (ln.split('\t')[0] == pos and ln.split('\t')[1] in states)]
    new = ['%s\t%s\t%s\t%d\t%s\t%s\t%s\t%s\t%s\t%s' % (pos, u, ad or '?', len(set(s)), s, n, anc, fp, origin, hs)
           for u, ad, n, s, w, anc, fp, hs in rows]
    allrows = sorted(keep + new)
    with open(SCAN, 'w', newline='\n') as fo:
        fo.write('# g10budget.py --scan: functions whose code changes with the symbol count before them (rule G10).\n'
                 '# class per shift 0..63, A = the tree as scanned. pos top = pads before everything (an edit early in\n'
                 '# the headers), after = pads after the last #include before the first function (an edit late in the\n'
                 '# headers / in the unit). gtp1: anchor = num:symbol of the highest freed address constant at shift 0\n'
                 '# (g10system places the CURRENT tree on the string by it), fp = constants fingerprint (another fp now =\n'
                 '# the body changed: row STALE), origin = commit scanned (+dirty), hashes = code hash per class.\n'
                 '# pos\tunit\taddr\tclasses\tshift string\tname\tanchor\tfp\torigin\thashes\n')
        for ln in allrows:
            fo.write(ln + '\n')
    print('TIE-SENSITIVE functions: %d (in %d units); not on the signature watch list (other channel): %d' %
          (len(rows), len(set(r[0] for r in rows)), miss))
    for u, ad, n, s, w, _, _, _ in rows:
        print('  %-20s %-9s %s %s%s' % (u, ad or '?', s, n[:44], '' if w else '   NOT-G10-SIGNATURE'))
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--header')
    ap.add_argument('--d')
    ap.add_argument('--compile', action='store_true')
    ap.add_argument('--census', action='store_true')
    ap.add_argument('--scan', action='store_true')
    ap.add_argument('--pos', choices=('top', 'after'), default='top')
    ap.add_argument('--plan')
    ap.add_argument('--cmp', help='a tools/cmp.sh summary: functions below 100%% become soft constraints')
    ap.add_argument('--free')
    ap.add_argument('--time', type=float, default=420)
    ap.add_argument('--verify', type=lambda s: [int(x) for x in s.split(',')], default=None)
    ap.add_argument('--units')
    ap.add_argument('--jobs', type=int, default=6)
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    if a.free:
        return cmd_free(a)
    if not (a.header or a.census or a.scan or a.plan):
        ap.error('--header H.h, --census, --scan, --plan or --free')
    if a.plan and not a.compile:
        return cmd_plan(a)
    g.in_slot()
    if a.plan:
        return cmd_plan(a)
    if a.scan:
        return cmd_scan(a)
    return cmd_census(a) if a.census else cmd_header(a)


if __name__ == '__main__':
    sys.exit(main())
