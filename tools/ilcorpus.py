#!/usr/bin/env python
"""corpus.py - which IL edits can the front end produce, and from which SOURCE edits? (deep1-ilinv, 2026-11-23)

  python tools/ilcorpus.py build --units a.cpp,b.cpp,... [--per-unit K] [--cap C] [--per-kind P]
                                            [--jobs N] [--budget SEC] [--out corpus.tsv]
  python tools/ilcorpus.py table [corpus.tsv] [--md OUT.md]   (the two mapping tables +
                                            corpus_map.json, the prior ilinv.py reads)
  python tools/ilcorpus.py --selftest

build: per unit, up to K functions (half at 100 in build/reccmp.json, half below; --per-unit), for each every source
edit of gens.py (families own / re / pass / nb / scope; at most --per-kind per kind and --cap per function). The unit
is captured once as BASE (kept in sets/corpus/<unit>). Edits are compiled in BATCHES: one capture per round holds ONE
edit of EACH function of the unit (hunks of different functions do not interact; a batch that does not compile is
split in halves down to single edits). For each edited function: ildiff.distance / explain(base, variant) and the
function's code digest against the base.
Row: unit fn score100 family kind unsafe line il_changed distance il_kinds code_changed keyres_same batch desc
  il_changed   canonical IL differs from the base
  code_changed the function's bytes or relocation names differ from the base compile
  keyres_same  the key residues mod 64 of the function's address constants are the base's (rule G10): when they are
               not, code_changed may come from another edit in the batch shifting keys, not from this edit
Resumable: rows already in the TSV are skipped. --budget stops cleanly (rerun to continue).
"""
import argparse
import hashlib
import json
import os
import re
import sys
import time
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-ilinv')
os.makedirs(HERE, exist_ok=True)
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
sys.path.insert(0, TOOLDIR)
os.environ.setdefault('REGSCREEN_WORK', os.path.join(HERE, 'rs'))
import ildiff as D  # noqa: E402
import ilgens as G  # noqa: E402
import ilmeasure as M  # noqa: E402

COLS = ['unit', 'fn', 'score100', 'family', 'kind', 'unsafe', 'line', 'il_changed', 'distance', 'il_kinds',
        'code_changed', 'keyres_same', 'batch', 'desc']
ANN = re.compile(r'//\s*FUNCTION:\s*LEGORACERS2\s+0x([0-9a-fA-F]+)')
STAGE1_KINDS = []      # filled from ilsolve.py when it exists (see il_kinds_stage1)


def scores():
    d = json.load(open(os.path.join(ROOT, 'build', 'reccmp.json')))
    return {int(r['address'], 16): r.get('matching') for r in d['data']}


