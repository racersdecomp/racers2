#!/usr/bin/env python
"""census.py - one-command census of every non-exact game function (cen1, 2026-11-29).

  python tools/census.py [--full] [--fast] [--no-run]

Rows = notes/progress/fnindex.json (every function below 100, incl. the tested-equivalent ones). Per row:
  residue split into the sub-classes of tools/shapeclass.py (frame, rr-scratch, reg-alloc, store-order, sched-order,
  call-site, inline-call, block-layout, loop-form, x87, zero-piece, const-ref, expr-width, other) in unmatched bytes,
  with the dominant one and the first original address of each; report: bytes per sub-class and top rows per sub-class,
  score, unmatched bytes, residue class (derived: regtriage letter + flags of the scanners), fnindex class,
  IL best vs source score (notes/il_targets.md rows), prior agents (fnindex `agents`), last FN verdict,
  PS2 pair (notes/ps2_names.md), scanner flags:
    regtriage  R/S/P register-only, O order only, N register-induced, X instructions differ
    framescan  FRAME:AGG/BIGGER/SMALLER   zeroweb Z/S flags   absreads ABS   leaadd LEA   bitmerge BIT
  (knot.py needs a saved c2replay set per unit and several minutes per function: not run here; see its own report.)
Output: notes/progress/census.md (sorted by unmatched bytes, summary of bytes per residue class and sub-class),
census.json (--out-dir DIR writes both elsewhere; fnindex.json is still read from notes/progress).

The scanners need a current build (tools/cmp.sh). Their tree-wide outputs are cached in build/census_cache.json keyed
by the sha1 of build/reccmp.json + the tool's own mtime; shapeclass is also cached per function (unit source hash,
score, tool hash). Default: reuse a fresh cache entry, otherwise re-run the cheap
tools (shapeclass ~1.5 min for all rows, seconds when few units changed; zeroweb); the slow ones (framescan ~2 min, absreads, leaadd, bitmerge ~20 s each) run only
with --full, else a stale cache entry is reused and marked stale. --fast = never run anything, cache only (postship).
"""
import argparse, hashlib, json, os, re, subprocess, sys, time
import lr2paths

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
SHARED = os.environ.get('LR2_SHARED') or os.path.dirname(os.path.dirname(ROOT))
NOTES = os.path.join(SHARED, 'notes')
OUT = os.path.join(NOTES, 'progress')
RECCMP = os.path.join(ROOT, 'build', 'reccmp.json')
CACHE = os.path.join(ROOT, 'build', 'census_cache.json')

TOOLS = {  # name: (script, cheap?)
    'shapeclass': ('shapeclass.py', True), 'zeroweb': ('zeroweb.py', True), 'framescan': ('framescan.py', False),
    'absreads': ('absreads.py', False), 'leaadd': ('leaadd.py', False), 'bitmerge': ('bitmerge.py', False)}
ADDR = re.compile(r'0x[0-9a-f]+')


def sha(path):
    try:
        return hashlib.sha1(open(path, 'rb').read()).hexdigest()
    except OSError:
        return ''


def run_tool(name, addrfile):
    script = os.path.join(HERE, TOOLS[name][0])
    cmd = [sys.executable, script] + (['--list', addrfile, '--json'] if name == 'shapeclass' else [])
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, errors='replace')
    if r.returncode:
        print('census: %s failed (%d): %s' % (script, r.returncode, r.stderr[-1500:]), file=sys.stderr)
    return r.stdout


def parse(name, text):
    """-> {addr: flag string}"""
    res = {}
    for ln in text.splitlines():
        if name == 'shapeclass':
            if ln.startswith('SC\t'):
                rec = json.loads(ln[3:])
                res[rec.pop('addr')] = rec
            continue
        t = ln.split()
        if not t:
            continue
        if name == 'framescan':
            if len(t) > 1 and t[1].startswith('0x') and t[0] in ('AGG', 'BIGGER', 'SMALLER', 'SAME', 'OTHER') or \
                    (len(t) > 1 and t[1].startswith('0x') and t[0].isupper()):
                res[t[1]] = 'FRAME:' + t[0]
            continue
        if not t[0].startswith('0x'):
            continue
        a = t[0]
        if name == 'zeroweb':
            fl = [x for x in t if x.startswith(('Z=', 'STORE:'))]
            z = [x for x in t if x.startswith('Z=')]
            zf = ''
            if z:
                o, u = z[0][2:].split('/')
                zf = 'ZERO' if o != u else ''
            st = [x for x in t if x.startswith('STORE:')]
            res[a] = ' '.join(([zf] if zf else []) + st) or ''
        elif name == 'absreads':
            res[a] = 'ABS'
        elif name == 'leaadd':
            res[a] = ' '.join(x for x in t if x.startswith(('LEA-ORIG', 'ADD-ORIG'))) or 'LEA'
        elif name == 'bitmerge':
            res[a] = 'BIT'
    return {k: v for k, v in res.items() if v}


