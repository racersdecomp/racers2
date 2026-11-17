"""Minimal ELF32 little-endian reader (sections + symbol table) for the PS2 executable.

Only what tools/ps2 needs: section headers, section bytes by virtual address, and the
.symtab symbols (name, value, size, type, bind, section index). No third-party deps.
"""
import struct


class Section:
    __slots__ = ("name", "type", "flags", "addr", "offset", "size", "link", "entsize", "index")


class Symbol:
    __slots__ = ("name", "value", "size", "type", "bind", "shndx")

    def __repr__(self):
        return "Symbol(%s @%08x size %d type %d bind %d)" % (self.name, self.value, self.size, self.type, self.bind)


class Elf32:
    def __init__(self, path):
        with open(path, "rb") as f:
            self.data = f.read()
        d = self.data
        if d[:4] != b"\x7fELF" or d[4] != 1 or d[5] != 1:
            raise ValueError("not a little-endian ELF32 file: %s" % path)
        (self.e_type, self.e_machine, _ver, self.entry, _phoff, shoff, _flags, _ehsize, _phentsize,
         _phnum, shentsize, shnum, shstrndx) = struct.unpack_from("<HHIIIIIHHHHHH", d, 16)
        self.sections = []
        for i in range(shnum):
            s = Section()
            (nm, s.type, s.flags, s.addr, s.offset, s.size, s.link, _info, _align, s.entsize) = \
                struct.unpack_from("<IIIIIIIIII", d, shoff + i * shentsize)
            s.name = nm
            s.index = i
            self.sections.append(s)
        strtab = self.sections[shstrndx]
        for s in self.sections:
            s.name = self._cstr(strtab.offset + s.name)
        self.symbols = []
        for s in self.sections:
            if s.type == 2:  # SHT_SYMTAB
                names = self.sections[s.link]
                for off in range(s.offset, s.offset + s.size, 16):
                    nm, value, size, info, _other, shndx = struct.unpack_from("<IIIBBH", d, off)
                    sym = Symbol()
                    sym.name = self._cstr(names.offset + nm)
                    sym.value, sym.size, sym.type, sym.bind, sym.shndx = value, size, info & 15, info >> 4, shndx
                    self.symbols.append(sym)
        # loaded (SHF_ALLOC) PROGBITS sections, for address -> bytes
        self._loaded = sorted([s for s in self.sections if (s.flags & 2) and s.type == 1 and s.size],
                              key=lambda s: s.addr)

    def _cstr(self, off):
        end = self.data.index(b"\0", off)
        return self.data[off:end].decode("latin-1")

    def section_of(self, addr):
        for s in self._loaded:
            if s.addr <= addr < s.addr + s.size:
                return s
        return None

    def read(self, addr, n):
        s = self.section_of(addr)
        if s is None:
            return None
        o = s.offset + (addr - s.addr)
        n = min(n, s.addr + s.size - addr)
        return self.data[o:o + n]

    def u32(self, addr):
        b = self.read(addr, 4)
        return None if b is None or len(b) < 4 else struct.unpack("<I", b)[0]

    def cstring(self, addr, maxlen=512):
        b = self.read(addr, maxlen)
        if b is None:
            return None
        e = b.find(b"\0")
        return None if e < 0 else b[:e]
