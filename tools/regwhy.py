"""regwhy.py 0xADDR [--src FILE] [--all] [--scratch] | --batch RESIDUE.tsv [--out F]: explain a callee-saved register difference with the VC6 colour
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


def our_listing(unit, name, text=None, headers=None):
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    sys.path.insert(0, os.path.join(SHARED, "notes", "scratch_keep", "sched1"))
    sys.path.insert(0, os.path.join(ROOT, "scr", "sched1"))
    import sx  # the scratch harness (notes/scratch_keep/sched1): the build's exact compile command
    h = sx.Harness(root=ROOT, scorer=False)
    src = h.src(unit)
    tag = "regwhy"
    if headers:     # own folder: pinned headers must not stay behind for a later compile of the current source
        tag += "-%d" % (hash(tuple(sorted(headers.items()))) & 0xffffff)
    d = os.path.join(h.work, tag)
    os.makedirs(d, exist_ok=True)
    asm = os.path.join(d, os.path.basename(unit) + ".asm")
    if h.compile(src, text=text, add=("/FAs", "/Fa" + asm), tag=tag, headers=headers) is None:
        raise SystemExit(h.last_log[-2000:])
    a = open(asm, errors="replace").read()
    for m in re.finditer(r"^(\S+)\s+PROC NEAR.*?$(.*?)^\1\s+ENDP", a, re.M | re.S):
        if re.search(r"\b\??%s@" % re.escape(name), m.group(1)) or m.group(1).lstrip("?_").startswith(name):
            return m.group(2)
        if "@" in name:     # constructor / destructor: `Meth@Class` -> ??0Class@@ / ??1Class@@
            meth, cls = name.split("@", 1)
            if (meth == cls and m.group(1).startswith("??0%s@@" % cls)) or \
               (meth == "~" + cls and m.group(1).startswith("??1%s@@" % cls)):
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
        wb["refblk"] = max(((2 * max(1, len(nref[b])) * (2 ** depth[b]), len(nref[b]), depth[b]) for b in wb["refs"]),
                           default=(0, 0, 0))     # (weight of one reference, N_b, depth) of its busiest block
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
    res = []      # structured hints for --batch: dicts with kind swap | add | lower
    for o in of:
        # find the same value in ours by def text
        u = next((w for w in uf if key(w) == key(o)), None)
        if not u:
            res.append(dict(kind="add", what=label(o), reg=o["reg"], src=None))
            print("   orig keeps %r in %s from the start; ours has no such early value in a callee-saved register "
                  "(in ours it is an immediate/memory operand or a later piece): ADD weight to it - a use in its busiest "
                  "block, or (constant) at least 5 call-crossing uses (sum of 2^depth)." % (label(o), o["reg"]))
            continue
        if u["reg"] != o["reg"]:
            d = "higher" if rank[o["reg"]] < rank[u["reg"]] else "lower"
            occ = next((w for w in uf if w["reg"] == o["reg"]), None)   # ours: who holds the register o wants
            res.append(dict(kind="swap", what=label(o), want=o["reg"], have=u["reg"], dir=d, src=u.get("src"),
                            occ=label(occ) if occ else None, occ_src=occ.get("src") if occ else None,
                            gap=(occ["prio"] - u["prio"]) if (occ and d == "higher") else
                                ((u["prio"] - occ["prio"]) if occ else None),
                            wref=u["refblk"], uprio=u["prio"], oprio=occ["prio"] if occ else None))
            print("   %r: orig %s, ours %s -> it needs %s priority than in ours relative to its neighbours; "
                  "equal-priority values go by FIRST DEFINITION order; one extra/removed reference in a block "
                  "with N values referenced at loop depth d moves it by 2*N*2^d." % (label(o), o["reg"], u["reg"], d))
    for u in uf:
        if not any(key(o) == key(u) for o in of):
            res.append(dict(kind="lower", what=label(u), reg=u["reg"], src=u.get("src")))
            print("   ours keeps %r in %s, the original does not hold it in a callee-saved register at that point: "
                  "LOWER its weight (fewer uses / shorter range; a constant with < 5 call-crossing uses stays an "
                  "immediate)." % (label(u), u["reg"]))
    return res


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
    res = dict(paired=len(pairs), ndiff=len(diff), nord=len(od), nurd=len(ud))
    if not diff:
        # same definitions in a different ORDER (a scheduling difference) defeat the sequence pairing: pair the k-th
        # occurrence of each register-free text instead and report picks that differ as order-coupled
        seen_o, byt = {}, {}
        for d in ud:
            byt.setdefault(d[2], []).append(d)
        alt = []
        for d in od:
            k = seen_o.get(d[2], 0)
            seen_o[d[2]] = k + 1
            if k < len(byt.get(d[2], [])):
                alt.append((d, byt[d[2]][k]))
        adiff = [(o, u) for o, u in alt if o[1] != u[1]]
        if adiff and len(alt) >= len(od) - 2:
            o, u = adiff[0]
            print("   order-coupled: %d of %d picks differ when paired by text (scheduling order differs)" % (len(adiff), len(alt)))
            res.update(kind="reorder", ndiff=len(adiff), paired=len(alt), first=(o[1], u[1], ui[u[0]]["text"], u[3], o[2]))
            return res
        res["kind"] = "none"
        return res
    o, u = diff[0]
    res.update(first=(o[1], u[1], ui[u[0]]["text"], u[3], o[2]))
    print("   first difference: orig %s / ours %s at `%s` (ours src line %s)" % (o[1], u[1], ui[u[0]]["text"], u[3]))
    fwd = sum(1 for o2, u2 in diff if NEXT[o2[1]] == u2[1])
    bwd = sum(1 for o2, u2 in diff if NEXT[u2[1]] == o2[1])
    after = pairs[pairs.index((o, u)):]
    same_after = sum(1 for o2, u2 in after if o2[1] == u2[1])
    if len(diff) >= 2 and (fwd == len(diff) or bwd == len(diff)):
        res.update(kind="rotation", dir="ahead" if fwd == len(diff) else "behind", ndiffrot=len(diff))
        print("   all %d differing picks rotate %s: ours is one round-robin pick %s -> look for one scratch temp %s in "
              "OURS before that line (named temp, cached global, inline return value, reload), R21" % (
                  len(diff), "orig->ours eax->ecx->edx" if fwd == len(diff) else "orig->ours eax->edx->ecx",
                  "ahead" if fwd == len(diff) else "behind", "too many" if fwd == len(diff) else "missing"))
    elif len(diff) <= 2 and same_after > len(diff):
        res.update(kind="isolated")
        print("   isolated pick (later picks agree): a precoloured skip or hint on one side - evaluation order around "
              "a thiscall (object before args, R22) or a pointer-chain root local (R26)")
    else:
        res.update(kind="mixed", fwd=fwd, bwd=bwd)
        print("   mixed (%d forward, %d backward, %d other): several upstream differences or load-op splits (R24)" % (
            fwd, bwd, len(diff) - fwd - bwd))
    return res


def srctext(unit, ln):
    """text of source line `ln` of src/<unit> ('' when it is not in that file)"""
    try:
        return open(os.path.join(ROOT, "src", unit), errors="replace").read().splitlines()[ln - 1].strip()[:70]
    except Exception:
        return ""


def at(unit, ln):
    return "line %s `%s`" % (ln, srctext(unit, ln)) if ln else "(no line)"


def swap_hint(unit, h):
    """one-line verdict for a callee-saved swap: which two values swap and what priority change flips them"""
    wt, wn, wd = h["wref"]
    gap = h["gap"]
    who = "%s (%s)" % (h["what"], at(unit, h["src"]))
    if h["occ"] is None:
        return "%s wants %s, ours %s; ours has nothing in %s" % (who, h["want"], h["have"], h["want"])
    t = "%s wants %s, ours %s, which holds `%s` (est. prio %s vs %s)" % (
        who, h["want"], h["have"], h["occ"], h["uprio"], h["oprio"])
    if wt <= 0:
        return t + ": no reference weight estimate"
    if gap is None or gap <= 0:
        return t + (": estimate already favours it (gap %s): tie by FIRST-DEFINITION order or a split / "
                    "rematerialisation the model cannot see" % gap)
    k = -(-(gap + 1) // wt)
    if h["dir"] == "higher":
        return t + ": needs %d more reference(s) (each 2*%d*2^%d = %d) in its busiest block, or fewer in `%s`" % (
            k, wn, wd, wt, h["occ"])
    return t + ": needs %d fewer reference(s) (each 2*%d*2^%d = %d) or more weight on `%s`" % (
        k, wn, wd, wt, h["occ"])


def scratch_hint(unit, sr):
    k = sr.get("kind")
    if k == "reorder":
        o, u, txt, ln, _ = sr["first"]
        return "REORDER", ("%d of %d scratch picks differ, first orig %s / ours %s at `%s` (%s): the same definitions "
                           "appear in a different ORDER, so the pick differs because the scheduler / statement order "
                           "differs: fix the order first (tools/schedwhy.py)" % (
                               sr["ndiff"], sr["paired"], o, u, txt, at(unit, ln)))
    if k in (None, "none"):
        return "none", ("no scratch-definition difference found (%d paired defs): the register choice is in a use / "
                        "non-def instruction or the pairing failed" % sr.get("paired", 0))
    o, u, txt, ln, _ = sr["first"]
    base = "first pick orig %s / ours %s at `%s` (%s); %d of %d paired defs differ" % (
        o, u, txt, at(unit, ln), sr["ndiff"], sr["paired"])
    if k == "rotation":
        return "ROTATION", base + (": ours has ONE EXTRA scratch temporary before it (named temp, cached global, "
                                   "inline return value, reload; R21)" if sr["dir"] == "ahead" else
                                   ": ours is MISSING one scratch temporary before it (R21)")
    if k == "isolated":
        return "ISOLATED-SKIP", base + (": one-off, later picks agree: evaluation order around a thiscall (R22) "
                                        "or pointer-chain root (R26)")
    return "MIXED", base + " (%d forward, %d backward): several upstream differences / load-op splits (R24)" % (
        sr["fwd"], sr["bwd"])


def analyse_fn(addr, text=None):
    unit, name, line = find_function(addr)
    oi, ui = parse_orig(addr), parse_ours(our_listing(unit, name, text))
    ow, *_ = analyse(oi)
    uw, *_ = analyse(ui)
    import io
    import contextlib
    with contextlib.redirect_stdout(io.StringIO()):
        hints = suggest(ow, uw)
        sr = scratch_report(oi, ui)
    return unit, name, hints, sr


def verdict(addr, cls):
    """-> (verdict keyword, one-line hint, concrete: bool, hints, scratch result)"""
    unit, name, hints, sr = analyse_fn(addr)
    swaps = [h for h in hints if h["kind"] == "swap"]
    sk, st = scratch_hint(unit, sr)
    if "scratch" not in cls or swaps:
        if swaps:
            sw = swaps[0]
            more = "" if len(swaps) == 1 else " (+%d more swap(s))" % (len(swaps) - 1)
            v = "SWAP" if (sw["occ"] is not None and sw["gap"] is not None and sw["gap"] > 0) else "SWAP-TIE"
            return v, swap_hint(unit, sw) + more, bool(sw["src"]), hints, sr
        adds = [h for h in hints if h["kind"] == "add"]
        lows = [h for h in hints if h["kind"] == "lower"]
        if adds or lows:
            parts = ["orig holds `%s` in %s from the start, ours does not (ADD weight)" % (h["what"], h["reg"])
                     for h in adds[:2]]
            parts += ["ours holds `%s` (%s) in %s, orig does not (LOWER weight)" % (h["what"], at(unit, h["src"]), h["reg"])
                      for h in lows[:2]]
            return (("ADD-WEIGHT" if adds else "LOWER-WEIGHT"), "; ".join(parts) + " | scratch: " + sk,
                    bool(lows and lows[0]["src"]), hints, sr)
    concrete = sk in ("ROTATION", "ISOLATED-SKIP", "REORDER") and sr.get("first") is not None and bool(sr["first"][3])
    return sk, st, concrete, hints, sr


def regprio_line(unit, addr):
    """c2's own colouring of OUR build (tools/regprio.py, measured, ~5 s): the callee-saved commits with priority,
    references and block range, so a SWAP row shows how close the two neighbours really are. '' on failure."""
    try:
        import regprio
        res = regprio.measure(os.path.join(ROOT, "src", unit), hex(addr))
        out = []
        for o in regprio.final_commits(res["out"]):
            kind, key, txt, val, reg = o[:5]
            if reg in CS:
                t2 = re.sub(r"\s+", " ", txt)
                m = re.search(r"pri= ?(-?\d+).*?refs= ?(\d+) blk (\d+\(d\d+\))\.\. ?(\d+\(d\d+\))", t2)
                k = re.search(r"(const -?\d+|k\d#\d+)\s*(?:score|$)", t2) or re.search(r"(const -?\d+|k\d#\d+)", t2)
                out.append("%s %s pri %s refs %s blk %s-%s" % (reg, k.group(1) if k else "?", m.group(1), m.group(2),
                                                             m.group(3), m.group(4)) if m else "%s %s" % (reg, t2[:50]))
        return "; ".join(out)
    except BaseException as e:
        return ""


def firstdiff_line(addr):
    """tools/firstdiff.py's first divergence as one line (fallback for rows where regwhy finds nothing): '' on failure"""
    try:
        t = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "firstdiff.py"), hex(addr)], capture_output=True,
                           text=True, timeout=120).stdout
        i = t.index("-- FIRST DIVERGENCE")
        blk = [l.strip() for l in t[i:].split("\n\n")[0].splitlines()[1:]]
        return "firstdiff: " + re.sub(r"\s+", " ", " ; ".join(l for l in blk if l))[:360]
    except Exception:
        return ""


