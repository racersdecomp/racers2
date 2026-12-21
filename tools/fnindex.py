#!/usr/bin/env python
"""fnindex.py - per-function history index.

One row per function below 100%, with its history scraped from the worker notes and queue:
agents that touched it (tag + date), the LAST verdict (one line), a verdict class, the number of attempts
mentioned, and a STALE flag when a rule set that covers the verdict's class is newer than the verdict.

Structured report line (parsed preferentially, anywhere in a notes file):
    FN 0xADDR old->new verdict-class: one-line verdict
e.g.  FN 0x4c00c0 53.7->100 shape: cursor assigned before the first string intrinsic
Classes: register slot scheduling tie structure inline data unknown (anything else is kept as written).

Usage: python tools/fnindex.py [--shared DIR] [--src DIR] [--print 0xADDR]
Notes live in $LR2_SHARED (default: the main checkout, see lr2paths.py); src/ is read from this tree for the unit name.
"""
import argparse, collections, datetime, glob, json, os, re, sys
import lr2paths

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)

# ---- editable: rule sets and when they became known (verdicts older than this, in the class, are STALE) ----
# (class, rule-set label, "YYYY-MM-DD HH:MM")
RULES = [
    ("register",   "register G13-G18 (cmp9)",   "2026-11-16 18:00"),
    ("slot",       "slot F17-F21 (cmp10)",      "2026-11-17 00:00"),
    ("scheduling", "scheduling Q7-Q12 (cmp11)", "2026-11-17 00:00"),
    ("tie",        "G10 ties (cmp12)",          "2026-11-17 00:00"),
]
# any "register" verdict older than this gets "re-read for shape" (b101: three register verdicts were source shape)
RESHAPE = ("register", "b101 finding", "2026-11-17 05:16")

# verdict class by keyword, first match wins (priority order)
CLASSES = [
    ("tie",        r"\bG10\b|\bties?\b|header member|flipped a tie|member added to the header"),
    ("slot",       r"stack slot|frame-slot|frame slot|slot order|slotorder|frame size|\[ebp-|parameter slot|dead parameter slot|spill slot"),
    ("scheduling", r"schedul|interleav|moved up|pairing|hoist|store order|operand order|priority"),
    ("register",   r"register|spill|\b(esi|edi|ebx|ebp|ecx|edx)\b|\bthis in\b|coalesc|swap"),
    ("inline",     r"inline|\bCSE\b|helper"),
    ("structure",  r"block|loop form|structur|polarity|branch|return exit|shape|exit"),
    ("data",       r"global|constant|\.rdata|\.data\b|string literal|table|initialiser"),
]
NEG = re.compile(r"no source lever|UNVERIFIED|residue|unfixable|not steerable|near-miss|gave up|reverted|could not|no lever", re.I)
WORKED = re.compile(r"->|\btried\b|\battempt|\bforms?\b|\bvariants?\b|\bshapes?\b|\d+(\.\d+)?\s?%|reverted", re.I)
ADDR = re.compile(r"\b0x([0-9a-fA-F]{6})\b")
FNLINE = re.compile(r"^\s*(?:[-*]\s*)?FN\s+0x([0-9a-fA-F]{6})\s+(\S+?)\s+([A-Za-z-]+)\s*:\s*(.*)$")
MAXLIST = 4          # a segment naming more addresses than this is a list: touch only, no verdict


def dt(s):
    return datetime.datetime.strptime(s, "%Y-%m-%d %H:%M")


def classify(text):
    for cls, pat in CLASSES:
        if re.search(pat, text, re.I):
            return cls
    return "unknown"


def clean(s, n=230):
    s = re.sub(r"\s+", " ", s.replace("|", "/")).strip(" -*")
    return s if len(s) <= n else s[: n - 3].rstrip() + "..."


def sentences(text):
    return [x.strip() for x in re.split(r"(?<=[.;])\s+(?=[A-Z0-9`(\"'*(])", text) if x.strip()]


