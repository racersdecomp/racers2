"""slotsweep.py - join `slotorder --solve` over the slot rows of notes/residue_tally.tsv (fr7 CONTINUE).

For every row whose classes mention "slot" this runs
    python tools/slotorder.py src/UNIT --fn 0xADDR --solve
and writes one TSV row per function:
    fn unit score sole model covered cnt_bad status top_edit votes_after cnt_bad_after needs
status: FRAME-EQ  - "nothing to solve" (every mapped object already at the original offset;
                    the residue is scheduling/push-pop per G98, not the frame)
        SOLVED    - a candidate covers every vote with cnt-bad 0 (top_edit is the lever)
        PARTIAL   - best candidate improves votes but not to full
        NOFIX     - no candidate improves on the current packing
        ERR       - slotorder failed / model != compiler
needs: the "+N refs needed" items of the top candidate (NAME#k(@line)+N[@first], UNINTERF a ~ b).

usage: python tools/slotsweep.py [--tally notes/residue_tally.tsv] [--out PATH] [--jobs 2] [--fn 0x...]
"""
import argparse
import concurrent.futures as cf
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
_SH = (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')))


def unit_of(addr):
    pat = re.compile(r'0x0*%x\b' % addr, re.I)
    for f in sorted(glob.glob(os.path.join(ROOT, 'src', '*.cpp'))):
        try:
            txt = open(f, encoding='latin-1').read()
        except OSError:
            continue
        for m in pat.finditer(txt):
            line = txt[txt.rfind('\n', 0, m.start()) + 1:txt.find('\n', m.end())]
            if 'FUNCTION' in line or 'STUB' in line:
                return os.path.relpath(f, ROOT).replace('\\', '/')
    return None


CAND = re.compile(r'^\s*(\d+)/(\d+) votes cnt-bad (\d+)\s+<-\s+(.*)$')


def solve(addr, unit, timeout):
    try:
        p = subprocess.run([sys.executable, 'tools/slotorder.py', unit, '--fn', '0x%x' % addr, '--solve'],
                           cwd=ROOT, capture_output=True, text=True, timeout=timeout, errors='replace')
        out = p.stdout + p.stderr
    except subprocess.TimeoutExpired:
        return {'status': 'ERR', 'err': 'timeout'}
    r = {'raw': out}
    m = re.search(r'model == compiler: (\w+)', out)
    r['model'] = m.group(1) if m else '?'
    m = re.search(r'votes covered now: (\d+) of (\d+); slots whose count differs from the original now: (\d+)', out)
    if m:
        r['covered'], r['total'], r['cnt_bad'] = int(m.group(1)), int(m.group(2)), int(m.group(3))
    cands = []
    for line in out.splitlines():
        c = CAND.match(line)
        if c:
            cands.append((int(c.group(1)), int(c.group(2)), int(c.group(3)), c.group(4).strip()))
    # best = most votes, then fewest cnt-bad, then fewest edits (shortest text), keep file order otherwise
    cands.sort(key=lambda c: (-c[0], c[2], len(c[3].split())))
    r['cands'] = cands
    if 'nothing to solve' in out:
        r['status'] = 'FRAME-EQ'
    elif 'covered' not in r:
        r['status'] = 'ERR'
        r['err'] = (out.strip().splitlines() or ['?'])[-1][:120]
    elif cands and cands[0][0] == cands[0][1] and cands[0][2] == 0:
        r['status'] = 'SOLVED'
    elif cands and cands[0][0] > r['covered']:
        r['status'] = 'PARTIAL'
    else:
        r['status'] = 'NOFIX'
    return r


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tally', default=os.path.join(_SH, 'notes', 'residue_tally.tsv'))
    ap.add_argument('--out', default=os.path.join(os.path.dirname(ROOT), '_ilout', 'sl2', 'slotsweep.tsv'))
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--timeout', type=int, default=280)
    ap.add_argument('--fn', action='append')
    a = ap.parse_args()
    rows = []
    for line in open(a.tally, encoding='utf-8'):
        f = line.rstrip('\n').split('\t')
        if len(f) < 5 or not f[0].startswith('0x') or 'slot' not in f[3]:
            continue
        addr = int(f[0], 16)
        if a.fn and addr not in [int(x, 16) for x in a.fn]:
            continue
        rows.append((addr, f[1], f[2], f[4]))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    rawdir = os.path.join(os.path.dirname(a.out), 'slotsweep_raw')
    os.makedirs(rawdir, exist_ok=True)

    def one(row):
        addr = row[0]
        unit = unit_of(addr)
        if not unit:
            return row, unit, {'status': 'ERR', 'err': 'no unit'}
        r = solve(addr, unit, a.timeout)
        if 'raw' in r:
            open(os.path.join(rawdir, '%x.txt' % addr), 'w', encoding='utf-8').write(r.pop('raw'))
        return row, unit, r

    res = []
    with cf.ThreadPoolExecutor(max(1, min(a.jobs, 2))) as ex:
        for row, unit, r in ex.map(one, rows):
            res.append((row, unit, r))
            print('0x%x %s %s' % (row[0], r['status'], (r.get('cands') or [('', '', '', r.get('err', ''))])[0][3]), flush=True)
    with open(a.out, 'w', encoding='utf-8') as o:
        o.write('fn\tunit\tsize\tscore\tsole\tmodel\tcovered\tcnt_bad\tstatus\ttop_votes\ttop_cnt_bad\tneeds\tn_cands\n')
        for row, unit, r in res:
            c = (r.get('cands') or [None])[0]
            o.write('0x%x\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%d\n' % (
                row[0], unit, row[1], row[2], row[3], r.get('model', ''),
                '%s/%s' % (r.get('covered', ''), r.get('total', '')), r.get('cnt_bad', ''), r['status'],
                '%d/%d' % (c[0], c[1]) if c else '', c[2] if c else '', c[3] if c else r.get('err', ''),
                len(r.get('cands') or [])))
    print('wrote', a.out)


if __name__ == '__main__':
    main()
