"""slotmember.py UNIT.cpp 0xADDR [--variant SPEC NAME] [--params]: the ORIGINAL's slot membership in terms of OUR
objects (deep1-slot, was membership.py).  slotmember.py --selftest

Compiles the unit (listing /FAs, under the slot logger), takes the function's instructions that touch the frame
from the listing (named locals `_x$N[esp+k]`, temporaries `-12+[esp+k]`), pairs them in order with the original's
frame-touching instructions (works when the two functions differ only in frame offsets, e.g. 0x4d8950), and prints
per original slot the objects of ours that land there, next to our own groups.
UNIT.cpp: a name in src/ or a path to a copy with the unit's name. --params also lists the parameter slots.
Needs the original exe; work files in build/work-slotwhy/so (LR2_WORK overrides).
Self-test: 0x4d8950 on both sides of b7d6c1d2 (rebuilt from git): before the fix the original's slots each hold two
of our sibling-scope twins (y, stepX, stepY: LS23), after it each holds one object.
"""
import argparse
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


def unit_path(u):
    if os.path.exists(u):
        return u
    p = os.path.join(sl.WT, 'src', os.path.basename(u))
    if not os.path.exists(p):
        sys.exit('slotmember: no unit %s (neither a file nor src/%s)' % (u, os.path.basename(u)))
    return p


def membership(unit, addr, var=None, params=False, out=print):
    """-> (slots {orig offset: Counter(listing name: count)}, pairing mismatches, counts equal)"""
    unit = unit_path(unit)
    tmp = so.compile_unit(unit, var)
    try:
        fns = so.parse(tmp)
        c = sl.find_fn(fns, unit, addr)
        if not c:
            sys.exit('slotmember: 0x%x has no stack objects in our compile (or its name was not found)' % addr)
        f = c[0]
        asm = open(os.path.join(tmp, 'u.asm'), encoding='latin-1').read()
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    ok, why, m = so.check(f)
    ours = listing_ops(asm, f['name'])
    oi, oebp, ofr = sl.insn_offsets(addr)
    orig = [(t, o) for a, t, o in oi if o]
    out('# %s: our frame-touching instructions %d, original %d (frame orig 0x%x)' % (f['name'], len(ours), len(orig),
                                                                                   ofr))
    if len(ours) != len(orig):
        out('# WARNING: counts differ, pairing in order anyway (check the mnemonics column)')
    slots = collections.defaultdict(collections.Counter)
    bad = 0
    for (lt, ln), (ot, oo) in zip(ours, orig):
        if lt.split()[0] != ot.split()[0]:
            bad += 1
        for nm, (e, s) in zip(ln, oo):
            if e < 0 or params:
                slots[e][nm] += 1
    out('# mnemonic mismatches in pairing: %d' % bad)
    out('# ours (frame-time groups):')
    out(so.frame_text(f, m))
    out('# ORIGINAL slots -> our objects (listing names; final-code operand counts):')
    for e in sorted(slots):
        out('  %+5d  %s' % (e, ', '.join('%s x%d' % kv for kv in slots[e].most_common())))
    return slots, bad, len(ours) == len(orig)


def twins(slots, names):
    """the names (of `names`) for which ONE original slot holds two or more distinct objects of ours (y$1, y$2)"""
    out = set()
    for e, cnt in slots.items():
        for n in names:
            if len([k for k in cnt if k.split('$')[0] == '_' + n]) >= 2:
                out.add(n)
    return out


def selftest():
    import iltools_selftest as S
    why = S.need_orig_exe()
    if why:
        print('SELFTEST SKIP: ' + why)
        return 3
    rd = S.run_dir(HERE, 'slotmember')
    pre, post = S.pin(S.PIN_SLOT_PICK, 'displaytexture.cpp', rd, near='0x4d8950')
    want = {'y', 'stepX', 'stepY'}
    got = []
    for src in (pre, post):
        slots, bad, same = membership(src, 0x4d8950, out=lambda *x: None)
        got.append((twins(slots, want), bad, same))
    ok = got[0][0] == want and not got[1][0] and all(g[1] == 0 and g[2] for g in got)
    print('0x4d8950: twins sharing one original slot: pre %s | post %s (pairing mismatches %d/%d) : %s' % (
        sorted(got[0][0]), sorted(got[1][0]) or 'none', got[0][1], got[1][1], 'OK' if ok else 'FAIL'))
    if ok:
        S.done_dir(rd)
    print('SELFTEST', 'PASS' if ok else 'FAIL (kept %s)' % rd)
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?')
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'))
    ap.add_argument('--params', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not (a.unit and a.addr):
        ap.print_help()
        return 2
    membership(a.unit, int(a.addr, 16), tuple(a.variant) if a.variant else None, a.params)
    return 0


if __name__ == '__main__':
    sys.exit(main())
