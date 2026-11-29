#!/usr/bin/env python
"""Scanner for what the ORIGINAL keeps and our build deletes (fx1): dead frame slots and dead counters.

Two source-level mechanisms were measured against c2 (notes/state_of_the_art.md, rules AGG-FRAME and DEAD-IV-KEEP):

FRAME   The original's frame is larger than ours by whole dwords that nothing reads or writes. c2 keeps the full
        size of a local AGGREGATE (array or struct) in the frame even when it enregisters most of its elements; an
        element that is spilled lives in its own slot INSIDE the aggregate. Separate scalar locals never leave dead
        slots. Fix: declare the related locals as one array / struct (0x4c3f40: four corner pointers `p[4]`,
        84.57 -> 100). The dead slots sit next to the spilled element at the element's index.

COUNTER The original increments a callee-saved register that nothing reads. c2 deletes a never-read counter's
        increment only in the LAST loop that modifies it; every earlier loop keeps its increment (the loop pass
        asks "is it live out of this loop", once, and never revisits). So a kept dead `inc R` means the source
        bumped the same variable again in a later loop (0x4dc000: both restore passes count).

  python tools/keptdead.py                  # ranked table of hits (top 40)
  python tools/keptdead.py --top 0 --all    # everything, including claimed rows
  python tools/keptdead.py --fn 0x4c3f40    # one function, details

Needs a current build (tools/cmp.sh). FRAME = original frame bytes minus ours (>= --min-frame); CTR = dead counter
registers in the original / in ours. The counter test is linear (no control flow): treat it as a lead.
"""
import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import firstdiff as fd  # noqa: E402
import constreg as cr  # noqa: E402

CSR = ('ebx', 'esi', 'edi', 'ebp')
IMM = re.compile(r'-?(0x[0-9a-f]+|\d+)$')


def frame(lst):
    """Local frame bytes from the prologue: `sub esp, N`, or leading `push ecx` used as a 4-byte frame."""
    n = 0
    for i, ins in enumerate(lst[:8]):
        if ins.mn == 'sub' and ins.ops.startswith('esp,'):
            v = ins.ops.split(',')[1].strip()
            if IMM.match(v):
                return n + int(v, 0)
        if ins.mn == 'push' and ins.ops == 'ecx' and i == n // 4:
            n += 4
            continue
        if ins.mn != 'push':
            break
    return n


def dead_counters(lst):
    """Registers that, between two plain writes, are only incremented / stepped and never read. Linear scan."""
    out = []
    for reg in CSR:
        seg_start, steps, alive = None, [], False
        for ins in lst:
            o = cr.ops_split(ins.ops)
            regs = cr.regs_in(ins.ops)
            if reg not in regs:
                continue
            dst_only = False
            if o and o[0] == reg and len(o) == 2:
                if ins.mn == 'xor' and o[1] == reg:
                    dst_only = True
                elif ins.mn in ('mov', 'lea', 'movzx', 'movsx') and reg not in cr.regs_in(o[1]):
                    dst_only = True
            if ins.mn == 'pop' and ins.ops == reg:
                dst_only = True
            if dst_only:
                if seg_start is not None and steps and not alive:
                    out.append((reg, seg_start, [s.va for s in steps]))
                seg_start, steps, alive = ins, [], False
                if ins.mn == 'pop':
                    seg_start = None
                continue
            if seg_start is None:
                continue
            step = o and o[0] == reg and (ins.mn in ('inc', 'dec') and len(o) == 1
                                         or ins.mn in ('add', 'sub') and len(o) == 2 and IMM.match(o[1]))
            if step:
                steps.append(ins)
            else:
                alive = True
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--all', action='store_true', help='include claimed rows')
    ap.add_argument('--fn')
    ap.add_argument('--min-frame', type=int, default=8)
    a = ap.parse_args()

    rj = json.load(open(os.path.join(fd.BUILD, 'reccmp.json')))['data']
    po, do = fd.load_pe(fd.ORIG_EXE)
    pr, dr = fd.load_pe(os.path.join(fd.BUILD, 'LEGORacers2.exe'))
    cl = cr.claimed()
    want = int(a.fn, 16) if a.fn else None
    rows = []
    for e in rj:
        if not e.get('recomp') or e.get('matching', 1) >= 1:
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
        fo, fr = frame(lo), frame(lr)
        co, cu = dead_counters(lo), dead_counters(lr)
        if want is not None:
            print('%s %s score %.2f size %d' % (e['address'], e['name'], 100 * e['matching'], size))
            print('  frame: original %d, ours %d' % (fo, fr))
            for t, c in (('orig', co), ('ours', cu)):
                for reg, st, steps in c:
                    print('  %s dead counter %s set at 0x%x, stepped at %s' % (t, reg, st.va, ' '.join('0x%x' % s for s in steps)))
            return
        dframe = fo - fr
        hit_f = dframe >= a.min_frame and dframe % 4 == 0
        hit_c = len(co) > len(cu)
        if not (hit_f or hit_c):
            continue
        if addr in cl and not a.all:
            continue
        rows.append(((1 - e['matching']) * size, addr, e['name'], 100 * e['matching'], size, fo, fr,
                     len(co), len(cu), addr in cl))
    rows.sort(reverse=True)
    print('%-9s %6s %5s %6s %-11s %-7s %s' % ('addr', 'score', 'size', 'dbytes', 'FRAME o/u', 'CTR o/u', 'name'))
    for d, addr, name, sc, size, fo, fr, nco, ncu, c in rows[:a.top or None]:
        print('0x%06x %6.2f %5d %6.0f %-11s %-7s %s%s' % (
            addr, sc, size, d, ('%d/%d' % (fo, fr)) if fo - fr >= a.min_frame else '-',
            ('%d/%d' % (nco, ncu)) if nco > ncu else '-', name, '  CLAIMED' if c else ''))
    print('%d hits (%d FRAME, %d CTR)' % (len(rows), sum(1 for r in rows if r[5] - r[6] >= a.min_frame),
                                           sum(1 for r in rows if r[7] > r[8])))


if __name__ == '__main__':
    main()
