"""Classify every near-miss (lo <= match < 1) of a reccmp JSON by the kind of diff.
usage: python classify.py reccmp.json [--lo 0.9] [--out classes.tsv] [--src SRC]
Classes (first normalisation level at which orig-only and ours-only instruction multisets agree):
  reorder     same instructions, different order (pure scheduling)
  stackslot   + [esp+N] offsets differ
  addrorder   + order of terms inside [] differs (lea / address operand order)
  fpcommute   + x87 operand roles swapped (fld A; fmul B vs fld B; fmul A)
  regswap     + registers renamed
  symbol      + only symbol / address / immediate operands differ (data naming artefact or constant)
  shape       instruction multisets differ even then (different code)
"""
import collections
import json
import os
import re
import sys
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
import lr2paths

REG = r"\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?[sb]p)\b"
REG32 = {"al": "eax", "ah": "eax", "ax": "eax", "bl": "ebx", "bh": "ebx", "bx": "ebx", "cl": "ecx", "ch": "ecx", "cx": "ecx",
         "dl": "edx", "dh": "edx", "dx": "edx", "si": "esi", "di": "edi", "bp": "ebp", "sp": "esp"}
LIB_FILES = ("vorbis", "ogg", "wxlist", "strmbase", "crt", "amfilter", "mdct", "codebook", "floor", "res0", "bitwise", "framing")


def clean(s):
    s = s.split("\t")[0].strip()
    m = re.match(r"^(j\w+|call|loop\w*)\s+(-?0x[0-9a-f]+|-?\d+)$", s)
    if m:
        return m.group(1) + " REL"
    return s


def n_stack(s):
    return re.sub(r"\[esp( [+-] 0x[0-9a-f]+| [+-] \d+)?\]", "[esp+S]", s)


def n_addr(s):
    def f(m):
        inner = m.group(1)
        terms = re.split(r" \+ ", inner)
        return "[" + " + ".join(sorted(terms)) + "]"
    return re.sub(r"\[([^\]]+)\]", f, s)


def n_fp(s):
    # fld X / fmul X / fadd X -> operand role dropped for commutative ops and loads
    m = re.match(r"^(fld|fmul|fadd|fild)\s+(.*)$", s)
    if m and "st(" not in m.group(2):
        return "FPLOADOP " + m.group(2)
    m = re.match(r"^(fmulp|faddp|fmul|fadd)\s+st\(\d\)(, st\(\d\))?$", s)
    if m:
        return "FPOP"
    return s


def n_reg(s):
    s = re.sub(REG, "R", s)
    return s


def n_sym(s):
    parts = s.split(None, 1)
    if len(parts) < 2:
        return s
    ops = parts[1]
    ops = re.sub(r"<[^>]*>", "SYM", ops)
    ops = re.sub(r"-?0x[0-9a-f]+", "N", ops)
    ops = re.sub(r"(?<![\w.])-?\d+(?![\w)])", "N", ops)
    ops = re.sub(r"[A-Za-z_?@$][\w:?@$<>~ ,*&()\[\]-]*(?=\]|$|,)", lambda m: m.group(0) if re.fullmatch(REG + r"|R|N|SYM|st\(\d\)|[sdq]?word ptr.*|byte ptr.*|.*\b(ptr|R|N)\b.*", m.group(0)) else "SYM", ops)
    return parts[0] + " " + ops


LEVELS = [("reorder", lambda s: s), ("stackslot", n_stack), ("addrorder", n_addr), ("fpcommute", n_fp),
          ("regswap", n_reg), ("symbol", n_sym)]


def kind_of(ins):
    mn = ins.split()[0]
    if mn == "mov":
        ops = ins.split(None, 1)[1]
        a, _, b = ops.partition(", ")
        if "[" in a:
            return "store"
        if "[" in b:
            return "load"
        if re.fullmatch(REG, b.strip()):
            return "regmove"
        return "const"
    if mn in ("xor", "sub") and len(set(re.findall(REG, ins))) == 1 and ins.count(",") == 1:
        return "zero"
    if mn == "lea":
        return "lea"
    if mn.startswith("f"):
        return "fp"
    if mn in ("push", "pop"):
        return mn
    if mn in ("add", "sub") and "esp" in ins:
        return "espadj"
    if mn in ("inc", "dec", "add", "sub", "imul", "shl", "sar", "shr", "and", "or", "neg", "not"):
        return "arith"
    if mn in ("cmp", "test"):
        return "cmp"
    if mn.startswith("j"):
        return "jump"
    return mn