def batch(path, out=None):
    import collections
    import time
    rows, hdr = [], None
    want = ("scratch-register rotation", "callee-saved role swap", "callee/scratch role mix",
            "reg-reg copy coalescing", "register choice (unspecified)")
    for ln in open(path, encoding="utf-8", errors="replace"):
        f = ln.rstrip("\n").split("\t")
        if f and f[0] == "address":
            hdr = f
            continue
        if hdr is None or len(f) < len(hdr) - 2:
            continue
        r = dict(zip(hdr, f))
        if r.get("sole_class", "") in want:
            rows.append(r)
    t0 = time.time()
    done = []
    for r in rows:
        addr = int(r["address"], 16)
        try:
            v, h, concrete, _, _ = verdict(addr, r["sole_class"])
            if v == "none":
                h += " | " + firstdiff_line(addr)
            if v in ("SWAP", "SWAP-TIE", "ADD-WEIGHT", "LOWER-WEIGHT"):
                rp = regprio_line(find_function(addr)[0], addr)
                if rp:
                    h += " | c2 colouring of ours: " + rp
        except BaseException as e:      # keep the batch going (SystemExit from a failed compile too)
            v, h, concrete = "FAILED", (str(e) if isinstance(e, SystemExit) else repr(e))[:300].replace("\n", " "), False
        print("0x%x %s: %s" % (addr, r.get("name", ""), v))
        sys.stdout.flush()
        done.append((r, v, h, concrete))
    if out is None:
        out = os.path.join(SHARED, "notes", "reghints.md")
    try:
        head = subprocess.run(["git", "rev-parse", "--short", "HEAD"], capture_output=True, text=True, cwd=HERE).stdout.strip()
    except Exception:
        head = "?"
    tally = collections.Counter(d[1] for d in done)
    order = ["SWAP", "SWAP-TIE", "ROTATION", "ISOLATED-SKIP", "REORDER", "ADD-WEIGHT", "LOWER-WEIGHT", "MIXED", "none", "FAILED"]
    done.sort(key=lambda d: (order.index(d[1]) if d[1] in order else 99, d[0]["address"]))
    lines = ["# Register-choice hint table (tools/regwhy.py --batch)", "",
             "Generated %s at %s from %s: %d functions, %.0f s. Regenerate: `python tools/regwhy.py --batch <residue.tsv>` "
             "after a finished `tools/cmp.sh` of the tree the list describes (residue.tsv: tools/residue_tally.py output; "
             "rows whose sole class is a register class)." % (
                 time.strftime("%Y-%m-%d"), head, os.path.basename(path), len(done), time.time() - t0),
             "", "Verdicts: " + ", ".join("%s %d" % kv for kv in tally.most_common()),
             "Concrete source-line hint: %d of %d rows." % (sum(1 for d in done if d[3]), len(done)), "",
             "Read: regwhy is a STATIC ESTIMATOR (listing-level webs, not the compiler's live ranges; "
             "notes/vc6_register_allocation.md). SWAP = two callee-saved values swap, with the priority change the model "
             "says flips them (each reference = 2*N*2^depth); SWAP-TIE = the estimate does not explain the swap "
             "(first-definition tie or a split); ROTATION = scratch picks (eax/ecx/edx round-robin) shifted by one "
             "extra/missing temporary before the first differing pick; ISOLATED-SKIP = a one-off pick difference; "
             "REORDER = the same definitions in a different order (scheduling first); MIXED = several causes; none = no def-level difference found. Confirm every hint with a compile "
             "(`python tools/rule.py R21 R22 R26`). Source lines are from our /FAs listing.", "",
             "| address | function | score | verdict | hint |", "|---|---|---|---|---|"]
    for r, v, h, c in done:
        lines.append("| %s | %s | %s | %s | %s |" % (r["address"], r.get("name", "").replace("|", "/"), r.get("score", ""),
                                                   v, re.sub(r"\s+", " ", h).replace("|", "/")[:700]))
    open(out, "w", encoding="utf-8").write("\n".join(lines) + "\n")
    print("# wrote %s (%d rows)" % (out, len(done)))
    print("# tally: " + ", ".join("%s %d" % kv for kv in tally.most_common()))
    print("# failed / nothing usable: " + ", ".join(
        "0x%x" % int(d[0]["address"], 16) for d in done if d[1] in ("FAILED", "none")))


def main(argv):
    if not argv or argv[0] in ("-h", "--help"):
        print(__doc__)
        return
    if argv[0] == "--batch":
        return batch(argv[1], argv[argv.index("--out") + 1] if "--out" in argv else None)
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
