"""bitfieldscan.py - find members that were C bit fields in the original (rule K20).

Walks the ORIGINAL code of each function and flags the code shapes VC6 emits for bit-field access but plain mask
arithmetic in source does not (or rarely) produce, grouped by the object member they act on (base register +
displacement; resolved to Class+offset when the base is the function's `this`, taken from the reccmp name).

usage:
  python tools/bitfieldscan.py                    # rank members by reach over functions below 100%
  python tools/bitfieldscan.py --calibrate        # hit / false-positive rate per fingerprint on matched code
  python tools/bitfieldscan.py --func 0x4d9050    # list the hits of one function
  options: --json build/reccmp.json (default: newest of build/ and $LR2_SHARED/notes/), --kinds K1,K2 (restrict),
           --top N, --all (scan matched functions too in the ranking)

Fingerprints (kinds), strongest first:
  XORCOPY  `xor a,b; and a,M; xor a,b` = field-to-field copy ((a^b)&M)^b
  SIGN1    `and r,~b; xor r,b` (b one bit) = store of 1 into a SIGNED one-bit field `int x : 1` (rule K21)
  XORTEST  `xor a,b; test a,M` (M a run of 2+ bits) = field inequality between two words
  CONSTST  `and X,A; or X,B` with B's bits kept by A (A = ~(M & ~B)): constant store into a field wider than B
  BIT1ST   `and r,1; shl r,n` (n>0) feeding an `or`: a 1-bit field store from a computed value
  SHLSAR   `shl r,n; sar r,m` other than the 16/24 sign-extension pairs: signed field extract
  SHLSHR   `shl r,n; shr r,m` (m>=n): unsigned field extract through the top of the word
  FLDCMP   `and r,M; cmp r,C` with M a bit run not starting at bit 0 and C a non-zero value inside M: field compare
           against a constant in place
  INSERT   `and r,~M` then `or r,s` where s came from `shl s,lowbit(M)`: generic field insert (masks give it too)
  BYTEOP   byte-wide or/and/test on a memory byte at a non-zero byte offset of a word whose other bytes the same
           function also touches (weak)
The scan is linear (branches ignored); `this` = ecx at entry for methods, followed through register copies.
"""
import argparse, bisect, csv, glob, json, os, re, sys
from collections import defaultdict
import capstone
from capstone import x86

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SHARED = os.environ.get("LR2_SHARED", ROOT)
EXE = os.path.join(SHARED, "iso", "install", "LEGO Racers 2.exe")
BASE = 0x400000

R32 = {}
for _f, _ns in (("eax", "eax ax al ah"), ("ebx", "ebx bx bl bh"), ("ecx", "ecx cx cl ch"), ("edx", "edx dx dl dh"),
                ("esi", "esi si"), ("edi", "edi di"), ("ebp", "ebp bp"), ("esp", "esp sp")):
    for _n in _ns.split():
        R32[_n] = _f

STRONG = ("SIGN1", "XORCOPY", "XORTEST", "CONSTST", "BIT1ST", "SHLSAR", "SHLSHR", "FLDCMP")
ALLK = STRONG + ("INSERT", "BYTEOP")


def is_run(m):
    """contiguous non-empty run of set bits -> (low, width) else None"""
    m &= 0xffffffff
    if m == 0:
        return None
    lo = (m & -m).bit_length() - 1
    v = m >> lo
    if v & (v + 1):
        return None
    return lo, v.bit_length()


def load_json(path):
    if path is None:
        cands = [os.path.join(builddir.default(), "reccmp.json"), os.path.join(SHARED, "notes", "reccmp.json")]
        path = next(c for c in cands if os.path.exists(c))   # this tree's build first
    data = json.load(open(path, encoding="utf-8"))["data"]
    return [e for e in data if e.get("type") == 1], path


def load_sizes(funcs):
    sizes = {}
    p = os.path.join(HERE, "orig_sizes.csv")
    for row in csv.DictReader(open(p)):
        sizes[int(row["address"], 16)] = int(row["size"])
    starts = sorted(set(list(sizes) + [int(e["address"], 16) for e in funcs]))
    out = {}
    for e in funcs:
        a = int(e["address"], 16)
        i = bisect.bisect_right(starts, a)
        nxt = starts[i] if i < len(starts) else a + 0x1000
        out[a] = min(sizes.get(a, nxt - a), nxt - a, 0x8000)
    return out


