#!/usr/bin/env python
"""framescan.py - list the non-exact functions whose stack FRAME differs from the original's (fx9).

  python tools/framescan.py                 # table: frame size differs, or the original has unreferenced dwords we lack
  python tools/framescan.py --fn 0x4dc9b0   # one function: both frames dword by dword
  python tools/framescan.py --all           # also rows whose frames look alike (same size, same holes)

Reads the last build (tools/cmp.sh) and the original exe; no compile. For each function below 100% it takes the
prologue frame size of both sides (keptdead.frame) and the referenced stack slots of both final listings
(slotorder.orig_slots), and reports:
  FRAME   original / ours frame bytes
  HOLES   dwords of the local area that no instruction references and that are not inside an object reached through
          `lea` (an object whose address is taken covers everything up to the next referenced offset), original / ours
  KIND    what the difference looks like, as a lead for the rule to try (notes/state_of_the_art.md):
    AGG       the original has more unreferenced dwords than ours, next to referenced ones: locals that are ONE
              aggregate in the original (AGG-FRAME: `T* p[4]`, `float size[2]`); 0x4dc9b0 had the SAME frame size
              (hole + block-scoped out-parameter local), so the size alone does not show it
    BIGGER    the original frame is larger and the extra dwords are referenced: one more spilled value (register
              row: read `slotorder.py --orig`), a by-value class return (fr1) or a temporary we do not have
    SMALLER   our frame is larger: we spill / keep an object the original does not have, or the original shares
              slots (block scope of an address-taken local, dead parameter slot: slotorder `--add/--drop`)
    PARAM     same local area, but the two sides reference different PARAMETER slots (sharing with a dead parameter)
    PERM      same frame size and the same set of slots (reference count, width), at other offsets: packing order only
              (list order ties, size classes, sharing). These are the pure frame rows: run slotorder --orig on them
    ORDER     same frame size and parameter slots, but the per-slot reference counts differ: slots swapped (the frame
              list is sorted by SIZE first: same-type objects that sit together below a smaller-count object are one
              ARRAY in the original, 0x4f0730 `Vector axis[3]`), or a value spilled on one side only. Rows above
              ~93% are usually pure slot rows; lower ones are register rows with a frame symptom
    idx       a side indexes the stack with a register (local array): holes there are not reliable
Limits: final-code references only (frame-time counts need slotorder on the unit); functions that set up the frame
with something other than `sub esp, N` / `push ecx` report frame 0 and are skipped unless --all.
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import firstdiff as fd  # noqa: E402
import constreg as cr  # noqa: E402
import keptdead as kd  # noqa: E402
import slotorder as so  # noqa: E402


def holes(slots, frame, ebp=False):
    """-> (hole offsets relative to the top of the locals, covered set). orig_slots offsets are entry-relative: in an
    ebp frame the saved ebp sits at -4, so the local area is [-frame - 4, -4) there."""
    top = -4 if ebp else 0
    slots = dict((o - top, v) for o, v in slots.items() if o < top)
    offs = sorted(o for o in slots if -frame <= o < 0)
    cov = set()
    for i, o in enumerate(offs):
        w = slots[o][1]
        if w == 0:      # lea: the object runs to the next referenced offset (or the top)
            nxt = offs[i + 1] if i + 1 < len(offs) else 0
            w = nxt - o
        for b in range(o, min(o + max(w, 1), 0)):
            cov.add(b)
    hs = [d for d in range(-frame, 0, 4) if not any((d + k) in cov for k in range(4))]
    return hs, cov


def has_index(pe, data, lo, hi):
    try:
        for ins in cr.listing(pe, data, lo, hi):
            if 'esp +' in ins.ops and '*' in ins.ops:
                return True
    except Exception:
        pass
    return False


def sig(slots, ebp):
    """Local slots as (offset, references, widest access): equal on both sides when only registers differ."""
    top = -4 if ebp else 0
    return sorted((o, v[0], v[1]) for o, v in slots.items() if o < top)


def params(slots, ebp):
    lo = 4 if ebp else 0
    return sorted((o, slots[o][0]) for o in slots if o >= lo)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--fn')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--top', type=int, default=0)
    a = ap.parse_args()
    rj = json.load(open(os.path.join(fd.BUILD, 'reccmp.json')))['data']
    ours_exe = os.path.join(fd.BUILD, 'LEGORacers2.exe')
    po, do = fd.load_pe(fd.ORIG_EXE)
    pr, dr = fd.load_pe(ours_exe)
    try:
        claimed = cr.claimed()
    except Exception:
        claimed = set()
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
            fo = kd.frame(cr.listing(po, do, addr, addr + size))
            fr = kd.frame(cr.listing(pr, dr, rec, fd.our_end(rec)))
            so_, ebp_o, f2o = so.orig_slots(addr)
            sr_, ebp_r, f2r = so.orig_slots(rec, ours_exe)
        except Exception as ex:  # noqa
            if want is not None:
                print('failed:', ex)
            continue
        fo = fo or f2o
        fr = fr or f2r
        ho, _ = holes(so_, fo, ebp_o)
        hr, _ = holes(sr_, fr, ebp_r)
        idx = has_index(po, do, addr, addr + size) or has_index(pr, dr, rec, fd.our_end(rec))
        if want is not None:
            print('%s %s score %.2f: frame original 0x%x, ours 0x%x%s' % (e['address'], e['name'], 100 * e['matching'], fo, fr,
                                                                 '  (stack indexed by a register: holes unreliable)' if idx else ''))
            for t, sl, f, h, eb in (('orig', so_, fo, ho, ebp_o), ('ours', sr_, fr, hr, ebp_r)):
                top = -4 if eb else 0
                sl = dict((o - top if o < top else o, v) for o, v in sl.items())
                print('  %s locals (offsets from the top of the locals%s):' % (t, ', ebp frame' if eb else ''))
                for d in range(-f, 0, 4):
                    here = ['%+d:%dx%s' % (o, sl[o][0], 'lea' if sl[o][1] == 0 else '%dB' % sl[o][1]) for o in sorted(sl) if d <= o < d + 4]
                    print('    %5d  %s' % (d, 'HOLE' if d in h else ('  '.join(here) or 'in')))
                print('  %s params: %s' % (t, ' '.join('%+d:%dx' % p for p in params(sl, ebp_o)) or '-'))
            return
        po_, pr_ = params(so_, ebp_o), params(sr_, ebp_r)
        kind = ''
        if len(ho) > len(hr):
            kind = 'AGG'
        elif fo > fr:
            kind = 'BIGGER'
        elif fo < fr:
            kind = 'SMALLER'
        elif [p[0] for p in po_] != [p[0] for p in pr_]:
            kind = 'PARAM'
        elif sig(so_, ebp_o) != sig(sr_, ebp_r):
            # PERM: the same slots (reference count, width) at other offsets = packing order only
            same = sorted(x[1:] for x in sig(so_, ebp_o)) == sorted(x[1:] for x in sig(sr_, ebp_r))
            kind = 'PERM' if same else 'ORDER'
        if not kind and not a.all:
            continue
        if (fo == 0 or fr == 0) and fo != fr and not a.all:
            pass
        rows.append((kind or '-', -e['matching'], addr, e['name'], fo, fr, ho, hr, idx, addr in claimed))
    order = {'AGG': 0, 'SMALLER': 1, 'BIGGER': 2, 'PARAM': 3, 'PERM': 4, 'ORDER': 5, '-': 6}
    rows.sort(key=lambda r: (order[r[0]], r[1]))
    if a.top:
        rows = rows[:a.top]
    print('%-8s %-9s %6s  %-11s %-7s %-4s %s' % ('KIND', 'ADDR', 'SCORE', 'FRAME o/u', 'HOLES', 'FLAG', 'NAME / original hole offsets'))
    for kind, m, addr, name, fo, fr, ho, hr, idx, cl in rows:
        print('%-8s 0x%-7x %6.2f  %4d/%-6d %2d/%-4d %-4s %s  %s' % (
            kind, addr, -100 * m, fo, fr, len(ho), len(hr), ('idx ' if idx else '') + ('C' if cl else ''), name[:48],
            ' '.join(str(h) for h in ho[:6])))
    n = {}
    for r in rows:
        n[r[0]] = n.get(r[0], 0) + 1
    print('# %d rows: %s' % (len(rows), ', '.join('%s %d' % kv for kv in sorted(n.items()))))


if __name__ == '__main__':
    main()
