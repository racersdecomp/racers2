"""Reference database of the ORIGINAL PC exe, in the same shape as ps2db.py's.

usage: python tools/ps2/pcdb.py [--out build/ps1/pcdb.json]

Per function (ghidra_out2/functions.csv): callees (direct call rel32), string literals, float
constants (memory operands into .rdata read as float/double, float-looking imm32 stores),
vtables referenced (immediates equal to a vtables.csv address), our current name (reccmp.json),
our source file (// FUNCTION / STUB annotations in src/), library flag.
"""
import argparse, csv, json, os, re, struct, sys
import capstone
from capstone import x86

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import lr2paths
SHARED = os.environ.get("LR2_SHARED") or lr2paths.SHARED
EXE = os.path.join(SHARED, "iso", "install", "LEGO Racers 2.exe")
BASE = 0x400000


def pe_sections(d):
    pe = struct.unpack_from("<I", d, 0x3c)[0]
    n = struct.unpack_from("<H", d, pe + 6)[0]
    opt = struct.unpack_from("<H", d, pe + 20)[0]
    out = []
    for i in range(n):
        off = pe + 24 + opt + 40 * i
        name = d[off:off + 8].rstrip(b"\0").decode()
        vsz, va, rsz, rptr = struct.unpack_from("<IIII", d, off + 8)
        out.append((name, BASE + va, vsz, rptr))
    return out