class Scan:
    def __init__(self, exe):
        self.d = open(exe, "rb").read()
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True

    def func(self, addr, size, cls):
        """-> (hits: list of (kind, member, insaddr)), touched: set of members)"""
        o = addr - BASE
        ins = list(self.md.disasm(self.d[o:o + size], addr))
        this = {"ecx"} if cls else set()
        src = {}      # reg32 -> member key it was loaded from
        lastshl = {}  # reg32 -> shift count of the last shl into it
        hits, touched = [], set()
        bytes_by_word = defaultdict(set)

        def memkey(op):
            m = op.mem
            if m.base == 0 or m.index != 0:
                return None
            b = R32.get(ins_reg_name(m.base))
            if b in ("esp", "ebp"):
                return None
            if b in this:
                return "%s+0x%x" % (cls, m.disp)
            if b in src and "->" not in src[b] and ":?" not in src[b]:
                return "%s->+0x%x" % (src[b], m.disp)   # pointer member of this, then its member
            # unresolved pointer: group by the function's class (or "fn") and the displacement
            return "%s:?+0x%x" % (cls or "fn", m.disp)

        def ins_reg_name(r):
            return self.md.reg_name(r)

        def key_of(i, k):
            """member a register-or-memory operand k of instruction i refers to"""
            op = i.operands[k]
            if op.type == x86.X86_OP_MEM:
                return memkey(op)
            if op.type == x86.X86_OP_REG:
                return src.get(R32.get(ins_reg_name(op.reg)))
            return None

        def store_after(j, regs, n=8):
            for i in ins[j + 1:j + 1 + n]:
                if i.mnemonic == "mov" and len(i.operands) == 2 and i.operands[0].type == x86.X86_OP_MEM \
                        and i.operands[1].type == x86.X86_OP_REG and R32.get(ins_reg_name(i.operands[1].reg)) in regs:
                    return memkey(i.operands[0])
            return None

        def regof(i, k):
            op = i.operands[k]
            return R32.get(ins_reg_name(op.reg)) if op.type == x86.X86_OP_REG else None

        def imm(i, k):
            op = i.operands[k]
            return (op.imm & 0xffffffff) if op.type == x86.X86_OP_IMM else None

        def opsz(i, k):
            return i.operands[k].size

        def opid(i):
            """identity of the first operand: the 32-bit register (al and eax are one), else the memory text"""
            op = i.operands[0]
            if op.type == x86.X86_OP_REG:
                return R32.get(ins_reg_name(op.reg))
            return i.op_str.split(",")[0].split("ptr")[-1].strip()

        for j, i in enumerate(ins):
            mn = i.mnemonic
            ops = i.operands
            for k, op in enumerate(ops):
                if op.type == x86.X86_OP_MEM:
                    mk = memkey(op)
                    if mk:
                        touched.add(mk)
                        if op.size == 1:
                            m = op.mem
                            bytes_by_word[(R32.get(ins_reg_name(m.base)), m.disp & ~3)].add((m.disp & 3, j, k))
                        else:
                            bytes_by_word[(R32.get(ins_reg_name(op.mem.base)), op.mem.disp & ~3)].add((-1, j, k))
            two = len(ops) == 2
            # --- fingerprints ---
            if mn == "xor" and two and regof(i, 0) and regof(i, 1):
                a, b = regof(i, 0), regof(i, 1)
                if j + 2 < len(ins):
                    i1, i2 = ins[j + 1], ins[j + 2]
                    if i1.mnemonic == "and" and len(i1.operands) == 2 and regof(i1, 0) == a and imm(i1, 1) is not None \
                            and i2.mnemonic == "xor" and len(i2.operands) == 2 and regof(i2, 0) == a and regof(i2, 1) == b:
                        mk = store_after(j + 2, {a}) or src.get(b) or src.get(a)
                        hits.append(("XORCOPY", mk, i.address))
                    elif a != b and i1.mnemonic == "test" and len(i1.operands) == 2 and regof(i1, 0) == a \
                            and imm(i1, 1) is not None and is_run(imm(i1, 1)) and is_run(imm(i1, 1))[1] >= 2:
                        hits.append(("XORTEST", src.get(a) or src.get(b), i.address))
            if mn == "and" and two and imm(i, 1) is not None:
                A = imm(i, 1)
                full = (1 << (8 * opsz(i, 0))) - 1
                A &= full
                if A not in (0, full):
                    # CONSTST / INSERT: look for an or on the same operand
                    for jj in range(j + 1, min(j + 5, len(ins))):
                        i1 = ins[jj]
                        if i1.mnemonic == "or" and len(i1.operands) == 2 and opid(i1) == opid(i):
                            B = imm(i1, 1)
                            if B is not None:
                                B &= full
                                if B and (B & ~A & full) == 0 and is_run((~A | B) & full) and (~A & full) != 0:
                                    mk = key_of(i, 0) or (store_after(jj, {regof(i, 0)}) if regof(i, 0) else None)
                                    hits.append(("CONSTST", mk, i.address))
                            else:
                                s = regof(i1, 1)
                                run = is_run(~A & full)
                                if s and run and lastshl.get(s) == run[0] and run[0] > 0:
                                    mk = key_of(i, 0) or (store_after(jj, {regof(i, 0)}) if regof(i, 0) else None)
                                    hits.append(("INSERT", mk, i.address))
                            break
                    # SIGN1 (rule K21): `and r,~b; xor r,b` = store into a signed one-bit field (int x : 1)
                    r = regof(i, 0)
                    nb = ~A & full
                    if r and is_run(nb) and is_run(nb)[1] == 1:
                        for jj in range(j + 1, min(j + 3, len(ins))):
                            i1 = ins[jj]
                            if i1.mnemonic == "xor" and len(i1.operands) == 2 and regof(i1, 0) == r \
                                    and imm(i1, 1) is not None and (imm(i1, 1) & 0xffffffff) & full == nb:
                                hits.append(("SIGN1", src.get(r) or store_after(jj, {r}), i.address))
                                break
                    # BIT1ST
                    if A == 1 and r:
                        for jj in range(j + 1, min(j + 4, len(ins))):
                            i1 = ins[jj]
                            if i1.mnemonic == "shl" and regof(i1, 0) == r and imm(i1, 1):
                                hits.append(("BIT1ST", store_after(jj, {r, "eax", "ecx", "edx", "ebx", "esi", "edi"}, 6), i.address))
                                break
                    # FLDCMP
                    run = is_run(A)
                    if r and run and run[0] > 0 and j + 1 < len(ins):
                        i1 = ins[j + 1]
                        if i1.mnemonic == "cmp" and len(i1.operands) == 2 and regof(i1, 0) == r:
                            C = imm(i1, 1)
                            if C and (C & ~A) == 0 and not (C == A and run[1] == 1):
                                hits.append(("FLDCMP", src.get(r), i.address))
            if mn == "shl" and two and regof(i, 0) and imm(i, 1) is not None:
                r, n = regof(i, 0), imm(i, 1)
                if j + 1 < len(ins):
                    i1 = ins[j + 1]
                    if i1.mnemonic in ("sar", "shr") and len(i1.operands) == 2 and regof(i1, 0) == r and imm(i1, 1) is not None:
                        m = imm(i1, 1)
                        if i1.mnemonic == "sar" and not (n == m and n in (16, 24)):
                            hits.append(("SHLSAR", src.get(r), i.address))
                        elif i1.mnemonic == "shr" and m >= n and opsz(i, 0) == 4 and not (n == m and n in (16, 24)):
                            hits.append(("SHLSHR", src.get(r), i.address))
            # --- register state ---
            if two and ops[0].type == x86.X86_OP_REG:
                dst = R32.get(ins_reg_name(ops[0].reg))
                if mn in ("mov", "movzx", "movsx"):
                    s1 = ops[1]
                    mk0 = memkey(s1) if s1.type == x86.X86_OP_MEM else None
                    this.discard(dst)
                    src.pop(dst, None)
                    if s1.type == x86.X86_OP_REG:
                        sr = R32.get(ins_reg_name(s1.reg))
                        if mn == "mov" and sr in this:
                            this.add(dst)
                        if sr in src:
                            src[dst] = src[sr]
                    elif mk0:
                        src[dst] = mk0
                    lastshl.pop(dst, None)
                elif mn == "shl" and imm(i, 1) is not None:
                    lastshl[dst] = imm(i, 1)
                elif mn in ("lea", "pop", "xor", "sub") and not (mn in ("xor", "sub") and ops[1].type == x86.X86_OP_IMM):
                    this.discard(dst); src.pop(dst, None); lastshl.pop(dst, None)
                elif mn in ("and", "or", "sar", "shr", "add", "xor", "sub", "not", "neg", "inc", "dec", "test", "cmp"):
                    pass
                else:
                    this.discard(dst); src.pop(dst, None); lastshl.pop(dst, None)
            elif len(ops) == 1 and ops[0].type == x86.X86_OP_REG and mn in ("pop", "inc", "dec", "not", "neg"):
                if mn == "pop":
                    dst = R32.get(ins_reg_name(ops[0].reg))
                    this.discard(dst); src.pop(dst, None)
            if mn == "call":
                for r in ("eax", "ecx", "edx"):
                    this.discard(r); src.pop(r, None); lastshl.pop(r, None)
        # BYTEOP: byte or/and/test at byte offset != 0 of a word also touched another way
        for (b, w), s in bytes_by_word.items():
            offs = {x[0] for x in s}
            if len(offs) >= 2:
                for off, jj, k in s:
                    if off > 0 and ins[jj].mnemonic in ("or", "and", "test") and k == 0:
                        mk = memkey(ins[jj].operands[k])
                        if mk:
                            hits.append(("BYTEOP", "%s+0x%x" % (cls, w) if cls and b in ("ecx",) else mk, ins[jj].address))
        return hits, touched


