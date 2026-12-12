"""Disassemble lr2hook.dll (our code as the harness runs it) at a VA, or a game function by name lookup.
  python tools/rt_dis.py 0x100a6100 [nbytes]      (DLL VA, default 0x80 bytes)
Absolute operands that the patch table rewrites (R lines) are shown with their redirected value.
"""
import sys
from pathlib import Path

import capstone
import pefile

ROOT = Path(__file__).resolve().parent.parent
BDIR = ROOT / "build-hook"


def main():
    va = int(sys.argv[1], 16)
    n = int(sys.argv[2], 16) if len(sys.argv) > 2 else 0x80
    pe = pefile.PE(str(BDIR / "lr2hook.dll"), fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    img = pe.get_memory_mapped_image()
    reloc = {}
    for line in (BDIR / "lr2hook.tbl").read_text().splitlines():
        if line.startswith("R "):
            _, site, new = line.split()
            reloc[int(site, 16) + base] = int(new, 16)
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    code = bytes(img[va - base: va - base + n])
    for ins in cs.disasm(code, va):
        notes = [f"{s:#x}->{reloc[s]:#x}" for s in range(ins.address, ins.address + ins.size) if s in reloc]
        print(f"{ins.address:08x}  {ins.mnemonic} {ins.op_str}" + (f"    ; R {' '.join(notes)}" if notes else ""))
        if ins.mnemonic == "ret" and n == 0x80:
            break


if __name__ == "__main__":
    main()