class Hit:
    __slots__ = ("strong", "tag", "when", "src", "worked", "verdict", "cls", "structured", "old_new", "order")

    def __init__(self, **kw):
        for k in self.__slots__:
            setattr(self, k, kw.get(k))


def pick_verdict(seg, addr):
    """one-line verdict for addr from a segment that mentions few addresses"""
    if seg.lstrip().startswith("|"):
        cells = [c.strip() for c in seg.strip().strip("|").split("|")]
        if len(cells) >= 4:
            return clean(cells[-1])
        return clean(" ".join(cells[1:]))
    if seg.lstrip().startswith(("#", "Scratch")) or "fscore variant specs" in seg:
        return None
    sents = sentences(seg)
    a = ("0x" + addr).lower()
    for i, t in enumerate(sents):
        if a in t.lower():
            out = t
            if len(re.sub(r"0x[0-9a-fA-F]{6}|[\s,;()-]", "", t)) < 25 and i + 1 < len(sents):
                out += " " + sents[i + 1]
            if classify(out) != "unknown" or NEG.search(out) or VERDICT_KW.search(out):
                return clean(out)
    keyed = [s for s in sents if classify(s) != "unknown" or NEG.search(s)]
    return clean(" ".join(keyed[:2])) if keyed else None


def segments_md(path):
    """blocks: table rows, bullets (with continuation lines), paragraphs"""
    segs, cur = [], []
    for line in open(path, encoding="utf-8", errors="replace"):
        line = line.rstrip("\n")
        st = line.strip()
        if not st:
            if cur:
                segs.append(" ".join(cur)); cur = []
            continue
        if st.startswith("|") or st.startswith("#") or re.match(r"^([-*]|\d+\.)\s", st) or not line.startswith((" ", "\t")) and cur and cur[-1].startswith("|"):
            if cur:
                segs.append(" ".join(cur)); cur = []
        cur.append(st)
        if st.startswith("|") or st.startswith("#"):
            segs.append(" ".join(cur)); cur = []
    if cur:
        segs.append(" ".join(cur))
    return segs


VERDICT_KW = re.compile(r"\bdone\b|released|\btried\b|reverted|residue|\bfree\b|->|\d+\.\d+|lever|forms|shape|\bmatch", re.I)
SPLIT = re.compile(r";|,\s+(?=0x[0-9a-fA-F]{6})")


