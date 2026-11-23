#!/usr/bin/env python
"""tiescan.py UNIT.cpp [UNIT.cpp ...] - deep1-pick: every exact priority tie in c2's global colouring of every function
of the unit (one logged compile per unit), with the function's reccmp score. For each tie: the two ranges, keys, ids,
seq, which popped first, and whether (priority desc, key desc, later insertion first) predicts that order, and
whether the tie decided a register (the two got different registers and both were coloured)."""
import os
import re
import shutil
import sys
import json

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-pickwhy')
os.makedirs(HERE, exist_ok=True)
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, TOOLDIR)
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import pickwhy as pw          # noqa: E402
import regwhatif as rw        # noqa: E402
import tiepredict as tp       # noqa: E402

REG = pw.REG


def scores():
    d = json.load(open(os.path.join(ROOT, 'build', 'reccmp.json')))
    return {e['name']: e.get('matching') for e in d['data'] if e.get('name')}


def main():
    sc = scores()
    tot = dict(ties=0, ok=0, bykey=0, byseq=0, decided=0)
    for unit in sys.argv[1:]:
        tmp = pw.compile_unit(unit)
        try:
            names = []
            for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
                if line.startswith('BP %x ' % tp.FN_START):
                    parts = line.rstrip('\n').split(' |')
                    nm = tp.dstr(tp.words(parts[1].partition(':')[2]))
                    if nm not in names:
                        names.append(nm)
            for nm in names:
                filt = re.compile('^' + re.escape(nm) + '$')
                log = rw.parse_log(tmp, filt)
                segs = rw.build_rounds(log)
                # demangled-ish name for the score lookup
                m = re.match(r'^\?(\w+)@(\w+)@@', nm)
                pretty = ('%s::%s' % (m.group(2), m.group(1))) if m else nm.lstrip('?_')
                if m and m.group(1).startswith('?'):
                    pretty = nm
                s100 = sc.get(pretty)
                for s in segs:
                    rnd = log['rounds'][s['r']]
                    first = []
                    for k in s['order']:
                        if k not in first:
                            first.append(k)
                    fresh = [k for k in first if rnd['terms'].get(k)]
                    for i, a in enumerate(fresh):
                        for b in fresh[i + 1:]:
                            A, B = s['nodes'][a], s['nodes'][b]
                            if A.pri != B.pri or A.reg is None or B.reg is None or A.reg == B.reg:
                                continue
                            if not (b in rw.neighbours(s)[a]):
                                continue
                            tot['ties'] += 1
                            pred = sorted([a, b], key=lambda k: rw.sort_key(s['nodes'][k]))
                            ok = pred[0] == a          # a popped first
                            how = 'key' if A.tie != B.tie else 'seq'
                            tot['ok'] += ok
                            tot['by' + how] += 1
                            print('%-6s %-48s r%d %-10s %-10s pri %5d keys %4x/%-4x seq %3d/%-3d -> %s/%s  %s by %s' % (
                                ('%.1f' % (100 * s100)) if s100 is not None else '?', pretty[:48], s['r'] + 1,
                                A.desc, B.desc, A.pri, A.tie, B.tie, A.seq, B.seq, REG.get(A.reg), REG.get(B.reg),
                                'PRED-OK' if ok else 'PRED-WRONG', how))
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
    print('# totals', tot)


if __name__ == '__main__':
    main()
