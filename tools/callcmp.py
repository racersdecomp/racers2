"""callcmp.py - scanner for fx3 FX-C2 (res15, 2026-11-29): a call result compared against a REGISTER.

FX-C2: `cmp eax, <reg>` right after a call (where the other call tests are `test eax, eax`) means the result was a
VARIABLE tested twice in the source (`ok = call(); if (ok) A(); ... if (!ok) break;`): the compare is selected
against the int constant web (a zero / constant register) before the variable is coloured to eax. A one-use test
of the call result always gives `test eax, eax` (24 spellings, fx3).

For every non-exact function: count, in the original and in ours, the calls whose result is compared with
`cmp eax, R` (R a register other than eax, within the next 5 instructions, eax not rewritten in between), and
report rows where the original has more. The register's last plain write before the compare is printed
(`xor R, R` = zero register, `mov R, imm` = constant register).

  python tools/callcmp.py              # ranked table (top 40) of non-exact rows, claimed rows hidden
  python tools/callcmp.py --all --top 0
  python tools/callcmp.py --reverse      # ours has the register compare, the original test eax, eax
  python tools/callcmp.py --zeroweb      # CR1: original `mov [m], 0`, ours `mov [m], zeroreg` (0x47c090: float fields)
  python tools/callcmp.py --fn 0xADDR  # sites in one function
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import firstdiff as fd  # noqa: E402
import constreg as cr  # noqa: E402

REGS = ('ebx', 'esi', 'edi', 'ebp', 'ecx', 'edx', 'bl', 'cl', 'dl', 'bh', 'ch', 'dh')
ACC = ('eax', 'al')


def sites(lst):
    out = []
    for i, ins in enumerate(lst):
        if ins.mn != 'call':
            continue
        for j in range(i + 1, min(i + 6, len(lst))):
            n = lst[j]
            o = cr.ops_split(n.ops)
            if n.mn == 'cmp' and len(o) == 2 and (o[0] in ACC and o[1] in REGS or o[1] in ACC and o[0] in REGS):
                if o[0] in REGS:
                    o = [o[1], o[0]]
                src = None
                for k in range(i - 1, max(-1, i - 400), -1):
                    p = lst[k]
                    po = cr.ops_split(p.ops)
                    if po and po[0] == o[1] and p.mn in ('xor', 'mov', 'lea'):
                        src = '%s %s' % (p.mn, p.ops)
                        break
                out.append((ins.va, n.va, o[1], src))
                break
            if 'eax' in cr.regs_in(n.ops) or n.mn in ('call', 'jmp') or n.mn.startswith('j'):
                break
    return out


def zeroweb(lst):
    """(immediate-0 dword stores, stores of a register last set by xor R, R) - the CR1 zero web."""
    imm = reg = 0
    zero = set()
    for ins in lst:
        o = cr.ops_split(ins.ops)
        if ins.mn == 'xor' and len(o) == 2 and o[0] == o[1]:
            zero.add(o[0])
            continue
        if ins.mn == 'mov' and len(o) == 2 and o[0].startswith('dword ptr ['):
            if o[1] == '0':
                imm += 1
            elif o[1] in zero:
                reg += 1
        if o and o[0] in zero and ins.mn not in ('cmp', 'test', 'push'):
            zero.discard(o[0])
        if ins.mn == 'call':
            zero.discard('eax'); zero.discard('ecx'); zero.discard('edx')
    return imm, reg


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--all', action='store_true', help='include claimed rows')
    ap.add_argument('--fn')
    ap.add_argument('--zeroweb', action='store_true', help='CR1 rows: the original stores immediate 0 where ours stores a zeroed register (o/u = immediate zero stores)')
    ap.add_argument('--reverse', action='store_true', help='rows where OURS has more register compares (the source tests a variable twice where the original tested the call once)')
    ap.add_argument('--exact', action='store_true', help='also scan exact rows (population count)')
    a = ap.parse_args()
    rj = json.load(open(os.path.join(fd.BUILD, 'reccmp.json')))['data']
    po, do = fd.load_pe(fd.ORIG_EXE)
    pr, dr = fd.load_pe(os.path.join(fd.BUILD, 'LEGORacers2.exe'))
    cl = cr.claimed()
    want = int(a.fn, 16) if a.fn else None
    rows = []
    tot = [0, 0, 0]
    for e in rj:
        if not e.get('recomp') or (e.get('matching', 1) >= 1 and not a.exact):
            continue
        addr = int(e['address'], 16)
        if want is not None and addr != want:
            continue
        size = fd.load_sizes(addr)
        if not size:
            continue
        rec = int(e['recomp'], 16)
        try:
            lo = cr.listing(po, do, addr, addr + size)
            lr = cr.listing(pr, dr, rec, fd.our_end(rec))
        except Exception as ex:  # noqa
            if want:
                print('disasm failed', ex)
            continue
        if a.zeroweb:
            (oi, orr), (ui, ur) = zeroweb(lo), zeroweb(lr)
            if want is not None:
                print('%s zero stores: original imm %d reg %d, ours imm %d reg %d' % (e['address'], oi, orr, ui, ur))
                return
            if ur > orr and not (addr in cl and not a.all):
                rows.append(((1 - e['matching']) * size, addr, e['name'], 100 * e['matching'], size, oi, ui,
                             addr in cl, 'reg-stores orig %d ours %d' % (orr, ur)))
            continue
        so, su = sites(lo), sites(lr)
        if want is not None:
            print('%s %s score %.2f size %d' % (e['address'], e['name'], 100 * e['matching'], size))
            for t, s in (('orig', so), ('ours', su)):
                for c, p, r, src in s:
                    print('  %s call 0x%x -> cmp eax, %s at 0x%x   (%s set by: %s)' % (t, c, r, p, r, src))
            return
        tot[0] += 1; tot[1] += len(so); tot[2] += len(su)
        if a.reverse:
            so, su = su, so
        if len(so) <= len(su):
            continue
        if addr in cl and not a.all:
            continue
        rows.append(((1 - e['matching']) * size, addr, e['name'], 100 * e['matching'], size, len(so), len(su),
                     addr in cl, ','.join(sorted(set(s[3] or '?' for s in so)))))
    rows.sort(reverse=True)
    print('%-9s %6s %5s %6s %-5s %s' % ('addr', 'score', 'size', 'dbytes', 'o/u', 'name'))
    for d, addr, name, sc, size, no, nu, c, srcs in rows[:a.top or None]:
        print('0x%06x %6.2f %5d %6.0f %-5s %s%s   [%s]' % (addr, sc, size, d, '%d/%d' % (no, nu), name,
                                                         '  CLAIMED' if c else '', srcs))
    print('%d hits; scanned %d rows: %d original sites, %d ours' % (len(rows), tot[0], tot[1], tot[2]))


if __name__ == '__main__':
    main()
