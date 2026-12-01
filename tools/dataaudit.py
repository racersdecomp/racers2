#!/usr/bin/env python
"""Audit initial data: for every global our build pairs with an original address, compare the original exe's
initialised bytes with the bytes of OUR image. Finds tables that are silently zero in our build (autostub
zero-fills unresolved DATA symbols, hand-written placeholders did the same) while the original has real data.

usage (worktree root, after tools/cmp.sh):  python tools/dataaudit.py [--build build] [--out notes/data_audit.md]
Pairing sources: reccmp's DATA/VTABLE/STRING/FLOAT/POINTER/WIDECHAR matches (GLOBAL annotations, stubs_auto.cpp,
hand-written stubs) plus our .map symbols named g_unk0x<address> that reccmp did not pair.
Only addresses inside the original's initialised .rdata/.data (raw data, not the bss tail) are compared.
Pointer-sized fields that are relocated addresses are masked: a dword pair is equal when both point into the
respective images and our value translates (through the pairing) to the original's, or when both are code/data
addresses of the two images that we cannot pair (reported as "masked", not as a difference).
Verdicts: OURS-ALL-ZERO (original non-zero, ours all zero), DIFFERENT (first differing offset), EQUAL,
N/A (original's static bytes are all zero: a dynamic initialiser may fill it at startup),
UNKNOWN-SIZE (no size known: the first dword is compared).
Outputs: <out> (markdown, OURS-ALL-ZERO first) and <out minus .md>.json.
"""
import argparse
import bisect
import json
import os
import builddir
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import equiv  # noqa: E402

ORDER = {"OURS-ALL-ZERO": 0, "DIFFERENT": 1, "UNKNOWN-SIZE": 2, "EQUAL": 3, "N/A": 4}


def initialised(img, a, n):
    """number of bytes of [a, a+n) that are in the image's initialised data (raw file contents)."""
    k = 0
    for va, b in img.chunks:
        if va <= a < va + len(b):
            k = min(n, va + len(b) - a)
    return k


