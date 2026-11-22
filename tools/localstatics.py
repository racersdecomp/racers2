"""Static-symbol references of our functions, read from the object files (tools19, 2026-11-22).

Function-local statics (`static Vector WhorlPoints[6][16];` inside a function) and file statics have no reccmp
entity of their own (the PDB holds no symbol for most of them), so tools that pair our operands with the
original's one value at a time (difflib alignment of instruction shapes) mis-pair biased cursors: the two
compilers address the same array as `&a[0]` / `&a[0].m_y` / `&a[1]`, our arrays are contiguous where the
original's are not, and one of our addresses can be the end of one object and the start of the next.

Our object files DO name them: each is a COFF symbol of storage class STATIC (`?WhorlPoints@?4??Render@...`,
`_g_twoPi`) and every DIR32 relocation of our code names the symbol and carries the addend (the bias) in the
instruction. So for every operand dword of one of our functions this module gives (symbol, addend): the operand
means "symbol + addend", whatever its value happens to equal.

The original address of a function-local static comes from a reccmp-style annotation right above its declaration
(reccmp accepts GLOBAL inside a function body: it tries a PDB name match and reports NO_MATCH when the PDB has no
symbol, which is harmless):
    // GLOBAL: LEGORACERS2 0x56c350
    static cVortexVector WhorlPoints[6][16];
local_annotations() reads those; tools/equiv.py pair_operands uses both (see notes/tooling.md, tools19).

  python tools/localstatics.py [--build DIR] 0x439bd0 ...   # our function sites -> (symbol, addend), annotations
  python tools/localstatics.py --selftest
"""
import os
import re
import struct
import sys
from pathlib import Path

TARGET = "LEGORACERS2"
IMAGE_SCN_CNT_CODE = 0x20
IMAGE_SYM_CLASS_STATIC = 3
IMAGE_REL_I386_DIR32 = 6


class Coff:
    """the parts of a COFF object we need: sections, symbols, relocations."""

    def __init__(self, path):
        b = Path(path).read_bytes()
        self.b = b
        _mach, nsec, _ts, symptr, nsym, opt, _ch = struct.unpack_from("<HHIIIHH", b, 0)
        strtab = symptr + 18 * nsym
        self.secs = []          # (name, size, raw ptr, reloc ptr, nrel, characteristics)
        for i in range(nsec):
            o = 20 + opt + 40 * i
            name = b[o:o + 8].rstrip(b"\0").decode("latin-1")
            size, ptr, rptr, _lptr, nrel, _nl, ch = struct.unpack_from("<IIIIHHI", b, o + 16)
            if nrel == 0xFFFF and ch & 0x01000000:      # IMAGE_SCN_LNK_NRELOC_OVFL: count in the first reloc
                nrel = struct.unpack_from("<I", b, rptr)[0]
            self.secs.append((name, size, ptr, rptr, nrel, ch))
        self.syms = {}          # index -> (name, value, section (1-based), storage class, is section symbol)
        i = 0
        while i < nsym:
            o = symptr + 18 * i
            raw = b[o:o + 8]
            if raw[:4] == b"\0\0\0\0":
                so = strtab + struct.unpack_from("<I", raw, 4)[0]
                name = b[so:b.index(b"\0", so)].decode("latin-1")
            else:
                name = raw.rstrip(b"\0").decode("latin-1")
            value, sec, _typ, cls, naux = struct.unpack_from("<IhHBB", b, o + 8)
            is_sec = cls == IMAGE_SYM_CLASS_STATIC and naux > 0 and value == 0 and name.startswith(".")
            self.syms[i] = (name, value, sec, cls, is_sec)
            i += 1 + naux

    def relocs(self, sec):
        """[(offset in section, symbol index, type)] of 1-based section sec."""
        _n, _s, _p, rptr, nrel, ch = self.secs[sec - 1]
        start = 1 if ch & 0x01000000 else 0
        return [struct.unpack_from("<IIH", self.b, rptr + 10 * k) for k in range(start, nrel)]

    def dword(self, sec, off):
        _n, size, ptr, _r, _nr, _ch = self.secs[sec - 1]
        if not ptr or off + 4 > size:
            return 0
        return struct.unpack_from("<I", self.b, ptr + off)[0]

    def is_code(self, sec):
        return 0 < sec <= len(self.secs) and bool(self.secs[sec - 1][5] & IMAGE_SCN_CNT_CODE)


