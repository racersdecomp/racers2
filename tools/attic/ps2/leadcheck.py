#!/usr/bin/env python
"""leadcheck.py - is a PS2 class / function ALREADY MODELLED in our tree? (wl2)

usage: python tools/ps2/leadcheck.py NAME [NAME ...]      NAME = PS2 class (cObjectControl), method (cFile::CloseFile) or free function
       python tools/ps2/leadcheck.py --leads [FILE] [--write]   run over the leads file (default notes/ps2_structure_leads.md);
                                                              --write appends section "6. Already modelled?" to it
       python tools/ps2/leadcheck.py --selftest

Why: leads of the form "PS2 has a small member / class that the PC build inlines" kept turning out to exist in our tree under a
placeholder name, or as a PC out-of-line copy the matcher never paired (notes/workers/cx9.md "join caveat").

Per PS2 function of NAME it reports
  (a) the PC function paired to it (build/ps1/matches.json: band + stage), or, when unpaired, CALLER-OVERLAP candidates: PC functions
      most of whose callers are PC counterparts of the PS2 function's callers (>= 2 callers, >= 60% of the PC callers; this finds the
      out-of-line PC copy of a header-inline PS2 body, e.g. cObjectControl ctor -> 0x404150), with `ret N` against the PS2 arg count;
  (b) whether src/ annotates a function at that PC address (// FUNCTION / STUB: LEGORACERS2 0x...) and its name + file + score;
      a placeholder name (FUN_, cUnk0x, sUnk0x, VTable0x) is flagged;
  (c) for a class: the PS2 layout (notes/ps2_types.md: size, first member offsets) against our header struct(s): the same name, the
      classes of (b), classes in notes/ps2_types_diff.md, and structs sharing >= half the member names. Our size and offsets come from a
      natural-layout computation over the header (best effort: ints/floats/pointers/chars/shorts/bitfields/arrays/known structs);
      "?" when a member type is unknown.
Verdict: yes = (b) found, or (c) a struct of the same size with agreeing offsets; no = PS2 symbols exist but nothing of ours is
paired, annotated or shaped like it; unknown = no PS2 symbol of that name, or only LOW-band hints.

The PS2 databases (build/ps1/*.json) are derived from the user's private disc files and are read from where tools/ps2/dossier.py reads them
(find_db); nothing from them is copied here. Only names, sizes, offsets and addresses are printed.
"""
import argparse, collections, glob, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import dossier  # find_db, cls_of, ps2_params, SHARED

SHARED = dossier.SHARED
NOTES = os.path.join(SHARED, "notes")
PLACEHOLDER = re.compile(r"FUN_|cUnk0x|sUnk0x|[A-Za-z]Unk0x|VTable0x|\bUnk")
ANNOT = re.compile(r"//\s*(FUNCTION|STUB):\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)")
BASIC = {"int": 4, "unsigned": 4, "unsigned int": 4, "long": 4, "unsigned long": 4, "float": 4, "char": 1, "unsigned char": 1,
         "signed char": 1, "short": 2, "unsigned short": 2, "bool": 1, "double": 8, "BYTE": 1, "WORD": 2, "DWORD": 4, "uint": 4, "byte": 1,
         "__int64": 8}


# ------------------------------------------------------------------ our tree

