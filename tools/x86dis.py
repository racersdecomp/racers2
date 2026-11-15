"""Quick disassembly helpers for LEGO Racers 2.exe (file offset == RVA for this binary).

usage:
  dis.py EXE xref 0x549b7c            # find code references to a VA
  dis.py EXE func 0x4a1230 [maxbytes] # disassemble from VA until a ret followed by padding/next prologue
  dis.py EXE str "Compressed data"    # find string VAs
"""
import sys, struct, re
import capstone

BASE = 0x400000
TEXT = (0x1000, 0x12e000)

def load(path):
    return open(path, 'rb').read()

def xrefs(d, va):
    pat = struct.pack('<I', va)
    out = []
    i = TEXT[0]
    while True:
        i = d.find(pat, i, TEXT[0] + TEXT[1])
        if i < 0: break
        out.append(BASE + i); i += 1
    return out

def find_func_start(d, va):
    """Walk back to a likely function start (preceded by ret/int3/nop padding)."""
    o = va - BASE
    for i in range(o, max(o - 0x4000, TEXT[0]), -1):
        if d[i-1] in (0x90, 0xcc) and d[i] not in (0x90, 0xcc):
            return BASE + i
        if d[i-1] == 0xc3 and (i % 16 == 0):
            return BASE + i
        if d[i-3] == 0xc2 and d[i-1] == 0 and (i % 16 == 0):
            return BASE + i
    return va

def disasm(d, va, maxbytes=0x600, stop_at_ret=True):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    o = va - BASE
    maxtarget = va
    for ins in md.disasm(d[o:o + maxbytes], va):
        s = f'{ins.address:08x}  {ins.mnemonic} {ins.op_str}'
        m = re.search(r'0x(5[0-9a-f]{5})\b', ins.op_str)
        if m:
            so = int(m.group(1), 16) - BASE
            if so < len(d):
                raw = d[so:so + 60].split(b'\0')[0]
                if len(raw) >= 4 and all(32 <= c < 127 for c in raw):
                    s += f'    ; "{raw.decode()}"'
        print(s)
        if ins.mnemonic.startswith('j') and ins.op_str.startswith('0x'):
            maxtarget = max(maxtarget, int(ins.op_str, 16))
        if stop_at_ret and ins.mnemonic in ('ret', 'retn') and ins.address >= maxtarget:
            break
    else:
        # Ran out of bytes without reaching the function's final ret: say so loudly, because a silently
        # truncated listing has already caused missed code in large functions.
        print(f'*** TRUNCATED after {maxbytes:#x} bytes - rerun with a larger maxbytes argument ***')

if __name__ == '__main__':
    d = load(sys.argv[1]); cmd = sys.argv[2]
    if cmd == 'xref':
        for a in sys.argv[3:]:
            for x in xrefs(d, int(a, 0)):
                print(f'{x:08x} in func ~{find_func_start(d, x):08x}')
    elif cmd == 'func':
        disasm(d, int(sys.argv[3], 0), int(sys.argv[4], 0) if len(sys.argv) > 4 else 0x4000)
    elif cmd == 'str':
        for m in re.finditer(re.escape(sys.argv[3].encode()), d):
            print(f'{BASE + m.start():08x}')
