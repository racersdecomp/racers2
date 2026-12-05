#!/usr/bin/env python
"""scratchswap.py - list functions whose FIRST real residue is a scratch-register (eax/ecx/edx) name swap (xr45).

  python tools/scratchswap.py [build/reccmp.json] [--all]

Reads reccmp's aligned diff. Skips orig/recomp pairs that differ only in numbers (address / literal-pool noise).
The first remaining pair is a "scratch swap" when both sides have the same instruction count and become identical
once eax/ecx/edx (and their 16/8-bit parts) are replaced by one placeholder. Prints address, score, the orig address
of that pair and the orig->ours register mapping, so the F7 walk-back (notes/vc6_register_allocation.md, xr43) can
start from it with tools/reglog.py. SCRATCH-ORDER = the first block has the same multiset under the mapping
(order differs); SCRATCH-MIXED = some aligned pair of the first block is a scratch swap, the block also has other
changes. Effective matches (reccmp 'effective', shown as 100.00%*) are skipped. --all also prints the first-residue kind of every other function.
"""
import json, re, sys

SCR = r'\b(e?[acd]x|[acd][lh])\b'
FAM = {'eax': 'a', 'ax': 'a', 'al': 'a', 'ah': 'a', 'ecx': 'c', 'cx': 'c', 'cl': 'c', 'ch': 'c',
       'edx': 'd', 'dx': 'd', 'dl': 'd', 'dh': 'd'}


def nonum(s):
    return re.sub(r'0x[0-9a-f]+|\b\d+\b', 'N', s)


def pairs(diff):
    for _hdr, blocks in diff:
        for b in blocks:
            if 'both' in b:
                continue
            o = [x[1] for x in b.get('orig', [])]
            r = [x[1] for x in b.get('recomp', [])]
            oa = b['orig'][0][0] if b.get('orig') else '?'
            yield oa, o, r


def classify(diff):
    for oa, o, r in pairs(diff):
        if len(o) == len(r) and all(nonum(a) == nonum(b) for a, b in zip(o, r)):
            continue
        if len(o) == len(r) and all(re.sub(SCR, 'R', nonum(a)) == re.sub(SCR, 'R', nonum(b)) for a, b in zip(o, r)):
            m = set()
            for a, b in zip(o, r):
                for x, y in zip(re.findall(SCR, a), re.findall(SCR, b)):
                    if FAM[x] != FAM[y]:
                        m.add('e%sx->e%sx' % (FAM[x], FAM[y]))
            return 'SCRATCH', oa, ','.join(sorted(m)), o[0]
        so = sorted(re.sub(SCR, 'R', nonum(a)) for a in o)
        sr = sorted(re.sub(SCR, 'R', nonum(b)) for b in r)
        if o and so == sr:
            return 'SCRATCH-ORDER', oa, '', o[0]
        if any(nonum(a) != nonum(b) and re.sub(SCR, 'R', nonum(a)) == re.sub(SCR, 'R', nonum(b)) for a, b in zip(o, r)):
            return 'SCRATCH-MIXED', oa, '', (o[0] if o else '-') + ' | ' + (r[0] if r else '-')
        return 'OTHER', oa, '', (o[0] if o else '-') + ' | ' + (r[0] if r else '-')
    return 'NONE', '', '', ''


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    d = json.load(open(args[0] if args else 'build/reccmp.json'))
    for e in d['data']:
        if e.get('type') != 1 or e.get('matching', 1) >= 1 or e.get('effective') or not e.get('diff'):
            continue
        if not 0x401000 <= int(e['address'], 16) < 0x519e90:
            continue
        k, oa, m, txt = classify(e['diff'])
        if k.startswith('SCRATCH') or '--all' in sys.argv:
            print('%s\t%.2f\t%s\t%s\t%s\t%s\t%s' % (e['address'], e['matching'] * 100, k, oa, m, txt[:70], e['name'][:40]))


if __name__ == '__main__':
    main()
