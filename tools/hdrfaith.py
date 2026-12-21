"""Header faithfulness against the PS2 symbols (worker b230).

  python tools/hdrfaith.py [--top N] [--class NAME] [--all-trust] [--tsv OUT] [--order-check]
  python tools/hdrfaith.py --files [--tsv OUT]  file placement and header-vs-.cpp binding vs PS2 (ps2a7)
  python tools/hdrfaith.py --sigs [--class NAME] [--tsv OUT]   param types / const / ref-vs-ptr of every PS2-paired
                                                               function, from our built PDB (worker ps2a1)

For each class of ours that is paired to a PS2 class (ps2_names_classes.tsv, with the DWARF trust of
notes/ps2_types_diff.md on top), compares what OUR header declares with what the PS2 ELF defines for that class:
  * missing   PS2 out-of-line member functions (bind global/local) that our class neither declares by name nor
              owns through the PC pairing (build/ps1/matches.json -> PC address -> our annotated function)
  * inline    PS2 multidef functions of the class (header inlines on PS2) with no counterpart in ours
  * extra     member functions we declare that no PS2 function of the class accounts for (invented boundaries,
              PC-only code, FUN_ names the matcher did not pair)
  * order     inversions between our declaration order and the PS2 address order of the functions both have
  * static    PS2 static data members (objs named `x__<n>cls`) that our class does not declare
Ranked by REACH = (translation units that include the header, transitively) x (unmatched register-only functions
in those units). Register-only = (every residue class in notes/residue_tally.tsv is a register class, OR the
notes/fnindex.md verdict class is register / tie) AND the function is below 100% in build/reccmp.json now.

Trust: a pairing is used when the class pairing is HIGH and the DWARF diff (if it has the class) does not mark it
untrusted; --all-trust lists every pairing with its trust (for reading only).

PS2 address order inside one object file is the DEFINITION order of the .cpp (MW emits functions in source order;
multidef inlines are placed where first used). Declaration order is a different thing; --order-check measures how
often the PS2 definition order of a class's virtual functions agrees with their vtable slot order (= declaration
order of the virtuals) to say how far definition order predicts declaration order.
"""
import argparse, collections, csv, json, os, re, sys
import lr2paths

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(HERE, "ps2"))
sys.path.append(os.path.join(HERE, "attic", "ps2"))  # leadcheck (archived) is used by the member-set mode
import builddir  # noqa: E402
import dossier  # noqa: E402
import ps2match  # noqa: E402
import mwdemangle  # noqa: E402

SHARED = dossier.SHARED
NOTES = os.path.join(SHARED, "notes")
SRC = os.path.join(ROOT, "src")

REG_CLASSES = {"scratch-register rotation", "callee-saved role swap", "register-only", "reg-reg copy coalescing",
               "register reload / load-op split / spill", "register choice (unspecified)", "callee/scratch role mix",
               "constant cached in callee-saved register", "register+slot only"}


# ---------------------------------------------------------------- our headers
def strip_code(t):
    t = re.sub(r"//[^\n]*", "", t)
    t = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), t, flags=re.S)
    t = re.sub(r'"(\\.|[^"\\])*"', '""', t)
    t = re.sub(r"'(\\.|[^'\\])*'", "''", t)
    t = re.sub(r"^\s*#[^\n]*", "", t, flags=re.M)
    return t


def match_brace(t, i):
    d = 0
    for j in range(i, len(t)):
        if t[j] == "{":
            d += 1
        elif t[j] == "}":
            d -= 1
            if d == 0:
                return j
    return len(t) - 1


def class_members(body):
    """-> list of (kind, name, nparams, text) in declaration order. kind: method / static / data / virtual."""
    out = []
    i, head = 0, ""
    while i < len(body):
        c = body[i]
        if c == "{":
            j = match_brace(body, i)
            h = head.strip()
            if re.match(r"(struct|union|enum|class)\b", h) or "(" not in h:
                head = ""  # nested type / anonymous union: skip (its members are not this class's functions)
                k = body.find(";", j)
                i = (k + 1) if k >= 0 and body[j + 1:k].strip() == "" or (k >= 0 and re.match(r"\s*\w*\s*;", body[j + 1:k + 1])) else j + 1
                continue
            out.append(member_of(h, inline=True))
            head = ""
            i = j + 1
            if i < len(body) and body[i:].lstrip().startswith(";"):
                i = body.find(";", i) + 1
            continue
        if c == ";":
            h = head.strip()
            if h:
                out.append(member_of(h, inline=False))
            head = ""
        elif c == ":" and re.search(r"\b(public|private|protected)\s*$", head) and body[i + 1:i + 2] != ":":
            head = ""
        else:
            head += c
        i += 1
    return [m for m in out if m]