def classify(diff):
    O, R = [], []
    nh = 0
    for _hdr, groups in diff or []:
        for g in groups:
            if "both" in g:
                continue
            if g.get("orig") or g.get("recomp"):
                nh += 1
            O += [clean(x[1]) for x in g.get("orig", [])]
            R += [clean(x[1]) for x in g.get("recomp", [])]
    if not O and not R:
        return "nodiff", {}, O, R
    fo, fr = list(O), list(R)
    cls = "shape"
    for name, fn in LEVELS:
        fo = [fn(x) for x in fo]
        fr = [fn(x) for x in fr]
        if collections.Counter(fo) == collections.Counter(fr):
            cls = name
            break
    info = {"n_orig": len(O), "n_ours": len(R), "hunks": nh}
    if cls != "reorder":
        info["reordered"] = (fo != fr) if cls != "shape" else None
    kinds = collections.Counter(kind_of(x) for x in O)
    info["kinds"] = dict(kinds)
    return cls, info, O, R


def ann_index(src):
    idx = {}
    if not src:
        return idx
    for fn in lr2paths.src_names(srcdir=src):
        if not fn.endswith((".cpp", ".c", ".h")):
            continue
        try:
            txt = open(lr2paths.srcfile(fn, src), errors="replace").read()
        except OSError:
            continue
        for m in re.finditer(r"//\s*(FUNCTION|STUB|SYNTHETIC|LIBRARY):\s*LEGORACERS2\s+0x([0-9a-fA-F]+)", txt):
            idx[int(m.group(2), 16)] = (fn, m.group(1))
    return idx


def main():
    args = sys.argv[1:]
    path = args[0]
    lo = float(args[args.index("--lo") + 1]) if "--lo" in args else 0.9
    out = args[args.index("--out") + 1] if "--out" in args else None
    src = args[args.index("--src") + 1] if "--src" in args else None
    idx = ann_index(src)
    data = json.load(open(path))["data"]
    rows = []
    for r in data:
        m = r.get("matching", 0)
        if not (lo <= m < 1.0) or r.get("type", 1) != 1:
            continue
        a = int(r["address"], 16)
        fn, kind = idx.get(a, ("?", "?"))
        if kind == "LIBRARY" or any(k in fn.lower() for k in LIB_FILES):
            continue
        cls, info, O, R = classify(r.get("diff"))
        rows.append((a, m, cls, fn, r["name"], info, bool(r.get("effective")), O, R))
    by = collections.Counter(x[2] for x in rows)
    print("near-misses %.2f..<1: %d" % (lo, len(rows)))
    for k, v in by.most_common():
        eff = sum(1 for x in rows if x[2] == k and x[6])
        small = sum(1 for x in rows if x[2] == k and x[5].get("n_orig", 0) + x[5].get("n_ours", 0) <= 8)
        print("  %-10s %4d  (reccmp-effective %d, <=8 differing insns %d)" % (k, v, eff, small))
    # reorder sub-kinds
    sub = collections.Counter()
    for x in rows:
        if x[2] == "reorder":
            ks = x[5]["kinds"]
            sub["+".join(sorted(ks))] += 1
    print("reorder: kinds of moved instructions")
    for k, v in sub.most_common(25):
        print("  %4d %s" % (v, k))
    units = collections.defaultdict(collections.Counter)
    for x in rows:
        units[x[3]][x[2]] += 1
    print("per unit (top 40 by count)")
    for u, c in sorted(units.items(), key=lambda kv: -sum(kv[1].values()))[:40]:
        print("  %-28s %3d  %s" % (u, sum(c.values()), dict(c)))
    if out:
        with open(out, "w") as fh:
            for x in sorted(rows):
                fh.write("0x%x\t%.4f\t%s\t%s\t%s\t%d\t%d\t%s\t%s\n" % (x[0], x[1], x[2], x[3], x[4], x[5].get("n_orig", 0), x[5].get("n_ours", 0), "eff" if x[6] else "", json.dumps(x[5].get("kinds", {}))))
        with open(out + ".diffs.txt", "w") as fh:
            for x in sorted(rows):
                fh.write("=== 0x%x %.2f%% %s %s %s\n" % (x[0], x[1] * 100, x[2], x[3], x[4]))
                for o in x[7]:
                    fh.write("  - " + o + "\n")
                for o in x[8]:
                    fh.write("  + " + o + "\n")


if __name__ == "__main__":
    main()
