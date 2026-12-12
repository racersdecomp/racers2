"""fanout.py - find x87 fan-out copies the original has and ours lacks (RULE X87-FANOUT-COMPOUND, shp16).

The original copies one float to N places through the FPU (`fld [S]; fst [a]; fst [b] ..; fstp [z]`) only
when the value is an FP EXPRESSION; a plain `a = s; b = s;` is copied with integer moves. Evidence 0x4ea690:
`m.v[k] *= intensity` on members that were just set to 1.0f gives the fan-out (c2 folds 1.0 * x after it
has chosen an x87 value); plain assignments give `mov`.

For every function below 100% in a reccmp.json, count fan-outs (fld of a memory operand followed by >= --min-fst
`fst` stores and a closing `fstp`, nothing else in between) in the orig and ours columns of each diff hunk and
list the rows where the original has more.

usage: python tools/fanout.py [build/reccmp.json] [--min-fst 1] [--show]
"""
import json, re, sys, argparse

ap = argparse.ArgumentParser()
ap.add_argument('json', nargs='?', default='build/reccmp.json')
ap.add_argument('--min-fst', type=int, default=1)
ap.add_argument('--show', action='store_true')
a = ap.parse_args()

FLD = re.compile(r'fld (dword|qword) ptr \[(.*)\]$')
FST = re.compile(r'fst (dword|qword) ptr \[(.*)\]$')
FSTP = re.compile(r'fstp (dword|qword) ptr \[(.*)\]$')
strip = lambda s: s.split('\t')[0].strip()


def fanouts(lines):
    out = []
    for i, (ad, t) in enumerate(lines):
        if not FLD.match(t):
            continue
        j, n = i + 1, 0
        while j < len(lines) and FST.match(lines[j][1]):
            j += 1; n += 1
        if n >= a.min_fst and j < len(lines) and FSTP.match(lines[j][1]):
            out.append((ad, n + 1, t))
    return out


d = json.load(open(a.json))['data']
rows = []
for f in d:
    m = f.get('matching', 1) * 100
    if m >= 100 or not f.get('diff'):
        continue
    of, rf = [], []
    for hdr, blocks in f['diff']:
        o, r = [], []
        for b in blocks:
            for x in b.get('both', []):
                o.append((x[0], strip(x[1]))); r.append((x[2], strip(x[1])))
            for x in b.get('orig', []):
                o.append((x[0], strip(x[1])))
            for x in b.get('recomp', []):
                r.append((x[0], strip(x[1])))
        of += fanouts(o); rf += fanouts(r)
    if len(of) > len(rf):
        rows.append((f['address'], m, f['name'], of, rf))
rows.sort(key=lambda x: -x[1])
for ad, m, name, of, rf in rows:
    print('%s %6.2f %-50s orig %d fan-outs, ours %d' % (ad, m, name[:50], len(of), len(rf)))
    if a.show:
        for x in of:
            print('    orig %s x%d  %s' % x)
print('%d rows' % len(rows), file=sys.stderr)
