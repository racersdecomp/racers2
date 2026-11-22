#!/usr/bin/env python
"""datacheck: compare the DATA that paired functions reference, in the original and in our image.

reccmp scores a function by its instructions only: data it references (function-local statics, pooled float / double
constants, static description structs) is paired by instruction ALIGNMENT, so a function scores 100% even when the data
has the wrong value or a field sits at the wrong offset (b50: a static struct with an extra member, `double 0.05` for
`(double) 0.05f`). This tool walks the aligned instruction streams of original and ours and, for every pair of operands
that point into .rdata/.data/.bss (absolute addresses, tables `[reg*4+disp]`, `push offset`, `lea`), compares

  VALUE   the initial-image bytes over the access width (float / double decoded when the instruction is x87),
  STRING  `push offset` / `mov r, offset` of a C string: the string bytes,
  SPAN    for table / address operands whose object is known to reccmp (named entity): the whole object,
  LAYOUT  two paired addresses of one function lie < 0x40 apart in the original but a different distance apart in ours
          (a field moved: extra / missing member, wrong type width). Reported once per function and cluster.
  GUARD   (--guards) an init guard byte (byte access to .bss) of the function lies on the other side of one of the
          function's paired .bss statics in ours than in the original (the $S key or counter differs; rules D10/D35).

Pointer dwords (both sides inside their image) are masked; .bss reads as zero (initial image only). Known runtime-only
differences go in tools/datacheck_waivers.txt: `0xORIG_DATA_ADDR  reason` (any function) or `0xFUNC:0xORIG_DATA_ADDR`.

usage (worktree root, after tools/cmp.sh):
  python tools/datacheck.py [--build build] [--all100 | --funcs 0xA 0xB ... | --changed [--base REF]] [--json OUT] [--no-waive]
                            [--guards]
Findings in functions below 100% (--changed / --funcs) are printed as INFO and do not count: their streams are
misaligned and positional operands pair unrelated data. At 100% they are mismatches. exit 0 clean, 1 mismatches.
"""
import argparse
import difflib
import json
import os
import builddir
import re
import struct
import sys
from collections import defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

FLOAT_MN = {'fld', 'fst', 'fstp', 'fadd', 'fsub', 'fsubr', 'fmul', 'fdiv', 'fdivr', 'fcom', 'fcomp', 'fild', 'fist', 'fistp',
            'fiadd', 'fisub', 'fimul', 'fidiv', 'ficom', 'ficomp', 'fisubr', 'fidivr'}


def load_waivers():
    glob, per = {}, {}
    p = os.path.join(ROOT, 'tools', 'datacheck_waivers.txt')
    if os.path.exists(p):
        for l in open(p, encoding='utf-8', errors='replace'):
            l = l.strip()
            if not l or l.startswith('#'):
                continue
            key, _, why = l.partition(' ')
            if ':' in key:
                f, a = key.split(':')
                per[(int(f, 16), int(a, 16))] = why.strip()
            else:
                glob[int(key, 16)] = why.strip()
    return glob, per


def opkey(ins):
    ks = [ins.mnemonic]
    for o in ins.operands:
        ks.append('%d%s' % (o.type, o.size if o.type == 3 else ''))
    return ' '.join(ks)


def decode(img, cs, a, n):
    code = img.read(a, n)
    out = []
    for i in cs.disasm(code, a):
        out.append(i)
    return out


def pair_streams(oi, ri):
    ok, rk = [opkey(i) for i in oi], [opkey(i) for i in ri]
    if ok == rk:
        return list(zip(oi, ri))
    sm = difflib.SequenceMatcher(None, ok, rk, autojunk=False)
    res = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            res.extend(zip(oi[i1:i2], ri[j1:j2]))
    return res


def fmt_val(b, mn, w):
    if mn in FLOAT_MN and not mn.startswith('fi') and w == 4:
        return '%r (float)' % struct.unpack('<f', b)[0]
    if mn in FLOAT_MN and not mn.startswith('fi') and w == 8:
        return '%r (double)' % struct.unpack('<d', b)[0]
    if w in (1, 2, 4, 8):
        return '%#x' % int.from_bytes(b, 'little')
    return b.hex()


