#!/usr/bin/env python
"""unitstatics: can each per-unit pi static (rule D18, `#define LR2_UNIT_PI`) be paired BY UNIT without its own name?
(tools11, item 3; see notes/tooling.md "Per-unit same-named statics")

Background. maths.h gives every including unit its own copy of `const float g_pi` (and a dynamic `g_twoPi`); a name-only
annotation of such a header static makes reccmp pick one of the same-named copies at random. Source therefore names the
copy per unit (`static const float c_pi` + `// GLOBAL: LEGORACERS2 0xADDR`, `#define LR2_UNIT_PI c_pi`) in 73 units.

How the by-unit pairing works without those names (already implemented: tools/staticpairs.py kind 'hdr', rule D8). After
Compare.run(), staticpairs walks every matched function pair, aligns the instructions and reads the operand pairs. A
unit's maths.h initialiser (`fld [pi]; fadd st,st; fstp [twopi]; ret`, a $CRT_CPP_Initializer that reccmp pairs by its
position in the link order) therefore yields (original pi, our pi copy) and (original 2 pi, our 2 pi copy) for THAT unit,
whatever the copies are called, provided our operand is an unmatched data entity whose name occurs at >= 2 of our
addresses (hdr_names) and the bytes agree. The pairing is per unit because the initialiser is per unit; no map-file
per-object contribution is needed (statics have no map entry; the PDB gives only the shared name).

This tool is the independent check of that mechanism, from bytes only (no reccmp scoring, no src edit):
  for every unit that defines LR2_UNIT_PI: annotated original pi address -> the original initialiser that loads it (pattern
  search in the original .text) -> reccmp's function pairing gives our initialiser -> its two operands are our pi / 2 pi
  copies. Verdict per unit:
    OK        our pi copy is what the annotation pairs today AND the 2 pi copy is paired to the original's 2 pi: the
              alignment of the unit's own initialiser reproduces the annotated pair, so the per-unit name carries no
              information (removable by this test)
    NO-INIT   no initialiser found in the original for that pi address (the unit loads pi differently)
    NOT-PAIRED the initialiser pair exists but our pi copy is not the annotated pair today (annotation and alignment
              disagree: do not remove)
    TWOPI-UNPAIRED the 2 pi copy of the unit is not paired to the original's today
Limits: tests the alignment evidence, not staticpairs' 1:1 / sanity pruning over the whole program (that needs a build:
the dry run in notes/workers/tools11.md did one unit); units whose pi is not loaded by the initialiser pattern are NO-INIT.

usage (worktree root, after tools/cmp.sh):  python tools/unitstatics.py [--build build] [-v]   |   --selftest
"""
import argparse
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import builddir  # noqa: E402

DEFINE = re.compile(r'^\s*#\s*define\s+LR2_UNIT_PI\s+(\w+)')
GLOBAL = re.compile(r'//\s*GLOBAL:\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)')


def parse_unit(text):
    """-> (orig address of the annotated pi static, its name) or None: the `// GLOBAL` line above the static that the
    LR2_UNIT_PI define names (nothing between marker and declaration, so the declaration is the next code line)"""
    lines = text.splitlines()
    for i, ln in enumerate(lines):
        m = DEFINE.match(ln)
        if not m:
            continue
        name = m.group(1)
        for j in range(i - 1, max(i - 6, -1), -1):
            g = GLOBAL.search(lines[j])
            if g and j + 1 < len(lines) and re.search(r'\b%s\b' % re.escape(name), lines[j + 1]):
                return int(g.group(1), 16), name
        return None
    return None


def init_pattern(opi):
    """bytes of the maths.h initialiser up to the 2 pi store address: fld [pi]; fadd st,st; fstp [x]"""
    return re.compile(b'\xd9\x05' + re.escape(opi.to_bytes(4, 'little')) + b'(?:\xd8\xc0|\xdc\xc0)\xd9\x1d(....)\xc3', re.S)


