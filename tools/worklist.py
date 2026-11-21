#!/usr/bin/env python
"""worklist.py - which unmatched functions have a CONCRETE reason to be opened (perm5; wl2 revision).

usage: python tools/worklist.py [--class SUBSTR] [--max-size N] [--hint-only] [--untried-only] [--exclude-recent HOURS]
                                [--effective] [--include-hard] [--top N] [--out FILE] [--residue FILE]
       python tools/worklist.py --why 0xADDR      # who tried it: tags, age, the one line of each note that mentions it
       python tools/worklist.py --selftest

Joins, per function below 100% (notes/ = the main checkout's notes, LR2_SHARED):
  size, score, unit      notes/fnindex.md
  100%* rows             notes/reccmp.json (or build/reccmp.json, whichever is newest) entries flagged "effective" are DROPPED
                         (same instructions, other order: not open work) unless --effective is given (then only those are listed).
  residue classes        notes/residue_tally.tsv (tools/residue_tally.py output; rerun it for fresh classes). A warning is printed
                         when it is older than the newest reccmp.json. --residue FILE overrides.
  earlier agents (A/B)   A = distinct notes/workers/*.md that mention the address (regex 0x[45][0-9a-f]{5}); B = of those, modified in
                         the last 48 h. Rows with A >= HARD_AGENTS (5) are HIDDEN unless --include-hard (the count is printed).
  hints                  sched:<verdict>  a row in notes/schedhints.md whose verdict names a concrete cluster
                                          (PRE-ORDER ALIAS-ORIG ALIAS-OURS CROSS-BARRIER FALSE-DEP-OURS; not UNEXPLAINED/KNOCK-ON/UNMAPPED/ARTEFACT)
                         reg:<verdict>    a row in notes/reghints.md (SWAP SWAP-TIE ADD-WEIGHT REORDER ROTATION; not none/FAILED/ISOLATED-SKIP/MIXED)
                                          and the row still has a register class in the FRESH residue tally. The table's age is printed;
                                          "STALE" when it is older than the residue tally or reccmp.json (regenerate: python tools/regwhy.py --batch).
                         tie              residue class "x87 operand order" / "commutative operand order" / "RNG imul operand order":
                                          the symbol-numbering levers apply (perm.sh route fpcommute; X16 X17 X27 X28).
                         ps2              notes/ps2_names.md pair of band HIGH/MEDIUM for a function whose last verdict class is
                                          inline / slot / structure / shape: a pointer to `python tools/ps2/dossier.py ADDR`, not a verdict.
  untried (per kind)     a hint is TRIED only if some worker note mentions the address on the same line as (or within one line of) a
                         LEVER keyword of that kind (LEVER_WORDS below); otherwise it is untried and marked with *.
Rank: functions with an untried sched/reg/tie hint first (more first), then those with an untried ps2 pointer, then smaller size. Prints the totals by hint kind.
"""
import argparse
import collections
import glob
import json
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ADDR = re.compile(r"0x[45][0-9a-f]{5}")
SCHED_OK = {"PRE-ORDER", "ALIAS-ORIG", "ALIAS-OURS", "CROSS-BARRIER", "CROSS-BARRIER?", "FALSE-DEP-OURS"}
REG_OK = {"SWAP", "SWAP-TIE", "ADD-WEIGHT", "REORDER", "ROTATION"}
TIE_CLASSES = ("x87 operand order", "commutative operand order", "RNG imul operand order")
PS2_CLASSES = {"inline", "slot", "structure", "shape"}
# Lever keywords per hint kind. A hint is TRIED when a worker note has the function's address and one of these words on the
# same line or an adjacent line (WINDOW lines either side). Keep the lists short and specific: a generic word marks too many rows tried.
LEVER_WORDS = {
    "sched": re.compile(r"schedwhy|schedhints?|PRE-ORDER|ALIAS-ORIG|ALIAS-OURS|CROSS-BARRIER|FALSE-DEP|statement order|\bQ(7|8|9|10|11|12)\b", re.I),
    "reg": re.compile(r"regwhy|reghints?|regprio|SWAP-TIE|ADD-WEIGHT|\bR2[126]\b|ref(erence)? count|callee-saved (role|swap)", re.I),
    "tie": re.compile(r"\bX1[67]\b|\bX2[78]\b|numbering|tiepredict|fpcommute|operand order|\bG10\b", re.I),
    "ps2": re.compile(r"\bps2\b|dossier", re.I),
}
WINDOW = 1
HARD_AGENTS = 5          # --include-hard threshold: rows with this many earlier notes are hidden by default
RECENT_H = 48
REG_CLASSES = ("scratch-register rotation", "callee-saved role swap", "callee/scratch role mix", "reg-reg copy coalescing",
               "register choice", "register-only", "scheduling+register", "register reload", "constant cached in callee-saved")


