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
  python tools/staticorder.py globals BUILD [--rename a=b,c=d] [--names FILE] [--units x.cpp,...] [-v]
        does renaming file-scope / class-static variables change a unit's predicted .bss order (D10)? Exit 1
        if so. Use before every global rename (naming lane T5; replaces tools/attic/globalorder.py, op187).
  python tools/staticorder.py window TEMPLATE LO HI NAME [...]
        bucket of TEMPLATE with {} replaced by each NAME, FITS when LO < bucket < HI (hex): choose a placeholder
        type name inside a static's key, or a plain global's name, that sits between two original neighbours
        (FLS-PAIRING, fls1).
  python tools/staticorder.py counter FILE.obj [...]
        the unit's `$S<n>` / `$E<n>` counter (rule D35, notes/static_layout.md): every number the object
        shows (guards, atexit thunks, initialiser functions, .CRT$XCU pointers) and the numbers it does NOT
        show = invisible consumers (class-static data member declarations, anonymous unions, const-reference
        temporaries, dead / uncalled statics). Per guard: how far it could legally move down.
  python tools/staticorder.py solve BUILD PAIRS UNIT.cpp.obj [--names FILE] [--range LO:HI] [-v]
        joint check of one unit: candidate names + a counter model against the ORIGINAL's order.
        FILE: lines `old=new` (identifier renames applied inside the decorated keys: static, function,
        class and type names; `#` comments). Prints the order of the named statics under those names, then
        every counter state (one shift for the unit, and per-guard non-decreasing shifts) for which ALL
        paired statics and guards fall into the original's order, with the chance rate of such a fit.
  python tools/staticorder.py types BUILD PAIRS UNIT.cpp.obj [--type OLD=NEW,NEW2 ...] [--block VAR,VAR[=LO:HI] ...] [-v]
        wrapper-type test (I184): the original's order of the unit's paired statics vs ours with static type OLD
        written as NEW (V:NEW = class, NEW = struct); --block VARs share a scope number, swept over LO:HI.
  python tools/staticorder.py solveall BUILD PAIRS [--namesdir DIR] [--range LO:HI]
        `solve` over every unit whose order differs; DIR holds <unit>.names files (missing = current names).
"""
import itertools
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


LOCAL_RE = re.compile(r'^_?(\?(\$?[A-Za-z_0-9]+)@\?(\d|[A-P]+@)\?\?(.+?)@4.*)$')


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
    return sorted(os.path.join(dp, f) for dp, _, fs in os.walk(root) for f in fs if f.endswith('.obj'))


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


def report_layout(build, pairs_file, every=False):
    """Per unit: the original's order of our paired function-local statics vs ours (= the hash order)."""
    nunits = 0
    for obj, rows in sorted(layout(build, pairs_file).items()):
        paired = [r for r in rows if r[1] is not None]
        if len(paired) < 2:
            continue
        by_orig = sorted(paired, key=lambda r: r[1])
        if [r[0] for r in by_orig] == sorted(r[0] for r in by_orig) and not every:
            continue
        nunits += 1
        print('== %s: %d paired statics, original order differs' % (obj, len(paired)))
        for our, orig, k, n, f in by_orig:
            print('   orig %x  ours %x  bucket %03x  %s in %s' % (orig, our, bucket(k), n, f.split('@')[0]))
    print('%d units whose function-local .bss statics are ordered differently from the original' % nunits)


def enc_scope(n):
    """MSVC number encoding used for the scope block number in a decorated key."""
    if 1 <= n <= 10:
        return str(n - 1)
    s = ''
    while n:
        s = 'ABCDEFGHIJKLMNOP'[n & 15] + s
        n >>= 4
    return s + '@'


def pair_orders(keys):
    """(ok, total) pair orders of keys listed in the ORIGINAL's ascending address order."""
    b = [bucket(k) for k in keys]
    ok = sum(1 for i in range(len(b)) for j in range(i + 1, len(b)) if b[i] < b[j])
    return ok, len(b) * (len(b) - 1) // 2


