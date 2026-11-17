"""Pair compiler-generated functions that have no source line (installed after tools/staticpairs.py by the same
hook; notes/nosource_inventory.md).

What: the dynamic initialisers of global objects and the functions the compiler hangs on them. Per unit the original
has (a) a table entry (`call init ; jmp registrar`, 10 bytes) that the CRT calls, (b) `init` (constructs the object),
(c) `registrar` (`push teardown ; call atexit ; pop ecx ; ret`) and (d) `teardown` (destroys the object). Entries that
need no registrar point straight at the initialiser. They are reached only from the CRT initialiser table, so no
annotation can name them; ours carry the PDB name `$E<n>` (one name in many units), so reccmp cannot pair them by name.
Also: scalar/vector deleting destructors and adjustor thunks, whose PDB names (`??_G...`) have no original partner
unless the class is annotated by hand.
How: candidates of both sides that are still unmatched are reduced to a shape key (mnemonics, operand shapes, small
immediates; addresses, branch targets masked) and aligned in address order (difflib). A pair is kept when the shapes
are equal and its position agrees with the neighbouring already-matched functions (so a unit we have not written can
not donate its initialisers to the next unit). Pairs become ordinary matched functions, scored by reccmp itself.
Everything is derived on every run; nothing is committed. LR2_NOINITPAIRS=1 turns it off, LR2_INITPAIRS_VERBOSE=1 logs.
"""
import bisect
import csv
import difflib
import os
import re
import struct
import sys

GAME_END = 0x519E90
DELETING = re.compile(rb'\xf6\x44\x24\x08\x01\x74.\x56\xe8....\x83\xc4\x04', re.S)
ADJUSTOR = re.compile(rb'^(\x83[\xe9\xc1].|\x81[\xe9\xc1]....|\x8b\x4c\x24\x04(\x83[\xe9\xc1].|\x81[\xe9\xc1]....)\x89\x4c\x24\x04)\xe9....$',
                      re.S)


def _log(msg):
    if os.environ.get('LR2_INITPAIRS_VERBOSE'):
        sys.stderr.write('initpairs: %s\n' % msg)


def _ghidra_sizes():
    shared = os.environ.get('LR2_SHARED') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    p = os.path.join(shared, 'ghidra_out2', 'functions.csv')
    if not os.path.exists(p):
        return None
    out = {}
    for r in csv.DictReader(open(p)):
        a = int(r['address'], 16)
        if 0x401000 <= a < GAME_END and r['thunk'] != 'true':
            out[a] = int(r['size'])
    return out


def orig_groups(orig_bin, sizes):
    """-> {'init': set(addr), 'dtor': set(addr), 'adjustor': set(addr)} of original functions by byte pattern"""
    code = {}
    for r in orig_bin.get_code_regions():
        code[r.range.start] = orig_bin.read(r.range.start, len(r.range))
    base0 = min(code)
    text = code[base0]
    texts = (base0, text)

    def rd(a, n):
        o = a - texts[0]
        return text[o:o + n] if 0 <= o < len(text) else b''

    ents = set()
    for m in re.finditer(rb'\x68(....)\x68(....)\xe8', text, re.S):
        end, beg = struct.unpack('<II', m.group(1) + m.group(2))
        if 0x530000 <= beg < end <= 0x700000 and (end - beg) % 4 == 0 and end - beg >= 16:
            for a in range(beg, end, 4):
                try:
                    v = struct.unpack('<I', orig_bin.read(a, 4))[0]
                except Exception:
                    continue
                if 0x401000 <= v < GAME_END:
                    ents.add(v)
    init = set()
    for v in ents:
        b = rd(v, 10)
        if len(b) == 10 and b[0] == 0xe8 and b[5] == 0xe9:       # per-unit wrapper: call init ; jmp registrar
            ini = (v + 5 + struct.unpack('<i', b[1:5])[0]) & 0xffffffff
            reg = (v + 10 + struct.unpack('<i', b[6:10])[0]) & 0xffffffff
            init.update((v, ini, reg))
            r = rd(reg, 12)
            if len(r) == 12 and r[0] == 0x68 and r[5] == 0xe8 and r[10:12] == b'\x59\xc3':
                td = struct.unpack('<I', r[1:5])[0]
                if td in sizes:
                    init.add(td)
        else:
            t = v
            if b[:1] == b'\xe9':                                 # incremental-link thunk -> the real initialiser
                t = (v + 5 + struct.unpack('<i', b[1:5])[0]) & 0xffffffff
            init.add(t)
    dtor, adj = set(), set()
    for a, n in sizes.items():
        b = rd(a, n)
        if n <= 14 and ADJUSTOR.match(b):
            adj.add(a)
        elif 20 <= n <= 80 and DELETING.search(b) and b'\xc2\x04\x00' in b[-6:]:
            dtor.add(a)
    init = {a for a in init if a in sizes}
    return {'init': init, 'dtor': dtor - init, 'adjustor': adj - init}


