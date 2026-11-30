"""orphans.py - unreferenced constants of the original .rdata, per compilation unit (arc1, source archaeology).

  python tools/orphans.py                 # units that have orphans
  python tools/orphans.py --all           # every unit's scalar run
  python tools/orphans.py --unit tbweapon # one unit (substring of our file name or of the PS2 file name)

The original .rdata is laid out per compilation unit: a unit that includes the maths header starts with the triple
pi / 2.23741 / 3.6, then the unit's file-scope and class-static constants in declaration order, then its vtables.
The linker did not strip unreferenced data, so a constant no code reads is still there: a named constant of the
source whose every use folded (or that was never used). The PS2 link map names them (tools/ps2/tuinlines.py,
DEAD DATA of the same file, same order).
Scalars only: the run stops at the first pointer. Interior words of arrays show as ORPHAN too - read the row's
neighbours and the GLOBAL annotation before believing one.
"""
import argparse, bisect, csv, glob, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import lr2paths

SHARED = os.environ.get("LR2_SHARED") or lr2paths.SHARED
EXE = os.path.join(SHARED, "iso", "install", "LEGO Racers 2.exe")
ROOT = os.path.dirname(HERE)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--unit')
    arg = ap.parse_args()
    d = open(EXE, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    n = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    secs = {}
    for i in range(n):
        o = pe + 24 + opt + 40 * i
        vs, va, rs, ro = struct.unpack_from('<IIII', d, o + 8)
        secs[d[o:o + 8].rstrip(b'\0').decode()] = (base + va, vs, rs, ro)
    va, vs, rs, ro = secs['.rdata']
    end = va + min(vs, rs)
    # every aligned or unaligned dword of the image that points into .rdata, with where it is
    rev = {}
    for name, (sva, svs, srs, sro) in secs.items():
        blob = d[sro:sro + srs]
        for sh in range(4):
            k = (len(blob) - sh) // 4
            for j, (x,) in enumerate(struct.iter_unpack('<I', blob[sh:sh + 4 * k])):
                if va <= x < end:
                    rev.setdefault(x, []).append((name, sva + sh + 4 * j))
    dw = lambda a: struct.unpack_from('<I', d, ro + a - va)[0]
    fl = lambda a: struct.unpack_from('<f', d, ro + a - va)[0]
    fstarts = []
    for row in csv.reader(open(os.path.join(SHARED, 'ghidra_out2', 'functions.csv'))):
        try:
            fstarts.append(int(row[0], 16))
        except Exception:
            pass
    fstarts.sort()
    ps2 = {}
    p = os.path.join(SHARED, 'notes', 'ps2_names.md')
    if os.path.exists(p):
        for l in open(p, errors='replace'):
            m = re.match(r'\|\s*(0x[0-9a-f]+)\s*\|[^|]*\|([^|]*)\|([^|]*)\|', l)
            if m:
                ps2[int(m.group(1), 16)] = m.group(3).strip()
    ann = {}
    for f in glob.glob(os.path.join(ROOT, 'src', '*.cpp')) + glob.glob(os.path.join(ROOT, 'src', '*.h')):
        L = open(f, errors='replace').read().split('\n')
        for i, l in enumerate(L):
            m = re.search(r'//\s*GLOBAL:\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)', l)
            if m and va <= int(m.group(1), 16) < end:
                ann.setdefault(int(m.group(1), 16), (os.path.basename(f), L[i + 1].strip()[:60] if i + 1 < len(L) else ''))
    trip = [a for a in range(va, end - 12, 4) if dw(a) == 0x40490fdb and dw(a + 4) == 0x400f31cd and dw(a + 8) == 0x40666666]
    tot = 0
    for k, t in enumerate(trip):
        nxt = trip[k + 1] if k + 1 < len(trip) else end
        rows, files, pfiles, fns = [], {}, {}, set()
        a = t + 12
        while a < nxt:
            v = dw(a)
            if 0x401000 <= v < 0x704000:
                break
            refd = any((a + j) in rev for j in range(4))
            code = sorted(set(fstarts[max(bisect.bisect_right(fstarts, c) - 1, 0)] for s, c in rev.get(a, []) if s == '.text'))
            if a in ann:
                files[ann[a][0]] = files.get(ann[a][0], 0) + 1
            for f_ in code:
                fns.add(f_)
                if f_ in ps2:
                    pfiles[ps2[f_]] = pfiles.get(ps2[f_], 0) + 1
            rows.append((a, v, refd, code))
            a += 4
        unit = max(files, key=files.get) if files else '?'
        punit = max(pfiles, key=pfiles.get) if pfiles else '?'
        orph = [r for r in rows if not r[2] and r[1]]
        tot += len(orph)
        if arg.unit:
            if arg.unit.lower() not in (unit + ' ' + punit).lower():
                continue
        elif not orph and not arg.all:
            continue
        print('== unit %s / PS2 %s  rdata %#x  code %#x..%#x  scalars %d  orphans %d'
              % (unit, punit, t, min(fns) if fns else 0, max(fns) if fns else 0, len(rows), len(orph)))
        for a, v, r, code in rows:
            f = fl(a)
            val = ('%g' % f) if 1e-7 < abs(f) < 1e10 else 'int %d' % (v if v < 2 ** 31 else v - 2 ** 32)
            an = ann.get(a)
            print('  %#x %08x %-14s %-6s %-44s %s' % (a, v, val, '' if r else ('ORPHAN' if v else 'zero'),
                                                     (an[0] + ': ' + an[1]) if an else '-', ' '.join('%#x' % x for x in code[:5])))
    print('units %d, orphan scalars %d' % (len(trip), tot), file=sys.stderr)


main()
