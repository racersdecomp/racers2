"""Switch jump-table census: original vs ours, against SWITCH-TABLE-LEVELS (vc6_layout.md I).

VC6 lowers a table switch over R entries (min..max) to the TWO-LEVEL table
(`mov dl,[eax+bytetab]; jmp [edx*4+tab]`) iff 4*N + 13 <= 3*R, else to the one-level `jmp [eax*4+tab]`.
N = source case RANGES (maximal runs of consecutive values on one SOURCE label, counted before identical
bodies merge; default holes not counted).

For every switch found in a function present in both exes (pairing from reccmp.json) it prints
orig level / our level, R, the N threshold T = floor((3R-13)/4), the final-table run count of each
side (merged runs = a LOWER bound of source N) and, on a level mismatch, the N range the original implies.

usage: python tools/switchcensus.py [--json build/reccmp.json] [--exe build/LEGORacers2.exe] [--all] [0xADDR ...]
"""
import sys, os, json, struct, argparse
import capstone, pefile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lr2paths

REPO = lr2paths.REPO


class Img:
    def __init__(self, path):
        self.pe = pefile.PE(path, fast_load=True)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.data = self.pe.get_memory_mapped_image()

    def rd(self, va, n):
        o = va - self.base
        return self.data[o:o + n]

    def u32(self, va):
        return struct.unpack('<I', self.rd(va, 4))[0]

    def u8(self, va):
        return self.rd(va, 1)[0]


MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
MD.detail = True


def switches(img, start, size):
    """Yield dicts per table jump in [start, start+size)."""
    code = img.rd(start, size)
    insns = list(MD.disasm(code, start))
    out = []
    for i, ins in enumerate(insns):
        if ins.mnemonic != 'jmp' or len(ins.operands) != 1:
            continue
        op = ins.operands[0]
        if op.type != capstone.x86.X86_OP_MEM or op.mem.scale != 4 or op.mem.base != 0 or op.mem.index == 0:
            continue
        tab = op.mem.disp & 0xffffffff
        idx = op.mem.index
        # walk back for: byte load into idx (two-level), cmp bound, sub min
        level, btab, bound, lo = 1, None, None, 0
        for j in range(i - 1, max(i - 12, -1), -1):
            p = insns[j]
            if p.mnemonic in ('mov', 'movzx') and len(p.operands) == 2 and p.operands[1].type == capstone.x86.X86_OP_MEM \
                    and p.operands[1].size == 1 and btab is None and level == 1:
                m = p.operands[1].mem
                dst = p.reg_name(p.operands[0].reg) if p.operands[0].type == capstone.x86.X86_OP_REG else ''
                ixn = ins.reg_name(idx)
                same = dst and (dst == ixn or (len(dst) == 2 and dst[1] == 'l' and ixn[1] == dst[0]))
                if same and m.disp and m.index == 0 and m.base != 0:
                    level, btab = 2, m.disp & 0xffffffff
                    continue
            if p.mnemonic == 'cmp' and len(p.operands) == 2 and p.operands[1].type == capstone.x86.X86_OP_IMM and bound is None:
                bound = p.operands[1].imm & 0xffffffff
                continue
            if p.mnemonic == 'cmp' and len(p.operands) == 2 and p.operands[1].type == capstone.x86.X86_OP_REG and bound is None:
                creg = p.operands[1].reg
                for q in insns[max(j - 200, 0):j][::-1]:
                    if q.mnemonic == 'mov' and len(q.operands) == 2 and q.operands[0].type == capstone.x86.X86_OP_REG \
                            and q.operands[0].reg == creg:
                        if q.operands[1].type == capstone.x86.X86_OP_IMM:
                            bound = q.operands[1].imm & 0xffffffff
                        break
                    if q.mnemonic == 'xor' and len(q.operands) == 2 and q.operands[0].type == capstone.x86.X86_OP_REG \
                            and q.operands[0].reg == creg and q.operands[1].type == capstone.x86.X86_OP_REG \
                            and q.operands[1].reg == creg:
                        bound = 0
                        break
                continue
            if p.mnemonic in ('dec', 'inc') and bound is not None:
                lo = 1 if p.mnemonic == 'dec' else -1
                break
            if p.mnemonic in ('sub', 'add') and len(p.operands) == 2 and p.operands[1].type == capstone.x86.X86_OP_IMM and bound is not None:
                v = p.operands[1].imm
                lo = v if p.mnemonic == 'sub' else -v
                lo = ((lo + 2**31) % 2**32) - 2**31
                break
            if p.mnemonic in ('call', 'ret') or (p.mnemonic.startswith('j') and p.mnemonic not in ('ja', 'jae', 'jb', 'jbe', 'jg', 'jl')):
                break
        if bound is None or bound > 4096:
            out.append(dict(at=ins.address, level=level, R=None))
            continue
        R = bound + 1
        if level == 2:
            sel = [img.u8(btab + k) for k in range(R)]
            ntgt = max(sel) + 1
            tg = [img.u32(tab + 4 * k) for k in range(ntgt)]
            final = [tg[s] for s in sel]
        else:
            final = [img.u32(tab + 4 * k) for k in range(R)]
        # default target = the ja target of the bound check, approximated as the most common
        # target that is not reached by a run... use the ja instruction if found
        dflt = None
        for j in range(i - 1, max(i - 12, -1), -1):
            p = insns[j]
            if p.mnemonic == 'ja' and p.operands[0].type == capstone.x86.X86_OP_IMM:
                dflt = p.operands[0].imm
                break
        runs = 0
        prev = object()
        for t in final:
            if t != prev and t != dflt:
                runs += 1
            prev = t
        out.append(dict(at=ins.address, level=level, R=R, lo=lo, runs=runs, targets=len(set(final) - {dflt}),
                        holes=sum(1 for t in final if t == dflt)))
    return out


