"""slotwhy.py 0xADDR [unit.cpp] [--v]  (deep1-slot, 2026-11-23)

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
Unit: taken from notes/diffsites.tsv when not given. Compiles under the c2 logger (temp dirs in this scratch dir).
"""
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
    for l in open(p):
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


def main():
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    addr = int(a[0], 16)
    unit = a[1] if len(a) > 1 else unit_of(addr)
    if not unit:
        sys.exit('unit not found')
    path = unit if os.path.exists(unit) else os.path.join(sl.WT, 'src', unit)
    fns = sl.compile(path)
    c = sl.find_fn(fns, path, addr)
    if not c:
        print('0x%x: no stack objects in our build (or name filter failed) -> class -' % addr)
        return
    f = c[0]
    res, m = census.analyse(addr, f)
    print('0x%x %s  score %.2f  class %s  model==compiler %s  frame orig 0x%x ours 0x%x %s' % (
        addr, os.path.basename(path), res['score'], res['cls'], 'YES' if res['ok'] else 'NO (' + res['why'] + ')',
        res.get('oframe', 0), res.get('rframe', 0), 'ebp' if res.get('ebp') else 'fpo'))
    print('  aligned lines: same %d, slot-only %d, other %d' % (res.get('nsame', 0), res.get('nslot', 0),
                                                              res.get('nother', 0)))
    moved = sorted(res.get('moved', []), key=lambda x: x['off'])
    if moved:
        x = moved[0]
        d = decl_line(path, addr, x['name'])
        print('  first differing slot: %s (%d B, %d frame-time refs) ours %+d -> original %+d' % (
            x['name'], x['size'], x['refs'], x['off'], x['orig']))
        print('  declared: %s' % ('line %d: %s' % d if d else '(temporary / not found)'))
        for y in moved[1:]:
            print('    also: %s ours %+d -> orig %+d' % (y['name'], y['off'], y['orig']))
    if res['cls'] in ('a', 'b', 'c', 'b?') and res.get('objmap'):
        v, t = census.orig_count_replay(addr, f, m, res)
        print('  replay with the original\'s per-slot count deltas (membership kept): %s %s' % (v, t))
    hint = {'a': 'order: compare walk order of the tied objects (slotorder --scan NAME,NAME); a tie is decided by who '
                 'reaches the count first (F18) or by the density quicksort (F17)',
            'b': 'count/packing: find the value slotted in one build only (spill = register pick) or the member that '
                 'joined another group (F19 newest-first, F9 scope end, F20 parameter slots)',
            'b?': 'probably operand order (two operands of one instruction pair swapped) - not a slot residue',
            'c': 'frame size: unreferenced / extra objects or alignment', 'd': 'model gap: log the allocator',
            '-': 'no slot residue'}
    print('  hint: ' + hint.get(res['cls'], ''))
    if '--v' in sys.argv:
        for x in res.get('objmap', []):
            print('   obj %-14s size %3d refs %3d ours %+5d -> orig %s' % (x['name'], x['size'], x['refs'], x['off'],
                                                                       x['orig']))


if __name__ == '__main__':
    main()
