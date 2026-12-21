"""Pair the anonymous "function-local static" operands of matched functions (installed into reccmp by
tools/pysite/sitecustomize.py; notes/tooling.md "Static pairing", rule D8).

Problem: some operands have a name in neither image or only on our side, so reccmp prints raw addresses (or
names that differ) although the code is the same:
  * class-typed / POD function-local statics: no symbol at all in our PDB;
  * the atexit thunks `$E<n>` registered after such a static is constructed: one PDB name in many units, so
    reccmp cannot give the original's thunk an exact partner;
  * the hidden init guard bytes `$S<n>`: named in our PDB, raw in the original;
  * one bound of a CRT initialiser table (`___xc_a`, op269): annotating both bounds makes reccmp add every table entry
    as a function row, so one bound stays unannotated and is named here, after that analysis, if the tables agree.
How: after Compare.run() has paired everything it can, walk every matched function pair, disassemble both
(capstone), align the instructions whose shape is identical (operands that are addresses are ignored for the
alignment) and read the address operands of each aligned pair. A pair (orig address, our address) is
recorded when our address is one of the three kinds above and not yet matched; the pairs are kept only if
they are 1:1 over the whole program. Both addresses then get one shared entity (name 's_<orig addr>' for a
static, our PDB name for a guard / thunk) and are matched, so the diff shows the same name on both sides.
The same hook gives reccmp the size of functions compiled without debug information (the DirectShow base classes,
cmake/lr2_libs.cmake): their only size in the PDB is the COMDAT's, which ends in the padding to 16 bytes (trim_padding).
Everything is derived from the current build on every reccmp run: nothing is generated, committed or stale.
Disable with LR2_NOSTATICPAIRS=1; LR2_STATICPAIRS_VERBOSE=1 prints the statistics.
"""
import os
import re
import struct
import sys
from collections import defaultdict


def _outpath(name):
    # Side files belong next to reccmp.json: cmp.sh runs reccmp from its build dir (has reccmp-build.yml), but diff.sh /
    # fscore style runs start in the worktree root, where they used to leave an untracked file; use <root>/build then.
    here = os.getcwd()
    if os.path.exists(os.path.join(here, 'reccmp-build.yml')):
        return os.path.join(here, name)
    d = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'build')
    os.makedirs(d, exist_ok=True)
    return os.path.join(d, name)


_CRT_BOUND_PAIRS = (('___xi_a', '___xi_z'), ('___xc_a', '___xc_z'), ('___xp_a', '___xp_z'), ('___xt_a', '___xt_z'))
CRT_OTHER_BOUND = {a: b for p_ in _CRT_BOUND_PAIRS for a, b in (p_, p_[::-1])}


def crt_entry_targets(addr, code):
    """The functions a table entry stands for: the targets of a `jmp init` or `call init ; jmp registrar` thunk (the
    thunks themselves have no match), else the entry itself. code: the first 10 bytes at addr."""
    if code[:1] == b'\xe9':
        return (addr + 5 + struct.unpack_from('<i', code, 1)[0],)
    if code[:1] == b'\xe8' and code[5:6] == b'\xe9':
        return (addr + 5 + struct.unpack_from('<i', code, 1)[0], addr + 10 + struct.unpack_from('<i', code, 6)[0])
    return (addr,)


def crt_tables_agree(otab, rtab, targets_o, targets_r, partner_o, partner_r):
    """otab / rtab: the dwords of one CRT function table in the original / in ours. targets_o / targets_r(entry) -> the
    functions behind it (crt_entry_targets). partner_o(addr) -> our address the
    original function is matched to, partner_r the reverse (None = unmatched). True when the tables have the same length,
    the same null slots and thunk kinds, and no function behind an entry is matched to anything but the one behind the entry
    at the same index (at least one is matched). Unmatched functions are no evidence either way."""
    if not otab or len(otab) != len(rtab):
        return False
    agree = 0
    for o, r in zip(otab, rtab):
        if (o == 0) != (r == 0):
            return False
        if o == 0:
            continue
        to, tr = targets_o(o), targets_r(r)
        if len(to) != len(tr):
            return False
        for fo, fr in zip(to, tr):
            po, pr_ = partner_o(fo), partner_r(fr)
            if po is None and pr_ is None:
                continue
            if po != fr or pr_ != fo:
                return False
            agree += 1
    return agree > 0


