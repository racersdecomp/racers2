"""unref.py - the PS2 link map's "Unreferenced symbols" (dead-stripped by the MW linker), against PC functions with
no PS2 pair (ps2x1).

  python tools/ps2/unref.py [--db build/ps1] [--file 'Memory.cpp'] [--list]

A function in that list existed in the original source (it was compiled) but nothing on PS2 called it, so
ps2match could never pair it. On PC the same function may be alive (PC-only callers, vtables, /OPT:REF off for
it) and sit in our tree under a FUN_/VTable placeholder name. Per original file this prints: dead-stripped
functions (demangled), and the PC functions of the mapped unit(s) that have no PS2 pair. Same file + same class
+ compatible parameter count (PC `ret N`) = a naming candidate; the tool does NOT pair them, it lists both sides.
Derived names only (no addresses or bytes from the PS2 files).
"""
import argparse, collections, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import mwdemangle

MAP = os.path.join((os.environ.get('LR2_PS2_EXTRACT') or (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))) + '-ps2-extract'), 'LR2.MAP')


def unref_syms(path=MAP):
    lines = open(path, encoding='latin-1').read().split('\n')
    a = next(i for i, l in enumerate(lines) if l.startswith('# Unreferenced symbols'))
    out = []
    for l in lines[a + 1:]:
        if l.startswith('#'):
            break
        m = re.match(r'\s+(\S.*?)\t\((.*?)\s*\)\s*$', l)
        if m and not m.group(1).startswith('.mwcats_'):
            out.append((m.group(1), m.group(2)))
    return out


def demangle(s):
    try:
        return mwdemangle.demangle(s) or s
    except Exception:
        return s


def nparams(sig):
    i = sig.find('(')
    if i < 0:
        return None
    body, depth, n, cur = sig[i + 1:sig.rfind(')')], 0, 0, ''
    if body.strip() in ('', 'void'):
        return 0
    for ch in body:
        if ch in '(<':
            depth += 1
        elif ch in ')>':
            depth -= 1
        elif ch == ',' and depth == 0:
            n += 1
    return n + 1


def align(dead, pcs):
    # order-preserving alignment: dead (map/source order) vs unpaired PC (address order); a pair needs
    # ret N == 4 * params (thiscall / stdcall) and N > 0, or N == 0 with 0 params; maximise pairs (LCS)
    def kind(nm):
        m = re.match(r'(?:.*::)?(~?)(\w+)(?:\(|$)', nm.split('(')[0] + '(')
        cls = nm.split('(')[0].split('::')
        if 'scalar deleting' in nm or 'vector deleting' in nm:
            return 'gen'
        if len(cls) >= 2 and cls[-1].startswith('~'):
            return 'dtor'
        if len(cls) >= 2 and cls[-1] == cls[-2]:
            return 'ctor'
        return 'fn'

    def ok(d, x):
        kd, kx = kind(d), kind(x.get('name') or x.get('gname') or '')
        if kx == 'gen' or (kd != kx and (kd != 'fn' or kx != 'fn')):
            return False
        n = nparams(d)
        r = x.get('retn') or 0
        return n is not None and ((r == 0 and n == 0) or (r > 0 and r == 4 * n))
    D, P = len(dead), len(pcs)
    T = [[0] * (P + 1) for _ in range(D + 1)]
    for i in range(D - 1, -1, -1):
        for j in range(P - 1, -1, -1):
            T[i][j] = max(T[i + 1][j], T[i][j + 1], T[i + 1][j + 1] + 1 if ok(dead[i], pcs[j]) else 0)
    out, i, j = [], 0, 0
    while i < D and j < P:
        if ok(dead[i], pcs[j]) and T[i][j] == T[i + 1][j + 1] + 1:
            out.append((dead[i], pcs[j])); i += 1; j += 1
        elif T[i + 1][j] >= T[i][j + 1]:
            i += 1
        else:
            j += 1
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--db', default=os.path.join(ROOT, 'build', 'ps1'))
    ap.add_argument('--file')
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--align', action='store_true', help='print order+ret-N alignment proposals (TSV)')
    a = ap.parse_args()
    syms = unref_syms()
    ps2 = json.load(open(os.path.join(a.db, 'ps2db.json')))
    pc = json.load(open(os.path.join(a.db, 'pcdb.json')))
    mt = json.load(open(os.path.join(a.db, 'matches.json')))
    pf = {f['addr']: f for f in ps2['funcs']}
    paired_pc = {p['pc'] for p in mt['pairs']}
    # original file -> our unit(s), by pair majority
    fu = collections.defaultdict(collections.Counter)
    pcf = {f['addr']: f for f in pc['funcs']}
    for p in mt['pairs']:
        if p['band'] == 'HIGH' and p['ps2'] in pf and p['pc'] in pcf and pcf[p['pc']].get('unit'):
            fu[pf[p['ps2']]['file']][pcf[p['pc']]['unit']] += 1
    byfile = collections.defaultdict(list)
    for name, f in syms:
        if '__' in name and f.endswith('.cpp'):
            byfile[f].append(demangle(name))
    unpaired = collections.defaultdict(list)
    for f in pc['funcs']:
        if f.get('unit') and not f.get('library') and f['addr'] not in paired_pc:
            unpaired[f['unit']].append(f)
    tot_dead = sum(len(v) for v in byfile.values())
    rows = []
    for f, dead in byfile.items():
        units = [u for u, _ in fu[f].most_common(2)]
        up = [x for u in units for x in unpaired[u]]
        rows.append((f, len(dead), units, len(up), dead, up))
    have = sum(1 for r in rows if r[3])
    if a.align:
        n = 0
        for r in sorted(rows):
            if a.file and a.file != r[0]:
                continue
            for d, x in align(r[4], sorted(r[5], key=lambda x: x['addr'])):
                n += 1
                cls = d.split('::')[0] if '::' in d else ''
                ours = x.get('name') or x.get('gname')
                same = 'C' if cls and ours.startswith(cls + '::') else '-'
                print('%#x	%s	%s	%s	ret%s	%s' % (x['addr'], ours, d, r[0], x.get('retn'), same))
        print('# %d proposals' % n)
        return
    print('dead-stripped game functions: %d in %d files; files with a mapped unit that has unpaired PC functions: %d'
          % (tot_dead, len(byfile), have))
    print('candidate pool (min(dead, unpaired) summed): %d' % sum(min(r[1], r[3]) for r in rows))
    for r in sorted(rows, key=lambda r: -min(r[1], r[3])):
        if a.file and a.file != r[0]:
            continue
        print('%-34s dead %3d  units %-40s unpaired PC %3d' % (r[0], r[1], ','.join(r[2])[:40], r[3]))
        if a.list or a.file:
            for d in r[4]:  # map order = source order
                print('     dead  ', d)
            for x in sorted(r[5], key=lambda x: x['addr']):
                print('     pc    %#x %-40s ret %s size %d' % (x['addr'], x.get('name') or x.get('gname'), x.get('retn'), x['size']))


if __name__ == '__main__':
    main()
