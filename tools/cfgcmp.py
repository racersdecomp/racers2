#!/usr/bin/env python
"""cfgcmp.py - control-flow shape of a function, original vs ours (blk1, 2026-12-01).

  python tools/cfgcmp.py 0xADDR [...]          # one line per function
  python tools/cfgcmp.py --list FILE           # addresses from a file (first 0x... per line)
  python tools/cfgcmp.py 0xADDR -v             # also both block maps

Reads the last build (tools/cmp.sh) like shapeclass.py. Splits both listings into basic blocks and compares
the CONTROL FLOW only (registers, slots, scheduling inside a block ignored):
  blk   basic blocks o/r          ret   ret instructions o/r (duplicated epilogues, tail duplication L15-L19)
  jmp   unconditional jumps o/r   back  backward jumps o/r (loop rotation / loop-test placement)
  jcc   conditional-jump multiset differs (POL = same count, other conditions: arm order / condition sense)
  inv   block-order inversions after matching blocks by content (arm / case order, region push)
Verdict letters (first that applies): L loop form, R return/epilogue count, D jump count (tail dup / cross-jump /
threading), P polarity, O order only, B blocks differ in content only, '-' control flow identical (the
shapeclass 'block-layout' bytes are then moved runs inside unchanged control flow: scheduling, x87).
"""
import argparse
import os
import re
import sys
import lr2paths
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import shapeclass as S  # noqa: E402


def blocks(side):
    lead = sorted(set(side.leaders) | {0})
    out = []
    for i, s in enumerate(lead):
        e = lead[i + 1] if i + 1 < len(lead) else side.n
        if s >= side.n or s >= e:
            continue
        body = [S.mnem(side.raw[k]) for k in range(s, e)]
        out.append((s, e, tuple(sorted(body)), body[-1]))
    return out


def shape(side):
    c = Counter()
    jcc = Counter()
    for k, t in enumerate(side.raw):
        m = S.mnem(t)
        if m == 'ret':
            c['ret'] += 1
        elif m == 'jmp':
            c['jmp'] += 1
        elif m[:1] == 'j' or m.startswith('loop'):
            jcc[m] += 1
        if k in side.target and side.target[k] <= k:
            c['back'] += 1
    return c, jcc


def inversions(bo, br):
    """inversions over blocks whose content key is unique on both sides (repeated keys are ambiguous)"""
    co = Counter(b[2] for b in bo)
    cr = Counter(b[2] for b in br)
    pos = {b[2]: i for i, b in enumerate(br) if cr[b[2]] == 1}
    seq = [pos[b[2]] for b in bo if co[b[2]] == 1 and b[2] in pos]
    inv = sum(1 for i in range(len(seq)) for j in range(i + 1, len(seq)) if seq[i] > seq[j])
    return inv, len(seq)


def analyse(o, r):
    bo, br = blocks(o), blocks(r)
    co, jo = shape(o)
    cr, jr = shape(r)
    inv, matched = inversions(bo, br)
    v = []
    if co['back'] != cr['back']:
        v.append('L')
    if co['ret'] != cr['ret']:
        v.append('R')
    if co['jmp'] != cr['jmp']:
        v.append('D')
    if sum(jo.values()) == sum(jr.values()) and jo != jr:
        v.append('P')
    elif jo != jr:
        v.append('C')
    to = [b[3] if b[3][:1] == 'j' or b[3] == 'ret' else '.' for b in bo]
    tr = [b[3] if b[3][:1] == 'j' or b[3] == 'ret' else '.' for b in br]
    if inv or (not v and to != tr):
        v.append('O')
    if not v and len(bo) != len(br):
        v.append('B')
    return {'blk': (len(bo), len(br)), 'ret': (co['ret'], cr['ret']), 'jmp': (co['jmp'], cr['jmp']),
            'back': (co['back'], cr['back']), 'jcc': (dict(jo - jr), dict(jr - jo)), 'inv': inv,
            'matched': matched, 'verdict': ''.join(v) or '-'}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--list')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    addrs = [int(x, 16) for x in a.addrs]
    if a.list:
        for line in open(a.list):
            m = re.search(r'0x[0-9a-fA-F]+', line)
            if m:
                addrs.append(int(m.group(0), 16))
    import c2replay as C
    sc = C.Score()
    from permuter import coff
    objs, units = {}, {}
    srcdir = os.path.join(S.ROOT, 'src')
    import fscore
    for n in lr2paths.src_names(srcdir=srcdir):
        if n.endswith(('.cpp', '.c')):
            for m in fscore.ANN.findall(open(lr2paths.srcfile(n, srcdir), errors='replace').read()):
                units.setdefault(int(m, 16), n)
    for ad in addrs:
        unit = units.get(ad)
        if not unit:
            print('0x%x NOUNIT' % ad)
            continue
        bo = sc.sc.base_obj(unit)
        if unit not in objs:
            objs[unit] = coff.Obj(bo) if os.path.exists(bo) else None
        r = sc.sc.score(ad, unit, bo, objs[unit]) if objs[unit] is not None else None
        if r is None or r.get('result') is None:
            print('0x%x %s NOSCORE' % (ad, unit))
            continue
        d = r['result'].diff
        o, n = S.Side(d.orig_inst), S.Side(d.recomp_inst)
        x = analyse(o, n)
        print('0x%x %-22s %6.2f %-4s blk=%d/%d ret=%d/%d jmp=%d/%d back=%d/%d inv=%d jcc-o=%s jcc-r=%s' % (
            ad, unit, 100 * r['ratio'], x['verdict'], x['blk'][0], x['blk'][1], x['ret'][0], x['ret'][1],
            x['jmp'][0], x['jmp'][1], x['back'][0], x['back'][1], x['inv'], x['jcc'][0], x['jcc'][1]), flush=True)
        if a.v:
            for side, nm in ((o, 'orig'), (n, 'ours')):
                print('  %s:' % nm)
                for s, e, _, last in blocks(side):
                    tgt = side.target.get(e - 1)
                    print('    [%3d-%3d) %-6s %s%s' % (s, e, last, side.raw[s][:40],
                                                      (' -> %d' % tgt) if tgt is not None else ''))
    return 0


if __name__ == '__main__':
    sys.exit(main())
