"""slotlib.py (deep1-slot): shared helpers on top of tools/slotorder.py (library of slotwhy / slotcensus /
slotmember; `python tools/slotlib.py --selftest` checks the frame reader on the original and our exe).

- compile(unit, variant=None) -> list of parsed functions (slotorder.parse), temp dir under this scratch dir
- insn_offsets(va, exe) -> (per-instruction list [(addr, text, [entry-relative stack offsets])], ebp_frame, frame)
- pair_lines(addr) -> aligned (orig insn, our insn) pairs from reccmp.json's diff (equal-length change blocks)
- mapping / classification helpers used by slotcensus.py and slotwhy.py
Work files: build/work-slotwhy/so (LR2_WORK overrides). Needs the original exe (LR2_SHARED/iso/install) and, for
reccmp() / pair_lines(), the build's reccmp.json.
"""
import json
import os
import re
import shutil
import sys
import tempfile

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-slotwhy')
os.makedirs(HERE, exist_ok=True)
WT = ROOT
sys.path.insert(0, TOOLDIR)
import builddir  # noqa: E402
import slotorder as so  # noqa: E402
import tiepredict as tp  # noqa: E402

_real_mkdtemp = tempfile.mkdtemp
WORK = os.path.join(HERE, 'so')
os.makedirs(WORK, exist_ok=True)


class _TF:
    """redirect slotorder's temp dirs into this scratch dir (shared worktree rule)."""
    def __getattr__(self, k):
        return getattr(tempfile, k)

    @staticmethod
    def mkdtemp(prefix='so-', dir=None):
        return _real_mkdtemp(prefix=prefix, dir=WORK)


so.tempfile = _TF()
ORIG_EXE = os.path.join(tp.SHARED, 'iso', 'install', 'LEGO Racers 2.exe')
_RJ = None


def reccmp():
    global _RJ
    if _RJ is None:
        p = os.path.join(builddir.default(), 'reccmp.json')
        if not os.path.exists(p):
            sys.exit('slot tools: no %s (our side comes from the full build): run tools/cmp.sh' % p)
        d = json.load(open(p))['data']
        _RJ = dict((int(x['address'], 16), x) for x in d)
    return _RJ


def compile(unit, variant=None, keep=False):
    tmp = so.compile_unit(unit, variant)
    fns = so.parse(tmp)
    if not keep:
        shutil.rmtree(tmp, ignore_errors=True)
    return fns


def find_fn(fns, unit, addr):
    name, cls = tp.fn_filter(os.path.abspath(unit), '0x%x' % addr)
    c = [f for f in fns if name in f['name'] and (not cls or cls in f['name']) and f['path']]
    # prefer exact ?name@cls@@ match
    ex = [f for f in c if f['name'].startswith('?%s@%s' % (name, cls or ''))]
    return (ex or c)