class Checker:
    def __init__(self, bdir, guards=False):
        import capstone
        import equiv
        self.m = equiv.Model(bdir)
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.cs.detail = True
        self.o, self.r = self.m.orig, self.m.ours
        self.glob, self.per = load_waivers()
        self.ranges = self.m.ranges           # (our lo, our hi, orig lo, name)
        self.guards = guards

    def isptr(self, img, v):
        return img.base <= v < img.base + img.size

    def our_range(self, a):
        import bisect
        i = bisect.bisect_right(self.m.rstarts, a) - 1
        if i >= 0 and self.ranges[i][0] <= a < self.ranges[i][1]:
            return self.ranges[i]
        return None

    def cstring(self, img, a):
        b = img.read(a, 80)
        k = b.find(b'\0')
        if k >= 3 and all(32 <= c < 127 or c in (9, 10, 13) for c in b[:k]):
            return b[:k]
        return None

    def mem_ops(self, ins):
        """[(kind, address, width, indexed)] for absolute memory operands and data-looking immediates"""
        out = []
        lea = ins.mnemonic == 'lea'
        for op in ins.operands:
            if op.type == 3:       # MEM
                if op.mem.base != 0 or op.mem.segment != 0:
                    continue
                d = op.mem.disp & 0xffffffff
                kind = 'lea' if lea else 'mem'
                out.append((kind, d, op.size, op.mem.index != 0))
            elif op.type == 2 and ins.mnemonic in ('push', 'mov', 'cmp', 'add', 'sub', 'and', 'or', 'xor', 'test'):
                out.append(('imm', op.imm & 0xffffffff, 0, False))
        return out

    def check(self, oaddr):
        """-> list of findings (dict) for one function"""
        m = self.m
        raddr = m.o2r.get(oaddr)
        osz, rsz = m.ofuncs.get(oaddr), m.rsize.get(raddr)
        if not raddr or not osz or not rsz or m.rstub.get(oaddr):
            return None
        oi, ri = decode(self.o, self.cs, oaddr, osz), decode(self.r, self.cs, raddr, rsz)
        finds = []
        pairs = {}              # (o, r) -> (kind, width, mnemonic, indexed)
        for a, b in pair_streams(oi, ri):
            ma, mb = self.mem_ops(a), self.mem_ops(b)
            if len(ma) != len(mb):
                continue
            for (ka, va, wa, ia), (kb, vb, wb, ib) in zip(ma, mb):
                if ka != kb:
                    continue
                if not (self.o.in_data(va) and self.r.in_data(vb)):
                    continue
                if va in self.o.imports or vb in self.r.imports:
                    continue
                w = wa if wa else 0
                key = (va, vb)
                if key not in pairs or (pairs[key][1] == 0 and w):
                    pairs[key] = (ka, w, a.mnemonic, ia or ib)
        for (va, vb), (kind, w, mn, idx) in sorted(pairs.items()):
            f = self.compare(oaddr, va, vb, kind, w, mn, idx)
            if f:
                finds.append(f)
        finds += self.layout(oaddr, pairs)
        if self.guards:
            finds += self.guard_order(oaddr, pairs)
        return finds

    def waived(self, oaddr, va):
        return self.per.get((oaddr, va)) or self.glob.get(va)

    def compare(self, fn, va, vb, kind, w, mn, idx):
        rng = self.our_range(vb)
        res = None
        if kind in ('mem',) and w:
            bo, br = self.o.read(va, w), self.r.read(vb, w)
            if bo != br:
                if w == 4 and self.isptr(self.o, struct.unpack('<I', bo)[0]) and self.isptr(self.r, struct.unpack('<I', br)[0]):
                    return None
                res = ('VALUE', w, bo, br)
        elif kind == 'imm':
            so = self.cstring(self.o, va) if (rng and rng[3].startswith('"')) else None   # reccmp STRING entity only (vtables are not text)
            if so is not None:
                sr = self.cstring(self.r, vb)
                if sr != so:
                    res = ('STRING', len(so), so, sr or self.r.read(vb, min(len(so), 16)))
        if res is None and (idx or kind in ('lea', 'imm')) and rng:
            # whole object that reccmp knows on our side
            span = min(rng[1] - rng[0] - (vb - rng[0]), 0x400)
            span = span & ~3
            if span > 0 and not (kind == 'imm' and rng[3].startswith('"')):
                o_b, r_b = self.o.read(va, span), self.r.read(vb, span)
                if o_b != r_b:
                    for k in range(0, span, 4):
                        x, y = o_b[k:k + 4], r_b[k:k + 4]
                        if x != y:
                            if len(x) == 4 and self.isptr(self.o, struct.unpack('<I', x)[0]) and self.isptr(self.r, struct.unpack('<I', y)[0]):
                                continue
                            res = ('SPAN', 4, x, y)
                            va, vb = va + k, vb + k
                            break
        if res is None:
            return None
        why = self.waived(fn, va)
        return {'fn': fn, 'name': self.m.rname.get(fn, ''), 'kind': res[0], 'orig': va, 'ours': vb, 'width': res[1],
                'obytes': res[2].hex(), 'rbytes': res[3].hex(), 'mn': mn,
                'oval': fmt_val(res[2], mn, res[1]), 'rval': fmt_val(res[3], mn, res[1]),
                'sym': (rng[3] if rng else ''), 'waived': why}

    def layout(self, fn, pairs):
        out = []
        # only function-local statics paired by tools/staticpairs.py (entity s_<orig addr>): other neighbours (pooled
        # constants, init guards, separate globals) are laid out by the linker and legitimately move apart
        wlo = self.o.secs['.data'][0]      # writable data only: .rdata constants are pooled by the linker and legitimately move
        ks = sorted(k for k in pairs if k[0] >= wlo and (self.our_range(k[1]) or (0, 0, 0, ''))[3].startswith('s_'))
        reported = set()
        for (o1, r1), (o2, r2) in zip(ks, ks[1:]):
            if o2 == o1 or o2 - o1 >= 0x40 or not 0 < r2 - r1 < 0x100:   # ours reordered / far apart = link order, not a field shift
                continue
            if (r2 - r1) != (o2 - o1) and (o2, r2) not in reported:
                reported.add((o2, r2))
                why = self.waived(fn, o2)
                out.append({'fn': fn, 'name': self.m.rname.get(fn, ''), 'kind': 'LAYOUT', 'orig': o2, 'ours': r2, 'width': 0,
                            'obytes': '', 'rbytes': '', 'mn': '', 'waived': why, 'sym': '',
                            'oval': 'orig distance %+#x from %#x' % (o2 - o1, o1), 'rval': 'ours distance %+#x from %#x' % (r2 - r1, r1)})
        return out


    def guard_order(self, fn, pairs):
        """GUARD findings: a guard byte (byte-wide .bss access) on the other side of a paired .bss static"""
        def inbss(img, a):
            return any(lo <= a < hi for lo, hi in img.bss)
        bss = [k for k in pairs if inbss(self.o, k[0]) and inbss(self.r, k[1])]
        guards = sorted(set(k for k in bss if pairs[k][1] == 1 and '$S' in (self.our_range(k[1]) or (0, 0, 0, ''))[3]))
        statics = sorted(k for k in bss if k not in guards and (self.our_range(k[1]) or (0, 0, 0, ''))[3].startswith('s_'))
        out = []
        for go, gr in guards:
            bad = guard_side(go, gr, statics)
            if bad:
                so, sr = bad[0]
                out.append({'fn': fn, 'name': self.m.rname.get(fn, ''), 'kind': 'GUARD', 'orig': go, 'ours': gr, 'width': 1,
                            'obytes': '', 'rbytes': '', 'mn': '', 'waived': self.waived(fn, go), 'sym': '',
                            'oval': 'orig guard %s static %#x' % ('before' if go < so else 'after', so),
                            'rval': 'ours %s %#x (%d of %d statics)' % ('before' if gr < sr else 'after', sr, len(bad), len(statics))})
        return out