def key_names(prefix):
    """The names of a local static's key in first-appearance order: what a back-reference digit points at."""
    m = re.match(r'\?([$\w]+)@\?(?:\d|[A-P]+@)\?\?([$\w]+)@((?:[A-Za-z_]\w*@)*)@(.*)$', prefix)
    if not m:
        return []
    names = [m.group(1), m.group(2)] + m.group(3).split('@')[:-1]
    names += re.findall(r'[UVT]([A-Za-z_]\w*)@', m.group(4))
    return list(dict.fromkeys(names))[:10]


def retype(key, old, kind, new):
    """key with its static type `old` written as `new`; a name already in the key becomes a back-reference."""
    at = key.rfind('@4')
    m = re.match(r'@4[UV](\d|[A-Za-z_]\w*@)(@[AB])$', key[at:])
    if not m:
        return key
    names = key_names(key[:at])
    cur = m.group(1)
    cur = names[int(cur)] if cur.isdigit() and int(cur) < len(names) else cur.rstrip('@')
    if cur != old:
        return key
    code = str(names.index(new)) if new in names else new + '@'
    return key[:at] + '@4' + (kind or 'U') + code + m.group(2)


def types_test(build, pairs_file, unit, args, verbose=False):
    rows = layout(build, pairs_file).get(unit)
    if not rows:
        print('no function-local .bss statics for', unit)
        return 1
    paired = sorted((r for r in rows if r[1] is not None), key=lambda r: r[1])
    print('%s: %d statics, %d paired with the original' % (unit, len(rows), len(paired)))
    for r in rows:
        if r[1] is None:
            print('   unpaired: %s' % r[2])
    keys = [r[2] for r in paired]
    names = [r[3] for r in paired]
    types = [(None, None)]
    blocks = []
    for opt, val in zip(args, args[1:]):
        if opt == '--type':
            old, news = val.split('=')
            types += [(old, n) for n in news.split(',')]
        elif opt == '--block':
            vs, _, rng = val.partition('=')
            lo, hi = (int(x) for x in (rng or '1:60').split(':'))
            vs = vs.split(',')
            missing = [v for v in vs if v not in names]
            if missing:
                print('--block: no paired static named %s (have %s)' % (missing, names))
                return 1
            blocks.append((vs, range(lo, hi + 1)))
    for old, new in types:
        ks = keys
        if old:
            kind, _, name = new.rpartition(':')
            ks = [retype(k, old, kind, name) for k in keys]
            if ks == keys and name != old:
                print('%s: no static of type %s' % (new, old))
                continue
        ok, tot = pair_orders(ks)
        print('type %-28s current scopes: %d of %d pair orders' % (new or '(as built)', ok, tot))
        if verbose:
            for r, k in zip(paired, ks):
                print('      orig %x  ours %x  bucket %03x  %s' % (r[1], r[0], bucket(k), k))
        if not blocks:
            continue
        results = []
        for combo in itertools.product(*[r for _, r in blocks]):
            sw = list(ks)
            for (vs, _), n in zip(blocks, combo):
                for j, v in enumerate(names):
                    if v in vs:
                        sw[j] = re.sub(r'^(\?[^@]+@\?)(?:\d|[A-P]+@)(\?\?)',
                                       lambda m: m.group(1) + enc_scope(n) + m.group(2), sw[j])
            results.append((pair_orders(sw)[0], combo))
        results.sort(key=lambda r: (-r[0], r[1]))
        best = results[0][0]
        hits = [c for o, c in results if o == best]
        print('   swept scopes, best %d of %d at %d of %d combinations; lowest: %s' % (
            best, tot, len(hits), len(results), ' '.join(str(c) for c in hits[:8])))
    return 0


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


# ---- unit counter and joint solver (cx23; rule D35, notes/static_layout.md) --------------------------------

NUM_RE = re.compile(r'^_?\??\$([SE])(\d+)(?:@\?\d+\?\?(.+?)@4EA)?$')


