"""DWARF v1 `.line` reader for the PS2 ELF: per function, the source line order of its code (worker ps2dw1).

  python tools/ps2/lines.py                 # coverage summary: which functions carry line tables
  python tools/ps2/lines.py --fn NAME       # one function: address -> source line runs, plus line order
  python tools/ps2/lines.py --all           # every covered function, compact line sequence

Measured (2026-11-28): SLUS_200.42 has a `.line` section (4054 bytes) but it covers ONLY the compilation units
that carry `.debug` DIEs: Overlay\\Font.cpp, Overlay\\Loading Screens.cpp, three gcc_wrapper.c stubs and crt0.s.
Every other game file was built without -g, so there is no line information for them. Each sub-CU (one per
function, AT_stmt_list 0x106 = offset into .line) has a table: u32 length (incl. header), u32 base address, then
10-byte entries (u32 line, u16 column or 0xffff, u32 address delta from base).

Line numbers are the ORIGINAL source line numbers of Font.cpp / Loading Screens.cpp (and of headers for
inlined code: an inline from a header shows up as a jump to that header's line range; the table carries no
file index, so out-of-range lines are labelled "elsewhere").
Derived facts only: nothing from the disc is written into the repository.
"""
import argparse, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import elf32, dwarf1


def read_tables(elf):
    sec = next(s for s in elf.sections if s.name == '.line')
    raw = elf.data[sec.offset:sec.offset + sec.size]
    return raw


def table_at(raw, off):
    ln, base = struct.unpack_from('<II', raw, off)
    rows = []
    p = off + 8
    while p + 10 <= off + ln:
        line, col, delta = struct.unpack_from('<IHI', raw, p)
        p += 10
        rows.append((base + delta, line, None if col == 0xffff else col))
    return base, rows


def functions(d=None):
    """[(name, mangled, file, lowpc, highpc, rows)] for every CU with a line table."""
    d = d or dwarf1.Dwarf()
    raw = read_tables(d.elf)
    out = []
    for cu in d.order:
        if cu.tag != 0x11 or dwarf1.AT_STMT not in cu.at:
            continue
        base, rows = table_at(raw, cu.at[dwarf1.AT_STMT])
        subs = [x for x in d.order if x.cu is cu and x.tag in (0x6, 0x14)]
        nm = subs[0].name if subs else '?'
        mg = subs[0].at.get(dwarf1.MW_MANGLED, nm) if subs else '?'
        f = cu.at.get(dwarf1.AT_NAME, '?').split('\\')[-1]
        out.append((nm, mg, f, cu.at.get(dwarf1.AT_LOWPC), cu.at.get(dwarf1.AT_HIGHPC), rows))
    return out


def line_runs(rows, hi=None):
    """Collapse consecutive rows with the same line: [(addr_start, addr_end, line)]."""
    runs = []
    for i, (a, l, c) in enumerate(rows):
        if l == 0:
            continue
        if runs and runs[-1][2] == l:
            continue
        runs.append([a, None, l])
    for i in range(len(runs)):
        runs[i][1] = runs[i + 1][0] if i + 1 < len(runs) else hi
    return [tuple(r) for r in runs]


def line_order(rows, body_range=None):
    """Lines in address order, dedup consecutive; lines outside body_range (lo, hi) marked with '*' (inline)."""
    seq = []
    for a, l, c in rows:
        if l == 0:
            continue
        tag = l
        if body_range and not (body_range[0] <= l <= body_range[1]):
            tag = '*%d' % l
        if not seq or seq[-1] != tag:
            seq.append(tag)
    return seq


_SYMS = None


def _symname(elf, addr):
    global _SYMS
    if _SYMS is None:
        _SYMS = {}
        for s in elf.symbols:
            if s.value and s.name and s.value not in _SYMS:
                _SYMS[s.value] = s.name
    return _SYMS.get(addr)


def _short(name):
    try:
        import mwdemangle
        return mwdemangle.demangle(name) or name
    except Exception:
        return name


def run_refs(elf, s, e):
    """Per address range: callee names (jal), 'vcall' (jalr), data symbols from lui/addiu|lw pairs, branches."""
    out = []
    hi = {}
    a = s
    while a < e:
        w = elf.u32(a)
        a += 4
        if w is None:
            break
        op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xffff
        if op == 3:
            t = ((a - 4) & 0xf0000000) | ((w & 0x3ffffff) << 2)
            out.append(_short(_symname(elf, t) or '%#x' % t))
        elif op == 0 and (w & 0x3f) == 9:
            out.append('vcall')
        elif op == 0xf:
            hi[rt] = imm << 16
        elif op in (9, 0x23, 0x2b, 0x31, 0x39) and rs in hi:
            v = (hi[rs] + (imm - 0x10000 if imm & 0x8000 else imm)) & 0xffffffff
            n = _symname(elf, v)
            if n:
                out.append('&' + _short(n))
        elif op in (4, 5, 1, 6, 7, 0x14, 0x15) or (op == 0x11 and rs == 8):
            out.append('br')
    return out


