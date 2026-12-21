"""Generate the lr2hook.dll patch table and run the static self-check.

Usage (normally via tools/hook_build.sh):
  python tools/hook_gen.py --dll build-hook/lr2hook.dll --pdb ... --map ... --orig <exe> --src src
         --functions ghidra_out2/functions.csv --library notes/library_functions.csv
         --out build-hook/lr2hook.tbl --report build-hook/hook_report.txt

Annotations are paired with the DLL's symbols by reccmp itself (Compare run with the DLL as the
"recompiled" binary), so the table uses the pairing reccmp scores. Where reccmp cannot pair a
GLOBAL/VTABLE (initialisers it does not parse, function-local statics, which VC6 does not put in
the PDB), the generator falls back to (1) the variable / class name in the map file and (2)
pairing absolute operands between our function and the original instruction by instruction.

Table lines (all numbers hex; read by hook/hookmain.cpp):
  T <dll TimeDateStamp>                       guard: the table belongs to this exact DLL
  R <site rva> <new value>                    absolute reference in the DLL to a game global or
                                              vtable: rewritten to the original's address
  F <orig> <our rva> <hookable> <our size> <prologue> <unit> <name>
                                              (prologue: bytes of whole instructions at our function's
                                              start that the runtime may copy into a counting trampoline;
                                              0 = count only calls that enter via the original address)
                                              implemented function. hookable && allowed by the
                                              list: `jmp ours` at orig; else `jmp orig` at ours
  S <orig> <our rva> 0 <our size> <unit> <name>
                                              STUB / LIBRARY / reccmp-matched CRT: `jmp orig` at ours
  C <orig> <our rva> 0 <our size> crt <name>  LIBCMT function our DLL linked that also exists in the
                                              game (notes/library_functions.csv, exact and near matches):
                                              `jmp orig` at ours, so our code uses the game's heap,
                                              stdio and locale state
"""

import argparse
import bisect
import csv
import difflib
import hashlib
import logging
import pickle
import re
import struct
import sys
import time
from collections import defaultdict
from pathlib import Path

import capstone
import pefile
import lr2paths
from reccmp.compare.core import Compare
from reccmp.project.detect import RecCmpProject
from reccmp.types import EntityType, ImageId

TARGET = "LEGORACERS2"
# Bodies the original linker folded (identical code shared by several functions). A `jmp ours`
# there replaces the body for every function sharing it, so they are not hooked by default; our
# copies jump to the original instead. Move an address to FORCE_HOOKABLE once someone has checked
# that our body is right for every sharer.
FOLDED = {0x4038D0, 0x403910, 0x403920, 0x403930, 0x4038E0, 0x40EC90, 0x479030, 0x409190, 0x4BCEF0}
FORCE_HOOKABLE: set[int] = set()
CODE_KINDS = ("FUNCTION", "STUB", "LIBRARY", "SYNTHETIC", "TEMPLATE")

ANNOT = re.compile(r"//\s*(FUNCTION|STUB|LIBRARY|GLOBAL|VTABLE|SYNTHETIC|TEMPLATE|STRING):\s*" + TARGET
                   + r"\s+(0x[0-9a-fA-F]+)")
HARMLESS = (EntityType.STRING, EntityType.FLOAT, EntityType.WIDECHAR, EntityType.IMPORT, EntityType.IMPORT_THUNK)


def parse_annotations(src: Path):
    """orig address -> list of (kind, file name, line number, declared name or None)."""
    out = defaultdict(list)
    for f in map(Path, lr2paths.src_files(".cpp", ".h", srcdir=str(src))):
        lines = f.read_text(encoding="utf-8", errors="replace").splitlines()
        for n, line in enumerate(lines, 1):
            m = ANNOT.search(line)
            if not m:
                continue
            kind = m.group(1)
            decl = None
            for nxt in lines[n:n + 4]:
                t = nxt.strip()
                if not t or t.startswith("//"):
                    continue
                if kind == "VTABLE":
                    c = re.match(r"(?:class|struct)\s+(\w+)", t)
                    decl = c.group(1) if c else None
                elif kind == "GLOBAL":
                    c = re.match(r"[^(=;\[{]*?(\w+)\s*(?:\(|=|;|\[|\{)", t)
                    decl = c.group(1) if c else None
                break
            out[int(m.group(2), 16)].append((kind, f.name, n, decl))
    return out


def parse_map(path: Path):
    """[(absolute address, decorated name, object, is_function)] for public and static symbols."""
    syms = []
    pat = re.compile(r"^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f\s+)?(i\s+)?(\S.*)?$")
    for line in path.read_text(errors="replace").splitlines():
        m = pat.match(line)
        if m and m.group(1) != "0000":
            syms.append((int(m.group(4), 16), m.group(3), (m.group(7) or "").strip(), bool(m.group(5))))
    return syms


def load_functions_csv(path: Path):
    starts = {}
    with open(path, newline="") as fh:
        for row in csv.DictReader(fh):
            starts[int(row["address"], 16)] = int(row["size"])
    return starts


def load_library_csv(path: Path):
    by_name = {}
    with open(path, newline="") as fh:
        for row in csv.DictReader(fh):
            # "near" rows are identified by their callers but differ in bytes (the game's heap
            # functions); calling the game's copy is still what we want, so they are used too.
            if row["match"] in ("exact", "near") and row["kind"] == "code":
                by_name.setdefault(row["name"], set()).add(int(row["address"], 16))
    return {k: next(iter(v)) for k, v in by_name.items() if len(v) == 1}  # ambiguous names left out


def crt_init_targets(orig_pe, orig_bytes):
    """Functions the original's CRT start-up calls through its `_initterm` tables (the compiler-generated
    dynamic initialisers of globals; incremental-link thunks followed). They take no `this` and no
    arguments, so an annotated thiscall constructor at one of these addresses is a source bug."""
    img = orig_pe.get_memory_mapped_image()
    base = orig_pe.OPTIONAL_HEADER.ImageBase
    out = set()
    for m in re.finditer(rb"\x68(....)\x68(....)\xe8", img[0x1000:0x12E000], re.S):
        end, beg = struct.unpack("<II", m.group(1) + m.group(2))
        if 0x530000 <= beg < end <= 0x700000 and (end - beg) % 4 == 0 and end - beg >= 16:
            for a in range(beg, end, 4):
                v = struct.unpack_from("<I", img, a - base)[0]
                if 0x401000 <= v < 0x530000:
                    t = v
                    if img[v - base] == 0xE9:
                        t = v + 5 + struct.unpack_from("<i", img, v + 1 - base)[0]
                    out.add(t)
    # An entry is typically `call $E1 ; jmp $E2` (construct, then register the atexit destructor):
    # $E1/$E2 are also called with no this. A call preceded by `mov ecx, imm` is a real thiscall.
    # $E2 is `push $E3 ; call _atexit`: $E3 (the global's destructor) is called by the CRT's exit walker,
    # also with no this (0x4ab470 display destructor was annotated as a thiscall member: garbage ecx at exit).
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    # Depth 0 = table entries (their no-this callees are added), depth 1 = those callees (only scanned for
    # the atexit pattern; deeper callees are ordinary functions and may be static members).
    work, seen = [(t, 0) for t in out], set()
    while work:
        t, depth = work.pop()
        if t in seen or not 0x401000 <= t < 0x530000:
            continue
        seen.add(t)
        ecx_set = False
        pushed = None
        for ins in cs.disasm(img[t - base:t - base + 0x40], t):
            if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x"):
                if pushed is not None and ins.mnemonic == "call":
                    out.add(pushed)  # atexit target: not followed (it may make real thiscalls)
                elif not ecx_set and depth == 0:
                    out.add(int(ins.op_str, 16))
                    work.append((int(ins.op_str, 16), 1))
                ecx_set = False
                pushed = None
            elif ins.mnemonic == "push" and ins.op_str.startswith("0x"):
                v = int(ins.op_str, 16)
                pushed = v if 0x401000 <= v < 0x530000 else None
            elif ins.op_str.startswith("ecx,"):
                ecx_set = True
            if ins.mnemonic in ("ret", "jmp"):
                break
    return out


