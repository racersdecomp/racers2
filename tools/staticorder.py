"""Predict the .bss order of a unit's variables (VC6 c1xx 12.00.8804; rules D9/D10, cmp4).

How the compiler lays a unit's .bss out (found in c1xx.dll with a breakpoint tracer, notes/vc6_numbering.md
section 7):
1. Variables WITHOUT an initialiser (incl. dynamically initialised objects, class-static members, function-local
   statics and their init guards `$S<n>`) are emitted at the end of the unit by a walk over the front end's
   GLOBAL symbol hash table, bucket 0 -> 1023; c2 allocates in emission order. Then
2. variables with an explicit constant initialiser that is zero (`int g = 0;`, `static int s_n = 0;`) follow in
   .bss in DECLARATION order. Non-zero constant initialisers go to .data, also in declaration order.
Hash key of a symbol: function-local statics, guards and class-static members use the DECORATED name exactly
as in the .obj (without the leading `_`: `?s_pos@?1??Update@cFoo@@QAEXXZ@4UsVec3@@A`); plain file-scope
variables use the bare identifier (`g_foo`).

    h = 0;  for each byte c of the key:  h = (c + (h >> 4) + 4 * h) mod 2^32     (c1xx 0x10401213, interning)
    bucket = ((h >> 16) ^ h) & 0x3ff                                             (1024 buckets, fixed size)

Ascending bucket = ascending address. Same bucket: the later-DECLARED symbol first (LIFO chains).
The decorated key also contains: the enclosing function's full decorated name (class, parameter types), the
static's type, the block number `?<n>??` (counts the function's blocks, dead ones included) and name
back-references (a static named like its function gets `?F@?1??0@...`). Renaming a function, changing a
signature or adding a block reorders its statics: always take keys from the .obj, never build them by hand.
`$S<n>`: n is ONE unit-wide counter shared by guards and `$E` atexit thunks (every dynamically initialised
file-scope object advances it), so a guard's bucket depends on everything before it in the unit.
Guard BITS (not names): one guard byte per function scope, bits 1,2,4,... given to the dynamically initialised
statics in SOURCE order; statics in dead code (`if (0) { static T x = f(); }`) still take a bit but get no
storage; constant-initialised statics take none. A skipped bit in the original = a dynamic-init static the
original declares there that our source lacks (or one in compiled-out code).
Validated: 26-name / collision / 3000-global / two-function / zero-init probes; `all --globals` on our build:
1246 adjacent .bss pairs, the only 8 exceptions are explicit `= 0` variables (rule 2).

usage:
  python tools/staticorder.py names KEY [KEY ...]        predicted order of decorated keys (bucket shown)
  python tools/staticorder.py obj FILE.obj [...]         check the model against an object's real offsets
  python tools/staticorder.py all [BUILD_DIR] [--globals] the check over every src/*.obj (default: local statics)
  python tools/staticorder.py layout BUILD PAIRS          per unit: original vs our order of the paired statics
        PAIRS = file written by `LR2_STATICPAIRS_DUMP=<abs path> tools/cmp.sh` (with LR2_RECCMP_ALWAYS=1)
  python tools/staticorder.py fitunit BUILD PAIRS UNIT.cpp.obj
        greedy names that give the unit the original's order with the CURRENT function names (guards fixed);
        mostly yields implausible names while functions are FUN_ placeholders: a validator, not a namer
  python tools/staticorder.py rename OBJ OLDNAME NEW ...  bucket of a static if renamed (same function/type)
  python tools/staticorder.py fit OBJ FUNCNAME ORDER [--words w1,w2,...]
        ORDER = our static names in the ORIGINAL's address order (comma list); prints which names are
        out of place and, for each, candidate s_<word> names whose bucket satisfies every constraint.
"""
import os
import re
import subprocess
import sys
from collections import defaultdict

M32 = 0xffffffff