def starts_of(m):
    """addresses of the original's data region that its code, tables or pointers reference (one dword scan)."""
    out = set()
    lo, hi = m.orig.data_lo, m.orig.data_hi
    for va, b in m.orig.chunks:
        for i in range(0, len(b) - 3):
            v = struct.unpack_from("<I", b, i)[0]
            if lo <= v < hi:
                out.add(v)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--build", default=builddir.default())
    ap.add_argument("--out", default=None)
    a = ap.parse_args()
    bdir = Path(a.build).resolve()
    m = equiv.Model(bdir)
    out_md = Path(a.out) if a.out else m.shared / "notes" / "data_audit.md"
    # (our addr, size, orig addr, name, source)
    items = {}
    for lo, hi, o, name in m.ranges:
        if ".dll::" in name.lower():
            continue                       # import address table slots
        items[o] = (lo, hi - lo, o, name, "reccmp")
    ds = m.ours.secs[".data"]
    rd = m.ours.secs[".rdata"]
    syms = sorted((ad, n) for ad, n in m.map_data if rd[0] <= ad < ds[1])
    starts = [s[0] for s in syms]
    for ad, n in syms:
        g = re.match(r"^_?(?:\?)?g_unk0x([0-9a-f]+)", n)
        if not g:
            continue
        o = int(g.group(1), 16)
        if o in items or not m.orig.data_lo <= o < m.orig.data_hi:
            continue
        i = bisect.bisect_right(starts, ad)
        size = (starts[i] - ad) if i < len(starts) else 0
        # x87b: a SCALAR global (mangled `@@3<type>A|B`: char/short/int/long/float/double) has its type's size; the
        # gap to the next public overstates it when static constants of later objects (no map entry) follow it
        # (g_unk0x52f2f0 = const float in unk403430.obj, then other units' static pi/mph/km/h: read as a 44-byte table).
        sc = re.search(r"@@3([CDEFGHIJKMN])[AB]$", n)
        if sc:
            size = {"C": 1, "D": 1, "E": 1, "F": 2, "G": 2, "H": 4, "I": 4, "J": 4, "K": 4, "M": 4, "N": 8}[sc.group(1)]
        items[o] = (ad, size, o, n, "map g_unk")
    rows = []
    for o, (ad, size, _, name, src) in sorted(items.items()):
        if not m.orig.data_lo <= o < m.orig.data_hi:
            continue
        unknown = size <= 0
        n = 4 if unknown else size
        ninit = initialised(m.orig, o, n)
        if ninit == 0:
            continue                       # original's bss: no static bytes to compare
        n = ninit
        ob = m.orig.read(o, n)
        ours_init = initialised(m.ours, ad, n)
        ub = m.ours.read(ad, n)
        row = dict(symbol=name, orig=f"{o:#x}", ours=f"{ad:#x}", size=size, source=src)
        if not any(ob):
            row["verdict"] = "N/A"
            row["note"] = "original's static bytes are all zero (dynamic initialiser / bss-like)"
        elif unknown:
            row["verdict"] = "UNKNOWN-SIZE"
        elif not any(ub):
            row["verdict"] = "OURS-ALL-ZERO"
            row["note"] = "ours has no initialised bytes (bss)" if ours_init == 0 else "ours is zero-filled"
        else:
            diff = None
            masked = 0
            for k in range(0, n, 4):
                x, y = ob[k:k + 4], ub[k:k + 4]
                if x == y:
                    continue
                if len(x) == 4 and len(y) == 4:
                    xv, yv = struct.unpack("<I", x)[0], struct.unpack("<I", y)[0]
                    t = m.tr(yv)
                    if t is not None and t == xv:
                        continue
                    if (m.orig.base <= xv < m.orig.base + m.orig.size) and (m.ours.base <= yv < m.ours.base + m.ours.size):
                        masked += 1        # relocated address of both images that we cannot pair
                        continue
                # first differing byte
                diff = k + next(j for j in range(len(x)) if x[j] != y[j])
                break
            row["verdict"] = "DIFFERENT" if diff is not None else "EQUAL"
            if diff is not None:
                row["first_diff_offset"] = diff
            if masked:
                row["masked_pointer_dwords"] = masked
        rows.append(row)
    # Short-table check (found by rt7/arr1: k_unk0x5320d0 3 rows not 8, g_unk0x543734 54 entries not 61, the car
    # file table 8 not 46): our object ends where the original's object does not. The end offset is an object
    # boundary in the original when something references it (code / pointer immediate / paired global); if it is
    # not, and the original's bytes there are initialised, non-zero and not text, our object is probably too short.
    ref = set(starts_of(m))
    possibly_short = []
    for o, (ad, size, _, name, src) in sorted(items.items()):
        if size < 8 or size % 4 or not m.orig.data_lo <= o < m.orig.data_hi or name.startswith('"') or 'vftable' in name:
            continue                       # scalars, strings, vtables: not tables
        e = o + size
        if e in ref or e in items or initialised(m.orig, e, 8) < 8 or any(x in ref for x in (e + 4,)):
            continue
        tb = m.orig.read(e, 8)
        if not any(tb) or all(32 <= c < 127 or c == 0 for c in tb[:6]) and tb[0]:
            continue                       # zero fill or a string literal that our compiler placed elsewhere
        possibly_short.append((o, name, size, tb[:8].hex()))
    rows.sort(key=lambda r: (ORDER[r["verdict"]], int(r["orig"], 16)))
    cnt = {}
    for r in rows:
        cnt[r["verdict"]] = cnt.get(r["verdict"], 0) + 1
    out_md.parent.mkdir(parents=True, exist_ok=True)
    out_md.with_suffix(".json").write_text(json.dumps({"counts": cnt, "rows": rows, "possibly_short": [dict(orig="%#x" % o, symbol=n, size=sz, tail=tb) for o, n, sz, tb in possibly_short]}, indent=1))
    with open(out_md, "w", encoding="utf-8") as f:
        f.write("# Data audit: original initial bytes vs ours (tools/dataaudit.py)\n\n")
        f.write("Counts: " + ", ".join(f"{k} {v}" for k, v in sorted(cnt.items(), key=lambda kv: ORDER[kv[0]])) + "\n\n")
        f.write("N/A = the original's static bytes are all zero (a dynamic initialiser may fill it). Pointer fields that "
                "are relocated addresses are masked.\n\n| verdict | symbol | orig | ours | size | detail |\n|---|---|---|---|---|---|\n")
        for r in rows:
            if r["verdict"] in ("EQUAL", "N/A"):
                continue
            det = r.get("note") or ("first diff at +%#x" % r["first_diff_offset"] if "first_diff_offset" in r else "")
            f.write(f"| {r['verdict']} | {r['symbol']} | {r['orig']} | {r['ours']} | {r['size']} | {det} |\n")
    if possibly_short:
        with open(out_md, "a", encoding="utf-8") as f:
            f.write("\n## POSSIBLY-SHORT (our object ends at an offset nothing in the original references; the original "
                    "has non-text initialised data there: a table declared too short? verify against loop bounds)\n\n"
                    "| orig | symbol | our size | original bytes at our end |\n|---|---|---|---|\n")
            for o, name, size, tb in possibly_short:
                f.write(f"| {o:#x} | {name} | {size:#x} | {tb} |\n")
        print("POSSIBLY-SHORT:", len(possibly_short), "(listed at the end of the report)")
    print("data audit:", ", ".join(f"{k} {v}" for k, v in sorted(cnt.items(), key=lambda kv: ORDER[kv[0]])), "->", out_md)


if __name__ == "__main__":
    main()
