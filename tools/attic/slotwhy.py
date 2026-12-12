"""slotwhy.py 0xADDR [unit.cpp] [--v]  (deep1-slot, 2026-11-23)   |   slotwhy.py --selftest

Classifies a function's stack-slot residue against the original:
  -   our slots and the original's agree (residue is elsewhere: scheduling, registers, operand order)
  a   same set of slotted objects, different ORDER (a count tie / walk order: see F18, --scan)
  b   different slot COUNT or PACKING (frame size differs with a different number of used dwords, or two of our
      objects map into one original slot of different membership) -> usually a register-pick / spill question
      (hand back) unless a sharing rule (F19 newest-group-first, F9 scope, F20 parameter slots) explains it
  b?  slot-only lines exist but no object moved as a whole: usually OPERAND ORDER (fld a; fmul b swapped)
  c   frame size differs with the same number of used dwords (size / alignment / unreferenced objects)
  d   the slot model fails on OUR frame (slotorder.py model != compiler)
and prints the first object whose offset differs, with its source declaration line.
Unit: taken from notes/diffsites.tsv (or the FUNCTION annotations in src/) when not given. Compiles the unit under
the c2 logger (work files in build/work-slotwhy/so, LR2_WORK overrides).
OUR side of the comparison (instruction pairing, our frame) comes from the FULL BUILD (reccmp.json + our exe), so the
unit must be the source the build was made from: a variant / pre-fix copy given as unit.cpp mixes two states (use
slotmember.py for a source-only comparison). Needs the original exe and a current build.
Self-test: 0x4d8950 (at 100: class -) and 0x4fe700 sea (held at 78.95: class b, model == compiler); a row whose score
in the current build differs from those is SKIPPED (exit 3), not failed.
"""
import argparse
import os
import re
import sys

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-slotwhy')
os.makedirs(HERE, exist_ok=True)
sys.path.insert(0, TOOLDIR)
import slotlib as sl  # noqa: E402
import slotcensus as census  # noqa: E402

so = sl.so


def unit_of(addr):
    p = os.path.join(sl.tp.SHARED, 'notes', 'diffsites.tsv')
    for l in (open(p) if os.path.exists(p) else []):
        f = l.split('\t')
        if f[0] == '0x%x' % addr:
            return f[1]
    # grep the sources
    for fn in os.listdir(os.path.join(sl.WT, 'src')):
        if fn.endswith('.cpp'):
            t = open(os.path.join(sl.WT, 'src', fn), encoding='latin-1').read()
            if re.search(r'FUNCTION:\s*LEGORACERS2\s+0x%x\b' % addr, t, re.I):
                return fn
    return None


def decl_line(unit, addr, name):
    nm = name[1:] if name.startswith('_') else name
    src = open(unit, encoding='latin-1').read().split('\n')
    start = next((i for i, l in enumerate(src) if re.search(r'FUNCTION:\s*LEGORACERS2\s+0x%x\b' % addr, l, re.I)), None)
    if start is None:
        return None
    end = next((i for i in range(start + 1, len(src)) if 'FUNCTION: LEGORACERS2' in src[i]), len(src))
    pat = re.compile(r'\b[\w:<>]+[\s\*&]+%s\b\s*(\[|=|;|,|\()' % re.escape(nm))
    for i in range(start, end):
        if pat.search(src[i]) and not src[i].strip().startswith('//'):
            return i + 1, src[i].strip()
    for i in range(start, end):
        if re.search(r'\b%s\b' % re.escape(nm), src[i]):
            return i + 1, src[i].strip() + '   (first mention)'
    return None