def member_of(h, inline):
    h = re.sub(r"\s+", " ", h).strip()
    if not h or h.startswith(("typedef", "friend", "using", "enum", "template")):
        return None
    h0 = re.sub(r"=\s*[^,()]*$", "", h) if "(" not in h.split("=")[0] else h
    # constructor init list: cut at ') :'
    h0 = re.sub(r"\)\s*:[^:].*$", ")", h0)
    m = re.search(r"(operator\s*[^\s(]+|~?\w+)\s*\(", h0)
    if m and "(" in h0.split("=")[0]:
        name = m.group(1).replace(" ", "")
        inside = h0[m.end():]
        depth, params, cur = 1, [], ""
        for ch in inside:
            if ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
                if depth == 0:
                    break
            if ch == "," and depth == 1:
                params.append(cur)
                cur = ""
            else:
                cur += ch
        params.append(cur)
        params = [p for p in (x.strip() for x in params) if p and p != "void"]
        kind = "virtual" if h0.startswith("virtual") else ("static" if h0.startswith("static") else "method")
        if re.match(r"\w[\w\s\*&:<>,]*\(\s*\*", h0):  # function pointer data member
            return ("data", h0, 0, h)
        return (kind + ("/inline" if inline else ""), name, len(params), h)
    if h.startswith("static"):
        m = re.search(r"(\w+)\s*(\[[^\]]*\])*\s*$", h0)
        return ("sdata", m.group(1) if m else h0, 0, h)
    return ("data", h0, 0, h)


def parse_headers(src):
    """-> {class: dict(header, members, line)} for every class/struct with a body in src/*.h"""
    classes = {}
    for fn in lr2paths.src_names(srcdir=src):
        if not fn.endswith(".h"):
            continue
        raw = open(lr2paths.srcfile(fn, src), encoding="latin-1").read()
        t = strip_code(raw)
        for m in re.finditer(r"\b(class|struct)\s+(\w+)\s*(:[^{;()]*)?\{", t):
            name = m.group(2)
            b = m.end() - 1
            e = match_brace(t, b)
            if name in classes:
                continue
            classes[name] = dict(header=fn, members=class_members(t[b + 1:e]), line=t[:b].count("\n") + 1)
    return classes


def includes(src):
    inc = {}
    for fn in lr2paths.src_names(srcdir=src):
        if fn.endswith((".h", ".cpp")):
            t = open(lr2paths.srcfile(fn, src), encoding="latin-1").read()
            inc[fn] = [os.path.basename(x) for x in re.findall(r'^\s*#\s*include\s+"([^"]+)"', t, flags=re.M)]
    return inc


def reach_units(inc):
    """header -> set of .cpp files that include it (transitively)"""
    memo = {}

    def closure(f, seen):
        for h in inc.get(f, []):
            h = os.path.basename(h)
            if h not in seen:
                seen.add(h)
                closure(h, seen)
        return seen

    out = collections.defaultdict(set)
    for f in inc:
        if f.endswith(".cpp"):
            for h in closure(f, set()):
                out[h].add(f)
    return out


def annotated(src):
    """our annotated functions: address -> (qualified name, unit)"""
    out = {}
    for fn in lr2paths.src_names(srcdir=src):
        if not fn.endswith((".cpp", ".h")):
            continue
        lines = open(lr2paths.srcfile(fn, src), encoding="latin-1").read().split("\n")
        for i, l in enumerate(lines):
            m = re.match(r"\s*// (?:FUNCTION|STUB|LIBRARY): LEGORACERS2 (0x[0-9a-f]+)", l)
            if not m:
                continue
            for k in range(i + 1, min(i + 6, len(lines))):
                n = re.search(r"([\w:~]+(?:operator\s*\S+)?)\s*\(", lines[k])
                if n and not lines[k].strip().startswith("//"):
                    out[int(m.group(1), 16)] = (n.group(1), fn)
                    break
    return out