def ihash(key):
    h = 0
    for c in key.encode('latin-1'):
        h = (c + (h >> 4) + h * 4) & M32
    return h


def bucket(key):
    h = ihash(key)
    return ((h >> 16) ^ h) & 0x3ff


LOCAL_RE = re.compile(r'^_?(\?(\$?[A-Za-z_0-9]+)@\?(\d+)\?\?(.+?)@4.*)$')


GLOBAL_RE = re.compile(r'^\?([A-Za-z_][A-Za-z_0-9]*)@(?:([A-Za-z_0-9@]*?)@)?@[23].*$|^_([A-Za-z_][A-Za-z_0-9]*)$')


def obj_symbols(path, globals_too=False):
    """[(section, offset, key, static-name, function-part)] for every function-local static in an .obj.
    globals_too: also file-scope / class-static variables, keyed by their plain identifier (function-part
    '' for file scope, the scope string for class statics)."""
    out = subprocess.run(['dumpbin', '-nologo', '-symbols', path], capture_output=True, text=True).stdout
    secname = {}
    res = []
    for ln in out.splitlines():
        m = re.match(r'^[0-9A-F]{3,} ([0-9A-F]{8}) (SECT[0-9A-F]+)\s+\S+\s+(?:\(\)\s+)?(Static|External)\s+\| (\S+)', ln)
        if not m:
            continue
        off, sect, cls, name = int(m.group(1), 16), m.group(2), m.group(3), m.group(4)
        if name in ('.bss', '.data', '.rdata', '.text') and off == 0:
            secname[sect] = name
            continue
        lm = LOCAL_RE.match(name)
        if lm and cls == 'Static':
            res.append((sect, off, lm.group(1), lm.group(2), lm.group(4)))
        elif globals_too and not lm:
            gm = GLOBAL_RE.match(name)
            if gm:
                ident = gm.group(1) or gm.group(3)
                # class-static members are keyed by the decorated name, plain variables by the identifier
                res.append((sect, off, name if gm.group(2) else ident, ident, gm.group(2) or ''))
    return [(secname.get(s, s), o, k, n, f) for s, o, k, n, f in res]


def check_obj(path, verbose=True, globals_too=False):
    syms = obj_symbols(path, globals_too)
    bad = 0
    total = 0
    for sec in sorted({s for s, *_ in syms}):
        if sec != '.bss':  # .data (constant-initialised statics) is emitted in declaration order
            continue
        items = sorted((o, k) for s, o, k, n, f in syms if s == sec)
        # statics with the same offset (zero-size) cannot be ordered; skip duplicates
        for (o1, k1), (o2, k2) in zip(items, items[1:]):
            if o1 == o2:
                continue
            total += 1
            b1, b2 = bucket(k1), bucket(k2)
            if b1 > b2:
                bad += 1
                if verbose:
                    print('  MISMATCH %s %s: %x %s (bucket %x) before %x %s (bucket %x)' % (
                        os.path.basename(path), sec, o1, k1, b1, o2, k2, b2))
    return total, bad


def find_objs(build):
    root = os.path.join(build, 'CMakeFiles', 'lr2.dir', 'src')
    if not os.path.isdir(root):
        root = build
    return [os.path.join(root, f) for f in sorted(os.listdir(root)) if f.endswith('.obj')]


WORDS = ('pos zpos vec dir axis up side fwd rot quat matrix mat tm xform frame time timer last prev next cur '
         'count num idx index id flags state mode list table buf buffer data info desc name str text path '
         'tmp temp result out in min max size scale col colour color rgb light cam camera view bound box '
         'sphere ray hit point pt origin centre center offset delta vel speed accel force ang angle base '
         'top bottom left right zero one unit identity default init done once cache pool').split()


CVDUMP = None


