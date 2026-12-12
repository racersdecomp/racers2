#!/usr/bin/env python
"""tiescan.py UNIT.cpp [UNIT.cpp ...] - deep1-pick: every exact priority tie in c2's global colouring of every function
of the unit (one logged compile per unit), with the function's reccmp score. For each tie: the two ranges, keys, ids,
seq, which popped first, and whether (priority desc, key desc, later insertion first) predicts that order, and
whether the tie decided a register (the two got different registers and both were coloured).

  python tools/tiescan.py UNIT.cpp [UNIT.cpp ...]     (a name in src/ or a path to a copy with the unit's name)
  python tools/tiescan.py --selftest                  (rule G115 on worldrain + hulltriangle as of b7d6c1d2:
                                                       every tie predicted, all decided by the tie key)
Scores come from the build's reccmp.json ('?' when there is no build). Work files: build/work-pickwhy/tmp."""
import argparse
import json
import os
import re
import shutil
import sys

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-pickwhy')
os.makedirs(HERE, exist_ok=True)
sys.path.insert(0, TOOLDIR)
import pickwhy as pw          # noqa: E402
import regwhatif as rw        # noqa: E402
import tiepredict as tp       # noqa: E402

REG = pw.REG


def scores():
    import builddir
    p = os.path.join(builddir.default(), 'reccmp.json')
    if not os.path.exists(p):
        return {}
    d = json.load(open(p))
    return {e['name']: e.get('matching') for e in d['data'] if e.get('name')}


def unit_path(u):
    if os.path.exists(u):
        return u
    p = os.path.join(ROOT, 'src', os.path.basename(u))
    if not os.path.exists(p):
        sys.exit('tiescan: no unit %s (neither a file nor src/%s)' % (u, os.path.basename(u)))
    return p


def scan(units, quiet=False):
    sc = scores()
    tot = dict(ties=0, ok=0, bykey=0, byseq=0, decided=0)
    for unit in units:
        tmp = pw.compile_unit(unit_path(unit))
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
                            if not quiet:
                                print('%-6s %-48s r%d %-10s %-10s pri %5d keys %4x/%-4x seq %3d/%-3d -> %s/%s  %s by %s' % (
                                ('%.1f' % (100 * s100)) if s100 is not None else '?', pretty[:48], s['r'] + 1,
                                A.desc, B.desc, A.pri, A.tie, B.tie, A.seq, B.seq, REG.get(A.reg), REG.get(B.reg),
                                'PRED-OK' if ok else 'PRED-WRONG', how))
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
    print('# totals', tot)
    return tot


def selftest():
    import iltools_selftest as S
    rd = S.run_dir(HERE, 'tiescan')
    units = []
    for u, ad in (('worldrain.cpp', '0x46d3c0'), ('hulltriangle.cpp', '0x50bea0')):
        units.append(S.pin(S.PIN_SLOT_PICK, u, rd, near=ad)[1])
    tot = scan(units, quiet=True)
    ok = tot['ties'] >= 5 and tot['ok'] == tot['ties'] and tot['bykey'] == tot['ties'] and tot['byseq'] == 0
    print('G115 on worldrain + hulltriangle (b7d6c1d2): %d ties, %d predicted, %d by key, %d by insertion : %s' % (
        tot['ties'], tot['ok'], tot['bykey'], tot['byseq'], 'OK' if ok else 'FAIL'))
    if ok:
        S.done_dir(rd)
    print('SELFTEST', 'PASS' if ok else 'FAIL (kept %s)' % rd)
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('units', nargs='*')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not a.units:
        ap.print_help()
        return 2
    scan(a.units)
    return 0


if __name__ == '__main__':
    sys.exit(main())
