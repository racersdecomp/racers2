"""Build a JSON database of the PS2 build (Metrowerks link map + unstripped ELF).

usage: python tools/ps2/ps2db.py [--map LR2.MAP] [--elf SLUS_200.42] [--out build/ps1/ps2db.json]

Per function: address, size, demangled name (from the map's section listing), mangled name
(ELF symtab), source file, binding (global/local/multidef), and the references taken from the
ELF relocations (.relmain): called functions (R_MIPS_26), function pointers / data symbols
(HI16/LO16, GPREL16), string literals, 4/8-byte constants read from referenced literal symbols.
Per vtable (`X::__vt`): slots = relocation targets inside it.

The inputs are the user's own disc files and are never copied into the repository; the JSON goes
to build/ (git-ignored).
"""
import argparse, json, os, re, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import elf32
import mwdemangle

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import lr2paths
EXTRACT = lr2paths.EXTRACT
LINE = re.compile(r"^\s+([0-9A-F]{8}) ([0-9A-F]{8}) (\.\w+)\s+(.*?)\t\((.*)\)\s*$")

R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16 = 2, 4, 5, 6, 7


def parse_map(path):
    entries = []
    with open(path, encoding="latin-1") as f:
        in_main = False
        for ln in f:
            if ln.startswith("# .main"):
                in_main = True
                continue
            if ln.startswith("# Memory map"):
                break
            if not in_main:
                continue
            m = LINE.match(ln)
            if m:
                entries.append(dict(addr=int(m.group(1), 16), size=int(m.group(2), 16), sec=m.group(3),
                                    name=m.group(4).strip(), file=m.group(5).strip()))
    return entries