# ---------------------------------------------------------------- PS2 side
def ps2_classes(db):
    by = collections.defaultdict(list)
    for f in db["funcs"]:
        if not f["file"].endswith(".cpp") or "::" not in f["name"].split("(")[0]:
            continue
        r = mwdemangle.parse(f.get("mangled", "")) if f.get("mangled") else None
        cls = (r or {}).get("cls") or f["name"].split("(")[0].rsplit("::", 1)[0]
        meth = (r or {}).get("method") or f["name"].split("(")[0].rsplit("::", 1)[1]
        params = (r or {}).get("params") or []
        by[cls].append(dict(addr=f["addr"], meth=meth, params=params, const=(r or {}).get("const"), bind=f["bind"],
                            file=f["file"], name=f["name"]))
    statics = collections.defaultdict(list)
    for o in db["objs"]:
        m = re.match(r"(\w+?)__(\d+)(\w+)$", o["name"])
        if m and len(m.group(3)) == int(m.group(2)):
            statics[m.group(3)].append(dict(name=m.group(1), size=o["size"], addr=o["addr"], file=o["file"]))
    return by, statics


def class_pairs(dbdir):
    for d in (dbdir, os.path.join(os.path.dirname(SHARED), "lr2-wt", "ps1", "build", "ps1")):
        p = os.path.join(d, "ps2_names_classes.tsv")
        if os.path.exists(p):
            return list(csv.DictReader(open(p), delimiter="\t"))
    return []


def dwarf_trust():
    out = {}
    p = os.path.join(NOTES, "ps2_types_diff.md")
    if os.path.exists(p):
        for l in open(p, encoding="utf-8", errors="replace"):
            c = [x.strip() for x in l.split("|")]
            if len(c) > 9 and c[3] in ("HIGH", "MEDIUM", "LOW", "NAME"):
                out[c[2]] = c[9]
    return out


def reg_only(reccmp_path):
    now = {}
    if os.path.exists(reccmp_path):
        for r in json.load(open(reccmp_path))["data"]:
            now[int(r["address"], 16)] = r.get("matching", 0)
    out = set()
    p = os.path.join(NOTES, "residue_tally.tsv")
    for r in csv.DictReader(open(p), delimiter="\t"):
        cl = {re.sub(r"\[[A-Z]\]", "", x).strip() for x in r["classes"].split(";") if x.strip()}
        a = int(r["address"], 16)
        if cl and cl <= REG_CLASSES and now.get(a, 0) < 1.0:
            out.add(a)
    # notes/fnindex.md rows whose last verdict class is register or tie (about 185 on 2026-11-21)
    p = os.path.join(NOTES, "fnindex.md")
    if os.path.exists(p):
        for l in open(p, encoding="utf-8", errors="replace"):
            c = [x.strip() for x in l.split("|")]
            if len(c) > 10 and re.match(r"0x[0-9a-f]+$", c[1]) and c[9] in ("register", "tie"):
                a = int(c[1], 16)
                if now.get(a, 0) < 1.0:
                    out.add(a)
    return out, now