def src_index():
    """-> {addr: (file, body text)} from // FUNCTION: markers"""
    out = {}
    for f in glob.glob(os.path.join(ROOT, "src", "*.cpp")):
        t = open(f, encoding="latin-1").read()
        ms = list(re.finditer(r"// FUNCTION: LEGORACERS2 (0x[0-9a-f]+)", t))
        for n, m in enumerate(ms):
            end = ms[n + 1].start() if n + 1 < len(ms) else len(t)
            out[int(m.group(1), 16)] = (os.path.basename(f), t[m.end():end])
    return out


def bitfield_names():
    names, plain = set(), set()
    for f in glob.glob(os.path.join(ROOT, "src", "*.h")) + glob.glob(os.path.join(ROOT, "src", "*.cpp")):
        for line in open(f, encoding="latin-1"):
            s = line.split("//")[0]
            m = re.match(r"\s*(?:unsigned|signed|int|short|char|bool|long|BOOL|DWORD|WORD|BYTE|u?int\d+_t|U\d+|S\d+)[\w\s]*?\b(\w+)\s*:\s*\d+\s*;", s)
            if m:
                names.add(m.group(1))
            else:
                m = re.match(r"\s*[\w:<>\*\s]+?\b(m_\w+)\s*(?:\[[^\]]*\])?\s*;", s)
                if m:
                    plain.add(m.group(1))
    return names - plain


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json")
    ap.add_argument("--calibrate", action="store_true")
    ap.add_argument("--func")
    ap.add_argument("--kinds")
    ap.add_argument("--top", type=int, default=40)
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--known", default="0x4d9050,0x4d9160,0x4d92a0,0x4d9610,0x4d9970,0x4d9f20,0x4da020,0x4da540,"
                                       "0x4db920,0x4dbbe0,0x4dc000,0x4abe50,0x4abe80",
                    help="functions known to use bit fields in the original (calibration positives)")
    a = ap.parse_args()
    kinds = set(a.kinds.split(",")) if a.kinds else set(STRONG) | {"INSERT"}
    funcs, jpath = load_json(a.json)
    sizes = load_sizes(funcs)
    sc = Scan(EXE)

    def cls_of(e):
        n = e.get("name", "")
        n = re.sub(r"<[^<>]*>", "", n)
        return n.rsplit("::", 1)[0] if "::" in n else None

    if a.func:
        addr = int(a.func, 16)
        e = next(e for e in funcs if int(e["address"], 16) == addr)
        hits, touched = sc.func(addr, sizes[addr], cls_of(e))
        print("%s %s %.2f%% size %d" % (e["address"], e["name"], 100 * e["matching"], sizes[addr]))
        for k, mk, ia in hits:
            if k in kinds:
                print("  %-8s %-28s 0x%x" % (k, mk, ia))
        return

    res = {}
    for e in funcs:
        addr = int(e["address"], 16)
        exact = e["matching"] >= 1.0 or e.get("effective")
        if not (a.calibrate or a.all) and exact:
            continue
        try:
            res[addr] = (e, sc.func(addr, sizes[addr], cls_of(e)), exact)
        except Exception as ex:  # odd bytes
            continue

    if a.calibrate:
        si = src_index()
        bf = bitfield_names()
        pat = re.compile(r"(?:\.|->)\s*(%s)\b" % "|".join(sorted(bf, key=len, reverse=True)))
        known = {int(x, 16) for x in a.known.split(",") if x}
        pos_m, pos_e, neg = [], [], []
        # source that spells a field by hand: (x & 1) << n, (w >> n) & m, ((a ^ b) & m) ^ ...
        emu = re.compile(r"&\s*1u?\)\s*<<|>>\s*\d+\)\s*&\s*(?:1|0x[0-9a-fA-F]+)\b|\^\s*[\w>.-]+\)\s*&")
        for addr, (e, (hits, _), exact) in res.items():
            if addr in known:
                continue
            if not exact or addr not in si:
                continue
            body = si[addr][1]
            if pat.search(body):
                pos_m.append(addr)
            elif emu.search(body):
                pos_e.append(addr)
            else:
                neg.append(addr)
        print("json: %s; bit-field member names in src: %d" % (jpath, len(bf)))
        print("sets: known(b219)=%d, matched-with-bitfield-refs=%d, matched mask-emulated fields=%d, matched-other=%d"
              % (len(known), len(pos_m), len(pos_e), len(neg)))
        print("%-8s %10s %12s %12s %12s" % ("kind", "known hit", "pos hit", "emulated", "neg (FP)"))
        for k in ALLK + ("STRONG",):
            ks = set(STRONG) if k == "STRONG" else {k}
            def hit(addr):
                if addr not in res:
                    return False
                return any(h[0] in ks for h in res[addr][1][0])
            kh = sum(hit(x) for x in known)
            ph = sum(hit(x) for x in pos_m)
            nh = sum(hit(x) for x in neg)
            eh = sum(hit(x) for x in pos_e)
            print("%-8s %5d/%-4d %6d/%-5d %6d/%-5d %6d/%-5d (%.1f%%)" % (k, kh, len(known), ph, len(pos_m), eh, len(pos_e),
                                                                     nh, len(neg),
                                                          100.0 * nh / max(1, len(neg))))
        fps = [x for x in neg if any(h[0] in STRONG for h in res[x][1][0])]
        print("strong-kind FP functions (matched, no bit-field refs in source):")
        for x in fps[:30]:
            print("  0x%x %-40s %s" % (x, res[x][0]["name"][:40], sorted({h[0] for h in res[x][1][0] if h[0] in STRONG})))
        miss = [x for x in pos_m if not any(h[0] in STRONG for h in res[x][1][0])]
        print("positives without a strong hit: %d (first 10: %s)" % (len(miss), " ".join("0x%x" % x for x in miss[:10])))
        return

    # ranking over unmatched functions. A hit on an original instruction that sits in an orig-only diff row is
    # LIVE (our source does not reproduce it yet); hits in matching rows are already reproduced: not a lead.
    def orig_only(e):
        s = set()
        for hunk in e.get("diff") or []:
            for blk in hunk[1]:
                for r in blk.get("orig", []):
                    if r and r[0]:
                        s.add(int(r[0], 16))
        return s

    flagged = defaultdict(lambda: defaultdict(int))
    live = defaultdict(int)
    touch_f = defaultdict(set)
    for addr, (e, (hits, touched), exact) in res.items():
        oo = orig_only(e) if not exact else set()
        for mk in touched:
            if not exact:
                touch_f[mk].add(addr)
        for k, mk, ia in hits:
            if k in kinds and mk:
                flagged[mk][k] += 1
                if k in STRONG and ia in oo:
                    live[mk] += 1
    rows = []
    for mk, ks in flagged.items():
        fs = touch_f.get(mk, set())
        hitf = {addr for addr, (e, (hits, _), ex) in res.items() if any(h[1] == mk and h[0] in kinds for h in hits)}
        nbytes = sum(sizes[x] for x in fs)
        rows.append((len(fs), nbytes, mk, dict(ks), sorted(hitf)))
    rows.sort(key=lambda r: (-live[r[2]], -sum(v for k, v in r[3].items() if k in STRONG), -r[0], -r[1]))
    print("json: %s; functions scanned: %d" % (jpath, len(res)))
    print("member keys: Class+off = this's member; Class+off->+d = member of a pointer member; Class:?+d = unresolved"
          " base inside a Class method (pooled by the caller's class, NOT the pointee: resolve by hand)")
    print("%-34s %4s %5s %7s  kinds / flagged functions" % ("member", "live", "fns", "bytes"))
    for nf, nb, mk, ks, hf in rows[:a.top]:
        print("%-34s %4d %5d %7d  %s  %s" % (mk, live[mk], nf, nb, " ".join("%s:%d" % kv for kv in sorted(ks.items())),
                                        " ".join("0x%x" % x for x in hf[:8])))


if __name__ == "__main__":
    main()