def verdict(opi, orig_text, o2r, read_ours, tr, text_base):
    """pure core (selftest-able): orig_text = the original's .text bytes (from text_base), o2r original function ->
    our function, read_ours(a, n), tr(our value) -> original value or None.
    -> (verdict, detail string)"""
    m = init_pattern(opi).search(orig_text)
    if not m:
        return 'NO-INIT', 'no initialiser loads %#x' % opi
    oinit = text_base + m.start()
    otw = int.from_bytes(m.group(1), 'little')
    ri = o2r.get(oinit)
    if ri is None:
        return 'NO-INIT', 'initialiser %#x has no counterpart in ours' % oinit
    rb = read_ours(ri, 15)
    if rb[:2] != b'\xd9\x05' or rb[6:8] not in (b'\xd8\xc0', b'\xdc\xc0') or rb[8:10] != b'\xd9\x1d':
        return 'NO-INIT', 'our initialiser at %#x has another shape' % ri
    r_pi, r_tw = int.from_bytes(rb[2:6], 'little'), int.from_bytes(rb[10:14], 'little')
    if tr(r_pi) != opi:
        return 'NOT-PAIRED', 'our pi %#x pairs to %s, annotation says %#x' % (r_pi, hex(tr(r_pi)) if tr(r_pi) else None, opi)
    if tr(r_tw) != otw:
        return 'TWOPI-UNPAIRED', 'our 2 pi %#x pairs to %s, original %#x' % (r_tw, hex(tr(r_tw)) if tr(r_tw) else None, otw)
    return 'OK', 'init %#x/%#x pi %#x->%#x 2pi %#x->%#x' % (oinit, ri, r_pi, opi, r_tw, otw)


def selftest():
    opi, otw, oinit = 0x535d0c, 0x679c04, 0x4b4f00
    code = b'\x90' * 16 + b'\xd9\x05' + opi.to_bytes(4, 'little') + b'\xd8\xc0\xd9\x1d' + otw.to_bytes(4, 'little') + b'\xc3'
    base = oinit - 16
    ours = b'\xd9\x05' + (0x53e434).to_bytes(4, 'little') + b'\xdc\xc0\xd9\x1d' + (0x678088).to_bytes(4, 'little') + b'\xc3'
    rd = lambda a, n: ours[:n]
    pairs = {0x53e434: opi, 0x678088: otw}
    assert verdict(opi, code, {oinit: 0x4b10b0}, rd, pairs.get, base)[0] == 'OK'
    assert verdict(opi, code, {oinit: 0x4b10b0}, rd, {0x53e434: 0x1}.get, base)[0] == 'NOT-PAIRED'
    assert verdict(opi, code, {oinit: 0x4b10b0}, rd, {0x53e434: opi}.get, base)[0] == 'TWOPI-UNPAIRED'
    assert verdict(opi, code, {}, rd, pairs.get, base)[0] == 'NO-INIT'
    assert verdict(0x111111, code, {oinit: 1}, rd, pairs.get, base)[0] == 'NO-INIT'
    src = '// This unit\'s pi.\n// GLOBAL: LEGORACERS2 0x535d0c\nstatic const float c_pi = 3.1415927f;\n#define LR2_UNIT_PI c_pi\n'
    assert parse_unit(src) == (0x535d0c, 'c_pi')
    assert parse_unit('#define LR2_UNIT_PI c_pi\n') is None
    print('unitstatics selftest OK')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', default=builddir.default())
    ap.add_argument('--src', default=os.path.join(ROOT, 'src'))
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    import equiv
    m = equiv.Model(os.path.abspath(a.build))
    ctx_lab = {r: o for o, (r, _s) in m.label_pairs.items()}
    t0, t1 = m.orig.text
    otext = m.orig.read(t0, t1 - t0)
    tr = lambda v: m.tr(v) if m.tr(v) is not None else ctx_lab.get(v)
    counts, rows = {}, []
    for f in sorted(os.listdir(a.src)):
        if not f.endswith('.cpp'):
            continue
        u = parse_unit(open(os.path.join(a.src, f), encoding='utf-8', errors='replace').read())
        if not u:
            continue
        v, d = verdict(u[0], otext, m.o2r, m.ours.read, tr, t0)
        counts[v] = counts.get(v, 0) + 1
        rows.append((f, u[1], u[0], v, d))
    for f, n, o, v, d in rows:
        if a.v or v != 'OK':
            print('%-24s %-18s %#x  %-15s %s' % (f, n, o, v, d))
    print('units with LR2_UNIT_PI: %d; %s' % (len(rows), ', '.join('%s %d' % kv for kv in sorted(counts.items()))))


if __name__ == '__main__':
    main()
