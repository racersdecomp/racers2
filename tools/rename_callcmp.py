"""Compare two builds of the same source before and after a rename pass (names2).

usage: python tools/rename_callcmp.py BASE_DIR STAGE_DIR --map RENAME_MAP [--lost FILE] [-v]

BASE_DIR / STAGE_DIR hold LEGORacers2.exe and LEGORacers2.map. RENAME_MAP is rename_apply.py --map-out (old<TAB>new).

For every function symbol of the base map, find the stage symbol with the same name after undoing the rename, and
disassemble both (capstone). Report:
  code      instructions differ with address operands masked (codegen changed)
  target    a call/jmp/data operand that names a different entity (after undoing the rename) or a different offset
  vtable    a vtable whose slots name different functions
Expected after a pure rename: zero of each. Addresses that only MOVE (same entity, new address) are counted by symbol
class (vtable, local static, global data, function, string, other) -- that is what moves reccmp scores.
--lost FILE (one orig/recomp name or hex address per line, e.g. rdiff LOST-100 lines) prints, for each lost function,
the classes of the moved symbols it references: the drop mechanism.
"""
import argparse
import bisect
import collections
import os
import re
import sys

import capstone
import pefile


def read_map(path):
    syms = []
    with open(path, encoding='latin-1') as f:
        for line in f:
            m = re.match(r'\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f\s+)?(?:i\s+)?(\S*)', line)
            if m and int(m.group(4), 16):
                syms.append([int(m.group(4), 16), m.group(3), int(m.group(1), 16), bool(m.group(5)), m.group(6)])
    syms.sort()
    # names that repeat (file statics such as _$E1): make them unique by object and occurrence
    cnt = collections.Counter(s[1] for s in syms)
    occ = collections.Counter()
    for s in syms:
        if cnt[s[1]] > 1:
            occ[(s[1], s[4])] += 1
            s[1] = '%s#%s#%d' % (s[1], s[4], occ[(s[1], s[4])])
    return [tuple(s) for s in syms]


class Build:
    def __init__(self, d):
        self.pe = pefile.PE(os.path.join(d, 'LEGORacers2.exe'), fast_load=True)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.size = self.pe.OPTIONAL_HEADER.SizeOfImage
        self.img = self.pe.get_memory_mapped_image()
        self.syms = read_map(os.path.join(d, 'LEGORacers2.map'))
        self.addrs = [s[0] for s in self.syms]
        self.by_name = {}
        for i, s in enumerate(self.syms):
            self.by_name.setdefault(s[1], i)

    def bytes(self, va, n):
        o = va - self.base
        return self.img[o:o + n]

    def extent(self, i):
        a, sec = self.syms[i][0], self.syms[i][2]
        j = i + 1
        while j < len(self.syms) and self.syms[j][0] == a:
            j += 1
        end = self.syms[j][0] if j < len(self.syms) and self.syms[j][2] == sec else a + 16
        return a, min(end - a, 0x10000)

    def sym_at(self, va):
        i = bisect.bisect_right(self.addrs, va) - 1
        if i < 0:
            return None, 0
        return self.syms[i][1], va - self.syms[i][0]

    def names_at(self, va):
        i = bisect.bisect_left(self.addrs, va)
        out = set()
        while i < len(self.syms) and self.syms[i][0] == va:
            out.add(self.syms[i][1])
            i += 1
        return out

    def same(self, other, rev, x, y):
        """base address x (self) and stage address y name the same entity: same offset, and some symbol at y's start
        (folded COMDATs carry several names; the linker's choice of the first can change) maps back to one at x's"""
        nx, ox = self.sym_at(x)
        ny, oy = other.sym_at(y)
        if ox != oy or nx is None or ny is None:
            return nx == ny and ox == oy
        bx = self.names_at(x - ox)
        return any(rev.get(n, n) in bx for n in other.names_at(y - oy))

    def inimage(self, v):
        return self.base <= v < self.base + self.size


def unrename(name, rev):
    """apply a token map to a decorated name: each @-piece, possibly behind 1-4 type-code chars"""
    out = []
    for p in name.split('@'):
        q = rev.get(p)
        if q is None:
            for k in range(1, min(len(p), 17)):          # longest remainder first (type codes before a name)
                if p[k:] in rev and re.match(r'[?$0-9A-Z_]+$', p[:k]):     # a type-code prefix only
                    q = p[:k] + rev[p[k:]]
                    break
        out.append(q if q is not None else p)
    return '@'.join(out)