def shared_root():
    r = os.environ.get("LR2_SHARED")
    if r:
        return r
    try:
        c = subprocess.check_output(["git", "rev-parse", "--git-common-dir"], cwd=HERE, text=True).strip()
        return os.path.dirname(os.path.abspath(os.path.join(HERE, c)))
    except (OSError, subprocess.CalledProcessError):
        return os.path.dirname(HERE)


def table_rows(path):
    """{addr: (verdict, hint)} from a schedhints/reghints markdown table"""
    out = {}
    if not os.path.exists(path):
        return out
    for line in open(path, encoding="utf-8", errors="replace"):
        p = [x.strip() for x in line.split("|")]
        if len(p) >= 6 and p[1].startswith("0x"):
            out[p[1]] = (p[4], p[5])
    return out


def load_fnindex(path):
    rows = {}
    for line in open(path, encoding="utf-8", errors="replace"):
        p = [x.strip() for x in line.split("|")]
        if len(p) < 10 or not p[1].startswith("0x"):
            continue
        try:
            rows[p[1]] = dict(fn=p[2], unit=p[3], size=int(p[4]), score=float(p[5]), cls=p[9])
        except ValueError:
            pass
    return rows


def load_residue(path):
    out = {}
    if not path or not os.path.exists(path):
        return out
    for i, line in enumerate(open(path, encoding="utf-8", errors="replace")):
        f = line.rstrip("\n").split("\t")
        if i == 0 or len(f) < 4:
            continue
        out[f[0]] = [re.sub(r"\[.*?\]", "", c).strip() for c in f[3].split(";") if c.strip()]
    return out


def load_ps2(path):
    out = {}
    if os.path.exists(path):
        for line in open(path, encoding="utf-8", errors="replace"):
            p = [x.strip() for x in line.split("|")]
            if len(p) >= 7 and p[1].startswith("0x"):
                out[p[1]] = p[5]
    return out


def scan_notes(notes):
    """-> (mentions {addr: {tag: (mtime, first line)}}, levers {addr: set(kind)}) from notes/workers/*.md.
    A kind is a lever for an address when a LEVER_WORDS[kind] match sits within WINDOW lines of a line carrying the address."""
    ment = collections.defaultdict(dict)
    levers = collections.defaultdict(set)
    for f in sorted(glob.glob(os.path.join(notes, "workers", "*.md"))):
        tag = os.path.splitext(os.path.basename(f))[0]
        lines = open(f, encoding="utf-8", errors="replace").read().split("\n")
        mt = os.path.getmtime(f)
        hit = {k: [bool(w.search(l)) for l in lines] for k, w in LEVER_WORDS.items()}
        for i, l in enumerate(lines):
            for ad in set(ADDR.findall(l)):
                if tag not in ment[ad]:
                    ment[ad][tag] = (mt, l.strip())
                for k in LEVER_WORDS:
                    if any(hit[k][max(0, i - WINDOW):i + WINDOW + 1]):
                        levers[ad].add(k)
    return ment, levers


def effective_set(paths):
    """-> (set of effective addresses, path used, mtime) from the newest existing reccmp.json"""
    paths = [p for p in paths if os.path.exists(p)]
    if not paths:
        return set(), None, 0
    p = max(paths, key=os.path.getmtime)
    out = set()
    for e in json.load(open(p, encoding="utf-8"))["data"]:
        if e.get("effective"):
            out.add(e["address"].lower())
    return out, p, os.path.getmtime(p)


def hours(t):
    return (time.time() - t) / 3600.0