# ---------------------------------------------------------------- compare
def compare(ours_cls, pcls, pfuncs, pstat, pc_of, ann):
    mem = ours_cls["members"]
    funcs = [m for m in mem if m[0].split("/")[0] in ("method", "virtual", "static")]
    names = [m[1] for m in funcs]
    ctor_names = {ours_cls["name"], pcls}
    norm = lambda n: ("@ctor" if n in ctor_names else ("@dtor" if n.startswith("~") else n))
    ournorm = collections.Counter(norm(n) for n in names)
    # PS2 functions owned by ours through the PC pairing
    owned = {}
    for f in pfuncs:
        for pa in pc_of.get(f["addr"], []):
            a = ann.get(pa)
            if a and "::" in a[0] and a[0].split("::")[0] == ours_cls["name"]:
                owned[f["addr"]] = a[0].split("::")[-1]
    used = collections.Counter()
    missing, inline_missing, have = [], [], []
    for f in sorted(pfuncs, key=lambda f: f["addr"]):
        n = norm(f["meth"])
        hit = None
        if f["addr"] in owned and owned[f["addr"]] in names:
            hit = owned[f["addr"]]
        elif ournorm[n] - used[n] > 0:
            hit = n
        if hit is not None:
            used[norm(hit)] += 1
            have.append((f["addr"], norm(hit)))
        elif f["bind"] == "multidef":
            inline_missing.append(f)
        else:
            missing.append(f)
    accounted = collections.Counter(h for _, h in have)
    extra = []
    for n in names:
        k = norm(n)
        if accounted[k] > 0:
            accounted[k] -= 1
        else:
            extra.append(n)
    # order: our declaration index of each matched PS2 function, in PS2 address order
    pos = {}
    for i, n in enumerate(names):
        pos.setdefault(norm(n), []).append(i)
    seq, taken = [], collections.Counter()
    for _, h in have:
        lst = pos.get(h, [])
        if taken[h] < len(lst):
            seq.append(lst[taken[h]])
            taken[h] += 1
    inv = sum(1 for i in range(len(seq)) for j in range(i + 1, len(seq)) if seq[i] > seq[j])
    pairs = len(seq) * (len(seq) - 1) // 2
    # a missing PS2 function may be one of our unpaired placeholders (FUN_/VTable names; the matcher misses pointer
    # vs reference signatures): same parameter count -> MAYBE, not addable
    nparam = {}
    for m in funcs:
        nparam.setdefault(m[1], m[2])
    for f in missing:
        f["maybe"] = [n for n in extra if nparam.get(n) == len(f["params"]) and not n.startswith("~")]
    sd = {m[1] for m in mem if m[0] == "sdata"}
    smiss = [s for s in pstat if s["name"] not in sd]
    return dict(missing=missing, inline=inline_missing, extra=extra, inv=inv, pairs=pairs, nfun=len(funcs),
                smiss=smiss, have=len(have), order=[h for _, h in have])


def order_check(db, pc_of):
    """virtual slot order (declaration) vs PS2 address order (definition) of the same class's virtuals"""
    agree = tot = 0
    for cls, vt in db["vtables"].items():
        slots = [a for a in vt["slots"] if a]
        own = [a for a in slots if True]
        funcs = {f["addr"]: f for f in db["funcs"]}
        mine = [a for a in own if a in funcs and funcs[a]["name"].split("(")[0].rsplit("::", 1)[0] == cls
                and funcs[a]["bind"] != "multidef"]
        seen = []
        for a in mine:
            if a not in seen:
                seen.append(a)
        for i in range(len(seen)):
            for j in range(i + 1, len(seen)):
                tot += 1
                agree += seen[i] < seen[j]
    return agree, tot


def score_diff(base, new):
    """--diff BASE.json NEW.json: every function score that moved, exact-count change, register-only rows moved"""
    b = {r["address"]: r for r in json.load(open(base))["data"]}
    n = {r["address"]: r for r in json.load(open(new))["data"]}
    regs, _ = reg_only(base)
    regs = {"0x%x" % x for x in regs}
    up, down = [], []
    for a in sorted(set(b) | set(n)):
        s0, s1 = b.get(a, {}).get("matching", 0) or 0, n.get(a, {}).get("matching", 0) or 0
        if abs(s1 - s0) > 1e-9:
            (up if s1 > s0 else down).append((a, s0, s1, (n.get(a) or b.get(a))["name"], a in regs))
    ex0 = sum(1 for r in b.values() if (r.get("matching") or 0) >= 1.0)
    ex1 = sum(1 for r in n.values() if (r.get("matching") or 0) >= 1.0)
    print("exact %d -> %d (net %+d); up %d, down %d; register-only rows moved: %d (up %d, down %d); to 100: %d, from 100: %d" % (
        ex0, ex1, ex1 - ex0, len(up), len(down), sum(x[4] for x in up + down), sum(x[4] for x in up),
        sum(x[4] for x in down), sum(1 for x in up if x[2] >= 1.0), sum(1 for x in down if x[1] >= 1.0)))
    for tag, lst in (("UP", up), ("DOWN", down)):
        for a, s0, s1, name, r in lst:
            print("  %-4s %s %6.2f -> %6.2f %s %s" % (tag, a, 100 * s0, 100 * s1, "REG" if r else "   ", name))