class Ours:
    def __init__(self, src, reccmp_paths):
        self.src = src
        self.annot = {}                      # addr -> (file, name)
        self.structs = {}                    # name -> dict(file, body, bases, virtual)
        for f in sorted(glob.glob(os.path.join(src, "*.cpp")) + glob.glob(os.path.join(src, "*.h"))):
            txt = open(f, encoding="utf-8", errors="replace").read()
            lines = txt.split("\n")
            for i, l in enumerate(lines):
                m = ANNOT.search(l)
                if m:
                    ad = int(m.group(2), 16)
                    nm = ""
                    for l2 in lines[i + 1:i + 6]:
                        if l2.lstrip().startswith("//") or not l2.strip():
                            continue
                        m2 = re.search(r"((?:[\w<>]+::)*~?[\w]+)\s*\(", l2)
                        nm = m2.group(1) if m2 else l2.strip()[:40]
                        break
                    self.annot.setdefault(ad, (os.path.basename(f), nm))
            if f.endswith(".h"):
                self._structs(os.path.basename(f), txt)
        self.rc = {}
        best = [p for p in reccmp_paths if os.path.exists(p)]
        if best:
            p = max(best, key=os.path.getmtime)
            for e in json.load(open(p, encoding="utf-8"))["data"]:
                self.rc[int(e["address"], 16)] = (e["name"], e.get("matching"), bool(e.get("effective")))

    def _structs(self, fname, txt):
        txt = re.sub(r"/\*.*?\*/", "", txt, flags=re.S)
        for m in re.finditer(r"\b(?:struct|class)\s+(\w+)\s*(?::\s*(?:public\s+)?([\w, public]+?))?\s*\{", txt):
            i, depth = m.end(), 1
            while i < len(txt) and depth:
                depth += (txt[i] == "{") - (txt[i] == "}")
                i += 1
            body = txt[m.end():i - 1]
            bases = [b.replace("public", "").strip() for b in (m.group(2) or "").split(",") if b.strip()]
            self.structs.setdefault(m.group(1), dict(file=fname, body=body, bases=bases))

    def func(self, ad):
        """-> (name, file, score, effective) or None"""
        a = self.annot.get(ad)
        r = self.rc.get(ad)
        if not a:
            return None
        nm = a[1] if a[1] else (r[0] if r else "?")
        return (nm, a[0], r[1] if r else None, r[2] if r else False)

    # ---- natural layout of a header struct (size, [(offset, name)]) or None
    def layout(self, name, depth=0):
        s = self.structs.get(name)
        if not s or depth > 4:
            return None
        off, mem, virt, align = 0, [], False, 4
        for b in s["bases"]:
            bl = self.layout(b, depth + 1)
            if bl is None:
                return None
            off = bl[0]
            mem += bl[1]
        # strip method bodies and nested braces: keep only top-level declaration lines
        body, d, buf = s["body"], 0, []
        for ch in body:
            if ch == "{":
                d += 1
            elif ch == "}":
                d -= 1
                if d == 0:
                    buf.append(";")
            elif d == 0:
                buf.append(ch)
        decls = [x.strip() for x in "".join(buf).split(";")]
        bitpos = None
        for dcl in decls:
            dcl = re.sub(r"//.*", "", dcl).strip()
            dcl = re.sub(r"^(public|private|protected)\s*:\s*", "", dcl).strip()
            if not dcl or "(" in dcl or dcl.startswith(("typedef", "friend", "enum", "using", "static", "#", "template")):
                if "virtual" in dcl:
                    virt = True
                continue
            m = re.match(r"((?:unsigned |signed |const |volatile )*[\w:]+(?:\s*\*+)?)\s*(\*?\s*\w+)\s*(\[[^\]]*\])*\s*(?::\s*(\d+))?$", dcl)
            if not m:
                return None
            ty, nm, arr, bits = m.group(1).replace("const ", "").replace("volatile ", "").strip(), m.group(2).strip("* "), m.group(3), m.group(4)
            ptr = "*" in dcl.split(nm)[0]
            if bits:
                if bitpos is None or bitpos + int(bits) > 32:
                    off = (off + 3) & ~3
                    mem.append((off, nm))
                    bitpos = 0
                    off += 4
                bitpos += int(bits)
                continue
            bitpos = None
            if ptr:
                sz, al = 4, 4
            elif ty in BASIC:
                sz = al = BASIC[ty]
            elif ty in self.structs:
                sub = self.layout(ty, depth + 1)
                if sub is None:
                    return None
                sz, al = sub[0], 4
            else:
                return None
            n = 1
            if arr:
                try:
                    for a_ in re.findall(r"\[([^\]]*)\]", dcl):
                        n *= int(a_, 0)
                except ValueError:
                    return None
            off = (off + al - 1) & ~(al - 1)
            mem.append((off, nm))
            off += sz * n
        if virt and not s["bases"]:
            mem = [(o + 4, n) for o, n in mem]
            off += 4
        return ((off + 3) & ~3, mem)


# ------------------------------------------------------------------ PS2 side

