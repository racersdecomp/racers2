#!/usr/bin/env python
"""slotcensus.py - which non-matching functions differ in STACK SLOTS, and does a frame lever solve them (fr5, 2026-12-05).

usage (from a worktree, after tools/cmp.sh - the solver reads our final code from build/LEGORacers2.exe):
  python tools/slotcensus.py OUTDIR [--budget SECONDS]

1. prefilter, no compile: per-dword final-code reference counts of the original against ours for every function under
   100 in build/reccmp.json: SAME / NOSTACK / COUNT (a slot count differs) / PERM (same counts, other offsets) / SIZE.
2. `slotorder UNIT --fn ADDR --orig --solve` on COUNT / PERM / SIZE, 2 jobs, one file OUTDIR/solve_0xADDR.txt each.
   Resumable: finished functions are skipped; stops starting new ones after --budget seconds (default 430).
3. summary OUTDIR/cens2.tsv: EQUAL (already at the original offsets: the difference FOLLOWS the code), SOLVED (all
   votes and cnt-bad 0), PARTIAL (all votes, cnt-bad lower), VOTES (votes only: another packing), NONE.
Rules for reading the answers: notes/vc6_layout.md section G (FR-13 .. FR-15).
"""
import collections
import glob
import json
import os
import re
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fscore
import slotorder as so

OUT = sys.argv[1] if len(sys.argv) > 1 else sys.exit(__doc__)
BUDGET = int(sys.argv[sys.argv.index('--budget') + 1]) if '--budget' in sys.argv else 430
os.makedirs(OUT, exist_ok=True)
C0 = os.path.join(OUT, 'cens0.tsv')
C2 = os.path.join(OUT, 'cens2.tsv')

# 1. prefilter
rj = json.load(open('build/reccmp.json'))['data']
nm = [x for x in rj if x.get('recomp') and x.get('matching', 1) < 1.0]
out = []
exe = os.path.join('build', 'LEGORacers2.exe')
for x in nm:
    a = int(x['address'], 16)
    try:
        s1, e1, f1 = so.orig_slots(a)
        s2, e2, f2 = so.orig_slots(int(x['recomp'], 16), exe)
    except Exception as ex:
        out.append((a, 'ERR', str(ex)[:60])); continue
    c1 = dict(((k + 4) if e1 else k, v[0]) for k, v in s1.items() if k < 0)
    c2 = dict(((k + 4) if e2 else k, v[0]) for k, v in s2.items() if k < 0)
    if not c1 and not c2: cls = 'NOSTACK'
    elif f1 != f2: cls = 'SIZE'
    elif c1 == c2: cls = 'SAME'
    elif sorted(c1.values()) == sorted(c2.values()): cls = 'PERM'
    else: cls = 'COUNT'
    out.append((a, cls, '%s %.2f f=%x/%x nd=%d' % (x['name'][:50], x['matching'] * 100, f1, f2, sum(1 for k in set(c1) | set(c2) if c1.get(k) != c2.get(k)))))
print(collections.Counter(c for _, c, _ in out))
open(C0, 'w').write(''.join('0x%x\t%s\t%s\n' % t for t in out))

# 2. solver
t0 = time.time()
rows = [l.rstrip('\n').split('\t') for l in open(C0)]
todo = [(r[0], r[1], r[2]) for r in rows if r[1] in ('COUNT', 'PERM', 'SIZE')]
def run(t):
    addr, cls, info = t
    p = os.path.join(OUT, 'solve_%s.txt' % addr)
    if os.path.exists(p) or time.time() - t0 > BUDGET:
        return
    try:
        unit = fscore.find_unit(int(addr, 16), 'src')
    except Exception as ex:
        unit = None
    if not unit:
        open(p, 'w').write('NOUNIT\n'); return
    unit = 'src/' + unit[0]
    try:
        r = subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'slotorder.py'), unit, '--fn', addr, '--orig', '--solve'],
                           capture_output=True, text=True, timeout=150)
        txt = r.stdout + r.stderr
    except subprocess.TimeoutExpired as ex:
        txt = 'TIMEOUT\n' + ((ex.stdout or b'').decode('latin-1') if isinstance(ex.stdout, bytes) else (ex.stdout or ''))
    open(p, 'w').write('# %s %s %s %s\n' % (addr, cls, info, unit) + txt)
with ThreadPoolExecutor(2) as ex:
    list(ex.map(run, todo))
done = sum(1 for a, _, _ in todo if os.path.exists(os.path.join(OUT, 'solve_%s.txt' % a)))
print('done %d of %d' % (done, len(todo)))

# 3. summary
rows = []
for p in sorted(glob.glob(OUT + '/solve_0x*.txt')):
    t = open(p, errors='replace').read()
    h = t.splitlines()[0] if t else ''
    m = re.search(r'votes covered now: (\d+) of (\d+); slots whose count differs from the original now: (\d+)', t)
    c = re.findall(r'^\s+(\d+)/(\d+) votes cnt-bad (\d+)(?: \(frame 0x[0-9a-f]+\))?\s+<- (.*)$', t, re.M)
    mc = 'model==compiler' in t and 'model != compiler' not in t
    if not m:
        st = 'TIMEOUT' if 'TIMEOUT' in t else ('NOUNIT' if 'NOUNIT' in t else 'NOSOLVE')
        last = [l for l in t.splitlines() if l.strip()][-1][:90] if t.strip() else ''
        rows.append((st, h[2:110], last)); continue
    now, full, bad0 = map(int, m.groups())
    best = None
    for g, w, b, nm in c:
        g, b = int(g), int(b)
        if best is None or (g, -b) > (best[0], -best[1]):
            best = (g, b, nm)
    if now == full and bad0 == 0: st = 'EQUAL'
    elif best and best[0] == full and best[1] == 0: st = 'SOLVED'
    elif best and best[0] == full and best[1] < bad0: st = 'PARTIAL'
    elif best and best[0] > now: st = 'VOTES'
    else: st = 'NONE'
    rows.append((st, h[2:100], 'now %d/%d bad %d | best %s' % (now, full, bad0, '%d bad %d <- %s' % best if best else '-')))
rows.sort()
open(C2, 'w').write(''.join('\t'.join(r) + '\n' for r in rows))
print(collections.Counter(r[0] for r in rows))
for r in rows:
    if r[0] in ('SOLVED', 'PARTIAL', 'TIMEOUT', 'NOSOLVE', 'NOUNIT'):
        print(' | '.join(r)[:230])
