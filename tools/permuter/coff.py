"""COFF (.obj) reader for the permuter: sections, symbols, relocations, COMDAT selection.

Obj(path).function(mangled) -> (bytes, [(offset, type, Symbol)], section index) for the COMDAT
section (VC6 /O2 implies /Gy: every function has its own COMDAT .text section) that defines the
symbol. Relocation types used by VC6 i386 code: 6 = DIR32 (S+A), 0x14 = REL32 (S+A-(P+4)),
7 = DIR32NB (debug only).
"""
import struct

REL_DIR32 = 0x06
REL_REL32 = 0x14
REL_DIR32NB = 0x07


class Symbol:
    __slots__ = ("index", "name", "value", "secnum", "type", "sclass", "aux")

    def __init__(self, index, name, value, secnum, typ, sclass, aux):
        self.index, self.name, self.value, self.secnum = index, name, value, secnum
        self.type, self.sclass, self.aux = typ, sclass, aux

    def __repr__(self):
        return "Symbol(%r, sec=%d, val=%#x, cls=%d)" % (self.name, self.secnum, self.value, self.sclass)


class Section:
    __slots__ = ("index", "name", "size", "ptr", "relptr", "nrel", "chars", "comdat_sel", "comdat_sym", "relocs", "_key")

    def __init__(self, index, name, size, ptr, relptr, nrel, chars):
        self.index, self.name, self.size, self.ptr = index, name, size, ptr
        self.relptr, self.nrel, self.chars = relptr, nrel, chars
        self.comdat_sel = 0
        self.comdat_sym = None
        self.relocs = []

    @property
    def is_comdat(self):
        return bool(self.chars & 0x1000)


class Obj:
    def __init__(self, path=None, data=None):
        self.data = data if data is not None else open(path, "rb").read()
        d = self.data
        machine, nsect, _ts, symptr, nsym, optsize, _ch = struct.unpack_from("<HHIIIHH", d, 0)
        if machine != 0x14C:
            raise ValueError("not an i386 COFF object")
        strtab = symptr + nsym * 18
        self.sections = [None]
        sh = 20 + optsize
        for k in range(nsect):
            o = sh + k * 40
            raw = d[o:o + 8]
            if raw[:1] == b"/":
                off = int(raw[1:].rstrip(b"\0"))
                end = d.index(b"\0", strtab + off)
                name = d[strtab + off:end].decode("latin-1")
            else:
                name = raw.rstrip(b"\0").decode("latin-1")
            size, ptr, relptr, _ln, nrel, _nln, chars = struct.unpack_from("<IIIIHHI", d, o + 16)
            self.sections.append(Section(k + 1, name, size, ptr, relptr, nrel, chars))
        self.symbols = {}
        self.by_name = {}
        i = 0
        while i < nsym:
            o = symptr + i * 18
            raw = d[o:o + 8]
            value, secnum, typ, sclass, naux = struct.unpack_from("<IhHBB", d, o + 8)
            if raw[:4] == b"\0\0\0\0":
                off = struct.unpack_from("<I", raw, 4)[0]
                end = d.index(b"\0", strtab + off)
                name = d[strtab + off:end].decode("latin-1")
            else:
                name = raw.rstrip(b"\0").decode("latin-1")
            aux = d[o + 18:o + 18 + 18 * naux]
            s = Symbol(i, name, value, secnum, typ, sclass, aux)
            self.symbols[i] = s
            if sclass == 3 and value == 0 and naux and 0 < secnum < len(self.sections):
                sec = self.sections[secnum]
                if sec.is_comdat and sec.name == name:
                    sec.comdat_sel = aux[14]
            elif sclass in (2, 3) and 0 < secnum < len(self.sections):
                sec = self.sections[secnum]
                if sec.is_comdat and sec.comdat_sym is None and value == 0:
                    sec.comdat_sym = s
            if sclass in (2, 3) and name and not name.startswith("."):
                self.by_name.setdefault(name, s)
            i += 1 + naux
        for sec in self.sections[1:]:
            for r in range(sec.nrel):
                va, si, t = struct.unpack_from("<IIH", d, sec.relptr + r * 10)
                sec.relocs.append((va, t, self.symbols.get(si)))

    def section_bytes(self, sec):
        if sec.chars & 0x80:  # uninitialised
            return b"\0" * sec.size
        return self.data[sec.ptr:sec.ptr + sec.size]

    def function(self, mangled):
        """-> (bytes, relocs, section) of one function. In a COMDAT section (/O2 = /Gy) that is the whole section.
        In a shared .text section (the build's /Ox /Gf: no /Gy, perfB) the function runs from its symbol to the next
        function symbol of the section (its jump tables included); relocation offsets are relative to the function
        start, and `self.fn_offset(mangled)` gives its offset inside the section (needed for section-relative targets)."""
        s = self.by_name.get(mangled)
        if s is None or s.secnum <= 0:
            return None
        sec = self.sections[s.secnum]
        if not sec.name.startswith(".text"):
            return None
        body = self.section_bytes(sec)
        end = self._fn_end(s, sec)
        body = body[s.value:end]
        relocs = [(va - s.value, t, sym) for va, t, sym in sec.relocs if s.value <= va < end]
        return body, relocs, sec

    def _fn_end(self, s, sec):
        if sec.is_comdat:
            return sec.size
        if not hasattr(self, "_starts"):
            st = {}
            for x in self.symbols.values():
                if x.sclass in (2, 3) and x.secnum > 0 and x.name and not x.name.startswith(".") and \
                        (x.type & 0x20 or not x.name.startswith("$")):
                    st.setdefault(x.secnum, set()).add(x.value)
            self._starts = {k: sorted(v) for k, v in st.items()}
        for v in self._starts.get(sec.index, ()):
            if v > s.value:
                return v
        return sec.size

    def fn_offset(self, mangled):
        s = self.by_name.get(mangled)
        return s.value if s is not None else 0

    def proc_lengths(self):
        """{symbol name: code length} from the CodeView S_LPROC32/S_GPROC32 records of every .debug$S section (the
        same length the linker writes into the PDB, which is what reccmp uses as our function's size; excludes the
        jump tables and padding that follow the code). Empty when the object has no CV (/Z7) symbols."""
        if hasattr(self, "_proclen"):
            return self._proclen
        out = {}
        for sec in self.sections[1:]:
            if sec.name != ".debug$S" or sec.chars & 0x80:
                continue
            b = self.section_bytes(sec)
            if len(b) < 4 or struct.unpack_from("<I", b, 0)[0] not in (1, 2):
                continue
            secrel = {va: sym for va, t, sym in sec.relocs if t == 0x0B}
            off = 4
            while off + 4 <= len(b):
                ln, typ = struct.unpack_from("<HH", b, off)
                if ln < 2:
                    break
                if typ in (0x100a, 0x100b, 0x110e, 0x110f):   # S_L/GPROC32_ST (VC6), S_L/GPROC32
                    plen_at, off_at = off + 4 + 12, off + 4 + 28
                    if off_at + 4 <= len(b):
                        sym = secrel.get(off_at)
                        if sym is not None and sym.name:
                            out.setdefault(sym.name, struct.unpack_from("<I", b, plen_at)[0])
                off += 2 + ln
        self._proclen = out
        return out

    def text_symbols(self):
        """Names of function symbols defined in .text sections."""
        out = []
        for s in self.symbols.values():
            if s.sclass in (2, 3) and s.secnum > 0 and s.name and not s.name.startswith((".", "$")):
                sec = self.sections[s.secnum]
                if sec.name.startswith(".text") and (s.type & 0x20 or sec.is_comdat):
                    out.append(s.name)
        return out