def printable(b):
    if not b:
        return False
    try:
        s = b.decode("latin-1")
    except Exception:
        return False
    return all(32 <= ord(c) < 127 or c in "\t\n\r" for c in s)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--map", default=os.path.join(EXTRACT, "LR2.MAP"))
    ap.add_argument("--elf", default=os.path.join(EXTRACT, "SLUS_200.42"))
    ap.add_argument("--out", default="build/ps1/ps2db.json")
    a = ap.parse_args()

    e = elf32.Elf32(a.elf)
    ents = parse_map(a.map)
    gp = next(s.value for s in e.symbols if s.name == "_gp")

    # ELF symbols by address (functions and objects); binding 13 = Metrowerks multidef
    bindname = {0: "local", 1: "global", 13: "multidef"}
    syms_at = {}
    for s in e.symbols:
        if s.type in (1, 2) and s.value:
            syms_at.setdefault(s.value, []).append(s)

    funcs, objs = [], []
    for en in ents:
        if en["sec"] in (".text", ".init") and en["size"] > 0:
            funcs.append(en)
        elif en["sec"] in (".data", ".rodata", ".sdata", ".bss", ".sbss", ".vtables", ".sdata2") and en["size"] > 0:
            objs.append(en)
    funcs.sort(key=lambda x: x["addr"])
    # attach mangled names + binding
    nd_ok = nd_bad = 0
    bad_examples = []
    for f in funcs:
        cands = [s for s in syms_at.get(f["addr"], []) if s.type == 2]
        if cands:
            s = cands[0]
            f["mangled"] = s.name
            f["bind"] = bindname.get(s.bind, str(s.bind))
            dm = mwdemangle.demangle(s.name)
            if dm is not None:
                if mwdemangle.norm(dm) == mwdemangle.norm(f["name"]):
                    nd_ok += 1
                else:
                    nd_bad += 1
                    if len(bad_examples) < 25:
                        bad_examples.append((s.name, dm, f["name"]))
    fstarts = [f["addr"] for f in funcs]
    import bisect

    def func_index(addr):
        i = bisect.bisect_right(fstarts, addr) - 1
        if i >= 0 and funcs[i]["addr"] <= addr < funcs[i]["addr"] + funcs[i]["size"]:
            return i
        return None

    obj_by_addr = {o["addr"]: o for o in objs}
    func_by_addr = {f["addr"]: i for i, f in enumerate(funcs)}

    def describe_obj(o):
        """String / constant content of a literal data object."""
        b = e.read(o["addr"], o["size"])
        if b is None:
            return None
        if o["name"].startswith("@") or "$" in o["name"]:
            z = b.find(b"\0")
            if z > 0 and printable(b[:z]) and (z >= 3 or z == len(b.rstrip(b"\0"))):
                return ("str", b[:z].decode("latin-1"))
            if o["size"] == 4:
                return ("f32", struct.unpack("<f", b)[0], struct.unpack("<I", b)[0])
            if o["size"] == 8:
                return ("f64", struct.unpack("<d", b)[0])
        return None

    for f in funcs:
        f.update(callees=[], fptrs=[], strings=[], consts=[], data=[], vtables=[], callers=[])

    # relocations
    rel = e.sections[6]
    rels = [struct.unpack_from("<II", e.data, o) for o in range(rel.offset, rel.offset + rel.size, 8)]
    reloc_at = {off for off, _ in rels}
    for ri, (off, info) in enumerate(rels):
        t, si = info & 255, info >> 8
        sym = e.symbols[si]
        fi = func_index(off)
        if fi is None:
            continue
        f = funcs[fi]
        if t == R_MIPS_LO16 or t == R_MIPS_32:
            continue  # HI16 of the pair is enough; LO16 alone would double-count
        target = sym.value
        if sym.type == 3:  # section symbol: resolve from the instruction(s)
            ins = e.u32(off)
            if t == R_MIPS_26:
                target = (off & 0xF0000000) | ((ins & 0x3FFFFFF) << 2)
            elif t == R_MIPS_HI16:
                lo = next(((o2, i2) for o2, i2 in rels[ri + 1:ri + 4] if i2 & 255 == R_MIPS_LO16 and i2 >> 8 == si), None)
                if lo is None:
                    continue
                li = e.u32(lo[0]) & 0xFFFF
                target = ((ins & 0xFFFF) << 16) + (li - 0x10000 if li & 0x8000 else li)
            elif t == R_MIPS_GPREL16:
                li = ins & 0xFFFF
                target = gp + (li - 0x10000 if li & 0x8000 else li)
            else:
                continue
        if t == R_MIPS_26:
            if target in func_by_addr:
                f["callees"].append(target)
            continue
        if t == R_MIPS_GPREL16:
            pass
        if target in func_by_addr:
            f["fptrs"].append(target)
            continue
        ob = obj_by_addr.get(target)
        if ob is None:
            continue
        if ob["sec"] == ".vtables":
            f["vtables"].append(ob["name"])
            continue
        d = describe_obj(ob)
        if d and d[0] == "str":
            f["strings"].append(d[1])
        elif d:
            f["consts"].append(list(d[1:]))
        else:
            f["data"].append(ob["name"])
    # float immediates built in registers: lui rt,hi [; ori rt,rt,lo] ; ... mtc1 rt,$f
    for f in funcs:
        regs = {}
        for a2 in range(f["addr"], f["addr"] + f["size"], 4):
            ins = e.u32(a2)
            if ins is None:
                break
            op, rs, rt = ins >> 26, (ins >> 21) & 31, (ins >> 16) & 31
            if op == 0x0F and a2 not in reloc_at:
                regs[rt] = (ins & 0xFFFF) << 16
            elif op == 0x0D and rs in regs and a2 not in reloc_at:
                regs[rt] = regs[rs] | (ins & 0xFFFF)
            elif op == 0x11 and rs == 4 and rt in regs:  # mtc1
                v = regs[rt]
                fv = struct.unpack("<f", struct.pack("<I", v))[0]
                f["consts"].append([fv, v])
            elif op in (0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0E, 0x20, 0x21, 0x23, 0x24, 0x25, 0x37, 0x1E):
                regs.pop(rt, None)  # rt written by an immediate op / load
            elif op == 0:
                regs.pop((ins >> 11) & 31, None)
    for i, f in enumerate(funcs):
        for c in set(f["callees"]):
            funcs[func_by_addr[c]]["callers"].append(f["addr"])

    # vtables: R_MIPS_32 relocs inside each .vtables object
    vts = {}
    vt_objs = sorted([o for o in objs if o["sec"] == ".vtables"], key=lambda o: o["addr"])
    vstarts = [o["addr"] for o in vt_objs]
    slotmap = {}
    for o in range(rel.offset, rel.offset + rel.size, 8):
        off, info = struct.unpack_from("<II", e.data, o)
        if info & 255 != R_MIPS_32:
            continue
        i = bisect.bisect_right(vstarts, off) - 1
        if i < 0 or not (vt_objs[i]["addr"] <= off < vt_objs[i]["addr"] + vt_objs[i]["size"]):
            continue
        tgt = e.u32(off)
        slotmap[off] = tgt
    for v in vt_objs:
        words = []
        for k in range(0, v["size"], 4):
            w = e.u32(v["addr"] + k)
            words.append(w)
        cls = v["name"][:-len("::__vt")] if v["name"].endswith("::__vt") else v["name"]
        vts[cls] = dict(addr=v["addr"], size=v["size"], file=v["file"], words=words,
                        slots=[w if (w in func_by_addr) else None for w in words])

    out = dict(gp=gp, funcs=funcs, vtables=vts,
               objs=[dict(o, content=(describe_obj(o) if o["size"] <= 512 else None)) for o in objs],
               demangle_check=dict(ok=nd_ok, bad=nd_bad, examples=bad_examples))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w") as fo:
        json.dump(out, fo)
    nstr = sum(1 for f in funcs if f["strings"])
    print("functions %d (with mangled name %d), objects %d, vtables %d, functions with strings %d"
          % (len(funcs), sum(1 for f in funcs if "mangled" in f), len(objs), len(vts), nstr))
    print("demangler vs map: %d agree, %d differ" % (nd_ok, nd_bad))
    for x in bad_examples[:10]:
        print("  ", x)


if __name__ == "__main__":
    main()
