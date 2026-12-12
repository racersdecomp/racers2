#!/usr/bin/env python
"""kp9scan.py - list non-exact functions whose ORIGINAL shows the KP9 sign (kp9s, 2026-12-02).

KP9 (matching_rules KP9): an inline helper calling through a GLOBAL pointer with a by-value argument; the original
stores the argument to a stack slot, THEN loads the global (often into the same register), then reloads the slot and
pushes it:   mov [esp+X],rA ; mov rA,[global] ; mov rB,[esp+X] ; push rB
Ours hoists the global load (no store/reload round trip, or the global load earlier).

  python tools/kp9scan.py [--json build/reccmp.json] [--any]

Reads reccmp's diff (orig side = 'both' + 'orig' rows of each hunk, in order). Reports a function when the orig
stream has the pattern and the recomp stream does not have the same (slot, global) pattern. --any also lists
functions where both sides have it (for reference).
Variant patterns accepted between the store and the reload: up to 3 instructions, one of which loads a global
(`[0x...]` or a named global `[g...]`/`[s...]`).
"""
import argparse, ast, json, re

STORE = re.compile(r"^(?:mov|fstp) dword ptr \[(esp|ebp) ([+-]) (0x[0-9a-f]+|\d+)\](?:, (?:e[a-d]x|e[sd]i|ebx|ebp))?$")
LOADG = re.compile(r"^mov (e[a-d]x|e[sd]i|ebp|ebx), dword ptr \[(\S+) \(DATA\)\]$|^mov (?:e[a-d]x|e[sd]i|ebp|ebx), dword ptr \[(0x[0-9a-f]+)\]$")
RELOAD = re.compile(r"^mov (e[a-d]x|e[sd]i|ebp|ebx), dword ptr \[(esp|ebp) ([+-]) (0x[0-9a-f]+|\d+)\]$")


def clean(t):
    return t.split("\t")[0].strip()


def streams(diff):
    o, r = [], []
    for hunk in diff:
        for grp in hunk[1]:
            if "both" in grp:
                for row in grp["both"]:
                    o.append(clean(row[1])); r.append(clean(row[1]))
            else:
                for row in grp.get("orig", []):
                    o.append(clean(row[1]))
                for row in grp.get("recomp", []):
                    r.append(clean(row[1]))
        o.append("--"); r.append("--")
    return o, r


def find(seq):
    hits = []
    for i, ins in enumerate(seq):
        m = STORE.match(ins)
        if not m:
            continue
        slot = (m.group(1), m.group(2), m.group(3))
        g = None
        for j in range(i + 1, min(i + 5, len(seq))):
            mg = LOADG.match(seq[j])
            if mg and not g:
                g = mg.group(2) or mg.group(3)
                continue
            mr = RELOAD.match(seq[j])
            if mr and (mr.group(2), mr.group(3), mr.group(4)) == slot and g:
                nxt = seq[j + 1] if j + 1 < len(seq) else ""
                if nxt.startswith("push " + mr.group(1)):
                    hits.append((g, "[%s%s%s]" % slot, i))
                break
    return hits


GLOAD = re.compile(r"^mov (e[a-d]x|e[sd]i|ebp|ebx), dword ptr \[(\S+) \(DATA\)\]$")


def hoist(diff):
    """Global loads that are orig-only and recomp-only in the same function, ours EARLIER (merged row index)."""
    pos_o, pos_r, idx = {}, {}, 0
    for hunk in diff:
        for grp in hunk[1]:
            if "both" in grp:
                idx += len(grp["both"])
                continue
            for side, pos in (("orig", pos_o), ("recomp", pos_r)):
                for k, row in enumerate(grp.get(side, [])):
                    m = GLOAD.match(clean(row[1]))
                    if m:
                        pos.setdefault(m.group(2), []).append(idx + k)
            idx += max(len(grp.get("orig", [])), len(grp.get("recomp", [])))
    out = []
    for g in pos_o:
        if g in pos_r:
            d = pos_o[g][0] - pos_r[g][0]
            if d >= 4:
                out.append("%s(+%d)" % (g, d))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", default="build/reccmp.json")
    ap.add_argument("--any", action="store_true")
    ap.add_argument("--hoist", action="store_true", help="list global loads ours hoists vs the original")
    a = ap.parse_args()
    d = json.load(open(a.json))["data"]
    if a.hoist:
        for f in d:
            m = float(f.get("matching", 1))
            if m >= 1 or not f.get("diff"):
                continue
            h = hoist(f["diff"])
            if h:
                print("%s %6.2f %-45s %s" % (f["address"], m * 100, f["name"][:45], " ".join(h)))
        return
    for f in d:
        m = float(f.get("matching", 1))
        if m >= 1 or not f.get("diff"):
            continue
        diff = f["diff"]
        if isinstance(diff, str):
            diff = ast.literal_eval(diff)
        o, r = streams(diff)
        ho, hr = find(o), find(r)
        keys_r = {(g, s) for g, s, _ in hr}
        miss = [(g, s) for g, s, _ in ho if (g, s) not in keys_r]
        if miss or (a.any and ho):
            print("%s %6.2f %-45s orig=%s ours=%d %s" % (f["address"], m * 100, f["name"][:45],
                  ",".join("%s@%s" % x for x in (miss or [(g, s) for g, s, _ in ho])), len(hr),
                  "" if miss else "(both)"))


if __name__ == "__main__":
    main()
