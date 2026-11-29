#!/usr/bin/env python
"""unnamesweep.py - run tools/unnamegen.py's LP4 variants over every non-exact function (fx2, 2026-11-29)

  python tools/unnamesweep.py --out DIR [--max-seconds N] [--jobs N] [--min 0] [--max 100] [--only 0xADDR ...]

For each function below 100% in the last build (snapshot reccmp.json) that has a `// FUNCTION:` marker in src/*.cpp:
generate the un-name variants (each qualifying local alone, twins together, all together), compile each with fscore's
compiler and score it with fscore's scorer (one reccmp database load for the whole sweep). Appends one line per
function to DIR/sweep.tsv (addr, unit, base, best, best variant, every variant score) and writes the winning
function text to DIR/<addr>_<variant>.txt when a variant beats the base. Re-running resumes (addresses already in
sweep.tsv are skipped), so call it again until it prints DONE. Byte-scored: a variant that is half right can score
BELOW the base (0x403bf0: each loop alone); for rows of interest run tools/decdist.py on the generated spec.
"""
import argparse
import os
import re
import sys
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import fscore as FS          # noqa: E402
import unnamegen as UG       # noqa: E402


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', required=True)
    ap.add_argument('--max-seconds', type=int, default=540)
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--min', type=float, default=0.0)
    ap.add_argument('--max', type=float, default=100.0)
    ap.add_argument('--max-uses', type=int, default=6)
    ap.add_argument('--only', nargs='*')
    a = ap.parse_args()
    t0 = time.time()
    os.makedirs(a.out, exist_ok=True)
    tsv = os.path.join(a.out, 'sweep.tsv')
    done = set()
    if os.path.exists(tsv):
        done = {l.split('\t')[0] for l in open(tsv)}
    bdir = os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build'))
    snap = FS.snapshot(bdir, False)
    sc = FS.Scoring(snap)
    comp = FS.Compiler(snap)
    srcdir = os.path.join(ROOT, 'src')
    where = {}
    texts = {}
    for n in sorted(os.listdir(srcdir)):
        if n.endswith('.cpp'):
            texts[n] = FS.read_text(os.path.join(srcdir, n))
            for m in re.finditer(r'// FUNCTION: LEGORACERS2 (0x[0-9a-fA-F]+)', texts[n]):
                where[int(m.group(1), 16)] = (n, m.group(1))
    todo = []
    for ad, e in sorted(sc.build.items()):
        mt = 100.0 * e.get('matching', 1.0)
        if mt >= 100.0 or mt < a.min or mt > a.max or ad not in where:
            continue
        if a.only and ('0x%x' % ad) not in [x.lower() for x in a.only]:
            continue
        if ('0x%x' % ad) in done:
            continue
        todo.append(ad)
    print('%d functions to do (%d done before)' % (len(todo), len(done)))
    nfn = 0
    for ad in todo:
        if time.time() - t0 > a.max_seconds:
            print('TIME: stopped after %d functions; rerun to resume' % nfn)
            return 0
        unit, tag = where[ad]
        text = texts[unit].replace('\r\n', '\n')
        try:
            a0 = text.index('// FUNCTION: LEGORACERS2 %s' % tag)
            b0 = text.index('\n}\n', a0) + 3
        except ValueError:
            continue
        full = text[a0:b0]
        lines = full.split('\n')
        cs = UG.candidates(lines, a.max_uses)
        var = {}
        for c in cs:
            var['u_%s_%d' % (c['name'], c['i'])] = UG.apply(lines, [c])
        groups = {}
        for c in cs:
            groups.setdefault((c['name'], c['expr']), []).append(c)
        for (name, _), g in groups.items():
            if len(g) > 1:
                var['U_%s' % name] = UG.apply(lines, g)
        if len(cs) > 1:
            var['ALL'] = UG.apply(lines, cs)
        var = {k: v for k, v in var.items() if v != full}
        jobs = [('base', text)] + [(k, text[:a0] + v + text[b0:]) for k, v in var.items()]
        with FS.cpu_hold(min(a.jobs, len(jobs))):
            with ThreadPoolExecutor(min(a.jobs, len(jobs))) as ex:
                objs = list(ex.map(lambda j: comp.compile(unit, j[1], None), jobs))
        res = {}
        for (name, _t), (obj, _log) in zip(jobs, objs):
            if obj is None:
                res[name] = None
                continue
            r = sc.score(ad, unit, obj)
            res[name] = None if (r is None or r['ratio'] < 0) else 100.0 * r['ratio']
        base = res.get('base')
        scored = {k: v for k, v in res.items() if k != 'base' and v is not None}
        best = max(scored, key=scored.get) if scored else ''
        with open(tsv, 'a') as f:
            f.write('0x%x\t%s\t%s\t%s\t%s\t%s\n' % (
                ad, unit, 'n/a' if base is None else '%.2f' % base, '%.2f' % scored[best] if best else '', best,
                ' '.join('%s=%s' % (k, 'ERR' if v is None else '%.2f' % v) for k, v in res.items() if k != 'base')))
        if best and base is not None and scored[best] > base + 1e-6:
            print('GAIN 0x%x %s %.2f -> %.2f  %s' % (ad, unit, base, scored[best], best))
            with open(os.path.join(a.out, '0x%x_%s.txt' % (ad, best)), 'w', encoding='latin-1', newline='\n') as f:
                f.write(var[best])
        nfn += 1
    comp.cleanup()
    print('DONE (%d functions this run)' % nfn)
    return 0


if __name__ == '__main__':
    sys.exit(main())
