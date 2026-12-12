"""Check candidate ORIGINAL names of .bss variables against the original exe's .bss order (nm1, 2026-11-16).

Background (notes/vc6_numbering.md section 7, tools/staticorder.py): VC6 c1xx lays a unit's uninitialised
variables out by walking its global symbol hash table, bucket 0 -> 1023 (same bucket: later-declared first);
explicit `= 0` variables follow in declaration order. The bucket of a plain file-scope variable is a hash of its
bare identifier; function-local statics, `$S<n>` guards and class-static members hash their decorated name.
So in the ORIGINAL exe, the buckets of a unit's walked .bss symbols are non-decreasing in address order, and a
symbol's original name must hash into the interval left by its neighbours whose names are known (anchors).

Data: our build's .obj symbol tables (.bss only), each mapped to the original address by its `// GLOBAL:`
annotation or by tools/staticpairs.py (LR2_STATICPAIRS_DUMP file). Symbols with no original address are ignored.

usage:
  python tools/namecheck.py measure [BUILD] [PAIRS] [--anchors FILE]
        per-unit statistics: walked symbols, anchors, interval widths (Phase 1 numbers)
  python tools/namecheck.py show ORIGADDR [BUILD] [PAIRS] [--anchors FILE]
        the unit around a symbol: every symbol in original order with key, bucket, anchor flag
  python tools/namecheck.py check ORIGADDR CAND [CAND ...] [--anchors FILE] [--also ADDR=NAME ...]
        does each candidate fit? CAND is a bare identifier for a plain global, or a full decorated key
        (starting with '?') for statics / class members; a bare name for a local static or class member is
        substituted into the symbol's current decorated key (same function, type)
  python tools/namecheck.py hash KEY [KEY ...]
  python tools/namecheck.py header
        the header-defined statics every original unit has (2 pi, "noname", 1/half, 1/quarter): their address
        order per unit and a statistical estimate of each one's bucket (soft anchors; see notes/name_recovery.md)
CAVEAT: a candidate substituted into a decorated key keeps OUR function name, signature and type names; a FIT
is only meaningful if those are the original's too. Count every candidate you try (confidence = tries x
width/1024 must stay small).
ANCHORS file (default notes/name_anchors.txt): lines `0xORIG key-or-name  # comment`; a bare name for a
static is substituted into its current key. Names listed there are treated as the original's.
Defaults: BUILD=build, PAIRS=build/staticpairs_all.txt (write it with
  LR2_RECCMP_ALWAYS=1 LR2_STATICPAIRS_DUMP=$PWD/build/staticpairs_all.txt tools/cmp.sh).
"""
import os
import builddir
import re
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import staticorder as so  # noqa: E402
from lr2ann import scan  # noqa: E402

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PLACEHOLDER = re.compile(r'unk|0x[0-9a-fA-F]{5,}|^s_[0-9a-f]{6}$|_[0-9a-f]{6,}|FUN_|VTable|LAB_|DAT_', re.I)


def annotations():
    """{(src basename, identifier): orig addr} for // GLOBAL: annotations in src/."""
    res = {}
    byid = defaultdict(set)
    for p, n, kind, addr, rest in scan([os.path.join(HERE, 'src')]):
        if kind != 'GLOBAL':
            continue
        with open(p, encoding='latin-1') as f:
            lines = f.read().splitlines()
        for ln in lines[n:n + 6]:
            s = ln.strip()
            if not s or s.startswith('//'):
                continue
            s = re.sub(r'\s*(=|\(|\[|;|:).*$', '', s)
            m = re.search(r'([A-Za-z_][A-Za-z_0-9]*)\s*$', s)
            if m:
                res[(os.path.basename(p), m.group(1))] = addr
                byid[m.group(1)].add(addr)
            break
    uniq = {k: list(v)[0] for k, v in byid.items() if len(v) == 1}
    return res, uniq