def ps2_layouts(path):
    """notes/ps2_types.md -> {class: (size, [(off, member)])}"""
    out = {}
    cur = None
    if not os.path.exists(path):
        return out
    for l in open(path, encoding="utf-8", errors="replace"):
        m = re.match(r"###\s+(\S+)\s+\(size (0x[0-9a-f]+)\)", l)
        if m:
            cur = m.group(1)
            out[cur] = (int(m.group(2), 16), [])
            continue
        m = re.match(r"\|\s*(0x[0-9a-f]+)\s*\|\s*(\w+)\s*\|", l)
        if m and cur:
            out[cur][1].append((int(m.group(1), 16), m.group(2)))
        elif l.startswith("##"):
            cur = None
    return out


def diff_pairs(path):
    """notes/ps2_types_diff.md summary rows -> {ps2 class: [(our class, conf, sizes)]}"""
    out = collections.defaultdict(list)
    if os.path.exists(path):
        for l in open(path, encoding="utf-8", errors="replace"):
            p = [x.strip() for x in l.split("|")]
            if len(p) > 9 and re.match(r"[\w:]+$", p[1]) and re.match(r"[\w:]+$", p[2]) and p[3] in ("HIGH", "MEDIUM", "LOW", "NAME"):
                out[p[1]].append((p[2], p[3], p[6]))
    return out


