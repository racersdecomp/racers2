"""membership.py UNIT.cpp 0xADDR [--variant SPEC NAME]: the ORIGINAL's slot membership in terms of OUR objects.

Compiles the unit (listing /FAs, under the slot logger), takes the function's instructions that touch the frame
from the listing (named locals `_x$N[esp+k]`, temporaries `-12+[esp+k]`), pairs them in order with the original's
frame-touching instructions (works when the two functions differ only in frame offsets, e.g. 0x4d8950), and prints
per original slot the objects of ours that land there, next to our own groups.
"""
import collections
import os
import re
import shutil
import sys

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-slotwhy')
os.makedirs(HERE, exist_ok=True)
sys.path.insert(0, TOOLDIR)
import slotlib as sl  # noqa: E402

so = sl.so


def listing_ops(asm, mangled):
    m = re.search(r'^%s\s+PROC.*?^%s\s+ENDP' % (re.escape(mangled), re.escape(mangled)), asm, re.S | re.M)
    body = m.group(0).split('\n')
    out = []
    for l in body:
        if not l.startswith('\t') or l.startswith('\t;'):
            continue
        t = l.strip().split(';')[0]
        ops = re.findall(r'(_\w+\$\d*|-\d+\+|)\[(esp|ebp)([+-]\d+)?\]', t)
        names = []
        for nm, base, d in ops:
            names.append(nm.rstrip('+') if nm else 'raw%s' % d)
        if names:
            out.append((t, names))
    return out


def main():
    unit, addr = sys.argv[1], int(sys.argv[2], 16)
    var = None
    if '--variant' in sys.argv:
        i = sys.argv.index('--variant')
        var = (sys.argv[i + 1], sys.argv[i + 2])
    tmp = so.compile_unit(unit, var)
    fns = so.parse(tmp)
    f = sl.find_fn(fns, unit, addr)[0]
    asm = open(os.path.join(tmp, 'u.asm'), encoding='latin-1').read()
    shutil.rmtree(tmp, ignore_errors=True)
    ok, why, m = so.check(f)
    ours = listing_ops(asm, f['name'])
    oi, oebp, ofr = sl.insn_offsets(addr)
    orig = [(t, o) for a, t, o in oi if o]
    print('# %s: our frame-touching instructions %d, original %d (frame orig 0x%x)' % (f['name'], len(ours), len(orig),
                                                                                     ofr))
    if len(ours) != len(orig):
        print('# WARNING: counts differ, pairing in order anyway (check the mnemonics column)')
    slots = collections.defaultdict(collections.Counter)
    bad = 0
    for (lt, ln), (ot, oo) in zip(ours, orig):
        if lt.split()[0] != ot.split()[0]:
            bad += 1
        for nm, (e, s) in zip(ln, oo):
            if e < 0 or '--params' in sys.argv:
                slots[e][nm] += 1
    print('# mnemonic mismatches in pairing: %d' % bad)
    by = so.name_of(f)
    print('# ours (frame-time groups):')
    print(so.frame_text(f, m))
    print('# ORIGINAL slots -> our objects (listing names; final-code operand counts):')
    for e in sorted(slots):
        print('  %+5d  %s' % (e, ', '.join('%s x%d' % kv for kv in slots[e].most_common())))


if __name__ == '__main__':
    main()