def _log(msg):
    if os.environ.get('LR2_STATICPAIRS_VERBOSE'):
        sys.stderr.write('staticpairs: %s\n' % msg)


def _sanity(db, pairs, width, EntityType, ImageId):
    """Drop 'static' pairs whose implied object extents are inconsistent (they inflate scores and, through
    tools/hook_gen.py, redirect runtime references into the wrong original object: the s_576e84 pair that
    crashed the hooked race). A pair is dropped when
      I  its orig (or our) address lies strictly inside another named entity;
      O  its extent (widest access seen) overlaps the next pair's start on either side (extent overlap);
      R  the pairs' order disagrees between the two images within 0x40 bytes (orig a<b but ours b<a).
    Guards and thunks (PDB-named evidence) are never dropped. Returns the kept pairs; prints a report."""
    statics = [(o, r) for o, r, k in pairs if k in ('static', 'hdr')]
    hdrkind = {(o, r) for o, r, k in pairs if k == 'hdr'}  # byte-equal header statics: order evidence (R) does not apply
    why = defaultdict(list)
    swaps = []

    def ext(img, a):
        return width[img].get(a, 1)

    def inside(img, a):
        e = db.get(img, a, exact=False)
        if e is None:
            return None
        base = e.addr(img)
        sz = e.any_size(img)
        if sz and base < a < base + sz:
            return e.best_name() if hasattr(e, 'best_name') else str(e.name)
        return None

    for o, r in statics:
        e = inside(ImageId.ORIG, o)
        if e is not None:
            why[(o, r)].append('I orig inside %s' % e)
        e = inside(ImageId.RECOMP, r)
        if e is not None:
            why[(o, r)].append('I ours inside %s' % e)
    for img, idx in ((ImageId.ORIG, 0), (ImageId.RECOMP, 1)):
        srt = sorted(statics, key=lambda p: p[idx])
        for a, b in zip(srt, srt[1:]):
            # Same distance in both images: two fields of one object (a dword copy of a 4-byte struct overlaps
            # its byte stores at +1, sControllerState NullData in 0x4b8250, sm1): consistent, not an overlap.
            if b[0] - a[0] == b[1] - a[1]:
                continue
            if b[idx] < a[idx] + ext(img, a[idx]):
                m = 'O %s %x+%d overlaps %x' % ('orig' if idx == 0 else 'ours', a[idx], ext(img, a[idx]), b[idx])
                why[a].append(m)
                why[b].append(m)
    # R: within a cluster of pairs (orig neighbours < 0x40 apart) the order by orig address must be the order
    # by our address. Keep the longest consistent chain (longest increasing subsequence of our addresses) and
    # drop the pairs outside it that are inverted against a kept pair less than 0x40 away in both images.
    srt = sorted(statics)
    clusters, cur = [], []
    for p_ in srt:
        if cur and p_[0] - cur[-1][0] >= 0x40:
            clusters.append(cur)
            cur = []
        cur.append(p_)
    clusters.append(cur)
    for cl in clusters:
        n = len(cl)
        if n < 2:
            continue
        best, prev = [1] * n, [-1] * n
        for i in range(n):
            for j in range(i):
                if cl[j][1] < cl[i][1] and best[j] + 1 > best[i]:
                    best[i], prev[i] = best[j] + 1, j
        i = max(range(n), key=lambda k: best[k])
        keep = set()
        while i >= 0:
            keep.add(i)
            i = prev[i]
        out = [i for i in range(n) if i not in keep]
        for i in out:
            inv = [j for j in keep if (cl[j][0] < cl[i][0]) != (cl[j][1] < cl[i][1]) and abs(cl[j][1] - cl[i][1]) < 0x40]
            # Only a single outlier against >= 2 consistent pairs is evidence of a wrong pair (the inline desc
            # ctor storing its last field in another order: one field of a run of fields). Two or more pairs
            # out of the chain are a block of statics our link order put elsewhere (kept), and a lone swapped
            # pair is ambiguous (which of the two is wrong?): kept, counted.
            if cl[i] in hdrkind:
                continue
            if len(out) == 1 and len(inv) >= 2:
                why[cl[i]].append('R order inverted against %d consistent pairs (e.g. %x<->%x)' % (
                    len(inv), cl[inv[0]][0], cl[inv[0]][1]))
            elif inv:
                swaps.append(cl[i])
    only = os.environ.get('LR2_STATICPAIRS_SANITY_ONLY')  # debugging: 'I', 'O' or 'R' limits which checks drop
    if only:
        why = defaultdict(list, {k: v for k, v in why.items() if any(m[0] in only for m in v)})
    bad = set(why)
    lines = ['%x <-> %x: %s' % (o, r, '; '.join(sorted(set(w)))) for (o, r), w in sorted(why.items())]
    msg = 'staticpairs sanity: %d of %d static pairs dropped as inconsistent' % (len(bad), len(statics))
    msg += ' (%d reordered/swapped pairs kept)' % len(swaps)
    sys.stderr.write(msg + '\n')
    for ln in lines[:10]:
        sys.stderr.write('  ' + ln + '\n')
    if len(lines) > 10:
        sys.stderr.write('  ... %d more: full list in staticpairs_dropped.txt (next to reccmp.json)\n' % (len(lines) - 10))
    try:
        with open(_outpath('staticpairs_dropped.txt'), 'w') as f:
            f.write(msg + '\n' + '\n'.join(lines) + '\n')
    except OSError:
        pass
    return [p for p in pairs if (p[0], p[1]) not in bad]


