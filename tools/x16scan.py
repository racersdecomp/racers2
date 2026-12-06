"""x16scan.py [build/reccmp.json]: list X16-PUSH-FORM sites (resident-first vs memory-first order of a commutative
x87 fmul/fadd) in every non-exact function. Output TSV: addr name pct orig-addr kinds line. (x16b, 2026-12-06)"""
import json, re, sys
d = json.load(open(sys.argv[1] if len(sys.argv) > 1 else 'build/reccmp.json'))['data']
COMM = ('fmul', 'fadd')


def norm(t):
    return t.split('\t')[0].strip()


def pairs(ins):
    out = []
    for a, b in zip(ins, ins[1:]):
        m1 = re.match(r'fld st\((\d)\)$', a)
        m2 = re.match(r'(fmul|fadd) (dword|qword) ptr \[(.*)\]$', b)
        if m1 and m2:
            out.append(('R', m2.group(1), m2.group(3)))
        m1 = re.match(r'fld (dword|qword) ptr \[(.*)\]$', a)
        m2 = re.match(r'(fmul|fadd)p? st\((\d)\)$|(fmul|fadd) st\(0\), st\((\d)\)$', b)
        if m1 and m2:
            out.append(('M', m2.group(1) or m2.group(3), m1.group(2)))
    return out


rows = []
for r in d:
    if r.get('matching', 1) >= 1 or not r.get('diff'):
        continue
    n = 0
    for hunk in r['diff']:
        groups = hunk[1]
        for g in groups:
            if 'orig' in g or 'recomp' in g:
                o = [norm(x[1]) for x in g.get('orig', [])]
                c = [norm(x[1]) for x in g.get('recomp', [])]
                po, pc = pairs(o), pairs(c)
                for k1, op1, m1 in po:
                    for k2, op2, m2 in pc:
                        if op1 == op2 and m1 == m2 and k1 != k2:
                            n += 1
                            line = ''
                            for x in g.get('recomp', []):
                                mm = re.search(r'\((\w+\.cpp:\d+)\)', x[1])
                                if mm:
                                    line = mm.group(1)
                                    break
                            rows.append((r['address'], r['name'][:50], '%.2f' % (100 * r['matching']), g.get('orig', [[None]])[0][0], 'orig=%s ours=%s %s [%s]' % (k1, k2, op1, m1), line))
for row in rows:
    print('\t'.join(str(x) for x in row))
print('functions:', len(set(r[0] for r in rows)), 'sites:', len(rows), file=sys.stderr)