def _cvdump(args):
    global CVDUMP
    if CVDUMP is None:
        import reccmp
        CVDUMP = os.path.join(os.path.dirname(reccmp.__file__), 'bin', 'cvdump.exe')
    return subprocess.run([CVDUMP] + args, capture_output=True, text=True, timeout=300).stdout


def layout(build, pairs_file):
    """Our function-local .bss statics with their exe address and the original address paired to them by
    tools/staticpairs.py (LR2_STATICPAIRS_DUMP). Returns {obj: [(our_addr, orig_addr_or_None, key, name, func)]}."""
    import pefile
    exe = os.path.join(build, 'LEGORacers2.exe')
    pdb = os.path.join(build, 'LEGORacers2.pdb')
    pe = pefile.PE(exe, fast_load=True)
    secva = {i + 1: pe.OPTIONAL_HEADER.ImageBase + s.VirtualAddress for i, s in enumerate(pe.sections)}
    mods = {}
    for ln in _cvdump(['-modules', pdb]).splitlines():
        m = re.match(r'^([0-9A-F]{4}) "(.*)"', ln)
        if m:
            mods[int(m.group(1), 16)] = os.path.basename(m.group(2))
    bss = defaultdict(list)
    for ln in _cvdump(['-seccontrib', pdb]).splitlines():
        m = re.match(r'^\s+([0-9A-F]{4})\s+([0-9A-F]{4}):([0-9A-F]{8})\s+([0-9A-F]{8})\s+([0-9A-F]{8})', ln)
        if m and int(m.group(5), 16) & 0x80:
            bss[mods.get(int(m.group(1), 16))].append(secva[int(m.group(2), 16)] + int(m.group(3), 16))
    pair = {}
    for ln in open(pairs_file):
        o, r, k = ln.split()
        pair[int(r, 16)] = int(o, 16)
    res = {}
    for p in find_objs(build):
        base = bss.get(os.path.basename(p))
        if not base or len(base) != 1:
            continue
        rows = [(base[0] + o, pair.get(base[0] + o), k, n, f) for s, o, k, n, f in obj_symbols(p) if s == '.bss']
        if rows:
            res[os.path.basename(p)] = sorted(rows)
    return res


def report_layout(build, pairs_file):
    """Per unit: the original's order of our paired function-local statics vs ours (= the hash order)."""
    nunits = 0
    for obj, rows in sorted(layout(build, pairs_file).items()):
        paired = [r for r in rows if r[1] is not None]
        if len(paired) < 2:
            continue
        by_orig = sorted(paired, key=lambda r: r[1])
        if [r[0] for r in by_orig] == sorted(r[0] for r in by_orig):
            continue
        nunits += 1
        print('== %s: %d paired statics, original order differs' % (obj, len(paired)))
        for our, orig, k, n, f in by_orig:
            print('   orig %x  ours %x  bucket %03x  %s in %s' % (orig, our, bucket(k), n, f.split('@')[0]))
    print('%d units whose function-local .bss statics are ordered differently from the original' % nunits)


def fit_unit(build, pairs_file, unit, words=None):
    """Names that give the unit's paired .bss statics the ORIGINAL's order (current function names kept).
    Guards ($S<n>) are fixed; every other static may be renamed. Greedy along the original order: keep the
    current name when its bucket fits, else the candidate with the lowest fitting bucket."""
    words = words or WORDS
    rows = layout(build, pairs_file).get(unit)
    if not rows:
        print('no paired statics for', unit)
        return 1
    order = sorted((r for r in rows if r[1] is not None), key=lambda r: r[1])
    last = -1
    ok = True
    for i, (our, orig, k, n, f) in enumerate(order):
        bound = min([bucket(x[2]) for x in order[i + 1:] if x[3].startswith('$S')] + [0x400])
        b = bucket(k)
        fn = f.split('@')[0]
        if n.startswith('$S'):
            st = 'fixed' if b > last else 'CONFLICT (guard bucket below its predecessor)'
            ok &= b > last
            print('  %x %-14s %-20s %03x %s' % (orig, n, fn, b, st))
            last = max(last, b)
            continue
        if last < b < bound:
            print('  %x %-14s %-20s %03x keep' % (orig, n, fn, b))
            last = b
            continue
        prefix = 's_' if n.startswith('s_') else ''
        best = None
        for w in words:
            for cand in (prefix + w, prefix + w + 's'):
                cb = bucket(renamed(k, n, cand))
                if last < cb < bound and (best is None or cb < best[1]):
                    best = (cand, cb)
        if best:
            print('  %x %-14s %-20s %03x -> rename %s (%03x)' % (orig, n, fn, b, best[0], best[1]))
            last = best[1]
        else:
            ok = False
            print('  %x %-14s %-20s %03x NO NAME in (%03x, %03x)' % (orig, n, fn, b, last, bound))
    print('feasible with the current function names' if ok else 'NOT feasible with the current function/guard names')
    return 0


