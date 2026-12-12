"""Disassemble a range of the toolchain's C2.DLL (READ-ONLY) by virtual address, or list xrefs.
Never writes the DLL; used only to read the back end's code and tables.
usage: python tools/c2log/c2dis.py 0xVA [count=40] [--dll PATH]
       python tools/c2log/c2dis.py --xref 0xVA        (instructions whose 4-byte imm/disp == VA)
"""
import os
import sys

import capstone
import pefile

HERE = os.path.dirname(os.path.abspath(__file__))


def default_dll():
    shared = os.environ.get("LR2_SHARED") or os.path.abspath(os.path.join(HERE, "..", ".."))
    return os.path.join(shared, "tools", "msvc600-sp5", "VC98", "Bin", "C2.DLL")


class Image:
    def __init__(self, path):
        self.pe = pefile.PE(path, fast_load=True)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.data = open(path, "rb").read()
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def off(self, va):
        return self.pe.get_offset_from_rva(va - self.base)

    def read(self, va, n):
        o = self.off(va)
        return self.data[o:o + n]

    def dis(self, va, count=40):
        return list(self.md.disasm(self.read(va, count * 16), va, count))

    def text(self):
        for s in self.pe.sections:
            if s.Name.rstrip(b"\0") == b".text":
                return s
        raise LookupError(".text")


def main(argv):
    dll = default_dll()
    if "--dll" in argv:
        i = argv.index("--dll")
        dll = argv[i + 1]
        del argv[i:i + 2]
    img = Image(dll)
    if argv and argv[0] == "--xref":
        tgt = int(argv[1], 16)
        s = img.text()
        start = img.base + s.VirtualAddress
        code = img.data[s.PointerToRawData:s.PointerToRawData + s.Misc_VirtualSize]
        needle = tgt.to_bytes(4, "little")
        pos = 0
        while True:
            pos = code.find(needle, pos)
            if pos < 0:
                break
            for back in range(1, 8):
                va = start + pos - back
                ins = next(img.md.disasm(code[pos - back:pos - back + 16], va, 1), None)
                if ins and ins.address + ins.size >= start + pos + 4:
                    print("%08x: %s %s" % (ins.address, ins.mnemonic, ins.op_str))
                    break
            pos += 1
        return
    va = int(argv[0], 16)
    n = int(argv[1]) if len(argv) > 1 else 40
    for ins in img.dis(va, n):
        print("%08x: %-24s %s %s" % (ins.address, ins.bytes.hex(), ins.mnemonic, ins.op_str))


if __name__ == "__main__":
    main(sys.argv[1:])