REG = ['zero', 'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7',
       's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 't8', 't9', 'k0', 'k1', 'gp', 'sp', 'fp', 'ra']
_ST = {0x28: 'sb', 0x29: 'sh', 0x2b: 'sw', 0x39: 'swc1', 0x3f: 'sd', 0x1f: 'sq'}
_LD = {0x20: 'lb', 0x24: 'lbu', 0x21: 'lh', 0x25: 'lhu', 0x23: 'lw', 0x31: 'lwc1', 0x37: 'ld', 0x1e: 'lq'}


def statements(elf, rows, hi):
    """{line: [events]} in address order inside each line: call X / vcall / st off(reg) / ld off(reg) / br / k=float."""
    out = {}
    lui = {}
    for s, e, l in line_runs(rows, hi):
        ev = out.setdefault(l, [])
        for r in run_refs(elf, s, e or s):
            ev.append(('call ' + r) if not r.startswith('&') and r not in ('br', 'vcall') else r)
        a = s
        while a < (e or s):
            w = elf.u32(a)
            a += 4
            op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xffff
            simm = imm - 0x10000 if imm & 0x8000 else imm
            if op in _ST and rs != 29:
                ev.append('st %#x(%s)' % (simm & 0xffffffff if simm >= 0 else simm, REG[rs]))
            elif op in _LD and rs != 29 and rs not in lui:
                ev.append('ld %#x(%s)' % (simm, REG[rs]))
            elif op == 0xf:
                lui[rt] = imm
            elif op == 0xd and rs in lui:  # ori after lui: float constant?
                v = (lui[rs] << 16) | imm
                ev.append('k=%.6g' % struct.unpack('<f', struct.pack('<I', v))[0])
            elif op == 0x11 and rs == 4 and rt in lui:  # mtc1 of a lui-only constant
                ev.append('k=%.6g' % struct.unpack('<f', struct.pack('<I', lui[rt] << 16))[0])
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--fn')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--stmts', action='store_true', help='with --fn: per source line (line order), calls/stores/loads')
    ap.add_argument('--asm',action='store_true', help='with --fn: MIPS code per line (terminal only; never commit)')
    a = ap.parse_args()
    d = dwarf1.Dwarf()
    fs = functions(d)
    if a.fn:
        for nm, mg, f, lo, hi, rows in fs:
            if (a.fn in (nm, mg) or a.fn in mg) and a.stmts:
                print('%s  %s' % (f, mg))
                st = statements(d.elf, rows, hi)
                for l in sorted(st):
                    print('  line %-4d %s' % (l, ' '.join(x for x in st[l] if x != 'br') or '-'))
                continue
            if a.fn in (nm, mg) or a.fn in mg:
                print('%s  %s  %s  %#x-%#x  %d rows' % (f, nm, mg, lo or 0, hi or 0, len(rows)))
                for s, e, l in line_runs(rows, hi):
                    refs = run_refs(d.elf, s, e or s)
                    print('  %#x-%#x  (%3d B)  line %-4d %s' % (s, e or 0, (e or s) - s, l, ' '.join(refs)))
                    if a.asm:
                        import capstone
                        md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS64 + capstone.CS_MODE_LITTLE_ENDIAN)
                        for ins in md.disasm(d.elf.read(s, (e or s) - s), s):
                            print('        %s %s' % (ins.mnemonic, ins.op_str))
        return
    tot = 0
    for nm, mg, f, lo, hi, rows in fs:
        tot += len(rows)
        seq = line_order(rows)
        if a.all:
            print('%-22s %-48s %4d B  %s' % (f, mg, (hi or 0) - (lo or 0), ' '.join(map(str, seq))))
        else:
            print('%-22s %-48s %4d B  %3d rows  lines %s-%s' % (f, mg, (hi or 0) - (lo or 0), len(rows),
                  min([r[1] for r in rows if r[1]] or [0]), max([r[1] for r in rows] or [0])))
    print('%d functions with line tables, %d rows' % (len(fs), tot))


if __name__ == '__main__':
    main()