def guard_side(go, gr, statics):
    """the static pairs (orig, ours) that the guard pair (go, gr) sits on different sides of"""
    return [(so, sr) for so, sr in statics if (go < so) != (gr < sr)]


def functions_at_100(json_path):
    d = json.load(open(json_path))['data']
    out = []
    for e in d:
        if e.get('type') == 1 and e.get('matching', 0) >= 1.0 and not e.get('library') and not e.get('stub'):
            out.append(int(e['address'], 16))
    return sorted(out)


def match_pct(json_path):
    """{function address: matching fraction} from the reccmp JSON ({} when the file is missing)"""
    try:
        d = json.load(open(json_path))['data']
    except (OSError, ValueError, KeyError):
        return {}
    return {int(e['address'], 16): e.get('matching', 0) for e in d if e.get('type') == 1}


def split_sub100(res, pct):
    """(mismatches, info): findings of functions below 100% are INFO. Their instruction streams are misaligned, so
    positional operands pair unrelated data (a false VALUE row, e.g. 0x474e70); functions at 100% keep counting.
    A function missing from the JSON counts as a mismatch."""
    hard = [f for f in res if pct.get(f['fn'], 1.0) >= 1.0]
    return hard, [f for f in res if pct.get(f['fn'], 1.0) < 1.0]