def thresh(R):
    return (3 * R - 13) // 4  # largest N that still gives two-level


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=os.path.join(REPO, 'build', 'reccmp.json'))
    ap.add_argument('--exe', default=os.path.join(REPO, 'build', 'LEGORacers2.exe'))
    ap.add_argument('--orig', default=lr2paths.EXE)
    ap.add_argument('--all', action='store_true', help='print matching switches too')
    ap.add_argument('addrs', nargs='*')
    a = ap.parse_args()
    rows = json.load(open(a.json))['data']
    o_img, r_img = Img(a.orig), Img(a.exe)
    sizes = {}
    for line in open(os.path.join(REPO, 'tools', 'orig_sizes.csv')):
        if line.startswith('0x'):
            k, v = line.strip().split(',')
            sizes[int(k, 16)] = int(v)
    rstarts = sorted(int(r['recomp'], 16) for r in rows if r.get('recomp'))
    want = {int(x, 16) for x in a.addrs}
    nsw = nmis = 0
    for r in rows:
        if r.get('library') or not r.get('recomp') or r.get('type', 1) != 1:
            continue
        oa, ra = int(r['address'], 16), int(r['recomp'], 16)
        if want and oa not in want:
            continue
        osz = sizes.get(oa)
        if not osz:
            continue
        nxt = next((s for s in rstarts if s > ra), ra + osz + 64)
        rsz = min(nxt - ra, osz * 2 + 64)
        try:
            os_ = switches(o_img, oa, osz)
        except IndexError:
            print(f"ERR {oa:#x} orig table read failed")
            continue
        try:
            rs = switches(r_img, ra, rsz)
        except IndexError:
            rs = []
        if not os_:
            if rs and r['matching'] < 1.0:
                print(f"EXTRA {oa:#x} {r['name'][:40]} orig has no table, ours has {len(rs)}: "
                      + ' '.join(f"L{t['level']} R={t.get('R')}" for t in rs))
            continue
        for k, s in enumerate(os_):
            nsw += 1
            t = rs[k] if k < len(rs) else None
            mism = t is None or t['level'] != s['level'] or t.get('R') != s.get('R')
            if mism:
                nmis += 1
            if not (mism or a.all):
                continue
            R = s.get('R')
            if R:
                T = thresh(R)
                imp = f"N<={T}" if s['level'] == 2 else f"N>={T + 1}"
                od = f"orig L{s['level']} R={R} lo={s['lo']} runs={s['runs']} tgts={s['targets']} holes={s['holes']}"
            else:
                T, imp, od = None, '?', f"orig L{s['level']} R=?"
            rd_ = 'ours MISSING' if t is None else (f"ours L{t['level']} R={t.get('R')} runs={t.get('runs')} tgts={t.get('targets')}")
            tag = 'MISMATCH' if mism else 'ok'
            print(f"{tag} {oa:#x} {r['name'][:40]:40s} {r['matching'] * 100:6.2f}  {od} | {rd_} | T={T} implied {imp}")
        if len(rs) > len(os_):
            print(f"EXTRA {oa:#x} {r['name'][:40]} ours has {len(rs) - len(os_)} extra table switch(es)")
    print(f"# switches in paired functions: {nsw}, mismatched level/R: {nmis}")


if __name__ == '__main__':
    main()