def classify(addr, unit=None, verbose=False, out=print):
    unit = unit or unit_of(addr)
    if not unit:
        sys.exit('slotwhy: no unit for 0x%x (give unit.cpp)' % addr)
    path = unit if os.path.exists(unit) else os.path.join(sl.WT, 'src', unit)
    if not os.path.exists(path):
        sys.exit('slotwhy: no unit %s' % path)
    fns = sl.compile(path)
    c = sl.find_fn(fns, path, addr)
    if not c:
        out('0x%x: no stack objects in our build (or name filter failed) -> class -' % addr)
        return dict(cls='-', score=None, ok=True)
    f = c[0]
    res, m = census.analyse(addr, f)
    out('0x%x %s  score %.2f  class %s  model==compiler %s  frame orig 0x%x ours 0x%x %s' % (
        addr, os.path.basename(path), res['score'], res['cls'], 'YES' if res['ok'] else 'NO (' + res['why'] + ')',
        res.get('oframe', 0), res.get('rframe', 0), 'ebp' if res.get('ebp') else 'fpo'))
    out('  aligned lines: same %d, slot-only %d, other %d' % (res.get('nsame', 0), res.get('nslot', 0),
                                                            res.get('nother', 0)))
    moved = sorted(res.get('moved', []), key=lambda x: x['off'])
    if moved:
        x = moved[0]
        d = decl_line(path, addr, x['name'])
        out('  first differing slot: %s (%d B, %d frame-time refs) ours %+d -> original %+d' % (
            x['name'], x['size'], x['refs'], x['off'], x['orig']))
        out('  declared: %s' % ('line %d: %s' % d if d else '(temporary / not found)'))
        for y in moved[1:]:
            out('    also: %s ours %+d -> orig %+d' % (y['name'], y['off'], y['orig']))
    if res['cls'] in ('a', 'b', 'c', 'b?') and res.get('objmap'):
        v, t = census.orig_count_replay(addr, f, m, res)
        out('  replay with the original\'s per-slot count deltas (membership kept): %s %s' % (v, t))
    hint = {'a': 'order: compare walk order of the tied objects (slotorder --scan NAME,NAME); a tie is decided by who '
                 'reaches the count first (F18) or by the density quicksort (F17)',
            'b': 'count/packing: find the value slotted in one build only (spill = register pick) or the member that '
                 'joined another group (F19 newest-first, F9 scope end, F20 parameter slots)',
            'b?': 'probably operand order (two operands of one instruction pair swapped) - not a slot residue',
            'c': 'frame size: unreferenced / extra objects or alignment', 'd': 'model gap: log the allocator',
            '-': 'no slot residue'}
    out('  hint: ' + hint.get(res['cls'], ''))
    if verbose:
        for x in res.get('objmap', []):
            out('   obj %-14s size %3d refs %3d ours %+5d -> orig %s' % (x['name'], x['size'], x['refs'], x['off'],
                                                                     x['orig']))
    return res


# addr, unit, score in the build the expectation was measured on, class, model == compiler  [M deep1-slot, 90ea1eee]
SELFTEST = [(0x4d8950, 'displaytexture.cpp', 100.0, '-'), (0x4fe700, 'sea.cpp', 78.95, 'b')]


def selftest():
    import iltools_selftest as S
    why = S.need_orig_exe() or S.need_build()
    if why:
        print('SELFTEST SKIP: ' + why)
        return 3
    ok, ran = True, 0
    for addr, unit, score, cls in SELFTEST:
        rj = sl.reccmp().get(addr)
        now = round(float(rj['matching']) * 100, 2) if rj else None
        if now != score:
            print('0x%x %s: score in this build %s, expectation was measured at %.2f: SKIP' % (addr, unit, now, score))
            continue
        r = classify(addr, unit, out=lambda *x: None)
        good = r['cls'] == cls and r.get('ok')
        ran += 1
        ok = ok and good
        print('0x%x %s (%.2f): class %s (want %s), model==compiler %s : %s' % (
            addr, unit, score, r['cls'], cls, 'YES' if r.get('ok') else 'NO', 'OK' if good else 'FAIL'))
    if not ran:
        print('SELFTEST SKIP: no row at its recorded score')
        return 3
    print('SELFTEST', 'PASS' if ok else 'FAIL')
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr', nargs='?')
    ap.add_argument('unit', nargs='?')
    ap.add_argument('--v', action='store_true', help='print every object and its mapped original offset')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not a.addr:
        ap.print_help()
        return 2
    classify(int(a.addr, 16), a.unit, a.v)
    return 0


if __name__ == '__main__':
    sys.exit(main())
