"""Original link order of src/ units -> tools/link_order.txt (read by CMakeLists.txt).

The C++ dynamic initialisers run in link order (the CRT's __xc_a..__xc_z table is filled object by object), so a
standalone build needs the original's unit order: with CMake's alphabetical glob, cinematiccamera.cpp's global null
camera was constructed first and reached the memory manager through the object list before the application object
existed (crash in cMemManager::FindNextFit during static initialisation; notes/workers/sb1.md).

Key per unit: median original address of its FUNCTION/STUB/TEMPLATE/SYNTHETIC/LIBRARY annotations (the original's
.text is laid out in link order). Units without code annotations are placed by their GLOBAL annotations: the
original's .data / .bss are in link order too, so such a unit goes right after the code unit whose globals are
nearest below its own. Units with no annotation at all go last (alphabetically).

  python tools/linkorder.py [--check]     write tools/link_order.txt (--check: exit 1 if it would change)
"""
import re
import statistics
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src"
OUT = ROOT / "tools" / "link_order.txt"
ANN = re.compile(r"//\s*(FUNCTION|STUB|TEMPLATE|SYNTHETIC|LIBRARY|GLOBAL|VTABLE|STRING):\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)")
TEXT_END = 0x52f000  # original .text is 0x401000-0x52ea08
# A unit with no annotated code (only compiler-generated initialisers) can state where its code starts:
# `// link order: unit starts at 0x4f8e00` (physglobals.cpp); used as its code key.
HINT = re.compile(r"//\s*link order: unit starts at (0x[0-9a-fA-F]+)")


def scan():
    code, data = {}, {}
    for f in sorted(list(SRC.glob("*.cpp")) + list(SRC.glob("*.c"))):
        c, d = [], []
        text = f.read_text(errors="replace")
        c += [int(a, 16) for a in HINT.findall(text)]
        for kind, a in ANN.findall(text):
            a = int(a, 16)
            if kind in ("GLOBAL",):
                d.append(a)
            elif kind in ("FUNCTION", "STUB", "TEMPLATE", "SYNTHETIC", "LIBRARY") and a < TEXT_END:
                c.append(a)
        code[f.name], data[f.name] = c, d
    return code, data


def order():
    code, data = scan()
    keyed = sorted((statistics.median(c), n) for n, c in code.items() if c)
    out = [n for _, n in keyed]
    # data-only units: after the code unit with the nearest median global below
    gmed = {n: statistics.median(d) for n, d in data.items() if d}
    for n in sorted(n for n in code if not code[n] and n in gmed):
        g = gmed[n]
        best, at = None, len(out)
        for i, m in enumerate(out):
            if m in gmed and gmed[m] < g and (best is None or gmed[m] > best):
                best, at = gmed[m], i + 1
        out.insert(at, n)
    out += sorted(n for n in code if not code[n] and n not in gmed)
    # src/stubs_auto.cpp is regenerated (its STUB median drifts) and holds only trivial stubs plus header-static
    # initialisers: linked mid-image it donated those initialisers to tools/initpairs.py in place of the neighbouring
    # real unit's (bonusdino.cpp 0x495410/30/60 paired with stubs_auto's $E). Link it last.
    if "stubs_auto.cpp" in out:
        out.remove("stubs_auto.cpp")
        out.append("stubs_auto.cpp")
    return out


def main():
    text = "# Original link order of src/ (tools/linkorder.py; read by CMakeLists.txt). Regenerate after adding a unit.\n" + \
        "\n".join(order()) + "\n"
    if "--check" in sys.argv:
        return 0 if OUT.exists() and OUT.read_text() == text else 1
    OUT.write_text(text)
    print(f"linkorder: {OUT} ({text.count(chr(10)) - 1} units)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
