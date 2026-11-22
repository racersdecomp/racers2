#!/usr/bin/env python
"""regtriage.py - is a function's diff against the original register-only? (cx22)

  python tools/regtriage.py 0xADDR [0xADDR ...] | --list FILE  [--out F.tsv] [-v]

Scores each function of the LAST build (build/<unit>.obj, the scorer of fscore) and compares the two instruction
lists the scorer aligned (names already substituted by reccmp) after replacing every register by its size class.
Classes:
  I   identical (100)
  R   same instruction stream, registers differ (the only true "register-only" class)
  S   as R after also abstracting [esp+N] / [ebp-N] displacements and `sub esp, N` (register + stack slot)
  P   as S after deleting every `push reg` / `pop reg` on both sides: a value lives in a callee-saved register on one
      side and in a scratch register on the other (nx = pushes+pops deleted, orig/ours)
  O   same multiset of abstracted instructions in another order (scheduling / block order + maybe registers)
  N   register-induced: the instructions without a partner are only push / pop reg, reg-reg mov / xor / test / cmp
      and jumps (a copy more or less, a zero register against `test`)
  X   instructions differ: columns nx (instructions without a partner, orig/ours) and the first such pair
Output per function: addr unit score cls n_orig n_ours nreg nx first-difference.
--list FILE: one address per line (first 0x... token of each line is taken).
"""
import argparse
import difflib
import os
import re
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)

REG32 = 'eax ecx edx ebx esi edi ebp'.split()
REG16 = 'ax cx dx bx si di bp'.split()
REG8 = 'al cl dl bl ah ch dh bh'.split()
RCLS = {}
for _r in REG32:
    RCLS[_r] = 'R32'
for _r in REG16:
    RCLS[_r] = 'R16'
for _r in REG8:
    RCLS[_r] = 'R8'
RRE = re.compile(r'\b(' + '|'.join(REG32 + REG16 + REG8) + r')\b')
LINE = re.compile(r'\s*	\([^()]*:\d+\)\s*$')
SLOT = re.compile(r'\[(esp|ebp|R32)( [-+] (0x[0-9a-f]+|\d+))?\]')


def absreg(s):
    return RRE.sub(lambda m: RCLS[m.group(1)], s)


def absslot(s):
    s = re.sub(r'\[esp( [-+] (0x[0-9a-f]+|\d+))?\]', '[esp S]', s)
    s = re.sub(r'^(sub|add) esp, (0x[0-9a-f]+|\d+)$', r'\1 esp, S', s)
    return s


BENIGN = re.compile(r'^((push|pop) R32|(mov|xor|test|cmp|xchg) R(32|16|8), R(32|16|8)|j\w+ @)$')


def clean(insts):
    """strip the source-line suffix; jump displacements (relative to the next instruction) -> instruction index"""
    addrs = [int(a, 16) if a else -1 for a, _ in insts]
    idx = {a: k for k, a in enumerate(addrs) if a >= 0}
    out = []
    for k, (_, t) in enumerate(insts):
        t = LINE.sub('', t).strip()
        m = re.match(r'^(j\w+|loop\w*|call) (-?0x[0-9a-f]+|-?\d+)$', t)
        if m and k + 1 < len(addrs):
            tg = addrs[k + 1] + int(m.group(2), 0)
            t = '%s @%s' % (m.group(1), idx.get(tg, 'out'))
        out.append(t)
    return out


def triage(res):
    d = res.diff
    o = clean(d.orig_inst)
    r = clean(d.recomp_inst)
    if o == r:
        return dict(cls='I', no=len(o), nr=len(r), nreg=0, nx=(0, 0), first='')
    oa, ra = [absreg(x) for x in o], [absreg(x) for x in r]
    nreg = sum(1 for x, y in zip(o, r) if x != y) if len(o) == len(r) else -1
    if oa == ra:
        return dict(cls='R', no=len(o), nr=len(r), nreg=nreg, nx=(0, 0), first='')
    os_, rs = [absslot(x) for x in oa], [absslot(x) for x in ra]
    if os_ == rs:
        k = next(i for i in range(len(o)) if oa[i] != ra[i])
        return dict(cls='S', no=len(o), nr=len(r), nreg=nreg, nx=(0, 0), first='%s | %s' % (o[k], r[k]))
    pp = re.compile(r'^(push|pop) R32$')
    op_, rp = [x for x in os_ if not pp.match(x)], [x for x in rs if not pp.match(x)]
    jt0 = re.compile(r' @(\d+|out)$')
    if [jt0.sub(' @', x) for x in op_] == [jt0.sub(' @', x) for x in rp]:
        return dict(cls='P', no=len(o), nr=len(r), nreg=nreg, nx=(len(os_) - len(op_), len(rs) - len(rp)), first='')
    jt = re.compile(r' @(\d+|out)$')
    os_, rs = [jt.sub(' @', x) for x in os_], [jt.sub(' @', x) for x in rs]
    sm = difflib.SequenceMatcher(None, os_, rs, autojunk=False)
    xo = xr = 0
    first = ''
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            continue
        xo += i2 - i1
        xr += j2 - j1
        if not first:
            first = '@%d -[%s] +[%s]' % (i1, '; '.join(o[i1:min(i2, i1 + 3)]), '; '.join(r[j1:min(j2, j1 + 3)]))
    cls = 'O' if Counter(os_) == Counter(rs) else 'X'
    if cls == 'X':
        # register-induced: every instruction without a partner is a register shuffle
        un = []
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag != 'equal':
                un += os_[i1:i2] + rs[j1:j2]
        if all(BENIGN.match(x) for x in un):
            cls = 'N'
    return dict(cls=cls, no=len(o), nr=len(r), nreg=nreg, nx=(xo, xr), first=first)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--list')
    ap.add_argument('--out')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    addrs = [int(x, 16) for x in a.addrs]
    if a.list:
        for line in open(a.list):
            m = re.search(r'0x[0-9a-fA-F]+', line)
            if m:
                addrs.append(int(m.group(0), 16))
    import fscore
    import c2replay as C
    sc = C.Score()
    from permuter import coff
    objs = {}
    out = open(a.out, 'w') if a.out else None
    hdr = 'addr\tunit\tscore\tcls\tn_orig\tn_ours\tnreg\tnx\tfirst'
    print(hdr)
    if out:
        out.write(hdr + '\n')
    tally = Counter()
    for ad in addrs:
        unit = fscore.find_unit(ad, os.path.join(ROOT, 'src'))
        if not unit:
            line = '0x%x\t?\t\tNOUNIT' % ad
        else:
            unit = os.path.basename(unit[0])
            bo = sc.sc.base_obj(unit)
            if unit not in objs:
                objs[unit] = coff.Obj(bo) if os.path.exists(bo) else None
            r = sc.sc.score(ad, unit, bo, objs[unit]) if objs[unit] is not None else None
            if r is None or r.get('result') is None:
                line = '0x%x\t%s\t\tNOSCORE' % (ad, unit)
            else:
                t = triage(r['result'])
                tally[t['cls']] += 1
                line = '0x%x\t%s\t%.2f\t%s\t%d\t%d\t%d\t%d/%d\t%s' % (ad, unit, 100 * r['ratio'], t['cls'], t['no'], t['nr'],
                                                                     t['nreg'], t['nx'][0], t['nx'][1], t['first'][:160])
        print(line)
        if out:
            out.write(line + '\n')
    print('# ' + ' '.join('%s=%d' % kv for kv in sorted(tally.items())))
    return 0


if __name__ == '__main__':
    sys.exit(main())
