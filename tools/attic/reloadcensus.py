#!/usr/bin/env python
"""reloadcensus.py - candidate list for rule CSE-BASE (worker cseb1, 2026-12-07).

usage: python tools/reloadcensus.py [--json build/reccmp.json] [--exe build/LEGORacers2.exe] [--out FILE.tsv]

Two sources, one table:
 1. SCAN: tools/reloadscan.py's available-value analysis over every function below 100%, keeping only
    MEMBER re-reads (`m+OFF`: [base+off], no index) - the original reads the same [base+off] again while a
    register still holds it with no store / call between (or ours does). Rule CSE-BASE: two spellings of one
    pointer (element expression vs named local, or two named locals both set from the element) are two loads;
    one spelling = one load. side=orig: look for a second spelling; side=ours: unify the spelling.
 2. DEVICE: every `match-only` comment / `volatile` in src/*.cpp|*.h whose text says it forces or prevents a
    reload (volatile, re-read, reload, alias, reference local, twice, pad), mapped to the enclosing
    `// FUNCTION:` address.
Each row carries a LANE column (other workers' files from the cseb1 brief) so a sweep can skip them.
"""
import argparse
import collections
import glob
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import builddir  # noqa: E402
import reloadscan as RS  # noqa: E402

LANES = {
    'dfx6': ['displayrender', 'carbuilderscreen', 'hullgeom', 'hud.cpp'],
    'ibud2': ['hullmesh', 'hulltriangle'],
    'hl3': ['.h'],
    'ng41': ['clouds', 'tornado', 'occlusion', 'worldsnow', 'tipbox', 'skelmobile', 'shootingstars', 'oilslick',
             'nameentry', 'materialfx', 'lightning'],
}
LANE_ADDR = {0x4dccc0, 0x467f80, 0x469c50, 0x4fa2b0, 0x46b4d0, 0x4e0560}
KW = re.compile(r'volatile|re-?read|reload|alias|reference local|twice|named pointer|second read|pad', re.I)


def lane_of(path, addr=None):
    if addr in LANE_ADDR:
        return 'dfx6'
    base = os.path.basename(path or '')
    for tag, pats in LANES.items():
        for p in pats:
            if (p == '.h' and base.endswith('.h')) or (p != '.h' and p in base):
                return tag
    return ''


def member_loads(S):
    """register-agnostic count of 32-bit member reads [reg+off] (no index, not esp/ebp frame) per offset.
    A CSE-BASE split shows as one more read of an offset on one side, whatever base register holds it."""
    c = collections.Counter()
    for ins in S['insns']:
        if ins.mnemonic not in ('mov', 'cmp', 'test', 'push', 'add', 'sub', 'and', 'or', 'imul'):
            continue
        ops = ins.op_str.split(', ')
        src = ops[-1] if ins.mnemonic in ('mov', 'add', 'sub', 'and', 'or', 'imul') else ins.op_str
        m = re.search(r'dword ptr \[(e[a-z]{2})(?: \+ (0x[0-9a-f]+|\d+))?\]', src)
        if ins.mnemonic == 'mov' and not ops[0].startswith('e'):
            continue  # a store
        if not m or m.group(1) in ('esp', 'ebp'):
            continue
        c[int(m.group(2), 0) if m.group(2) else 0] += 1
    return c


