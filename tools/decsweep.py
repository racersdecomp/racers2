#!/usr/bin/env python
"""decsweep.py - decision-distance pass over the rows of an unnamesweep run (fx2, 2026-11-29)

  python tools/decsweep.py --dir DIR [--min 88] [--max-seconds N] [--jobs N] [--only 0xADDR ...]

Reads DIR/sweep.tsv (tools/unnamesweep.py). For every function with base score >= --min: measures the LOCAL-pass
decision distance of the tree's source (tools/decdist.py: events = forced cursor decisions needed, diff = mapped local
temps in another register than the original's). Functions with no local residue (0 events, 0 diff) are skipped. For
the others every LP4 variant (tools/unnamegen.py) is measured, and a line is printed for each variant whose
(events, diff) is lower than the base's - even when its BYTE score is lower (a half-right edit: it realises one of
the original's decisions and needs a second edit for the rest).
Appends to DIR/dec.tsv: addr unit base-score base-events base-diff then `variant=events/diff/bytes` per variant.
DIR/spec/<addr>.py holds the generated variant spec (fscore / decdist / localwhy --variant can replay it).
Resumable: addresses already in dec.tsv are skipped.
"""
import argparse
import concurrent.futures
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import decdist as DD         # noqa: E402
import unnamegen as UG       # noqa: E402


def write_spec(path, unit, addr):
    full = UG.func_text(os.path.join(ROOT, 'src', unit), addr)
    lines = full.split('\n')
    cs = UG.candidates(lines, 6)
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
    with open(path, 'w', encoding='latin-1', newline='\n') as f:
        f.write('FULL = %r\nVARIANTS = {\n' % full)
        for k, v in var.items():
            if v != full:
                f.write('    %r: [(FULL, %r)],\n' % (k, v))
        f.write('}\n')
    return [k for k, v in var.items() if v != full]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--dir', required=True)
    ap.add_argument('--min', type=float, default=88.0)
    ap.add_argument('--max-seconds', type=int, default=520)
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--only', nargs='*')
    a = ap.parse_args()
    t0 = time.time()
    out = os.path.join(a.dir, 'dec.tsv')
    os.makedirs(os.path.join(a.dir, 'spec'), exist_ok=True)
    done = {l.split('\t')[0] for l in open(out)} if os.path.exists(out) else set()
    rows = []
    for l in open(os.path.join(a.dir, 'sweep.tsv')):
        p = l.rstrip('\n').split('\t')
        if len(p) < 6 or p[2] == 'n/a' or float(p[2]) < a.min or p[0] in done:
            continue
        if a.only and p[0] not in a.only:
            continue
        byt = dict(kv.rsplit('=', 1) for kv in p[5].split())
        if not [v for v in byt.values() if v != 'ERR']:
            continue
        rows.append((p[0], p[1], p[2], byt))
    print('%d functions to do' % len(rows))
    n = 0
    for addr, unit, base, byt in rows:
        if time.time() - t0 > a.max_seconds:
            print('TIME: stopped after %d functions; rerun to resume' % n)
            return 0
        b = DD.measure(addr, None, 'base')
        n += 1
        if 'err' in b or (b['events'] == 0 and b['diff'] == 0):
            with open(out, 'a') as f:
                f.write('%s\t%s\t%s\t%s\t%s\t\n' % (addr, unit, base, b.get('events', 'ERR'), b.get('diff', 'ERR')))
            continue
        spec = os.path.join(a.dir, 'spec', addr + '.py')
        names = [k for k in write_spec(spec, unit, addr) if byt.get(k, 'ERR') != 'ERR']
        with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
            res = list(ex.map(lambda k: DD.measure(addr, spec, k), names))
        cells = []
        for r in res:
            if 'err' in r:
                continue
            cells.append('%s=%d/%d/%s' % (r['name'], r['events'], r['diff'], byt.get(r['name'], '?')))
            if (r['events'], r['diff']) < (b['events'], b['diff']) and r['mapped'] >= b['mapped'] - 1:
                print('BETTER %s %s base %s ev=%d diff=%d -> %s ev=%d diff=%d bytes=%s  [%s]' % (
                    addr, unit, base, b['events'], b['diff'], r['name'], r['events'], r['diff'],
                    byt.get(r['name'], '?'), r['sig']))
        with open(out, 'a') as f:
            f.write('%s\t%s\t%s\t%d\t%d\t%s\n' % (addr, unit, base, b['events'], b['diff'], ' '.join(cells)))
    print('DONE (%d functions this run)' % n)
    return 0


if __name__ == '__main__':
    sys.exit(main())