def var_name(sym):
    """`?WhorlPoints@?4??Render@cBonusVortex@@UAEXXZ@4PAY0BA@VcVortexVector@@A` -> WhorlPoints; `_g_twoPi` -> g_twoPi."""
    s = sym[1:] if sym.startswith("_") else sym
    if s.startswith("?"):
        return s[1:].split("@", 1)[0]
    return s


def is_local_static(sym):
    """a function-local static (mangled with a `@?<n>??<function>` scope)."""
    return bool(re.search(r"@\?\d+\?\?", sym))


class Statics:
    """static-symbol sites of our functions. bdir: build directory (LEGORacers2.map, CMakeFiles/**.obj)."""

    def __init__(self, bdir, map_syms):
        self.bdir = Path(bdir)
        self._objs = {}
        for p in sorted((self.bdir / "CMakeFiles").rglob("*.obj")):
            self._objs.setdefault(p.name.lower(), []).append(p)
        self._coff = {}
        self.fn_obj = {}        # our function address -> (map name, obj file name)
        for a, n, o, f in map_syms:
            if f:
                self.fn_obj.setdefault(a, (n, o))
        self._sites = {}

    def coff(self, objname):
        key = objname.lower()
        if key not in self._coff:
            paths = self._objs.get(key, [])
            self._coff[key] = Coff(paths[0]) if len(paths) == 1 else None   # ambiguous / library member: none
        return self._coff[key]

    def sites(self, addr, size):
        """our function at addr -> {exe address of an operand dword: (symbol, addend, our symbol address)} for
        every DIR32 relocation of the function's code to a STATIC data symbol (not a section symbol, not code).
        The our symbol address is read back from the linked operand (value - addend); empty when unknown."""
        if addr in self._sites:
            return self._sites[addr]
        out = {}
        nm = self.fn_obj.get(addr)
        c = self.coff(nm[1]) if nm else None
        if c is not None:
            fsym = next(((v, s) for (n, v, s, _cl, _is) in c.syms.values() if n == nm[0] and c.is_code(s)), None)
            if fsym is not None:
                fval, fsec = fsym
                for off, si, typ in c.relocs(fsec):
                    if typ != IMAGE_REL_I386_DIR32 or not fval <= off < fval + size:
                        continue
                    name, _v, sec, cls, is_sec = c.syms.get(si, ("", 0, 0, 0, True))
                    if cls != IMAGE_SYM_CLASS_STATIC or is_sec or sec <= 0 or c.is_code(sec):
                        continue
                    out[addr + off - fval] = (name, c.dword(fsec, off))
        self._sites[addr] = out
        return out


ANNOT = re.compile(r"^\s*//\s*GLOBAL:\s*" + TARGET + r"\s+(0x[0-9a-fA-F]+)")
FUNC_ANNOT = re.compile(r"//\s*(?:FUNCTION|STUB|TEMPLATE|SYNTHETIC|LIBRARY):\s*" + TARGET + r"\s+(0x[0-9a-fA-F]+)")
STATIC_DECL = re.compile(r"^\s+static\s+[^;=(]*?\b([A-Za-z_]\w*)\s*(?:\[[^;]*)?(?:=[^;]*)?;")