def counter_symbols(path):
    """{n: (letter, section, enclosing function or '')} for every $S<n> / $E<n> symbol of an object."""
    out = subprocess.run(['dumpbin', '-nologo', '-symbols', path], capture_output=True, text=True).stdout
    secname, res = {}, {}
    for ln in out.splitlines():
        m = re.match(r'^[0-9A-F]{3,} ([0-9A-F]{8}) (SECT[0-9A-F]+)\s+\S+\s+(?:\(\)\s+)?(Static|External)\s+\| (\S+)', ln)
        if not m:
            continue
        sect, name = m.group(2), m.group(4)
        if name.startswith('.') and int(m.group(1), 16) == 0:
            secname.setdefault(sect, name)
            continue
        nm = NUM_RE.match(name)
        if nm:
            res[int(nm.group(2))] = (nm.group(1), secname.get(sect, sect), (nm.group(3) or '').split('@')[0])
    return res


def report_counter(path):
    syms = counter_symbols(path)
    if not syms:
        print('%s: no $S / $E symbols' % os.path.basename(path))
        return
    top = max(syms)
    hidden = [n for n in range(1, top + 1) if n not in syms]
    print('%s: counter reaches %d; %d visible, %d invisible %s' % (
        os.path.basename(path), top, len(syms), len(hidden), hidden if hidden else ''))
    kinds = {('S', '.bss'): 'guard / class-static guard / anonymous union', ('E', '.text'): 'initialiser or atexit thunk',
             ('S', '.CRT$XCU'): 'initialiser pointer'}
    for n in sorted(syms):
        let, sec, fn = syms[n]
        if let == 'S' and fn:
            below = sum(1 for h in hidden if h < n)
            print('  $S%-3d guard in %-28s invisible before it: %d (legal shift >= -%d)' % (n, fn, below, below))
        elif '-v' in sys.argv:
            print('  $%s%-3d %s' % (let, n, kinds.get((let, sec), sec)))


def load_names(path):
    subs = {}
    if path and os.path.exists(path):
        for ln in open(path, encoding='utf-8'):
            ln = ln.split('#')[0].strip()
            if '=' in ln:
                a, b = ln.split('=', 1)
                subs[a.strip()] = b.strip()
    return subs


def rekey(key, subs, shift=0):
    """The decorated key after identifier renames and a counter shift. Identifiers are replaced where they
    stand as a whole name (`old@` after `?`, `@` or a type-code letter/digit). Returns (key, warning)."""
    warn = ''
    for old, new in subs.items():
        if old + '@' not in key:   # fast path: whole name files (tools/ps2/nametable.py names_*) hold ~1000 renames
            continue
        key2 = re.sub(r'(?<![a-z_])(?<![a-z_0-9][0-9])%s@' % re.escape(old), lambda m: new + '@', key)
        if key2 != key and re.search(r'(?<![A-Za-z_0-9])%s@' % re.escape(new), key):
            warn = 'back-reference: %s already in the key' % new
        key = key2
    m = re.match(r'^\?\$S(\d+)@', key)
    if m and shift:
        key = '?$S%d@' % (int(m.group(1)) + shift) + key[m.end():]
    return key, warn


def _concordant(items):
    """items: [(orig, bucket, seq)]; pairs in the original's order / all pairs. Equal buckets: the later
    declared (higher seq) must come first; unknown seq (None) counts as fitting."""
    good = total = 0
    srt = sorted(items)
    for i in range(len(srt)):
        for j in range(i + 1, len(srt)):
            a, b = srt[i], srt[j]
            total += 1
            if a[1] < b[1] or (a[1] == b[1] and (a[2] is None or b[2] is None or a[2] > b[2])):
                good += 1
    return good, total