def scan(shared, known):
    hits = collections.defaultdict(list)       # addr -> [Hit]
    order = [0]
    nd = os.path.join(shared, "notes")

    def mt(p):
        return datetime.datetime.fromtimestamp(os.path.getmtime(p))

    wfiles = sorted(glob.glob(os.path.join(nd, "workers", "*.md")), key=lambda p: (mt(p), p))
    # tag -> best known date: its worker note's mtime, else the day of its queue line (end of day: conservative)
    tag_date = {os.path.basename(p)[:-3]: mt(p) for p in wfiles}
    qlines = []
    q = os.path.join(nd, "queue.md")
    if os.path.exists(q):
        for line in open(q, encoding="utf-8", errors="replace"):
            m = re.match(r"^- (\d{4}-\d{2}-\d{2}) ([A-Z]+) (\w+)", line)
            if m:
                d = datetime.datetime.strptime(m.group(1), "%Y-%m-%d").replace(hour=23, minute=59)
                qlines.append((d, m.group(2), m.group(3), line))
                if m.group(2) in ("DONE", "LAUNCH", "LAUNCHED"):
                    tag_date.setdefault(m.group(3), d)
    tags = set(tag_date)

    def add(addr, **kw):
        order[0] += 1
        kw.setdefault("strong", True)
        hits[addr].append(Hit(order=order[0], **kw))

    def clause_hits(text, dtag, dwhen, src):
        for cl in SPLIT.split(text):
            addrs = {a.lower() for a in ADDR.findall(cl)} & known
            if not addrs:
                continue
            cl = re.split(r"LAUNCH(?:ED)?", cl)[0]
            tag = dtag if src == "queue" else next((t for t in re.findall(r"[A-Za-z]+\d+[a-z]?\d*", cl) if t in tags), dtag)
            when = tag_date.get(tag, dwhen) if src == "big_claims" else dwhen
            lst = len(addrs) > MAXLIST
            v = None
            early = min(cl.lower().find("0x" + a) for a in addrs) < 60       # the clause is ABOUT the address
            if not lst and early and src != "queue" and VERDICT_KW.search(cl):   # queue lines are summaries: touches only
                body = re.sub(r"0x[0-9a-fA-F]{6}", " ", cl)
                if src == "big_claims":
                    body = re.sub(r"\b%s\b|\b\d\d:\d\d\b" % re.escape(tag), " ", body)
                else:
                    body = re.sub(r"\b\d\d:\d\d\b|\(w/[^)]*\)|^\s*-\s*\d{4}-\d\d-\d\d\s+[A-Z]+", " ", body)
                body = clean(body)
                if len(body) >= 30:
                    v = body
            for a in addrs:
                add(a, tag=tag, when=when, src=src, worked=bool(v and WORKED.search(cl)), verdict=v, strong=(src != "big_claims"),
                    cls=classify(v) if v else None, structured=False)

    for p in wfiles:
        base = os.path.basename(p)
        tag, when = base[:-3], mt(p)
        for seg in segments_md(p):
            fm = FNLINE.match(seg)
            if fm and fm.group(1).lower() in known:
                add(fm.group(1).lower(), tag=tag, when=when, src=base, worked=True, verdict=clean(fm.group(4)),
                    cls=fm.group(3).lower(), structured=True, old_new=fm.group(2))
                continue
            addrs = {a.lower() for a in ADDR.findall(seg)} & known
            lst = len(addrs) > MAXLIST
            for a in addrs:
                v = None if lst else pick_verdict(seg, a)
                add(a, tag=tag, when=when, src=base, worked=(not lst) and bool(WORKED.search(seg)),
                    strong=seg.lstrip().startswith("|") or seg.lower().find("0x" + a) < 40, verdict=v, cls=classify(v) if v else None, structured=False)
    for d, kind, tag, line in qlines:
        if kind == "DONE":
            body = line.split("): ", 1)[1] if "): " in line else line.split(":", 1)[-1]
            clause_hits(body, tag, d, "queue")
        else:                                    # launches / users: touch only
            for a in {a.lower() for a in ADDR.findall(line)} & known:
                add(a, tag=tag, when=d, src="queue", worked=False, verdict=None, cls=None, structured=False)
    bc = os.path.join(nd, "big_claims.md")
    if os.path.exists(bc):
        for line in open(bc, encoding="utf-8", errors="replace"):
            clause_hits(line, "big", mt(bc), "big_claims")
    return hits


def stale_flags(h):
    """flags for the last verdict h"""
    flags = []
    if not h or not h.verdict:
        return flags
    for cls, label, when in RULES:
        if h.cls == cls and h.when < dt(when):
            flags.append("STALE (%s)" % label)
    cls, label, when = RESHAPE
    if h.cls == cls and h.when < dt(when):
        flags.append("re-read for shape (%s)" % label)
    return flags