def pick(unit, k, sc):
    text = open(os.path.join(ROOT, 'src', unit), errors='replace').read()
    addrs = [int(m, 16) for m in ANN.findall(text)]
    full = [a for a in addrs if sc.get(a) == 1.0]
    held = [a for a in addrs if sc.get(a) is not None and sc.get(a) < 1.0]
    out = held[:k // 2]
    out += full[:k - len(out)]
    if len(out) < k:
        out += [a for a in held if a not in out][:k - len(out)]
    return out


def rowkey(fn, kind, desc):
    return (fn, kind, hashlib.sha1(desc.encode('utf-8', 'replace')).hexdigest()[:10])


def build(a):
    sc = scores()
    out = a.out
    done = set()
    donefn = set()
    if os.path.exists(out):
        for line in open(out, errors='replace'):
            f = line.rstrip('\n').split('\t')
            if len(f) >= len(COLS) and f[0] != 'unit':
                done.add(rowkey(f[1], f[4], f[13]))
                donefn.add((f[0], f[1]))
    else:
        open(out, 'w').write('\t'.join(COLS) + '\n')
    fo = open(out, 'a')
    t00 = time.time()
    for unit in a.units.split(','):
        unit = unit.strip()
        if not unit:
            continue
        if a.budget and time.time() - t00 > a.budget:
            print('BUDGET reached: rerun to continue')
            break
        path = os.path.join(ROOT, 'src', unit)
        text = open(path, newline='', errors='replace').read()
        fns = [f for f in pick(unit, a.per_unit, sc) if (unit, '0x%x' % f) not in donefn]
        if not fns:
            continue
        base = os.path.join(HERE, 'sets', 'corpus', unit)
        if not os.path.exists(os.path.join(base, 'meta.json')):
            M._init()
            M._INIT[0].capture(unit, out=base, quiet=True)
        u = D.unit(base)
        mg = {}
        for f in fns:
            try:
                mg[f] = D.mangled_name(u.meta, f)
                D.FnIL(base, mg[f])
            except Exception as e:  # pylint: disable=broad-except
                print('  0x%x: no IL (%r)' % (f, e))
        from permuter import coff
        import regscreen as RS
        bo = coff.Obj(os.path.join(base, 'ref.obj'))
        bdig = {}
        for f, m in mg.items():
            fb = RS.fn_bytes(bo, m)
            bdig[f] = None if fb is None else RS.digest(fb)
        # variants per function
        todo = {}
        for f in mg:
            errs = []
            vs = G.all_vars(path, f, None, file_text=text, errors=errs)
            per = Counter()
            keep = []
            # spread over kinds: round-robin by kind so --cap keeps variety
            byk = defaultdict(list)
            for v in vs:
                byk[v.kind].append(v)
            r = 0
            while len(keep) < a.cap and any(len(l) > r for l in byk.values()):
                for k in sorted(byk):
                    if len(byk[k]) > r and r < a.per_kind and len(keep) < a.cap:
                        keep.append(byk[k][r])
                r += 1
            keep = [v for v in keep if rowkey('0x%x' % f, v.kind, v.desc) not in done]
            todo[f] = keep
            print('  %s 0x%x (%s): %d variants, %d to run%s' % (unit, f, 'at100' if sc.get(f) == 1.0 else 'held',
                                                               len(vs), len(keep), ('; errors ' + ' | '.join(errs)) if errs else ''),
                  flush=True)
        # batches
        nround = max([len(v) for v in todo.values()] or [0])
        batches = []
        for r in range(nround):
            items = [(f, todo[f][r]) for f in todo if len(todo[f]) > r]
            batches.append(items)

        def run_batch(bi, items, depth=0):
            t = text
            ok_items = []
            for f, v in items:
                t2 = G.apply(t, v.hunks)
                if t2 is None:
                    continue
                t, ok_items = t2, ok_items + [(f, v)]
            if not ok_items:
                return []
            tag = 'c_%s_%d_%d_%d' % (unit.replace('.', '_'), os.getpid(), bi, depth)
            r = M.measure(unit, t, tag, [(mg[f], base) for f, _ in ok_items], save=True)
            if r['cf']:
                if len(ok_items) == 1:
                    return [(f, v, None) for f, v in ok_items]
                h = len(ok_items) // 2
                return run_batch(bi, ok_items[:h], depth * 2 + 1) + run_batch(bi, ok_items[h:], depth * 2 + 2)
            return [(f, v, r['fns'].get(mg[f])) for f, v in ok_items]
        with ThreadPoolExecutor(a.jobs) as exe:
            futs = [exe.submit(run_batch, bi, items) for bi, items in enumerate(batches)]
            for bi, fu in enumerate(futs):
                try:
                    res = fu.result()
                except Exception as e:  # pylint: disable=broad-except
                    print('  batch %d failed %r' % (bi, e))
                    continue
                for f, v, row in res:
                    line = _line(text, v)
                    if row is None or 'err' in (row or {}):
                        vals = [unit, '0x%x' % f, str(int(sc.get(f) == 1.0)), v.family, v.kind, str(int(v.unsafe)), str(line),
                                'CF', '', '', '', '', str(bi), v.desc]
                    else:
                        ilc = row.get('distance', 0) > 0
                        vals = [unit, '0x%x' % f, str(int(sc.get(f) == 1.0)), v.family, v.kind, str(int(v.unsafe)), str(line),
                                str(int(ilc)), '%.2f' % row.get('distance', 0), ','.join(row.get('kinds', [])) or ('-' if ilc else 'none'),
                                str(int(row['digest'] != bdig.get(f))), str(int(row.get('keyres_same', True))), str(bi),
                                v.desc]
                    fo.write('\t'.join(x.replace('\t', ' ').replace('\n', ' ') for x in vals) + '\n')
                    if row and row.get('il') is not None:
                        save_il(unit, f, v, row['il'])
                fo.flush()
        print('%s done: %d functions, %d batches, %.0f s' % (unit, len(mg), len(batches), time.time() - t00), flush=True)
    fo.close()
    return 0


ILDIR = os.path.join(HERE, 'corpus_il')


def il_path(unit, fn, kind, desc):
    k = rowkey(fn, kind, desc)
    return os.path.join(ILDIR, unit, '%s_%s_%s.pkl.gz' % (k[0], re.sub(r'\W', '_', k[1]), k[2]))


def save_il(unit, f, v, light):
    import gzip
    import pickle
    p = il_path(unit, '0x%x' % f, v.kind, v.desc)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with gzip.open(p, 'wb') as fo:
        pickle.dump(light, fo, protocol=4)


def reexplain(a):
    """recompute distance / il_kinds of every row from the saved variant IL (after an ildiff change)"""
    import gzip
    import pickle
    rows = [l.rstrip('\n').split('\t') for l in open(a.tsv, errors='replace')]
    base = {}
    n = 0
    for f in rows[1:]:
        if len(f) < len(COLS) or f[7] in ('CF', ''):
            continue
        p = il_path(f[0], f[1], f[4], f[13])
        if not os.path.exists(p):
            continue
        key = (f[0], f[1])
        if key not in base:
            bd = os.path.join(HERE, 'sets', 'corpus', f[0])
            base[key] = D.FnIL(bd, D.mangled_name(D.unit(bd).meta, int(f[1], 16)))
        with gzip.open(p, 'rb') as fi:
            V = pickle.load(fi)
        B0 = base[key]
        d = D.distance(B0, V)
        ks = sorted({e['kind'] for e in D.explain(B0, V) if e['kind'] != 'keyres'}) if d else []
        f[7] = str(int(d > 0))
        f[8] = '%.2f' % d
        f[9] = ','.join(ks) or ('-' if d else 'none')
        n += 1
    with open(a.tsv + '.tmp', 'w') as fo:
        for f in rows:
            fo.write('\t'.join(f) + '\n')
    os.replace(a.tsv + '.tmp', a.tsv)
    print('re-explained %d rows' % n)
    return 0


def _line(text, v):
    old = v.hunks[0][0]
    p = text.find(old)
    if p < 0:
        return 0
    return text.count('\n', 0, p + len(old) - len(old.lstrip())) + 1


# ------------------------------------------------------------------------------------------ tables
def il_kinds_stage1():
    """the IL edit kinds stage 1 (tools/ilsolve.py) uses, read from its source when present"""
    p = os.path.join(TOOLDIR, 'ilsolve.py')
    kinds = set()
    if os.path.exists(p):
        tx = open(p, errors='replace').read()
        m = re.search(r'KIND_E\s*=\s*\{([^\}]*)', tx)
        if m:
            kinds |= set(re.findall(r"'([\w\-:*]+)'\s*:", m.group(1)))
    tdir = os.path.join(os.environ.get('ILSOLVE_WORK') or os.path.join(ROOT, 'build', 'work-ilsolve'), 'targets')
    if os.path.isdir(tdir):
        for n in os.listdir(tdir):
            try:
                e = json.load(open(os.path.join(tdir, n, 'edit.json')))
                kinds |= {x.get('kind') for x in e.get('edits', []) if x.get('kind')}
            except (OSError, ValueError):
                pass
    return sorted(kinds)


def table(a):
    rows = []
    for line in open(a.tsv, errors='replace'):
        f = line.rstrip('\n').split('\t')
        if len(f) >= len(COLS) and f[0] != 'unit':
            rows.append(dict(zip(COLS, f)))
    src = defaultdict(Counter)
    tot = Counter()
    noil = Counter()
    ilsame = Counter()
    cf = Counter()
    il2src = defaultdict(Counter)
    for r in rows:
        k = G_kind(r['kind'])
        tot[k] += 1
        if r['il_changed'] == 'CF':
            cf[k] += 1
            continue
        if r['il_changed'] == '0':
            noil[k] += 1
            continue
        if r['code_changed'] == '0':
            ilsame[k] += 1
        for ik in (r['il_kinds'] or '-').split(','):
            src[k][ik] += 1
            il2src[ik][k] += 1
    lines = ['## Table 1: source edit kind -> IL edit kinds (corpus %s, %d rows, %d functions, %d units)' % (
        os.path.basename(a.tsv), len(rows), len({(r['unit'], r['fn']) for r in rows}), len({r['unit'] for r in rows})),
        '', '| source kind | n | compile fail | NO IL change | IL change, same code | IL edit kinds (count) |', '|---|---|---|---|---|---|']
    for k in sorted(tot, key=lambda k: -tot[k]):
        n = tot[k] - cf[k]
        ch = n - noil[k]
        lines.append('| %s | %d | %d | %.0f%% | %s | %s |' % (
            k, tot[k], cf[k], 100.0 * noil[k] / max(n, 1), '%.0f%% of IL changes' % (100.0 * ilsame[k] / ch) if ch else '-',
            ', '.join('%s %d' % kv for kv in src[k].most_common(6))))
    lines += ['', '## Table 2: IL edit kind -> source edit kinds that produce it', '',
              '| IL edit kind | rows | source kinds (count) |', '|---|---|---|']
    for ik in sorted(il2src, key=lambda k: -sum(il2src[k].values())):
        lines.append('| %s | %d | %s |' % (ik, sum(il2src[ik].values()),
                                          ', '.join('%s %d' % kv for kv in il2src[ik].most_common(8))))
    st1 = il_kinds_stage1()
    if st1:
        lines += ['', '## Stage-1 IL edit kinds (ilsolve.py) and their source causes in the corpus', '']
        for k in st1:
            hit = il2src.get(_s1map(k))
            lines.append('- %s -> %s' % (k, ('%s' % ', '.join('%s %d' % kv for kv in hit.most_common(4))) if hit
                                         else '**no known source cause**'))
    txt = '\n'.join(lines)
    print(txt)
    if a.md:
        open(a.md, 'w').write(txt + '\n')
    json.dump({'il_to_src': {k: dict(v) for k, v in il2src.items()}, 'src_to_il': {k: dict(v) for k, v in src.items()},
               'rows': len(rows)}, open(os.path.join(HERE, 'corpus_map.json'), 'w'), indent=1)
    return 0


S1MAP = {'merge': 'symbol-merge', 'merge*': 'symbol-merge', 'split': 'symbol-split', 'name': 'named-value-inserted',
         'unname': 'named-value-removed', 'movestmt': 'stmt-moved', 'movexblk': 'stmt-moved', 'swapstmt': 'stmt-swapped',
         'commute': 'operand-swap', 'cmpswap': 'operand-swap', 'reassoc': 'reorder', 'dupread': 'expr-duplicated',
         'reuse': 'expr-reused', 'keyshift': 'keyres', 'ptrint': 'type-change'}


def _s1map(k):
    return S1MAP.get(k, k)


def G_kind(k):
    return ':'.join(k.split(':')[:2])


def selftest():
    # synthetic: hunks_of / apply round trip, batch combination of two functions' edits
    t = 'a\r\nb\r\nc\r\nd\r\n'
    n = 'a\r\nB\r\nc\r\nD\r\n'
    hs = G.hunks_of(t, n)
    ok = G.apply(t, hs) == n
    print('hunks round trip', 'OK' if ok else 'FAIL', hs)
    return 0 if ok else 1


def show(a):
    """recompute one corpus row: corpus.py show UNIT 0xADDR KIND [N]  (the N-th variant of KIND)"""
    unit, addr, kind = a.args[0], int(a.args[1], 16), a.args[2]
    n = int(a.args[3]) if len(a.args) > 3 else 0
    path = os.path.join(ROOT, 'src', unit)
    text = open(path, newline='', errors='replace').read()
    vs = [v for v in G.all_vars(path, addr, None, file_text=text) if v.kind == kind]
    v = vs[n]
    print('%d variants of %s; #%d: %s' % (len(vs), kind, n, v.desc))
    for o, nw in v.hunks:
        print('--- %r' % o[:300])
        print('+++ %r' % nw[:300])
    base = os.path.join(HERE, 'sets', 'corpus', unit)
    if not os.path.exists(os.path.join(base, 'meta.json')):
        M._init()
        M._INIT[0].capture(unit, out=base, quiet=True)
    mg = D.mangled_name(D.unit(base).meta, addr)
    d, log = M.capture(unit, G.apply(text, v.hunks), 'show_%d' % os.getpid())
    if not d:
        print('COMPILE FAILED', log[-600:])
        return 1
    A, B = D.FnIL(base, mg), D.FnIL(d, mg)
    print('distance %.2f' % D.distance(A, B))
    for e in D.explain(A, B):
        print('  %-22s %s' % (e['kind'], e['human'][:400]))
    if a.listing:
        print(A.listing())
        print(B.listing())
    M.release(d)
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('cmd', nargs='?')
    ap.add_argument('args', nargs='*')
    ap.add_argument('--listing', action='store_true')
    ap.add_argument('--units', default='')
    ap.add_argument('--per-unit', type=int, default=20)
    ap.add_argument('--cap', type=int, default=40)
    ap.add_argument('--per-kind', type=int, default=4)
    ap.add_argument('--jobs', type=int, default=3)
    ap.add_argument('--budget', type=float, default=0)
    ap.add_argument('--out', default=os.path.join(HERE, 'corpus.tsv'))
    ap.add_argument('--md')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if a.cmd == 'build':
        import slots
        with slots.hold(cpu=a.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
            return build(a)
    if a.cmd == 'table':
        a.tsv = a.args[0] if a.args else os.path.join(HERE, 'corpus.tsv')
        return table(a)
    if a.cmd == 'show':
        return show(a)
    if a.cmd == 'reexplain':
        a.tsv = a.args[0] if a.args else os.path.join(HERE, 'corpus.tsv')
        return reexplain(a)
    ap.print_help()
    return 2


if __name__ == '__main__':
    sys.exit(main())
