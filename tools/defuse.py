"""defuse.py - find x87 store+reload vs kept-on-stack differences (RULE X87-DEF-USE-ADJACENT).

For every function below 100% in a reccmp.json, scan each diff hunk on both sides for
  SR : `fstp <size> ptr [X]` followed within --win instructions by `fld <size> ptr [X]` (store, then reload)
  FST: `fst <size> ptr [X]` (value stored but kept on the FPU stack)
and list the functions where one side has a store+reload the other side lacks while the other has an
extra `fst` (or simply more SR pairs). Those are the rows where an unrelated statement sits between a
float's last definition and its use (ours SR, orig FST = move the statement above the definition) or
the reverse (orig SR, ours FST = the original had a statement in between).

usage: python tools/defuse.py [build/reccmp.json] [--min 0] [--max 100] [--win 6] [--addr 0x...] [--show]
"""
import json, re, sys, argparse

ap = argparse.ArgumentParser()
ap.add_argument('json', nargs='?', default='build/reccmp.json')
ap.add_argument('--min', type=float, default=0.0)
ap.add_argument('--max', type=float, default=100.0)
ap.add_argument('--win', type=int, default=6)
ap.add_argument('--addr', default=None)
ap.add_argument('--loose', action='store_true', help='allow x87 instructions between store and reload')
ap.add_argument('--show', action='store_true', help='print the SR / FST lines per hunk')
a = ap.parse_args()

FSTP = re.compile(r'fstp (dword|qword) ptr \[(.*)\]$')
FST = re.compile(r'fst (dword|qword) ptr \[(.*)\]$')
FLD = re.compile(r"f(?:ld|add|sub|subr|mul|div|divr|com|comp) (dword|qword) ptr \[(.*)\]$")  # any x87 read of the slot
strip = lambda s: s.split('\t')[0].strip()


def scan(lines):
    """lines: list of (addr, text). Returns (sr list, fst list) of (addr, slot)."""
    sr, fst = [], []
    for i, (ad, t) in enumerate(lines):
        m = FSTP.match(t)
        if m:
            slot = (m.group(1), m.group(2))
            for j in range(i + 1, min(len(lines), i + 1 + a.win)):
                n = FLD.match(lines[j][1])
                if n and (n.group(1), n.group(2)) == slot:
                    sr.append((ad, slot[1]))
                    break
                # strict (default): only non-x87 instructions between the store and the reload
                if lines[j][1].startswith('f') and not a.loose:
                    break
                if FSTP.match(lines[j][1]) and FSTP.match(lines[j][1]).group(2) == slot[1]:
                    break
        m = FST.match(t)
        if m:
            fst.append((ad, m.group(2)))
    return sr, fst


d = json.load(open(a.json))['data']
rows = []
for f in d:
    m = f.get('matching', 1) * 100
    if m >= 100 or not f.get('diff') or not (a.min <= m <= a.max):
        continue
    if a.addr and f['address'] != a.addr:
        continue
    tot = {'osr': 0, 'rsr': 0, 'ofst': 0, 'rfst': 0}
    hunks = []
    for hdr, blocks in f['diff']:
        o, r = [], []
        for b in blocks:
            for x in b.get('both', []):
                o.append((x[0], strip(x[1])))
                r.append((x[2], strip(x[1])))
            for x in b.get('orig', []):
                o.append((x[0], strip(x[1])))
            for x in b.get('recomp', []):
                r.append((x[0], strip(x[1])))
        osr, ofst = scan(o)
        rsr, rfst = scan(r)
        # only count what differs between the sides inside the hunk (slot names may differ: compare counts)
        if len(osr) != len(rsr) or len(ofst) != len(rfst):
            hunks.append((hdr, osr, rsr, ofst, rfst))
            tot['osr'] += len(osr); tot['rsr'] += len(rsr)
            tot['ofst'] += len(ofst); tot['rfst'] += len(rfst)
    if not hunks:
        continue
    kind = []
    if tot['rsr'] > tot['osr']:
        kind.append('OURS-RELOAD')   # ours stores+reloads where orig keeps it: move the in-between statement up
    if tot['osr'] > tot['rsr']:
        kind.append('ORIG-RELOAD')   # orig stores+reloads where ours keeps it
    if tot['ofst'] > tot['rfst']:
        kind.append('ORIG-FST')      # orig keeps a stored value on the stack (fst) where ours pops it
    if tot['rfst'] > tot['ofst']:
        kind.append('OURS-FST')
    if not kind:
        continue
    size = f.get('size') or 0
    rows.append((f['address'], m, f['name'], kind, tot, hunks))

rows.sort(key=lambda x: -x[1])
for ad, m, name, kind, tot, hunks in rows:
    print('%s %6.2f %-48s %-24s orig sr%d fst%d | ours sr%d fst%d' % (
        ad, m, name[:48], '+'.join(kind), tot['osr'], tot['ofst'], tot['rsr'], tot['rfst']))
    if a.show:
        for hdr, osr, rsr, ofst, rfst in hunks:
            print('   %s orig SR %s FST %s | ours SR %s FST %s' % (hdr, osr, ofst, rsr, rfst))
print('%d rows' % len(rows), file=sys.stderr)
