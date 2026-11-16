"""regwhy.py 0xADDR [--src FILE] [--all] [--scratch]: explain a callee-saved register difference with the VC6 colour
model (notes/vc6_register_allocation.md). STATIC ESTIMATOR, no instrumentation. Always ends with the reg3
scratch-register report (eax/ecx/edx round-robin of the local pass: first differing pick, rotation vs isolated
skip, rules R21/R22/R26); --scratch prints only that.

- ours: our unit is compiled with the build's own flags + /FAs (unmodified compiler); the original: tools/x86dis.py.
- both listings are cut into basic blocks (labels / jump targets / after jumps), loop depth from back edges
  (natural-loop approximation: the blocks between a backward jump's target and the jump, in layout order).
- a "web" = one value in esi/edi/ebx/ebp: from a write of the register to the next write (layout order).
- priority estimate per web = sum over blocks of 2*refs*N_b*2^depth (referenced) - N_b*2^depth (live through, not
  referenced), N_b = number of distinct registers referenced in the block (proxy for "values referenced").

Limits: the listings are AFTER allocation, splitting and rematerialisation, so (1) a web is a split piece, not the
compiler's whole live range; (2) N_b counts registers, not IL values (a temp reused in eax counts once); (3)
ranges the compiler kept in memory are invisible; (4) loop depth is approximated by layout. Use the ranking
DIFFERENCES between ours and the original, not the absolute numbers.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, ".."))
SHARED = os.environ.get("LR2_SHARED", ROOT)
EXE = os.path.join(SHARED, "iso", "install", "LEGO Racers 2.exe")
CS = ("esi", "edi", "ebx", "ebp")
ALLREG = ("eax", "ecx", "edx", "ebx", "esi", "edi", "ebp")
SUB = {"al": "eax", "ah": "eax", "ax": "eax", "cl": "ecx", "ch": "ecx", "cx": "ecx", "dl": "edx", "dh": "edx",
       "dx": "edx", "bl": "ebx", "bh": "ebx", "bx": "ebx", "si": "esi", "di": "edi", "bp": "ebp"}
REG_RE = re.compile(r"\b(e[abcd]x|e[sd]i|ebp|[abcd][lhx]|si|di|bp)\b")


def find_function(addr):
    pat = re.compile(r"//\s*FUNCTION:\s*LEGORACERS2\s+0x%x\b" % addr, re.I)
    for dp, _, fs in os.walk(os.path.join(ROOT, "src")):
        for f in fs:
            if not f.endswith(".cpp"):
                continue
            p = os.path.join(dp, f)
            lines = open(p, errors="replace").read().splitlines()
            for i, l in enumerate(lines):
                if pat.search(l):
                    for j in range(i + 1, min(i + 4, len(lines))):
                        m = re.search(r"(?:(\w+)::)?(~?\w+)\s*\(", lines[j])
                        if m:
                            name = m.group(2) if not m.group(1) else "%s@%s" % (m.group(2), m.group(1))
                            return os.path.relpath(p, os.path.join(ROOT, "src")).replace("\\", "/"), name, j + 1
    raise SystemExit("no // FUNCTION annotation for 0x%x" % addr)


def our_listing(unit, name, text=None):
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    sys.path.insert(0, os.path.join(SHARED, "notes", "scratch_keep", "sched1"))
    sys.path.insert(0, os.path.join(ROOT, "scr", "sched1"))
    import sx  # the scratch harness (notes/scratch_keep/sched1): the build's exact compile command
    h = sx.Harness(root=ROOT, scorer=False)
    src = h.src(unit)
    d = os.path.join(h.work, "regwhy")
    os.makedirs(d, exist_ok=True)
    asm = os.path.join(d, os.path.basename(unit) + ".asm")
    if h.compile(src, text=text, add=("/FAs", "/Fa" + asm), tag="regwhy") is None:
        raise SystemExit(h.last_log[-2000:])
    a = open(asm, errors="replace").read()
    for m in re.finditer(r"^(\S+)\s+PROC NEAR.*?$(.*?)^\1\s+ENDP", a, re.M | re.S):
        if re.search(r"\b\??%s@" % re.escape(name), m.group(1)) or m.group(1).lstrip("?_").startswith(name):
            return m.group(2)
    raise SystemExit("function %s not in listing" % name)


def parse_ours(body):
    """-> list of (label_or_None, text, srcline)"""
    out, src, pend = [], None, []
    for l in body.splitlines():
        s = l.strip()
        m = re.match(r";\s*(\d+)\s*:", s)
        if m:
            src = int(m.group(1))
            continue
        if not s or s.startswith(";"):
            continue
        m = re.match(r"(\$\w+):$", s)
        if m:
            pend.append(m.group(1))
            continue
        if s.upper().startswith(("DD ", "NPAD", "ALIGN")):
            continue
        t = re.sub(r"\s+", " ", s.split(";")[0]).strip()
        t = t.replace("SHORT ", "")
        out.append(dict(labels=pend, text=t, src=src))
        pend = []
    return out


def parse_orig(addr):
    t = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "x86dis.py"), EXE, "func", hex(addr)],
                       capture_output=True, text=True).stdout
    ins = []
    for l in t.splitlines():
        m = re.match(r"([0-9a-f]{8})  (.*)", l)
        if m:
            ins.append(dict(addr=int(m.group(1), 16), text=m.group(2).split(";")[0].strip(), labels=[], src=None))
    at = {x["addr"]: i for i, x in enumerate(ins)}
    for x in ins:
        m = re.match(r"j\w+ (0x[0-9a-f]+)$", x["text"])
        if m and int(m.group(1), 16) in at:
            lab = "L%x" % int(m.group(1), 16)
            ins[at[int(m.group(1), 16)]]["labels"].append(lab)
            x["text"] = x["text"].split()[0] + " " + lab
    return ins


def regs_in(text):
    return {SUB.get(r, r) for r in REG_RE.findall(text.lower())}


def written(text):
    m = re.match(r"(mov|movsx|movzx|lea|xor|pop|sub|add|and|or|imul|inc|dec|shr|sar|shl|neg|not|setne|sete)\s+(\w+)\s*(?:,\s*(.*))?$",
                 text.lower())
    if not m:
        return None, None
    r = SUB.get(m.group(2), m.group(2))
    if r not in ALLREG:
        return None, None
    full = m.group(1) in ("mov", "movsx", "movzx", "lea", "pop") or (m.group(1) == "xor" and m.group(3) and
                                                                    SUB.get(m.group(3).strip(), m.group(3).strip()) == r)
    return r, ("def" if full else "rw")


def analyse(ins):
    lab = {}
    for i, x in enumerate(ins):
        for l in x["labels"]:
            lab[l] = i
    leaders = {0}
    for i, x in enumerate(ins):
        if x["labels"]:
            leaders.add(i)
        op = x["text"].split()[0].lower() if x["text"] else ""
        if op.startswith("j") or op == "ret":
            leaders.add(i + 1)
    starts = sorted(l for l in leaders if l < len(ins))
    blk = [0] * len(ins)
    for bi, s in enumerate(starts):
        e = starts[bi + 1] if bi + 1 < len(starts) else len(ins)
        for i in range(s, e):
            blk[i] = bi
    nb = len(starts)
    depth = [0] * nb
    for i, x in enumerate(ins):
        m = re.match(r"j\w+ (\S+)$", x["text"])
        if m and m.group(1) in lab and lab[m.group(1)] <= i:
            for b in range(blk[lab[m.group(1)]], blk[i] + 1):
                depth[b] += 1
    # webs: value per callee-saved register from a full write to the next full write
    webs, cur = [], {}
    for i, x in enumerate(ins):
        t = x["text"]
        rs = regs_in(t)
        op = t.split()[0].lower() if t else ""
        if op in ("push", "pop") and len(rs) == 1 and i < 6 + 0 and op == "push":
            continue  # prologue saves
        w, kind = written(t)
        if op == "pop" and w in CS:
            continue
        for r in CS:
            if r in rs:
                if w == r and kind == "def":
                    src = t.split(",", 1)[1].strip() if "," in t else t
                    if t.lower().startswith("xor"):
                        src = "0"
                    cur[r] = dict(reg=r, def_i=i, defsrc=src, refs={}, src=x.get("src"), last=i)
                    webs.append(cur[r])
                elif r in cur:
                    cur[r]["refs"][blk[i]] = cur[r]["refs"].get(blk[i], 0) + 1
                    cur[r]["last"] = i
                if r in cur and w == r and kind == "def":
                    cur[r]["refs"][blk[i]] = cur[r]["refs"].get(blk[i], 0) + 1
    # N_b
    nref = [set() for _ in range(nb)]
    for i, x in enumerate(ins):
        nref[blk[i]] |= regs_in(x["text"]) - {"esp"}
    for wb in webs:
        b0, b1 = blk[wb["def_i"]], blk[wb["last"]]
        pr = 0
        for b in range(b0, b1 + 1):
            n = max(1, len(nref[b]))
            if b in wb["refs"]:
                pr += 2 * wb["refs"][b] * n * (2 ** depth[b])
            else:
                pr -= n * (2 ** depth[b])
        wb["prio"] = pr
        wb["nrefs"] = sum(wb["refs"].values())
        wb["span"] = (b0, b1)
        wb["maxdepth"] = max(depth[b] for b in range(b0, b1 + 1))
    return webs, depth, blk, nref


def label(wb):
    s = wb["defsrc"]
    s = re.sub(r"DWORD PTR |dword ptr ", "", s)
    s = re.sub(r"\[esp\s*\+\s*\d+\]$|\[esp\s*\+\s*0x[0-9a-f]+\]$", "[esp+..]", s)
    return s


def report(title, webs, top=40):
    print("== %s: callee-saved values, in code order (prio = model estimate)" % title)
    print("   %-4s %-34s %6s %5s %5s %s" % ("reg", "first write", "prio", "refs", "depth", "src line"))
    for wb in webs[:top]:
        if wb["nrefs"] < 1:
            continue
        print("   %-4s %-34s %6d %5d %5d %s" % (wb["reg"], label(wb)[:34], wb["prio"], wb["nrefs"], wb["maxdepth"],
                                              wb.get("src") or ""))


def key(wb):
    s = label(wb).lower()
    if "[esp" in s or "[ebp" in s or re.search(r"\$\w*\[", s):
        return "stack"  # parameter / local reload: the original has no names, pair by kind
    s = re.sub(r"\s+", "", s)
    return re.sub(r"\b(0x[0-9a-f]+|\d+)\b", lambda m: hex(int(m.group(1), 0)), s)


def suggest(ow, uw):
    """pair the first value seen in each register; compare the order of first appearance per register."""
    def firsts(webs):
        seen, out = set(), []
        for wb in webs:
            if wb["nrefs"] >= 1 and wb["reg"] not in seen:
                seen.add(wb["reg"])
                out.append(wb)
        return out
    of, uf = firsts(ow), firsts(uw)
    print("== first value per register (allocation order esi, edi, ebx, ebp = priority order)")
    for r in CS:
        o = next((w for w in of if w["reg"] == r), None)
        u = next((w for w in uf if w["reg"] == r), None)
        print("   %-4s orig: %-28s (prio %5s)   ours: %-28s (prio %5s)" % (
            r, label(o)[:28] if o else "-", o["prio"] if o else "", label(u)[:28] if u else "-",
            u["prio"] if u else ""))
    print("== hints")
    rank = {"esi": 0, "edi": 1, "ebx": 2, "ebp": 3}
    for o in of:
        # find the same value in ours by def text
        u = next((w for w in uf if key(w) == key(o)), None)
        if not u:
            print("   orig keeps %r in %s from the start; ours has no such early value in a callee-saved register "
                  "(in ours it is an immediate/memory operand or a later piece): ADD weight to it - a use in its busiest "
                  "block, or (constant) at least 5 call-crossing uses (sum of 2^depth)." % (label(o), o["reg"]))
            continue
        if u["reg"] != o["reg"]:
            d = "higher" if rank[o["reg"]] < rank[u["reg"]] else "lower"
            print("   %r: orig %s, ours %s -> it needs %s priority than in ours relative to its neighbours; "
                  "equal-priority values go by FIRST DEFINITION order; one extra/removed reference in a block "
                  "with N values referenced at loop depth d moves it by 2*N*2^d." % (label(o), o["reg"], u["reg"], d))
    for u in uf:
        if not any(key(o) == key(u) for o in of):
            print("   ours keeps %r in %s, the original does not hold it in a callee-saved register at that point: "
                  "LOWER its weight (fewer uses / shorter range; a constant with < 5 call-crossing uses stays an "
                  "immediate)." % (label(u), u["reg"]))


SCR = ("eax", "ecx", "edx")
NEXT = {"eax": "ecx", "ecx": "edx", "edx": "eax"}


def scratch_defs(ins):
    """scratch-register definitions in layout order: (index, reg, register-free text, src line)"""
    out = []
    for i, x in enumerate(ins):
        r, kind = written(x["text"])
        if r in SCR and kind == "def":
            out.append((i, r, _norm_text(x["text"]), x.get("src")))
    return out


def _norm_text(t):
    """register-free, format-free text so /FAs (ours) and x86dis (original) lines compare: lower case, no size
    keywords, no symbol names or `_name$` stack names, numbers in decimal, stack offsets dropped."""
    t = t.lower()
    t = re.sub(r"\b(dword|word|byte|qword) ptr\b", "", t)
    t = re.sub(r"\b(offset|flat:|short)\b", "", t)
    t = re.sub(r"_\w+\$(\d+)?", "", t)                  # _p_name$123 stack names (ours)
    t = re.sub(r"\?\S+@@\S*|\"[^\"]*\"|\b[a-z_]\w*\s*\(\w+\)", "SYM", t)  # mangled / named globals / x86dis tags
    t = re.sub(r"\b0x([0-9a-f]+)\b", lambda m: str(int(m.group(1), 16)), t)
    t = re.sub(r"\b([0-9a-f]+)h\b", lambda m: str(int(m.group(1), 16)), t)
    t = REG_RE.sub("R", t)
    t = re.sub(r"\[\s*esp[^\]]*\]|\[\s*R\s*\+\s*esp[^\]]*\]", "[STK]", t)
    t = re.sub(r"\s+", "", t)
    return t


def scratch_report(oi, ui):
    """reg3: the LOCAL pass hands eax, ecx, edx round-robin through the function (R21). Pair the scratch-register
    definitions of both listings by their register-free text; show the first pair that differs and whether the rest
    is a rotation (one pick more/fewer upstream) or an isolated precoloured skip / hint (R22, R26)."""
    import difflib
    od, ud = scratch_defs(oi), scratch_defs(ui)
    sm = difflib.SequenceMatcher(a=[d[2] for d in od], b=[d[2] for d in ud], autojunk=False)
    pairs = []
    for tag, a0, a1, b0, b1 in sm.get_opcodes():
        if tag == "equal":
            pairs += list(zip(od[a0:a1], ud[b0:b1]))
    diff = [(o, u) for o, u in pairs if o[1] != u[1]]
    print("== scratch registers (local pass, R21/R22): %d paired definitions, %d differ" % (len(pairs), len(diff)))
    if not diff:
        return
    o, u = diff[0]
    print("   first difference: orig %s / ours %s at `%s` (ours src line %s)" % (o[1], u[1], ui[u[0]]["text"], u[3]))
    fwd = sum(1 for o2, u2 in diff if NEXT[o2[1]] == u2[1])
    bwd = sum(1 for o2, u2 in diff if NEXT[u2[1]] == o2[1])
    after = pairs[pairs.index((o, u)):]
    same_after = sum(1 for o2, u2 in after if o2[1] == u2[1])
    if len(diff) >= 2 and (fwd == len(diff) or bwd == len(diff)):
        print("   all %d differing picks rotate %s: ours is one round-robin pick %s -> look for one scratch temp %s in "
              "OURS before that line (named temp, cached global, inline return value, reload), R21" % (
                  len(diff), "orig->ours eax->ecx->edx" if fwd == len(diff) else "orig->ours eax->edx->ecx",
                  "ahead" if fwd == len(diff) else "behind", "too many" if fwd == len(diff) else "missing"))
    elif len(diff) <= 2 and same_after > len(diff):
        print("   isolated pick (later picks agree): a precoloured skip or hint on one side - evaluation order around "
              "a thiscall (object before args, R22) or a pointer-chain root local (R26)")
    else:
        print("   mixed (%d forward, %d backward, %d other): several upstream differences or load-op splits (R24)" % (
            fwd, bwd, len(diff) - fwd - bwd))


def main(argv):
    if not argv or argv[0] in ("-h", "--help"):
        print(__doc__)
        return
    addr = int(argv[0], 16)
    unit, name, line = find_function(addr)
    text = open(argv[argv.index("--src") + 1]).read() if "--src" in argv else None
    print("0x%x %s (%s:%d)" % (addr, name, unit, line))
    oi, ui = parse_orig(addr), parse_ours(our_listing(unit, name, text))
    ow, *_ = analyse(oi)
    uw, *_ = analyse(ui)
    top = 200 if "--all" in argv else 14
    if "--scratch" not in argv:
        report("ORIGINAL", ow, top)
        report("OURS", uw, top)
        suggest(ow, uw)
    scratch_report(oi, ui)


if __name__ == "__main__":
    main(sys.argv[1:])
