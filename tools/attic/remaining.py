#!/usr/bin/env python
"""List game functions that no branch has implemented yet, grouped by compilation unit.

"Implemented" = carries a `// FUNCTION:` (or LIBRARY/SYNTHETIC) annotation on the given refs. A `// STUB:` does
not count. Output: notes/remaining_units.txt, largest remaining units first.
usage: python tools/remaining.py [ref ...]     (default: integration plus every w/* branch)

Compiler-generated functions are classified separately (detected from the original exe) and are NOT part of
"real remaining": they have no source of their own, the compiler emits them from a global / class definition.
  crt-init-table  dynamic initialiser of a static table: reached only from the CRT initialiser table (the two
                  _initterm ranges called by the startup code; entries point at it directly or through an
                  incremental-link jmp thunk), no calls (stores constants into globals)
  crt-init-ctor   same, but it calls constructors / atexit
  deleting        scalar / vector deleting destructor (test byte [esp+8],1 ; je ; push esi ; call delete ; ... ret 4)
  adjustor        this-adjusting thunk (sub ecx,N / add ecx,-N ; jmp target; stdcall variant too)
"""
import bisect
import csv
import os
import re
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHARED = os.environ.get('LR2_SHARED', ROOT)
GAME_END = 0x519E90

DELETING = re.compile(rb'\xf6\x44\x24\x08\x01\x74.\x56\xe8....\x83\xc4\x04', re.S)
ADJUSTOR = re.compile(rb'^(\x83[\xe9\xc1].|\x81[\xe9\xc1]....|\x8b\x4c\x24\x04(\x83[\xe9\xc1].|\x81[\xe9\xc1]....)\x89\x4c\x24\x04)\xe9....$',
                      re.S)


def orig_image():
    """(memory-mapped image bytes, image base) of the original exe (path from reccmp-user.yml), or None."""
    try:
        import pefile
        txt = open(os.path.join(SHARED, 'reccmp-user.yml')).read()
        path = re.search(r'path:\s*(.+)', txt).group(1).strip()
        pe = pefile.PE(path)
        return pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.ImageBase
    except Exception as e:  # pylint: disable=broad-except
        print('warning: no original exe, compiler-generated functions are not classified (%s)' % e)
        return None


def has_call(code, addr):
    import capstone
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    return any(i.mnemonic == 'call' for i in cs.disasm(code, addr))


def classify(image, size_of):
    """-> {function address: kind} for the compiler-generated functions of the original."""
    kind = {}
    if image is None:
        return kind
    img, base = image
    # initialiser tables: `push end ; push start ; call _initterm` in the CRT startup
    ents = set()
    text = img[0x1000:0x12e000]
    for m in re.finditer(rb'\x68(....)\x68(....)\xe8', text, re.S):
        end, beg = struct.unpack('<II', m.group(1) + m.group(2))
        if 0x530000 <= beg < end <= 0x700000 and (end - beg) % 4 == 0 and end - beg >= 16:
            for a in range(beg, end, 4):
                v = struct.unpack_from('<I', img, a - base)[0]
                if 0x401000 <= v < GAME_END:
                    ents.add(v)
    for v in ents:
        t = v
        if img[v - base] == 0xe9:      # incremental-link thunk -> the real initialiser
            t = v + 5 + struct.unpack_from('<i', img, v + 1 - base)[0]
        if t in size_of:
            code = img[t - base:t - base + size_of[t]]
            kind[t] = 'crt-init-ctor' if has_call(code, t) else 'crt-init-table'
    for a, n in size_of.items():
        if a in kind or not 0x401000 <= a < GAME_END:
            continue
        code = img[a - base:a - base + n]
        if n <= 14 and ADJUSTOR.match(code):
            kind[a] = 'adjustor'
        elif 20 <= n <= 80 and DELETING.search(code) and b'\xc2\x04\x00' in code[-6:]:
            kind[a] = 'deleting'
    return kind