def solve_unit(build, pairs_file, unit, names=None, rng=None, verbose=False, lay=None):
    """Joint check of one unit (see the module docstring). Returns a dict for solveall."""
    rows = (lay or layout(build, pairs_file)).get(unit)
    if not rows:
        print('no function-local .bss statics for', unit)
        return None
    subs = load_names(names) if isinstance(names, str) else (names or {})
    objp = [p for p in find_objs(build) if os.path.basename(p) == unit]
    csyms = counter_symbols(objp[0]) if objp else {}
    hidden = [n for n in range(1, max(csyms or [0]) + 1) if n not in csyms]
    paired = sorted((r for r in rows if r[1] is not None), key=lambda r: r[1])
    named, guards, warns = [], [], []
    for our, orig, k, n, f in paired:
        if n.startswith('$S'):
            guards.append((orig, k, int(n[2:]), f.split('@')[0]))
        else:
            nk, w = rekey(k, subs)
            if w:
                warns.append('%s: %s' % (n, w))
            named.append((orig, bucket(nk), None, n, f.split('@')[0], bucket(k), nk))
    cur_all = [(o, b0, None) for o, b, s, n, f, b0, nk in named] + [(o, bucket(k), n) for o, k, n, f in guards]
    new_named = [(o, b, None) for o, b, s, n, f, b0, nk in named]
    g0, t0 = _concordant([(o, b0, None) for o, b, s, n, f, b0, nk in named])
    g1, t1 = _concordant(new_named)
    ga, ta = _concordant(cur_all)
    low = -min([sum(1 for h in hidden if h < n) for o, k, n, f in guards] or [0])
    lo, hi = rng or (min(low, 0), 64)
    lo = max(lo, 1 - min([n for o, k, n, f in guards] or [1]))

    def gb(g, d):
        return bucket(rekey(g[1], subs, d)[0])

    uniform = []
    for d in range(lo, hi + 1):
        items = new_named + [(g[0], gb(g, d), g[2] + d) for g in guards]
        g_, t_ = _concordant(items)
        if g_ == t_:
            uniform.append(d)
    # per-guard shifts, non-decreasing in counter order (a missing consumer can sit between two functions)
    step = []
    if guards and g1 == t1 and len(guards) <= 8:
        gs = sorted(guards, key=lambda g: g[2])
        feas = []
        for g in gs:
            feas.append([d for d in range(lo, hi + 1)
                         if _concordant(new_named + [(g[0], gb(g, d), None)])[0] == t1 + len(new_named)])

        def rec(i, last, acc):
            if len(step) >= 2000:
                return
            if i == len(gs):
                items = new_named + [(g[0], gb(g, d), g[2] + d) for g, d in zip(gs, acc)]
                g_, t_ = _concordant(items)
                if g_ == t_:
                    step.append(tuple(acc))
                return
            for d in feas[i]:
                if d >= last:
                    rec(i + 1, d, acc + [d])
        rec(0, lo, [])
    span = hi - lo + 1
    res = dict(unit=unit, named=len(named), guards=len(guards), cur=(ga, ta), named_cur=(g0, t0), named_new=(g1, t1),
               uniform=uniform, step=len(step), span=span, legal_low=low, warns=warns,
               funcs=sorted({f for o, b, s, n, f, b0, nk in named} | {g[3] for g in guards}))
    if verbose is not None:
        print('== %s: %d named statics + %d guards paired; %d renames given' % (unit, len(named), len(guards), len(subs)))
        print('   whole unit now: %d/%d pairs in the original order' % (ga, ta))
        print('   named statics: now %d/%d, with the names %d/%d%s' % (g0, t0, g1, t1, '  NAMES FIT' if g1 == t1 else ''))
        for w in warns:
            print('   WARN', w)
        print('   counter: legal shift >= %d (invisible consumers of ours ahead of the first guard); tried %d..%d' % (low, lo, hi))
        if not guards:
            print('   no guards paired: the order depends on names only')
        elif g1 != t1:
            best = max(range(lo, hi + 1), key=lambda d: (_concordant(new_named + [(g[0], gb(g, d), g[2] + d) for g in guards])[0], -abs(d)))
            bg, bt = _concordant(new_named + [(g[0], gb(g, best), g[2] + best) for g in guards])
            print('   names do not fit yet: counter not solvable (best one-shift %+d gives %d/%d)' % (best, bg, bt))
        else:
            print('   one shift for the unit: %s  (%d of %d states fit: chance rate %.0f%%)' % (
                ' '.join('%+d' % d for d in uniform) or 'NONE', len(uniform), span, 100.0 * len(uniform) / span))
            if not uniform or verbose:
                print('   per-guard non-decreasing shifts: %d solutions%s' % (
                    len(step), (' e.g. ' + ' | '.join(','.join('%+d' % d for d in s_) for s_ in sorted(step, key=lambda s_: max(abs(x) for x in s_))[:4])) if step else ''))
        if verbose:
            d = uniform[0] if uniform else 0
            if 0 in uniform:
                d = 0
            print('   original order, bucket now -> with names (guards at shift %+d):' % d)
            allr = [(o, b0, b, n, f) for o, b, s, n, f, b0, nk in named] + [(g[0], bucket(g[1]), gb(g, d), '$S%d' % g[2], g[3]) for g in guards]
            for o, b0, b, n, f in sorted(allr):
                print('     %x  %03x -> %03x  %s in %s' % (o, b0, b, n, f))
    return res


