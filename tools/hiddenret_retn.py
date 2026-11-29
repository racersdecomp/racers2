"""hiddenret_retn.py (fr2, 2026-11-28): usage python tools/hiddenret_retn.py [cmp-summary.txt]
(needs build/ps1/pcdb.json: python tools/ps2/pcdb.py --out build/ps1/pcdb.json, or any tools/ps2/dossier.py run).
PC `ret N` says one dword more than the PS2 signature (all params scalar/pointer/ref) ->
candidate hidden return slot (class returned by value). Thiscall methods and cdecl free functions
(cdecl: ret 0, skipped). Lists open callers."""
import json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hiddenret as H
ROOT = H.ROOT
sc = H.scores(sys.argv[1] if len(sys.argv) > 1 else None)
db = json.load(open(os.path.join(ROOT, 'build', 'ps1', 'pcdb.json')))['funcs']
by = {'0x%x' % f['addr']: f for f in db}
ps2 = H.ps2_table()
PRIM = re.compile(r'^(const\s+)?(unsigned\s+|signed\s+)?(int|char|short|long|float|bool|void)\s*$')
for addr, (sig, conf) in sorted(ps2.items()):
    f = by.get(addr)
    if not f or not f.get('retn'):
        continue
    if '~' in sig:  # deleting destructors take the flags word: not a hidden return
        continue
    m = re.search(r'\((.*)\)', sig)
    if not m:
        continue
    ps = [x.strip() for x in m.group(1).split(',') if x.strip() and x.strip() != 'void']
    words = 0
    ok = True
    for q in ps:
        if q.endswith('*') or q.endswith('&'):
            words += 1
        elif PRIM.match(q):
            words += 1
        elif q == 'double':
            words += 2
        else:
            ok = False
    if not ok:
        continue
    if f['retn'] // 4 != words + 1:
        continue
    callers = ['0x%x' % c for c in f.get('callers', [])]
    open_ = [(c, sc.get(c, '?')) for c in callers if not sc.get(c, '?').startswith('100.00%') or sc.get(c, '').endswith('*')]
    print('%s ret %d  %-55s %s  callers %d open %s' % (addr, f['retn'], sig[:55], conf, len(callers),
          ' '.join('%s(%s)' % c for c in open_)))
