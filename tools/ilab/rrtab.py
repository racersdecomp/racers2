"""rrtab.py REGLOG_DEFS.txt - round-robin steps per construct for rr probe benches (rr1 format, kpr1 2026-12-02).
Each bench function is `P; <construct>; P; [tail]` with P = Sink(p->m_a, p->m_b, p->m_c) on p in esi. reglog --defs
output (`python tools/reglog.py BENCH.cpp --fn rrT_ --defs`) -> per function: rr defs strictly between the two probe
groups (= steps the construct adds), the picks, skips, and hint / pre counts inside the window."""
import re, sys
PROBE = re.compile(r'mov t\d+ <- \[esi(\+[48])?\], esi')
cur, rows = None, []
for line in open(sys.argv[1], encoding='latin-1'):
    m = re.match(r'# \?(rrT_\w+?)@@', line)
    if m:
        cur = dict(name=m.group(1), seq=[]); rows.append(cur); continue
    m = re.search(r'^\s*L(\d+)\s+(.*?)\s{2,}t\d+ := (\S+) (rr|hint|pre|other\S*)(?: cur=(\w+))?(?: skip=(\S+))?', line)
    if m and cur is not None:
        cur['seq'].append(dict(il=m.group(2), reg=m.group(3), path=m.group(4), cur=m.group(5), skip=m.group(6),
                               probe=bool(PROBE.search(m.group(2)))))
for r in rows:
    s = r['seq']
    idx = [i for i, x in enumerate(s) if x['probe']]
    if len(idx) < 6:
        print('%-28s ?? probe groups not found' % r['name']); continue
    a, b = idx[2], idx[3]           # end of the first probe group, start of the second
    win = s[a + 1:b]
    rr = [x for x in win if x['path'] == 'rr']
    skips = sum(1 for x in rr if x['skip'])
    print('%-28s steps %d%s  hint %d pre %d other %d | %s' % (
        r['name'], len(rr) + skips, (' (%d skip)' % skips) if skips else '',
        sum(1 for x in win if x['path'] == 'hint'), sum(1 for x in win if x['path'] == 'pre'),
        sum(1 for x in win if x['path'].startswith('other')),
        ' '.join('%s:%s%s' % (x['il'].split()[0], x['reg'], '(skip)' if x['skip'] else '') for x in rr)))