def run(bdir, addrs, json_path=None, waive=True, guards=False):
    """-> (findings, nfuncs). findings are not-waived unless waive is False."""
    ck = Checker(bdir, guards)
    res, n = [], 0
    for a in addrs:
        f = ck.check(a)
        if f is None:
            continue
        n += 1
        res += f
    if waive:
        res = [f for f in res if not f['waived']]
    return res, n


def describe(f):
    return '%s 0x%x %s: %s orig %#x ours %#x w%d: %s -> %s %s' % (
        f['kind'], f['fn'], f['name'], f['mn'], f['orig'], f['ours'], f['width'], f['oval'], f['rval'], f['sym'])


def selftest():
    fs = [{'fn': 0x474e70, 'kind': 'VALUE'}, {'fn': 0x401000, 'kind': 'VALUE'}, {'fn': 0x402000, 'kind': 'SPAN'}]
    hard, info = split_sub100(fs, {0x474e70: 0.97, 0x401000: 1.0})
    assert [f['fn'] for f in hard] == [0x401000, 0x402000] and [f['fn'] for f in info] == [0x474e70], (hard, info)
    assert split_sub100(fs, {})[1] == []
    st = [(0x100, 0x900), (0x110, 0x910)]
    assert guard_side(0x0f0, 0x8f0, st) == [] and guard_side(0x0f0, 0x920, st) == st and guard_side(0x108, 0x920, st) == [st[1]]
    print('datacheck selftest OK')


def main():
    if '--selftest' in sys.argv:
        return selftest()
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', default=builddir.default())
    ap.add_argument('--funcs', nargs='*')
    ap.add_argument('--all100', action='store_true', help='every function at 100%% in the build JSON')
    ap.add_argument('--changed', action='store_true', help='functions annotated in units changed since --base (default merge-base with integration)')
    ap.add_argument('--base')
    ap.add_argument('--json')
    ap.add_argument('--no-waive', action='store_true')
    ap.add_argument('--guards', action='store_true', help='also report GUARD: an init guard on the wrong side of a paired static')
    a = ap.parse_args()
    bdir = os.path.abspath(a.build)
    if a.funcs:
        addrs = [int(x, 16) for x in a.funcs]
    elif a.changed:
        import precheck
        base = a.base or precheck.git('merge-base', 'HEAD', 'integration')
        addrs = sorted(precheck.quick_scope(precheck.git('rev-parse', base + '^{commit}'))[0])
    else:
        addrs = functions_at_100(os.path.join(bdir, 'reccmp.json'))
    res, n = run(bdir, addrs, waive=not a.no_waive, guards=a.guards)
    info = []
    if not a.all100:
        res, info = split_sub100(res, match_pct(os.path.join(bdir, 'reccmp.json')))
    for f in res:
        print(describe(f))
    for f in info:
        print('INFO (function below 100%%, positional operands unreliable) ' + describe(f))
    print('datacheck: %d function(s) checked, %d mismatch(es)%s' % (n, len(res), ', %d INFO (functions below 100%%)' % len(info) if info else ''))
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)
    return 1 if res else 0


if __name__ == '__main__':
    sys.exit(main())