def load(build=None, pairs_file=None):
    """{unit: [row]} row = dict(orig, our, key, name, func, kind) sorted by original address."""
    import pefile
    build = build or builddir.default()
    pairs_file = pairs_file or os.path.join(build, 'staticpairs_all.txt')
    if not os.path.exists(pairs_file):
        sys.exit('no %s: run LR2_RECCMP_ALWAYS=1 LR2_STATICPAIRS_DUMP=$PWD/%s tools/cmp.sh first' % (pairs_file, pairs_file))
    pe = pefile.PE(os.path.join(build, 'LEGORacers2.exe'), fast_load=True)
    secva = {i + 1: pe.OPTIONAL_HEADER.ImageBase + s.VirtualAddress for i, s in enumerate(pe.sections)}
    pdb = os.path.join(build, 'LEGORacers2.pdb')
    mods = {}
    for ln in so._cvdump(['-modules', pdb]).splitlines():
        m = re.match(r'^([0-9A-F]{4}) "(.*)"', ln)
        if m:
            mods[int(m.group(1), 16)] = os.path.basename(m.group(2))
    bss = defaultdict(list)
    for ln in so._cvdump(['-seccontrib', pdb]).splitlines():
        m = re.match(r'^\s+([0-9A-F]{4})\s+([0-9A-F]{4}):([0-9A-F]{8})\s+([0-9A-F]{8})\s+([0-9A-F]{8})', ln)
        if m and int(m.group(5), 16) & 0x80:
            bss[mods.get(int(m.group(1), 16))].append(secva[int(m.group(2), 16)] + int(m.group(3), 16))
    our2orig = {}
    for ln in open(pairs_file):
        o, r, k = ln.split()
        our2orig[int(r, 16)] = int(o, 16)
    ann, uniq = annotations()
    res = {}
    for p in so.find_objs(build):
        obj = os.path.basename(p)
        base = bss.get(obj)
        if not base or len(base) != 1:
            continue
        src = obj[:-4]
        if src.startswith('stubs'):  # generated / hand stubs hold other units' globals: wrong unit
            continue
        rows = []
        for s, o, k, n, f in so.obj_symbols(p, globals_too=True):
            if s != '.bss':
                continue
            our = base[0] + o
            orig = our2orig.get(our) or ann.get((src, n)) or (uniq.get(n) if f == '' else None)
            if orig is None or orig < ORIG_BSS:  # paired to initialised data in the original: not walked
                continue
            kind = 'guard' if n.startswith('$S') else ('global' if f == '' else
                                                     ('local' if LOCALRE.match(k) else 'cstatic'))
            rows.append(dict(orig=orig, our=our, key=k, name=n, func=f, kind=kind, unit=src))
        if rows:
            seen = {}
            for r in sorted(rows, key=lambda r: r['orig']):
                seen.setdefault(r['orig'], r)
            res[src] = sorted(seen.values(), key=lambda r: r['orig'])
    return res


LOCALRE = so.LOCAL_RE
ORIG_BSS = 0x554000  # original .data: raw data ends here, the uninitialised part starts


def load_anchors(path):
    """{orig: key-or-name}"""
    a = {}
    if path and os.path.exists(path):
        for ln in open(path, encoding='utf-8'):
            ln = ln.split('#')[0].strip()
            if ln:
                addr, name = ln.split()[:2]
                a[int(addr, 16)] = name
    return a


def key_for(row, cand):
    """Hash key of row's symbol under a candidate name."""
    if cand.startswith('?'):
        return cand
    if row['kind'] == 'global':
        return cand
    return so.renamed(row['key'], row['name'], cand)


def apply_anchors(units, anchors):
    for rows in units.values():
        for r in rows:
            r['anchor'] = False
            if r['orig'] in anchors:
                r['akey'] = key_for(r, anchors[r['orig']])
                r['anchor'] = True


def interval(rows, i):
    """Allowed bucket interval [lo, hi] for rows[i] from the anchors before / after it (walked block only).
    A symbol may also be in the explicit '= 0' tail; that is not modelled here (reported separately)."""
    lo = max([so.bucket(r['akey']) for r in rows[:i] if r.get('anchor')] + [0])
    hi = min([so.bucket(r['akey']) for r in rows[i + 1:] if r.get('anchor')] + [0x3ff])
    return lo, hi