def thunk_equal(md, obytes, oaddr, rbytes, raddr, is_addr, same_ref):
    """True when two atexit thunks are the same code once relocation is allowed for: the same instructions, byte for
    byte, except 4-byte address fields and branch targets, which must name the same thing on both sides
    (same_ref(orig, ours)). is_addr(side, value) says whether a value is an address (side 0 orig, 1 ours)."""
    if len(obytes) != len(rbytes):
        return False
    oi, ri = list(md.disasm(obytes, oaddr)), list(md.disasm(rbytes, raddr))
    if len(oi) != len(ri) or sum(i.size for i in oi) != len(obytes) or sum(i.size for i in ri) != len(rbytes):
        return False
    for o, r in zip(oi, ri):
        if o.size != r.size or o.mnemonic != r.mnemonic:
            return False
        ob, rb = bytearray(o.bytes), bytearray(r.bytes)
        branch = o.mnemonic.startswith('j') or o.mnemonic in ('call', 'loop', 'loope', 'loopne')
        if branch and o.imm_size:  # relative target: compare where it goes, not the displacement
            to, tr = int(o.op_str, 16), int(r.op_str, 16)
            inside = oaddr <= to < oaddr + len(obytes) or raddr <= tr < raddr + len(rbytes)
            if (to - oaddr != tr - raddr) if inside else not same_ref(to, tr):
                return False
            ob[o.imm_offset:o.imm_offset + o.imm_size] = rb[r.imm_offset:r.imm_offset + r.imm_size] = bytes(o.imm_size)
        fields = [(o.disp_offset, o.disp_size)] + ([] if branch else [(o.imm_offset, o.imm_size)])
        for off, size in fields:
            if size != 4:
                continue
            vo = int.from_bytes(ob[off:off + 4], 'little')
            vr = int.from_bytes(rb[off:off + 4], 'little')
            if is_addr(0, vo) or is_addr(1, vr):
                if not same_ref(vo, vr):
                    return False
                ob[off:off + 4] = rb[off:off + 4] = bytes(4)
        if ob != rb:
            return False
    return True


