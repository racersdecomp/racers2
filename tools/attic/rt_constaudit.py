"""Audit the hook table's data redirects (worker rt4): for every `R <site rva> <orig address>` line whose target is
read-only data of the original exe (.rdata), compare the bytes our code would have read (at our DLL's address, the
operand before patching) with the bytes at the original address. A mismatch is a pairing bug of tools/hook_gen.py
(our constant redirected onto a different original constant: the 218-mph car, 0.5 -> 1/3) or a REAL wrong constant
in our source. Float / double symbols (__real@4@ / __real@8@ in the map) are compared with their own size.

  python tools/rt_constaudit.py [--build build-hook] [--all]   (--all: also writable-data targets)
"""
import argparse
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
ROOT = Path(__file__).resolve().parent.parent
EXE = Path(__import__("lr2paths").EXE)


class PE:
    def __init__(self, path):
        self.d = Path(path).read_bytes()
        d = self.d
        pe = struct.unpack_from("<I", d, 0x3c)[0]
        n = struct.unpack_from("<H", d, pe + 6)[0]
        opt = struct.unpack_from("<H", d, pe + 20)[0]
        self.base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
        self.secs = []
        for i in range(n):
            o = pe + 24 + opt + i * 40
            name = d[o:o + 8].rstrip(b"\0").decode(errors="replace")
            vsize, va, rsize, rptr = struct.unpack_from("<IIII", d, o + 8)
            ch = struct.unpack_from("<I", d, o + 36)[0]
            self.secs.append((name, self.base + va, max(vsize, rsize), rptr, rsize, ch))

    def sec(self, a):
        for s in self.secs:
            if s[1] <= a < s[1] + s[2]:
                return s
        return None

    def read(self, a, n):
        s = self.sec(a)
        if not s:
            return None
        off = a - s[1]
        if off + n > s[4]:
            return b"\0" * n  # bss part
        return self.d[s[3] + off: s[3] + off + n]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--build", default=str(ROOT / "build-hook"))
    ap.add_argument("--all", action="store_true")
    a = ap.parse_args()
    b = Path(a.build)
    dll, exe = PE(b / "lr2hook.dll"), PE(EXE)
    syms = {}
    for line in (b / "lr2hook.map").read_text(errors="replace").splitlines():
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s", line)
        if m:
            syms[int(m.group(2), 16)] = m.group(1)
    starts = sorted(syms)
    import bisect

    def sym_of(x):
        i = bisect.bisect_right(starts, x) - 1
        return (syms[starts[i]], x - starts[i]) if i >= 0 else ("?", 0)

    funcs = []
    for line in (b / "lr2hook.tbl").read_text().splitlines():
        p = line.split()
        if p and p[0] == "F":
            funcs.append((int(p[2], 16) + dll.base, int(p[4], 16), int(p[1], 16), " ".join(p[6:])))
    funcs.sort()
    fstarts = [f[0] for f in funcs]

    def func_of(site):
        i = bisect.bisect_right(fstarts, site) - 1
        if i >= 0 and site < funcs[i][0] + funcs[i][1]:
            return f"{funcs[i][3]} (orig {funcs[i][2]:#x})"
        return "?"

    bad, ok, seen = [], 0, set()
    for line in (b / "lr2hook.tbl").read_text().splitlines():
        p = line.split()
        if not p or p[0] != "R":
            continue
        site, tgt = int(p[1], 16), int(p[2], 16)
        s = exe.sec(tgt)
        if not s:
            continue
        ro = not (s[5] & 0x80000000)  # IMAGE_SCN_MEM_WRITE
        if not ro and not a.all:
            continue
        ours = struct.unpack_from("<I", dll.read(dll.base + site, 4))[0]
        name, off = sym_of(ours)
        n = 8 if name.startswith("__real@8@") and off == 0 else 4
        ob, gb = dll.read(ours, n), exe.read(tgt, n)
        if ob is None or gb is None:
            continue
        key = (ours, tgt)
        if name.startswith("??_7") or name.startswith("??_R"):
            continue  # vtables / RTTI: pointers into each image, never byte-identical
        if off % 4 == 0 and dll.base <= struct.unpack_from("<I", ob)[0] < dll.base + 0x2000000:
            continue  # a pointer into our image (table of pointers): compared by the relocation check instead
        if ob == gb:
            ok += 1
            continue
        if key in seen:
            continue
        seen.add(key)
        fv = lambda x: struct.unpack("<d" if n == 8 else "<f", x)[0]
        bad.append(f"{'RO' if ro else 'RW'} site {dll.base + site:#x} in {func_of(dll.base + site)}: ours {ours:#x} {name}+{off:#x} "
                   f"= {ob.hex()} ({fv(ob):.7g}) -> orig {tgt:#x} = {gb.hex()} ({fv(gb):.7g})")
    print(f"data redirects into {'all' if a.all else 'read-only'} original data: {ok} byte-identical, "
          f"{len(bad)} distinct mismatches")
    print("\n".join(bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