def src_index(root):
    """address -> file, and a list of device rows."""
    fn_file, devices = {}, []
    for path in sorted(glob.glob(os.path.join(root, 'src', '*.cpp')) + glob.glob(os.path.join(root, 'src', '*.h'))):
        if 'stubs_auto' in path:
            continue
        cur = None
        for n, line in enumerate(open(path, encoding='utf-8', errors='replace'), 1):
            m = re.search(r'//\s*(?:FUNCTION|STUB):\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)', line)
            if m:
                cur = int(m.group(1), 16)
                fn_file[cur] = os.path.basename(path)
                continue
            dev = 'match-only' in line or re.search(r'\bvolatile\b', line)
            if dev and KW.search(line):
                devices.append((cur if path.endswith('.cpp') else None, os.path.basename(path), n, line.strip()[:150]))
    return fn_file, devices


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=os.path.join(builddir.default(), 'reccmp.json'))
    ap.add_argument('--exe', default=os.path.join(builddir.default(), 'LEGORacers2.exe'))
    ap.add_argument('--out')
    a = ap.parse_args()
    root = os.path.dirname(HERE)
    shared = os.environ.get('LR2_SHARED') or root
    RS.HELD_ONLY = True
    orig = RS.Exe(os.path.join(shared, 'iso', 'install', 'LEGO Racers 2.exe'))
    ours = RS.Exe(a.exe)
    data = json.load(open(a.json))['data']
    fn_file, devices = src_index(root)
    score = {int(e['address'], 16): e.get('matching', 0) for e in data if e.get('type') == 1}
    rows = []
    for e in data:
        oa = int(e['address'], 16)
        if e.get('type') != 1 or not e.get('recomp') or e.get('matching', 1) >= 1 or e.get('effective_match'):
            continue
        if not (0x401000 <= oa < 0x519e90):
            continue
        try:
            r = RS.compare(orig, ours, e)
        except Exception:  # noqa
            continue
        if r is None:
            continue
        lo, lr = member_loads(r['A']), member_loads(r['B'])
        dlo = {k: lo[k] - lr[k] for k in set(lo) | set(lr) if lo[k] != lr[k]}
        if dlo and len(dlo) <= 3:
            rows.append(('LOADCOUNT', e['address'], '%.2f' % (100 * e['matching']),
                         'orig' if all(v > 0 for v in dlo.values()) else 'ours' if all(v < 0 for v in dlo.values()) else 'both',
                         'insns %d/%d' % (len(r['A']['insns']), len(r['B']['insns'])),
                         ' '.join('m+%x*%+d' % kv for kv in sorted(dlo.items())), '-',
                         fn_file.get(oa, '?'), lane_of(fn_file.get(oa, '?'), oa), e['name']))
        xo = {k: v for k, v in r['xo'].items() if k and k.startswith('m+')}
        xr = {k: v for k, v in r['xr'].items() if k and k.startswith('m+')}
        if not xo and not xr:
            continue
        side = 'orig' if xo and not xr else 'ours' if xr and not xo else 'both'
        f = fn_file.get(oa, '?')
        rows.append(('SCAN', e['address'], '%.2f' % (100 * e['matching']), side,
                     'regonly' if not r['rest'] else 'rest%d' % len(r['rest']),
                     ' '.join('%s*%d' % kv for kv in sorted(xo.items())) or '-',
                     ' '.join('%s*%d' % kv for kv in sorted(xr.items())) or '-',
                     f, lane_of(f, oa), e['name']))
    for addr, f, n, text in devices:
        sc = score.get(addr)
        rows.append(('DEVICE', '0x%x' % addr if addr else '-', '%.2f' % (100 * sc) if sc is not None else '?', '-', '-',
                     '-', '-', '%s:%d' % (f, n), lane_of(f, addr), text))
    hdr = ('kind', 'address', 'score', 'extra_side', 'otherwise', 'orig_only_member_rereads', 'ours_only_member_rereads',
           'file', 'lane', 'name_or_text')
    lines = ['\t'.join(hdr)] + ['\t'.join(x) for x in rows]
    if a.out:
        open(a.out, 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
    else:
        print('\n'.join(lines))
    c = collections.Counter((r[0], r[3], bool(r[8])) for r in rows)
    print('census: ' + ', '.join('%s/%s%s=%d' % (k[0], k[1], '/lane' if k[2] else '', v) for k, v in sorted(c.items())),
          file=sys.stderr)


if __name__ == '__main__':
    main()