def run(cmp):
    """cmp: a finished reccmp.compare.core.Compare. Adds entities and matches to cmp._db."""
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    from capstone.x86 import X86_OP_MEM, X86_OP_IMM
    from reccmp.types import EntityType, ImageId
    import difflib

    db = cmp._db
    orig_bin, recomp_bin = cmp.orig_bin, cmp.recomp_bin
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True

    def ranges(binf):
        code = [r.range for r in binf.get_code_regions()]
        data = [r.range for r in binf.get_data_regions()]
        return code, data

    rng = {ImageId.ORIG: ranges(orig_bin), ImageId.RECOMP: ranges(recomp_bin)}
    width = {ImageId.ORIG: {}, ImageId.RECOMP: {}}  # address -> widest memory access seen at exactly that address

    def in_ranges(img, kind, v):
        return any(v in r for r in rng[img][kind])

    def decode(binf, img, addr, size):
        """-> list of (key, [address operands])"""
        out = []
        try:
            code = binf.read(addr, size)
        except Exception:
            return out
        for ins in md.disasm(code, addr):
            key = [ins.mnemonic]
            addrs = []
            is_branch = ins.mnemonic.startswith('j') or ins.mnemonic in ('call', 'loop', 'loope', 'loopne')
            for op in ins.operands:
                if op.type == X86_OP_MEM:
                    v = op.mem.disp & 0xffffffff
                    if op.mem.base == 0 and v >= 0x400000 and (in_ranges(img, 1, v) or in_ranges(img, 0, v)):
                        key.append(('m', op.mem.index, op.mem.scale, op.size))
                        addrs.append(v)
                        if op.mem.index == 0:  # an indexed access says nothing about the element width
                            width[img][v] = max(width[img].get(v, 1), op.size)
                    else:
                        key.append(('M', op.mem.base, op.mem.index, op.mem.scale, op.mem.disp if v < 0x400000 else 0, op.size))
                elif op.type == X86_OP_IMM:
                    v = op.imm & 0xffffffff
                    if is_branch:
                        key.append('T')
                    elif 0x400000 <= v < 0x800000 and (in_ranges(img, 1, v) or in_ranges(img, 0, v)):
                        key.append('A')
                        addrs.append(v)
                    else:
                        key.append(('i', v))
                else:
                    key.append(('r', op.type, getattr(op, 'reg', 0)))
            out.append((tuple(key), addrs))
        return out

    def covered(img, addr):
        """An existing named entity (not a bare analysis guess) covers addr."""
        e = db.get(img, addr, exact=False)
        if e is None:
            return False
        base = e.addr(img)
        if addr == base or addr < base + e.any_size(img):
            return e.entity_type not in (EntityType.FLOAT, EntityType.STRING, EntityType.WIDECHAR) or e.matched
        return False

    # Header statics (b79): a namespace-scope object with internal linkage defined in a header (maths.h g_pi,
    # gamestatics.h g_noname / g_unkHalf ...) has one copy per including unit in both images. Ours are named by
    # the PDB (one name at many addresses), the original's are anonymous, so reccmp never pairs them and every
    # initialiser / user scores as a naming difference. Kind 'hdr': our operand is an unmatched data entity whose
    # name occurs at >= 2 of our addresses; the bytes must be equal (b50: alignment does not verify values).
    namecount = defaultdict(int)
    for e in db.unmatched(ImageId.RECOMP):
        a = e.recomp_addr
        if a is not None and e.name and in_ranges(ImageId.RECOMP, 1, a) \
                and e.entity_type not in (EntityType.FUNCTION, EntityType.STRING, EntityType.WIDECHAR, EntityType.VTABLE):
            namecount[e.name] += 1
    hdr_names = {n for n, c in namecount.items() if c >= 2}

    def is_hdr(er):
        return (er is not None and not er.matched and er.name in hdr_names
                and er.entity_type not in (EntityType.FUNCTION, EntityType.STRING, EntityType.WIDECHAR, EntityType.VTABLE))

    def same_bytes(o, r, n):
        def rd(binf, a):
            try:
                b = binf.read(a, n)
            except Exception:
                return None
            return bytes(b) if b is not None and len(b) == n else None
        bo, br = rd(orig_bin, o), rd(recomp_bin, r)
        if bo is None or br is None:   # .bss (no file bytes) on either side: both start as zero
            return (bo is None or not any(bo)) and (br is None or not any(br))
        return bo == br

    _lsre = re.compile(r'^\?[A-Za-z_]\w*@\?\d+\?\?')

    def is_localstatic(er):
        # a POD local static of an INLINE function (hdr15, cRegisterCamera::MakeGameObj's CamInited): external
        # linkage, so it has a public in our map (?name@?N??func...@4HA) that reccmp cannot pair; treat it like
        # the anonymous statics.
        if er is None or er.matched or er.entity_type == EntityType.FUNCTION:
            return False
        nm = er.get('symbol') or er.name or ''
        return bool(_lsre.match(nm))

    def to_base(o, r):
        # op316: an operand inside a local static of an inline function (a member of scAABBtree's StackSpace, or
        # CollideTable's biased `[index*4 + table+0x70]`) stands for the object: move both addresses to its start. Operands
        # that imply different original starts make the pair ambiguous, and it is dropped below.
        e = db.get(ImageId.RECOMP, r, exact=False)
        if not is_localstatic(e):
            return o, r
        base, size = e.recomp_addr, e.any_size(ImageId.RECOMP) or 0
        if not base < r < base + size or not same_bytes(o - (r - base), base, size):
            return o, r
        return o - (r - base), base

    def is_crt_bound(er):
        return er is not None and not er.matched and er.name in CRT_OTHER_BOUND

    def crt_bound_ok(o, r, er):
        # the table's other bound must be matched already, and the two tables must agree entry by entry
        other = next((e for e in db.all(ImageId.RECOMP) if e.name == CRT_OTHER_BOUND[er.name] and e.matched), None)
        if other is None or other.orig_addr - o != other.recomp_addr - r:
            return False
        n = abs(other.recomp_addr - r)
        if not n or n % 4:
            return False
        try:
            otab = struct.unpack('<%dI' % (n // 4), bytes(orig_bin.read(min(o, other.orig_addr), n)))
            rtab = struct.unpack('<%dI' % (n // 4), bytes(recomp_bin.read(min(r, other.recomp_addr), n)))
        except Exception:
            return False

        def partner(img, attr):
            def f(a):
                e = db.get(img, a, exact=True)
                return getattr(e, attr) if e is not None and e.matched else None
            return f

        def targets(binf):
            return lambda a: crt_entry_targets(a, bytes(binf.read(a, 10)))
        ok = crt_tables_agree(otab, rtab, targets(orig_bin), targets(recomp_bin),
                              partner(ImageId.ORIG, 'recomp_addr'), partner(ImageId.RECOMP, 'orig_addr'))
        _log('crt bound %s %x <-> %x: %d entries, %s' % (er.name, o, r, n // 4, 'agree' if ok else 'DIFFER, not paired'))
        return ok

    def is_interesting(r):
        er = db.get(ImageId.RECOMP, r, exact=True)
        if is_crt_bound(er):
            return True
        if is_localstatic(er):
            return True
        if er is not None and er.matched:
            return False
        if er is not None:
            nm = er.get('symbol') or er.name or ''
            if nm.startswith('?$S') or (er.entity_type == EntityType.FUNCTION and nm.startswith('$E')):
                return True
            if is_hdr(er):
                return True
        return in_ranges(ImageId.RECOMP, 1, r) and (not covered(ImageId.RECOMP, r)
                                                    or is_localstatic(db.get(ImageId.RECOMP, r, exact=False)))

    if not os.environ.get('LR2_NOINITPAIRS'):
        # compiler-generated functions first, so that the operands of the pairs get named below like any other
        try:
            import initpairs
            initpairs.run(cmp, decode)
        except Exception as ex:  # never break the comparison
            sys.stderr.write('initpairs: skipped (%s: %s)\n' % (type(ex).__name__, ex))

    cand = defaultdict(set)   # orig addr -> {(recomp addr, kind)}
    rcand = defaultdict(set)  # recomp addr -> {orig addr}
    owner = set()             # (orig, recomp) guard candidates seen in the function the guard's own name names
    nfunc = 0
    for m in list(db.get_functions()):
        if m.entity_type != EntityType.FUNCTION:
            continue
        osz, rsz = m.any_size(ImageId.ORIG), m.any_size(ImageId.RECOMP)
        if not osz or not rsz:
            continue
        ri = decode(recomp_bin, ImageId.RECOMP, m.recomp_addr, rsz)
        # cheap prefilter: does our side reference anything of the three kinds at all?
        if not any(is_interesting(r) for _, a in ri for r in a):
            continue
        oi = decode(orig_bin, ImageId.ORIG, m.orig_addr, osz)
        nfunc += 1
        ok_, rk_ = [k for k, _ in oi], [k for k, _ in ri]
        if ok_ == rk_:
            ops = [('equal', 0, len(ok_), 0, len(rk_))]
        else:
            ops = difflib.SequenceMatcher(None, ok_, rk_, autojunk=False).get_opcodes()
        for tag, i1, i2, j1, j2 in ops:
            if tag != 'equal':
                continue
            for d in range(i2 - i1):
                oa, ra = oi[i1 + d][1], ri[j1 + d][1]
                if len(oa) != len(ra):
                    continue
                for o, r in zip(oa, ra):
                    o, r = to_base(o, r)
                    er = db.get(ImageId.RECOMP, r, exact=True)
                    if er is not None and er.matched:
                        continue
                    eo = db.get(ImageId.ORIG, o, exact=True)
                    if eo is not None and eo.matched:
                        continue
                    nm = er.get('symbol') or er.name if er is not None else None
                    if er is not None and nm and nm.startswith('?$S') and in_ranges(ImageId.RECOMP, 1, r):
                        kind = 'guard'
                    elif (er is not None and er.entity_type == EntityType.FUNCTION and (er.name or '').startswith('$E')
                          and in_ranges(ImageId.ORIG, 0, o)):
                        kind = 'thunk'
                    elif is_crt_bound(er):
                        if not in_ranges(ImageId.ORIG, 1, o) or covered(ImageId.ORIG, o) or not crt_bound_ok(o, r, er):
                            continue
                        kind = 'crt'
                    elif (is_hdr(er) and in_ranges(ImageId.ORIG, 1, o) and not in_ranges(ImageId.ORIG, 0, o)
                          and (eo is None or eo.entity_type == EntityType.FLOAT or not eo.name)
                          and same_bytes(o, r, max(1, min(er.any_size(ImageId.RECOMP) or 4, 0x40)))):
                        kind = 'hdr'
                    elif (er is None or not covered(ImageId.RECOMP, r) or is_localstatic(er)) and not covered(ImageId.ORIG, o) \
                            and in_ranges(ImageId.RECOMP, 1, r) and in_ranges(ImageId.ORIG, 1, o) \
                            and not in_ranges(ImageId.ORIG, 0, o):
                        kind = 'static'
                    else:
                        continue
                    if os.environ.get('LR2_STATICPAIRS_DEBUG') == '%x' % o:
                        _log('cand o=%x r=%x kind=%s in %x' % (o, r, kind, m.orig_addr))
                    if kind == 'guard':
                        # `?$S1@?1??Fn@Class@@...@4EA` names its function: a reference from that function is the
                        # real guard test; one from any other function is usually an address that only coincides
                        # (the one-past-the-end bound of the array laid out before the guard byte, 0x467de0).
                        fsym = m.get('symbol') or ''
                        if fsym.startswith('?') and ('??' + fsym[1:]) in nm:
                            owner.add((o, r))
                    cand[o].add((r, kind))
                    rcand[r].add(o)

    # Evidence rank: a name from the PDB (guard, thunk) beats "uncovered address" (static): a near-miss
    # function that aligns wrongly can only produce static-kind noise.
    prio = {'guard': 2, 'thunk': 2, 'crt': 2, 'static': 1, 'hdr': 1}
    pairs = []
    drop = 0
    best_o = {}

    def pr(o, r, k):
        return 3 if (o, r) in owner else prio[k]
    for o, rs in cand.items():
        top = max(pr(o, r, k) for r, k in rs)
        best_o[o] = {(r, k) for r, k in rs if pr(o, r, k) == top}
    rbest = defaultdict(set)
    for o, rs in best_o.items():
        for r, k in rs:
            rbest[r].add((o, pr(o, r, k)))
    for o, rs in best_o.items():
        if len(rs) != 1:
            drop += 1
            continue
        (r, kind), = rs
        top = max(p_ for _, p_ in rbest[r])
        if {x for x, p_ in rbest[r] if p_ == top} != {o}:
            drop += 1
            continue
        pairs.append((o, r, kind))

    if os.environ.get('LR2_STATICPAIRS_DUMP'):  # tools/staticorder.py `layout`: every pair, before the sanity pass
        try:
            with open(os.environ['LR2_STATICPAIRS_DUMP'], 'w') as f:
                f.write(''.join('%x %x %s\n' % p_ for p_ in sorted(pairs)))
        except OSError:
            pass
    if not os.environ.get('LR2_STATICPAIRS_NOSANITY'):
        pairs = _sanity(db, pairs, width, EntityType, ImageId)
    try:  # the kept pairs, for tools/sb.py DataMap (runtime probes of function-local statics, op294)
        with open(_outpath('staticpairs.txt'), 'w') as f:
            f.write(''.join('%x %x %s\n' % p_ for p_ in sorted(pairs)))
    except OSError:
        pass

    stats = defaultdict(int)
    thunks = []  # (orig, ours, size), compared after the batch: their operands name pairs made in it
    with db.batch() as batch:
        for o, r, kind in pairs:
            er = db.get(ImageId.RECOMP, r, exact=True)
            if kind == 'static':
                name = 's_%x' % o
                # the whole object where our map gives its size, so that references to its members pair too (op316)
                size = (er.any_size(ImageId.RECOMP) if is_localstatic(er) else 0) or 4
                batch.set(ImageId.ORIG, o, name=name, type=EntityType.DATA, size=size)
                batch.set(ImageId.RECOMP, r, name=name, type=EntityType.DATA, size=size)
            elif kind in ('hdr', 'crt'):  # our PDB name on both sides
                nm = er.name
                batch.set(ImageId.ORIG, o, name=nm, type=EntityType.DATA, size=er.any_size(ImageId.RECOMP) or 4)
                batch.set(ImageId.RECOMP, r, type=EntityType.DATA)
            elif kind == 'guard':
                nm = er.name or er.get('symbol')
                batch.set(ImageId.ORIG, o, name=nm, type=EntityType.DATA, size=1)
                batch.set(ImageId.RECOMP, r, type=EntityType.DATA)
            else:  # thunk: stays a LABEL in reccmp (regression gate untouched); identical ones are listed in
                # staticpairs_thunks.txt, which tools/progress_common.py counts as exact matches (notes/tooling.md)
                nm = er.best_name()
                tsz = er.any_size(ImageId.RECOMP) or 0
                if tsz:
                    thunks.append((o, r, tsz))
                batch.set(ImageId.ORIG, o, name=nm, computed_name=nm, type=EntityType.LABEL, size=er.any_size(ImageId.RECOMP))
                batch.set(ImageId.RECOMP, r, type=EntityType.LABEL)
            batch.match(o, r)
            stats[kind] += 1

    def is_addr(side, v):
        img = (ImageId.ORIG, ImageId.RECOMP)[side]
        return 0x400000 <= v < 0x800000 and (in_ranges(img, 0, v) or in_ranges(img, 1, v))

    def same_ref(o, r):
        # The same offset from one matched pair on both sides. An offset into data is a member of a static (its size
        # is not known here), so it only needs no other entity in between; code must be named exactly.
        eo, er = db.get(ImageId.ORIG, o, exact=False), db.get(ImageId.RECOMP, r, exact=False)
        if eo is None or er is None or not eo.matched or not er.matched:
            return False
        off = o - eo.orig_addr
        if eo.recomp_addr != er.recomp_addr or r - er.recomp_addr != off:
            return False
        return off == 0 or not in_ranges(ImageId.ORIG, 0, o)

    def thunk_same(o, r, n):
        if same_bytes(o, r, n):
            return True
        try:
            ob, rb = bytes(orig_bin.read(o, n)), bytes(recomp_bin.read(r, n))
        except Exception:
            return False
        return thunk_equal(md, ob, o, rb, r, is_addr, same_ref)

    exact_thunks = []
    for o, r, n in thunks:
        if thunk_same(o, r, n):
            exact_thunks.append((o, n))
        else:
            _log('thunk differs: %x <-> %x' % (o, r))
    try:
        with open(_outpath('staticpairs_thunks.txt'), 'w') as f:
            f.write(''.join('%x %d\n' % t for t in sorted(exact_thunks)))
    except OSError:
        pass
    _log('%d identical thunk pairs of %d' % (len(exact_thunks), len(thunks)))
    _log('%d functions scanned, pairs %s, %d dropped (ambiguous)' % (nfunc, dict(stats), drop))


def trim_padding(nodes, image):
    """Functions with no debug-information size: the section contribution without its trailing nop (0x90) padding"""
    n = 0
    for s in nodes:
        size = s.section_contribution
        if s.confirmed_size is not None or not size or size % 16 or not (s.decorated_name or '').startswith(('?', '_')):
            continue
        if (s.estimated_size is not None and s.estimated_size < size) or not image.is_valid_section(s.section):
            continue
        code = bytes(image.read(image.get_abs_addr(s.section, s.offset), size))
        if code[-1] == 0x90:
            s.confirmed_size = len(code.rstrip(b'\x90'))
            n += 1
    return n


def install(core):
    """core: the freshly imported module reccmp.compare.core"""
    orig_load = core.load_cvdump

    def load_trimmed(analysis, db, image, *a, **k):
        try:
            _log('%d functions without debug information: padding taken off' % trim_padding(analysis.nodes, image))
        except Exception as ex:  # reccmp then uses the padded sizes
            sys.stderr.write('staticpairs: padding not trimmed (%s: %s)\n' % (type(ex).__name__, ex))
        return orig_load(analysis, db, image, *a, **k)

    core.load_cvdump = load_trimmed
    if os.environ.get('LR2_NOSTATICPAIRS'):
        return
    orig_run = core.Compare.run

    def run_with_pairs(self, *a, **k):
        r = orig_run(self, *a, **k)
        try:
            run(self)
        except Exception as ex:  # never break the comparison
            sys.stderr.write('staticpairs: skipped (%s: %s)\n' % (type(ex).__name__, ex))
        return r

    core.Compare.run = run_with_pairs