# ---------------------------------------------------------------- --sigs: compiled signatures vs PS2 signatures
# Our side is the decorated public of OUR PDB (exact return / param / const / static), found through reccmp.json
# (original address -> recompiled address). PS2 side is the map's demangled name (params and method const only:
# MW mangling has no return type and no static).
CANON = {"char": "c", "signed char": "sc", "unsigned char": "uc", "short": "s", "unsigned short": "us", "int": "i",
         "long": "i", "unsigned int": "u", "unsigned long": "u", "unsigned": "u", "float": "f", "double": "d",
         "bool": "b", "void": "v", "__int64": "q", "unsigned __int64": "uq", "long long": "q",
         "unsigned long long": "uq"}


def canon_ms(t):
    if t.kind == "basic":
        return ("k" if "const" in t.cv else "") + CANON.get(t.name, t.name)
    if t.kind == "enum":
        return "i"
    if t.kind == "class":
        return ("k" if "const" in t.cv else "") + "C"
    if t.kind in ("ptr", "ref"):
        return canon_ms(t.inner) + ("*" if t.kind == "ptr" else "&")
    if t.kind == "func":
        return "F"
    if t.kind == "array":
        return canon_ms(t.inner) + "[]"
    return "?"


def canon_ps2(s):
    s = s.strip()
    if "(" in s:
        return "F" if "(*)(" in s or "(*" in s and ")(" in s else s
    m = re.match(r"^(.*?)((?:\s*(?:\*|&|const\b|\[\d*\]))*)$", s)
    base, tail = m.group(1).strip(), m.group(2)
    k = ""
    if base.startswith("const "):
        base, k = base[6:], "k"
    if re.match(r"\s*const\b", tail):
        k = "k"
        tail = re.sub(r"^\s*const\b", "", tail)
    stars = "".join(c for c in re.sub(r"const\b|\[\d*\]", "", tail) if c in "*&") + ("[]" if "[" in tail else "")
    b = base.rsplit("::", 1)[-1]
    if not stars and re.match(r"[et][A-Z]", b):
        return k + "i"  # enum (PS2 eFoo / tFoo)
    return k + CANON.get(base, "C") + stars


def our_publics(bdir):
    """recompiled address -> decorated public name of our exe"""
    import struct, subprocess, msvcdemangle
    exe = open(os.path.join(bdir, "LEGORacers2.exe"), "rb").read()
    pe = struct.unpack_from("<I", exe, 0x3c)[0]
    nsec, optsz = struct.unpack_from("<H", exe, pe + 6)[0], struct.unpack_from("<H", exe, pe + 20)[0]
    base = struct.unpack_from("<I", exe, pe + 24 + 28)[0]
    secs = [struct.unpack_from("<I", exe, pe + 24 + optsz + 40 * i + 12)[0] for i in range(nsec)]
    import reccmp
    cv = os.path.join(os.path.dirname(reccmp.__file__), "bin", "cvdump.exe")
    txt = subprocess.run([cv, "-p", os.path.join(bdir, "LEGORacers2.pdb")], capture_output=True, text=True,
                         errors="replace", check=True).stdout
    out = collections.defaultdict(list)
    for m in re.finditer(r"S_PUB32: \[([0-9A-F]{4}):([0-9A-F]{8})\], Flags: \w+, (\S+)", txt):
        sec = int(m.group(1), 16)
        if 0 < sec <= nsec:
            out[base + secs[sec - 1] + int(m.group(2), 16)].append(m.group(3))
    return out


def same_enum(t, ps2):
    """our arg is (ptr/ref to) enum X and the PS2 parameter names X: the same type (not a difference)."""
    while t.kind in ("ptr", "ref"):
        t = t.inner
    return t.kind == "enum" and bool(re.search(r"\b%s\b" % re.escape(t.name.split("::")[-1]), ps2))