# ------------------------------------------------------------------------------------------------------------------
def insn_offsets(addr, exe=None):
    """Like slotorder.orig_slots but per instruction: [(va, mnemonic op_str, [(entry_rel_offset, size)])]."""
    import capstone
    import pefile
    from capstone import x86 as X
    exe = exe or ORIG_EXE
    if not os.path.exists(exe):
        sys.exit('slot tools: no exe %s' % exe)
    pe = pefile.PE(exe, fast_load=True)
    data = open(exe, 'rb').read()
    base = pe.OPTIONAL_HEADER.ImageBase
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True

    def code(va, n):
        try:
            off = pe.get_offset_from_rva(va - base)
        except Exception:
            return b''
        return data[off:off + n]

    def callee_pop(va, hops=0):
        for x in md.disasm(code(va, 0x1000), va):
            if x.mnemonic == 'jmp' and x.address == va and x.operands[0].type == X.X86_OP_IMM and hops < 3:
                return callee_pop(x.operands[0].imm, hops + 1)
            if x.mnemonic == 'ret':
                return x.operands[0].imm if x.operands else 0
        return None

    ins = list(md.disasm(code(addr, 0x4000), addr))
    targets = set()
    end = len(ins)
    for i, x in enumerate(ins):
        if x.mnemonic.startswith('j') and x.operands and x.operands[0].type == X.X86_OP_IMM:
            targets.add(x.operands[0].imm)
        if x.mnemonic in ('ret', 'jmp') and i + 1 < len(ins):
            if not any(t >= ins[i + 1].address for t in targets):
                end = i + 1
                break
    ins = ins[:end]
    ebp_frame = len(ins) > 1 and ins[0].mnemonic == 'push' and ins[0].op_str == 'ebp' and ins[1].op_str == 'ebp, esp'
    popped = set(x.op_str for x in ins if x.mnemonic == 'pop')
    saved = set()
    frame = 0
    at = {}
    depth = pend = 0
    out = []
    for k, x in enumerate(ins):
        if x.address in at:
            depth, pend = at[x.address]
        offs = []
        for op in x.operands:
            if op.type == X.X86_OP_MEM and op.mem.index == 0 and op.mem.base:
                b = x.reg_name(op.mem.base)
                if b == 'esp' and not ebp_frame:
                    e = op.mem.disp - depth
                elif b == 'ebp' and ebp_frame:
                    e = op.mem.disp
                else:
                    continue
                offs.append((e, 0 if x.mnemonic == 'lea' else op.size))
        out.append((x.address, '%s %s' % (x.mnemonic, x.op_str), offs))
        mn = x.mnemonic
        if mn == 'push':
            depth += 4
            if x.op_str in ('ebx', 'esi', 'edi', 'ebp') and x.op_str in popped and x.op_str not in saved:
                saved.add(x.op_str)
            else:
                pend += 1
        elif mn == 'pop':
            depth -= 4
        elif mn in ('sub', 'add') and x.op_str.startswith('esp,') and x.operands[1].type == X.X86_OP_IMM:
            v = x.operands[1].imm
            if mn == 'sub':
                depth += v
                frame = frame or v
            else:
                depth -= v
                pend = max(0, pend - v // 4)
        elif mn == 'call':
            n = None
            if x.operands[0].type == X.X86_OP_IMM:
                n = callee_pop(x.operands[0].imm)
            nxt = ins[k + 1] if k + 1 < len(ins) else None
            if n is None:
                cdecl = nxt is not None and nxt.mnemonic == 'add' and nxt.op_str.startswith('esp,')
                n = 0 if cdecl else pend * 4
            n = min(n, pend * 4)
            depth -= n
            pend -= n // 4
        if mn.startswith('j') and x.operands and x.operands[0].type == X.X86_OP_IMM:
            at.setdefault(x.operands[0].imm, (depth, pend))
    if ebp_frame:
        frame = -min([e for a, t, oo in out for e, s in oo if e < 0] or [0])
    return out, ebp_frame, frame


STACKRE = re.compile(r'\[(esp|ebp)( [+-] (0x[0-9a-f]+|\d+))?\]')


def norm(t):
    t = t.split('\t')[0].strip()
    t = re.sub(r'\[(esp|ebp)( [+-] (0x[0-9a-f]+|\d+))?\]', '[S]', t)
    return t


def pair_lines(addr):
    """-> (pairs [(orig_va, our_va, orig_text, our_text)], unpaired_orig, unpaired_ours) over the reccmp diff."""
    e = reccmp().get(addr)
    if not e or not e.get('diff'):
        return [], 0, 0
    pairs = []
    uo = ur = 0
    for h, blocks in e['diff']:
        po, pr = [], []

        def flush():
            nonlocal uo, ur
            if len(po) == len(pr):
                for a, b in zip(po, pr):
                    pairs.append((int(a[0], 16), int(b[0], 16), a[1], b[1]))
            else:
                # try to align by normalized text (LCS)
                import difflib
                sm = difflib.SequenceMatcher(None, [norm(x[1]) for x in po], [norm(x[1]) for x in pr], autojunk=False)
                for tag, i1, i2, j1, j2 in sm.get_opcodes():
                    if tag == 'equal' or (tag == 'replace' and i2 - i1 == j2 - j1):
                        for a, b in zip(po[i1:i2], pr[j1:j2]):
                            pairs.append((int(a[0], 16), int(b[0], 16), a[1], b[1]))
                    else:
                        uo += i2 - i1
                        ur += j2 - j1
            po.clear()
            pr.clear()
        for b in blocks:
            for k, v in b.items():
                if k == 'both':
                    flush()
                    for r in v:
                        if r[0] and r[2]:
                            pairs.append((int(r[0], 16), int(r[2], 16), r[1], r[1]))
                elif k == 'orig':
                    po.extend(r for r in v if r[0])
                elif k == 'recomp':
                    pr.extend(r for r in v if r[0])
        flush()
    return pairs, uo, ur


def selftest():
    """the frame reader on 0x4d8950 (an FPO function, frame 0x1c in the original): the original and our exe give the
    same frame and the same per-instruction stack offsets (the function is at 100 in the build); SKIP (exit 3) when
    the function is not at 100 in the current reccmp.json."""
    oi, oebp, ofr = insn_offsets(0x4d8950)
    ok = not oebp and ofr == 0x1c and len(oi) > 100
    print('original 0x4d8950: %d instructions, %s frame 0x%x : %s' % (len(oi), 'ebp' if oebp else 'fpo', ofr,
                                                                        'OK' if ok else 'FAIL'))
    rj = reccmp().get(0x4d8950)
    if not rj or rj.get('matching') != 1.0:
        print('SELFTEST SKIP: 0x4d8950 not at 100 in this build (%s)' % (rj or {}).get('matching'))
        return 3
    ri, rebp, rfr = insn_offsets(int(rj['recomp'], 16), os.path.join(builddir.default(), 'LEGORacers2.exe'))
    same = [o for _, _, o in oi] == [o for _, _, o in ri] and rfr == ofr
    print('ours %s: %d instructions, frame 0x%x, stack offsets equal: %s' % (rj['recomp'], len(ri), rfr,
                                                                               'OK' if same else 'FAIL'))
    ok = ok and same
    print('SELFTEST', 'PASS' if ok else 'FAIL')
    return 0 if ok else 1


if __name__ == '__main__':
    if '--selftest' in sys.argv:
        sys.exit(selftest())
    print(__doc__)
    sys.exit(0 if ('-h' in sys.argv or '--help' in sys.argv) else 2)