def gather(rows, full, fast, no_run):
    cache = {}
    try:
        cache = json.load(open(CACHE))
    except Exception:
        pass
    key = sha(RECCMP)
    addrfile = os.path.join(ROOT, 'build', 'census_addrs.txt')
    open(addrfile, 'w').write('\n'.join(r['addr'] for r in rows))
    afall = addrfile
    out, stale = {}, []
    for name, (script, cheap) in TOOLS.items():
        k = key + ':' + str(int(os.path.getmtime(os.path.join(HERE, script))))
        ent = cache.get(name)
        fresh = ent and ent.get('key') == k
        if name == 'shapeclass' and not fresh and not fast and not no_run and key:
            # per-function cache: re-classify only functions whose unit source hash or score (or the tool) changed
            t0 = time.time()
            old = (ent or {}).get('fn', {})
            fn, todo = {}, []
            tv = sha(os.path.join(HERE, script))[:8] + sha(os.path.join(HERE, 'regtriage.py'))[:8]
            for r in rows:
                h = sha(lr2paths.srcfile(r['unit'])) + ':%s:%s' % (r['score'], tv)
                if r['addr'] in old and old[r['addr']][0] == h:
                    fn[r['addr']] = old[r['addr']]
                else:
                    todo.append((r['addr'], h))
            if todo:
                open(addrfile, 'w').write('\n'.join(a for a, _ in todo))
                got = parse(name, run_tool(name, addrfile))
                for a, h in todo:
                    if a in got:        # a crashed run leaves no entry, so the next run retries
                        fn[a] = [h, got[a]]
            ent = {'key': k if all(r['addr'] in fn for r in rows) else '', 'fn': fn, 'data': {a: v[1] for a, v in fn.items()}, 'at': time.strftime('%Y-%m-%d %H:%M')}
            cache[name] = ent
            fresh = True
            print('census: shapeclass %d of %d functions re-run in %.0fs' % (len(todo), len(rows), time.time() - t0), file=sys.stderr)
        elif not fresh and not fast and not no_run and (cheap or full) and key:
            t0 = time.time()
            txt = run_tool(name, addrfile)
            ent = {'key': k, 'data': parse(name, txt), 'at': time.strftime('%Y-%m-%d %H:%M')}
            cache[name] = ent
            print('census: ran %s in %.0fs (%d hits)' % (name, time.time() - t0, len(ent['data'])), file=sys.stderr)
            fresh = True
        if ent:
            out[name] = ent['data']
            if not fresh:
                stale.append(name)
    try:
        json.dump(cache, open(CACHE, 'w'))
    except OSError:
        pass
    return out, stale


def il_rows():
    """fn -> (best IL score, source line of the row) from notes/il_targets.md"""
    res = {}
    try:
        lines = open(os.path.join(NOTES, 'il_targets.md'), encoding='utf-8', errors='replace').read().splitlines()
    except OSError:
        return res
    for ln in lines:
        c = [x.strip() for x in ln.strip().strip('|').split('|')]
        if len(c) < 5 or not re.match(r'^0x[0-9a-f]+$', c[0]):
            continue
        m = re.findall(r'(\d+(?:\.\d+)?)\s*(?:->|→)\s*(\d+(?:\.\d+)?)', c[2])
        if m:
            base, best = float(m[-1][0]), float(m[-1][1])
            old = res.get(c[0])
            if old is None or best > old[0]:
                res[c[0]] = (best, base)
    return res


def ps2_pairs():
    res = {}
    try:
        for ln in open(os.path.join(NOTES, 'ps2_names.md'), encoding='utf-8', errors='replace'):
            if ln.startswith('| 0x'):
                c = [x.strip() for x in ln.strip().strip('|').split('|')]
                if len(c) >= 5:
                    res[c[0]] = (c[2], c[3], c[4])
    except OSError:
        pass
    return res


def derive(rt, flags):
    """primary residue class from the regtriage letter (the instruction-level view); scanner flags are tags"""
    if rt in ('R', 'S', 'P', 'N'):
        return 'register'
    if rt == 'O':
        return 'scheduling'
    if rt == 'X':
        return 'shape'
    return 'unknown'