def sig_diffs(dbdir, bands=("HIGH", "MEDIUM")):
    import msvcdemangle
    bdir = builddir.default()
    db = json.load(open(os.path.join(dbdir, "ps2db.json")))
    mt = json.load(open(os.path.join(dbdir, "matches.json")))
    ps = {f["addr"]: f for f in db["funcs"]}
    pubs = our_publics(bdir)
    rc = {int(r["address"], 16): r for r in json.load(open(os.path.join(bdir, "reccmp.json")))["data"]}
    ann = annotated(SRC)
    rows = []
    bad = ps2match.bad_pairs()
    for p in mt["pairs"]:
        if p["band"] not in bands or p["pc"] in bad or p["pc"] not in rc or p["ps2"] not in ps:
            continue
        r = rc[p["pc"]]
        if "recomp" not in r:
            continue
        f = ps[p["ps2"]]
        md = mwdemangle.parse(f.get("mangled", "")) if f.get("mangled") else None
        if not md:
            continue
        syms = []
        for n in pubs.get(int(r["recomp"], 16), []):
            try:
                syms.append(msvcdemangle.parse(n))
            except msvcdemangle.DemangleError:
                pass
        syms = [s for s in syms if s.kind == "func"]
        if not syms:
            continue
        # ICF folds give several publics for one address: take the one whose method name agrees, else the first
        s = next((x for x in syms if x.name == md.get("method")), syms[0])
        if len(syms) > 1 and s.name != md.get("method"):
            continue
        oargs = [a for a in s.args if not (a.kind == "basic" and a.name == "void")]
        targs = [x for x in (md.get("params") or []) if x.strip() not in ("void", "...")]
        ours = [canon_ms(a) for a in oargs]
        theirs = [canon_ps2(x) for x in targs]
        d = []
        if len(ours) != len(theirs):
            d.append("COUNT")
        else:
            for i, (a, b) in enumerate(zip(ours, theirs)):
                if a == b or same_enum(oargs[i], targs[i]) or (a == "F*" and b == "F"):
                    continue
                ak, bk = a.replace("k", ""), b.replace("k", "")
                if ak == bk:
                    d.append("PCONST%d" % i)
                elif ak.rstrip("*&") == bk.rstrip("*&"):
                    d.append("REFPTR%d" % i)
                elif ak.rstrip("*&") == "C" and bk.rstrip("*&") == "v" or ak.rstrip("*&") == "v" and bk.rstrip("*&") == "C":
                    d.append("VOIDP%d" % i)
                elif set((ak, bk)) <= {"i", "u"}:
                    d.append("SIGN%d" % i)
                else:
                    d.append("TYPE%d" % i)
        oc = "const" in s.this_cv
        pc = bool(md.get("const"))
        if s.scope and md.get("cls") and s.storage != "static" and oc != pc:
            d.append("MCONST+" if pc else "MCONST-")
        if not d:
            continue
        rows.append(dict(pc=p["pc"], band=p["band"], kinds=d, ps2=f["name"], file=f["file"],
                         ours="%s%s %s(%s)%s" % ("static " if s.storage == "static" else "", s.ret.text() if s.ret else "",
                                                s.qualname, msvcdemangle.args_text(s.args, s.varargs), " const" if oc else ""),
                         unit=ann.get(p["pc"], ("", "?"))[1], score=r.get("matching", 0)))
    return rows


def sig_report(a, dbdir):
    rows = sig_diffs(dbdir)
    rows.sort(key=lambda r: (r["unit"], r["pc"]))
    cnt = collections.Counter(re.sub(r"\d+$", "", k) for r in rows for k in r["kinds"])
    print("%d paired functions differ in signature: %s" % (len(rows), dict(cnt)))
    out = open(a.tsv, "w", encoding="utf-8") if a.tsv else sys.stdout
    for r in rows:
        if a.cls and a.cls not in r["ours"] and a.cls not in r["ps2"]:
            continue
        out.write("0x%x\t%s\t%s\t%s\t%s\t%s\t%.0f\n" % (r["pc"], r["band"], ",".join(r["kinds"]), r["unit"], r["ours"], r["ps2"],
                                                       100 * r["score"]))