def renamed(key, old, new):
    assert key.startswith('?' + old + '@'), key
    return '?' + new + key[len(old) + 1:]


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    mode = argv[0]
    if mode == 'names':
        for k in sorted(argv[1:], key=bucket):
            print('%03x  %s' % (bucket(k), k))
    elif mode == 'obj':
        for p in argv[1:]:
            t, b = check_obj(p)
            print('%s: %d adjacent pairs, %d out of model order' % (p, t, b))
    elif mode == 'all':
        g = '--globals' in argv
        argv = [a for a in argv if a != '--globals']
        build = argv[1] if len(argv) > 1 else 'build'
        T = B = 0
        for p in find_objs(build):
            t, b = check_obj(p, globals_too=g)
            T += t
            B += b
        print('all objects: %d adjacent .bss %s pairs, %d out of model order' % (
            T, 'variable' if g else 'function-local static', B))
    elif mode == 'layout':
        report_layout(argv[1] if len(argv) > 1 else 'build', argv[2] if len(argv) > 2 else 'build/staticpairs_all.txt')
    elif mode == 'fitunit':
        return fit_unit(argv[1], argv[2], argv[3])
    elif mode == 'rename':
        syms = obj_symbols(argv[1])
        for old, new in zip(argv[2::2], argv[3::2]):
            for s, o, k, n, f in syms:
                if n == old:
                    print('%s %x %s -> %s: bucket %03x -> %03x' % (s, o, old, new, bucket(k), bucket(renamed(k, old, new))))
    elif mode == 'fit':
        path, func, order = argv[1], argv[2], argv[3].split(',')
        words = WORDS
        if '--words' in argv:
            words = argv[argv.index('--words') + 1].split(',')
        syms = obj_symbols(path)
        byname = {}
        for s, o, k, n, f in syms:
            if f.split('@')[0] == func and n in order:
                byname[n] = k
        missing = [n for n in order if n not in byname]
        if missing:
            print('not found in %s: %s' % (func, missing))
            return 1
        bk = {n: bucket(byname[n]) for n in order}
        print('original order with current buckets: ' + ', '.join('%s=%03x' % (n, bk[n]) for n in order))
        for i, n in enumerate(order):
            lo = max([bk[x] for x in order[:i]] + [-1])
            hi = min([bk[x] for x in order[i + 1:]] + [0x400])
            ok = lo <= bk[n] <= hi
            if ok:
                continue
            print('%s (bucket %03x) needs a bucket in [%03x, %03x] (ties: later declaration first)' % (n, bk[n], max(lo, 0), hi))
            prefix = n[:2] if n.startswith('s_') else ''
            cands = []
            for w in words:
                for cand in (prefix + w, prefix + w + 's', prefix + 'the' + w.capitalize()):
                    b = bucket(renamed(byname[n], n, cand))
                    if lo < b < hi:
                        cands.append('%s(%03x)' % (cand, b))
            print('   candidates: ' + ' '.join(cands[:40]))
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