def solve_all(build, pairs_file, namesdir=None, rng=None, every=False):
    """every=True also checks units already in the original order (a rename can push them out: rule D37)"""
    lay = layout(build, pairs_file)
    out = []
    for unit in sorted(lay):
        rows = [r for r in lay[unit] if r[1] is not None]
        if len(rows) < 2:
            continue
        by_orig = sorted(rows, key=lambda r: r[1])
        if [r[0] for r in by_orig] == sorted(r[0] for r in by_orig) and not every:
            continue
        nf = os.path.join(namesdir, unit.split('.')[0] + '.names') if namesdir else None
        r = solve_unit(build, pairs_file, unit, nf, rng, verbose=None, lay=lay)
        r['nsubs'] = len(load_names(nf))
        out.append(r)
    print('%-18s %5s %6s %9s %9s %9s  %s' % ('unit', 'named', 'guards', 'now', 'named-now', 'named-new', 'counter states that give the original order'))
    full = at0 = 0
    for r in out:
        nn = r['named_new']
        if nn[0] != nn[1]:
            verdict = 'NAMES MISSING'
        elif not r['guards']:
            verdict = 'SOLVED by names (no guard)'
        elif r['uniform']:
            verdict = 'shift ' + ' '.join('%+d' % d for d in r['uniform'][:8]) + ' (chance %.0f%%)' % (100.0 * len(r['uniform']) / r['span'])
        elif r['step']:
            verdict = 'per-guard shifts only (%d solutions)' % r['step']
        else:
            verdict = 'NO counter state in range'
        if nn[0] == nn[1] and (not r['guards'] or r['uniform'] or r['step']):
            full += 1
        if nn[0] == nn[1] and (not r['guards'] or 0 in r['uniform']):
            verdict = 'IN ORDER as is (+0); ' + verdict
            at0 += 1
        print('%-18s %5d %6d %4d/%-4d %4d/%-4d %4d/%-4d  %s' % (
            r['unit'].split('.')[0], r['named'], r['guards'], r['cur'][0], r['cur'][1], r['named_cur'][0], r['named_cur'][1], nn[0], nn[1], verdict))
    print('%d units %s; %d reproducible with the given names and a counter state; %d in the original order with no counter change' % (len(out), 'checked' if every else 'out of order', full, at0))
    return out