def file_report(a, dbdir):
    """File placement / binding of every HIGH/MEDIUM paired function against the PS2 build:
      FILE    a non-inline PS2 function lives in a different .cpp from the rest of our file's functions
      HEADER  we define it in a header, PS2 defines it out of line (global/local) in a .cpp
      CPP     we define it in a .cpp, PS2 has it multidef (a header inline)
    The PS2 file of one of our files = the majority PS2 .cpp of its non-inline pairs."""
    db = json.load(open(os.path.join(dbdir, "ps2db.json")))
    mt = json.load(open(os.path.join(dbdir, "matches.json")))
    ps = {f["addr"]: f for f in db["funcs"]}
    ann = annotated(SRC)
    bad = ps2match.bad_pairs()
    rows = [(p, ps[p["ps2"]], ann[p["pc"]]) for p in mt["pairs"]
            if p["band"] in ("HIGH", "MEDIUM") and p["pc"] not in bad and p["ps2"] in ps and p["pc"] in ann
            and not ps[p["ps2"]]["name"].startswith("__")]
    home = collections.defaultdict(collections.Counter)
    for p, f, (name, unit) in rows:
        if unit.endswith(".cpp") and f["bind"] != "multidef":
            home[unit][f["file"]] += 1
    out = open(a.tsv, "w", encoding="utf-8") if a.tsv else sys.stdout
    cnt = collections.Counter()
    for p, f, (name, unit) in sorted(rows, key=lambda r: (r[2][1], r[0]["pc"])):
        multi = f["bind"] == "multidef"
        kind = None
        if unit.endswith(".h") and not multi:
            kind = "HEADER"
        elif unit.endswith(".cpp") and multi:
            kind = "CPP"
        elif unit.endswith(".cpp") and home[unit] and f["file"] != home[unit].most_common(1)[0][0]:
            kind = "FILE"
        if not kind:
            continue
        cnt[kind] += 1
        out.write("0x%x\t%s\t%s\t%s\t%s\t%s\t%d\t%s\n" % (p["pc"], p["band"], kind, unit, name, f["file"], f["size"],
                                                            f["name"]))
    print("placement differences: %s" % dict(cnt))