def floatish(v):
    if v in (0, 0x80000000):
        return False
    ex = (v >> 23) & 0xFF
    return 0x6E <= ex <= 0x93 and (v & 0x3FF) == 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="build/ps1/pcdb.json")
    ap.add_argument("--src", default="src")
    a = ap.parse_args()
    d = open(EXE, "rb").read()
    secs = pe_sections(d)

    def sec_of(va):
        for nm, s, sz, rp in secs:
            if s <= va < s + sz:
                return nm, rp + (va - s)
        return None, None

    def cstr(va):
        nm, o = sec_of(va)
        if nm not in (".rdata", ".data") or o is None or o >= len(d):
            return None
        e = d.find(b"\0", o, o + 600)
        if e <= o + 1:
            return None
        b = d[o:e]
        if all(32 <= c < 127 or c in (9, 10, 13) for c in b):
            return b.decode()
        return None

    funcs = {}
    with open(os.path.join(SHARED, "ghidra_out2", "functions.csv")) as f:
        for r in csv.DictReader(f):
            if r["thunk"] == "true":
                continue
            a2 = int(r["address"], 16)
            funcs[a2] = dict(addr=a2, size=int(r["size"]), gname=r["name"])
    vtabs = {}
    with open(os.path.join(SHARED, "ghidra_out2", "vtables.csv")) as f:
        for r in csv.DictReader(f):
            vtabs[int(r["address"], 16)] = [int(x, 16) for x in r["functions"].split(";")]
    # incremental-link jmp thunks: e9 rel32 at a 5-byte function
    def resolve(t):
        nm, o = sec_of(t)
        if nm == ".text" and d[o] == 0xE9:
            return t + 5 + struct.unpack_from("<i", d, o + 1)[0]
        return t

    names, lib = {}, set()
    rj = os.path.join("build", "reccmp.json")  # this tree's names; the shared copy lags renames
    if not os.path.exists(rj):
        rj = os.path.join(SHARED, "notes", "reccmp.json")
    for e in json.load(open(rj))["data"]:
        if e.get("type") == 1:
            ad = int(e["address"], 16)
            names[ad] = e["name"]
            if e.get("library"):
                lib.add(ad)
    for fn in ("library_functions.csv", "library_functions_strmbase.csv", "library_functions_xiph.csv"):
        p = os.path.join(SHARED, "notes", fn)
        if os.path.exists(p):
            with open(p) as f:
                for r in csv.DictReader(f):
                    lib.add(int(r["address"], 16))
    units = {}
    ann =re.compile(r"^//\s*(FUNCTION|STUB|SYNTHETIC|LIBRARY|VTABLE): LEGORACERS2 (0x[0-9a-fA-F]+)")
    vt_units = {}
    for fn in lr2paths.src_names(srcdir=a.src):
        if not fn.endswith((".cpp", ".h")):
            continue
        with open(lr2paths.srcfile(fn, a.src), encoding="latin-1") as f:
            lines = f.readlines()
        for i, ln in enumerate(lines):
            m = ann.match(ln)
            if m:
                ad = int(m.group(2), 16)
                if m.group(1) == "VTABLE":
                    nxt = "".join(lines[i + 1:i + 3])
                    mm = re.search(r"(?:class|struct)\s+(\w+)", nxt)
                    vt_units[ad] = dict(file=fn, cls=mm.group(1) if mm else None)
                else:
                    units.setdefault(ad, fn)

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    for ad, f in funcs.items():
        nm, o = sec_of(ad)
        code = d[o:o + f["size"]]
        f.update(callees=[], strings=[], consts=[], vtables=[], data=[], name=names.get(ad, f["gname"]),
                 unit=units.get(ad), library=ad in lib)
        for ins in md.disasm(code, ad):
            if ins.id == x86.X86_INS_RET:
                f["retn"] = ins.operands[0].imm if ins.operands else 0
                continue
            if ins.id == x86.X86_INS_CALL and ins.operands and ins.operands[0].type == x86.X86_OP_IMM:
                f["callees"].append(resolve(ins.operands[0].imm))
                continue
            for op in ins.operands:
                if op.type == x86.X86_OP_IMM:
                    v = op.imm & 0xFFFFFFFF
                    if v in vtabs:
                        f["vtables"].append(v)
                    elif 0x52e000 <= v < 0x600000:
                        s = cstr(v)
                        if s is not None:
                            f["strings"].append(s)
                        else:
                            rv = resolve(v)
                            if rv in funcs or v in funcs:
                                f.setdefault("fptrs", []).append(rv)
                            else:
                                f["data"].append(v)
                    elif 0x401000 <= v < 0x52e000:
                        rv = resolve(v)
                        if rv in funcs:
                            f.setdefault("fptrs", []).append(rv)
                    elif floatish(v) and ins.mnemonic == "mov":
                        f["consts"].append([struct.unpack("<f", struct.pack("<I", v))[0], v])
                elif op.type == x86.X86_OP_MEM and op.mem.base == 0 and op.mem.index == 0:
                    v = op.mem.disp & 0xFFFFFFFF
                    snm, so = sec_of(v)
                    if snm == ".rdata" and ins.mnemonic.startswith("f"):
                        if op.size == 8:
                            f["consts"].append([struct.unpack_from("<d", d, so)[0]])
                        elif op.size == 4:
                            u = struct.unpack_from("<I", d, so)[0]
                            f["consts"].append([struct.unpack("<f", struct.pack("<I", u))[0], u])
                    elif snm in (".data", ".rdata") or v >= 0x550000:
                        f["data"].append(v)
    callers = {}
    for ad, f in funcs.items():
        for c in set(f["callees"]):
            callers.setdefault(c, []).append(ad)
    for ad, f in funcs.items():
        f["callers"] = callers.get(ad, [])
    out = dict(funcs=list(funcs.values()),
               vtables={"%x" % k: dict(addr=k, slots=v, **vt_units.get(k, {})) for k, v in vtabs.items()})
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    json.dump(out, open(a.out, "w"))
    fl = list(funcs.values())
    print("functions %d, with strings %d, string refs %d, consts %d, vtables %d, units known %d"
          % (len(fl), sum(1 for f in fl if f["strings"]), sum(len(f["strings"]) for f in fl),
             sum(len(f["consts"]) for f in fl), len(vtabs), sum(1 for f in fl if f["unit"])))


if __name__ == "__main__":
    main()