class Checker:
    def __init__(self, dbdir=None, src=None):
        dbdir = dossier.find_db(dbdir)
        ps2 = json.load(open(os.path.join(dbdir, "ps2db.json")))
        pc = json.load(open(os.path.join(dbdir, "pcdb.json")))
        mt = json.load(open(os.path.join(dbdir, "matches.json")))
        self.dbdir = dbdir
        self.P = {f["addr"]: f for f in ps2["funcs"]}
        self.C = {f["addr"]: f for f in pc["funcs"]}
        self.pc2ps = {p["pc"]: p for p in mt["pairs"]}
        self.ps2pc = collections.defaultdict(list)
        for p in mt["pairs"]:
            self.ps2pc[p["ps2"]].append(p)
        self.byname = collections.defaultdict(list)
        self.bycls = collections.defaultdict(list)
        for a, f in self.P.items():
            self.byname[re.sub(r"\(.*", "", f["name"])].append(a)
            c = dossier.cls_of(f["name"])
            if c:
                self.bycls[c].append(a)
        self.ours = Ours(src or os.path.join(ROOT, "src"), [os.path.join(NOTES, "reccmp.json"), os.path.join(ROOT, "build", "reccmp.json")])
        self.lay = ps2_layouts(os.path.join(NOTES, "ps2_types.md"))
        self.dpairs = diff_pairs(os.path.join(NOTES, "ps2_types_diff.md"))

    def known(self, name):
        return name in self.bycls or name in self.byname or name in self.lay

    def candidates(self, f):
        """caller-overlap PC candidates for an unpaired PS2 function: [(pc, hit, npc, nps)]"""
        mapped = set()
        for c in f.get("callers", []):
            for p in self.ps2pc.get(c, []):
                mapped.add(p["pc"])
        if len(mapped) < 2:
            return []
        out = []
        for pa, cf in self.C.items():
            if cf.get("library"):
                continue
            cs = set(cf.get("callers", []))
            hit = len(cs & mapped)
            if hit >= 2 and hit >= 0.6 * len(cs):
                out.append((pa, hit, len(cs), len(mapped)))
        nparam = len(dossier.ps2_params(f["name"]))
        out = [x for x in out if self.C[x[0]].get("retn") in (4 * nparam, None)]      # PC `ret N` must agree with the PS2 arg count
        out.sort(key=lambda x: -x[1])
        return out[:3]

    def func_report(self, a):
        f = self.P[a]
        pairs = self.ps2pc.get(a, [])
        res = dict(ps2=f["name"], addr=a, size=f["size"], paired=[], cand=[])
        for p in pairs:
            res["paired"].append((p["pc"], p["band"], p["stage"], self.ours.func(p["pc"])))
        if not pairs and f["size"] > 0 and f.get("callers"):
            nparam = len(dossier.ps2_params(f["name"]))
            for pa, hit, npc, nps in self.candidates(f):
                retn = self.C[pa].get("retn")
                res["cand"].append((pa, hit, npc, nps, retn, nparam, self.ours.func(pa)))
        return res

    def struct_report(self, cls, owners=()):
        lay = self.lay.get(cls)
        rep = dict(cls=cls, ps2=lay, ours=[])
        names = {}
        if cls in self.ours.structs:
            names[cls] = "same name"
        for oc in owners:                    # the class of an annotated paired / ret-N-consistent candidate function
            if oc in self.ours.structs:
                names.setdefault(oc, "owner of the paired / candidate function")
        for oc, conf, sz in self.dpairs.get(cls, []):
            if oc in self.ours.structs:
                names.setdefault(oc, "types_diff %s %s" % (conf, sz))
        if lay:
            pn = {re.sub(r"^m_", "", n).lower() for _, n in lay[1]}
            for sname, s in self.ours.structs.items():
                if sname in names:
                    continue
                mem = {re.sub(r"^(m_|p_)", "", x).lower() for x in re.findall(r"\b(\w+)\s*(?:\[[^\]]*\])?\s*(?::\s*\d+)?\s*;", s["body"])}
                if len(pn) >= 3 and len(pn & mem) * 2 >= len(pn):
                    names[sname] = "%d/%d member names" % (len(pn & mem), len(pn))
        for sname, why in names.items():
            ol = self.ours.layout(sname)
            agree = None
            if ol and lay:
                om = {o for o, _ in ol[1]}
                first = [o for o, _ in lay[1][:6]]
                agree = (ol[0] == lay[0], sum(1 for o in first if o in om), len(first))
            rep["ours"].append((sname, self.ours.structs[sname]["file"], why, ol[0] if ol else None, agree))
        return rep

    def check(self, name):
        """-> dict(name, verdict, lines[])"""
        lines = []
        is_cls = name in self.bycls or name in self.lay
        addrs = list(self.bycls.get(name, [])) if is_cls else list(self.byname.get(name, []))
        if not addrs and not is_cls:
            addrs = [a for n, al in self.byname.items() if n.endswith("::" + name) for a in al]
        if not addrs and not is_cls:
            return dict(name=name, verdict="unknown", lines=["no PS2 symbol or class named %s (names are case-sensitive; try Class::method)" % name])
        anyhit, onlylow = False, False
        owners, named = [], False
        for a in sorted(addrs):
            r = self.func_report(a)
            hits = []
            for pc, band, stage, of in r["paired"]:
                hits.append("paired %s %s/%s%s" % (hex(pc), band, stage, (" -> ours %s [%s]%s" % (of[0], of[1], " PLACEHOLDER" if PLACEHOLDER.search(of[0]) else "")
                                                                              if of else " (no annotation in src/)")))
                if of:
                    owners.append(of[0])
                    named = named or (band != "LOW" and not PLACEHOLDER.search(of[0]))
                if of and band != "LOW":
                    anyhit = True
                elif of:
                    onlylow = True
            for pa, hit, npc, nps, retn, nparam, of in r["cand"]:
                hits.append("caller-overlap candidate %s (%d of its %d PC callers are counterparts of this PS2 function's callers; ret %s vs %d PS2 args)%s" % (
                    hex(pa), hit, npc, retn, nparam, " -> ours %s [%s]%s" % (of[0], of[1], " PLACEHOLDER" if PLACEHOLDER.search(of[0]) else "") if of else " (no annotation in src/)"))
                if of:
                    anyhit = True
                    owners.append(of[0])
                    named = named or not PLACEHOLDER.search(of[0])
            if hits or not is_cls:
                lines.append("  %s (%d bytes, PS2 %s): %s" % (r["ps2"][:90], r["size"], hex(a), "; ".join(hits) or "no PC pair"))
        if is_cls:
            lines.append("  %d PS2 member functions; %d with a PC pair or candidate" % (len(addrs), sum(1 for l in lines if "paired" in l or "candidate" in l)))
            sr = self.struct_report(name, [dossier.cls_of(o + "(") or None for o in owners])
            if sr["ps2"]:
                lines.append("  PS2 layout: size %s, offsets %s" % (hex(sr["ps2"][0]), " ".join(hex(o) for o, _ in sr["ps2"][1][:6])))
            shaped = False
            for sname, f, why, osz, agree in sr["ours"]:
                txt = "  ours: struct %s (%s; %s) size %s" % (sname, f, why, hex(osz) if osz is not None else "?")
                if agree:
                    txt += "; same size %s, first offsets %d/%d present" % ("yes" if agree[0] else "NO", agree[1], agree[2])
                    if agree[0] and agree[1] >= max(1, agree[2] - 1):
                        shaped = True
                        named = True
                lines.append(txt)
            if shaped:
                anyhit = True
        verdict = ("yes" if named else "yes (placeholder name)") if anyhit else ("unknown" if onlylow else "no")
        return dict(name=name, verdict=verdict, lines=lines)


