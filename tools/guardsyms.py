#!/usr/bin/env python
"""tools/guardsyms.py [--json build/reccmp.json] [--out src/staticguards.h] [--dry]

Harvest orig addresses for the "static-initialisation guard" flags of function-local statics (VC6: a hidden
byte `$S<n>` per function, tested/or-ed before each dynamic initialisation) and write the reccmp GLOBAL
annotations that name them.

Why (notes/workers/sym2.md, rule D8): our PDB carries each guard as a module-level S_LDATA32 named like
`?$S28@?4??FUN_004a2f10@cCorkscrew@@UAEXXZ@4EA`, so reccmp names OUR operand. The original has no symbol: when
the guard sits right after a big annotated global it shows as `[g_x+240]`, otherwise raw - either way the
line differs from ours. An annotation `// GLOBAL: LEGORACERS2 <orig addr>` + `// <mangled name>` names the
orig side the same way (it already works inside functions, e.g. dustpuffs.cpp 0x571c8c).

How: in a reccmp JSON of the last build, find diff rows on our side that mention a `?$S...` name, take the
orig instruction paired with it, decode its memory operand from the ORIGINAL exe (capstone) and record
address -> name. Entries already in the output file are kept; names already annotated in src/*.cpp are
skipped; an address or name that gets two different partners is reported and dropped. Run after a normal
`tools/cmp.sh`, then cmp.sh again; the table only needs refreshing when new guards appear (a renumbered
`$S<n>` just stops pairing - rerun). Unlike tools/foldsyms.py nothing is generated per build.
"""
import argparse, glob, json, os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def shared():
    v = os.environ.get('LR2_SHARED')
    if v:
        return v
    c = subprocess.check_output(['git', '-C', ROOT, 'rev-parse', '--path-format=absolute', '--git-common-dir'],
                                text=True).strip()
    return os.path.dirname(c)


GUARD = re.compile(r'\[(\?\$S\d+@\?[0-9A-Z]+\?\?[^\s\]]*?)\s*\(DATA\)\]')
MEMOP = re.compile(r'^(\w+)')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=os.path.join(ROOT, 'build', 'reccmp.json'))
    ap.add_argument('--out', default=os.path.join(ROOT, 'src', 'staticguards.h'))
    ap.add_argument('--dry', action='store_true')
    a = ap.parse_args()

    import pefile
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    from capstone.x86 import X86_OP_MEM
    exe = os.path.join(shared(), 'iso', 'install', 'LEGO Racers 2.exe')
    pe = pefile.PE(exe, fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    cs = Cs(CS_ARCH_X86, CS_MODE_32)
    cs.detail = True

    def operand_addr(va):
        data = pe.get_data(va - base, 15)
        for ins in cs.disasm(data, va, 1):
            for op in ins.operands:
                if op.type == X86_OP_MEM and op.mem.base == 0 and op.mem.index == 0 and op.mem.disp:
                    return op.mem.disp & 0xffffffff
        return None

    # existing table + names annotated elsewhere in src
    have = {}
    if os.path.exists(a.out):
        t = open(a.out, encoding='latin-1').read()
        for m in re.finditer(r'// GLOBAL: LEGORACERS2 0x([0-9a-f]+)\s*\r?\n\s*// (\?\$S\S+)', t):
            have[m.group(2)] = int(m.group(1), 16)
    elsewhere = set()
    elsewhere_addr = set()
    for p in glob.glob(os.path.join(ROOT, 'src', '*.cpp')) + glob.glob(os.path.join(ROOT, 'src', '*.h')):
        if os.path.abspath(p) == os.path.abspath(a.out):
            continue
        txt = open(p, encoding='latin-1').read()
        for m in re.finditer(r'//\s*(\?\$S\d+@\S+)', txt):
            elsewhere.add(m.group(1))
        for m in re.finditer(r'GLOBAL: LEGORACERS2 0x([0-9a-f]+)', txt):
            elsewhere_addr.add(int(m.group(1), 16))

    seen = {}
    bad = set()
    for ent in json.load(open(a.json))['data']:
        for _hdr, blocks in ent.get('diff', []) or []:
            for blk in blocks:
                if 'recomp' not in blk or 'orig' not in blk:
                    continue
                orows, rrows = blk['orig'], blk['recomp']
                for i, r in enumerate(rrows):
                    m = GUARD.search(r[1])
                    if not m:
                        continue
                    name = m.group(1)
                    cand = None
                    if len(orows) == len(rrows):
                        cand = orows[i]
                    else:
                        op = r[1].split(' ')[0]
                        for o in orows:
                            if o[1].split(' ')[0] == op and '[' in o[1]:
                                cand = o
                                break
                    if not cand:
                        continue
                    va = operand_addr(int(cand[0], 16))
                    if va is None:
                        continue
                    if seen.setdefault(name, va) != va:
                        bad.add(name)

    byaddr = {}
    for n, v in list(seen.items()) + list(have.items()):
        if n in bad:
            continue
        if have.get(n, v) != v:
            bad.add(n)
            continue
        byaddr.setdefault(v, set()).add(n)
    out = {}
    for v, names in byaddr.items():
        if len(names) != 1:
            bad |= names
            continue
        n = next(iter(names))
        if n in elsewhere or v in elsewhere_addr:
            continue
        out[n] = v
    for n in sorted(bad):
        print('guardsyms: conflicting orig addresses for', n, '- dropped')
    new = [n for n in out if n not in have]
    print('guardsyms: %d entries (%d new), %d annotated elsewhere, %d dropped' % (len(out), len(new), len(elsewhere), len(bad)))
    if a.dry:
        return 0
    lines = ['// Annotation-only header (never compiled, not included): names the static-initialisation guard flags of',
             '// function-local statics on the ORIGINAL side. Generated by tools/guardsyms.py from a reccmp run; see its',
             '// docstring and notes/workers/sym2.md. Do not edit by hand.', '']
    for n, v in sorted(out.items(), key=lambda kv: kv[1]):
        lines += ['// GLOBAL: LEGORACERS2 0x%x' % v, '// ' + n, '']
    with open(a.out, 'w', newline='\n') as f:
        f.write('\n'.join(lines))
    return 0


if __name__ == '__main__':
    sys.exit(main())