def prologue_len(cs, code: bytes, addr: int) -> int:
    """Length of whole instructions at the start of our function that can be copied into a counting
    trampoline: >= 5 bytes, no relative branch/call among them, no ret, and no branch in the function
    that targets the inside of that range. 0 if not possible.
    One `call rel32` / `jmp rel32` (E8 / E9) may end the copied range: the value is then
    len | (offset of the rel32 field + 1) << 8, and lr2hook rebases that field in the trampoline."""
    n = 0
    fix = 0
    for ins in cs.disasm(code[:32], addr):
        if (ins.mnemonic in ("call", "jmp") and ins.size == 5 and ins.bytes[0] in (0xE8, 0xE9)
                and ins.op_str.startswith("0x")):
            fix = n + 1 + 1  # rel32 field at n + 1, stored + 1 (0 = none)
            n += 5
            break
        if ins.mnemonic.startswith(("j", "call", "loop", "ret")) or ins.mnemonic in ("int3",):
            return 0
        n += ins.size
        if n >= 5:
            break
    if n < 5:
        return 0
    for ins in cs.disasm(code, addr):
        if (ins.mnemonic.startswith(("j", "loop")) or ins.mnemonic == "call") and ins.op_str.startswith("0x"):
            t = int(ins.op_str, 16)
            if addr < t < addr + n:
                return 0
    return n | (fix << 8)


def classify(name: str) -> str:
    if name.startswith("??_7") or "vftable" in name:
        return "vtable without VTABLE annotation"
    if name.startswith("?$S") or name.startswith("$S") or name.startswith("_$S"):
        return "function-local static guard flag"
    if name.startswith("<unnamed"):
        return "unnamed data (function-local static object or compiler temp)"
    return "global without GLOBAL annotation"


class Dis:
    """Instruction streams with their absolute operands, for operand pairing."""

    def __init__(self):
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.cs.detail = True
        self.lite = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)  # no detail: ~4x faster

    @staticmethod
    def _op(mn, op, jump):
        """(shape, abs value or None) of one operand from capstone's text (same result as stream_detail)."""
        if "[" in op:
            inner = op[op.index("[") + 1:op.rindex("]")]
            disp, base, index = 0, False, False
            parts = re.split(r" ([+-]) ", inner)
            for k in range(0, len(parts), 2):
                term, sign = parts[k], parts[k - 1] if k else "+"
                if "*" in term:
                    index = True
                elif term.lstrip("-")[:1].isdigit():
                    v = int(term, 0)
                    disp += -v if sign == "-" else v
                elif base:
                    index = True
                else:
                    base = True
            d = disp & 0xFFFFFFFF
            if not base and not index:
                return "[abs]", d
            if not index and base and d > 0x10000:
                return "[r+abs]", d
            return "m", None
        if (op[0].isdigit() or op[0] == "-") and not jump:
            v = int(op, 0) & 0xFFFFFFFF
            return ("imm", v) if v > 0x10000 else (str(v), None)
        return "r", None

    def stream(self, code: bytes, addr: int):
        out = []
        for _a, _s, mn, ops in self.lite.disasm_lite(code, addr):
            absv = []
            shape = [mn]
            if ops:
                jump = mn in ("call", "jmp") or mn.startswith("j")
                ol = ops.split(", ")
                if len(ol) == 1 and ":" in ol[0] and "[" not in ol[0]:  # far pointer seg:off = two immediates
                    ol = ol[0].split(":")
                for op in ol:
                    sh, v = self._op(mn, op, jump)
                    shape.append(sh)
                    if v is not None:
                        absv.append(v)
                if mn == "fxch":  # capstone's detail lists the implicit st(0) as a second operand
                    shape.append("r")
            out.append((" ".join(shape), absv))
        return out

    def stream_detail(self, code: bytes, addr: int):
        out = []
        for ins in self.cs.disasm(code, addr):
            absv = []
            shape = [ins.mnemonic]
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_MEM:
                    if op.mem.base == 0 and op.mem.index == 0:
                        absv.append(op.mem.disp & 0xFFFFFFFF)
                        shape.append("[abs]")
                    elif op.mem.index == 0 and op.mem.base != 0 and op.mem.disp & 0xFFFFFFFF > 0x10000:
                        absv.append(op.mem.disp & 0xFFFFFFFF)
                        shape.append("[r+abs]")
                    else:
                        shape.append("m")
                elif op.type == capstone.x86.X86_OP_IMM and ins.mnemonic not in ("call", "jmp") and not ins.mnemonic.startswith("j"):
                    v = op.imm & 0xFFFFFFFF
                    if v > 0x10000:
                        absv.append(v)
                        shape.append("imm")
                    else:
                        shape.append(str(v))
                else:
                    shape.append("r")
            out.append((" ".join(shape), absv))
        return out