# ------------------------------------------------------------------ leads file

def lead_names(ck, finding):
    """backtick tokens of a lead's finding that name a PS2 class / function"""
    toks = []
    for span in re.findall(r"`([^`]+)`", finding):
        for t in re.findall(r"[A-Za-z_]\w*(?:::~?\w+)?", span):
            if t not in toks and ck.known(t) and not t[0].isdigit():
                toks.append(t)
    return toks[:6]


def run_leads(ck, path, write):
    txt = open(path, encoding="utf-8").read()
    marked = set()
    m5 = re.search(r"^## 5\. Outcomes.*?(?=^## |\Z)", txt, re.S | re.M)
    if m5:
        marked = {int(x) for x in re.findall(r"^\|\s*(\d+)\s*\|", m5.group(0), re.M)}
    rows = []
    for l in txt.split("\n"):
        m = re.match(r"\|\s*(\d+)\s*\|\s*(.*)", l)
        if m and "## 5" not in l and int(m.group(1)) <= 40 and l.count("|") >= 6:
            rows.append((int(m.group(1)), m.group(2)))
    out = ["", "## 6. Already modelled? (wl2 tools/ps2/leadcheck.py, %s)" % __import__("time").strftime("%Y-%m-%d"), "",
           "Per lead not marked by cx9 in section 5: yes = a PC function paired to the PS2 symbol (or an out-of-line PC copy found by caller",
           "overlap) is annotated in our src/, or a header struct has the PS2 size and offsets; no = PS2 symbols exist, nothing of ours is",
           "paired / annotated / shaped like it; unknown = name not in the PS2 symbols or LOW-band pairs only; 'yes (placeholder name)' = the function exists in src/ under a FUN_/cUnk0x name. Re-run: `python tools/ps2/leadcheck.py NAME`.", "",
           "| # | PS2 name checked | already modelled | evidence |", "|---|---|---|---|"]
    n = 0
    for num, finding in rows:
        if num in marked:
            continue
        names = lead_names(ck, finding)
        if not names:
            out.append("| %d | (no PS2 name found in the finding) | unknown | |" % num)
            continue
        for nm in names:
            r = ck.check(nm)
            ev = " ".join(x.strip() for x in r["lines"])[:420].replace("|", "/")
            out.append("| %d | %s | %s | %s |" % (num, nm, r["verdict"], ev))
            n += 1
    sec = "\n".join(out) + "\n"
    if write:
        if "## 6. Already modelled?" in txt:
            txt = txt[:txt.index("\n## 6. Already modelled?")].rstrip("\n") + "\n"
        open(path, "w", encoding="utf-8").write(txt + sec)
        print("appended section 6 (%d name checks) to %s" % (n, path))
    else:
        print(sec)


def selftest(ck):
    r = ck.check("cObjectControl")
    assert r["verdict"] == "yes", r        # sObjectFlags: a real name, same size
    assert any("sObjectFlags" in l for l in r["lines"]), r["lines"]
    r2 = ck.check("NoSuchClassAnywhere")
    assert r2["verdict"] == "unknown"
    print("leadcheck selftest OK: cObjectControl -> yes (sObjectFlags)")
    print("\n".join(r["lines"]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*")
    ap.add_argument("--leads", nargs="?", const=os.path.join(NOTES, "ps2_structure_leads.md"))
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--selftest", action="store_true")
    ap.add_argument("--db")
    a = ap.parse_args()
    ck = Checker(a.db)
    if a.selftest:
        return selftest(ck)
    if a.leads:
        return run_leads(ck, a.leads, a.write)
    for n in a.names:
        r = ck.check(n)
        print("%s: already modelled = %s" % (n, r["verdict"]))
        print("\n".join(r["lines"]))


if __name__ == "__main__":
    main()