def why(notes, ad):
    ment, _ = scan_notes(notes)
    m = ment.get(ad, {})
    print("%s: %d notes mention it (%d in the last %d h)" % (ad, len(m), sum(1 for v in m.values() if hours(v[0]) <= RECENT_H), RECENT_H))
    for tag, (mt, line) in sorted(m.items(), key=lambda kv: -kv[1][0]):
        print("  %-10s %s (%.0f h ago)  %s" % (tag, time.strftime("%m-%d %H:%M", time.localtime(mt)), hours(mt), line[:300]))
    # style: rows of notes/style_deviations.tsv (tools/stylecensus.py). Context only: on validation the conforming form
    # did not beat chance (notes/style_census.md "Validation"), so read it as "this differs from the unit", not as a lever.
    tsv = os.path.join(notes, "style_deviations.tsv")
    if os.path.exists(tsv):
        for line in open(tsv, encoding="utf-8", errors="replace"):
            p = line.rstrip("\n").split("\t")
            if len(p) >= 9 and p[0] == ad:
                tested = p[9] if len(p) > 9 and p[9] else ""
                print("  style      %s: has %s; %s norm %s %s -> %s (%s)" % (
                    p[3], p[4], p[5], p[6], p[7], p[8], ("TESTED: " + tested) if tested else "census context, untested; such rows gained 1 of 16"))
    return len(m)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--class", dest="cls", help="substring of a residue class or of the fnindex class (case-insensitive)")
    ap.add_argument("--max-size", type=int, default=0)
    ap.add_argument("--hint-only", action="store_true", help="only functions with at least one hint")
    ap.add_argument("--untried-only", action="store_true", help="only functions with at least one untried hint")
    ap.add_argument("--exclude-recent", type=float, default=0, metavar="HOURS",
                    help="drop functions mentioned in a worker note modified within HOURS")
    ap.add_argument("--effective", action="store_true", help="list ONLY the 100%%* (effective match) rows; default drops them")
    ap.add_argument("--include-hard", action="store_true", help="also list rows that %d or more worker notes already mention" % HARD_AGENTS)
    ap.add_argument("--why", metavar="ADDR", help="list the notes (tag, age, one line) that mention ADDR, then exit")
    ap.add_argument("--selftest", action="store_true")
    ap.add_argument("--top", type=int, default=0)
    ap.add_argument("--out", help="write the table here (markdown) instead of stdout")
    ap.add_argument("--residue", help="residue tsv (default: notes/residue_tally.tsv)")
    a = ap.parse_args()

    root = shared_root()
    notes = os.path.join(root, "notes")
    if a.selftest:
        return selftest(notes)
    if a.why:
        why(notes, a.why.lower() if a.why.lower().startswith("0x") else "0x" + a.why.lower())
        return
    fx = load_fnindex(os.path.join(notes, "fnindex.md"))
    resf = a.residue or os.path.join(notes, "residue_tally.tsv")
    residue = load_residue(resf)
    eff, rcpath, rct = effective_set([os.path.join(notes, "reccmp.json"), os.path.join(root, "build", "reccmp.json"),
                                      os.path.join(os.path.dirname(HERE), "build", "reccmp.json")])
    warn = []
    if resf and os.path.exists(resf) and rct and os.path.getmtime(resf) < rct - 60:
        warn.append("WARNING: residue file %s is %.1f h older than %s: classes may be stale (python tools/residue_tally.py)" % (
            resf, (rct - os.path.getmtime(resf)) / 3600.0, rcpath))
    if not residue:
        warn.append("WARNING: no residue classes loaded from %s" % resf)
    sched = table_rows(os.path.join(notes, "schedhints.md"))
    regp = os.path.join(notes, "reghints.md")
    reg = table_rows(regp)
    ps2 = load_ps2(os.path.join(notes, "ps2_names.md"))
    reg_age = hours(os.path.getmtime(regp)) if reg else None
    reg_stale = bool(reg) and ((rct and os.path.getmtime(regp) < rct - 60) or (os.path.exists(resf) and os.path.getmtime(regp) < os.path.getmtime(resf) - 60))
    sched_age = hours(os.path.getmtime(os.path.join(notes, "schedhints.md"))) if sched else None

    now = time.time()
    ment, levers = scan_notes(notes)

    rows = []
    n_eff = n_hard = 0
    for ad, r in fx.items():
        if r["score"] >= 100:
            continue
        if (ad in eff) != a.effective:
            n_eff += (ad in eff)
            continue
        if a.max_size and r["size"] > a.max_size:
            continue
        classes = residue.get(ad, [])
        if a.cls and not any(a.cls.lower() in c.lower() for c in classes + [r["cls"]]):
            continue
        m = ment.get(ad, {})
        nrec = sum(1 for v in m.values() if now - v[0] <= RECENT_H * 3600)
        last = max((v[0] for v in m.values()), default=0)
        if a.exclude_recent and last and (now - last) < a.exclude_recent * 3600:
            continue
        lv = levers.get(ad, set())
        hints = []                                  # (kind, untried)
        if ad in sched and sched[ad][0] in SCHED_OK:
            hints.append(("sched:" + sched[ad][0], "sched" not in lv))
        if ad in reg and reg[ad][0] in REG_OK and any(rc in c for c in classes for rc in REG_CLASSES):
            hints.append(("reg:" + reg[ad][0] + ("~" if reg_stale else ""), "reg" not in lv))
        if any(t in c for c in classes for t in TIE_CLASSES):
            hints.append(("tie", "tie" not in lv))
        if ps2.get(ad) in ("HIGH", "MEDIUM") and r["cls"] in PS2_CLASSES:
            hints.append(("ps2", "ps2" not in lv))
        if a.hint_only and not hints:
            continue
        nu = sum(1 for h in hints if h[1])
        if a.untried_only and not nu:
            continue
        if len(m) >= HARD_AGENTS and not a.include_hard:
            n_hard += 1
            continue
        rows.append(dict(addr=ad, size=r["size"], score=r["score"], unit=r["unit"], cls=r["cls"], classes=classes,
                         n=len(m), nrec=nrec, age=((now - last) / 3600 if last else None), hints=hints, nu=nu,
                         nc=sum(1 for h in hints if h[1] and h[0] != "ps2")))
    rows.sort(key=lambda x: (-x["nc"], -x["nu"], x["size"]))          # sched/reg/tie untried first; ps2 (loose) only breaks ties
    if a.top:
        rows = rows[:a.top]

    out = ["| addr | size | score | unit | class | agents (48h) | last note (h) | hints (* = untried, ~ = stale table) | residue classes |",
           "|---|---|---|---|---|---|---|---|---|"]
    for x in rows:
        out.append("| %s | %d | %.1f | %s | %s | %d (%d) | %s | %s | %s |" % (
            x["addr"], x["size"], x["score"], x["unit"], x["cls"], x["n"], x["nrec"], "-" if x["age"] is None else "%.0f" % x["age"],
            " ".join(k + ("*" if u else "") for k, u in x["hints"]) or "-", "; ".join(x["classes"][:3])))
    tot = collections.Counter()
    untried = collections.Counter()
    for x in rows:
        for k, u in x["hints"]:
            tot[k.split(":")[0]] += 1
            untried[k.split(":")[0]] += u
    withh = sum(1 for x in rows if x["hints"])
    withu = sum(1 for x in rows if x["nu"])
    foot = ["", "functions listed: %d (of %d rows below 100%% in fnindex); with at least one hint: %d; with an untried hint: %d" % (
        len(rows), sum(1 for r in fx.values() if r["score"] < 100), withh, withu),
        "by hint kind (all / untried): " + ", ".join("%s %d / %d" % (k, tot[k], untried[k]) for k in ("sched", "reg", "tie", "ps2")),
        "dropped: %d %s; %d hidden by the attempts gate (>= %d notes; --include-hard)" % (
            n_eff, "non-effective rows (--effective lists only 100%*)" if a.effective else "100%* effective matches (--effective)",
            n_hard, HARD_AGENTS),
        "residue file: %s (%.1f h old); reccmp.json: %s (%.1f h old); fnindex generated %s" % (
            resf, hours(os.path.getmtime(resf)) if os.path.exists(resf) else -1, rcpath, hours(rct) if rct else -1,
            time.strftime("%Y-%m-%d %H:%M", time.localtime(os.path.getmtime(os.path.join(notes, "fnindex.md"))))),
        "hint tables: reghints.md %s, schedhints.md %s%s" % (
            "%.0f h old" % reg_age if reg_age is not None else "missing", "%.0f h old" % sched_age if sched_age is not None else "missing",
            " ; reghints STALE (older than the residue tally / reccmp.json: reg hints marked ~; regenerate with tools/regwhy.py --batch)" if reg_stale else "")]
    foot = warn + foot
    text = "\n".join(out + foot) + "\n"
    if a.out:
        with open(a.out, "w", encoding="utf-8") as fh:
            fh.write(text)
        print("\n".join(foot[1:] if not warn else foot))
    else:
        sys.stdout.write(text)


def selftest(notes):
    ment, levers = scan_notes(notes)
    n = len(ment.get("0x48ae20", {}))
    assert n >= HARD_AGENTS, "0x48ae20 should be mentioned by many notes, got %d" % n
    assert LEVER_WORDS["tie"].search("tried X16 numbering") and not LEVER_WORDS["tie"].search("plain list 0x401000")
    assert LEVER_WORDS["reg"].search("regwhy says SWAP-TIE") and not LEVER_WORDS["reg"].search("nothing here")
    fx = load_fnindex(os.path.join(notes, "fnindex.md"))
    eff, _, _ = effective_set([os.path.join(notes, "reccmp.json")])
    assert "0x477830" in eff, "0x477830 is an effective match (100%*) in the current reccmp.json"
    import io, contextlib
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        why(notes, "0x48ae20")
    assert buf.getvalue().count("\n") > HARD_AGENTS
    print("worklist selftest OK: 0x48ae20 in %d notes, %d effective addresses, %d fnindex rows" % (n, len(eff), len(fx)))


if __name__ == "__main__":
    main()