def annotated(ref):
    out = subprocess.run(['git', '-C', SHARED, 'grep', '-hoE', '(FUNCTION|LIBRARY|SYNTHETIC): LEGORACERS2 0x[0-9a-f]+',
                          ref, '--', 'src', 'third_party'], capture_output=True, text=True).stdout
    return {int(m, 16) for m in re.findall(r'0x[0-9a-f]+', out)}


def main():
    refs = sys.argv[1:]
    if not refs:
        out = subprocess.run(['git', '-C', SHARED, 'branch', '--format=%(refname:short)'], capture_output=True, text=True).stdout
        refs = [b for b in out.split() if b == 'integration' or b.startswith('w/')]
    done = set()
    for r in refs:
        done |= annotated(r)
    starts = sorted(int(l.split()[0], 16) for l in open(os.path.join(SHARED, 'notes', 'unit_starts.txt')))
    lib = set()
    lp = os.path.join(SHARED, 'notes', 'library_functions.csv')
    if os.path.exists(lp):
        lib = {int(r['address'], 16) for r in csv.DictReader(open(lp))}
    rows = list(csv.DictReader(open(os.path.join(SHARED, 'ghidra_out2', 'functions.csv'))))
    gen = classify(orig_image(), {int(r['address'], 16): int(r['size']) for r in rows})
    units = {}
    total = todo = todo_bytes = 0
    cat = {}
    for r in rows:
        a, size = int(r['address'], 16), int(r['size'])
        if not (0x401000 <= a < GAME_END) or r['thunk'] == 'true' or a in lib:
            continue
        total += 1
        i = bisect.bisect_right(starts, a) - 1
        u = starts[i] if i >= 0 else 0
        e = units.setdefault(u, [0, []])
        e[0] += 1
        if a not in done:
            k = gen.get(a)
            if k:
                c = cat.setdefault(k, [0, 0])
                c[0] += 1
                c[1] += size
                continue
            e[1].append((a, size))
            todo += 1
            todo_bytes += size
    with open(os.environ.get('LR2_REMAINING_OUT') or os.path.join(SHARED, 'notes', 'remaining_units.txt'), 'w') as f:
        f.write('# real remaining (no FUNCTION annotation on any of %d refs, compiler-generated excluded): %d of %d (%d bytes)\n' % (
            len(refs), todo, total, todo_bytes))
        for k, (n, b) in sorted(cat.items()):
            f.write('# not counted, compiler-generated: %s %d functions %d bytes\n' % (k, n, b))
        for u, (n, miss) in sorted(units.items(), key=lambda kv: -sum(s for _, s in kv[1][1])):
            if not miss:
                continue
            big = sorted(miss, key=lambda x: -x[1])
            f.write('0x%06x missing=%d/%d bytes=%d : %s\n' % (u, len(miss), n, sum(s for _, s in miss),
                                                         ' '.join('%x(%d)' % (a, s) for a, s in big[:12])))
    print('real remaining: %d of %d functions, %d bytes; units with gaps: %d' % (todo, total, todo_bytes, sum(1 for v in units.values() if v[1])))
    for k, (n, b) in sorted(cat.items()):
        print('  not counted (compiler-generated) %-15s %4d functions, %7d bytes' % (k, n, b))
    nc, nb = sum(c[0] for c in cat.values()), sum(c[1] for c in cat.values())
    print('  not counted total: %d functions, %d bytes; raw remaining incl. these: %d functions, %d bytes' % (nc, nb, todo + nc, todo_bytes + nb))
    # size profile of what is left
    sizes = sorted(s for v in units.values() for _, s in v[1])
    for lo, hi in ((0, 16), (16, 64), (64, 256), (256, 1024), (1024, 1 << 30)):
        sel = [s for s in sizes if lo <= s < hi]
        print('  %5d-%-5s bytes: %4d functions, %7d bytes' % (lo, hi if hi < 1 << 30 else 'up', len(sel), sum(sel)))


if __name__ == '__main__':
    main()
