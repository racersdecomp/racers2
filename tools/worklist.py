#!/usr/bin/env python
"""worklist.py - which unmatched functions have a CONCRETE reason to be opened (perm5).

usage: python tools/worklist.py [--class SUBSTR] [--max-size N] [--hint-only] [--untried-only] [--exclude-recent HOURS]
                                [--top N] [--out FILE] [--residue FILE]

Joins, per function below 100% (notes/ = the main checkout's notes, LR2_SHARED):
  size, score, unit      notes/fnindex.md
  residue classes        notes/residue_tally.tsv or notes/scratch_keep/pr1/residue_now.tsv (the newer file; --residue overrides;
                         both are tools/residue_tally.py output, so rerun that for fresh classes)
  earlier agents         number of notes/workers/*.md that mention the address (last mention age shown)
  hints                  sched:<verdict>  a row in notes/schedhints.md whose verdict names a concrete cluster
                                          (PRE-ORDER ALIAS-ORIG ALIAS-OURS CROSS-BARRIER FALSE-DEP-OURS; not UNEXPLAINED/KNOCK-ON/UNMAPPED/ARTEFACT)
                         reg:<verdict>    a row in notes/reghints.md (SWAP SWAP-TIE ADD-WEIGHT REORDER ROTATION; not none/FAILED/ISOLATED-SKIP/MIXED)
                         tie              residue class "x87 operand order" / "commutative operand order" / "RNG imul operand order":
                                          the symbol-numbering levers apply (perm.sh route fpcommute; X16 X17 X27 X28). A cheap
                                          proxy: tools/tiepredict.py compiles the unit, so it is not run here.
                         ps2              notes/ps2_names.md pair of band HIGH/MEDIUM for a function whose last verdict class is
                                          inline / slot / structure / shape (the PS2 callee order / frame size can answer those);
                                          a pointer to `python tools/ps2/dossier.py ADDR`, not a verdict.
  untried                "attempt" mentions are worker-note lines that carry a score, an arrow or a verdict word (plain address
                         lists do not count). A hint is UNTRIED when no attempt note is newer than the hint table (sched/reg),
                         no attempt note cites X16/X17/X27/X28/numbering (tie), or no attempt note mentions ps2/dossier (ps2).
Rank: functions with an untried sched/reg/tie hint first (more first), then those with an untried ps2 pointer, then smaller size. Prints the totals by hint kind.
"""
import argparse
import collections
import glob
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
ATTEMPT = re.compile(r"->|\b\d{2,3}\.\d+|tried|forms|no (source )?lever|improved|UNVERIFIED|MATCH|CLOSE", re.I)
TIE_WORDS = re.compile(r"\bX1[67]\b|\bX2[78]\b|numbering|tiepredict", re.I)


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


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--class", dest="cls", help="substring of a residue class or of the fnindex class (case-insensitive)")
    ap.add_argument("--max-size", type=int, default=0)
    ap.add_argument("--hint-only", action="store_true", help="only functions with at least one hint")
    ap.add_argument("--untried-only", action="store_true", help="only functions with at least one untried hint")
    ap.add_argument("--exclude-recent", type=float, default=0, metavar="HOURS",
                    help="drop functions mentioned in a worker note modified within HOURS")
    ap.add_argument("--top", type=int, default=0)
    ap.add_argument("--out", help="write the table here (markdown) instead of stdout")
    ap.add_argument("--residue", help="residue tsv (default: newest of the two known files)")
    a = ap.parse_args()

    root = shared_root()
    notes = os.path.join(root, "notes")
    fx = load_fnindex(os.path.join(notes, "fnindex.md"))
    res_files = [os.path.join(notes, "residue_tally.tsv"), os.path.join(notes, "scratch_keep", "pr1", "residue_now.tsv")]
    res_files = [f for f in res_files if os.path.exists(f)]
    resf = a.residue or (max(res_files, key=os.path.getmtime) if res_files else None)
    residue = load_residue(resf)
    sched = table_rows(os.path.join(notes, "schedhints.md"))
    reg = table_rows(os.path.join(notes, "reghints.md"))
    ps2 = load_ps2(os.path.join(notes, "ps2_names.md"))
    t_sched = os.path.getmtime(os.path.join(notes, "schedhints.md")) if sched else 0
    t_reg = os.path.getmtime(os.path.join(notes, "reghints.md")) if reg else 0

    now = time.time()
    ment = collections.defaultdict(list)           # addr -> [(file mtime, file has tie words, file has ps2 words)]
    att = collections.defaultdict(list)            # the same, only notes with a line that REPORTS work on the address
    for f in glob.glob(os.path.join(notes, "workers", "*.md")):
        txt = open(f, encoding="utf-8", errors="replace").read()
        mt = os.path.getmtime(f)
        tie = bool(TIE_WORDS.search(txt))
        p2 = bool(re.search(r"\bps2\b|dossier", txt, re.I))
        for ad in set(ADDR.findall(txt)):
            ment[ad].append((mt, tie, p2))
        seen = set()
        for line in txt.split("\n"):
            if ATTEMPT.search(line):
                for ad in set(ADDR.findall(line)):
                    if ad not in seen:
                        seen.add(ad)
                        att[ad].append((mt, tie, p2))

    rows = []
    for ad, r in fx.items():
        if r["score"] >= 100:
            continue
        if a.max_size and r["size"] > a.max_size:
            continue
        classes = residue.get(ad, [])
        if a.cls and not any(a.cls.lower() in c.lower() for c in classes + [r["cls"]]):
            continue
        m = ment.get(ad, [])
        at = att.get(ad, [])
        last = max((x[0] for x in m), default=0)
        if a.exclude_recent and last and (now - last) < a.exclude_recent * 3600:
            continue
        hints = []                                  # (kind, untried)
        if ad in sched and sched[ad][0] in SCHED_OK:
            hints.append(("sched:" + sched[ad][0], not any(x[0] > t_sched for x in at)))
        if ad in reg and reg[ad][0] in REG_OK:
            hints.append(("reg:" + reg[ad][0], not any(x[0] > t_reg for x in at)))
        if any(t in c for c in classes for t in TIE_CLASSES):
            hints.append(("tie", not any(x[1] for x in at)))
        if ps2.get(ad) in ("HIGH", "MEDIUM") and r["cls"] in PS2_CLASSES:
            hints.append(("ps2", not any(x[2] for x in at)))
        if a.hint_only and not hints:
            continue
        nu = sum(1 for h in hints if h[1])
        if a.untried_only and not nu:
            continue
        rows.append(dict(addr=ad, size=r["size"], score=r["score"], unit=r["unit"], cls=r["cls"], classes=classes,
                         n=len(m), age=((now - last) / 3600 if last else None), hints=hints, nu=nu, nc=sum(1 for h in hints if h[1] and h[0] != "ps2")))
    rows.sort(key=lambda x: (-x["nc"], -x["nu"], x["size"]))          # sched/reg/tie untried first; ps2 (loose) only breaks ties
    if a.top:
        rows = rows[:a.top]

    out = ["| addr | size | score | unit | class | agents | last note (h) | hints (* = untried) | residue classes |",
           "|---|---|---|---|---|---|---|---|---|"]
    for x in rows:
        out.append("| %s | %d | %.1f | %s | %s | %d | %s | %s | %s |" % (
            x["addr"], x["size"], x["score"], x["unit"], x["cls"], x["n"], "-" if x["age"] is None else "%.0f" % x["age"],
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
        "residue file: %s; fnindex generated %s" % (
            resf, time.strftime("%Y-%m-%d %H:%M", time.localtime(os.path.getmtime(os.path.join(notes, "fnindex.md")))))]
    text = "\n".join(out + foot) + "\n"
    if a.out:
        with open(a.out, "w", encoding="utf-8") as fh:
            fh.write(text)
        print("\n".join(foot[1:]))
    else:
        sys.stdout.write(text)


if __name__ == "__main__":
    main()
