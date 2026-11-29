#!/usr/bin/env python
"""decdist.py - score source variants by LOCAL-pass DECISION DISTANCE instead of bytes (fx2, 2026-11-29)

  python tools/decdist.py 0xADDR --variant SPEC.py [NAME ...] [--jobs N] [--show NAME]

For each variant of an fscore variant spec (and 'base' = the tree's source) this runs tools/localwhy.py --variant,
i.e. compiles the variant, replays c2's local (scratch round-robin) pass and maps every local temp to the
original's register, and prints

  name  events=E  diff=D  rr=R  steps=<signature>

  E = number of cursor events (changes of orig-minus-ours rotation offset over the mapped rr temps): the number of
      forced `cursor K I` decisions tools/localwhatif.py would need. 0 with diff=0 = the local pass now makes the
      original's decisions unforced (then check bytes with fscore; the rest is another pass).
  D = mapped local temps whose register differs from the original's.
  R = number of round-robin steps (temps that move the cursor).
  signature = one letter per mapped rr temp, IL order: original register / ours (a=eax c=ecx d=edx), '.' = equal.

Why: the byte score is flat (or worse) for most edits that DO move a decision (e.g. a spelling that adds the wanted
rotation step but changes a test's bytes), so a byte-scored search throws away half-right edits. The distance shows
which edit moves which event, so two half-right edits can be combined. Sorted by (E, D).
"""
import argparse
import concurrent.futures
import os
import re
import runpy
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
ROW = re.compile(r'^([!* ]?)\s*(\d+)\s+(\d+)\s+(.*?)\s+(rr|hint|pre|other)\s+(\S+)\s+(\S+)(?:\s+(eax|ecx|edx|\?|-))?'
                 r'(?:\s+(eax|ecx|edx|\?|-))?\s*(.*)$')
SCR = ['eax', 'ecx', 'edx']
LET = {'eax': 'a', 'ecx': 'c', 'edx': 'd'}


def measure(addr, spec, name):
    cmd = [sys.executable, os.path.join(HERE, 'localwhy.py'), addr, '--all']
    if name != 'base':
        cmd += ['--variant', spec, name]
    p = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, encoding='latin-1')
    rows = []
    for line in p.stdout.splitlines():
        if line.startswith(('#', 'EVENT', 'VERDICT', '   ')):
            continue
        m = ROW.match(line)
        if m:
            rows.append(dict(n=int(m.group(2)), line=int(m.group(3)), il=m.group(4).strip(), path=m.group(5),
                             ours=m.group(6), orig=m.group(7)))
    if not rows:
        return dict(name=name, err=(p.stdout + p.stderr).strip().splitlines()[-1:] or ['no output'], out=p.stdout)
    rr = [r for r in rows if r['path'] == 'rr']
    mapped = [r for r in rr if r['orig'] in SCR and r['ours'] in SCR]
    offs = [(SCR.index(r['orig']) - SCR.index(r['ours'])) % 3 for r in mapped]
    events, prev = 0, 0
    for o in offs:
        if o != prev:
            events += 1
        prev = o
    diff = sum(1 for r in rows if r['orig'] in SCR and r['ours'] in SCR and r['orig'] != r['ours'])
    sig = ' '.join('.' if r['orig'] == r['ours'] else LET[r['orig']] + '/' + LET[r['ours']] for r in mapped)
    return dict(name=name, events=events, diff=diff, rr=len(rr), mapped=len(mapped), sig=sig, out=p.stdout)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr')
    ap.add_argument('--variant', nargs='+', metavar='SPEC [NAME ...]', required=True)
    ap.add_argument('--jobs', type=int, default=3)
    ap.add_argument('--show', help='print the localwhy table of this variant')
    a = ap.parse_args()
    spec = os.path.abspath(a.variant[0])
    names = a.variant[1:] or list(runpy.run_path(spec)['VARIANTS'])
    names = ['base'] + [n for n in names if n != 'base']
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        res = list(ex.map(lambda n: measure(a.addr, spec, n), names))
    for r in sorted(res, key=lambda r: (r.get('events', 99), r.get('diff', 99))):
        if 'err' in r:
            print('%-18s ERROR %s' % (r['name'], r['err']))
        else:
            print('%-18s events=%d diff=%d rr=%d mapped=%d  %s' % (r['name'], r['events'], r['diff'], r['rr'],
                                                                 r['mapped'], r['sig']))
        if a.show == r['name']:
            print(r['out'])


if __name__ == '__main__':
    main()