def split(rec, unmatched):
    """shapeclass weights -> {sub-class: share of the row's unmatched bytes}, largest first"""
    w = (rec or {}).get('sub') or {}
    tot = sum(w.values())
    if not tot:
        return {'unknown': round(unmatched, 1)}
    return {k: round(unmatched * v / tot, 1) for k, v in sorted(w.items(), key=lambda kv: -kv[1])}


def tags(flags):
    f = ' '.join(flags)
    t = []
    for k, n in (('FRAME:', 'frame'), ('STORE:', 'store-order'), ('ZERO', 'zero-piece'), ('LEA', 'lea/add'),
                 ('ADD-ORIG', 'lea/add'), ('BIT', 'bitmerge'), ('ABS', 'abs-read')):
        if k in f and n not in t:
            t.append(n)
    return t


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--full', action='store_true', help='also run the slow scanners')
    ap.add_argument('--fast', action='store_true', help='never run a scanner; cache only')
    ap.add_argument('--no-run', action='store_true')
    ap.add_argument('--out-dir', help='write census.md / census.json here instead of notes/progress')
    ap.add_argument('--top', type=int, default=0, help='limit the md table to N rows (json is complete)')
    a = ap.parse_args()
    outdir = a.out_dir or OUT
    fi = json.load(open(os.path.join(OUT, 'fnindex.json')))
    rows = fi['functions']
    tools, stale = gather(rows, a.full, a.fast, a.no_run)
    il, ps2 = il_rows(), ps2_pairs()
    out = []
    for r in rows:
        ad = r['addr']
        sc = tools.get('shapeclass', {}).get(ad) or {}
        rt = sc.get('rt', '')
        sp = split(sc, r['unmatched'])
        dom = next(iter(sp))
        flags = [tools[n][ad] for n in ('framescan', 'zeroweb', 'absreads', 'leaadd', 'bitmerge') if ad in tools.get(n, {})]
        ilv = il.get(ad)
        p = ps2.get(ad)
        v = (r.get('verdict') or '').replace('|', '/')
        out.append({'addr': ad, 'name': r['name'], 'unit': r['unit'], 'size': r['size'], 'score': r['score'],
                    'unmatched': r['unmatched'], 'status': r['status'], 'rt': rt, 'flags': flags,
                    'residue': derive(rt, flags), 'tags': tags(flags), 'fn_class': r.get('class'),
                    'dom': dom, 'dom_share': round(sp[dom] / r['unmatched'], 2) if r['unmatched'] else 0,
                    'split': sp, 'site': sc.get('site', {}),
                    'il_best': ilv[0] if ilv else None, 'il_base': ilv[1] if ilv else None,
                    'agents': len(r.get('agents') or []), 'verdict': v[:140], 'verdict_by': r.get('verdict_by'),
                    'ps2': p[0] if p else None, 'ps2_conf': p[2] if p else None})
    out.sort(key=lambda x: -x['unmatched'])
    summ = {}
    for x in out:
        s = summ.setdefault(x['residue'], [0, 0.0])
        s[0] += 1
        s[1] += x['unmatched']
    tsumm = {}
    for x in out:
        for t in x['tags']:
            q = tsumm.setdefault(t, [0, 0.0])
            q[0] += 1
            q[1] += x['unmatched']
    fsumm = {}
    for x in out:
        s = fsumm.setdefault(x['fn_class'] or '-', [0, 0.0])
        s[0] += 1
        s[1] += x['unmatched']
    tot = sum(x['unmatched'] for x in out)
    ssumm = {}      # sub-class: [rows with it, bytes, rows it dominates, bytes of those rows, bytes inside shape rows]
    for x in out:
        for k, v in x['split'].items():
            q = ssumm.setdefault(k, [0, 0.0, 0, 0.0, 0.0])
            q[0] += 1
            q[1] += v
            if x['residue'] == 'shape':
                q[4] += v
        ssumm[x['dom']][2] += 1
        ssumm[x['dom']][3] += x['unmatched']
    os.makedirs(outdir, exist_ok=True)
    json.dump({'generated': time.strftime('%Y-%m-%dT%H:%M'), 'stale_tools': stale, 'total_unmatched': tot,
               'by_residue': summ, 'by_sub': {k: {'rows': v[0], 'bytes': round(v[1]), 'dom_rows': v[2],
                                                  'dom_row_bytes': round(v[3]), 'shape_bytes': round(v[4])} for k, v in ssumm.items()}, 'by_tag': tsumm, 'by_fn_class': fsumm, 'rows': out}, open(os.path.join(outdir, 'census.json'), 'w'), indent=0)
    L = ['# Census of non-exact functions', '',
         'Generated by `python tools/census.py` (%s); %d functions, %.0f unmatched bytes. Stale scanner caches: %s.' % (
             time.strftime('%Y-%m-%d %H:%M'), len(out), tot, ', '.join(stale) or 'none'), '',
         'Residue class = derived from regtriage (R/S/P/N register, O order, X instructions differ) + scanner flags '
         '(FRAME:*, ZERO/STORE:*, LEA, BIT, ABS). IL = best IL-search score / base from il_targets.md. '
         'PS2 = pair in ps2_names.md.', '', '## Unmatched bytes per sub-class (tools/shapeclass.py)', '',
         'Each row\'s unmatched bytes are divided over the sub-classes of its differing instructions (by instruction '
         'bytes). Per function detail: `python tools/shapeclass.py 0xADDR -v`. Heuristic leads, not verdicts.', '',
         '| sub-class | bytes | share | of it in shape rows | rows with it | rows it dominates | bytes of those rows |',
         '|---|---|---|---|---|---|---|']
    for k, v in sorted(ssumm.items(), key=lambda kv: -kv[1][1]):
        L.append('| %s | %.0f | %.1f%% | %.0f | %d | %d | %.0f |' % (k, v[1], 100 * v[1] / tot if tot else 0, v[4], v[0], v[2], v[3]))
    L += ['', '## Top rows per sub-class', '',
          'address unit: bytes of that sub-class (share of the row, first original address).', '']
    for k, v in sorted(ssumm.items(), key=lambda kv: -kv[1][1]):
        top = sorted((x for x in out if k in x['split']), key=lambda x: -x['split'][k])[:10]
        L.append('- **%s**: %s' % (k, '; '.join('%s %s %.0f (%.0f%%, %s)' % (
            x['addr'], x['unit'], x['split'][k], 100 * x['split'][k] / x['unmatched'] if x['unmatched'] else 0,
            x['site'].get(k, '-')) for x in top)))
    L += ['', '## Unmatched bytes per residue class', '',
         '| class | functions | unmatched bytes | share |', '|---|---|---|---|']
    for k, (n, b) in sorted(summ.items(), key=lambda kv: -kv[1][1]):
        L.append('| %s | %d | %.0f | %.1f%% |' % (k, n, b, 100 * b / tot if tot else 0))
    L += ['', '## Scanner tags (overlapping: a function can carry several; bytes are the whole function residue)', '',
          '| tag | functions | unmatched bytes |', '|---|---|---|']
    for k, (n, b) in sorted(tsumm.items(), key=lambda kv: -kv[1][1]):
        L.append('| %s | %d | %.0f |' % (k, n, b))
    L += ['', '## By fnindex verdict class (what the last worker called it)', '', '| class | functions | unmatched bytes |', '|---|---|---|']
    for k, (n, b) in sorted(fsumm.items(), key=lambda kv: -kv[1][1]):
        L.append('| %s | %d | %.0f |' % (k, n, b))
    L += ['', '## Rows (sorted by unmatched bytes)', '',
          '| addr | name | unit | score | unmatched | rt | residue | sub-classes (bytes) | flags | IL best/base | agents | PS2 | last verdict |',
          '|---|---|---|---|---|---|---|---|---|---|---|---|---|']
    for x in (out[:a.top] if a.top else out):
        L.append('| %s | %s | %s | %.2f | %.0f | %s | %s | %s | %s | %s | %d | %s | %s |' % (
            x['addr'], x['name'].replace('|', '/'), x['unit'], x['score'], x['unmatched'], x['rt'] or '-', x['residue'],
            ', '.join('%s %.0f' % kv for kv in list(x['split'].items())[:3]),
            ' '.join(x['tags']) or '-', ('%.2f/%.2f' % (x['il_best'], x['il_base'])) if x['il_best'] is not None else '-',
            x['agents'], 'y' if x['ps2'] else '-', x['verdict'] or '-'))
    open(os.path.join(outdir, 'census.md'), 'w', encoding='utf-8').write('\n'.join(L) + '\n')
    print('census: %d rows, %.0f bytes -> %s' % (len(out), tot, os.path.join(outdir, 'census.md')))
    for k, v in sorted(ssumm.items(), key=lambda kv: -kv[1][1]):
        print('  sub %-13s %7.0f bytes, dominates %3d rows' % (k, v[1], v[2]))
    for k, (n, b) in sorted(summ.items(), key=lambda kv: -kv[1][1]):
        print('  %-12s %4d fns %7.0f bytes' % (k, n, b))


if __name__ == '__main__':
    main()