def main():
    if len(sys.argv) == 4 and sys.argv[1] == "--diff":
        return score_diff(sys.argv[2], sys.argv[3])
    ap = argparse.ArgumentParser()
    ap.add_argument("--top", type=int, default=30)
    ap.add_argument("--class", dest="cls")
    ap.add_argument("--all-trust", action="store_true")
    ap.add_argument("--tsv")
    ap.add_argument("--order-check", action="store_true")
    ap.add_argument("--db")
    ap.add_argument("--sigs", action="store_true", help="compiled signatures (our PDB) vs PS2 signatures")
    ap.add_argument("--files", action="store_true", help="file placement / header-vs-cpp binding vs PS2")
    a = ap.parse_args()
    dbdir = dossier.find_db(a.db)
    if a.files:
        return file_report(a, dbdir)
    if a.sigs:
        return sig_report(a, dbdir)
    db = json.load(open(os.path.join(dbdir, "ps2db.json")))
    mt = json.load(open(os.path.join(dbdir, "matches.json")))
    pc_of = collections.defaultdict(list)
    for p in mt["pairs"]:
        if p["band"] in ("HIGH", "MEDIUM"):
            pc_of[p["ps2"]].append(p["pc"])
    files_pc = set(mt["file_unit"])      # PS2 files with a PC unit; the others are platform code (PS2 only)
    if a.order_check:
        ag, tot = order_check(db, pc_of)
        print("virtual slot order vs PS2 definition order: %d / %d pairs agree (%.1f%%)" % (ag, tot, 100.0 * ag / max(tot, 1)))
        return
    ours = parse_headers(SRC)
    for k, v in ours.items():
        v["name"] = k
    inc = includes(SRC)
    reach = reach_units(inc)
    ann = annotated(SRC)
    regs, now = reg_only(os.path.join(builddir.default(), "reccmp.json"))
    reg_by_unit = collections.Counter(ann[x][1] for x in regs if x in ann)
    pcls, pstat = ps2_classes(db)
    vslots = {x for vt in db["vtables"].values() for x in vt["slots"] if x}
    dtr = dwarf_trust()
    import leadcheck
    ck = leadcheck.Checker(dbdir)
    # one PS2 class paired to two of ours = ambiguous: keep only the pairing whose DWARF row agrees, else drop both
    pairs = class_pairs(dbdir)
    multi = collections.Counter(r["ps2_class"] for r in pairs if r["our_class"] in ours)
    rows = []
    for r in pairs:
        oc, pc, conf = r["our_class"], r["ps2_class"], r["confidence"]
        if oc not in ours or pc not in pcls:
            continue
        dt = dtr.get(oc, "")
        trusted = conf == "HIGH" and ("not" not in dt and "disagree" not in dt.lower() if dt else True)
        if multi[pc] > 1 and "TRUSTED" not in dt:
            trusted = False
        if not trusted and not a.all_trust:
            continue
        if a.cls and a.cls not in (oc, pc):
            continue
        if pc.startswith(("cPS2", "PS2")) or not any(f["file"] in files_pc for f in pcls[pc]):
            continue
        c = compare(ours[oc], pc, [f for f in pcls[pc] if f["file"] in files_pc], pstat.get(pc, []), pc_of, ann)
        # addable = no HIGH/MEDIUM PC pair, no caller-overlap PC candidate (leadcheck), not in a PS2 vtable
        for f in c["missing"]:
            rep = ck.func_report(f["addr"])
            f["virtual"] = f["addr"] in vslots
            f["modelled"] = bool(pc_of.get(f["addr"])) or bool(rep["cand"])
            f["addable"] = not f["virtual"] and not f["modelled"] and not f["maybe"]
        c["addable"] = [f for f in c["missing"] if f["addable"]]
        h = ours[oc]["header"]
        units = reach.get(h, set())
        regn = sum(reg_by_unit[u] for u in units)
        rows.append(dict(cls=oc, ps2=pc, conf=conf, dwarf=dt, trusted=trusted, header=h, tus=len(units), regn=regn,
                         reach=len(units) * regn, **c))
    rows.sort(key=lambda r: (-r["reach"], -len(r["missing"])))
    print("register-only unmatched functions now: %d (in %d units)" % (len(regs), len(reg_by_unit)))
    print("%-22s %-24s %-16s %4s %4s %6s %4s %4s %4s %4s %5s %4s %s" % ("our class", "PS2 class", "header", "TUs", "reg",
          "reach", "miss", "add", "inl", "extr", "inv", "stat", "trust"))
    for r in rows[:a.top]:
        print("%-22s %-24s %-16s %4d %4d %6d %4d %4d %4d %4d %5s %4d %s" % (
            r["cls"], r["ps2"][:24], r["header"], r["tus"], r["regn"], r["reach"], len(r["missing"]), len(r["addable"]),
            len(r["inline"]), len(r["extra"]), "%d/%d" % (r["inv"], r["pairs"]), len(r["smiss"]),
            "T" if r["trusted"] else "-"))
        if a.cls:
            for f in r["missing"]:
                pcs = ["0x%x=%s" % (x, ann[x][0] if x in ann else "?") for x in pc_of.get(f["addr"], [])]
                print("   missing  0x%x %s(%s)%s  [%s]%s%s" % (f["addr"], f["meth"], ",".join(f["params"]),
                      " const" if f["const"] else "", f["file"], " VIRTUAL" if f["addr"] in vslots else "",
                      (" PC " + " ".join(pcs)) if pcs else (" MODELLED(candidate)" if f["modelled"] else ("" if f["virtual"] else (" MAYBE=" + ",".join(f["maybe"]) if f["maybe"] else " ADD")))))
            for f in r["inline"]:
                print("   inline   0x%x %s(%s)%s" % (f["addr"], f["meth"], ",".join(f["params"]), " const" if f["const"] else ""))
            print("   extra    " + " ".join(r["extra"]))
            print("   ps2order " + " ".join(r["order"]))
            for s in r["smiss"]:
                print("   static   %s size %d [%s]" % (s["name"], s["size"], s["file"]))
    if not a.cls:
        hd = collections.OrderedDict()
        for r in rows:
            if r["trusted"]:
                x = hd.setdefault(r["header"], dict(reach=r["reach"], tus=r["tus"], add=0, miss=0, cls=[]))
                x["add"] += len(r["addable"])
                x["miss"] += len(r["missing"])
                x["cls"].append(r["cls"])
        print("\nper header (trusted pairings; add = declarations hdrfaith would add):")
        for h, x in sorted(hd.items(), key=lambda kv: -kv[1]["reach"])[:a.top]:
            if x["add"]:
                print("  %-18s reach %6d TUs %3d add %2d missing %2d  %s" % (h, x["reach"], x["tus"], x["add"], x["miss"],
                                                                         " ".join(x["cls"])))
    if a.tsv:
        with open(a.tsv, "w") as f:
            f.write("class\tps2\theader\ttus\treg\treach\tmissing\tinline\textra\tinv\tpairs\tstatic\ttrusted\n")
            for r in rows:
                f.write("\t".join(str(x) for x in (r["cls"], r["ps2"], r["header"], r["tus"], r["regn"], r["reach"],
                        len(r["missing"]), len(r["inline"]), len(r["extra"]), r["inv"], r["pairs"], len(r["smiss"]),
                        r["trusted"])) + "\n")


if __name__ == "__main__":
    main()