def unit_map(src):
    um = {}
    for p in lr2paths.src_files(".cpp", srcdir=src):
        try:
            txt = open(p, encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        for m in re.finditer(r"//\s*(?:FUNCTION|STUB):\s*LEGORACERS2\s+0x([0-9a-fA-F]+)", txt):
            um.setdefault(m.group(1).lower().zfill(6), os.path.basename(p))
    return um


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--shared", default=os.environ.get("LR2_SHARED") or __import__("lr2paths").SHARED)
    ap.add_argument("--src", default=None)
    ap.add_argument("--print", dest="pr", default=None, help="print the row for one address")
    a = ap.parse_args()
    shared = a.shared
    src = a.src or os.path.join(ROOT, "src")
    if not os.path.isdir(src):
        src = os.path.join(shared, "src")
    if not os.path.exists(os.path.join(shared, "notes", "progress", "treemap.json")): raise SystemExit('fnindex.py: needs ' + os.path.join(shared, "notes", "progress", "treemap.json") + ' (local notes data, not in the repo)')
    tm = json.load(open(os.path.join(shared, "notes", "progress", "treemap.json")))
    if not os.path.exists(os.path.join(shared, "notes", "reccmp.json")): raise SystemExit('fnindex.py: needs ' + os.path.join(shared, "notes", "reccmp.json") + ' (local notes data, not in the repo)')
    rc = json.load(open(os.path.join(shared, "notes", "reccmp.json")))
    names = {e["address"].lower(): e["name"] for e in rc["data"]}
    eff = {e["address"].lower() for e in rc["data"] if e.get("effective")}
    rows = {}
    for e in tm:
        sc = e.get("score")
        if sc is None or sc >= 100 or e["status"] == "nosource":
            continue
        ad = e["addr"].lower().zfill(6)
        rows[ad] = dict(addr="0x" + ad, name=names.get("0x" + ad, ""), unit=None, tunit=e["unit"].lower(), size=e["size"],
                        score=round(sc, 2), unmatched=round(e["size"] * (100 - sc) / 100.0, 1), status=e["status"],
                        eff=("0x" + ad) in eff)
    um = unit_map(src)
    hits = scan(shared, set(rows))
    out = []
    for ad, r in rows.items():
        r["unit"] = um.get(ad, "(" + r["tunit"] + ")")
        hs = sorted(hits.get(ad, []), key=lambda h: (h.when, h.order))
        tags = []
        for h in hs:
            t = "%s %s" % (h.tag, h.when.strftime("%m-%d"))
            if t not in tags:
                tags.append(t)
        vs = [h for h in hs if h.verdict]
        st = [h for h in vs if h.structured]
        known_cls = [h for h in vs if h.cls and h.cls != "unknown"]
        # structured FN lines win; else the last verdict that has a class (a bare "done 78.4" says nothing)
        strong = [h for h in known_cls if h.strong]      # the address opens the segment (row / bullet), not a late mention
        last = (st or strong or known_cls or vs)[-1] if (st or strong or known_cls or vs) else None
        r["agents"] = tags
        r["mentions"] = len(hs)
        r["attempts"] = sum(1 for h in hs if h.worked)
        if last:
            r["verdict"] = last.verdict
            r["class"] = last.cls or "unknown"
            r["verdict_by"] = "%s %s" % (last.tag, last.when.strftime("%Y-%m-%d %H:%M" if last.src not in ("queue",) else "%Y-%m-%d"))
            r["verdict_src"] = last.src
            r["structured"] = last.structured
            r["flags"] = stale_flags(last)
            if "no source lever found" in last.verdict.lower() and not r["flags"]:
                r["flags"].append("NO-LEVER (logged; skip unless you have a new idea)")
        else:
            r.update(verdict="", **{"class": "unknown"}, verdict_by="", verdict_src="", structured=False, flags=[])
        if r["eff"]:
            r["flags"].insert(0, "100* effective (same instructions, other order: not open work)")
        out.append(r)
    out.sort(key=lambda r: (r["eff"], -r["unmatched"], r["addr"]))     # 100%* effective rows after the open work

    if a.pr:
        k = a.pr.lower().replace("0x", "").zfill(6)
        print(json.dumps([r for r in out if r["addr"] == "0x" + k], indent=1))
        return 0

    nd = os.path.join(shared, "notes")
    with open(os.path.join(nd, "progress", "fnindex.json"), "w", encoding="utf-8") as f:
        json.dump(dict(generated=datetime.datetime.now().isoformat(timespec="minutes"),
                       rules=RULES + [RESHAPE], functions=out), f, indent=1)
    nstale = sum(1 for r in out if any(x.startswith("STALE") for x in r["flags"]))
    nre = sum(1 for r in out if any(x.startswith("re-read") for x in r["flags"]))
    neff = sum(1 for r in out if r["eff"])
    lines = []
    w = lines.append
    w("# Function index (generated by tools/fnindex.py; do not edit)")
    w("")
    nonly = sum(1 for r in out if any(x.startswith("re-read") for x in r["flags"]) and not any(x.startswith("STALE") for x in r["flags"]))
    nlev = sum(1 for r in out if any(x.startswith("NO-LEVER") for x in r["flags"]))
    w("Generated %s. %d functions below 100%% (sizes and scores: notes/progress/treemap.json; names: notes/reccmp.json), "
      "history scraped from notes/workers/*.md, big_claims.md, queue.md. %d rows carry a STALE flag, %d more a re-read-for-shape flag only; %d rows are flagged NO-LEVER (verdict already logs \"no source lever found\" and no newer rule applies: skip them); "
      "%d rows are 100%%* effective matches (same instructions, other order: marked and sorted last, not open work)." %
      (datetime.datetime.now().strftime("%Y-%m-%d %H:%M"), len(out), nstale, nonly, nlev, neff))
    w("")
    w("**How to use**: before touching a function, find its row (grep the address). Sorted by unmatched bytes, largest first; 100%* effective rows come last.")
    w("- `unmatched` = size x (100 - score) / 100. `unit` = the .cpp that carries its annotation (or the unit start address).")
    w("- `agents` = tags that mentioned it (file mtime date for notes files, line date for queue.md): who has already tried.")
    w("- `att` = notes segments that report work on it (a score change, 'tried', 'forms'); `ment` = all mentions incl. plain lists.")
    w("- `class` = keyword class of the LAST verdict (register / slot / scheduling / tie / structure / inline / data / unknown).")
    w("- `verdict` = the last verdict, one line, by whom and when. A line `FN 0xADDR old->new class: text` in a notes file "
      "(see notes/worktree_brief.md 'Function index') beats scraped text.")
    w("- **STALE** = a rule set covering the verdict's class is NEWER than the verdict, so \"no source lever found\" may no longer hold: "
      "distrust it and re-read the rules. **re-read for shape** = a register verdict older than b101's finding (about half of "
      "the re-checked register / 'this spilled' verdicts were source shape). Dates are note-file mtimes (an upper bound), so a "
      "missing flag does not prove a verdict is fresh.")
    w("")
    w("Rule dates (editable table in tools/fnindex.py): " + "; ".join("%s %s" % (l, d) for _, l, d in RULES) +
      "; re-read: %s %s." % (RESHAPE[1], RESHAPE[2]))
    w("")
    w("| address | function | unit | size | score | unmatched | att/ment | agents | class | verdict | flags |")
    w("|---|---|---|---|---|---|---|---|---|---|---|")
    for r in out:
        ag = ", ".join(r["agents"][-5:]) + (" (+%d)" % (len(r["agents"]) - 5) if len(r["agents"]) > 5 else "")
        vd = r["verdict"]
        if vd:
            vd = "%s [%s%s]" % (vd, r["verdict_by"], " FN" if r["structured"] else "")
        w("| %s | %s | %s | %d | %.1f | %.0f | %d/%d | %s | %s | %s | %s |" % (
            r["addr"], clean(r["name"], 40), r["unit"], r["size"], r["score"], r["unmatched"], r["attempts"], r["mentions"],
            ag or "-", r["class"], vd or "-", "; ".join(r["flags"]) or ""))
    with open(os.path.join(nd, "fnindex.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    print("fnindex: %d rows, %d STALE, %d re-read -> notes/fnindex.md, notes/progress/fnindex.json" % (len(out), nstale, nre))
    return 0


if __name__ == "__main__":
    sys.exit(main())
