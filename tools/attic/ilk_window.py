"""ilk_window.py - ILK-1 packet lister for statement-move IL wins (notes/matching_rules.md section ILK).

An ilsolve "movestmt"/"movexblk"/"statement ... moved" win is a WINDOW POINTER, not a recipe: in 3 of 4
solved rows the byte win came from a structural change to the statements the move crosses, not from the
move itself. This script names every il_targets row of that kind and lists the ILK-1 lever candidates
found in the function body (the crossed window when the row gives line numbers, else the whole body).

Usage: python tools/ilk_window.py [--targets notes/il_targets.md] [--src src] [--addr 0x...] [--all]
  Lists every matching row (one packet per function, first row wins).
"""
import argparse, os, re, sys

KIND_RE = re.compile(r"movestmt|movexblk|moved (down|up) past|\bmove `|swapstmt", re.I)
ROW_RE = re.compile(r"^\|\s*(0x[0-9a-f]{6})\s*\|\s*([^|]*)\|([^|]*)\|([^|]*)\|")
LINE_RE = re.compile(r"line (\d+).*?(?:to after line|past .*? line) (\d+)", re.I)

CHECKS = [
    ("ptrlocal", re.compile(r"^\s*(?:const\s+)?\w[\w:<>]*\s*\*\s*(\w+)\s*=\s*[^;]*(?:->|\.|\()"),
     "pointer local: try reading the fields in place (0x45ee90) or a byte cursor (0x4b75c0)"),
    ("inline", re.compile(r"\bFUN_inline_\w+\s*\(|\binline\b"),
     "inline helper call: try unwrapping it / moving the boundary (0x43f560)"),
    ("compound", re.compile(r"\.m_\w+\s*[-+*/]=|\w+\s*\[\s*\d\s*\]\s*[-+*/]="),
     "compound component op: try a temp struct + split per component (0x44c4f0) or split after a member store (0x43f560)"),
    ("member_from_local", re.compile(r"^\s*(\w+)\s*=\s*new\b|^\s*\w+\s*=\s*\(\w+\s*\*\)\s*\w+\("),
     "allocation into a local: try storing directly to the member (0x4b75c0)"),
    ("refcand", re.compile(r"(m_\w+(?:\[[^\]]+\])?(?:\.\w+)*)\s*(?:[-+]=|\+\+|--)"),
     "repeated member lvalue: try an `T& r = member;` binding (0x43f560)"),
    ("rand", re.compile(r"\bg_\w*[Rr]and\w*\b|cRandom"),
     "global object used repeatedly: try a `cRandom* rand` style local (0x44c4f0)"),
]


def find_function(src_dir, unit, addr):
    tag = "0x" + addr[2:].lower()
    cands = []
    if unit and unit.strip() not in ("?", ""):
        cands.append(os.path.join(src_dir, unit.strip()))
    cands += [os.path.join(src_dir, f) for f in os.listdir(src_dir) if f.endswith(".cpp")]
    for path in cands:
        if not os.path.isfile(path):
            continue
        text = open(path, encoding="latin-1").read().replace("\r\n", "\n")
        m = re.search(r"// (?:FUNCTION|STUB): LEGORACERS2 " + tag + r"\b", text, re.I)
        if not m:
            continue
        start = text.count("\n", 0, m.start()) + 1
        lines = text.split("\n")
        depth, seen, out = 0, False, []
        for i in range(start - 1, len(lines)):
            out.append((i + 1, lines[i]))
            depth += lines[i].count("{") - lines[i].count("}")
            if "{" in lines[i]:
                seen = True
            if seen and depth <= 0:
                break
        return path, out
    return None, []


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--targets", default="notes/il_targets.md")
    ap.add_argument("--src", default="src")
    ap.add_argument("--addr")
    args = ap.parse_args()
    rows = {}
    for line in open(args.targets, encoding="utf-8", errors="replace"):
        m = ROW_RE.match(line)
        if not m or not KIND_RE.search(m.group(4)):
            continue
        addr = m.group(1).lower()
        if args.addr and addr != args.addr.lower():
            continue
        rows.setdefault(addr, (m.group(2), m.group(4).strip()))
    for addr, (unit, edit) in sorted(rows.items()):
        path, body = find_function(args.src, unit, addr)
        print("== %s %s" % (addr, path or "(source not found)"))
        print("   edit: %s" % edit[:150])
        if not body:
            continue
        lm = LINE_RE.search(edit)
        window = body
        if lm:
            lo, hi = sorted((int(lm.group(1)), int(lm.group(2))))
            win = [(n, t) for n, t in body if lo - 2 <= n <= hi + 2]
            if win:
                window = win
                print("   window: lines %d-%d (%d lines)" % (lo, hi, len(win)))
        hits = 0
        for name, rx, hint in CHECKS:
            found = [(n, t.strip()) for n, t in window if rx.search(t)]
            if found:
                hits += 1
                print("   [%s] %s" % (name, hint))
                for n, t in found[:4]:
                    print("      %d: %s" % (n, t[:100]))
        if not hits:
            print("   (no ILK-1 lever candidate in window: plain move, try it literally; else no source lever found (UNVERIFIED))")


if __name__ == "__main__":
    sys.exit(main())
