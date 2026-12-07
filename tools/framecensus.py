#!/usr/bin/env python
"""framecensus.py (asmf1, 2026-12-06): functions whose FRAME KIND (ebp frame vs FPO / esp frame) differs from the
original's, grouped by file and by likely cause.

  python tools/framecensus.py               # table of every paired function whose frame kind differs
  python tools/framecensus.py --tsv FILE    # also write the rows as TSV
  python tools/framecensus.py --all-ebp     # list every original ebp-frame function (both sides), with cause

Reads the last build (tools/cmp.sh: build/reccmp.json + build/LEGORacers2.exe) and the original exe; no compile.
Frame kind: `push ebp; mov ebp, esp` within the first 6 instructions = EBP, else FPO.
Why it matters (notes/vc6_x87.md / vc6_layout.md "asm frame flag", REGISTRY ASM-FRAME-FLAG): c2 keeps ebp as the frame
pointer whenever the function's flag bit 0 is set - set by the IL reader for ANY inline-asm record (also inside an
expanded inline, the inliner ORs the callee's bit into the caller) and never cleared when the asm is later deleted as
dead code. So an EBP original with no asm instruction left = asm in code the optimiser removed.
CAUSE (original side, from the body):
  FTOI      a `fistp` right after an `fld` with no `call __ftol` = inlined FloatToInt asm (maths.h)
  ASMMEM    `rep stos` / `rep movs` with the asmmem.h register shape (`shr ecx,2` + `rep`) = COPY/FILL macro
  INT3      an `int3` inside the body
  NOASM     none of the above: other hand asm (rdtsc, cpuid, x87 loops - check the source) OR asm in a deleted
            branch / empty asm macro (the asmf1 find; c2 bit 0 survives dead-code removal)
  SEH       fs:[0] frame (exception handling) - not an asm cause
  ALIGN8    `and esp, -8` after `mov ebp, esp`: c2's aligned-double frame (locals via esp), not an asm cause
  ALLOCA    `call __chkstk`/alloca-style esp arithmetic after the prologue
"""
import argparse
import glob
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import firstdiff as fd  # noqa: E402
import constreg as cr  # noqa: E402

ROOT = os.path.dirname(HERE)


def is_ebp(lst):
    for i in range(min(6, len(lst) - 1)):
        if lst[i].mn == 'push' and lst[i].ops == 'ebp' and lst[i + 1].mn == 'mov' and \
                lst[i + 1].ops.replace(' ', '') == 'ebp,esp':
            return True
    return False


def cause(lst):
    c = []
    mns = [x.mn for x in lst]
    ops = [x.ops for x in lst]
    if any('fs:' in o for o in ops):
        c.append('SEH')
    if any(x.mn == 'and' and x.ops.replace(' ', '').startswith('esp,0xfffffff') for x in lst[:6]):
        c.append('ALIGN8')
    for i, x in enumerate(lst):
        if x.mn == 'fistp':
            # the asm helper: fld <x>; fistp [ebp-N] (no __ftol call nearby)
            c.append('FTOI')
            break
    for i, x in enumerate(lst):
        if x.mn.startswith('rep') or x.ops.startswith('stos') or x.ops.startswith('movs'):
            c.append('ASMMEM')
            break
    if 'int3' in mns or any(x.mn == 'int' and x.ops == '3' for x in lst):
        c.append('INT3')
    if any(x.mn == 'call' and ('chkstk' in x.ops or 'alloca' in x.ops) for x in lst):
        c.append('ALLOCA')
    return c or ['NOASM']


def unit_map():
    m = {}
    pat = re.compile(r'//\s*(?:FUNCTION|STUB|LIBRARY):\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)')
    for p in glob.glob(os.path.join(ROOT, 'src', '*.cpp')) + glob.glob(os.path.join(ROOT, 'src', '*.h')):
        try:
            for line in open(p, encoding='latin-1'):
                mm = pat.search(line)
                if mm:
                    m.setdefault(int(mm.group(1), 16), os.path.basename(p))
        except OSError:
            pass
    return m


