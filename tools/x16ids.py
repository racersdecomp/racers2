"""x16ids.py: X16-PUSH-FORM census (x16b, 2026-12-06). Sibling of imulorder.py for x87 commutative push form.

For each source variant, compile through tools/tiepredict.py --ids and report, per piece of a split local VAR, the LAST
operand compare between that piece and the multiplier/addend (MULTRE regex on the operand name): who loads first and
the ids/keys. Rule (state_of_the_art.md [ID: X16-PUSH-FORM]): key = height<<24|count<<16|hash16, leaf hash = user
symbol id<<5 or temp id<<6; the larger key loads first. M = multiplier first (`fld st(i); fop [piece]`, resident
first), P = piece first (`fld [piece]; fop st(i)`).

usage (from a worktree root, after `source tools/env.sh`):
  python tools/x16ids.py SPEC.py UNIT 0xFN VAR MULTRE WANT [variant names]
    SPEC.py  VARIANTS = {name: [(old, new), ...]} replacements on src/UNIT (same format as fscore --variant)
    WANT     e.g. x:M,z:P   -> prints OK when every listed component matches
  PARSE=1 re-parses the saved outputs (OUT dir, default build/scratch-x16ids) without compiling.
example: python tools/x16ids.py v.py maths.cpp 0x4a5850 dir 'p_s|tmp#' x:P,y:M,z:P
"""
import sys, os, subprocess, importlib.util, re, queue
from concurrent.futures import ThreadPoolExecutor
wt = os.getcwd()
HERE = os.environ.get('OUT') or os.path.join(wt, 'build', 'scratch-x16ids'); os.makedirs(HERE, exist_ok=True)
spec = importlib.util.spec_from_file_location('v', sys.argv[1]); m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
unit, fn, var, multre, want = sys.argv[2:7]
WANT = dict(w.split(':') for w in want.split(','))
names = sys.argv[7:] or list(m.VARIANTS)
base = open(os.path.join(wt, 'src', unit)).read()
SLOTS = queue.Queue()
for _i in range(2):
    SLOTS.put(_i)
COMP = {'0': 'x', '4': 'y', '8': 'z'}


def run(name):
    if os.environ.get('PARSE'):
        return parse(name, open(os.path.join(HERE, 'x16ids_%s.txt' % name)).read())
    s = base
    for e in m.VARIANTS[name]:
        if e[0] not in s:
            return name, 'SKIP (pattern missing: %r)' % e[0][:50]
        s = s.replace(e[0], e[1], 1)
    slot = SLOTS.get()
    p = os.path.join(wt, 'src', '_x16ids%d_%s' % (slot, unit))
    open(p, 'w').write(s)
    out = subprocess.run([sys.executable, os.path.join(wt, 'tools', 'tiepredict.py'), p, '--fn', fn, '--ids'],
                         capture_output=True, text=True, cwd=wt).stdout
    os.remove(p)
    SLOTS.put(slot)
    open(os.path.join(HERE, 'x16ids_%s.txt' % name), 'w').write(out)
    return parse(name, out)


def parse(name, out):
    last = {}
    for l in out.splitlines():
        mm = re.search(r'@@\S*\s+(\S+)\s([0-9a-f]{8}) vs (\S+) ([0-9a-f]{8})  -> (.*?) first', l)
        if not mm or mm.group(1) == mm.group(3):
            continue
        ops = [(mm.group(1), mm.group(2)), (mm.group(3), mm.group(4))]
        comp = [re.search(r'\(%s\+(\d):flt4\)' % var, o) for o, _ in ops]
        if sum(1 for c in comp if c) != 1:
            continue
        k = 0 if comp[0] else 1
        if not re.search(multre, ops[1 - k][0]):
            continue
        c = COMP[comp[k].group(1)]
        first = mm.group(5).split()[0]
        who = 'P' if first.split('(')[0] == ops[k][0].split('(')[0] else 'M'
        last[c] = (who, ops[k][0].split('(')[0] + ':' + ops[k][1][-4:], ops[1 - k][0] + ':' + ops[1 - k][1][-4:])
    ok = all(last.get(c, ('?',))[0] == w for c, w in WANT.items())
    return name, ('OK  ' if ok else '    ') + ' '.join('%s:%s %s/%s' % (c, last[c][0], last[c][1], last[c][2]) for c in 'xyz' if c in last)


with ThreadPoolExecutor(2) as ex:
    for name, r in ex.map(run, names):
        print('%-22s %s' % (name, r), flush=True)