def globals_check(argv):
    """`globals BUILD [--rename a=b,c=d] [--names FILE] [--units x.cpp,...] [-v]` (was tools/attic/globalorder.py, op187):
    does renaming file-scope / class-static variables change any unit's predicted .bss order (rule D10)?
    Per object: the walked block = the longest prefix of the .bss symbols (by our offset) whose buckets ascend
    (explicit `= 0` variables follow it in declaration order and do not depend on names). With the renames applied
    the block must stay in the same order with no new equal-bucket tie (a tie is decided by declaration order:
    flagged, not modelled). Exit 1 when any unit's predicted order changes."""
    build = argv[0] if argv and not argv[0].startswith('-') else 'build'
    subs = {}
    if '--names' in argv:
        subs.update(load_names(argv[argv.index('--names') + 1]))
    if '--rename' in argv:
        for pair in argv[argv.index('--rename') + 1].split(','):
            a, b = pair.split('=', 1)
            subs[a.strip()] = b.strip()
    units = set(argv[argv.index('--units') + 1].split(',')) if '--units' in argv else None
    verbose = '-v' in argv
    changed = checked = 0
    for p in find_objs(build):
        unit = os.path.basename(p).replace('.cpp.obj', '.cpp').replace('.c.obj', '.c').replace('.obj', '.cpp')
        if units and unit not in units:
            continue
        syms = [(o, k, n) for s, o, k, n, f in obj_symbols(p, globals_too=True) if s == '.bss']
        if subs and not any(n in subs or any(a + '@' in k for a in subs) for o, k, n in syms):
            continue
        items, seen = [], set()
        for o, k, n in sorted(syms):
            if o not in seen:
                seen.add(o)
                items.append((o, k, n))
        walk = items[:1]
        for it in items[1:]:
            if bucket(it[1]) < bucket(walk[-1][1]):
                break
            walk.append(it)
        tail = items[len(walk):]
        new = []
        for o, k, n in walk:
            k2 = (rekey(k, subs)[0] if k.startswith('?') else subs.get(k, k)) if subs else k
            new.append((o, bucket(k), bucket(k2), n, subs.get(n, n)))
        checked += 1
        bad = []
        for a, b in zip(new, new[1:]):
            if a[2] > b[2]:
                bad.append('ORDER %s(%03x) now after %s(%03x)' % (a[4], a[2], b[4], b[2]))
            elif a[2] == b[2] and a[1] != b[1]:
                bad.append('TIE %s / %s at %03x (declaration order decides)' % (a[4], b[4], a[2]))
        renamed_tail = [n for o, k, n in tail if n in subs]
        changed += bool(bad)
        print('%-24s .bss walked %3d, tail %2d: %s%s' % (
            unit, len(walk), len(tail), 'CHANGES' if bad else 'order unchanged',
            ('  (renamed tail vars, name-independent: %s)' % ','.join(renamed_tail)) if renamed_tail else ''))
        for ln in bad:
            print('    ' + ln)
        if verbose:
            for o, b0, b1, n0, n1 in new:
                print('    %6x %03x -> %03x %s%s' % (o, b0, b1, n0, (' -> ' + n1) if n1 != n0 else ''))
    print('%d unit(s) checked, %d with a changed predicted .bss order' % (checked, changed))
    return 1 if changed else 0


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
    elif mode == 'types':
        return types_test(argv[1], argv[2], argv[3], argv[4:], verbose='-v' in argv)
    elif mode == 'counter':
        for p_ in argv[1:]:
            if not p_.startswith('-'):
                report_counter(p_)
    elif mode in ('solve', 'solveall'):
        rng = None
        if '--range' in argv:
            a, b = argv[argv.index('--range') + 1].split(':')
            rng = (int(a), int(b))
        if mode == 'solveall':
            nd = argv[argv.index('--namesdir') + 1] if '--namesdir' in argv else None
            solve_all(argv[1], argv[2], nd, rng, every='--every' in argv)
        else:
            nf = argv[argv.index('--names') + 1] if '--names' in argv else None
            solve_unit(argv[1], argv[2], argv[3], nf, rng, verbose='-v' in argv)
    elif mode == 'window':
        # window <key template with {}> <lo> <hi> NAME...: names whose key bucket lies strictly between lo and hi
        # (hex). Use it to pick a placeholder type / global name for a static that must sit between two neighbours
        # (fls1, FLS-PAIRING): e.g. `window "?WhorlPoints@?9??Render@cWeaponNemesis@@UAEXXZ@4U{}@@A" 05b 103 sWhorlPoints`
        # or `window "{}" 26e 2b4 g_vortexState0TintB` for a plain global (bare identifier key).
        tpl, lo, hi = argv[1], int(argv[2], 16), int(argv[3], 16)
        for n in argv[4:]:
            b = bucket(tpl.replace('{}', n))
            print('%03x  %s  %s' % (b, 'FITS' if lo < b < hi else '-   ', n))
    elif mode == 'globals':
        return globals_check(argv[1:])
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