def local_annotations(root):
    """GLOBAL annotations of function-local statics in src/: [(orig address, var name, file, line, enclosing
    FUNCTION orig address or None)]. The annotated line is the next non-comment line; it must be an INDENTED
    `static ... name ...;` (a file-level GLOBAL is reccmp's business, not ours)."""
    out = []
    for f in sorted((Path(root) / "src").rglob("*.cpp")) + sorted((Path(root) / "src").rglob("*.h")):
        lines = f.read_text(encoding="utf-8", errors="replace").splitlines()
        fn = None
        for i, line in enumerate(lines):
            mf = FUNC_ANNOT.search(line)
            if mf:
                fn = int(mf.group(1), 16)
            m = ANNOT.match(line)
            if not m:
                continue
            j = i + 1
            while j < len(lines) and lines[j].strip().startswith("//"):
                j += 1
            if j < len(lines):
                d = STATIC_DECL.match(lines[j])
                if d:
                    out.append((int(m.group(1), 16), d.group(1), f.name, j + 1, fn))
    return out


def resolve_annotations(annots, sites_of_fn, fn_name_of):
    """annotations -> {symbol: orig address}. sites_of_fn(orig function address) -> the sites dict of our copy
    (or {}); fn_name_of(orig function address) -> our mangled name. A function-local static is matched by its var
    name and by the enclosing function's mangled name inside its own (the function scope of the mangled static)."""
    out, problems = {}, []
    for oaddr, var, fname, line, fn in annots:
        if fn is None:
            problems.append(f"{fname}:{line}: {var}: no enclosing FUNCTION annotation")
            continue
        fmang = fn_name_of(fn) or ""
        syms = {s for s, _ in sites_of_fn(fn).values()
                if is_local_static(s) and var_name(s) == var and fmang.lstrip("?") in s}
        if len(syms) != 1:
            problems.append(f"{fname}:{line}: {var}: {len(syms)} matching static symbols in our "
                            f"{fmang or hex(fn)}")
            continue
        out[syms.pop()] = oaddr
    return out, problems


def selftest():
    ok = True
    for s, want in (("?WhorlPoints@?4??Render@cBonusVortex@@UAEXXZ@4PAY0BA@VcVortexVector@@A", "WhorlPoints"),
                    ("_?WhorlPoints@?4??Render@cBonusVortex@@UAEXXZ@4PAY0BA@VcVortexVector@@A", "WhorlPoints"),
                    ("_g_twoPi", "g_twoPi")):
        if var_name(s) != want:
            print(f"FAIL var_name({s}) = {var_name(s)}")
            ok = False
    if not is_local_static("_?WhorlPoints@?4??Render@cBonusVortex@@UAEXXZ@4PAY0BA@VcVortexVector@@A") or \
            is_local_static("_g_twoPi"):
        print("FAIL is_local_static")
        ok = False
    for line, want in (("\tstatic cVortexVector WhorlPoints[6][16];", "WhorlPoints"),
                       ("\t\tstatic Vector s_v = Vector(1, 2, 3);", "s_v"), ("\tstatic int n;", "n"),
                       ("static int g_file;", None), ("\tstatic void F(int);", None)):
        m = STATIC_DECL.match(line)
        got = m.group(1) if m else None
        if got != want:
            print(f"FAIL STATIC_DECL {line!r}: {got} (want {want})")
            ok = False
    print("localstatics selftest:", "PASS" if ok else "FAIL")
    return ok


def main():
    import argparse
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import builddir
    ap = argparse.ArgumentParser()
    ap.add_argument("addrs", nargs="*")
    ap.add_argument("--build", default=builddir.default())
    ap.add_argument("--selftest", action="store_true")
    a = ap.parse_args()
    if a.selftest:
        return 0 if selftest() else 1
    import equiv
    m = equiv.Model(a.build)
    for x in a.addrs:
        oa = int(x, 16)
        ra = m.o2r.get(oa)
        if ra is None:
            print(f"{oa:#x}: not in our build")
            continue
        print(f"{oa:#x} (ours {ra:#x}):")
        for site, (sym, add) in sorted(m.statics.sites(ra, m.rsize[ra]).items()):
            base = m.static_orig.get(sym)
            print(f"  site {site:#x}: {sym} + {add:#x}" + (f"  -> orig {base + add:#x}" if base is not None else ""))
    for p in m.static_problems:
        print("annotation problem:", p)
    return 0


if __name__ == "__main__":
    sys.exit(main())
