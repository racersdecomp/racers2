"""idxfold_scan.py (idx1, 2026-12-01): list sub-100 functions whose diff shows the IDX-FOLD signature.

IDX-FOLD (matching_rules.md CX): a member-array element address `&p->m_arr[i]` taken into a NAMED pointer / reference
(or passed to an inline as `const T&`) folds the member offset into the scaled index: `lea r,[i+i*2+3]; [p+r*4+4]`.
Element reads spelled at each use through a base-pointer local (`T* arr = p->m_arr; arr[i].f`) keep it as a
displacement: `lea r,[i+i*2]; [p+r*4+0x10]`. Signature here: the recomp-only side has `lea r,[x + x*k + c]` (c small,
a folded element count) and the orig-only side has `lea r,[x + x*k]` with no constant (or the reverse = ours unfolded).

usage: python tools/idxfold_scan.py [build/reccmp.json]
"""
import json, re, sys

path = sys.argv[1] if len(sys.argv) > 1 else 'build/reccmp.json'
d = json.load(open(path))
FOLD = re.compile(r'lea (\w+), \[(\w+) \+ \2\*(\d) \+ (0x[0-9a-f]+|\d+)\]')
PLAIN = re.compile(r'lea (\w+), \[(\w+) \+ \2\*(\d)\]')
rows = []
for e in d['data']:
    if not e.get('diff'):
        continue
    orig, ours = [], []
    for hunk in e['diff']:
        for blk in hunk[1]:
            for ln in blk.get('orig', []):
                orig.append(ln[1].split('\t')[0].strip())
            for ln in blk.get('recomp', []):
                ours.append(ln[1].split('\t')[0].strip())
    of = sum(1 for x in orig if FOLD.search(x)); op = sum(1 for x in orig if PLAIN.search(x))
    uf = sum(1 for x in ours if FOLD.search(x)); up = sum(1 for x in ours if PLAIN.search(x))
    if (uf and op) or (of and up):
        kind = 'ours-folded' if uf and op else 'orig-folded'
        ex = [x for x in ours if FOLD.search(x) or PLAIN.search(x)][:2] + ['|'] + [x for x in orig if FOLD.search(x) or PLAIN.search(x)][:2]
        rows.append((e['address'], e['matching'], kind, e['name'], '; '.join(ex)))
for r in sorted(rows):
    print('%s %6.2f %-11s %-40s %s' % (r[0], 100 * r[1], r[2], r[3][:40], r[4]))
print('%d functions' % len(rows), file=sys.stderr)