def run(cmp, decode):
    """cmp: finished Compare; decode(binf, img, addr, size) -> [(key, addrs)] as in staticpairs.run"""
    from reccmp.types import EntityType, ImageId

    db = cmp._db
    sizes = _ghidra_sizes()
    if not sizes:
        _log('no Ghidra function list, skipped')
        return
    groups = orig_groups(cmp.orig_bin, sizes)
    _log('orig candidates: %s' % {k: len(v) for k, v in groups.items()})

    def func_key(binf, img, addr, size):
        ins = decode(binf, img, addr, size)
        return tuple(k for k, _ in ins)

    # anchors: matched function pairs (orig, recomp) used to check the position of a candidate pair
    anchors = sorted((m.recomp_addr, m.orig_addr) for m in db.get_functions()
                     if m.recomp_addr and m.orig_addr and 0x401000 <= m.orig_addr < GAME_END)
    # keep the longest chain that is increasing in both images: a function placed differently by the link (or a
    # wrongly paired one) must not make the window of its neighbours empty
    tails, idx, prev = [], [], [-1] * len(anchors)
    for i, (_, oa) in enumerate(anchors):
        k = bisect.bisect_left([anchors[t][1] for t in tails], oa)
        if k == len(tails):
            tails.append(i)
        else:
            tails[k] = i
        prev[i] = tails[k - 1] if k else -1
    chain, i = [], tails[-1] if tails else -1
    while i >= 0:
        chain.append(i)
        i = prev[i]
    anchors = [anchors[i] for i in reversed(chain)]
    a_rec = [a for a, _ in anchors]
    _log('anchors %d, orig-order inversions %d' % (len(anchors), sum(1 for i in range(1, len(anchors)) if anchors[i][1] < anchors[i - 1][1])))

    def window(r):
        i = bisect.bisect_left(a_rec, r)
        lo = anchors[i - 1][1] if i > 0 else 0x401000
        hi = anchors[i][1] if i < len(anchors) else GAME_END
        return lo, hi

    recomp = []
    for e in db.unmatched(ImageId.RECOMP):
        if e.entity_type != EntityType.FUNCTION:
            continue
        a = e.recomp_addr
        sz = e.any_size(ImageId.RECOMP)
        if a is None or not sz or sz > 4096:
            continue
        nm = e.get('symbol') or e.name or ''
        recomp.append((a, sz, nm))
    recomp.sort()
    _log('unmatched recomp functions: %d' % len(recomp))
    if os.environ.get('LR2_INITPAIRS_DUMP'):
        with open(os.environ['LR2_INITPAIRS_DUMP'], 'w') as f:
            for a, sz, nm in recomp:
                f.write('%x %d %s\n' % (a, sz, nm))

    orig_all = set()
    for g in groups.values():
        orig_all |= g
    ometa = {}
    for a in sorted(orig_all):
        eo = db.get(ImageId.ORIG, a, exact=True)
        if eo is not None and eo.matched:
            continue
        ometa[a] = func_key(cmp.orig_bin, ImageId.ORIG, a, sizes[a])
    rmeta = [(a, sz, nm, func_key(cmp.recomp_bin, ImageId.RECOMP, a, sz)) for a, sz, nm in recomp]
    ol = sorted(ometa)
    rmeta = [m for m in rmeta if m[3] != (('jmp', 'T'),)]       # incremental-link thunks: not functions of ours
    rl = [m[0] for m in rmeta]
    pairs = []
    used_o, used_r = set(), set()
    skipped = 0
    # per gap between two consecutive matched functions: align that gap's candidates only (a unit of ours that the
    # original lacks, or the reverse, can then not shift the pairing of another unit)
    bounds = [(0, 0x401000, 0, GAME_END * 2)]
    for i in range(len(anchors) + 1):
        rlo = a_rec[i - 1] if i > 0 else 0
        rhi = a_rec[i] if i < len(anchors) else 1 << 32
        olo = anchors[i - 1][1] if i > 0 else 0x401000
        ohi = anchors[i][1] if i < len(anchors) else GAME_END
        if olo >= ohi:
            skipped += 1
            continue
        j1, j2 = bisect.bisect_right(rl, rlo), bisect.bisect_left(rl, rhi)
        i1, i2 = bisect.bisect_right(ol, olo), bisect.bisect_left(ol, ohi)
        if j1 >= j2 or i1 >= i2:
            continue
        ok = [ometa[a] for a in ol[i1:i2]]
        rk = [rmeta[j][3] for j in range(j1, j2)]
        sm = difflib.SequenceMatcher(None, ok, rk, autojunk=False)
        for tag, a1, a2, b1, b2 in sm.get_opcodes():
            if tag != 'equal':
                continue
            for d in range(a2 - a1):
                o = ol[i1 + a1 + d]
                r, rsz, nm, _ = rmeta[j1 + b1 + d]
                if o in used_o or r in used_r:
                    continue
                used_o.add(o)
                used_r.add(r)
                pairs.append((o, r, rsz, nm))
    off = skipped

    _log('aligned %d, gaps skipped (anchor inversion) %d' % (len(pairs), off))
    kinds = {}
    if os.environ.get('LR2_INITPAIRS_UNPAIRED'):
        kk = {a: k for k, g in groups.items() for a in g}
        with open(os.environ['LR2_INITPAIRS_UNPAIRED'], 'w') as f:
            for a in ol:
                if a not in used_o:
                    f.write('%x %d %s' % (a, sizes[a], kk[a]) + chr(10))
    for k, g in groups.items():
        for a in g:
            kinds[a] = k
    stat = {}
    with db.batch() as batch:
        for o, r, rsz, nm in pairs:
            name = 'ip_%s_%x' % (kinds.get(o, 'gen'), o)
            batch.set(ImageId.ORIG, o, name=name, type=EntityType.FUNCTION, size=sizes[o])
            batch.set(ImageId.RECOMP, r, name=name, type=EntityType.FUNCTION, size=rsz)
            batch.match(o, r)
            stat[kinds.get(o, 'gen')] = stat.get(kinds.get(o, 'gen'), 0) + 1
    if pairs:
        _log('first pair name seen from orig: %r, recomp: %r' % (db.get(ImageId.ORIG, pairs[0][0], exact=True).name, db.get(ImageId.RECOMP, pairs[0][1], exact=True).name))
    _log('paired %s of %s candidates' % (stat, {k: len(v) for k, v in groups.items()}))