def main() -> int:  # pylint: disable=too-many-locals,too-many-branches,too-many-statements
    ap = argparse.ArgumentParser()
    for a in ("dll", "pdb", "map", "orig", "src", "functions", "library", "out", "report"):
        ap.add_argument("--" + a, required=True)
    args = ap.parse_args()
    logging.basicConfig(level=logging.ERROR)

    dll_path = Path(args.dll)
    bdir = dll_path.parent
    root = Path(args.src).resolve().parent
    (bdir / "reccmp-build.yml").write_text(
        f"project: {root}\ntargets:\n  {TARGET}:\n    path: {dll_path.resolve()}\n    pdb: {Path(args.pdb).resolve()}\n")
    t_start = time.time()
    cmp = Compare.from_target(RecCmpProject.from_directory(bdir).get(TARGET))
    db = cmp._db  # pylint: disable=protected-access
    t_reccmp = time.time() - t_start

    pe = pefile.PE(str(dll_path))
    base = pe.OPTIONAL_HEADER.ImageBase
    stamp = pe.FILE_HEADER.TimeDateStamp
    mem = pe.get_memory_mapped_image()
    secs = {s.Name.rstrip(b"\0").decode(): (base + s.VirtualAddress, base + s.VirtualAddress + s.Misc_VirtualSize)
            for s in pe.sections}
    t_lo, t_hi = secs[".text"]
    orig_bytes = Path(args.orig).read_bytes()
    orig_pe = pefile.PE(args.orig, fast_load=True)
    obase = orig_pe.OPTIONAL_HEADER.ImageBase
    if not orig_pe.FILE_HEADER.Characteristics & 1:
        print("warning: the original exe has relocations; addresses assume its preferred base")
    osecs = {s.Name.rstrip(b"\0").decode(): (obase + s.VirtualAddress, obase + s.VirtualAddress + s.Misc_VirtualSize)
             for s in orig_pe.sections}
    otext_lo, otext_hi = osecs[".text"]
    odata_lo, odata_hi = osecs[".rdata"][0], osecs[".data"][1]

    annots = parse_annotations(Path(args.src))
    starts = load_functions_csv(Path(args.functions))
    sorted_starts = sorted(starts)
    lib = load_library_csv(Path(args.library))
    map_syms = sorted(parse_map(Path(args.map)))
    map_addrs = [s[0] for s in map_syms]
    map_fn = [s for s in map_syms if s[3]]
    map_fn_addrs = [s[0] for s in map_fn]

    def map_owner(a, fn=False):
        lst, addrs = (map_fn, map_fn_addrs) if fn else (map_syms, map_addrs)
        i = bisect.bisect_right(addrs, a) - 1
        return lst[i] if i >= 0 else None

    def map_next(a):
        i = bisect.bisect_right(map_addrs, a)
        return map_addrs[i] if i < len(map_addrs) else a + 4

    # recomp entities (from the PDB) for sizes and kinds of our data
    rent = sorted((e.recomp_addr, e.get("recomp_size") or 0, e.entity_type, e.name or e.get("symbol") or "")
                  for e in db.all(ImageId.RECOMP) if e.recomp_addr is not None)
    rent_starts = [r[0] for r in rent]

    def rent_at(a):
        i = bisect.bisect_right(rent_starts, a) - 1
        if i < 0:
            return None
        start = rent[i][0]
        best = None
        while i >= 0 and rent[i][0] == start:  # several entities can share a start; take the largest
            if best is None or rent[i][1] > best[1]:
                best = rent[i]
            i -= 1
        return best if start <= a < start + max(best[1], 1) else None

    oent = sorted((e.orig_addr, e.get("orig_size") or 0, e.entity_type) for e in db.all(ImageId.ORIG)
                  if e.orig_addr is not None and e.entity_type in HARMLESS)
    oent_starts = [o[0] for o in oent]

    def orig_harmless(a):
        i = bisect.bisect_right(oent_starts, a) - 1
        return i >= 0 and oent[i][0] <= a < oent[i][0] + max(oent[i][1], 1)

    report, table, errors = [], [f"T {stamp:08x}"], []
    covered_rva = set()

    # ---------------- functions ----------------
    orig_to_recomp = defaultdict(list)
    for m in db.get_matches_by_type(EntityType.FUNCTION):
        orig_to_recomp[m.orig_addr].append(m)
    r2o = {m.recomp_addr: m.orig_addr for ms in orig_to_recomp.values() for m in ms}
    fentries = {}  # orig -> dict
    nstub = 0
    init_targets = crt_init_targets(pefile.PE(args.orig), orig_bytes)
    init_annotated = []
    dll_entry = base + pe.OPTIONAL_HEADER.AddressOfEntryPoint

    def is_static_member(a):
        """Our function at DLL address a is a static member (MSVC decoration `@@S`/`@@K`/`@@C`): no this, so it
        is fine at a CRT initialiser / atexit address."""
        o = map_owner(a, fn=True)
        return o is not None and o[0] == a and re.search(r"@@[SKC]", o[1]) is not None

    def harness_code(a):
        """The harness runtime itself (hookmain.cpp, the DLL entry point) must never be patched: reccmp
        pairs the two images' entry points, which once made `S 0051a33b HookEntry` send every
        DLL_THREAD_ATTACH into the game's CRT start-up."""
        o = map_owner(a, fn=True)
        return a == dll_entry or (o is not None and o[2].startswith("hookmain"))

    n_room = []

    def room(rva, size):
        """Bytes we may overwrite at our function: its size, or for a body under 5 bytes (a stub `ret`, an
        empty destructor) the alignment padding (int3 / nop) up to the next symbol, so `jmp original` fits.
        Without this a 1-byte stub silently did nothing: ~sCollisionEntry (0x4fb680) never removed the entry
        from the collision world -> use-after-free crash at the first race."""
        if size >= 5:
            return size
        nxt = map_next(base + rva) - base
        gap = bytes(mem[rva + size:nxt])
        if nxt - rva >= 5 and gap and all(b in (0x90, 0xCC) for b in gap):
            n_room.append(rva)
            return min(nxt - rva, 16)
        return size

    for orig, ms in sorted(orig_to_recomp.items()):
        ms = [x for x in ms if not harness_code(x.recomp_addr)]
        if not ms:
            report.append(f"  skipped reccmp pairing {orig:#x} -> harness code (entry point / hookmain.cpp)")
            continue
        m = ms[0]
        oe_ = db.get(ImageId.ORIG, orig, exact=True)
        if oe_ is not None and (oe_.name or "").startswith("ip_"):
            # paired by tools/initpairs.py (CRT initialisers, deleting destructors, adjustor thunks): reccmp scores
            # them, but they are never patched - a `jmp orig` at our initialiser would run the game's static
            # initialisation when the DLL loads
            continue
        rva = m.recomp_addr - base
        size = m.get("recomp_size") or 0
        code = [a for a in annots.get(orig, []) if a[0] in CODE_KINDS]
        unit = code[0][1].replace(" ", "_") if code else "crt"   # blank-separated table; also the lr2hook.txt spelling
        name = (m.name or m.get("symbol") or "?").replace(" ", "_")
        covered_rva.add(rva)
        implemented = (code and all(a[0] in ("FUNCTION", "SYNTHETIC", "TEMPLATE") for a in code)
                       and not m.get("stub") and not m.get("library"))
        if not implemented:
            nstub += 1
            table.append(f"S {orig:08x} {rva:08x} 0 {room(rva, size):x} {unit} {name}")
            continue
        why = None
        osize = starts.get(orig)
        if not otext_lo <= orig < otext_hi:
            why = "not in the original .text"
        elif osize is None:
            why = "not a function start in functions.csv"
        elif orig in FOLDED and orig not in FORCE_HOOKABLE:
            why = "folded body shared by several functions"
        elif len(code) > 1 or len(ms) > 1:
            why = f"annotated {len(code)} times / matched {len(ms)} times"
        elif orig in init_targets and "::" in name and not is_static_member(m.recomp_addr):
            why = "the original is a CRT dynamic initialiser (called with no this/arguments): source bug"
            init_annotated.append(f"  {orig:#x} {unit} {name}")
        elif osize < 5:
            why = f"original is {osize} bytes, no room for a jmp"
        else:
            i = bisect.bisect_right(sorted_starts, orig)
            if i < len(sorted_starts) and sorted_starts[i] < orig + 5:
                why = f"next function at {sorted_starts[i]:#x} starts inside the jmp"
        fentries[orig] = {"rva": rva, "size": size, "unit": unit, "name": name, "why": why, "osize": osize or 0}

    # ---------------- CRT unification ----------------
    recomp_fn_sizes = {r[0]: r[1] for r in rent if r[2] == EntityType.FUNCTION}
    crt_n, crt_missing = 0, []
    for addr, name, obj, is_fn in map_syms:
        if not is_fn or ":" not in obj or (addr - base) in covered_rva:
            continue
        if obj.split(":")[0].upper() not in ("LIBCMT", "D3DX8"):
            continue
        o = lib.get(name)
        if o is None:
            crt_missing.append(f"{name} ({obj})")
            continue
        size = recomp_fn_sizes.get(addr) or (map_next(addr) - addr)
        covered_rva.add(addr - base)
        table.append(f"C {o:08x} {addr - base:08x} 0 {room(addr - base, size):x} crt {name}")
        crt_n += 1

    # ---------------- data redirection ----------------
    # ranges: (our start, our end, orig start, name, source)
    ranges = []
    src_count = defaultdict(int)
    for etype in (EntityType.DATA, EntityType.VTABLE):
        for m in db.get_matches_by_type(etype):
            size = m.get("recomp_size") or m.size(ImageId.RECOMP) or 4
            ranges.append((m.recomp_addr, m.recomp_addr + size, m.orig_addr, m.name, "reccmp"))
            src_count["reccmp " + etype.name] += 1
    matched_orig = {r[2] for r in ranges}

    # (1) name fallback for annotations reccmp did not pair
    unpaired = []
    for addr, entries in sorted(annots.items()):
        for kind, f, n, decl in entries:
            if kind in CODE_KINDS and addr not in orig_to_recomp:
                unpaired.append(f"  {kind} {addr:#x} {f}:{n}: no function in the DLL (not compiled or name clash)")
            if kind not in ("GLOBAL", "VTABLE") or addr in matched_orig:
                continue
            cands = []
            if decl:
                if kind == "VTABLE":
                    cands = [s for s in map_syms if s[1] == f"??_7{decl}@@6B@"]
                else:
                    cands = [s for s in map_syms if s[1].startswith(f"?{decl}@@") and not s[3]]
                    if len(cands) > 1:
                        cands = [s for s in cands if s[2].startswith(f.replace(".h", ".cpp"))] or cands
            if len(cands) == 1:
                a = cands[0][0]
                e = rent_at(a)
                size = e[1] if e and e[0] == a and e[1] else map_next(a) - a
                ranges.append((a, a + size, addr, cands[0][1], "map-name"))
                matched_orig.add(addr)
                src_count["by name from the map (reccmp did not pair)"] += 1
                report.append(f"  name-paired {kind} {addr:#x} {f}:{n} -> {cands[0][1]} size {size:#x}")
            else:
                why = "no DLL symbol (not emitted: unused in the DLL)" if not cands else f"{len(cands)} candidates"
                unpaired.append(f"  {kind} {addr:#x} {f}:{n} {decl}: {why}")

    def in_ranges(v, rs, starts_):
        i = bisect.bisect_right(starts_, v) - 1
        return rs[i] if i >= 0 and rs[i][0] <= v < rs[i][1] else None

    ranges.sort()
    rstarts = [r[0] for r in ranges]

    # (2) operand pairing between our implemented functions and the originals
    dis = Dis()
    obs = defaultdict(lambda: defaultdict(int))  # our value -> {orig value: count}
    obs_fn = defaultdict(set)
    # (op213) (orig function, our value) -> original values aligned with it in a `cmp reg, imm`
    bound_obs = defaultdict(set)
    fn_obs = defaultdict(list)  # orig function -> [(our value, orig value, from a `cmp reg, imm` loop bound)] (writable data)
    # Alignments depend only on the instruction shapes (no addresses in them), so they are cached across
    # builds in <build dir>/hook_gen_align.pickle: after a one-unit change only that unit's are recomputed.
    align_path = bdir / "hook_gen_align.pickle"
    try:
        align_cache = pickle.loads(align_path.read_bytes())
    except (OSError, pickle.PickleError, EOFError, ValueError):
        align_cache = {}
    align_new = {}
    for orig, fe in fentries.items():
        ours = dis.stream(bytes(mem[fe["rva"]:fe["rva"] + fe["size"]]), base + fe["rva"])
        theirs = dis.stream(orig_bytes[orig - obase:orig - obase + fe["osize"]], orig)
        sa, sb = [s for s, _ in ours], [s for s, _ in theirs]
        akey = hashlib.sha1(("\n".join(sa) + "\0" + "\n".join(sb)).encode()).digest()
        blocks = align_cache.get(akey)
        if blocks is None:
            blocks = [tuple(b) for b in difflib.SequenceMatcher(None, sa, sb, autojunk=False).get_matching_blocks()]
        align_new[akey] = blocks
        for ba, bb, bsize in blocks:
            for k in range(bsize):
                for ov, tv in zip(ours[ba + k][1], theirs[bb + k][1]):
                    if not (secs[".rdata"][0] <= ov < secs[".data"][1]) or not (odata_lo <= tv < odata_hi):
                        continue
                    if ours[ba + k][0].startswith("cmp "):
                        bound_obs[orig, ov].add(tv)
                    if in_ranges(ov, ranges, rstarts):
                        continue
                    e = rent_at(ov)
                    if (e and e[2] in HARMLESS) or orig_harmless(tv):
                        continue
                    # (rt3) read-only data (constants) pairs only with the same bytes: a misaligned pair had
                    # mapped our 0.5f (g_unk0x52f408, stubs_game.cpp) to the original's 1/3 at 0x5314b4, so every
                    # hooked `* 0.5f` through it computed `/ 3` (main-menu carousel icons off their ring places)
                    if secs[".rdata"][0] <= ov < secs[".rdata"][1] and \
                            bytes(mem[ov - base:ov - base + 4]) != orig_bytes[tv - obase:tv - obase + 4]:
                        continue
                    # (rt7) the same for string literals, which VC6 puts in .data: a misaligned pair in
                    # cRain::VTable0x00 (0x46b4d0) sent our "...thund_04.vag" to the original's "NON C OBJECT"
                    # (0x546fc8), so the third thunder voice had no sample and a NULL buffer -> the attract-mode
                    # demo crashed in cSoundManager::FUN_004af980 at ~frame 15360 (all hooks)
                    lit = map_owner(ov)
                    if lit and (lit[1].startswith("??_C@") or lit[1].startswith("$SG")):
                        so = bytes(mem[ov - base:ov - base + 64]).split(b"\0", 1)[0]
                        st = orig_bytes[tv - obase:tv - obase + 64].split(b"\0", 1)[0]
                        if so != st:
                            continue
                    obs[ov][tv] += 1
                    obs_fn[ov].add(orig)
                    if secs[".data"][0] <= ov < secs[".data"][1]:
                        fn_obs[orig].append((ov, tv, ours[ba + k][0].startswith("cmp ")))
    try:
        align_path.write_bytes(pickle.dumps(align_new))
    except OSError:
        pass
    inferred = {}  # our exact value -> orig value
    conflicts = []
    # (bug3) Function-local statics have no entity, so every operand is paired on its own, by instruction
    # alignment: where the two compilers biased a cursor differently (`mov edx, &WhorlPoints[0].m_y` in ours,
    # `mov eax, &WhorlPoints[0]` in the original) a misaligned pair goes unnoticed. cBonusVortex::Render 0x439bd0:
    # our WhorlPoints+4 was paired with the original's WhorlCentreLevels+8 (0x56cb30), so the hooked ring loop wrote
    # 0x480 bytes of floats over game memory 0x56cb2c - 0x56cfac (cObjectFactoryList's table at 0x56cc08: crash at
    # the next world load in all five save-fixture scenarios); its cone arrays went 8 bytes early, onto the guard.
    # A function's pairing is inconsistent when, outside loop bounds (`cmp reg, end` legitimately equals the next
    # object's start), two of our values pair with the same original address, or a value pairs into the original
    # extent of an object already redirected from elsewhere in our image. Then every writable value that function
    # observed is dropped program-wide (all or nothing: a half-redirected set of arrays would compare a DLL cursor
    # with a game end address); the statics stay DLL-local, which is right for scratch data the function rewrites.
    pre = sorted((r[2], r[2] + (r[1] - r[0]), r[0], r[1], r[3]) for r in ranges)
    pre_starts = [p[0] for p in pre]

    def pre_cover(tv):
        i = bisect.bisect_right(pre_starts, tv) - 1
        return pre[i] if i >= 0 and pre[i][0] <= tv < pre[i][1] else None

    # A value pairing into an already redirected object A while lying a few bytes outside our A (a cursor biased
    # differently: cMaterialList::FUN_004e2850 0x102aff4c = our s_67bdc0 - 4 paired with the original's s_67bdc0
    # + 0) is dropped alone, so the stage-3 rules (before_start / one_past_end) map it through A. Far from our A
    # it is another copy of the same object (a header static duplicated per unit: cGoldenBrick::VTable0x34's sine
    # table flag -> maths.cpp's g_sineTableReady) and the pair is right: kept.
    bad_vals = {}
    bad_fns = set()
    for fo, lst in sorted(fn_obs.items()):
        why = None
        seen_t = {}
        for ov, tv, is_cmp in lst:
            if is_cmp:
                continue
            if tv in seen_t and seen_t[tv] != ov:
                why = f"{seen_t[tv]:#x} and {ov:#x} both -> {tv:#x}"
                break
            seen_t[tv] = ov
        if why:
            vals = sorted({ov for ov, _, _ in lst})
            report.append(f"  inconsistent operand pairing in {fo:#x} ({why}): dropped {', '.join(hex(v) for v in vals)}")
            bad_fns.add(fo)
            for v in vals:
                bad_vals[v] = fo
            continue
        for ov, tv, is_cmp in lst:
            pc = pre_cover(tv)
            if not is_cmp and pc is not None and not pc[2] <= ov < pc[3] and pc[2] - 0x40 <= ov < pc[3] + 0x40:
                report.append(f"  inconsistent operand pair in {fo:#x}: {ov:#x} -> {tv:#x} is inside {pc[4]} but "
                              f"outside our copy ({pc[2]:#x}-{pc[3]:#x}): dropped {ov:#x}")
                bad_vals[ov] = fo
    for v in bad_vals:
        obs.pop(v, None)
    # A function whose pairing was dropped keeps its statics in the DLL, so it is unhookable (source gap) unless
    # they are private to it: in the original, no other function references the span of original addresses its
    # dropped values paired with (outside objects redirected by name). Then our F with its own copies behaves as the
    # original F with the game's (a function-local static is reachable only through its function), and F stays
    # hookable. cBonusVortex::Render's WhorlCentreLevels / WhorlPoints / CirclePoints are of this kind.
    private_vals = {}  # our value -> our function address allowed to use its DLL copy

    def is_operand(p, v):
        """The dword at original address p is an absolute operand `v` of a real instruction (decoded from the start
        of the function holding p), not bytes of a rel32 / other immediate that happen to fall in the span."""
        i = bisect.bisect_right(sorted_starts, p) - 1
        fs = sorted_starts[i] if i >= 0 and p - sorted_starts[i] < 0x10000 else max(p - 15, otext_lo)
        for a, s, _mn, ops in dis.lite.disasm_lite(orig_bytes[fs - obase:p + 16 - obase], fs):
            if a <= p < a + s:
                return f"{v:#x}" in ops
            if a > p:
                break
        return True  # undecodable: count it (conservative)

    for fo in sorted(bad_fns):
        tvs = [tv for ov, tv, _ in fn_obs[fo]]
        lo, hi = min(tvs), max(tvs) + 4
        fend = fo + fentries[fo]["osize"]
        foreign = []
        t0, t1 = otext_lo - obase, otext_hi - obase
        for off in range(4):
            for j, (v,) in enumerate(struct.iter_unpack("<I", orig_bytes[t0 + off:t0 + off + ((t1 - t0 - off) & ~3)])):
                if lo <= v < hi and pre_cover(v) is None:
                    p = obase + t0 + off + 4 * j
                    if not fo <= p < fend and is_operand(p, v):
                        foreign.append((p, v))
        if foreign:
            report.append(f"  {fo:#x}: original statics {lo:#x}-{hi:#x} also referenced elsewhere "
                          f"({', '.join(f'{p:#x}:{v:#x}' for p, v in foreign[:4])}): stays unhookable")
            continue
        report.append(f"  {fo:#x}: original statics {lo:#x}-{hi:#x} referenced only by this function: hookable "
                      f"with its own copies")
        ours_fn = base + fentries[fo]["rva"]
        for v, f in bad_vals.items():
            if f == fo:
                private_vals[v] = ours_fn
    by_entity = defaultdict(dict)
    for ov, tvs in obs.items():
        if len(tvs) > 1:
            conflicts.append(f"  {ov:#x}: " + ", ".join(f"{t:#x} x{c}" for t, c in tvs.items()))
            continue
        tv = next(iter(tvs))
        e = rent_at(ov)
        key = e[0] if e else ov
        by_entity[key][ov] = tv
    for key, pairs in by_entity.items():
        deltas = {tv - ov for ov, tv in pairs.items()}
        if len(deltas) != 1:
            conflicts.append(f"  entity {key:#x}: inconsistent deltas {sorted(hex(d) for d in deltas)}")
            continue
        d = deltas.pop()
        e = rent_at(key)
        if e and e[0] == key and e[1]:
            ranges.append((key, key + e[1], key + d, e[3], "operand-pairing"))
        else:
            for ov in pairs:
                inferred[ov] = ov + d
    ranges.sort()
    rstarts = [r[0] for r in ranges]
    for i in range(1, len(ranges)):
        if ranges[i][0] < ranges[i - 1][1]:
            report.append(f"warning: overlapping redirect ranges {ranges[i-1][3]} / {ranges[i][3]}")
    n_inferred_ranges = sum(1 for r in ranges if r[4] == "operand-pairing")

    # (3) walk the relocations
    nrel = 0
    dead = 0
    n_past_end = 0
    rends = {}
    for rr in ranges:
        rends.setdefault(rr[1], rr)
    o_fn_of = {base + fe["rva"]: (o, fe["osize"]) for o, fe in fentries.items()}

    paired_users = {}  # (function name, our value, new value) -> (how, site count): redirects resting on an operand pair
    last_rr = [None]

    def pair_based(rr):
        """A range that is not a PDB-named object: inferred from operands by hook_gen, or an anonymous static
        paired by tools/staticpairs.py (reccmp entity named s_<orig address>)."""
        if rr is None:
            return None
        if rr[4] == "operand-pairing":
            return "hook_gen operand-paired object " + rr[3]
        if str(rr[3]).startswith("s_"):
            return "staticpairs static " + rr[3]
        return None

    def one_past_end(v, site_abs, maxd=0):
        """A loop bound `&array[N]` is one past the end of a redirected object, so it is not inside any
        range. Redirect it to the original's end, but only if the original of the function holding
        the reference uses exactly that address (else it may be a reference to the next object)."""
        # Also a field of the element one past the end (`&table[N].field`, a loop over a member of each
        # element: 0x460190 compares with &g_textBoxVoices[6].m_stem = end + 8): up to 16 bytes past the end.
        fn = map_owner(site_abs, fn=True)
        if fn is None or fn[0] not in o_fn_of:
            return None
        o, osz = o_fn_of[fn[0]]
        site = site_abs - base
        is_cmp = (mem[site - 1] == 0x3D or (mem[site - 2] == 0x81 and mem[site - 1] >= 0xF8))  # cmp r32, imm32
        for d in range(0, maxd + 1):
            rr = rends.get(v - d)
            if rr is None:
                continue
            # (rt3) never for a vtable's end (no loop runs over a vtable) or an x87 memory operand (`fadd qword
            # [end]` reads a float constant that merely follows the object): cOverlayText::VTable0x08's 160.0
            # (a double in ours) sat right after cOverlayManager's vftable, the original's 160.0f right after the
            # original vftable, so ours read 8 bytes of the original's float pair -> the pulsing menu highlight
            # got alpha 0 (the selected main-menu item was invisible with all hooks).
            if "vftable" in rr[3] or 0xD8 <= mem[site - 2] <= 0xDF:
                continue
            # (rt7) never when `v` is the start of one of our string literals whose text differs from the original
            # bytes there: cRain::VTable0x00 pushes "...thund_04.vag", our literal right after g_unk0x546fc4, and the
            # original function happens to use 0x546fc8 (its own "NON C OBJECT"), so the third thunder voice got the
            # wrong file, no sample, a NULL buffer -> the attract-mode demo crashed in cSoundManager::FUN_004af980
            # (~frame 15360). cSnow::VTable0x00 had the same pair (0x1017315c -> 0x547150).
            lit = map_owner(v)
            if not d and not is_cmp and lit and lit[0] == v and (lit[1].startswith("??_C@") or lit[1].startswith("$SG")):
                oend0 = rr[2] + (rr[1] - rr[0])
                so = bytes(mem[v - base:v - base + 64]).split(b"\0", 1)[0]
                st = orig_bytes[oend0 - obase:oend0 - obase + 64].split(b"\0", 1)[0]
                if so != st:
                    report.append(f"  not redirected: {v:#x} = string literal {lit[1]}, not one past {rr[3]} (text differs)")
                    continue
            # past the end by a field offset: only a loop bound (cmp reg, imm) over a data array
            if d and not (is_cmp and "vftable" not in rr[3] and rr[1] - rr[0] >= 0x20):
                continue
            oend = rr[2] + (rr[1] - rr[0]) + d
            if struct.pack("<I", oend) in orig_bytes[o - obase:o - obase + osz]:
                last_rr[0] = rr
                report.append(f"  one-past-end {v:#x} ({rr[3]} {rr[0]:#x}-{rr[1]:#x} -> {rr[2]:#x}, {rr[4]}, +{d}) -> {oend:#x} in {fn[1]}")
                return oend
        return None
    def before_start(v, new, site_abs, maxd=16):
        """(rt4) `&array[i - 1]` / `array[place - 1]` compiles to `[reg*4 + array - 4]`: the operand points up to a
        few bytes BEFORE the array, i.e. into whatever object our linker put in front of it, and was redirected as a
        reference to THAT object (cCheckPointSupervisor::VTable0x18's place table g_unk0x67a048 written through
        g_unk0x67a068's redirect: the race places were garbage and 8 bytes after 0x67a068 were overwritten).
        If the original function does not use `new` but uses the same offset before the next object's original
        start, take that."""
        # Only an existing redirect the original does not confirm, of writable data: an unredirected value is
        # usually one of our own constants (a __real before a vtable) and a loop bound `cmp reg, end` is the
        # one-past-end rule's business.
        if new is None or not secs[".data"][0] <= v < secs[".data"][1]:
            return None
        site = site_abs - base
        if mem[site - 1] == 0x3D or (mem[site - 2] == 0x81 and mem[site - 1] >= 0xF8) or 0xD8 <= mem[site - 2] <= 0xDF:
            return None
        fn = map_owner(site_abs, fn=True)
        if fn is None or fn[0] not in o_fn_of:
            return None
        o, osz = o_fn_of[fn[0]]
        ob = orig_bytes[o - obase:o - obase + osz]
        # `[index*scale + disp32]` (SIB, no base) on a scalar: an array indexed from before its start
        modrm, sib = mem[site - 2], mem[site - 1]
        indexed = (modrm & 7) == 4 and (modrm >> 6) == 0 and (sib & 7) == 5 and ((sib >> 3) & 7) != 4
        own = in_ranges(v, ranges, rstarts)
        # "scalar" = our object holds at most ONE element of the indexed stride (an `int` indexed by reg*4 is
        # not the array). (vis1) Was `size <= 8`: that also caught 2-element arrays - cFrontEnd::FUN_0041dec0's
        # `&g_unk0x561748.m_v[style]` (sFeColourPair, 2 colours, `lea [eax*4 + 0x561748]` in the original too)
        # was moved to 0x561750 (g_unk0x561750 = {0.7f, 0.5f}): the main-menu title text got colour 0x3f333333.
        scale = 1 << (sib >> 6)
        scalar = own is not None and own[1] - own[0] <= scale
        if struct.pack("<I", new) in ob and not (indexed and scalar):
            return None
        i = bisect.bisect_right(rstarts, v)
        for rr in ranges[i:i + 2]:
            d = rr[0] - v
            if 0 < d <= maxd:
                cand = rr[2] - d
                if struct.pack("<I", cand) in ob:
                    last_rr[0] = rr
                    report.append(f"  before-start {v:#x} ({rr[3]} {rr[0]:#x} -> {rr[2]:#x}, -{d}) -> {cand:#x} "
                                  f"(was {new if new is None else hex(new)}) in {fn[1]}")
                    return cand
        return None

    def static_array_end(v, new, site_abs):
        """(op213) `cmp reg, &A[N]` where A is an unnamed function-local static known only by an inferred start: v is
        the start of whatever our linker put after A (a named global, a guard), so it was redirected as a reference
        to THAT object (cBonusVortex::Render's ring and cone loops ran past their arrays: crash in the bonus world).
        Take the aligned original bound when it has the same displacement as an inferred start below v in the same
        function and the original function does not use `new`."""
        fn = map_owner(site_abs, fn=True)
        if fn is None or fn[0] not in o_fn_of:
            return None
        o, osz = o_fn_of[fn[0]]
        tvs = bound_obs.get((o, v), ())
        if len(tvs) != 1:
            return None
        tv = next(iter(tvs))
        if tv == new or (new is not None and struct.pack("<I", new) in orig_bytes[o - obase:o - obase + osz]):
            return None
        if any(s < v and t - s == tv - v and not cmp and inferred.get(s) == t for s, t, cmp in fn_obs.get(o, ())):
            return tv
        return None

    gaps = defaultdict(lambda: {"refs": 0, "users": set(), "cat": "", "obj": "", "inferred": None})
    for blk in pe.DIRECTORY_ENTRY_BASERELOC:
        for ent in blk.entries:
            if ent.type != 3:
                continue
            site = ent.rva
            val = struct.unpack_from("<I", mem, site)[0]
            r = in_ranges(val, ranges, rstarts)
            new = (r[2] + val - r[0]) if r else None
            via = pair_based(r) if new is not None else None
            site_abs = base + site
            if r and r[0] == val and val in rends and t_lo <= site_abs < t_hi:
                # our object B starts exactly where object A ends (in the original they need not be
                # adjacent): `&A[N]` and `&B[0]` are the same value here. Take A's end if the original
                # of this function uses A's original end and not B's start.
                alt = one_past_end(val, site_abs)
                if alt is not None:
                    fn = map_owner(site_abs, fn=True)
                    o, osz = o_fn_of[fn[0]]
                    if struct.pack("<I", new) not in orig_bytes[o - obase:o - obase + osz]:
                        new = alt
                        via = pair_based(last_rr[0])
                        n_past_end += 1
            if r and new is not None and t_lo <= site_abs < t_hi and (
                    mem[site - 1] == 0x3D or (mem[site - 2] == 0x81 and mem[site - 1] >= 0xF8)):
                # (b213) a loop bound `cmp reg, &table[N].field` more than one element field past our table's end
                # lands INSIDE the object our linker put next, and was redirected as a reference to THAT object.
                # cCharBuilder::FUN_00464aa0 compares with &g_unk0x570d88[2].m_direction (end + 0x30, inside our
                # next object): the lighting loop ran past both lights and wrote through a null light (builder
                # crash). If the original of this function does not use `new` but does use the end + d of an
                # object ending up to 0x40 bytes before `val`, take that.
                fn = map_owner(site_abs, fn=True)
                if fn is not None and fn[0] in o_fn_of:
                    o, osz = o_fn_of[fn[0]]
                    if struct.pack("<I", new) not in orig_bytes[o - obase:o - obase + osz]:
                        alt = one_past_end(val, site_abs, 0x40)
                        if alt is not None:
                            report.append(f"  loop-bound-in-next-object {val:#x} -> {alt:#x} (was {new:#x}) in {fn[1]}")
                            new = alt
                            via = pair_based(last_rr[0])
                            n_past_end += 1
            if t_lo <= site_abs < t_hi:
                alt = before_start(val, new, site_abs)
                if alt is not None:
                    new = alt
                    via = pair_based(last_rr[0])  # the object the operand points before
                    n_past_end += 1
            if new is None and t_lo <= site_abs < t_hi:
                new = one_past_end(val, site_abs, 16)  # not inside any object: may be a field past the end
                if new is not None:
                    via = pair_based(last_rr[0])
                    n_past_end += 1
                    # (L4d) not a loop bound and `val` is the exact start of an operand-paired object B: as in
                    # the range case above, B's start wins when the original of this function uses it too.
                    # Without this, cTBWeapon::InitialiseObject's `push &fireDesc` (our static right after the
                    # drop desc, whose last field is a 4-byte reccmp pair) went to the drop desc's end inside
                    # the original's statics: the sound manager registered garbage, VTable0x44("Fire")
                    # returned NULL -> hooked race crash at load (ship 85bbb13).
                    is_cmp = mem[site - 1] == 0x3D or (mem[site - 2] == 0x81 and mem[site - 1] >= 0xF8)
                    if not is_cmp and val in inferred and inferred[val] != new:
                        o, osz = o_fn_of[map_owner(site_abs, fn=True)[0]]
                        if struct.pack("<I", inferred[val]) in orig_bytes[o - obase:o - obase + osz]:
                            report.append(f"  start-of-paired-object {val:#x} -> {inferred[val]:#x} (not one-past-end "
                                          f"{new:#x})")
                            new = inferred[val]
                            via = "hook_gen single inferred address (start of paired object)"
                            n_past_end -= 1
            if t_lo <= site_abs < t_hi and (
                    mem[site - 1] == 0x3D or (mem[site - 2] == 0x81 and mem[site - 1] >= 0xF8)):
                alt = static_array_end(val, new, site_abs)
                if alt is not None:
                    report.append(f"  static-array-end {val:#x} -> {alt:#x} (was {new if new is None else hex(new)}) "
                                  f"in {map_owner(site_abs, fn=True)[1]}")
                    new = alt
                    via = "hook_gen static array end"
                    n_past_end += 1
            if new is None and val in rends:
                # one past a known object but not confirmed by the original: an operand-pairing
                # inference here is not trusted (it once turned a loop bound into another table's end)
                report.append(f"  not redirected: {val:#x} one past {rends[val][3]} (inferred {inferred.get(val, 0):#x})")
            elif new is None:
                new = inferred.get(val)
                if new is not None:
                    via = "hook_gen single inferred address"
            if new is not None:
                if in_ranges(site_abs, ranges, rstarts):
                    dead += 1  # inside our own (dead) copy of a redirected object
                    continue
                table.append(f"R {site:08x} {new:08x}")
                if via:
                    fnu = map_owner(site_abs, fn=True)
                    key = (f"{o_fn_of[fnu[0]][0]:#x} " if fnu and fnu[0] in o_fn_of else "") + (fnu[1] if fnu else "?")
                    k2 = (key, val, new, via)
                    paired_users[k2] = paired_users.get(k2, 0) + 1
                nrel += 1
                continue
            # not redirected: a reference from game-source code to game-source data?
            if not t_lo <= site_abs < t_hi or t_lo <= val < t_hi or not secs[".rdata"][0] <= val < secs[".data"][1]:
                continue
            fn = map_owner(site_abs, fn=True)
            if not fn or not fn[2].endswith(".cpp.obj") or fn[2].startswith("hookmain"):
                continue
            e = rent_at(val)
            if e and e[2] in HARMLESS:
                continue
            ms = map_owner(val)
            if e and e[3]:
                name = e[3]
            elif ms and ms[0] == val:
                name = ms[1]
            else:
                name = f"<unnamed {val - base:#x} after {ms[1] if ms else '?'}>"
            if ms and (":" in ms[2] or ms[2] in ("<linker-defined>",)) and not name.startswith("<unnamed"):
                continue  # CRT / library data
            if name.startswith("__real") or name.startswith("??_C@") or name.startswith("$SG"):
                continue  # literal constants: harmless duplicates
            is_vtable = "vftable" in name or name.startswith("??_7")
            if secs[".rdata"][0] <= val < secs[".rdata"][1] and not is_vtable:
                continue  # read-only constant (e.g. a unit's own g_pi): a harmless duplicate
            if private_vals.get(val) == fn[0]:
                continue  # (bug3) a static private to this function: its own copy is fine
            g = gaps[name]
            g["refs"] += 1
            g["obj"] = ms[2] if ms else "?"
            g["users"].add((fn[0], fn[1]))
            g["cat"] = classify(name)

    # References only from static initialisers ($E) touch nothing but our own copies.
    only_init = [k for k, g in gaps.items() if all(u[1].startswith("_$E") for u in g["users"])]
    for k in only_init:
        del gaps[k]
    # An implemented function that touches a gap is not hooked by default: it would read or write
    # its own private copy instead of the game's state.
    o_of_fn = {base + fe["rva"]: o for o, fe in fentries.items()}
    # An un-annotated vtable only breaks vtable-identity checks (its slots reach our functions,
    # which jump back to the original when disabled), so it is reported but does not block hooking.
    for name, g in gaps.items():
        if g["cat"].startswith("vtable"):
            continue
        for ua, un in g["users"]:
            o = o_of_fn.get(ua)
            if o is not None and fentries[o]["why"] is None:
                fentries[o]["why"] = f"uses un-redirected data {name}"

    nf = defaultdict(int)
    not_hookable = []
    pcs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for orig, fe in sorted(fentries.items()):
        hookable = 0 if fe["why"] else 1
        nf["implemented, hookable" if hookable else "implemented, not hookable"] += 1
        if fe["why"]:
            not_hookable.append(f"  {orig:#x} {fe['unit']} {fe['name']}: {fe['why']}")
        pl = prologue_len(pcs, bytes(mem[fe["rva"]:fe["rva"] + fe["size"]]), base + fe["rva"]) if hookable else 0
        if hookable:
            nf["hookable, every entry counted (prologue relocatable)" if pl else
               "hookable, only entries via the original address counted"] += 1
        table.append(f"F {orig:08x} {fe['rva']:08x} {hookable} {room(fe['rva'], fe['size']):x} {pl:x} {fe['unit']} {fe['name']}")

    Path(args.out).write_text("\n".join(table) + "\n")

    # ---------------- self-check ----------------
    seen = set()
    for line in table:
        p = line.split()
        if p[0] in ("F", "S", "C"):
            o, r = int(p[1], 16), int(p[2], 16)
            if not t_lo <= base + r < t_hi:
                errors.append(f"{line}: our address not in the DLL .text")
            if harness_code(base + r):
                errors.append(f"{line}: patches the harness runtime (DLL entry point / hookmain.cpp)")
            if not otext_lo <= o < otext_hi:
                errors.append(f"{line}: original address not in the game .text")
            if p[0] == "F" and p[3] == "1":
                if o in seen:
                    errors.append(f"{line}: original hooked twice")
                seen.add(o)
                if starts.get(o, 0) < 5:
                    errors.append(f"{line}: hook target not a >=5-byte function start")
        elif p[0] == "R":
            site, v = int(p[1], 16), int(p[2], 16)
            if not any(lo <= base + site < hi for lo, hi in secs.values()):
                errors.append(f"{line}: site outside the DLL image")
            if not obase <= v < osecs[".rsrc"][0]:
                errors.append(f"{line}: new value outside the game image")

    out = [f"lr2hook table: {len(table)} lines, dll timestamp {stamp:08x}, base {base:#x}"]
    out += [f"functions: {k}: {v}" for k, v in sorted(nf.items())]
    out.append(f"functions: stub/library/crt matched by reccmp (ours -> orig): {nstub}")
    out.append(f"crt functions unified with the game's by name: {crt_n}")
    out += [f"redirect ranges: {k}: {v}" for k, v in sorted(src_count.items())]
    out.append(f"bodies under 5 bytes given the alignment padding for their jmp back: {len(n_room)}")
    out.append(f"redirect ranges: inferred by operand pairing: {n_inferred_ranges}; single inferred addresses: {len(inferred)}")
    out.append(f"functions with inconsistent operand pairing (their writable values not redirected): "
               f"{len(bad_fns)}: {', '.join(hex(f) for f in sorted(bad_fns))}; single pairs dropped: "
               f"{sum(1 for f in bad_vals.values() if f not in bad_fns)}")
    out.append(f"references redirected: {nrel} (plus {dead} inside dead copies, left alone); "
               f"{n_past_end} of them one-past-the-end loop bounds")
    out.append(f"source gaps (un-redirected game data used by our code): {len(gaps)}; "
               f"{len(only_init)} more only touched by our static initialisers (harmless)")
    out.append(f"annotated functions that are CRT dynamic initialisers in the original (not hooked, source bugs): "
               f"{len(init_annotated)}")
    out.append(f"self-check errors: {len(errors)}")
    out += ["  " + e for e in errors]
    out.append(f"\nSOURCE GAPS ({len(gaps)}): our code uses its own copy; if the game also uses the object it needs a "
               "GLOBAL / VTABLE annotation (function-local statics: move to file scope or accept the operand pairing)")
    for name, g in sorted(gaps.items(), key=lambda kv: (kv[1]["cat"], kv[1]["obj"], kv[0])):
        us = sorted(f"{r2o[a]:#x}" if a in r2o else n for a, n in g["users"])
        out.append(f"  [{g['cat']}] {g['obj']}: {name} ({g['refs']} refs; used by {', '.join(us[:5])}"
                   f"{' ...' if len(us) > 5 else ''})")
    out.append(f"\nFUNCTION annotations on CRT dynamic initialisers of the original ({len(init_annotated)}): the "
               "original at that address is the compiler-generated `$E` initialiser of a global (constructor "
               "inlined, absolute this); annotate nothing there and let our global's initialiser do it")
    out += init_annotated
    out.append(f"\nannotations not paired with anything in the DLL ({len(unpaired)}):")
    out += unpaired
    out.append(f"\nimplemented but not hookable ({len(not_hookable)}):")
    out += not_hookable
    out.append(f"\noperand-pairing conflicts, not used ({len(conflicts)}):")
    out += conflicts
    out.append(f"\nredirects relying on an operand-paired (not PDB-named) object, for review ({len(paired_users)} "
               f"function/value pairs, {sum(paired_users.values())} sites): function, our value -> original, basis")
    out += [f"  {k[0]}: {k[1]:#x} -> {k[2]:#x} ({k[3]}{', x%d' % n if n > 1 else ''})" for k, n in sorted(paired_users.items())]
    out.append(f"\nredirections inferred by operand pairing:")
    out += [f"  {r[3]} {r[0]:#x}-{r[1]:#x} -> {r[2]:#x}" for r in ranges if r[4] == "operand-pairing"]
    out += [f"  {ov:#x} -> {tv:#x} (functions {', '.join(hex(f) for f in sorted(obs_fn[ov]))})" for ov, tv in sorted(inferred.items())]
    out += report
    out.append(f"\nLIBCMT functions in the DLL with no exact game counterpart ({len(crt_missing)}): they use our own"
               " CRT state (fine if pure; a problem if called with game heap blocks or FILE*s)")
    out += ["  " + c for c in sorted(crt_missing)]
    Path(args.report).write_text("\n".join(out) + "\n")
    print("\n".join(out[:12 + len(errors)]))
    print(f"full report: {args.report}")
    print(f"timing: hook_gen reccmp {t_reccmp:.1f} s, analysis {time.time() - t_start - t_reccmp:.1f} s")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