def size_table():
    import csv
    t = {}
    for p in (os.path.join(fd.SHARED, 'ghidra_out2', 'functions.csv'), os.path.join(HERE, 'orig_sizes.csv')):
        try:
            for r in csv.reader(open(p)):
                try:
                    t[int(r[0], 16)] = int(r[1])
                except (ValueError, IndexError):
                    pass
        except OSError:
            pass
    return t


def our_starts():
    import bisect
    syms = set()
    for ln in open(os.path.join(fd.BUILD, 'LEGORacers2.map'), errors='replace'):
        m = re.match(r'\s*0001:[0-9a-f]{8}\s+\S+\s+([0-9a-f]{8})\s', ln)
        if m:
            syms.add(int(m.group(1), 16))
    syms = sorted(syms)

    def end(start):
        k = bisect.bisect_right(syms, start)
        return syms[k] if k < len(syms) else start + 0x4000
    return end


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tsv')
    ap.add_argument('--all-ebp', action='store_true')
    a = ap.parse_args()
    rj = json.load(open(os.path.join(fd.BUILD, 'reccmp.json')))['data']
    ours_exe = os.path.join(fd.BUILD, 'LEGORacers2.exe')
    po, do = fd.load_pe(fd.ORIG_EXE)
    pr, dr = fd.load_pe(ours_exe)
    units = unit_map()
    sizes = size_table()
    our_end = our_starts()
    rows = []
    for e in rj:
        if not e.get('recomp'):
            continue
        addr = int(e['address'], 16)
        size = sizes.get(addr)
        if not size:
            continue
        rec = int(e['recomp'], 16)
        try:
            eo = is_ebp(cr.listing(po, do, addr, min(addr + size, addr + 24)))
            er = is_ebp(cr.listing(pr, dr, rec, min(our_end(rec), rec + 24)))
        except Exception:
            continue
        if eo == er and not (a.all_ebp and eo):
            continue
        try:
            lo = cr.listing(po, do, addr, addr + size)
            lr = cr.listing(pr, dr, rec, our_end(rec))
        except Exception:
            continue
        rows.append(('EBP' if eo else 'FPO', 'EBP' if er else 'FPO', addr, 100 * e.get('matching', 0),
                     units.get(addr, '?'), '+'.join(cause(lo)) if eo else '-', '+'.join(cause(lr)) if er else '-',
                     size, e.get('name', '')))
    rows.sort(key=lambda r: (r[4], r[2]))
    print('%-4s %-4s %-9s %6s %5s  %-22s %-12s %-12s %s' % ('ORIG', 'OURS', 'ADDR', 'SCORE', 'SIZE', 'FILE',
                                                          'CAUSE-orig', 'CAUSE-ours', 'NAME'))
    for r in rows:
        print('%-4s %-4s 0x%-7x %6.2f %5d  %-22s %-12s %-12s %s' % (r[0], r[1], r[2], r[3], r[7], r[4][:22], r[5],
                                                                   r[6], r[8][:40]))
    diff = [r for r in rows if r[0] != r[1]]
    by = {}
    for r in diff:
        k = '%s->%s %s' % (r[0], r[1], r[5] if r[0] == 'EBP' else 'ours:' + r[6])
        by[k] = by.get(k, 0) + 1
    print('# %d kind differences: %s' % (len(diff), ', '.join('%s %d' % kv for kv in sorted(by.items()))))
    if a.tsv:
        with open(a.tsv, 'w') as f:
            f.write('orig\tours\taddr\tscore\tsize\tfile\tcause_orig\tcause_ours\tname\n')
            for r in rows:
                f.write('%s\t%s\t0x%x\t%.2f\t%d\t%s\t%s\t%s\t%s\n' % (r[0], r[1], r[2], r[3], r[7], r[4], r[5], r[6],
                                                                    r[8]))


if __name__ == '__main__':
    main()