def measure(units):
    tot = defaultdict(int)
    sizes = []
    widths = []
    expected = []
    print('%-26s %5s %6s %6s %6s %6s %7s' % ('unit', 'syms', 'global', 'local', 'guard', 'anchor', 'medW'))
    for u, rows in sorted(units.items()):
        n = len(rows)
        kinds = defaultdict(int)
        for r in rows:
            kinds[r['kind']] += 1
            tot[r['kind']] += 1
        na = sum(1 for r in rows if r.get('anchor'))
        tot['anchor'] += na
        ws = []
        for i, r in enumerate(rows):
            if r.get('anchor'):
                continue
            lo, hi = interval(rows, i)
            ws.append(max(0, hi - lo + 1))
        widths += ws
        sizes.append(n)
        # expected leave-one-out width if all neighbours were known: two gaps of ~1024/(n+1)
        expected += [min(1024, 2 * 1024 / (n + 1))] * n
        ws.sort()
        print('%-26s %5d %6d %6d %6d %6d %7s' % (u, n, kinds['global'] + kinds['cstatic'], kinds['local'], kinds['guard'],
                                                 na, ws[len(ws) // 2] if ws else '-'))
    print()
    print('units %d, symbols %d (global %d, class-static %d, local %d, guard %d), anchors %d' % (
        len(units), sum(sizes), tot['global'], tot['cstatic'], tot['local'], tot['guard'], tot['anchor']))
    widths.sort()
    if widths:
        q = lambda a, f: a[min(len(a) - 1, int(len(a) * f))]
        print('current interval widths (unknowns): min %d  p10 %d  median %d  p90 %d  max %d  ->  mean FP rate %.2f' % (
            widths[0], q(widths, .1), q(widths, .5), q(widths, .9), widths[-1], sum(widths) / len(widths) / 1024))
    expected.sort()
    q = lambda a, f: a[min(len(a) - 1, int(len(a) * f))]
    print('best case (every neighbour known), per-symbol width ~2*1024/(n+1): p10 %d  median %d  p90 %d  -> mean FP %.2f' % (
        q(expected, .1), q(expected, .5), q(expected, .9), sum(expected) / len(expected) / 1024))
    hist = defaultdict(int)
    for n in sizes:
        hist[min(n, 50) // 5 * 5] += 1
    print('unit size histogram (walked symbols, bin of 5):', ' '.join('%d-%d:%d' % (k, k + 4, v) for k, v in sorted(hist.items())))


def our_order_violations(units):
    """Adjacent pairs (in ORIGINAL address order) whose CURRENT keys hash out of order: at least one of the two
    names (or function names / signatures in decorated keys) differs from the original, or the later one is in
    the '= 0' tail."""
    out = []
    for u, rows in sorted(units.items()):
        for a, b in zip(rows, rows[1:]):
            if so.bucket(a['key']) > so.bucket(b['key']):
                out.append((u, a, b))
    return out


def show(units, addr):
    for u, rows in units.items():
        if any(r['orig'] == addr for r in rows):
            print('unit', u)
            for i, r in enumerate(rows):
                lo, hi = interval(rows, i)
                print('  %x %-7s %s %03x [%03x,%03x] %-28s %s' % (
                    r['orig'], r['kind'], 'A' if r.get('anchor') else ' ', so.bucket(r.get('akey', r['key'])), lo, hi,
                    r['name'], r['func'].split('@')[0] if r['func'] else ''))
            return
    print('no paired .bss symbol at %x' % addr)


def check(units, addr, cands):
    for u, rows in units.items():
        for i, r in enumerate(rows):
            if r['orig'] != addr:
                continue
            lo, hi = interval(rows, i)
            print('%x %s (%s in %s): interval [%03x,%03x] width %d' % (addr, r['name'], r['kind'], u, lo, hi, hi - lo + 1))
            if hi - lo + 1 >= 512:
                print('  WARNING: interval wider than half the table - a FIT here carries (almost) no information')
            if r['kind'] != 'global':
                print('  NOTE: bare candidates are substituted into OUR decorated key (our function name/signature/type)')
            ok = 0
            for c in cands:
                b = so.bucket(key_for(r, c))
                fit = lo <= b <= hi
                ok += fit
                print('  %-40s %03x %s' % (c, b, 'FITS' if fit else '-'))
            return ok
    print('no paired .bss symbol at %x' % addr)
    return 0


sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lr2paths
EXE = lr2paths.EXE


def header_statics(exe=EXE):
    """Per ORIGINAL unit (delimited by the 2-pi initialiser every unit starts with): .bss addresses of the
    header-defined file statics every unit gets its own copy of. T = 2*pi (maths header, all 276 units),
    N = the "noname" sName24, A = 1/half, B = 1/quarter (game header). Their NAMES are unknown but the same in
    every unit, so their buckets are fixed unknowns. Returns (units {k: {'T': addr, ...}}, sorted T init addrs)."""
    import bisect
    import struct
    import pefile
    pe = pefile.PE(exe, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase
    t = [s for s in pe.sections if s.Name.startswith(b'.text')][0]
    tb = t.get_data()
    tva = ib + t.VirtualAddress

    def f32(va):
        try:
            b = pe.get_data(va - ib, 4)
        except Exception:
            b = b''
        return struct.unpack('<f', b if len(b) == 4 else b'\0\0\0\0')[0]
    u32 = lambda o: struct.unpack_from('<I', tb, o)[0]
    T = [(tva + m.start(), u32(m.start() + 10)) for m in re.finditer(rb'\xd9\x05....\xdc\xc0\xd9\x1d....\xc3', tb, re.S)]
    tadr = [a for a, g in T]
    unit_of = lambda a: bisect.bisect_right(tadr, a) - 1
    units = defaultdict(dict)
    for k, (a, g) in enumerate(T):
        units[k]['T'] = g
    for m in re.finditer(rb'\x68\x24\xdf\x53\x00\xb9....\xe8....\xc3', tb, re.S):  # push "noname"; mov ecx, g
        units[unit_of(tva + m.start())].setdefault('N', u32(m.start() + 6))
    for m in re.finditer(rb'\xd9\x05....\xd8\x35....\xd9\x1d....\xc3', tb, re.S):  # fld 1; fdiv [d]; fstp [g]
        v = f32(u32(m.start() + 8))
        lab = {0.5: 'A', 0.25: 'B'}.get(v)
        if lab:
            units[unit_of(tva + m.start())].setdefault(lab, u32(m.start() + 14))
    return dict(units), tadr


def header_report(ours):
    """Order patterns of the header statics, and each one's bucket estimated from the share of paired
    unit-specific symbols that lie before it (uniform-hash assumption; the '= 0' tail biases it LOW)."""
    import bisect
    units, tadr = header_statics()
    pat = defaultdict(int)
    for h in units.values():
        pat[''.join(x for x, _ in sorted(h.items(), key=lambda kv: kv[1]))] += 1
    print('header-static address order per unit:', dict(pat))
    fun_by_src = defaultdict(list)
    for p, n, kind, addr, rest in scan([os.path.join(HERE, 'src')]):
        if kind in ('FUNCTION', 'STUB') and p.endswith('.cpp'):
            fun_by_src[os.path.basename(p)].append(addr)
    rows_by_unit = defaultdict(list)
    for src, rows in ours.items():
        ks = defaultdict(int)
        for a in fun_by_src.get(src, []):
            if a >= tadr[0]:
                ks[bisect.bisect_right(tadr, a) - 1] += 1
        if ks and not src.startswith('stubs'):
            rows_by_unit[max(ks, key=ks.get)] += rows
    for X in 'ABTN':
        bef = aft = 0
        for k, h in units.items():
            if X in h:
                for r in rows_by_unit.get(k, []):
                    if r['orig'] not in h.values():
                        bef += r['orig'] < h[X]
                        aft += r['orig'] > h[X]
        n = bef + aft
        if n:
            p = bef / n
            print('%s: %d unit symbols before, %d after -> bucket >= ~%d (1 sd %d)' % (X, bef, aft, p * 1024, (p * (1 - p) / n) ** .5 * 1024))


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    anchors_file = os.path.join(os.environ.get('LR2_SHARED', HERE), 'notes', 'name_anchors.txt')
    if '--anchors' in argv:
        i = argv.index('--anchors')
        anchors_file = argv[i + 1]
        del argv[i:i + 2]
    also = {}
    while '--also' in argv:
        i = argv.index('--also')
        a, n = argv[i + 1].split('=')
        also[int(a, 16)] = n
        del argv[i:i + 2]
    mode = argv[0]
    if mode == 'hash':
        for k in argv[1:]:
            print('%03x %s' % (so.bucket(k), k))
        return 0
    anchors = load_anchors(anchors_file)
    anchors.update(also)
    if mode == 'measure':
        build = argv[1] if len(argv) > 1 else builddir.default()
        units = load(build, argv[2] if len(argv) > 2 else None)
        apply_anchors(units, anchors)
        measure(units)
        v = our_order_violations(units)
        print('adjacent pairs out of hash order under OUR current names: %d of %d' % (
            len(v), sum(max(0, len(r) - 1) for r in units.values())))
    elif mode == 'header':
        header_report(load())
    elif mode == 'show':
        units = load(argv[2] if len(argv) > 2 else builddir.default(), argv[3] if len(argv) > 3 else None)
        apply_anchors(units, anchors)
        show(units, int(argv[1], 16))
    elif mode == 'check':
        units = load()
        apply_anchors(units, anchors)
        check(units, int(argv[1], 16), argv[2:])
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
