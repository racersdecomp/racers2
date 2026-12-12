"""Write the reviewed-name tables from build/ps1/matches.json.

usage: python tools/ps2/ps2report.py [--md <notes>/ps2_names.md] [--tsv build/ps1/ps2_names.tsv]

Tables: summary, (a) classes ours -> PS2, (b) units our .cpp -> original file, (c) inline helpers
(PS2 multidef = inline functions emitted out of line) with PC address / our source status,
(d) every matched PC function. Only names, signatures, file names, counts and addresses.
"""
import argparse, collections, json, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mwdemangle

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import lr2paths
SHARED = os.environ.get("LR2_SHARED") or lr2paths.SHARED


def cls_of(name):
    head = name.split("(")[0]
    if "::" not in head:
        return None
    return head.rsplit("::", 1)[0]


def our_cls(name):
    if "::" not in name or name.startswith(("$", "`")):
        return None
    return name.split("::")[0]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--md", default=os.path.join(SHARED, "notes", "ps2_names.md"))
    ap.add_argument("--tsv", default="build/ps1/ps2_names.tsv")
    ap.add_argument("--validation", default="build/ps1/validation.md",
                    help="markdown fragment inserted after the summary (hand-check results), if present")
    ap.add_argument("--proposal", default="build/ps1/proposal.md")
    a = ap.parse_args()
    pd = json.load(open("build/ps1/ps2db.json"))
    P = {f["addr"]: f for f in pd["funcs"]}
    X = {f["addr"]: f for f in json.load(open("build/ps1/pcdb.json"))["funcs"]}
    xvt = json.load(open("build/ps1/pcdb.json"))["vtables"]
    m = json.load(open("build/ps1/matches.json"))
    pairs = m["pairs"]
    byband = collections.Counter(r["band"] for r in pairs)
    bystage = collections.Counter((r["stage"], r["band"]) for r in pairs)

    # ---- classes
    votes = collections.defaultdict(collections.Counter)
    bandv = collections.defaultdict(collections.Counter)
    for r in pairs:
        oc = our_cls(X[r["pc"]]["name"])
        pc_ = cls_of(P[r["ps2"]]["name"])
        if oc and pc_ and P[r["ps2"]].get("bind") != "multidef":
            votes[oc][pc_] += 1
            bandv[oc][(pc_, r["band"])] += 1
    vtcls = collections.defaultdict(set)
    for c, xa in m["vtpair"].items():
        oc = xvt.get(xa, {}).get("cls")
        if oc:
            vtcls[oc].add(c)
    classes = []
    for oc in sorted(set(votes) | set(vtcls)):
        c = votes.get(oc, collections.Counter())
        tot = sum(c.values())
        best, n = (c.most_common(1)[0] if c else (None, 0))
        vt = sorted(vtcls.get(oc, ()))
        if best is None and vt:
            best = vt[0]
        nh = bandv[oc].get((best, "HIGH"), 0)
        vts = max([m["vtinfo"].get(v, [0])[0] for v in vt] or [0])
        if (n >= 3 and n >= 0.6 * tot and nh >= 1) or (best in vt and n >= 1 and n >= 0.5 * tot) \
                or (best in vt and tot == 0 and vts >= 6):
            conf = "HIGH"
        elif n >= 2 and n >= 0.5 * tot or best in vt:
            conf = "MEDIUM"
        else:
            conf = "LOW"
        others = ", ".join("%s %d" % kv for kv in c.most_common()[1:4])
        classes.append((oc, best, n, tot, ",".join(vt) if vt else "", conf, others))

    # ---- units: our .cpp -> PS2 file
    uv = collections.defaultdict(collections.Counter)
    for r in pairs:
        u = X[r["pc"]].get("unit")
        if u and not u.startswith("stubs") and P[r["ps2"]].get("bind") != "multidef":
            uv[u][P[r["ps2"]]["file"]] += 1
    nfunc = collections.Counter(f.get("unit") for f in X.values() if f.get("unit"))
    units = []
    for u in sorted(uv):
        c = uv[u]
        best, n = c.most_common(1)[0]
        tot = sum(c.values())
        conf = "HIGH" if n >= 3 and n >= 0.8 * tot else ("MEDIUM" if n >= 2 and n >= 0.6 * tot else "LOW")
        units.append((u, best, n, tot, nfunc[u], conf, ", ".join("%s %d" % kv for kv in c.most_common()[1:3])))
    ps2files = sorted({f["file"] for f in P.values() if f["file"].endswith(".cpp")})
    mapped_files = {u[1] for u in units}

    # ---- multidef inline helpers
    mpc = {r["ps2"]: r for r in pairs}
    inl = []
    for a2, f in sorted(P.items(), key=lambda t: t[1]["name"]):
        if f.get("bind") != "multidef" or not f["file"].endswith(".cpp"):
            continue
        r = mpc.get(a2)
        pcaddr = ours = ""
        if r:
            pcaddr = "0x%x" % r["pc"]
            x = X[r["pc"]]
            ours = ("yes: %s (%s)" % (x["name"], x["unit"])) if x.get("unit") else "no (%s)" % x["name"]
        inl.append((f["name"], f["file"], f["size"], pcaddr, r["band"] if r else "", ours or "-"))

    # ---- TSV
    os.makedirs(os.path.dirname(a.tsv), exist_ok=True)
    with open(a.tsv, "w", encoding="utf-8") as fo:
        fo.write("pc_addr\tour_name\tour_unit\tps2_name\tps2_mangled\tps2_file\tps2_bind\tband\tstage\tevidence\tsim\n")
        for r in sorted(pairs, key=lambda r: r["pc"]):
            f, x = P[r["ps2"]], X[r["pc"]]
            fo.write("0x%x\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n" % (
                r["pc"], x["name"], x.get("unit") or "", f["name"], f.get("mangled", ""), f["file"],
                f.get("bind", ""), r["band"], r["stage"], r["ev"], r["sim"]))
    with open(os.path.splitext(a.tsv)[0] + "_classes.tsv", "w", encoding="utf-8") as fo:
        fo.write("our_class\tps2_class\tvotes\tmethods_matched\tvtable_pairs\tconfidence\tother_votes\n")
        for t in classes:
            fo.write("\t".join(str(x) for x in t) + "\n")
    with open(os.path.splitext(a.tsv)[0] + "_units.tsv", "w", encoding="utf-8") as fo:
        fo.write("our_unit\tps2_file\tvotes\tmatched\tour_functions\tconfidence\tother\n")
        for t in units:
            fo.write("\t".join(str(x) for x in t) + "\n")

    # ---- markdown
    gamefuncs = [f for f in P.values() if f["file"].endswith(".cpp") and not f["name"].startswith("@")]
    pcgame = [x for x in X.values() if not x["library"] and not x["name"].startswith("$")]
    L = []
    L.append("# PS2 symbol names mapped onto the PC original (ps1, generated by tools/ps2/ps2report.py)\n")
    L.append("Source: the user's PS2 disc (Metrowerks link map + unstripped ELF), extracted locally and never committed. "
             "This file holds only derived facts: names, signatures, original file names, counts and addresses. "
             "Regenerate: `python tools/ps2/ps2db.py && python tools/ps2/pcdb.py && python tools/ps2/ps2match.py && "
             "python tools/ps2/ps2report.py` (worktree; outputs in build/ps1/). Method and log: notes/workers/ps1.md.\n")
    L.append("## Summary\n")
    L.append("- PS2 game functions (.cpp, incl. inline multidefs, excl. thunks): %d; PC non-library functions "
             "(excl. CRT initialisers): %d." % (len(gamefuncs), len(pcgame)))
    L.append("- Matched pairs: %d (HIGH %d, MEDIUM %d, LOW %d). By stage: %s." % (
        len(pairs), byband["HIGH"], byband["MEDIUM"], byband["LOW"],
        ", ".join("%s/%s %d" % (k[0], k[1], v) for k, v in sorted(bystage.items()))))
    L.append("- Classes: %d of our class names mapped (%s). Units: %d of our .cpp files mapped to %d of %d original "
             ".cpp files." % (len(classes), ", ".join("%s %d" % (b, sum(1 for c in classes if c[5] == b))
                                                     for b in ("HIGH", "MEDIUM", "LOW")),
                              len(units), len(mapped_files), len(ps2files)))
    L.append("- Stage codes: S unique-string anchor, V vtable slot, G call-graph propagation, O order alignment "
             "inside one file<->unit. Evidence codes: S<n> shared strings, C<n> matched call neighbours, K<w> rare "
             "shared float constants (weight), T<n> vtable references to a paired vtable, V<n> same slot of n paired "
             "vtables, O in order within its file/unit, A! `ret N` contradicts the parameter count, X! out of order.\n")
    if os.path.exists(a.validation):
        L.append(open(a.validation, encoding="utf-8").read())
    if os.path.exists(a.proposal):
        L.append(open(a.proposal, encoding="utf-8").read())
    L.append("## (a) Classes: our name -> PS2 class\n")
    L.append("votes = matched methods of our class whose PS2 function belongs to that class / all matched methods "
             "of our class; vtable = PS2 vtables paired with our class's annotated vtable.\n")
    L.append("| our class | PS2 class | votes | vtable | conf | other PS2 classes |")
    L.append("|---|---|---|---|---|---|")
    for oc, best, n, tot, vt, conf, others in classes:
        L.append("| %s | %s | %d/%d | %s | %s | %s |" % (oc, best, n, tot, vt, conf, others))
    L.append("\n## (b) Units: our .cpp -> original file\n")
    L.append("| our unit | original file | votes | our annotated functions | conf | other |")
    L.append("|---|---|---|---|---|---|")
    for u, best, n, tot, nf, conf, oth in units:
        L.append("| %s | %s | %d/%d | %d | %s | %s |" % (u, best, n, tot, nf, conf, oth))
    L.append("\nOriginal .cpp files with no matched function: %s\n" % ", ".join(f for f in ps2files if f not in mapped_files))
    L.append("## (c) Inline helpers (PS2 multidef, emitted out of line)\n")
    L.append("ours = whether the matched PC function is annotated in our src (and with which name). `-` = no PC "
             "out-of-line copy matched (inlined everywhere on PC, or not found).\n")
    L.append("| PS2 signature | first emitted in | PS2 size | PC addr | band | ours |")
    L.append("|---|---|---|---|---|---|")
    for t in inl:
        L.append("| %s | %s | %d | %s | %s | %s |" % t)
    L.append("\n## (d) Functions (by PC address)\n")
    L.append("| PC addr | our name | PS2 name | PS2 file | band | evidence |")
    L.append("|---|---|---|---|---|---|")
    for r in sorted(pairs, key=lambda r: r["pc"]):
        f, x = P[r["ps2"]], X[r["pc"]]
        L.append("| 0x%x | %s | %s | %s | %s | %s %s |" % (r["pc"], x["name"], f["name"].replace("|", "\\|"),
                                                         f["file"], r["band"], r["stage"], r["ev"]))
    with open(a.md, "w", encoding="utf-8") as fo:
        fo.write("\n".join(L) + "\n")
    print("pairs %d %s; classes %d; units %d -> files %d/%d; multidef %d (matched %d)" % (
        len(pairs), dict(byband), len(classes), len(units), len(mapped_files), len(ps2files), len(inl),
        sum(1 for t in inl if t[3])))


if __name__ == "__main__":
    main()