def klass(name):
    if name is None:
        return 'none'
    if name.startswith('??_7'):
        return 'vtable'
    if re.match(r'\?\w+@\?\d+\?\?', name) or re.match(r'\?\$S\d+@\?\d', name) or '@?' in name[1:12] and '??' in name:
        return 'local-static'
    if name.startswith('??_C@'):
        return 'string'
    if name.startswith('__real@') or name.startswith('__imp_'):
        return 'const/import'
    return 'symbol'


def disasm(cs, b, va, n):
    """-> list of (masked text, [address operand values], is_branch)"""
    out = []
    for ins in cs.disasm(b.bytes(va, n), va):
        vals = []
        for op in ins.operands:
            if op.type == capstone.x86.X86_OP_IMM and b.inimage(op.imm):
                vals.append(op.imm)
            elif op.type == capstone.x86.X86_OP_MEM and b.inimage(op.mem.disp & 0xffffffff):
                vals.append(op.mem.disp & 0xffffffff)
        text = ins.mnemonic + ' ' + ins.op_str
        for v in vals:
            text = text.replace('0x%x' % v, 'A')
        out.append((text, vals, ins.group(capstone.CS_GRP_JUMP) or ins.group(capstone.CS_GRP_CALL)))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('base')
    ap.add_argument('stage')
    ap.add_argument('--map', required=True)
    ap.add_argument('--lost')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    # the rename is applied FORWARD to the base names (old -> new is a function; new -> old is not)
    fwd, scoped = {}, collections.defaultdict(dict)
    with open(a.map, encoding='utf-8') as f:
        for line in f:
            p = line.rstrip('\n').split('\t')
            if len(p) != 2:
                continue
            if ':' in p[0]:
                unit, _, old = p[0].split(':', 2)
                scoped[unit][old] = p[1]
            else:
                fwd[p[0]] = p[1]
    B, S = Build(a.base), Build(a.stage)
    s_idx = {s[1]: j for j, s in enumerate(S.syms)}
    s_by_old, rev = {}, {}
    for i, s in enumerate(B.syms):
        unit = re.sub(r'\.obj$', '', s[4])
        nm = s[1]
        if unit in scoped and klass(s[1].split('#')[0]) == 'local-static':
            nm = unrename(nm, scoped[unit])
        nm = unrename(nm, fwd)
        j = s_idx.get(nm)
        if j is None:
            j = s_idx.get(s[1])          # a library symbol that only looks like a renamed token
        if j is not None:
            s_by_old[s[1]] = j
            rev[S.syms[j][1]] = s[1]
    unrename_stage = rev.get
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    moved = collections.Counter()
    moved_set = {}
    for i, s in enumerate(B.syms):
        j = s_by_old.get(s[1])
        if j is not None and S.syms[j][0] != s[0]:
            moved_set[s[1]] = klass(s[1]) if klass(s[1]) != 'symbol' else {1: 'function', 2: 'rdata', 3: 'data/bss'}.get(s[2], 'symbol')
    for k in moved_set.values():
        moved[k] += 1
    unmatched = [s[1] for s in B.syms if s[1] not in s_by_old]
    n_fn = n_code = n_tgt = 0
    reports = []
    refs = {}
    fw, bw, who = collections.defaultdict(set), collections.defaultdict(set), collections.defaultdict(set)
    for i, s in enumerate(B.syms):
        if not s[3] or s[2] != 1:
            continue
        j = s_by_old.get(s[1])
        if j is None:
            continue
        va, n = B.extent(i)
        sva, sn = S.extent(j)
        if n != sn:
            reports.append('code   %s: size %d -> %d' % (s[1], n, sn))
            n_code += 1
            continue
        n_fn += 1
        da, db = disasm(cs, B, va, n), disasm(cs, S, sva, sn)
        if [x[0] for x in da] != [x[0] for x in db]:
            n_code += 1
            k = next(t for t in range(min(len(da), len(db))) if da[t][0] != db[t][0]) if len(da) == len(db) else 0
            reports.append('code   %s: %s | %s' % (s[1], da[k][0] if da else '', db[k][0] if db else ''))
            continue
        rl = set()
        for (_, va_, br), (_, vb_, _) in zip(da, db):
            for x, y in zip(va_, vb_):
                nx, ox = B.sym_at(x)
                ny, oy = S.sym_at(y)
                if not B.same(S, rev, x, y):
                    bx, by = B.names_at(x - ox), S.names_at(y - oy)
                    if ox == 0 and oy == 0 or br:
                        n_tgt += 1          # two named starts that are different entities, or a branch elsewhere
                        reports.append('target %s: %s %s+%d -> %s+%d' % (s[1], 'branch' if br else 'data', nx, ox, ny, oy))
                    else:
                        # inside a block with no public symbol (file statics): must be one consistent relocation
                        fw[x].add(y)
                        bw[y].add(x)
                        who[(x, y)].add('%s %s+%d' % (s[1].split('@')[0] + '@' + s[1].split('@')[1] if '@' in s[1] else s[1], nx, ox))
                if nx in moved_set:
                    rl.add((moved_set[nx], nx))
        refs[s[1]] = rl
    # vtable slots
    n_vt = 0
    for i, s in enumerate(B.syms):
        if not s[1].startswith('??_7'):
            continue
        j = s_by_old.get(s[1])
        if j is None:
            continue
        va, n = B.extent(i)
        sva, _ = S.extent(j)
        for k in range(0, min(n, 0x400), 4):
            x = int.from_bytes(B.bytes(va + k, 4), 'little')
            y = int.from_bytes(S.bytes(sva + k, 4), 'little')
            if not B.inimage(x):
                break
            nx, _ = B.sym_at(x)
            ny, _ = S.sym_at(y)
            if not B.same(S, rev, x, y):
                n_vt += 1
                reports.append('vtable %s slot %d: %s -> %s' % (s[1], k // 4, nx, ny))
    bij = sum(len(v) > 1 for v in fw.values()) + sum(len(v) > 1 for v in bw.values())
    for x, v in sorted(fw.items()):
        if len(v) > 1:
            reports.append('target data 0x%x -> %s (one base address, several stage addresses): %s' % (x, ' '.join('0x%x' % y for y in sorted(v)), '; '.join('0x%x: %s' % (y, ', '.join(sorted(who[(x, y)])[:3])) for y in sorted(v))))
    for y, v in sorted(bw.items()):
        if len(v) > 1:
            reports.append('target data %s -> 0x%x (several base addresses, one stage address)' % (' '.join('0x%x' % x for x in sorted(v)), y))
    n_tgt += bij
    print('unnamed data addresses relocated %d (one-to-one: %s)' % (sum(1 for x, v in fw.items() if list(v)[0] != x), 'yes' if not bij else 'NO, %d violations' % bij))
    print('functions compared %d; code changed %d; target/data-entity changed %d; vtable slots changed %d; '
          'base symbols with no stage twin %d' % (n_fn, n_code, n_tgt, n_vt, len(unmatched)))
    print('moved symbols by class: ' + ', '.join('%s %d' % kv for kv in moved.most_common()))
    for r in reports[:200 if not a.v else None]:
        print(r)
    if a.v:
        for u in unmatched[:50]:
            print('unmatched', u)
    if a.lost:
        mech = collections.Counter()
        pat = re.compile(r'0x[0-9a-f]+|\S+')
        rec = os.path.join(a.stage, 'reccmp.json')
        o2n = {}
        if os.path.exists(rec):
            import json
            for e in json.load(open(rec))['data']:
                if e.get('type') == 1 and e.get('recomp'):
                    o2n[int(str(e['address']), 0) if isinstance(e['address'], str) else e['address']] = e['recomp']
        for line in open(a.lost, encoding='utf-8'):
            m = re.search(r'0x([0-9a-f]{6,8})', line)
            if not m:
                continue
            orig = int(m.group(1), 16)
            ra = o2n.get(orig)
            ra = int(ra, 0) if isinstance(ra, str) else ra
            nm = S.sym_at(ra)[0] if ra else None
            old = unrename_stage(nm, nm) if nm else None
            kinds = sorted({k for k, _ in refs.get(old, ())})
            lab = '+'.join(kinds) if kinds else ('code' if old and old not in refs else 'no-moved-ref')
            mech[lab] += 1
            print('LOST 0x%x %s: %s %s' % (orig, old, lab, ' '.join(sorted(x for _, x in refs.get(old, ())))[:300]))
        print('lost-100 by referenced moved class: ' + ', '.join('%s %d' % kv for kv in mech.most_common()))


if __name__ == '__main__':
    main()
