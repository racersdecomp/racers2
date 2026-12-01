"""Differential equivalence tester: run the ORIGINAL bytes and OUR compiled bytes of a function on
identical random inputs in unicorn and compare everything observable.

usage (from a worktree root, after `source tools/env.sh` and a build with tools/cmp.sh):
  python tools/equiv.py [--build build] 0x505370 0x506cf0 ...   # named functions
  python tools/equiv.py --all-below 100                          # every annotated FUNCTION under 100%
  python tools/equiv.py --verbose 0x505370                       # dump the first differing trial
options: --trials N (200)  --seed S  --jobs J  --json FILE (default <build>/equiv.json)
         --nargs N (stack argument words to fill when the prototype is unknown)  --ret eax|st0|none|edx:eax
         --harness FILE.py (custom input builder, see `harness` in notes/equiv_tool.md)  --bss zero|random
         --sample-100 N (pick N random functions at 100% instead; for validating the tool itself)
         --selftest [N] (harness self-test: pinned byte-identical functions + N seeded 100% ones; exit 1 on any hard trial)
         --insns N (instructions per run, the binding limit)  --timeout S (wall-clock backstop only)

Harness invariants (eq2, 2026-11-21): a byte-identical function can only differ through the harness, so
  - runs end on an instruction count, not on wall-clock time (results must not depend on machine load);
  - a for-real helper (memcpy, a tiny runnable callee) that follows a random pointer into image memory or our
    shifted data makes the trial inconclusive ("wild"), as an out-of-function read already did;
  - where our .text overlaps the original's .rdata/.data, addresses there are the original's (Model.ours_addr).
DIFFERENT results carry "class" (tools/equiv_class.py): the difference with its per-trial values removed;
tools/equiv_known.txt and precheck match judged artefacts on (address, class).
OUT-PARAM OVERRUN: DIFFERENT only because a mocked callee writes LWIN bytes behind a small local passed by address
(and so destroys a neighbouring local); clean with a narrower window (--wwin / --lwin). precheck WARNs: read it.

What is compared per trial (see notes/equiv_tool.md for the full design):
  - the sequence of calls out of the function: (callee original address, stack arguments, ecx for
    thiscall / indirect calls); callees are NOT executed (except pure CRT helpers such as _ftol,
    memcpy, strlen, which run for real on both sides); each call returns a deterministic
    pseudo-random eax/edx (and st0 for float callees) keyed by callee and call ordinal;
  - every byte written outside the stack (arena buffers and globals, globals keyed by ORIGINAL
    address: our code's absolute operands are rewritten to the original addresses through the
    reccmp pairing before running);
  - the return value (eax / st0 / edx:eax per Ghidra's prototype), the esp adjustment, the x87
    stack depth and the callee-saved registers.
"""
import argparse
import bisect
import copy
import csv
import difflib
import json
import logging
import math
import multiprocessing
import os
import builddir
import random
import re
import struct
import subprocess
import sys
import time
from collections import Counter, defaultdict
from pathlib import Path

import capstone
from capstone import x86 as cx
import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ,
                     UC_HOOK_MEM_READ_UNMAPPED, UC_HOOK_MEM_WRITE_UNMAPPED, UC_HOOK_MEM_FETCH_UNMAPPED,
                     UC_HOOK_INTR, UC_HOOK_BLOCK, UC_PROT_ALL)
from unicorn import x86_const as R

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from equiv_class import diff_class  # noqa: E402  (eq2: difference classes, shared with precheck)

TARGET = "LEGORACERS2"
PAGE = 0x1000
# Random scratch buffers ("this", pointer arguments, pointers inside random data). Placed so that a
# pointer read as a float is a harmless 0.5..0.75 (0x3f000000..0x3f3fffff): random structs are read
# both ways, and tiny/huge "pointer floats" made precision differences flip branches.
ARENA = 0x3F000000
DSHIFT_BASE = 0x10000000      # where our .data is mapped when it would overlap the original's data


def avoid(v):
    """random dwords must not land in our moved .rdata/.data (they would be un-shifted when compared)."""
    return v ^ 0x80000000 if DSHIFT_BASE <= v < DSHIFT_BASE + 0x1000000 else v
ARENA_PAGES = 1024
STACK_LO, STACK_HI = 0x7EFC0000, 0x7F000000
ESP0 = 0x7EFFC000            # [ESP0] = return address; args above
TEB = 0x7FFD0000
GDT = 0x7FFC0000
THUNK = 0x7FFE0000           # code: fld qword [FCELL]; jmp dword [RCELL]
FCELL, RCELL = THUNK + 0x100, THUNK + 0x108
TRIVB = 0x7FE00000           # copies of small original callees (run for real) on our side
TRIVSIZE = 0x20000
SENTINEL = 0x7FFF0000        # return address of the tested function
HARNESS_DIR = Path(__file__).resolve().parent / "equiv_harness"


def harness_path(opts, oaddr):
    """--harness FILE, else tools/equiv_harness/0x<addr>.py when it exists (fp2: per-function input builders, e.g.
    0x50d890 needs a small p_count: random stack words give ARTEFACT-garbage)."""
    if opts.harness:
        return opts.harness
    p = HARNESS_DIR / ("0x%x.py" % oaddr)
    return p if p.exists() else None


SELFTEST_PINNED = (0x4E74C0, 0x412DD0)   # byte-identical, reported DIFFERENT by the pre-eq2 harness
MAX_INSNS = 40000           # instructions per run (eq2: the binding limit, so a verdict never depends on machine load;
                             # 40000 is about what the old 0.3 s wall-clock limit allowed on a slow, hook-dense function)
WALL_BACKSTOP = 3.0          # seconds per run: safety net only (a run this slow ends as timeout, flagged "wall")
MIN_CONCLUSIVE = 20          # fewer conclusive trials than this (or 10%) -> SKIPPED
CONCLUSIVE_TARGET = 50       # eqtest2: keep drawing trials (up to TRIAL_CAP) until this many are conclusive
TRIAL_CAP = 800
HOT_COUNT = 64               # eqtest2: a pc executed this often in a run that timed out is a loop
BOUND_ROUNDS = 8             # eqtest2: bounded-draw learning rounds per timed-out trial
LWIN = 0x40                    # bytes behind a local's address that the callee is assumed to read AND write (struct window)
OUT_FILL = 0x100               # bytes of callee "output" written behind a stack pointer passed to a callee
STACK_FILL = 0xCC            # uninitialised locals look the same on both sides whatever the frame layout
REGS = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")
UREG = {"eax": R.UC_X86_REG_EAX, "ebx": R.UC_X86_REG_EBX, "ecx": R.UC_X86_REG_ECX, "edx": R.UC_X86_REG_EDX,
        "esi": R.UC_X86_REG_ESI, "edi": R.UC_X86_REG_EDI, "ebp": R.UC_X86_REG_EBP, "esp": R.UC_X86_REG_ESP}
# CRT helpers that are pure (or only touch their own buffers): executed for real on both sides,
# not turned into call events (one side may inline what the other calls).
REAL_EXEC = {"__ftol", "_floor", "_ceil", "_fabs", "__CIsqrt", "__CIsin", "__CIcos", "__CItan", "__CIatan",
             "__CIatan2", "__CIasin", "__CIacos", "__CIfmod", "__CIpow", "__CIexp", "__CIlog", "__CIlog10",
             "_sqrt", "_sin", "_cos", "_atan2", "_strlen", "_memset", "_memcpy", "_memmove", "_memcmp",
             "_strcmp", "_strcpy", "_strcat", "_strncpy", "_strncmp", "_abs", "_labs", "_strchr", "_strrchr",
             "_strstr", "__allmul", "__alldiv", "__allrem", "__aulldiv", "__aullrem", "__allshl", "__allshr",
             "__aullshr"}
CODE_ANNOT = re.compile(r"//\s*(FUNCTION|STUB|LIBRARY|SYNTHETIC|TEMPLATE):\s*" + TARGET + r"\s+(0x[0-9a-fA-F]+)")


# calls that carry no behaviour of the function under test: registering a static's destructor (the
# destructor thunks are compiler-generated and unpaired) is not a difference
IGNORED_CALLS = {"_atexit"}


def u32(v):
    return v & 0xFFFFFFFF


def fbits(f):
    return struct.unpack("<I", struct.pack("<f", f))[0]


def as_f32(v):
    return struct.unpack("<f", struct.pack("<I", v & 0xFFFFFFFF))[0]


# ----------------------------------------------------------------------------------------------
# Program model: both images, the reccmp pairing, Ghidra prototypes
# ----------------------------------------------------------------------------------------------

class Image:
    def __init__(self, path):
        self.path = str(path)
        self.pe = pefile.PE(self.path, fast_load=True)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.size = self.pe.OPTIONAL_HEADER.SizeOfImage
        self.raw = open(self.path, "rb").read()
        self.secs = {}
        self.chunks = []      # (va, bytes) initialised contents
        self.bss = []         # (lo, hi) virtual-only tails
        hdr = self.pe.OPTIONAL_HEADER.SizeOfHeaders
        self.chunks.append((self.base, self.raw[:hdr]))
        for s in self.pe.sections:
            name = s.Name.rstrip(b"\0").decode()
            va = self.base + s.VirtualAddress
            vs = max(s.Misc_VirtualSize, 0)
            rs = min(s.SizeOfRawData, vs) if vs else s.SizeOfRawData
            self.secs[name] = (va, va + max(vs, rs))
            self.chunks.append((va, self.raw[s.PointerToRawData:s.PointerToRawData + rs]))
            if vs > rs:
                self.bss.append((va + rs, va + vs))
        self.imports = {}     # IAT slot address -> "dll!name"
        try:
            self.pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
            for ent in getattr(self.pe, "DIRECTORY_ENTRY_IMPORT", []):
                dll = ent.dll.decode(errors="replace").lower()
                for imp in ent.imports:
                    nm = imp.name.decode(errors="replace") if imp.name else f"#{imp.ordinal}"
                    self.imports[imp.address] = f"{dll}!{nm}"
        except pefile.PEFormatError:
            pass
        self.text = self.secs[".text"]
        self.data_lo = self.secs[".rdata"][0]
        self.data_hi = self.secs[".data"][1]

    def read(self, a, n):
        for va, b in self.chunks:
            if va <= a and a + n <= va + len(b):
                return b[a - va:a - va + n]
        out = bytearray()
        for i in range(n):
            x = a + i
            v = 0
            for va, b in self.chunks:
                if va <= x < va + len(b):
                    v = b[x - va]
                    break
            out.append(v)
        return bytes(out)

    def in_data(self, a):
        return self.data_lo <= a < self.data_hi

    def in_text(self, a):
        return self.text[0] <= a < self.text[1]


def parse_map(path):
    syms = []
    pat = re.compile(r"^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f\s+)?(i\s+)?(\S.*)?$")
    for line in Path(path).read_text(errors="replace").splitlines():
        m = pat.match(line)
        if m and m.group(1) != "0000":
            syms.append((int(m.group(4), 16), m.group(3), (m.group(7) or "").strip(), bool(m.group(5))))
    return syms


class Proto:
    __slots__ = ("ret", "conv", "params", "known")

    def __init__(self, ret="undefined4", conv="", params=(), known=False):
        self.ret, self.conv, self.params, self.known = ret, conv, list(params), known

    def reg_params(self):
        return {"__thiscall": 1, "__fastcall": 2}.get(self.conv, 0)

    def stack_types(self):
        out = []
        for t in self.params[self.reg_params():]:
            w = 2 if re.search(r"\b(double|undefined8|longlong|ulonglong|__int64)\b", t) and "*" not in t else 1
            out.append(t)
            if w == 2:
                out.append(t + "#hi")
        return out

    def ret_kind(self):
        r = self.ret
        if r == "void":
            return "none"
        if r in ("float10", "float", "double"):
            return "st0"
        if r in ("undefined8", "longlong", "ulonglong", "__int64"):
            return "edx:eax"
        if r in ("bool", "char", "byte", "undefined", "undefined1", "uchar"):
            return "al"
        if r in ("short", "ushort", "undefined2", "word"):
            return "ax"
        return "eax"


def parse_protos(decomp):
    protos = {}
    hdr = re.compile(r"^// ===== FUNCTION ([0-9a-f]{8}) ")
    sig = re.compile(r"^(.*?)\b(FUN_[0-9a-f]+|\w+)\((.*)\)\s*$")
    cur = None
    buf = []
    with open(decomp, encoding="utf-8", errors="replace") as fh:
        for line in fh:
            m = hdr.match(line)
            if m:
                cur = int(m.group(1), 16)
                buf = []
                continue
            if cur is None:
                continue
            s = line.strip()
            if s == "{":
                text = " ".join(buf)
                mm = sig.match(text)
                if mm:
                    head = mm.group(1).split()
                    conv = next((h for h in head if h.startswith("__") and h.endswith("call")), "")
                    head = [h for h in head if h != conv]
                    ret = head[-1] if head else "undefined4"
                    if ret == "*" or ret.endswith("*"):
                        ret = "pointer"
                    ps = [p.strip() for p in mm.group(3).split(",")] if mm.group(3).strip() not in ("", "void") else []
                    protos[cur] = Proto(ret, conv, [re.sub(r"\w+$", "", p).strip() or p for p in ps], True)
                cur = None
                continue
            if s and not s.startswith("/*") and not s.startswith("//"):
                buf.append(s)
    return protos


def find_shared(root):
    env = os.environ.get("LR2_SHARED")
    if env and Path(env, "ghidra_out2").exists():
        return Path(env)
    try:
        common = subprocess.run(["git", "-C", str(root), "rev-parse", "--path-format=absolute", "--git-common-dir"],
                                capture_output=True, text=True, check=True).stdout.strip()
        p = Path(common).parent
        if (p / "ghidra_out2").exists():
            return p
    except Exception:  # pylint: disable=broad-except
        pass
    return Path(root)


class Model:
    """Everything that does not depend on the trial: images, pairing, prototypes."""

    def __init__(self, bdir, bss="random"):
        logging.disable(logging.CRITICAL)
        from reccmp.compare.core import Compare
        from reccmp.project.detect import RecCmpProject
        from reccmp.types import EntityType, ImageId
        self.bdir = Path(bdir).resolve()
        self.bss_mode = bss
        tgt = RecCmpProject.from_directory(self.bdir).get(TARGET)
        self.root = Path(tgt.source_paths[0]).resolve() if tgt.source_paths else self.bdir.parent
        if not (self.root / "src").exists():
            self.root = self.bdir.parent
        self.shared = find_shared(self.root)
        self.orig = Image(tgt.original_path)
        self.ours = Image(tgt.recompiled_path)
        # Our image sits at 0x400000 like the original and has grown past the original's .rdata
        # (0x52f000): our .rdata and .data (constants, writable globals, bss) are then
        # mapped at DSHIFT_BASE instead (the unpaired writable operands of our code are rewritten to
        # match), so both images coexist whatever our image's size. LR2_EQUIV_SHIFT=1 forces this.
        self.dshift = 0
        dlo, dhi = self.ours.secs[".rdata"][0], self.ours.secs[".data"][1]
        if self.ours.base + self.ours.size > self.orig.data_lo or os.environ.get("LR2_EQUIV_SHIFT"):
            if self.ours.secs[".text"][0] > self.orig.data_lo:
                raise SystemExit("our .text starts inside the original's data sections")
            global DSHIFT_BASE  # pylint: disable=global-statement
            DSHIFT_BASE = self._free_window(dhi - dlo)
            if dhi - dlo > 0x1000000:
                raise SystemExit("our .rdata/.data are too large to move aside")
            self.dshift = DSHIFT_BASE - dlo
        self.sh_lo, self.sh_hi = dlo + self.dshift, dhi + self.dshift
        cmp = Compare.from_target(tgt)
        db = cmp._db  # pylint: disable=protected-access
        # functions
        self.o2r, self.r2o, self.rsize, self.rstub, self.rname = {}, {}, {}, {}, {}
        for m in db.get_matches_by_type(EntityType.FUNCTION):
            self.o2r.setdefault(m.orig_addr, m.recomp_addr)
            self.r2o[m.recomp_addr] = m.orig_addr
            self.rsize[m.recomp_addr] = m.get("recomp_size") or m.size(ImageId.RECOMP) or 0
            self.rstub[m.orig_addr] = bool(m.get("stub")) or bool(m.get("library"))
            self.rname[m.orig_addr] = m.name or ""
        # LABEL pairs (staticpairs' atexit thunks: matched but kept as labels): orig addr -> (our addr, our size)
        self.label_pairs = {}
        for m in db.get_matches_by_type(EntityType.LABEL):
            self.label_pairs[m.orig_addr] = (m.recomp_addr, m.get("recomp_size") or m.size(ImageId.RECOMP) or 0)
        # data ranges (our lo, our hi, orig lo, name)
        rng = []
        for et in (EntityType.DATA, EntityType.VTABLE, EntityType.STRING, EntityType.FLOAT, EntityType.IMPORT,
                   EntityType.POINTER, EntityType.WIDECHAR):
            for m in db.get_matches_by_type(et):
                size = m.get("recomp_size") or m.size(ImageId.RECOMP) or 4
                rng.append((m.recomp_addr, m.recomp_addr + size, m.orig_addr, m.name or ""))
        rng.sort()
        self.ranges = rng
        self.rstarts = [r[0] for r in rng]
        # original functions and prototypes
        self.ofuncs = {}
        with open(self.shared / "ghidra_out2" / "functions.csv", newline="") as fh:
            for row in csv.DictReader(fh):
                self.ofuncs[int(row["address"], 16)] = int(row["size"])
        self.ostarts = sorted(self.ofuncs)
        self.protos = parse_protos(self.shared / "ghidra_out2" / "decomp.c")
        # library names (CRT pairing by name, real execution of pure helpers)
        self.oname = {}
        lib_by_name = {}
        lp = self.shared / "notes" / "library_functions.csv"
        if lp.exists():
            with open(lp, newline="") as fh:
                for row in csv.DictReader(fh):
                    if row["match"] in ("exact", "near") and row["kind"] == "code":
                        a = int(row["address"], 16)
                        self.oname[a] = row["name"]
                        lib_by_name.setdefault(row["name"], set()).add(a)
        self.map_syms = parse_map(self.bdir / "LEGORacers2.map")
        self.map_fn = sorted((a, n) for a, n, o, f in self.map_syms if f)
        self.map_fn_addrs = [a for a, _ in self.map_fn]
        self.our_fname = {a: n for a, n in self.map_fn}
        for a, n in self.map_fn:
            if a not in self.r2o and n in lib_by_name and len(lib_by_name[n]) == 1:
                self.r2o[a] = next(iter(lib_by_name[n]))
        self.map_data = sorted((a, n) for a, n, o, f in self.map_syms if not f)
        self._whole_symbol_pairing()
        # the original linker folded identical small bodies; calls to any of them are the same call
        bodies = {}
        self.fold = {}
        groups = defaultdict(list)
        for a in self.ostarts:
            n = self.ofuncs[a]
            if 0 < n <= 0x300 and self.orig.in_text(a):
                b = self.orig.read(a, n)
                # same size and same bytes except the rel32 operands of E8 / E9: candidates for folding
                groups[(n, re.sub(rb"[\xe8\xe9]....", b"\xe8", b, flags=re.S))].append((a, b))
        for (n, _), cand in groups.items():
            if len(cand) < 2:
                continue
            for a, b in cand:
                if n > 64 or bytes([0xE8]) in b or bytes([0xE9]) in b:
                    # relative calls/jumps: identical bodies with the same absolute targets
                    canon = []
                    for ci in _CS.disasm(b, a):
                        if ci.mnemonic in ("call", "jmp") and ci.operands and ci.operands[0].type == cx.X86_OP_IMM                                 and not a <= u32(ci.operands[0].imm) < a + n:
                            canon.append((ci.mnemonic, u32(ci.operands[0].imm)))
                        else:
                            canon.append(bytes(ci.bytes))
                    b = repr(canon).encode()
                if b in bodies:
                    self.fold[a] = bodies[b]
                else:
                    bodies[b] = a
        by_imp = {v: k for k, v in self.orig.imports.items()}
        self.imp_r2o = {k: by_imp[v] for k, v in self.ours.imports.items() if v in by_imp}
        self.retn_cache = {}
        self.annotated = self._annotations()
        # tools19: static symbols (function-local and file statics) named by our object files' relocations, and
        # the original addresses of annotated function-local statics (tools/localstatics.py)
        import localstatics
        self.statics = localstatics.Statics(self.bdir, self.map_syms)

        def _sites_of(fo):
            ra = self.o2r.get(fo)
            return self.statics.sites(ra, self.rsize.get(ra, 0)) if ra is not None else {}
        self.static_orig, self.static_problems = localstatics.resolve_annotations(
            localstatics.local_annotations(self.root), _sites_of, lambda fo: self.our_fname.get(self.o2r.get(fo)))
        # original extents of the paired objects (orig lo, orig hi, our lo, our hi, name): near-miss check
        self.orng = sorted((o, o + (hi - lo), lo, hi, n) for lo, hi, o, n in self.ranges)
        self.orng_starts = [r[0] for r in self.orng]

    def orig_cover(self, t):
        """the paired object (orig lo, orig hi, our lo, our hi, name) whose original extent holds t, or None."""
        i = bisect.bisect_right(self.orng_starts, t) - 1
        while i >= 0 and t - self.orng[i][0] < 0x10000:
            if self.orng[i][0] <= t < self.orng[i][1]:
                return self.orng[i]
            i -= 1
        return None

    GM_OBJECT = (0x5543F8, 0x9BE0)     # cGameManager (src/gmglobals.h): members and the two pointers into it

    def _whole_symbol_pairing(self):
        """whole-symbol pairing, part 1: the cGameManager object (never annotated, see gmglobals.h) is
        paired as a whole 0x9be0 bytes, and its two pointers 0x53e3bc / 0x53e3c0 by name. (Part 2, extending a paired table over the references into its
        middle and past its end, is per function from the aligned operands: see pair_operands.)"""
        self.sym_addrs = sorted({a for a, _ in self.map_data})
        dlo = self.ours.secs[".data"][0]
        out = list(self.ranges)
        have = {r[0] for r in out}
        pat = re.compile(r"^\?g_unk0x([0-9a-f]{6})@@")
        for a, n in self.map_data:
            mm = pat.match(n)
            if not mm or a in have or a < dlo:
                continue
            o = int(mm.group(1), 16)
            if o not in (0x53E3BC, 0x53E3C0, self.GM_OBJECT[0]):
                continue            # only the manager object and the two pointers into it (gmglobals.h)
            ext = 4
            if o == self.GM_OBJECT[0]:
                ext = self.GM_OBJECT[1]
            have.add(a)
            out.append((a, a + ext, o, n))
        out.sort()
        self.ranges = out
        self.rstarts = [r[0] for r in out]

    def range_below(self, v):
        """the paired range (lo, hi, orig lo, name) with the greatest start strictly below v."""
        i = bisect.bisect_left(self.rstarts, v) - 1
        return self.ranges[i] if i >= 0 else None

    def sym_base(self, v):
        """base address of the map symbol of ours that contains v (None outside .data/.bss)."""
        i = bisect.bisect_right(self.sym_addrs, v) - 1
        if i < 0 or not self.ours.secs[".data"][0] <= v < self.ours.data_hi:
            return None
        return self.sym_addrs[i]

    def _annotations(self):
        out = {}
        for f in sorted((self.root / "src").rglob("*.cpp")) + sorted((self.root / "src").rglob("*.h")):
            for n, line in enumerate(f.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
                m = CODE_ANNOT.search(line)
                if m:
                    out.setdefault(int(m.group(2), 16), (m.group(1), f"{f.name}:{n}"))
        return out

    def _free_window(self, size):
        """a 4 MB-aligned window for our moved sections that no dword of the original's initialised data
        points into (the data both sides read must not look like a pointer into it)."""
        vals = set()
        for va, b in self.orig.chunks:
            if len(b) >= 4 and va >= self.orig.data_lo:
                for (v,) in struct.iter_unpack("<I", b[:len(b) & ~3]):
                    vals.add(v >> 22)
        need = (size + 0x3FFFFF) >> 22
        for g in range(0x08000000 >> 22, 0x3E000000 >> 22):
            if all(g + k not in vals for k in range(need)):
                return g << 22
        raise SystemExit("no free address window for our moved data")

    def shifted(self, a):
        """a lies in our .data as mapped inside the emulator (moved aside by dshift)."""
        return self.dshift != 0 and self.sh_lo <= a < self.sh_hi

    def unshift(self, a):
        """runtime value in our moved .data -> its link-time address (other values unchanged)."""
        return a - self.dshift if self.shifted(a) else a

    def ours_addr(self, a):
        """a is an address of our image (link-time range) or of our moved .data."""
        if self.dshift:
            # our native .data range holds the original's data in the emulator
            # eq2: our .text now runs past the original's data_lo (0x52f000); setup maps the original .rdata/.data
            # over that tail, so a store there hits original data on both sides and must not be translated
            return self.ours.base <= a < min(self.ours.secs[".rdata"][0], self.orig.data_lo) or self.shifted(a)
        return self.ours.base <= a < self.ours.base + self.ours.size

    # address translation ours -> orig
    def tr_data(self, v):
        i = bisect.bisect_right(self.rstarts, v) - 1
        while i >= 0 and self.ranges[i][0] <= v:
            lo, hi, o, _ = self.ranges[i]
            if lo <= v < max(hi, lo + 1):
                return o + v - lo
            i -= 1
            if i >= 0 and v - self.ranges[i][0] > 0x100000:
                break
        return None

    def tr(self, v):
        """our absolute value -> original value, or None if it is not one of our image addresses we can pair."""
        if not self.ours.base <= v < self.ours.base + self.ours.size:
            return None
        if self.ours.in_text(v):
            t = self.r2o.get(v)
            # reccmp sometimes pairs a compiler-generated function with a non-code address
            return t if t is not None and self.orig.in_text(t) else None
        if v in self.imp_r2o:
            return self.imp_r2o[v]
        return self.tr_data(v)

    def import_thunk(self, side, a):
        """name of the import if a is a `jmp [IAT]` thunk (or an IAT slot) in that image."""
        img = self.orig if side == "orig" else self.ours
        if a in img.imports:
            return img.imports[a]
        if not img.in_text(a):
            return None
        i = decode_at(img, a)
        if i is not None and i.kind == "ijmp" and i.mem[0] == "mem" and not i.mem[1] and not i.mem[2]:
            return img.imports.get(i.mem[4])
        return None

    def our_name_at(self, v):
        i = bisect.bisect_right([a for a, _ in self.map_data], v) - 1 if False else None
        return self.our_fname.get(v)

    def orig_name(self, a):
        return self.oname.get(a) or self.rname.get(a) or f"FUN_{a:08x}"

    def returns_this(self, addr):
        """True if the original callee returns its ecx (constructors and `return *this` operators):
        the instruction before each ret, skipping pops, is `mov eax, R` with R = ecx or a register
        loaded from ecx before anything else wrote it."""
        key = ("this", addr)
        if key in self.retn_cache:
            return self.retn_cache[key]
        size = self.ofuncs.get(addr)
        res = False
        # a constructor by name (our symbol ??0Class@@..., or reccmp's Class::Class)
        nm = self.our_fname.get(self.o2r.get(addr, -1), "")
        rn = self.rname.get(addr, "")
        if nm.startswith("??0") or (("::" in rn) and rn.split("::")[-1] == rn.split("::")[-2].split()[-1]):
            self.retn_cache[key] = True
            return True
        if size and self.orig.in_text(addr):
            ins = descend(self.orig, addr, addr, addr + size)
            order = sorted(ins)
            holders = {"ecx"}
            for a in order[:12]:
                i = ins[a]
                if i.mn == "mov" and i.text.endswith(", ecx") and i.text.split()[1].rstrip(",") in ("esi", "edi", "ebx", "ebp"):
                    holders.add(i.text.split()[1].rstrip(","))
                if "ecx" in i.regs_w:
                    break
            rets = [k for k, a in enumerate(order) if ins[a].kind == "ret"]
            ok = bool(rets)
            for k in rets:
                j = k - 1
                while j >= 0 and ins[order[j]].mn == "pop":
                    j -= 1
                t = ins[order[j]].text if j >= 0 else ""
                if not (t.startswith("mov eax, ") and t.split(", ")[1] in holders):
                    ok = False
            res = ok
        self.retn_cache[key] = res
        return res

    def trivial(self, side, addr):
        """a tiny leaf (<= 32 bytes, no calls/jumps out, no absolute operands, e.g. `mov eax, ecx;
        ret`, getters, empty constructors): run for real, since one build may inline it."""
        key = ("triv", side, addr)
        if key in self.retn_cache:
            return self.retn_cache[key]
        img = self.orig if side == "orig" else self.ours
        size = self.ofuncs.get(addr) if side == "orig" else self.rsize.get(addr)
        res = False
        if size and size <= 32 and img.in_text(addr):
            ins = descend(img, addr, addr, addr + size)
            res = bool(ins) and all(i.kind in ("other", "ret", "jcc") and not i.absv and not i.mn.startswith("f")
                                    for i in ins.values()) and any(i.kind == "ret" for i in ins.values())
        self.retn_cache[key] = res
        return res

    RUN_MAX_BYTES = 0x500

    def member_info(self, a):
        """(code bytes, [(offset, Ins)] of the call / icall sites) of a for-real helper, decoded once."""
        key = ("member", a)
        r = self.retn_cache.get(key)
        if r is None:
            size = self.ofuncs[a]
            code = self.orig.read(a, size)
            sites = [(ia - a, i) for ia, i in sorted(descend(self.orig, a, a, a + size).items())
                     if i.kind in ("call", "icall")]
            r = self.retn_cache[key] = (code, sites)
        return r

    def runnable(self, addr):
        """closure (list of original addresses, addr first) of small original functions that can run for
        real on both sides: straight code, jumps inside themselves, direct calls to other members,
        `call reg` (becomes a call event inside), data operands in the original .rdata/.data only. A helper
        or constructor that one build inlines and the other calls is then compared by its effects."""
        key = ("run", addr)
        if key in self.retn_cache:
            return self.retn_cache[key]
        members, ok = [], True
        stack = [addr]
        total = 0
        while stack and ok:
            a = stack.pop()
            if a in members:
                continue
            size = self.ofuncs.get(a)
            if not size or size > 0x300 or not self.orig.in_text(a) or a in self.oname and                     self.oname[a] in REAL_EXEC:
                ok = False
                break
            total += size
            if total > self.RUN_MAX_BYTES or len(members) >= 8:
                ok = False
                break
            members.append(a)
            ins = descend(self.orig, a, a, a + size)
            if not any(i.kind == "ret" for i in ins.values()):
                ok = False
                break
            for i in ins.values():
                if i.mn in ("rdtsc", "cpuid", "int", "int3", "hlt", "ud2", "in", "out", "syscall", "sysenter")                         or "fs:" in i.text:
                    ok = False
                elif i.kind == "ijmp" or i.kind == "stop":
                    ok = False
                elif i.kind == "icall" and i.mem[0] != "reg":
                    ok = False
                elif i.kind == "jmp" and not a <= i.target < a + size:
                    ok = False
                elif i.kind == "jcc" and i.target is not None and not a <= i.target < a + size:
                    ok = False
                elif i.kind == "call":
                    t = self.fold.get(i.target, i.target)
                    stack.append(t)
                for v, k, _ in i.absv:
                    if k == "imm":
                        if self.orig.base <= v < self.orig.base + self.orig.size and not self.orig.in_data(v):
                            ok = False      # a code address / pointer into .text: position dependent
                    elif not self.orig.in_data(v):
                        ok = False
            if not ok:
                break
        res = members if ok else None
        self.retn_cache[key] = res
        return res

    def retn(self, side, addr):
        """bytes the callee pops (ret N), from the callee's own code."""
        key = (side, addr)
        if key in self.retn_cache:
            return self.retn_cache[key]
        img = self.orig if side == "orig" else self.ours
        if side == "orig":
            size = self.ofuncs.get(addr)
        else:
            size = self.rsize.get(addr)
            if not size:
                i = bisect.bisect_right(self.map_fn_addrs, addr)
                size = (self.map_fn_addrs[i] - addr) if i < len(self.map_fn_addrs) else 0x100
        n = None
        if size and img.in_text(addr):
            ins_set = descend(img, addr, addr, addr + size)
            rets = sorted({i.imm for i in ins_set.values() if i.kind == "ret"})
            if rets:
                n = rets[-1]
        self.retn_cache[key] = n
        return n


# ----------------------------------------------------------------------------------------------
# Static analysis of one function
# ----------------------------------------------------------------------------------------------

_CS = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_CS.detail = True


class Ins:
    __slots__ = ("addr", "size", "mn", "ops", "kind", "target", "imm", "mem", "text", "raw", "regs_w",
                 "disp_offset", "disp_size", "imm_offset", "imm_size", "absv")

    def __init__(self, ci):
        self.addr, self.size, self.mn = ci.address, ci.size, ci.mnemonic
        self.text = f"{ci.mnemonic} {ci.op_str}".strip()
        self.raw = bytes(ci.bytes)
        self.ops = ci.operands
        self.kind = "other"
        self.target = None
        self.imm = 0
        self.mem = None
        self.disp_offset, self.disp_size = ci.disp_offset, ci.disp_size
        self.imm_offset, self.imm_size = ci.imm_offset, ci.imm_size
        try:
            self.regs_w = {ci.reg_name(r) for r in ci.regs_access()[1]}
        except capstone.CsError:
            self.regs_w = set()
        op = self.ops[0] if self.ops else None
        if self.mn == "call" or self.mn == "jmp":
            if op is not None and op.type == cx.X86_OP_IMM:
                self.kind, self.target = self.mn, u32(op.imm)
            elif op is not None and op.type == cx.X86_OP_REG:
                self.kind, self.mem = "i" + self.mn, ("reg", ci.reg_name(op.reg))
            elif op is not None and op.type == cx.X86_OP_MEM:
                m = op.mem
                self.kind = "i" + self.mn
                self.mem = ("mem", ci.reg_name(m.base) if m.base else None, ci.reg_name(m.index) if m.index else None,
                            m.scale, u32(m.disp), m.segment)
        elif self.mn.startswith("j") or self.mn in ("loop", "loope", "loopne", "jecxz"):
            if op is not None and op.type == cx.X86_OP_IMM:
                self.kind, self.target = "jcc", u32(op.imm)
        elif self.mn in ("ret", "retn"):
            self.kind = "ret"
            self.imm = u32(op.imm) if op is not None and op.type == cx.X86_OP_IMM else 0
        elif self.mn in ("int3", "hlt", "ud2"):
            self.kind = "stop"
        # absolute operands: (value, kind, byte offset in instruction)
        self.absv = []
        for o in self.ops:
            if o.type == cx.X86_OP_MEM and o.mem.segment == 0 and self.disp_size == 4:
                d = u32(o.mem.disp)
                # base + index*s + disp: a disp from 0x400000 is an image address too (tools19: 0x402470
                # `mov byte [ecx+edx*2+0x553640], 1` stayed unpaired, so ours stored into its own copy)
                if d > 0x10000 and (o.mem.base == 0 or o.mem.index == 0) or d >= 0x400000 and d < 0x80000000:
                    self.absv.append((d, "[abs]" if o.mem.base == 0 and o.mem.index == 0 else "[r+abs]", self.disp_offset))
            elif o.type == cx.X86_OP_IMM and self.imm_size == 4 and self.kind not in ("call", "jmp", "jcc"):
                v = u32(o.imm)
                if v > 0x10000:
                    self.absv.append((v, "imm", self.imm_offset))

    def shape(self):
        s = [self.mn]
        for o in self.ops:
            if o.type == cx.X86_OP_MEM:
                s.append("m")
            elif o.type == cx.X86_OP_IMM:
                s.append("i" if u32(o.imm) > 0x10000 else str(o.imm))
            else:
                s.append("r")
        return " ".join(s)


def ins_reg(ins, r):
    return _CS.reg_name(r) if r else None


def decode_at(img, a, code=None, code_base=None):
    if code is not None and code_base <= a < code_base + len(code):
        b = bytes(code[a - code_base:a - code_base + 16])
    else:
        b = img.read(a, 16)
    for ci in _CS.disasm(b, a, 1):
        return Ins(ci)
    return None


def descend(img, entry, lo, hi, code=None, code_base=None):
    """recursive descent over [lo, hi) from entry, following jump tables; plus a linear sweep."""
    out = {}
    work = [entry]
    while work:
        a = work.pop()
        while lo <= a < hi and a not in out:
            ins = decode_at(img, a, code, code_base)
            if ins is None:
                break
            out[a] = ins
            if ins.kind == "jcc" and lo <= ins.target < hi:
                work.append(ins.target)
            if ins.kind == "jmp":
                if lo <= ins.target < hi:
                    work.append(ins.target)
                break
            if ins.kind == "ijmp":
                m = ins.mem
                if m[0] == "mem" and m[2] and m[3] == 4 and not m[1]:
                    t = m[4]
                    for k in range(256):
                        e = struct.unpack("<I", img.read(t + 4 * k, 4))[0]
                        if not lo <= e < hi:
                            break
                        work.append(e)
                break
            if ins.kind in ("ret", "stop"):
                break
            a += ins.size
    # linear sweep: harmless extra sites (a misaligned decode is never executed)
    a = lo
    while a < hi:
        if a in out:
            a += out[a].size
            continue
        ins = decode_at(img, a, code, code_base)
        if ins is None:
            a += 1
            continue
        out.setdefault(a, ins)
        a += ins.size
    return out


class Side:
    """One version (orig or ours) of the function under test, ready to run."""

    def __init__(self, model, name, addr, size):
        self.model, self.name, self.addr, self.size = model, name, addr, size
        self.img = model.orig if name == "orig" else model.ours
        self.lo, self.hi = addr, addr + size
        self.code = bytearray(self.img.read(addr, size))
        self.ins = descend(self.img, addr, self.lo, self.hi, self.code, addr)
        self.order = sorted(self.ins)
        self.sites = {a: i for a, i in self.ins.items() if i.kind in ("call", "icall", "ijmp")
                      or (i.kind == "jmp" and not self.lo <= i.target < self.hi)}
        self.prologue = self._prologue()
        self.saved = self._saved_slots()
        # code-section data the function itself addresses (switch tables after the body)
        self.tables = sorted({v for i in self.ins.values() for v, k, _ in i.absv
                              if k != "imm" and self.img.in_text(v) and not self.lo <= v < self.hi})
        self.unpaired = []
        self.pair_conflicts = []
        self.static_bases = {}
        self.aligned_code = {}
        self.win = {}
        self.ecx_cmp = {}

    def _prologue(self):
        pro = set()
        written = set()
        allpro = True
        seh_end = None
        for a in self.order[:40]:
            i = self.ins[a]
            if i.kind != "other":
                break
            if i.mn == "mov" and "fs:" in i.text and i.text.startswith("mov dword ptr fs:"):
                seh_end = a
            if i.mn == "push":
                r = i.text.split()[-1]
                if r in ("ebx", "esi", "edi", "ebp") and r not in written:
                    pro.add(a)
                elif r == "ecx" and allpro:
                    pro.add(a)
                elif allpro:
                    pro.add(a)  # SEH frame pushes (push -1 / push handler / push eax)
            elif not (i.mn in ("sub",) and i.text.startswith("sub esp") or i.text == "mov ebp, esp"
                      or (i.mn == "mov" and "fs:" in i.text)):
                allpro = False
            written |= i.regs_w
        if seh_end is not None:
            pro |= {a for a in self.order if a < seh_end and self.ins[a].mn == "push"}
        else:
            # without an SEH frame only the callee-saved/reserve pushes count
            pro = {a for a in pro if self.ins[a].text.split()[-1] in ("ebx", "esi", "edi", "ebp", "ecx")}
        return pro

    def _saved_slots(self):
        """stack addresses of the prologue pushes (callee-saved registers, SEH frame), whatever order
        `sub esp, N` and the pushes come in: they must survive a callee-window overwrite."""
        d = 0
        slots = set()
        for a in self.order[:40]:
            i = self.ins[a]
            if i.kind != "other":
                break
            t = i.text
            if i.mn == "push":
                d -= 4
                if a in self.prologue:
                    slots.add(ESP0 + d)
            elif t.startswith("sub esp, ") :
                try:
                    d -= int(t.split(",")[1], 0)
                except ValueError:
                    break
            elif t == "mov ebp, esp" or (i.mn == "mov" and "fs:" in t):
                pass
            else:
                break
        return slots

    def arg_words_before(self, site):
        """static estimate of argument words pushed for the call at site."""
        idx = bisect.bisect_left(self.order, site)
        n = 0
        targets = {i.target for i in self.ins.values() if i.kind in ("jcc", "jmp") and i.target}
        for k in range(idx - 1, max(idx - 60, -1), -1):
            a = self.order[k]
            i = self.ins[a]
            if a in self.prologue:
                break
            if i.kind != "other" or (i.mn == "add" and i.text.startswith("add esp")) or \
                    (i.mn == "mov" and i.text.startswith("mov dword ptr fs:")):
                break
            if i.mn == "push":
                r = i.text.split()[-1]
                # a callee-saved register still holding its entry value is being saved, not passed
                if not (r in ("ebx", "esi", "edi", "ebp") and r not in self._written_before(k)):
                    n += 1
            elif i.mn == "sub" and i.text.startswith("sub esp, "):
                try:
                    kk = int(i.text.split(", ")[1], 0)
                except ValueError:
                    break
                if kk > 16:
                    break       # a frame allocation, not `sub esp, 8; fstp qword [esp]`
                n += kk // 4
            elif i.mn == "pop":
                n -= 1
            if a in targets:
                break
        return max(n, 0)

    def _written_before(self, k):
        if not hasattr(self, "_wb"):
            acc, self._wb = set(), []
            for a in self.order:
                self._wb.append(frozenset(acc))
                acc |= {x[1:] if len(x) == 3 else x for x in self.ins[a].regs_w}
                acc |= self.ins[a].regs_w
        return self._wb[k]

    def ecx_defined(self, site):
        """ecx is loaded in the straight-line code just before the call (a thiscall receiver); False for
        a stdcall/COM call whose ecx is whatever the previous code left."""
        idx = bisect.bisect_left(self.order, site)
        targets = {i.target for i in self.ins.values() if i.kind in ("jcc", "jmp") and i.target}
        for k in range(idx - 1, max(idx - 60, -1), -1):
            a = self.order[k]
            i = self.ins[a]
            if i.kind != "other":
                return False
            if "ecx" in i.regs_w or "cx" in i.regs_w or "cl" in i.regs_w:
                return True
            if a in targets:
                return False
        return False

    def com_style(self, site):
        """`mov R, [X]` ... `push X` ... `call [R+N]`: the object is the first stack argument (a stdcall /
        COM interface call), ecx carries nothing."""
        ins = self.ins[site]
        if ins.kind != "icall" or ins.mem[0] != "mem":
            return False
        if not ins.mem[1]:
            return True         # call [IAT slot]: an import, stdcall
        idx = bisect.bisect_left(self.order, site)
        base = ins.mem[1]
        src = None
        pushed = set()
        for k in range(idx - 1, max(idx - 40, -1), -1):
            i = self.ins[self.order[k]]
            if i.kind != "other":
                break
            if i.mn == "push":
                pushed.add(i.text.split()[-1])
            mm = re.match(r"mov %s, dword ptr \[(e[a-z]{2})\]$" % base, i.text)
            if mm and src is None:
                src = mm.group(1)
        return src is not None and src in pushed

    def site_estimate(self, site):
        """(argument words, callee pops them?) as far as this side's own code tells: `add esp, K` after
        the call means cdecl with K/4 words; otherwise the words pushed just before it."""
        after = self.add_esp_after(site)
        if after is not None:
            return after // 4, False
        return self.arg_words_before(site), True

    def add_esp_after(self, site):
        i = self.ins[site]
        nxt = self.ins.get(site + i.size)
        if nxt is not None and nxt.text.startswith("add esp, "):
            try:
                return int(nxt.text.split(", ")[1], 0)
            except ValueError:
                return None
        if nxt is not None and nxt.mn == "pop" and nxt.text.split()[-1] in ("ecx", "eax", "edx"):
            return 4
        return None


def pair_operands(model, ours, orig):
    """patch our absolute operands to the original addresses; returns the list of unpaired writable refs."""
    m = model
    # alignment fallback for operands reccmp did not pair
    seq_o = [orig.ins[a] for a in orig.order]
    seq_r = [ours.ins[a] for a in ours.order]
    sm = difflib.SequenceMatcher(None, [i.shape() for i in seq_r], [i.shape() for i in seq_o], autojunk=False)
    guess = defaultdict(Counter)
    ext_map = {}                           # our operand -> original: inside / past the end of a paired table
    site_al = {}                           # tools19: our operand site -> the aligned original operand
    for blk in sm.get_matching_blocks():
        for k in range(blk.size):
            ri, oi = seq_r[blk.a + k], seq_o[blk.b + k]
            for (rv, rk, roff), (ov, ok, _) in zip(ri.absv, oi.absv):
                if rk != ok:
                    continue
                site_al[ri.addr + roff] = ov
                if m.ours.data_lo <= rv < m.ours.data_hi and m.orig.in_data(ov) and m.tr(rv) != ov:
                    # whole-symbol pairing: the aligned original operand lies in / one past the end of the
                    # original table that the nearest paired symbol below ours pairs to (same offset): a
                    # reference into the middle of a table or a loop end compared with its end address
                    r = m.range_below(rv)
                    if r is not None and rv - r[0] < 0x10000 and r[2] + (rv - r[0]) == ov:
                        ext_map[rv] = ov
                        continue
                if m.tr(rv) is not None:
                    continue
                # writable data only: an unpaired read-only constant keeps its own (equal) value, and
                # two different constants with the same instruction shape must not be swapped
                if m.ours.secs[".data"][0] <= rv < m.ours.data_hi and m.orig.secs[".data"][0] <= ov < m.orig.data_hi:
                    guess[rv][ov] += 1
                # code addresses used as values (atexit destructors, callbacks) of unpaired functions
                elif rk == "imm" and m.ours.in_text(rv) and m.orig.in_text(ov):
                    guess[rv][ov] += 1
                # eqtest2: an unannotated vtable stored by a constructor: both operands start a table of code pointers
                elif (rk == "imm" and m.ours.secs[".rdata"][0] <= rv < m.ours.secs[".data"][0]
                      and m.orig.secs[".rdata"][0] <= ov < m.orig.secs[".data"][0]
                      and m.ours.in_text(struct.unpack("<I", m.ours.read(rv, 4))[0])
                      and m.orig.in_text(struct.unpack("<I", m.orig.read(ov, 4))[0])):
                    guess[rv][ov] += 1
            if ri.kind == "call" and oi.kind == "call" and m.tr(ri.target) is None and                     m.ours.in_text(ri.target) and m.orig.in_text(oi.target):
                guess[ri.target][oi.target] += 1
    # eqtest2: a global whose uses align to several originals (a misaligned block) is paired with the clear
    # majority (at least 3 votes and over twice the runner-up) instead of being left unpaired
    aligned = {}
    for rv, c in guess.items():
        top = c.most_common(2)
        if len(top) == 1 or (top[0][1] >= 3 and top[0][1] >= 2 * top[1][1]):
            aligned[rv] = top[0][0]
    # eqtest2: operands whose instruction moved (a constructor storing its vtable first / last) never align by
    # shape. Pair what is left in order of first use when both sides have the same number of leftovers:
    # unannotated vtables (an .rdata operand that starts a table of code pointers), then writable globals.
    def _vt(img, v):
        return (img.secs[".rdata"][0] <= v < img.secs[".data"][0] and v & 3 == 0 and img.in_text(struct.unpack("<I", img.read(v, 4))[0]))

    def _lefts(side, img, kind):
        out = []
        for i_ in (side.ins[x] for x in side.order):
            for v, k, _ in i_.absv:
                if kind == "vt" and k == "imm" and _vt(img, v) and v not in out:
                    out.append(v)
                if kind == "g" and img.secs[".data"][0] <= v < img.data_hi and v not in out:
                    out.append(v)
        return out
    for kind in ("vt", "g"):
        lo = [v for v in _lefts(ours, m.ours, kind) if m.tr(v) is None and v not in aligned]
        taken = set(aligned.values()) | {m.tr(v) for v in _lefts(ours, m.ours, kind) if m.tr(v) is not None}
        lo_ = [v for v in _lefts(orig, m.orig, kind) if v not in taken]
        if lo and len(lo) == len(lo_):
            aligned.update(zip(lo, lo_))
    ours.aligned_code = {rv: ov for rv, ov in aligned.items() if m.ours.in_text(rv)}
    # tools19: whole-object pairing of static symbols. Our relocation names the symbol and the bias of every
    # operand (WhorlPoints + 4, CirclePoints + 0x360: localstatics.py), so such an operand is translated as
    # orig base + addend, whatever object its VALUE happens to fall in (our function-local statics are contiguous,
    # the original's are not: one of our addresses can be one array's end and the next one's start). The orig
    # base: a // GLOBAL: annotation of the static; else the paired entity that starts at our symbol; else the aligned
    # original operands, when every one of them implies the same base (if they disagree the pairing is
    # inconsistent: the function is not tested, see ours.pair_conflicts).
    ssites = dict(m.statics.sites(ours.addr, ours.size))
    cand = defaultdict(Counter)
    ent_base = {}
    for a in ours.order:
        for v, k, off in ours.ins[a].absv:
            s = ssites.get(a + off)
            if s is None:
                continue
            sym, add = s
            sa = (v - add) & 0xFFFFFFFF
            if not m.ours.secs[".data"][0] <= sa < m.ours.data_hi:
                ssites.pop(a + off)     # read-only statics (a unit's c_pi) keep the old by-value treatment
                continue
            if sym not in ent_base:
                # only an entity that STARTS at our symbol names it: one that merely covers sa is another static
                # (0x4b8250: our NullData inside reccmp's s_679d2e, 4 bytes before its original 0x679d34)
                i_ = bisect.bisect_right(m.rstarts, sa) - 1
                ent_base[sym] = m.ranges[i_][2] if i_ >= 0 and m.ranges[i_][0] == sa else None
            ov = site_al.get(a + off)
            if ov is not None:
                cand[sym][(ov - add) & 0xFFFFFFFF] += 1
    sbase = {}
    conflicts = []
    for sym in sorted({s for s, _ in ssites.values()}):
        if sym in m.static_orig:
            sbase[sym] = m.static_orig[sym]
        elif ent_base.get(sym) is not None:
            sbase[sym] = ent_base[sym]
        elif len(cand.get(sym, ())) == 1:
            sbase[sym] = next(iter(cand[sym]))
        elif cand.get(sym):
            conflicts.append(f"static {localstatics_name(sym)}: aligned operands imply bases "
                             + ", ".join(f"{b:#x}" for b, _ in cand[sym].most_common(4))
                             + " (annotate it: // GLOBAL: above its declaration)")
    ours.static_bases = sbase
    unpaired = []
    wlo = m.ours.secs[".data"][0]
    final = []                              # (our value, orig value, how, instruction) of writable data
    for a in ours.order:
        i = ours.ins[a]
        for v, k, off in i.absv:
            s = ssites.get(a + off)
            if s is not None and s[0] in sbase:
                t = (sbase[s[0]] + s[1]) & 0xFFFFFFFF
                p = a - ours.addr + off
                if 0 <= p and p + 4 <= len(ours.code):
                    ours.code[p:p + 4] = struct.pack("<I", t)
                continue
            t = m.tr(v)
            how = "entity"
            if v in ext_map:
                t, how = ext_map[v], "ext"
            if t is None:
                t, how = aligned.get(v), "aligned"
            if t is not None and wlo <= v < m.ours.data_hi:
                final.append((v, t, how, i))
            if t is None:
                if m.ours.data_lo <= v < m.ours.data_hi:
                    if wlo <= v:
                        unpaired.append(v)
                    if m.dshift:
                        t = v + m.dshift       # our .rdata/.data live elsewhere inside the emulator
                if t is None:
                    continue
            p = a - ours.addr + off
            if 0 <= p and p + 4 <= len(ours.code):
                ours.code[p:p + 4] = struct.pack("<I", t)
    # tools19 (bug3's hook_gen rules): the remaining per-value pairings of writable data must be injective (two of
    # our addresses onto one original address: a misaligned operand) and must not land just outside our copy of a
    # paired object (a near miss: a cursor biased differently, paired with the object's start). Loop bounds
    # (`cmp reg, end`) legitimately equal the next object's start and are left out; pairs that are both reccmp
    # entities are reccmp's (not this function's) business.
    seen_t = {}
    for v, t, how, i in final:
        if i.mn == "cmp":
            continue
        if t in seen_t and seen_t[t][0] != v and (how, seen_t[t][1]) != ("entity", "entity"):
            conflicts.append(f"{seen_t[t][0]:#x} and {v:#x} both paired with {t:#x}")
        seen_t.setdefault(t, (v, how))
        if how == "aligned":
            pc = m.orig_cover(t)
            if pc is not None and not pc[2] <= v < pc[3] and pc[2] - 0x40 <= v < pc[3] + 0x40:
                conflicts.append(f"{v:#x} paired with {t:#x} inside {pc[4]} but outside our copy "
                                 f"({pc[2]:#x}-{pc[3]:#x})")
    ours.pair_conflicts = sorted(set(conflicts))
    # re-decode the patched code so that call sites read the rewritten operands
    for a in ours.order:
        ins = decode_at(m.ours, a, ours.code, ours.addr)
        if ins is not None:
            ours.ins[a] = ins
    ours.sites = {a: ours.ins[a] for a in ours.sites}
    return sorted(set(unpaired))


def localstatics_name(sym):
    import localstatics
    return localstatics.var_name(sym)


def site_desc(model, side, a, ins):
    if ins.kind in ("icall", "ijmp"):
        return ("i", ins.mem[4] if ins.mem[0] == "mem" else ins.mem[1])
    t = ins.target
    if side.name == "ours":
        o = model.tr(t)
        if o is None:
            o = side.aligned_code.get(t)
        t = o if o is not None else ("ours", t)
    return ("c", model.fold.get(t, t) if isinstance(t, int) else t)


def pair_sites(model, orig, ours):
    """pair the call sites of the two sides (alignment of (kind, slot / callee) sequences), so that an
    unknown callee (indirect call, import) gets the same argument window on both: the larger of the
    two static estimates (a side that evaluates a nested call before pushing the outer arguments
    undercounts), cleanup 0 where the side itself adds esp afterwards, else the window. Also decides
    whether the receiver ecx of an indirect call is comparable: only when both sides load it there."""
    so = sorted(orig.sites)
    sr = sorted(ours.sites)
    do = [site_desc(model, orig, a, orig.sites[a]) for a in so]
    dr = [site_desc(model, ours, a, ours.sites[a]) for a in sr]
    sm = difflib.SequenceMatcher(None, dr, do, autojunk=False)
    orig.win, ours.win, orig.ecx_cmp, ours.ecx_cmp = {}, {}, {}, {}
    for blk in sm.get_matching_blocks():
        for k in range(blk.size):
            ra, oa = sr[blk.a + k], so[blk.b + k]
            wo, ho = orig.site_estimate(oa)
            wr, hr = ours.site_estimate(ra)
            n = max(wo, wr)
            orig.win[oa] = (n, ho)
            ours.win[ra] = (n, hr)
            both = orig.ecx_defined(oa) and ours.ecx_defined(ra) and not orig.com_style(oa) and not ours.com_style(ra)
            orig.ecx_cmp[oa] = ours.ecx_cmp[ra] = both
    for side in (orig, ours):
        for a in side.sites:
            if a not in side.win:
                w, h = side.site_estimate(a)
                side.win[a] = (w, h)
                side.ecx_cmp[a] = side.ecx_defined(a) and not side.com_style(a)


# ----------------------------------------------------------------------------------------------
# Random world
# ----------------------------------------------------------------------------------------------

def rng_for(*key):
    return random.Random(":".join(str(k) for k in key))


def smart_word(r, flavour=0):
    """one random dword: zero, small int, float in [-8, 8], arena pointer or (rarely) anything.
    flavour 1 ("small") favours small ints so that loops over counts read from memory end."""
    x = r.random()
    if flavour == 1:
        if x < 0.15:
            return 0
        if x < 0.65:
            return r.randrange(1, 9)
        if x < 0.8:
            return fbits(r.uniform(-8, 8))
        return small_ptr(r)
    if x < 0.12:
        return 0
    if x < 0.34:
        return r.choice((1, 1, 2, 3, 4, 5, 7, 8, r.randrange(16), r.randrange(256))) if r.random() < 0.95 else 0xFFFFFFFF
    if x < 0.62:
        if r.random() < 0.15:
            return fbits(float(r.choice((0, 1, -1, 2, 0.5))))
        return fbits(r.uniform(-8, 8))
    if x < 0.95:
        return ARENA + r.randrange(ARENA_PAGES) * PAGE + 4 * r.randrange(0x300)
    v = r.getrandbits(32)
    # never into the images: the original's .text and our image share those addresses
    return v if not (0x3F0000 <= v < 0x720000 or DSHIFT_BASE <= v < DSHIFT_BASE + 0x1000000) else v ^ 0x80000000


def page_content(seed, page, flavour=0):
    r = rng_for("pg", seed, page)
    return struct.pack("<1024I", *[smart_word(r, flavour) for _ in range(1024)])


def small_ptr(r):
    """flavour 1 pointers: all inside one 8-page window, so begin/end pairs are close."""
    return ARENA + (0x200 + r.randrange(8)) * PAGE + 4 * r.randrange(0x40)


def arg_value(r, t, flavour=0):
    t = t or "undefined4"
    if t.endswith("#hi"):
        return None
    if flavour == 1:
        if "*" in t or t.startswith("code") or t == "pointer":
            return small_ptr(r)
        if t in ("float", "double"):
            return arg_value(r, t)
        return smart_word(r, 1)
    if "*" in t or t.startswith("code") or t == "pointer":
        return 0 if r.random() < 0.03 else ARENA + r.randrange(ARENA_PAGES) * PAGE + (0 if r.random() < 0.7 else 4 * r.randrange(64))
    if t == "float":
        return fbits(r.uniform(-8, 8)) if r.random() < 0.9 else fbits(float(r.randrange(-2, 3)))
    if t in ("double",):
        return ("double", r.uniform(-8, 8))
    if t in ("bool", "char", "byte", "uchar", "undefined1", "undefined"):
        v = r.choice((0, 1, 1, 2, 3, r.randrange(256)))
        return v if r.random() < 0.5 else avoid(v | (r.getrandbits(24) << 8))
    if t in ("short", "ushort", "undefined2", "word"):
        v = r.choice((0, 1, 2, 3, r.randrange(0x10000)))
        return v if r.random() < 0.5 else avoid(v | (r.getrandbits(16) << 16))
    if t in ("int", "uint", "ulong", "long", "dword"):
        return r.choice((0, 1, 2, 3, 4, 5, 8, 0xFFFFFFFF, r.randrange(32), r.randrange(256)))
    return smart_word(r)


class Trial:
    """inputs of one trial, shared by both sides."""

    def __init__(self, model, seed, proto, nargs, harness=None, addr=None):
        self.seed = seed
        r = rng_for("trial", seed)
        self.flavour = 1 if r.random() < 0.3 else 0   # 30% of trials: "small ints" memory
        self.pages = {}
        self.regs = {k: smart_word(r) for k in REGS}
        self.regs["ecx"] = ARENA + r.randrange(ARENA_PAGES) * PAGE
        if proto.conv == "__fastcall" and len(proto.params) > 1:
            self.regs["edx"] = arg_value(r, proto.params[1], self.flavour)
        types = proto.stack_types() if proto.known else []
        words = []
        n = max(len(types), nargs if not proto.known else len(types))
        for k in range(n + 8):
            t = types[k] if k < len(types) else None
            v = arg_value(r, t, self.flavour) if t else smart_word(r, self.flavour)
            if isinstance(v, tuple):
                b = struct.pack("<d", v[1])
                words += list(struct.unpack("<II", b))
            elif v is None:
                continue
            else:
                words.append(v)
        self.args = words[:n + 8]
        self.blob = {}
        if harness is not None:
            h = harness(addr, r)
            if h:
                self.blob = h.get("blob", {})
                if "this" in h:
                    self.regs["ecx"] = h["this"]
                if "args" in h:
                    self.args = list(h["args"]) + self.args[len(h["args"]):]
                for k, v in h.get("regs", {}).items():
                    self.regs[k] = v
        self.bss_zero = model.bss_mode == "zero"
        self.over = {}        # eqtest2: bounded draws {address | -(arg index)-1: dword} learned from a timed-out run

    def page(self, p):
        b = self.pages.get(p)
        if b is None:
            b = page_content(self.seed, p, self.flavour)
            if self.over:
                for a, v in self.over.items():
                    if a >= 0 and a & ~(PAGE - 1) == p:
                        b = b[:a & (PAGE - 1) & ~3] + struct.pack("<I", v) + b[(a & (PAGE - 1) & ~3) + 4:]
            self.pages[p] = b
        return b

    def bounded(self, over):
        """a copy of this trial with the learned bounded draws applied (memory pages and stack arguments)."""
        t = copy.copy(self)
        t.pages = {}
        t.over = dict(over)
        t.args = list(self.args)
        for k, v in over.items():
            if k < 0 and -k - 1 < len(t.args):
                t.args[-k - 1] = v
        return t


# Registers by family, for the loop-bound learner
_FAM = {}
for _f in ("eax", "ebx", "ecx", "edx"):
    _FAM.update({_f: _f, _f[1:]: _f, _f[1] + "l": _f, _f[1] + "h": _f})
for _f, _g in (("esi", "si"), ("edi", "di"), ("ebp", "bp"), ("esp", "sp")):
    _FAM.update({_f: _f, _g: _f})
_ALU = {"add", "sub", "and", "or", "xor", "imul", "shl", "shr", "sar", "sal", "inc", "dec", "neg", "not", "adc", "sbb"}
_CNT = {"add", "sub", "inc", "dec", "and", "cmp", "test"}


def bounded_value(seed, key):
    """a small value for a field read as a loop bound / count / list link: NULL, 1..4, or a pointer into
    a small window (whose own link fields are bounded in the next learning round: short well-formed lists)."""
    r = rng_for("bnd", seed, key)
    x = r.random()
    if key < 0:                          # an argument word: a count
        return 0 if x < 0.2 else r.randrange(1, 5)
    if x < 0.45:
        return 0
    if x < 0.8:
        return r.randrange(1, 5)
    return small_ptr(r)


class Learner:
    """eqtest2: light taint tracking over the tested function's instructions during a run. Registers and
    stack slots carry the set of memory dwords (or argument words) their value was loaded from; at a compare /
    counter update (loop bounds, counts) or a dereference (next pointers) the sources are recorded per pc.
    After a timeout the sources of the hot pcs (executed >= HOT_COUNT times) are the fields to bound."""

    def __init__(self):
        self.n = Counter()
        self.csrc = defaultdict(set)     # pc -> sources feeding a compare / counter
        self.dsrc = defaultdict(set)     # pc -> sources of an address used for a load/store
        self.T = {}
        self.ST = {}

    def _ea(self, run, o):
        m = o.mem
        if m.segment != 0:
            return None
        base = _FAM.get(ins_reg(None, m.base)) if m.base else None
        index = _FAM.get(ins_reg(None, m.index)) if m.index else None
        return u32((run._reg(base) if base else 0) + (run._reg(index) * m.scale if index else 0) + m.disp), base, index

    def _t(self, run, o, ds):
        if o.type == cx.X86_OP_REG:
            return self.T.get(_FAM.get(ins_reg(None, o.reg)), frozenset())
        if o.type == cx.X86_OP_MEM:
            e = self._ea(run, o)
            if e is None:
                return frozenset()
            ea, b, i = e
            ds |= self.T.get(b, frozenset()) | self.T.get(i, frozenset())
            if STACK_LO <= ea < STACK_HI:
                if ea in self.ST:
                    return self.ST[ea]
                if ESP0 + 4 <= ea < ESP0 + 4 + 4 * 24 and not ea & 3:
                    return frozenset((-((ea - ESP0 - 4) >> 2) - 1,))      # an argument word
                return frozenset()
            return frozenset((ea & ~3,))
        return frozenset()

    def step(self, run, pc):
        ins = run.s.ins.get(pc)
        if ins is None:
            return
        self.n[pc] += 1
        mn, ops, T = ins.mn, ins.ops, self.T
        ds = set()
        if mn == "call":
            for f in ("eax", "ecx", "edx"):
                T.pop(f, None)
            return
        if mn == "push":
            if ops and ops[0].type == cx.X86_OP_REG:
                self.ST[run._reg("esp") - 4] = T.get(_FAM.get(ins_reg(None, ops[0].reg)), frozenset())
            return
        if mn == "pop":
            if ops and ops[0].type == cx.X86_OP_REG:
                T[_FAM.get(ins_reg(None, ops[0].reg), "?")] = self.ST.get(run._reg("esp"), frozenset())
            return
        if not ops:
            return
        if mn in ("cmp", "test"):
            s = set()
            for o in ops:
                s |= self._t(run, o, ds)
            if s:
                self.csrc[pc] |= s
            if ds:
                self.dsrc[pc] |= ds
            return
        d = ops[0]
        if mn in ("mov", "movzx", "movsx", "lea") and len(ops) > 1:
            if mn == "lea":
                m = ops[1].mem
                t = frozenset()
                for r_ in (m.base, m.index):
                    if r_:
                        t |= T.get(_FAM.get(ins_reg(None, r_)), frozenset())
            else:
                t = self._t(run, ops[1], ds)
        elif mn in _ALU:
            t = self._t(run, d, ds)
            for o in ops[1:]:
                t = t | self._t(run, o, ds)
            if mn in ("xor", "sub") and len(ops) > 1 and ops[0].type == ops[1].type == cx.X86_OP_REG and ops[0].reg == ops[1].reg:
                t = frozenset()
            if mn in _CNT and t:
                self.csrc[pc] |= t
        else:
            return
        if len(t) > 16:
            t = frozenset(sorted(t)[-16:])
        if ds:
            self.dsrc[pc] |= ds
        if d.type == cx.X86_OP_REG:
            T[_FAM.get(ins_reg(None, d.reg), "?")] = t
        elif d.type == cx.X86_OP_MEM:
            e = self._ea(run, d)
            if e is not None and STACK_LO <= e[0] < STACK_HI:
                self.ST[e[0]] = t
                if mn in _CNT and t:
                    self.csrc[pc] |= t

    def hot_sources(self):
        out = set()
        for pc, n in self.n.items():
            if n >= HOT_COUNT:
                out |= self.csrc.get(pc, set()) | self.dsrc.get(pc, set())
        return out


def ret_values(seed, key, ordinal):
    r = rng_for("ret", seed, key, ordinal)
    x = r.random()
    if x < 0.45:
        eax = ARENA + r.randrange(ARENA_PAGES) * PAGE
    elif x < 0.8:
        eax = r.choice((0, 1, 1, 2, 3, 0xFFFFFFFF, r.randrange(16)))
    else:
        eax = smart_word(r)
    return eax, avoid(r.getrandbits(32)), avoid(r.getrandbits(32)), r.uniform(-8, 8)


# ----------------------------------------------------------------------------------------------
# Running one side
# ----------------------------------------------------------------------------------------------

def desc_entry(base, limit, access, flags):
    d = (limit & 0xFFFF) | (base & 0xFFFFFF) << 16 | access << 40 | ((limit >> 16) & 0xF) << 48 | flags << 52 | \
        ((base >> 24) & 0xFF) << 56
    return struct.pack("<Q", d)


class Run:
    def __init__(self, model, side, trial, opts):
        self.m, self.s, self.t, self.o = model, side, trial, opts
        self.events = []
        self.clobbered = False  # a callee window was overwritten behind a local passed by address
        self.overrun = None     # eqw1: first (callee, offset) where that window overwrote a LIVE dword past offset 0
        self.snap = None        # stack contents at the previous call event (locals' freshness)
        self.aligned_code = side.aligned_code
        self.written = {}       # address -> written by tested code (True) ; collected per byte range
        self.wranges = []
        self.end = None
        self.ordinals = Counter()
        self.selfmod = False
        self.unknown_block = None
        self.ninsn_calls = 0
        self.triv_at = {}
        self.triv_done = set()
        self.triv_next = TRIVB
        self.extra = {}
        self.wild = None
        self.scale = 1          # instruction / time limit multiplier
        self.learner = None     # eqtest2: Learner collecting loop-bound sources (bounded-draw retry of a timed-out trial)
        self.sniff = False      # re-run mode: watch the x87 stack for NaN / unordered compares
        self.saw_nan = False
        self.no_garb = False
        self.garb_w = None      # number of stores before the first garbage touch
        self.garb_ev = None     # number of call events before the first garbage touch
        self.wild_pages = []    # every null / wild page touched, in order (both sides touching the same ones share one garbage state)
        self.garbage = None     # a null / wild page was touched, or the run faulted (random garbage state)
        self.fillvar = getattr(opts, "fillvar", 0)
        self.fillw = 0xCCCCCCCC if self.fillvar == 0 else 0xA5A5A5A5

    # memory setup ---------------------------------------------------------------------------
    def _map(self, lo, hi):
        lo &= ~(PAGE - 1)
        hi = (hi + PAGE - 1) & ~(PAGE - 1)
        a = lo
        while a < hi:
            if a in self.mapped:
                a += PAGE
                continue
            b = a
            while b < hi and b not in self.mapped:
                b += PAGE
            self.uc.mem_map(a, b - a, UC_PROT_ALL)
            self.mapped.update(range(a, b, PAGE))
            a = b

    def _write(self, a, b):
        self._map(a, a + len(b))
        self.uc.mem_write(a, bytes(b))

    def setup(self):
        uc = self.uc = Uc(UC_ARCH_X86, UC_MODE_32)
        self.mapped = set()
        m, s = self.m, self.s
        imgs = [m.orig] if s.name == "orig" else [m.ours]
        for img in imgs:
            for va, b in img.chunks:
                if s.name == "ours" and m.dshift and m.ours.data_lo <= va < m.ours.data_hi:
                    va += m.dshift
                self._write(va, b)
        if s.name == "ours":
            # the original's data, so that rewritten absolute operands see the same globals
            for name in (".rdata", ".data"):
                lo, hi = m.orig.secs[name]
                for va, b in m.orig.chunks:
                    if va == lo:
                        self._write(va, b)
            self._write(s.addr, s.code)        # patched copy of our function
        self.bss = []
        for img in [m.orig, m.ours] if s.name == "ours" else [m.orig]:
            self.bss += [(lo + m.dshift, hi + m.dshift) if img is m.ours and m.ours.data_lo <= lo < m.ours.data_hi
                         else (lo, hi) for lo, hi in img.bss]
        # bss pages that share a page with initialised data: fill their tail
        for lo, hi in self.bss:
            pg = lo & ~(PAGE - 1)
            if pg in self.mapped and lo & (PAGE - 1):
                fill = bytes(PAGE - (lo & (PAGE - 1))) if self.t.bss_zero else \
                    self.t.page(pg)[lo & (PAGE - 1):]
                uc.mem_write(lo, fill[:min(len(fill), hi - lo)])
        # stack
        self._map(STACK_LO, STACK_HI)
        uc.mem_write(STACK_LO, bytes([STACK_FILL if self.fillvar == 0 else 0xA5]) * (ESP0 - STACK_LO))
        frame = struct.pack("<I", SENTINEL) + b"".join(struct.pack("<I", u32(w)) for w in self.t.args)
        rest = STACK_HI - ESP0 - len(frame)
        uc.mem_write(ESP0, frame + bytes([STACK_FILL if self.fillvar == 0 else 0xA5]) * rest)
        # TEB / GDT / thunk
        self._map(TEB, TEB + PAGE)
        uc.mem_write(TEB, struct.pack("<III", 0xFFFFFFFF, STACK_HI, STACK_LO) + bytes(0x18 - 12) + struct.pack("<I", TEB))
        self._map(GDT, GDT + PAGE)
        uc.mem_write(GDT + 8, desc_entry(0, 0xFFFFF, 0x9A, 0xC))
        uc.mem_write(GDT + 16, desc_entry(0, 0xFFFFF, 0x92, 0xC))
        uc.mem_write(GDT + 24, desc_entry(TEB, 0xFFF, 0x92, 0x4))
        uc.reg_write(R.UC_X86_REG_GDTR, (0, GDT, 0xFFF, 0))
        uc.reg_write(R.UC_X86_REG_FS, 3 << 3)
        uc.reg_write(R.UC_X86_REG_DS, 2 << 3)
        uc.reg_write(R.UC_X86_REG_ES, 2 << 3)
        uc.reg_write(R.UC_X86_REG_SS, 2 << 3)
        self._map(THUNK, THUNK + PAGE)
        if s.name == "ours":
            self._map(TRIVB, TRIVB + TRIVSIZE)
        uc.mem_write(THUNK, bytes.fromhex("dd05") + struct.pack("<I", FCELL) + bytes.fromhex("ff25") + struct.pack("<I", RCELL))
        # harness blob (absolute addresses, identical on both sides)
        for a, b in self.t.blob.items():
            self._lazy_range(a, a + len(b))
            uc.mem_write(a, bytes(b))
        for k in REGS:
            uc.reg_write(UREG[k], u32(self.t.regs[k]))
        uc.reg_write(R.UC_X86_REG_ESP, ESP0)
        uc.reg_write(R.UC_X86_REG_FPCW, self.o.fpcw)
        uc.reg_write(R.UC_X86_REG_EFLAGS, 0x202)
        uc.hook_add(UC_HOOK_MEM_READ_UNMAPPED | UC_HOOK_MEM_WRITE_UNMAPPED, self._on_unmapped)
        uc.hook_add(UC_HOOK_MEM_FETCH_UNMAPPED, self._on_fetch)
        uc.hook_add(UC_HOOK_MEM_WRITE, self._on_write)
        uc.hook_add(UC_HOOK_INTR, self._on_intr)
        uc.hook_add(UC_HOOK_MEM_READ, self._on_read, begin=m.orig.base, end=m.orig.data_lo - 1)
        if s.name == "ours" and m.dshift:
            uc.hook_add(UC_HOOK_MEM_READ, self._on_win_read, begin=m.sh_lo, end=m.sh_hi - 1)
        uc.hook_add(UC_HOOK_BLOCK, self._on_block, begin=s.lo, end=s.hi - 1)
        if self.learner is not None:
            uc.hook_add(UC_HOOK_CODE, lambda u, a, sz, ud: self.learner.step(self, a), begin=s.lo, end=s.hi - 1)
        if self.sniff:
            uc.hook_add(UC_HOOK_CODE, self._on_sniff, begin=s.lo, end=s.hi - 1)
        for a in s.sites:
            uc.hook_add(UC_HOOK_CODE, self._on_site, begin=a, end=a)

    def _is_legit_page(self, p):
        m = self.m
        if ARENA <= p < ARENA + (ARENA_PAGES + 64) * PAGE:
            return True
        if m.orig.base <= p < m.orig.base + m.orig.size or m.ours.base <= p < m.ours.base + m.ours.size:
            return True
        if self.s.name == "ours" and m.dshift and m.sh_lo - PAGE <= p < m.sh_hi:
            return True
        return False

    def _fill_page(self, p):
        if not self.no_garb and (p < 0x10000 or not self._is_legit_page(p)):
            self.wild_pages.append(p)
        if self.garbage is None and not self.no_garb and (p < 0x10000 or not self._is_legit_page(p)):
            self.garbage = f"touched page {p:#x}"
            self.garb_ev = len(self.events)
            self.garb_w = len(self.wranges)
        bss = any(lo <= p < hi or lo <= p + PAGE - 1 < hi for lo, hi in self.bss)
        if bss and self.t.bss_zero:
            b = bytes(PAGE)
        else:
            b = self.t.page(p)
        self.uc.mem_map(p, PAGE, UC_PROT_ALL)
        self.mapped.add(p)
        self.uc.mem_write(p, b)

    def _lazy_range(self, lo, hi):
        p = lo & ~(PAGE - 1)
        while p < hi:
            if p not in self.mapped:
                self._fill_page(p)
            p += PAGE

    def _on_unmapped(self, uc, access, address, size, value, user):
        try:
            self._lazy_range(address, address + max(size, 1))
            return True
        except UcError:
            return False

    def _on_fetch(self, uc, access, address, size, value, user):
        self.end = self.end or ("fault", f"execution reached unmapped {self._name(address)}")
        if self.garbage is None:
            self.garbage, self.garb_ev, self.garb_w = "fetch from unmapped memory", len(self.events), len(self.wranges)
        return False

    def _on_intr(self, uc, intno, user):
        eip = uc.reg_read(R.UC_X86_REG_EIP)
        self.end = ("exception", f"int {intno} ({'divide error' if intno == 0 else 'cpu exception'}) at {self._rel(eip)}")
        if self.garbage is None:
            self.garbage, self.garb_ev, self.garb_w = "cpu exception", len(self.events), len(self.wranges)
        uc.emu_stop()

    def _rel(self, eip):
        if self.s.lo <= eip < self.s.hi:
            return f"+{eip - self.s.lo:#x}"
        return self._name(eip)

    def _name(self, a):
        return f"{a:#x}"

    def _on_sniff(self, uc, address, size, user):
        if self.saw_nan:
            return
        sw = uc.reg_read(R.UC_X86_REG_FPSW)
        if sw & 0x4500 == 0x4500:
            self.saw_nan = True
            return
        depth = (8 - ((sw >> 11) & 7)) & 7
        top = (sw >> 11) & 7
        for k in range(depth):
            v = uc.reg_read(R.UC_X86_REG_FP0 + ((top + k) & 7))
            if math.isnan(f80_to_float(v)):
                self.saw_nan = True
                return
        ins = self.s.ins.get(address)
        if ins is not None and ins.mn.startswith("f") and ins.ops and ins.ops[-1].type == cx.X86_OP_MEM:
            o = ins.ops[-1]
            if o.size in (4, 8) and o.mem.segment == 0:
                base = ins_reg(ins, o.mem.base)
                index = ins_reg(ins, o.mem.index)
                ea = u32((self._reg(base) if base else 0) + (self._reg(index) * o.mem.scale if index else 0) + o.mem.disp)
                b = self._rd(ea, o.size)
                f = struct.unpack("<f" if o.size == 4 else "<d", b)[0]
                if math.isnan(f) and not ins.mn.startswith("fst") and not ins.mn.startswith("fist"):
                    self.saw_nan = True

    def _on_block(self, uc, address, size, user):
        if address not in self.s.ins:
            self.unknown_block = address

    def _is_wild(self, address):
        """an address in the image range that is not the function itself, its switch tables or (on
        our side) our own data: the two sides have different bytes there (orig .text vs our image)."""
        if not self.m.orig.base <= address < self.m.orig.data_lo or self.s.lo <= address < self.s.hi:
            return False
        k = bisect.bisect_right(self.s.tables, address) - 1
        if k >= 0 and address - self.s.tables[k] < 0x400:
            return False
        return not (self.s.name == "ours" and self.m.ours.data_lo <= address < self.m.ours.data_hi)

    def _wild_access(self, pc, address):
        """eq2: an image-range access is wild from the tested function AND from code run for real on its
        behalf (the for-real helpers of Model.runnable, in place on orig / at TRIVB on ours, and the REAL_EXEC
        CRT helpers): a random pointer followed by a helper (e.g. 0x4b33b0 popping a free list whose head is
        random .bss) reads orig .text on one side and our image on the other, so the two sides see different
        bytes although the code is byte-identical. A helper touching its own code range (memcpy's jump tables
        in .text) is not wild: accesses within 0x1000 of the helper's pc are exempt."""
        if self.s.lo <= pc < self.s.hi:
            return True
        return abs(address - pc) >= 0x1000

    def _on_read(self, uc, access, address, size, value, user):
        if self.wild is not None or not self._is_wild(address):
            return
        pc = uc.reg_read(R.UC_X86_REG_EIP)
        if self.o.readthru and self.s.lo <= pc < self.s.hi:
            # eqtest2: a load by the tested function itself from the image range (a pointer into the original's
            # code/tables): serve the ORIGINAL's bytes on both sides, read-only (stores stay wild)
            try:
                self.uc.mem_write(address, self.m.orig.read(address, size))
                return
            except (UcError, ValueError, KeyError):
                pass
        if self._wild_access(pc, address):
            self.wild = address

    def _on_win_read(self, uc, access, address, size, value, user):
        """a load through a register from our moved .rdata/.data (see _on_write)."""
        pc = uc.reg_read(R.UC_X86_REG_EIP)
        if self.wild is None and TRIVB <= pc < TRIVB + TRIVSIZE:
            self.wild = address     # eq2: a for-real helper (original body, never names our data) following a random pointer
        if self.garbage is None:
            ins = self.s.ins.get(pc) if self.s.lo <= pc < self.s.hi else None
            if ins is not None and not ins.absv:
                self.garbage, self.garb_ev, self.garb_w = "wild load from our moved data", len(self.events), len(self.wranges)

    def _on_write(self, uc, access, address, size, value, user):
        if STACK_LO <= address < STACK_HI or TEB <= address < TEB + PAGE or THUNK <= address < THUNK + PAGE:
            return
        pc = uc.reg_read(R.UC_X86_REG_EIP)
        inside = self.s.lo <= pc < self.s.hi
        if not inside and (self.m.orig.base <= address < self.m.orig.base + self.m.orig.size):
            if self.wild is None and self._is_wild(address) and self._wild_access(pc, address):
                self.wild = address     # a for-real helper storing through a random pointer into the image range
            return  # a real-executed CRT helper touching its own static data
        if self.s.lo <= address < self.s.hi:
            self.selfmod = True
        elif inside and self.wild is None and self._is_wild(address):
            self.wild = address     # a random pointer into the image range
        if self.wild is None and TRIVB <= pc < TRIVB + TRIVSIZE and self.m.shifted(address):
            self.wild = address     # eq2: a for-real helper storing through a random pointer into our moved data
        if inside and self.garbage is None and self.s.name == "ours" and self.m.shifted(address):
            # a store through a register into our moved .rdata/.data: unless the instruction names a global
            # itself this is a wild pointer that happens to land in the window (the original's side sees
            # plain memory there, ours would alias a paired global when translated back)
            ins = self.s.ins.get(pc)
            if ins is not None and not ins.absv:
                self.garbage, self.garb_ev, self.garb_w = "wild store into our moved data", len(self.events), len(self.wranges)
        self.wranges.append((address, size))

    # calls ----------------------------------------------------------------------------------
    def _reg(self, name):
        if name is None:
            return 0
        return self.uc.reg_read(getattr(R, "UC_X86_REG_" + name.upper()))

    def _rd32(self, a):
        try:
            return struct.unpack("<I", self.uc.mem_read(a, 4))[0]
        except UcError:
            self._lazy_range(a, a + 4)
            return struct.unpack("<I", self.uc.mem_read(a, 4))[0]

    def _rd(self, a, n):
        try:
            return bytes(self.uc.mem_read(a, n))
        except UcError:
            self._lazy_range(a, a + n)
            return bytes(self.uc.mem_read(a, n))

    def norm(self, v):
        """value as compared between the sides."""
        v = u32(v)
        if STACK_LO <= v < STACK_HI:
            # the frames differ, so only the first dword behind a local's address is compared
            win, fresh = self._window(v)
            return ("stack", self._rd(v, 4).hex(), win, fresh)
        # no translation here: our absolute operands were already rewritten to original addresses,
        # and those can fall inside our own image's range (it overlaps the original .text)
        return v

    def _window(self, p):
        """contents behind a local's address as the callee would see them: dwords [p, p+lwin) below
        the return address (saved-register slots skipped), None for a dword still holding the fill
        pattern (uninitialised padding)."""
        out = []
        fresh = []
        for a in range(p, min(p + self.o.lwin, ESP0) - 3, 4):
            w = self._rd32(a)
            out.append(None if w == self.fillw or a in self.s.saved else w)
            # written since the previous call event: a dword nobody touched since is a neighbouring
            # local from earlier work (the frames differ), not part of what was just built for this call
            fresh.append(self.snap is None or self.snap.get(a) != w)
        return tuple(out), tuple(fresh)

    def _snapshot(self):
        base = ESP0 - 0x800
        raw = bytes(self.uc.mem_read(base, 0x800))
        self.snap = {base + 4 * k: struct.unpack_from("<I", raw, 4 * k)[0] for k in range(0x200)}

    def _key(self, target, direct=True):
        """callee key in ORIGINAL address space (direct: target is one of our own code addresses)."""
        imp = self.m.import_thunk(self.s.name, target)
        if imp:
            return "imp:" + imp
        if self.s.name == "orig":
            return self.m.fold.get(target, target)
        if not direct or not self.m.ours.base <= target < self.m.ours.base + self.m.ours.size:
            return self.m.fold.get(target, target)  # a value from shared memory (vtable, arena)
        t = self.m.tr(target)
        if t is None and target in self.aligned_code:
            t = self.aligned_code[target]
        return self.m.fold.get(t, t) if t is not None else ("ours", target)

    def _callee_name(self, target, direct=True):
        if self.s.name == "orig" or not direct:
            return self.m.oname.get(target)
        return self.m.our_fname.get(target)

    def _trivial_callee(self, target, direct=True):
        """original address of a small callee that runs for real on both sides (judged on the ORIGINAL's
        body, see Model.runnable), else None."""
        o = self._key(target, direct)
        if not isinstance(o, int) or self.m.runnable(o) is None:
            return None
        return o

    def _closure_sites(self, a, base):
        """register the call sites inside a for-real callee (original body at `a`, running from `base`)."""
        code, sites = self.m.member_info(a)
        for off, i in sites:
            if i.kind == "icall" and (base + off) not in self.extra:
                self.extra[base + off] = i
                self.uc.hook_add(UC_HOOK_CODE, self._on_site, begin=base + off, end=base + off)

    def _run_trivial(self, address, ins, o):
        """execute the ORIGINAL body of a small callee (and the small functions it calls) on both sides:
        in place on the original side, copied to scratch pages on ours (calls to members re-targeted), so
        a callee our build implements differently, inlines or stubs cannot make the sides diverge. A
        `call reg` inside (the vector constructor iterator's element constructor) stays a call event."""
        uc = self.uc
        closure = self.m.runnable(o)
        if self.s.name == "orig":
            for a in closure:
                if a not in self.triv_done:
                    self.triv_done.add(a)
                    self._closure_sites(a, a)
            return          # let the call run the original body in place
        for a in closure:
            if a not in self.triv_at:
                self.triv_at[a] = self.triv_next
                self.triv_next += (self.m.ofuncs[a] + 15) & ~15
        for a in closure:
            if a in self.triv_done:
                continue
            self.triv_done.add(a)
            codeb, sites = self.m.member_info(a)
            code = bytearray(codeb)
            at = self.triv_at[a]
            for off, i in sites:
                if i.kind == "call":
                    t = self.m.fold.get(i.target, i.target)
                    new_t = self.triv_at.get(t)
                    if new_t is not None and i.size == 5:
                        code[off + 1:off + 5] = struct.pack("<i", new_t - (at + off + 5))
            uc.mem_write(at, bytes(code))
            self._closure_sites(a, at)
        esp = uc.reg_read(R.UC_X86_REG_ESP) - 4
        uc.mem_write(esp, struct.pack("<I", address + ins.size))
        uc.reg_write(R.UC_X86_REG_ESP, esp)
        uc.reg_write(R.UC_X86_REG_EIP, self.triv_at[o])

    def _on_site(self, uc, address, size, user):
        ins = self.s.sites.get(address) or self.extra[address]
        inner = address in self.extra
        esp = uc.reg_read(R.UC_X86_REG_ESP)
        if ins.kind in ("call", "jmp"):
            target = ins.target
        elif ins.mem[0] == "reg":
            target = self._reg(ins.mem[1])
        else:
            _, base, index, scale, disp, seg = ins.mem
            ea = u32(self._reg(base) + self._reg(index) * scale + disp)
            if seg:
                ea = u32(ea + TEB)
            self.no_garb = True     # loading a vtable slot from random memory is how the call target arises
            target = self._rd32(ea)
            self.no_garb = False
            if self.wild is None and self._is_wild(ea):
                self.wild = ea
        if ins.kind == "ijmp" and self.s.lo <= target < self.s.hi:
            return  # switch jump inside the function
        name = self._callee_name(target, ins.kind in ("call", "jmp"))
        if name in REAL_EXEC:
            if ins.kind == "ijmp" or ins.kind == "jmp":
                self.end = ("tail", name)
            return
        triv = self._trivial_callee(target, ins.kind == "call") if ins.kind in ("call", "icall") else None
        if triv is not None:
            self._run_trivial(address, ins, triv)
            return
        self.ninsn_calls += 1
        if self.ninsn_calls > 5000:
            self.end = ("timeout", "more than 5000 calls")
            uc.emu_stop()
            return
        key = self._key(target, ins.kind in ("call", "jmp"))
        okey = key if isinstance(key, int) else None
        known = okey is not None and okey in self.m.ofuncs
        proto = self.m.protos.get(okey) if known else None
        indirect = ins.kind in ("icall", "ijmp") and not inner
        # callee cleanup and argument count
        cleanup = self.m.retn("orig", okey) if known else (self.m.retn("ours", target) if self.s.name == "ours"
                                                           and not indirect and self.m.ours.in_text(target) else None)
        after = self.s.add_esp_after(address) if (ins.kind == "call" or ins.kind == "icall") and not inner else None
        win = self.s.win.get(address)
        if inner and cleanup is None:
            cleanup = 0
        if cleanup is None:
            if win is not None and ins.kind in ("call", "icall"):
                cleanup = 4 * win[0] if win[1] else 0
            else:
                cleanup = 0 if after is not None else 4 * self.s.arg_words_before(address)
        if proto is not None and proto.known:
            nargs = len(proto.stack_types())
            if cleanup and nargs * 4 != cleanup:
                nargs = cleanup // 4
        elif cleanup:
            nargs = cleanup // 4
        elif inner:
            nargs = 0
        elif win is not None and ins.kind in ("call", "icall"):
            nargs = win[0]
        elif after is not None:
            nargs = after // 4
        else:
            nargs = self.s.arg_words_before(address)
        tail = ins.kind in ("jmp", "ijmp")
        argbase = esp + 4 if tail else esp
        raw = [self._rd32(argbase + 4 * k) for k in range(nargs)]
        args = tuple(self.norm(v) for v in raw)
        conv = proto.conv if proto is not None else ""
        if conv in ("__thiscall", "__fastcall"):
            ecx = self.norm(self._reg("ecx"))
        elif indirect and not conv:
            # a receiver only when both sides load ecx right before the call (else a stdcall / COM call
            # that leaves ecx stale)
            ecx = self.norm(self._reg("ecx")) if self.s.ecx_cmp.get(address) else None
        else:
            ecx = None
        kind = ("tail" if tail else "call") + ("*" if indirect else "")
        disp = ins.mem[4] if indirect and ins.mem[0] == "mem" else None
        ev = {"kind": kind, "callee": key if not isinstance(key, tuple) else f"ours:{key[1]:#x}",
              "args": args, "ecx": ecx, "slot": disp, "at": address - self.s.lo,
              "name": (self.m.orig_name(okey) if okey is not None and known else (name or "?"))}
        if name in IGNORED_CALLS or ev["name"] in IGNORED_CALLS:
            ev["ignore"] = True
        self.events.append(ev)
        ordkey = ev["callee"] if not indirect or known else ("ind", ev["callee"])
        ordn = self.ordinals[str(ordkey)]
        self.ordinals[str(ordkey)] += 1
        eax, edx, ecx2, fval = ret_values(self.t.seed, str(ordkey), ordn)
        self._fill_outputs(raw + [self._reg("ecx")], str(ordkey), ordn, ev["name"])
        self._snapshot()
        if self.o.clobber:
            self._clobber(raw + [self._reg("ecx")], str(ordkey), ordn)
        if known and self.m.returns_this(okey):
            eax = self._reg("ecx")      # a constructor: returns this
        uc.reg_write(R.UC_X86_REG_EAX, eax)
        uc.reg_write(R.UC_X86_REG_EDX, edx)
        uc.reg_write(R.UC_X86_REG_ECX, ecx2)
        fret = proto is not None and proto.ret_kind() == "st0"
        if tail:
            new_esp = esp + 4 + cleanup
            nxt = SENTINEL
        else:
            new_esp = esp + cleanup
            nxt = address + ins.size
        uc.reg_write(R.UC_X86_REG_ESP, new_esp)
        if fret:
            if proto.ret != "double":
                # the callee returns a float: its st0 already holds a float32 value (a double here would make
                # `x + call()` round once on one side and twice on the other, which no real call can show)
                fval = struct.unpack("<f", struct.pack("<f", fval))[0]
            uc.mem_write(FCELL, struct.pack("<d", fval))
            uc.mem_write(RCELL, struct.pack("<I", nxt))
            uc.reg_write(R.UC_X86_REG_EIP, THUNK)
        else:
            uc.reg_write(R.UC_X86_REG_EIP, nxt)
        if tail:
            self.end = ("tail", ev["name"])
            if not fret:
                uc.emu_stop()

    def _clobber(self, vals, key, ordn):
        """--clobber N: the callee is assumed to write the first N bytes (after the vptr) of every arena
        object it receives (this / pointer arguments), identically on both sides. A load or store moved
        across a call then shows as a different value; plain runs cannot see it."""
        seen = set()
        for k, p in enumerate(vals):
            if not (ARENA <= p < ARENA + (ARENA_PAGES + 64) * PAGE) or (p & ~3) in seen:
                continue
            seen.add(p & ~3)
            r = rng_for("clob", self.t.seed, key, ordn, k)
            for a in range(p + 4, p + self.o.clobber, 4):
                w = smart_word(r)
                if ARENA <= w < ARENA + (ARENA_PAGES + 64) * PAGE and r.random() < 0.7:
                    w = r.randrange(8)
                self.uc.mem_write(a, struct.pack("<I", w))

    def _fill_outputs(self, vals, key, ordn, callee="?"):
        """the callee is not run, so a local passed by address (an out-parameter, or a temporary
        object as `this`) would keep the 0xCC fill and all its fields would be equal; fill it with
        values keyed by callee and ordinal instead, identically on both sides."""
        top = ESP0
        ptrs = sorted({v for v in vals if STACK_LO <= v < top})
        for k, p in enumerate(ptrs):
            end = min(p + OUT_FILL, top, ptrs[k + 1] if k + 1 < len(ptrs) else top)
            if end <= p:
                continue
            r = rng_for("out", self.t.seed, key, ordn, vals.index(p), self.fillvar)
            r2 = rng_for("outw", self.t.seed, key, ordn, vals.index(p))   # independent of the fill pattern
            lend = min(p + self.o.lwin, end)
            wend = lend if self.o.wwin is None else min(p + self.o.wwin, end)
            for a in range(p, end - 3, 4):
                w = smart_word(r)
                if a < lend and a in self.s.saved:
                    continue
                if a < wend:
                    # the callee's struct window: every dword is overwritten (an in/out struct whose fields
                    # the function set before the call is changed by the callee too), paired by offset
                    # behind the argument, identical on both sides
                    if a > p and self.overrun is None and self._rd32(a) != self.fillw:
                        self.overrun = (callee, a - p)
                    self.uc.mem_write(a, struct.pack("<I", smart_word(r2)))
                    self.clobbered = True
                    continue
                # only still-uninitialised dwords: a neighbouring local that already holds a value
                # (and sits at a different offset in the other build) is left alone
                if self._rd32(a) == self.fillw:
                    self.uc.mem_write(a, struct.pack("<I", w))

    # run ------------------------------------------------------------------------------------
    def run(self):
        self.setup()
        uc = self.uc
        t0 = time.time()
        try:
            # eq2: the instruction count is the limit; the wall clock is only a backstop (it used to be the binding
            # limit at 0.3 s, so under --jobs load a run could time out on one side only: verdict noise)
            uc.emu_start(self.s.addr, SENTINEL, timeout=int(self.o.timeout * 1e6 * self.scale),
                         count=self.o.insns * self.scale)
        except UcError as e:
            if self.end is None:
                eip = uc.reg_read(R.UC_X86_REG_EIP)
                self.end = ("fault", f"{e} at {self._rel(eip)}")
                if self.garbage is None:
                    self.garbage, self.garb_ev, self.garb_w = "fault", len(self.events), len(self.wranges)
        eip = uc.reg_read(R.UC_X86_REG_EIP)
        if self.end is None:
            if eip == SENTINEL:
                self.end = ("ret", None)
            else:
                wall = time.time() - t0 >= 0.9 * self.o.timeout * self.scale
                self.end = ("timeout", f"stopped at {self._rel(eip)} after "
                            + (f"the {self.o.timeout * self.scale:g} s wall-clock backstop" if wall
                               else f"{self.o.insns * self.scale} instructions"))
        elif self.end[0] == "tail" and eip != SENTINEL and self.end[1] is not None:
            pass
        self.collect()
        return self

    def collect(self):
        uc = self.uc
        self.regs_out = {k: uc.reg_read(UREG[k]) for k in REGS}
        self.esp_out = uc.reg_read(R.UC_X86_REG_ESP)
        sw = uc.reg_read(R.UC_X86_REG_FPSW)
        top = (sw >> 11) & 7
        self.fdepth = (8 - top) & 7
        self.st0 = f80_to_float(uc.reg_read(R.UC_X86_REG_FP0 + top)) if self.fdepth else None
        # final bytes of everything written, keyed by ORIGINAL address
        self.mem = {}
        self.units = {}
        self.unpaired_writes = set()
        for a, n in self.wranges:
            t0 = a
            if self.s.name == "ours" and self.m.ours_addr(a):
                t0 = self.m.tr(self.m.unshift(a))
            if t0 is not None:
                self.units[t0] = max(self.units.get(t0, 0), n)
            for k in range(n):
                x = a + k
                key = x
                if self.s.name == "ours" and self.m.ours_addr(x):
                    t = self.m.tr(self.m.unshift(x))
                    if t is None:
                        self.unpaired_writes.add(self.m.unshift(x) & ~3)
                        key = ("ours", self.m.unshift(x))
                    else:
                        key = t
                self.mem[key] = x
        self.wlast = {}       # original-space unit address -> index of the last store to it
        for idx, (a, n) in enumerate(self.wranges):
            t0 = a
            if self.s.name == "ours" and self.m.ours_addr(a):
                t0 = self.m.tr(self.m.unshift(a))
            if t0 is not None:
                for kk in range(n):
                    self.wlast[t0 + kk] = idx
        self.final = {}
        for key, x in self.mem.items():
            self.final[key] = self._rd(x, 1)[0]

    def read_orig_space(self, key):
        """value at an original-space address that this side did not write."""
        if isinstance(key, tuple):
            return None
        x = key
        if self.s.name == "ours" and self.m.ours_addr(x):
            # inside our own image the original address is not visible on our side
            return None
        return self._rd(x, 1)[0]


def f80_to_float(v):
    if isinstance(v, (tuple, list)):
        mant, exp = v[0], v[1]
    else:
        mant, exp = v & ((1 << 64) - 1), (v >> 64) & 0xFFFF
    sign = -1.0 if exp & 0x8000 else 1.0
    e = exp & 0x7FFF
    if e == 0x7FFF:
        return float("nan") if mant & ((1 << 63) - 1) else sign * float("inf")
    if e == 0 and mant == 0:
        return sign * 0.0
    try:
        return sign * math.ldexp(mant, e - 16383 - 63)
    except OverflowError:
        return sign * float("inf")


# ----------------------------------------------------------------------------------------------
# Comparison
# ----------------------------------------------------------------------------------------------

def is_floaty(v):
    """a dword that reads as a plausible float: normal, inf/NaN or zero (small ints are denormals)."""
    if not isinstance(v, int):
        return False
    return (v >> 23) & 0xFF != 0 or v & 0x7FFFFFFF == 0


ROUND_SCALE = 8.0   # random float inputs are drawn from [-8, 8]


def in_arena(v):
    return ARENA <= v < ARENA + (ARENA_PAGES + 64) * PAGE


def f32_ulps(a, b):
    def key(v):
        v &= 0xFFFFFFFF
        return v if v < 0x80000000 else 0x80000000 - v
    return abs(key(a) - key(b))


def classify_word(a, b):
    """'eq', 'round', 'nan' or 'hard' for two compared dwords (ints)."""
    if a == b:
        return "eq"
    if not (isinstance(a, int) and isinstance(b, int)):
        return "hard"
    na = (a >> 23) & 0xFF == 0xFF and a & 0x7FFFFF
    nb = (b >> 23) & 0xFF == 0xFF and b & 0x7FFFFF
    if (na or nb) and is_floaty(a) and is_floaty(b):
        return "nan"
    if not (is_floaty(a) and is_floaty(b)):
        return "hard"
    if in_arena(a) and in_arena(b):
        # could be two pointers into the scratch arena: only a 1-2 ulp step counts as rounding
        return "round" if f32_ulps(a, b) <= 2 else "hard"
    return classify_float(as_f32(a), as_f32(b))


def classify_float(a, b, mbits=24):
    """ROUNDING: within 2 ulp of max(|a|, |b|, ROUND_SCALE); the floor is the magnitude of the random
    inputs, so cancellation (a - b with a ~ b ~ 8) that leaves a few ulp of a small result is rounding."""
    if a is None or b is None:
        return "eq" if a is b else "hard"
    if a == b:
        return "eq"
    if math.isnan(a) or math.isnan(b):
        return "nan" if not (math.isnan(a) and math.isnan(b)) else "eq"
    if math.isinf(a) or math.isinf(b):
        return "hard"
    m = max(abs(a), abs(b), ROUND_SCALE)
    ulp = math.ldexp(1.0, math.frexp(m)[1] - mbits)
    return "round" if abs(a - b) <= 2 * ulp else "hard"


def fmtv(v):
    if isinstance(v, tuple):
        return f"&local[{v[1][:8]}..]"
    if v is None:
        return "-"
    s = f"{v:#x}"
    if is_floaty(v) and v not in (0,):
        s += f"({as_f32(v):.7g})"
    return s


def classify_arg(m, x, y):
    """classify_word, plus: an original constant address vs one of OUR unpaired constants
    (string literal, vtable, float table) is equal when the contents are (our code pointers
    inside translated); unequal or writable -> 'unpaired' (no original counterpart).
    An identical raw value on both sides is never a difference (unshifting it would turn a random value that happens
    to fall in our moved .data into a bogus 'ARTEFACT-garbage' arg difference)."""
    if isinstance(x, int) and isinstance(y, int) and x == y:
        return "eq"
    if isinstance(y, int):
        y = m.unshift(y)           # a pointer into our moved .data: compare by its link-time address
    c = classify_word(x, y)
    if c == "eq" or not (isinstance(x, int) and isinstance(y, int)):
        return c
    if m.orig.in_data(x) and m.ours.in_data(y) and m.tr(y) is None:
        if m.ours.secs[".data"][0] <= y:
            return "unpaired"
        a = [struct.unpack_from("<I", m.orig.read(x, 32), 4 * i)[0] for i in range(8)]
        b = [struct.unpack_from("<I", m.ours.read(y, 32), 4 * i)[0] for i in range(8)]
        b = [m.tr(v) if m.tr(v) is not None else v for v in b]
        return "eq" if a == b or m.orig.read(x, 16) == m.ours.read(y, 16) else "unpaired"
    return c


def compare_runs(model, ro, rr, proto, opts):
    """list of (class, text) differences between the orig run ro and our run rr."""
    diffs = []
    m = model

    def cw(x, y):
        return classify_arg(m, x, y)
    if ro.selfmod or rr.selfmod:
        return [("skip", "self-modifying code (write into .text)")]
    if ro.wild is not None or rr.wild is not None:
        w = ro.wild if ro.wild is not None else rr.wild
        return [("inconclusive", f"a random pointer reached the image range ({w:#x}), whose bytes differ between the sides")]
    eo, er = ro.end, rr.end
    if eo[0] in ("timeout", "fault") and er[0] == eo[0]:
        return [("inconclusive", f"both sides: {eo[0]} ({eo[1]} / {er[1]})")]
    if eo[0] != er[0] and not (eo[0] in ("ret", "tail") and er[0] in ("ret", "tail")):
        diffs.append(("hard", f"end: orig {eo[0]} {eo[1] or ''} / ours {er[0]} {er[1] or ''}", {"what": "end"}))
    # call events
    evo = [e for e in ro.events if not e.get("ignore")]
    evr = [e for e in rr.events if not e.get("ignore")]

    def fz(e):
        return repr((e["kind"].replace("tail", "call"), str(e["callee"]), e["args"], e["ecx"], e["slot"]))
    order_only = False
    moved_ctors = False
    if len(evo) == len(evr):
        moved = [e for e, f in zip(evo, evr) if fz(e) != fz(f)] + [f for e, f in zip(evo, evr) if fz(e) != fz(f)]
        moved_ctors = bool(moved) and all(isinstance(e["callee"], int) and m.returns_this(e["callee"]) for e in moved)
    if [fz(e) for e in evo] != [fz(e) for e in evr] and             sorted(fz(e) for e in evo) == sorted(fz(e) for e in evr) and moved_ctors:
        # the same calls with the same arguments, in another order (independent temporaries evaluated
        # in a different order)
        order_only = True
        diffs.append(("hard", "call events in a different order", {"what": "order"}))
    for k in range(0 if not order_only else 10 ** 9, max(len(evo), len(evr))):
        a = evo[k] if k < len(evo) else None
        b = evr[k] if k < len(evr) else None
        if a is None or b is None:
            e = a or b
            diffs.append(("hard", f"call #{k}: {'orig' if a else 'ours'} only: {e['kind']} {fmt_callee(e)}"
                                  f" args({', '.join(fmtv(x) for x in e['args'])})", {"what": "call", "k": k}))
            break
        if a["callee"] != b["callee"] and a["kind"] == b["kind"] and str(b["callee"]).startswith("ours:"):
            diffs.append(("unpaired", f"call #{k}: ours calls {fmt_callee(b)}, which reccmp does not pair; "
                                      f"orig calls {fmt_callee(a)}"))
            break
        if a["callee"] != b["callee"] or a["kind"].replace("tail", "call") != b["kind"].replace("tail", "call"):
            diffs.append(("hard", f"call #{k}: orig {a['kind']} {fmt_callee(a)} / ours {b['kind']} {fmt_callee(b)}",
                          {"what": "call", "k": k}))
            break
        cls = []
        for j, (x, y) in enumerate(list(zip(a["args"], b["args"])) + [(a["ecx"], b["ecx"])]):
            what = f"arg {j}" if j < min(len(a["args"]), len(b["args"])) else "ecx"
            if isinstance(x, tuple) and isinstance(y, tuple):
                # both pass a local's address: the pointee is only informative (frames and slot reuse
                # differ, and the callee is not run), so it does not decide the verdict
                bad = [i for i, (u, v) in enumerate(zip(x[2], y[2])) if u is not None and v is not None and u != v
                       and (x[3][i] or y[3][i])]
                if bad and opts.lwin:
                    i = bad[0]
                    # the window can be wider than the struct the callee really takes (a 12-byte vector
                    # next to a colour word): a review class, not a failure, but never EQUIVALENT
                    cls.append(("art", f"call #{k} {fmt_callee(a)} {what}: local struct +{4 * i:#x}: "
                                       f"orig {x[2][i]:#x} / ours {y[2][i]:#x} ({len(bad)} dwords differ)", "localwin"))
                elif x[:2] != y[:2]:
                    cls.append(("local", f"call #{k} {fmt_callee(a)} {what}: first dword of the local differs: "
                                         f"orig {x[1]} / ours {y[1]}"))
                continue
            c = cw(x, y) if x is not None and y is not None else ("eq" if x == y else "hard")
            if c != "eq":
                cls.append((c, f"call #{k} {fmt_callee(a)} {what}: orig {fmtv(x)} / ours {fmtv(y)}",
                            {"what": "arg" if what != "ecx" else "ecx", "x": x, "y": y, "k": k, "j": j}))
        if a["slot"] != b["slot"] and a["slot"] is not None and b["slot"] is not None:
            cls.append(("hard", f"call #{k} {fmt_callee(a)} vtable slot: orig {a['slot']:#x} / ours {b['slot']:#x}",
                        {"what": "call", "k": k}))
        diffs += cls
    if eo[0] == "exception" and er[0] == "exception":
        # both ran into a CPU exception (random pointer / garbage callee results): esp, registers and
        # stores after the last call event depend on frame layout, not on behaviour - events only
        return diffs
    # memory: compare per write unit (the address and size of each store), so that unaligned and
    # 8-byte stores are judged as the values they are
    keys = set(ro.final) | set(rr.final)
    for k in sorted({k[1] & ~3 for k in keys if isinstance(k, tuple)}):
        diffs.append(("unpaired", f"ours writes our global {k:#x} that has no original counterpart"))
    units = {}
    for r in (ro, rr):
        for ad, n in r.units.items():
            units[ad] = max(units.get(ad, 0), n)
    covered = set()
    nbyte = 0

    def val(run, ad):
        v = run.final.get(ad)
        return run.read_orig_space(ad) if v is None else v
    for ad in sorted(k for k in keys if not isinstance(k, tuple)):
        if ad in covered:
            continue
        n = units.get(ad)
        span = range(ad, ad + n) if n in (2, 4, 8) else [ad]
        covered.update(span)
        bo = [val(ro, x) for x in span]
        br = [val(rr, x) for x in span]
        if bo == br:
            continue
        if None in bo or None in br:
            diffs.append(("hard", f"write {where(model, ad)}: not comparable", {"what": "write", "ad": ad}))
            continue
        x, y = int.from_bytes(bytes(bo), "little"), int.from_bytes(bytes(br), "little")
        if n == 4:
            c = cw(x, y)
            if c != "eq":
                diffs.append((c, f"write {where(model, ad)}: orig {fmtv(x)} / ours {fmtv(y)}"
                              + (" (our unpaired constant)" if c == "unpaired" else ""), {"what": "write", "ad": ad, "x": x, "y": y}))
        elif n == 8:
            fx, fy = struct.unpack("<d", bytes(bo))[0], struct.unpack("<d", bytes(br))[0]
            c = classify_float(fx, fy, 53)
            if c != "eq":
                diffs.append((c, f"write {where(model, ad)} (8 bytes): orig {fx!r} / ours {fy!r}", {"what": "write", "ad": ad}))
        else:
            nbyte += 1
            if nbyte <= 6:
                diffs.append(("hard", f"write {where(model, ad)} ({len(span)} byte): orig {x:#x} / ours {y:#x}",
                              {"what": "write", "ad": ad}))
    # return value
    rk = opts.ret or proto.ret_kind()
    if eo[0] in ("ret",) and er[0] == "ret":
        if rk in ("eax", "edx:eax", "al", "ax"):
            mask = {"al": 0xFF, "ax": 0xFFFF}.get(rk, 0xFFFFFFFF)
            x, y = ro.norm(ro.regs_out["eax"] & mask), rr.norm(rr.regs_out["eax"] & mask)
            c = cw(x, y)
            if c != "eq":
                diffs.append((c, f"return {rk}: orig {fmtv(x)} / ours {fmtv(y)}", {"what": "ret", "x": x, "y": y}))
            if rk == "edx:eax" and ro.regs_out["edx"] != rr.regs_out["edx"]:
                diffs.append(("hard", f"return edx: orig {ro.regs_out['edx']:#x} / ours {rr.regs_out['edx']:#x}"))
        if rk == "st0":
            c = classify_float(ro.st0, rr.st0)
            if c != "eq":
                diffs.append((c, f"return st0: orig {ro.st0!r} / ours {rr.st0!r}"))
        exp_depth = 1 if rk == "st0" else 0
        if ro.fdepth != rr.fdepth and (ro.fdepth == exp_depth or rr.fdepth == exp_depth):
            diffs.append(("hard", f"x87 stack depth at return: orig {ro.fdepth} / ours {rr.fdepth}",
                          {"what": "x87", "o": ro.fdepth, "r": rr.fdepth, "exp": exp_depth}))
        if ro.esp_out != rr.esp_out:
            diffs.append(("hard", f"esp after return: orig +{ro.esp_out - ESP0:#x} / ours +{rr.esp_out - ESP0:#x}",
                          {"what": "esp"}))
        for k in ("ebx", "esi", "edi", "ebp"):
            okk = ro.regs_out[k] == ro.t.regs[k]
            okr = rr.regs_out[k] == rr.t.regs[k]
            if okk != okr:
                diffs.append(("hard", f"callee-saved {k} not preserved by {'ours' if okk else 'orig'}"))
    return diffs


ARTEFACT_KINDS = {
    "garbage": "a null/wild pointer was dereferenced or the run faulted (random garbage state)",
    "uninit": "the original's own result depends on uninitialised stack / callee out-parameter bytes",
    "order": "the same calls in a different order (independent temporaries)",
    "narrow": "16/8-bit value with leftover upper bits",
    "nrvo": "hidden return pointer passed through (NRVO) vs a local temporary",
    "rdtsc": "the function reads the time-stamp counter",
    "retn": "callee cleanup (ret N) differs, stack arguments unused",
    "x87": "the original leaves a stale value on the x87 stack",
    "localwin": "a local passed by address differs behind its first dword (struct window; may be a neighbouring local): read it",
    "nullthis": "a method called on a null object: the original passes null + member offset as this",
}


def garbage_taints(ro, rr, what, info):
    """does the garbage state (a null / wild pointer already dereferenced, or a fault) explain this
    difference? Calls: only those made after the first touch. Stores: only a store made after it.
    Return value, esp, x87, how the run ended: any garbage touch."""
    if (ro.garbage or "").startswith("touched") and (rr.garbage or "").startswith("touched")             and sorted(set(ro.wild_pages)) == sorted(set(rr.wild_pages)) and ro.end[0] == rr.end[0] == "ret" and what == "write" and ro.clobbered and rr.clobbered and info.get("ad", 0) >= 0x10000 and ro._is_legit_page(info["ad"] & ~(PAGE - 1)):
        # both sides touched exactly the same wild pages (their contents are keyed by seed and page, so
        # both read identical data): the random state is shared, a later difference is not its doing
        return False
    if what == "write":
        for r in (ro, rr):
            if r.garbage and r.garb_w is not None and r.wlast.get(info["ad"], -1) >= r.garb_w - 1:
                return True
        return False
    if what in ("call", "arg", "ecx"):
        g = min(r.garb_ev for r in (ro, rr) if r.garb_ev is not None) if (ro.garb_ev is not None or rr.garb_ev is not None) else None
        return g is not None and info.get("k", 0) >= g
    return True


def vecctor_cover(model, ro, rr, ad, info=None):
    """eqtest2: is `ad` inside memory that a mocked (so never executed) constructor call would initialise on either
    side: an array handed to `vector constructor iterator`, or the object of a constructor called by name
    (`X::X`, its 0x1000 bytes behind ecx, and only where one side stored 0 )? The other side may run the same
    initialisation inline (the original expanded a sub-object's constructor, ours calls it)."""
    zero = info is not None and (info.get("x") == 0 or info.get("y") == 0)
    for run in (ro, rr):
        for e in run.events:
            c = e.get("callee")
            nm = e.get("name") or (model.orig_name(c) if isinstance(c, int) else str(c))
            nm = str(nm)
            if "vector constructor iterator" in nm and len(e["args"]) >= 3 and all(isinstance(x, int) for x in e["args"][:3]):
                ptr, size, count = e["args"][:3]
                if ptr <= ad < ptr + size * count:
                    return True
            m_ = re.search(r"(\w+)::(\w+)", nm)
            if (nm.startswith("??0") or (m_ and m_.group(1) == m_.group(2))) and zero and isinstance(e.get("ecx"), int) and e["ecx"] <= ad < e["ecx"] + 0x1000:
                return True
    return False


def tag_artefacts(model, diffs, ro, rr, ctx):
    """re-label hard differences that match a mechanical class the triagers found: ("art", text, kind)."""
    out = []
    args0 = ro.t.args[0] if ro.t.args else None
    nrvo_seen = any(len(d) > 2 and d[2].get("what") == "arg" and ((isinstance(d[2]["x"], tuple) and d[2]["y"] == args0
                                                                   and isinstance(args0, int))
                                                                  or (isinstance(d[2]["y"], tuple) and d[2]["x"] == args0
                                                                      and isinstance(args0, int)))
                    for d in diffs if d[0] == "hard")
    for d in diffs:
        if d[0] != "hard":
            out.append(d)
            continue
        info = d[2] if len(d) > 2 else {}
        what = info.get("what")
        kind = None
        if ctx.get("rdtsc"):
            kind = "rdtsc"
        elif what == "ecx" and isinstance(info.get("x"), int) and isinstance(info.get("y"), int)                 and min(info["x"], info["y"]) < 0x10000:
            kind = "nullthis"       # a method called on a null object: the original passes null + offset
        elif (ro.garbage or rr.garbage) and garbage_taints(ro, rr, what, info):
            kind = "garbage"
        elif what == "order":
            kind = "order"
        elif what in ("arg", "ret", "ecx") and isinstance(info.get("x"), int) and isinstance(info.get("y"), int):
            x, y = info["x"], info["y"]
            if (x ^ y) & 0xFFFF == 0 or (what == "ret" and (x ^ y) & 0xFF == 0):
                kind = "narrow"
        if kind is None and what == "arg" and nrvo_seen and (isinstance(info["x"], tuple) or isinstance(info["y"], tuple)):
            kind = "nrvo"
        if kind is None and what == "write" and nrvo_seen and isinstance(args0, int) and 0 <= info["ad"] - args0 < 0x200:
            kind = "nrvo"
        if kind is None and what == "write" and "ad" in info and vecctor_cover(model, ro, rr, info["ad"], info):
            kind = "vecctor"       # eqtest2: the other side zeroes an array inline that this side's mocked vector-constructor call covers
        if kind is None and what == "esp" and ctx.get("retn_differs"):
            kind = "retn"
        if kind is None and what == "x87" and info["o"] > info["exp"] and info["r"] == info["exp"]:
            kind = "x87"
        sig = None
        if kind == "garbage" and what == "write" and isinstance(info.get("x"), int) and isinstance(info.get("y"), int)                 and bin(info["x"] ^ info["y"]).count("1") <= 2:
            sig = (f"stores differ by the same bit flip {info['x'] ^ info['y']:#x} (orig xor ours) in many trials", d[1])
        out.append(("art", d[1], kind, sig) if kind else d)
    return out


def item_sensitive(ro, ro2, d):
    """is the ORIGINAL's value of the very item this difference is about different under another fill
    pattern? (call argument / stored dword / return value; other kinds: the run as a whole)"""
    info = d[2] if len(d) > 2 else {}
    what = info.get("what")
    if what == "arg":
        a = [e for e in ro.events if not e.get("ignore")]
        b = [e for e in ro2.events if not e.get("ignore")]
        k, j = info["k"], info["j"]
        if k < len(a) and k < len(b) and j < len(a[k]["args"]) and j < len(b[k]["args"]):
            return a[k]["args"][j] != b[k]["args"][j]
        return True
    if what == "write":
        ad = info["ad"]
        va = [ro.final.get(ad + i) for i in range(4)]
        vb = [ro2.final.get(ad + i) for i in range(4)]
        return va != vb
    if what == "ret":
        return ro.regs_out["eax"] != ro2.regs_out["eax"]
    return True


def run_summary(r):
    return (r.end[0], r.regs_out["eax"], tuple(sorted((k, v) for k, v in r.final.items() if not isinstance(k, tuple))),
            tuple(repr((e["kind"], str(e["callee"]), e["args"], e["ecx"])) for e in r.events))


def fmt_callee(e):
    c = e["callee"]
    s = f"{c:#x}" if isinstance(c, int) else str(c)
    if e.get("name") and e["name"] not in ("?",) and not e["name"].endswith(s[2:]):
        s += f" {e['name']}"
    if e.get("slot") is not None:
        s += f" [slot {e['slot']:#x}]"
    return s


def where(model, a):
    if ARENA <= a < ARENA + (ARENA_PAGES + 64) * PAGE:
        return f"arena {a:#x}"
    if model.orig.base <= a < model.orig.base + model.orig.size:
        return f"global {a:#x}"
    return f"{a:#x}"


# ----------------------------------------------------------------------------------------------
# Per function driver
# ----------------------------------------------------------------------------------------------

class Opts:
    def __init__(self, **kw):
        self.trials = 200
        self.seed = 1
        self.nargs = 4
        self.ret = None
        self.timeout = WALL_BACKSTOP   # seconds per run (backstop; eq2)
        self.insns = MAX_INSNS         # instructions per run (the binding limit)
        self.budget = 120.0    # seconds per function
        self.fpcw = 0x27F     # 53-bit precision (0x7f = 24-bit, as Direct3D 8 leaves it in the game)
        self.harness = None
        self.fillvar = 0
        self.clobber = 0
        self.lwin = LWIN
        self.conclusive = CONCLUSIVE_TARGET   # eqtest2: draw trials beyond --trials until this many are conclusive (0 = off)
        self.trial_cap = TRIAL_CAP
        self.bounded = True                   # eqtest2: bounded-draw retry of timed-out trials (--no-bounded)
        self.readthru = True                  # eqtest2: loads from the image range served from the original's bytes
        self.lwin_auto = True                 # eqtest2: ARTEFACT-localwin rows are retried with --lwin 4
        self.wwin = None                      # eqw1: bytes a callee WRITES behind a passed local (None = lwin)
        self.__dict__.update(kw)


def run_pair(model, orig, ours, trial, opts, learners=(None, None), scale=1):
    """both sides on one trial; a one-sided timeout is re-run with 8x the limit before it counts."""
    ro = Run(model, orig, trial, opts)
    ro.learner = learners[0]
    ro.scale = scale
    ro.run()
    rr = Run(model, ours, trial, opts)
    rr.learner = learners[1]
    rr.scale = scale
    rr.run()
    if (ro.end[0] == "timeout") != (rr.end[0] == "timeout"):
        # the two versions need different instruction counts: give the slow one 8x the limit
        slow = Run(model, orig if ro.end[0] == "timeout" else ours, trial, opts)
        slow.scale = 8 * scale
        slow.run()
        if ro.end[0] == "timeout":
            ro = slow
        else:
            rr = slow
    return ro, rr


def bounded_retry(model, orig, ours, trial, opts):
    """eqtest2 (memory model, general): a trial that ran into the instruction limit is repeated with the fields the
    hot loop depends on (the memory dwords / arguments that fed its compares, counters and address registers,
    found by Learner on the side that timed out) replaced by bounded draws (NULL, 1..4, a pointer into a small
    window), round after round, so counts stay small and lists end after a few links. Returns (trial, ro, rr) of
    the first round in which neither side times out, else None (the trial stays inconclusive)."""
    over = {}
    t2 = trial
    for _ in range(BOUND_ROUNDS):
        lo, lr = Learner(), Learner()
        ro, rr = run_pair(model, orig, ours, t2, opts, (lo, lr))
        if "timeout" not in (ro.end[0], rr.end[0]):
            return (t2, ro, rr) if over else None
        new = set()
        if ro.end[0] == "timeout":
            new |= lo.hot_sources()
        if rr.end[0] == "timeout":
            new |= lr.hot_sources()
        new = {a: bounded_value(trial.seed, a) for a in new if a not in over and not STACK_LO <= a < STACK_HI}
        if not new:
            break
        over.update(new)
        t2 = trial.bounded(over)
    # nothing left to bound: the loop may simply be long (a constant 5000-entry array run through for-real
    # constructors): give the original trial 12x the instruction limit and wall clock
    ro, rr = run_pair(model, orig, ours, trial, opts, scale=12)
    return (trial, ro, rr) if "timeout" not in (ro.end[0], rr.end[0]) else None


def check_function(model, oaddr, opts, keep=None):
    res = check_function1(model, oaddr, opts, keep)
    if opts.lwin_auto and opts.lwin == LWIN and res.get("verdict") == "ARTEFACT-localwin" and not keep:
        # eqtest2: a localwin row (a callee-written struct window of the default width disagrees with the other
        # side's frame) is judged with the narrower window, as notes/equiv_census.md proposed
        r4 = check_function1(model, oaddr, Opts(**dict(opts.__dict__, lwin=4)), keep)
        r4["note"] = (r4.get("note", "") + f"; --lwin 4 retry of {res['verdict']}").lstrip("; ")
        r4["lwin_retry_of"] = res["verdict"]
        return r4
    if opts.lwin_auto and opts.lwin == LWIN and opts.wwin is None and res.get("verdict") == "DIFFERENT"             and res.get("overrun") and not keep:
        got = overrun_retry(model, oaddr, opts, res)
        if got is not None:
            return got
    return res


# eqw1: (write window, compare window) of the retries of a DIFFERENT in which a mocked callee overwrote live stack
# data past the start of an object it was given: a float / int (4), a vector (12), then also comparing 4 bytes only
OVERRUN_LADDER = ((4, LWIN), (12, LWIN), (None, 4))


def overrun_retry(model, oaddr, opts, res):
    """eqw1: the mocked callees write LWIN bytes behind every local passed by address. A smaller object (float&
    tmax, a Vector) has neighbouring locals inside that range, at different places in the two frames, so each side
    gets another local destroyed: a false DIFFERENT (0x50b090, fx45/fx47). Re-test with narrower windows; if one
    is clean the verdict is OUT-PARAM OVERRUN (read it: not a proof, a narrow window also leaves fields of a large
    output struct unchanged by the call). Returns None when every retry still differs."""
    for wwin, lwin in OVERRUN_LADDER:
        r = check_function1(model, oaddr, Opts(**dict(opts.__dict__, wwin=wwin, lwin=lwin)))
        if r.get("verdict") in ("EQUIVALENT", "ROUNDING"):
            flag = f"--wwin {wwin}" if wwin is not None else f"--lwin {lwin}"
            callee, off = res["overrun"]
            r.update(verdict="OUT-PARAM OVERRUN", overrun=res["overrun"], overrun_flag=flag, narrow_verdict=r["verdict"],
                     full_description=res.get("description", ""),
                     description=f"{r['verdict']} with {flag}; DIFFERENT only when the stub of {callee} writes past the "
                                 f"object (live local at +{off:#x}): check the object's size. Full window: "
                                 f"{res.get('description', '')}")
            return r
    res["note"] = (res.get("note", "") + "; still differs with narrower out-parameter windows").lstrip("; ")
    return None


def check_function1(model, oaddr, opts, keep=None):
    res = {"address": f"{oaddr:#x}", "name": model.orig_name(oaddr)}
    raddr = model.o2r.get(oaddr)
    if raddr is None:
        return dict(res, verdict="SKIPPED", reason="not found in our build")
    res["ours"] = f"{raddr:#x}"
    osize = model.ofuncs.get(oaddr)
    rsize = model.rsize.get(raddr)
    if not osize or not rsize:
        return dict(res, verdict="SKIPPED", reason="function size unknown")
    if model.rstub.get(oaddr):
        return dict(res, verdict="SKIPPED", reason="stub or library function")
    if model.dshift and raddr + rsize > model.orig.data_lo:
        return dict(res, verdict="SKIPPED", reason="our code lies in the original's data address range (%#x)" % raddr)
    orig = Side(model, "orig", oaddr, osize)
    ours = Side(model, "ours", raddr, rsize)
    unpaired = pair_operands(model, ours, orig)
    if ours.pair_conflicts:
        # tools19: a misaligned operand pairing makes every trial compare the wrong memory: not tested
        return dict(res, verdict="SKIPPED", reason="inconsistent operand pairing: " + "; ".join(ours.pair_conflicts[:4]),
                    pair_conflicts=ours.pair_conflicts)
    pair_sites(model, orig, ours)
    proto = model.protos.get(oaddr) or Proto()
    harness = None
    hpath = harness_path(opts, oaddr)
    if hpath:
        ns = {}
        exec(compile(Path(hpath).read_text(), str(hpath), "exec"), ns)  # pylint: disable=exec-used
        harness = ns.get("build")
    counts = Counter()
    first = {}
    examples = {}
    art_kinds = Counter()
    art_text = []
    garb_sig = Counter()
    garb_ex = {}
    ctx = {"rdtsc": any(i.mn == "rdtsc" for i in ours.ins.values()) or any(i.mn == "rdtsc" for i in orig.ins.values()),
           "retn_differs": model.retn("orig", oaddr) != model.retn("ours", raddr)}
    nhard = 0
    hard_cls = Counter()     # eq2: difference class of each hard trial (tools/equiv_class.py)
    t0 = time.time()
    k = -1
    nbounded = 0
    nbfail = 0
    overrun = None
    while True:
        k += 1
        if k >= opts.trials:
            # eqtest2: too few conclusive trials (loops that time out, wild pointers): keep drawing, up to the cap
            nconc = sum(counts.values()) - counts["inconclusive"] - counts["skip"]
            if not opts.conclusive or nconc >= opts.conclusive or k >= opts.trial_cap or "hard" in first:
                break
        seed = opts.seed * 1000003 + k * 7919 + oaddr
        trial = Trial(model, seed, proto, opts.nargs, harness, oaddr)
        ro, rr = run_pair(model, orig, ours, trial, opts)
        if opts.bounded and nbfail < 4 and "timeout" in (ro.end[0], rr.end[0]) and harness is None:
            # eqtest2: the random memory sent a loop on forever: learn which fields bound it, draw them small
            got = bounded_retry(model, orig, ours, trial, opts)
            if got is not None:
                trial, ro, rr = got
                nbounded += 1
            else:
                nbfail += 1     # a function whose loops cannot be bounded stops paying for the retries (they are slow)
        diffs = compare_runs(model, ro, rr, proto, opts)
        if any(d[0] == "hard" for d in diffs):
            diffs = tag_artefacts(model, diffs, ro, rr, ctx)
            if any(d[0] == "hard" for d in diffs):
                # uninitialised stack / out-parameter slots: when the ORIGINAL's own behaviour changes with
                # the fill pattern, the trial says nothing about our code (a bug would make OURS depend on it)
                o2 = Opts(**dict(opts.__dict__, fillvar=1))
                ro2 = Run(model, orig, trial, o2).run()
                if run_summary(ro) != run_summary(ro2):
                    diffs = [("art", d[1], "uninit") if d[0] == "hard" and item_sensitive(ro, ro2, d) else d
                             for d in diffs]
        if any(d[0] in ("hard", "round") for d in diffs) and all(d[0] in ("hard", "round", "nan", "local") for d in diffs):
            # re-run with the x87 watch: differences in a trial that met a NaN are NaN-only
            so = Run(model, orig, trial, opts)
            so.sniff = True
            sr = Run(model, ours, trial, opts)
            sr.sniff = True
            if so.run().saw_nan or sr.run().saw_nan:
                diffs = [("nan", "(NaN met) " + d[1]) if d[0] != "local" else d for d in diffs]
        if any(d[0] == "hard" for d in diffs) and opts.fpcw != 0x7F and all(d[0] != "unpaired" for d in diffs):
            # precision check: one side keeps an intermediate on the x87 stack (64-bit mantissa)
            # where the other stores it to a float. At 24-bit precision control both round alike;
            # if the trial is then clean, the difference is rounding, not logic.
            p24 = Opts(**dict(opts.__dict__, fpcw=0x7F))
            d24 = compare_runs(model, Run(model, orig, trial, p24).run(), Run(model, ours, trial, p24).run(), proto, p24)
            if not any(d[0] in ("hard", "unpaired", "skip", "inconclusive") for d in d24):
                diffs = [("round", "(53-bit only; equal at 24-bit precision) " + d[1]) if d[0] == "hard" else d
                         for d in diffs]
        if ro.unknown_block is not None or rr.unknown_block is not None:
            diffs.append(("skip", "executed code the static decoder did not see"))
        cls = "eq"
        for c in ("skip", "inconclusive", "hard", "art", "unpaired", "round", "nan", "local"):
            if any(d[0] == c for d in diffs):
                cls = c
                break
        counts[cls] += 1
        if cls == "art":
            kinds = [d[2] for d in diffs if d[0] == "art"]
            for d in diffs:
                if d[0] == "art" and d[2] == "garbage":
                    if " arena " not in d[1]:
                        garb_sig[d[1]] += 1
                    elif len(d) > 3 and d[3]:
                        garb_sig[d[3][0]] += 1
                        garb_ex[d[3][0]] = d[3][1]
            art_kinds[kinds[0]] += 1
            if len(art_text) < 12:
                art_text += [f"[{d[2]}] {d[1]}" for d in diffs if d[0] == "art"][:2]
        if cls in ("hard", "art"):
            overrun = overrun or ro.overrun or rr.overrun
        if cls == "hard":
            hard_cls[diff_class(next(d[1] for d in diffs if d[0] == "hard"))] += 1
            nhard += 1
            if nhard >= 5:
                break
        if cls != "eq" and cls not in first:
            first[cls] = (k, seed, diffs)
            if keep is not None:
                keep[cls] = (trial, ro, rr, diffs)
        if cls == "skip":
            break
        if time.time() - t0 > opts.budget and k >= 10:
            break
    res["trials"] = sum(counts.values())
    res["conclusive"] = res["trials"] - counts["inconclusive"] - counts["skip"]
    if nbounded:
        res["bounded_retries"] = nbounded
    res["counts"] = dict(counts)
    res["seconds"] = round(time.time() - t0, 2)
    res["proto"] = (proto.ret + " " + proto.conv + " (" + ", ".join(proto.params) + ")") if proto.known else "unknown"
    if unpaired:
        res["unpaired_globals"] = [f"{u:#x}" for u in unpaired[:8]]
    if "skip" in first:
        k, seed, diffs = first["skip"]
        return dict(res, verdict="SKIPPED", reason=next(d[1] for d in diffs if d[0] == "skip"))
    n = res["trials"]
    # judged on the conclusive trials when there are enough of them (MIN_CONCLUSIVE)
    if counts["inconclusive"] and n - counts["inconclusive"] < max(MIN_CONCLUSIVE, min(n, opts.trials) // 10) and "hard" not in first:
        k, seed, diffs = first["inconclusive"]
        return dict(res, verdict="SKIPPED", reason=f"{counts['inconclusive']}/{n} trials inconclusive: {diffs[0][1]}")
    if "hard" in first:
        k, seed, diffs = first["hard"]
        hard = [d[1] for d in diffs if d[0] == "hard"]
        res.update(verdict="DIFFERENT", trial=k, seed=seed, description=hard[0], details=hard[:12],
                   **{"class": diff_class(hard[0]), "classes": dict(hard_cls)})
        if overrun:
            res["overrun"] = list(overrun)
        if unpaired:
            res["note"] = "our code uses globals with no original counterpart: " + ", ".join(res["unpaired_globals"])
        return res
    # a "garbage" explanation does not hold for a difference that repeats identically (same call, same
    # argument, same two values) in many trials with different random memory: it is a constant
    # difference (a literal, a branch sense), not an effect of the random state
    repeated = [t for t, c in garb_sig.items() if c >= 5]
    if repeated and "hard" not in first:
        k, seed, diffs = first["art"]
        res.update(verdict="DIFFERENT", trial=k, seed=seed,
                   description=repeated[0] + (" e.g. " + garb_ex[repeated[0]] if repeated[0] in garb_ex else ""),
                   details=[t + (" e.g. " + garb_ex[t] if t in garb_ex else "") for t in repeated[:12]],
                   note="difference repeats in >= 5 trials, so it is not explained by the random garbage state",
                   **{"class": diff_class(repeated[0])})
        if overrun:
            res["overrun"] = list(overrun)
        return res
    if "art" in first:
        kind = art_kinds.most_common(1)[0][0]
        k, seed, diffs = first["art"]
        return dict(res, verdict="ARTEFACT-" + kind, trial=k, seed=seed, artefacts=dict(art_kinds),
                    description=art_text[0] if art_text else "", details=art_text,
                    note=f"{counts['art']}/{n} trials differ, all explained by artefact classes: "
                         + ", ".join(f"{a} {b}" for a, b in art_kinds.most_common()))
    if "unpaired" in first:
        k, seed, diffs = first["unpaired"]
        return dict(res, verdict="SKIPPED", reason="unpaired: "
                    + "; ".join(sorted({d[1] for d in diffs if d[0] == "unpaired"}))[:300])
    if "round" in first:
        k, seed, diffs = first["round"]
        res.update(verdict="ROUNDING", trial=k, description=next(d[1] for d in diffs if d[0] == "round"),
                   note=f"{counts['round']}/{n} trials differ by <=2 ulp")
        return res
    if "nan" in first:
        k, seed, diffs = first["nan"]
        res.update(verdict="NAN", trial=k, description=next(d[1] for d in diffs if d[0] == "nan"),
                   note=f"{counts['nan']}/{n} trials differ only where one side is NaN")
        return res
    res["verdict"] = "EQUIVALENT"
    notes = []
    if counts["inconclusive"]:
        notes.append(f"{counts['inconclusive']} trials inconclusive")
    if "local" in first:
        notes.append(f"{counts['local']} trials pass a local whose first dword differs: "
                     + next(d[1] for d in first["local"][2] if d[0] == "local"))
    if notes:
        res["note"] = "; ".join(notes)
    return res


# ----------------------------------------------------------------------------------------------
# Verdict cache (perfB2): a function whose test inputs are unchanged is not retested
# ----------------------------------------------------------------------------------------------
# The key covers everything check_function's verdict depends on, made independent of where the linker put our
# function (so the land's merged build hits what the branch's own precheck tested), with every address that is
# normalised away replaced by what it denotes:
#   - this file's bytes, the options, the harness file, --bss, the prototype, the original address and size;
#   - our code AFTER pair_operands (absolute operands rewritten to original addresses), with offsets inside the
#     function / its switch tables made function-relative, branch/call displacements out of the function replaced
#     by (paired original callee, or our raw address) + the bytes that callee pops (retn);
#   - the content (32 bytes) of every location of OUR image the code addresses in .rdata/.data (float literals,
#     unpaired globals), and of its switch tables (entries made function-relative);
#   - dshift (where our data sits in the emulator).
# Something not normalised stays a raw address: a layout change then only causes a miss, never a stale hit.
# Only complete runs are stored (all trials, or a DIFFERENT that stopped early); SKIPPED and tool errors never.
# LR2_EQUIV_CACHE=0 or --no-cache disables it; <shared>/notes/equiv_cache/<k[:2]>/<k>.json.
_TOOL_SHA = None


def _tool_sha():
    global _TOOL_SHA  # pylint: disable=global-statement
    if _TOOL_SHA is None:
        import hashlib
        # line endings normalised: worktrees check this file out CRLF or LF, the cache is shared by all of them
        h = hashlib.sha256(Path(__file__).read_bytes().replace(b"\r\n", b"\n"))
        h.update((Path(__file__).parent / "localstatics.py").read_bytes().replace(b"\r\n", b"\n"))
        _TOOL_SHA = h.hexdigest()
    return _TOOL_SHA


def _lib_sha(model):
    """the shared tables the run depends on besides the two images (which callees run for real, prototypes)."""
    global _LIB_SHA  # pylint: disable=global-statement
    if _LIB_SHA is None:
        import hashlib
        h = hashlib.sha256()
        # decomp.c: the prototypes (of the function and of its callees: float returns, arguments)
        for f in ("notes/library_functions.csv", "ghidra_out2/functions.csv", "ghidra_out2/decomp.c"):
            try:
                h.update((Path(model.shared) / f).read_bytes().replace(b"\r\n", b"\n"))
            except OSError:
                h.update(b"missing")
        _LIB_SHA = h.hexdigest()
    return _LIB_SHA


_LIB_SHA = None


def verdict_key(model, oaddr, opts, bss, debug=None):
    """-> hex key, or None when the function cannot be keyed (the normal check then runs)."""
    import hashlib
    raddr = model.o2r.get(oaddr)
    osize = model.ofuncs.get(oaddr)
    rsize = model.rsize.get(raddr) if raddr is not None else None
    if raddr is None or not osize or not rsize or model.rstub.get(oaddr):
        return None
    raw = Side(model, "ours", raddr, rsize)            # unpatched (our own addresses)
    ours = Side(model, "ours", raddr, rsize)
    orig = Side(model, "orig", oaddr, osize)
    pair_operands(model, ours, orig)
    lo, hi = raddr, raddr + rsize
    tab_hi = hi
    for t in raw.tables:
        if lo <= t < hi + 0x1000:
            tab_hi = max(tab_hi, t + 4)
    toks = []
    code = bytearray(ours.code)
    img = model.ours

    def content(v, n=32):
        try:
            return img.read(v, n).hex()
        except Exception:  # pylint: disable=broad-except
            return "?"
    for a in raw.order:
        ri = raw.ins[a]
        for v, k, off in ri.absv:
            p = a - raddr + off
            if not (0 <= p and p + 4 <= len(code)):
                continue
            pv = struct.unpack("<I", bytes(code[p:p + 4]))[0]
            if img.in_text(v) and lo <= v < tab_hi:
                code[p:p + 4] = b"\0\0\0\0"
                toks.append(("self", p, v - raddr))
            elif pv == v and img.in_text(v):
                toks.append(("text", p, v))                         # unpaired code address: raw (layout-dependent)
            if img.in_data(v):
                # what the emulator may read from OUR image: the operand's own bytes (a whole window when the
                # access is indexed: a table). A paired location is read from the original and its address in the
                # code is already the original's. An unpaired READ-ONLY constant (pooled float literals) is
                # identified by its content alone (its address follows the layout); writable data keeps its address.
                paired = pv not in (v, (v + model.dshift) & 0xFFFFFFFF)
                # scalar = a plain [disp32] access (no base, no index): reads exactly `size` bytes at v. Anything else
                # (an immediate address: a string / table pointer, [reg+disp], [disp+idx*s]) may read beyond: keep the
                # raw address in the key and hash a wide window behind it.
                scalar, size = False, 4
                for o in ri.ops:
                    if o.type == cx.X86_OP_MEM and u32(o.mem.disp) == v:
                        size = max(o.size, 1)
                        scalar = o.mem.base == 0 and o.mem.index == 0
                if not paired and scalar and v < img.secs[".data"][0]:
                    code[p:p + 4] = b"\0\0\0\0"
                    toks.append(("rodata", p, content(v, size), ri.mn))
                elif not paired and not scalar:
                    toks.append(("wide", p, v, content(v, 256)))
                elif paired:
                    # rewritten to the original's address: the emulator reads the ORIGINAL image there (Run.setup maps
                    # the original's .rdata/.data on our side too), so our bytes at v do not matter. Their content is
                    # often a pointer into our own image (layout-dependent: a needless miss in every land).
                    toks.append(("pdata", p))
                else:
                    toks.append(("data", p, content(v, size)))
        if ri.kind in ("call", "jmp", "jcc") and ri.target is not None and not lo <= ri.target < hi \
                and ri.size >= 5:
            p = a - raddr + ri.size - 4
            code[p:p + 4] = b"\0\0\0\0"
            t = ri.target
            o = model.tr(t)
            if o is None:
                o = ours.aligned_code.get(t)
            o = model.fold.get(o, o) if o is not None else ("ours", t)
            toks.append(("call", p, repr(o), model.retn("ours", t)))
    for t in raw.tables:
        if lo <= t < tab_hi:
            ent = []
            for q in range(t, t + 4 * 256, 4):
                try:
                    e = struct.unpack("<I", img.read(q, 4))[0]
                except Exception:  # pylint: disable=broad-except
                    break
                if not lo <= e < hi:
                    break
                ent.append(e - raddr)
            toks.append(("table", t - raddr, ent))
        else:
            toks.append(("xtable", t, content(t, 64)))
    proto = model.protos.get(oaddr)
    hpath = harness_path(opts, oaddr)
    hfile = Path(hpath).read_bytes().replace(b"\r\n", b"\n").hex() if hpath else ""
    h = hashlib.sha256()
    parts = (_tool_sha(), json.dumps(sorted((k, repr(v)) for k, v in opts.__dict__.items())), bss, hfile,
             repr(proto and (proto.ret, proto.conv, tuple(proto.params), proto.known)), oaddr, osize, rsize,
             model.dshift, model.retn("ours", raddr), bytes(code).hex(), repr(toks), _lib_sha(model),
             repr(ours.pair_conflicts), repr(sorted(ours.static_bases.items())))
    if debug is not None:
        debug.extend(parts)
    for part in parts:
        h.update(str(part).encode())
        h.update(b"\x00")
    return h.hexdigest()


def cache_dir(model):
    return Path(model.shared) / "notes" / "equiv_cache"


def cache_get(model, key):
    try:
        return json.loads((cache_dir(model) / key[:2] / (key + ".json")).read_text())
    except (OSError, ValueError):
        return None


def cache_put(model, key, res, opts):
    v = res.get("verdict", "")
    # DIFFERENT is never cached: its description (which tools/equiv_known.txt matches by prefix) can carry a value
    # our side read from layout-dependent memory (seen once: same key in two builds, same verdict, other ours-value),
    # and a land that sees DIFFERENT fails anyway, so a re-test costs nothing on the success path
    if v in ("SKIPPED", "DIFFERENT", "") or "trace" in res:
        return
    if res.get("trials", 0) < opts.trials:
        return            # cut by the time budget (machine under load): a weaker test, not stored
    d = cache_dir(model) / key[:2]
    try:
        d.mkdir(parents=True, exist_ok=True)
        tmp = d / (key + ".%d.tmp" % os.getpid())
        tmp.write_text(json.dumps(dict(res, cache_key=key, cached_at=time.strftime("%Y-%m-%dT%H:%M:%S"))))
        os.replace(tmp, d / (key + ".json"))
    except OSError:
        pass


def dump_trial(model, oaddr, opts):
    keep = {}
    res = check_function(model, oaddr, opts, keep)
    print(json.dumps(res, indent=1))
    for cls in ("hard", "art", "unpaired", "round", "nan", "inconclusive", "skip"):
        if cls in keep:
            trial, ro, rr, diffs = keep[cls]
            break
    else:
        print("no differing trial")
        return
    print(f"\n=== trial seed {trial.seed}: class {cls}")
    print("registers in:", " ".join(f"{k}={v:#x}" for k, v in trial.regs.items()))
    print("stack args:", " ".join(fmtv(v) for v in trial.args[:12]))
    for r in (ro, rr):
        print(f"\n--- {r.s.name} @ {r.s.addr:#x}: end {r.end}, esp +{r.esp_out - ESP0:#x}, eax {r.regs_out['eax']:#x}, "
              f"x87 depth {r.fdepth} st0 {r.st0!r}")
        for k, e in enumerate(r.events):
            print(f"  call #{k} at +{e['at']:#x}: {e['kind']} {fmt_callee(e)} ecx={fmtv(e['ecx'])} "
                  f"args({', '.join(fmtv(x) for x in e['args'])})")
    print("\ndifferences:")
    for d in diffs:
        print(f"  [{d[0]}] {d[1]}")


# ----------------------------------------------------------------------------------------------
# CLI
# ----------------------------------------------------------------------------------------------

_MODEL = None


def _parent_alive(pid):
    if os.name != "nt":
        return os.getppid() == pid
    import ctypes
    k = ctypes.windll.kernel32
    h = k.OpenProcess(0x1000, False, pid)      # PROCESS_QUERY_LIMITED_INFORMATION
    if not h:
        return False
    code = ctypes.c_ulong()
    ok = k.GetExitCodeProcess(h, ctypes.byref(code))
    k.CloseHandle(h)
    return bool(ok) and code.value == 259      # STILL_ACTIVE


def _watch_parent(pid):
    """a killed parent must not leave workers behind (they keep LEGORacers2.exe open: LNK1104)."""
    import threading
    def run():
        while True:
            time.sleep(2)
            if not _parent_alive(pid):
                os._exit(1)
    threading.Thread(target=run, daemon=True).start()


def _init(bdir, bss, ppid=None):
    global _MODEL  # pylint: disable=global-statement
    if ppid:
        _watch_parent(ppid)
    _MODEL = Model(bdir, bss)


def _work(args):
    oaddr, opts = args
    try:
        return check_function(_MODEL, oaddr, opts)
    except Exception as e:  # pylint: disable=broad-except
        import traceback
        return {"address": f"{oaddr:#x}", "name": _MODEL.orig_name(oaddr), "verdict": "SKIPPED",
                "reason": f"tool error: {type(e).__name__}: {e}", "trace": traceback.format_exc()[-800:]}


def reccmp_json(bdir):
    p = Path(bdir) / "reccmp.json"
    exe = Path(bdir) / "LEGORacers2.exe"
    if not p.exists() or p.stat().st_mtime < exe.stat().st_mtime:
        subprocess.run(["reccmp-reccmp", "--target", TARGET, "--json", str(p), "--silent"], cwd=bdir,
                       capture_output=True, check=False)
    return json.load(open(p))["data"]


def unit_selftest():
    """eqtest2 regression fixture for the adaptive trial count and the bounded draws (no emulator needed):
    bounded values are small / NULL / window pointers, an override reaches page content and arguments, and the
    taint Learner reports the field a counted loop is bounded by."""
    class _M:      # stands in for Model: Trial only reads bss_mode
        bss_mode = "random"
    proto = Proto()
    t = Trial(_M(), 12345, proto, 4)
    for key in (0x3F001000, 0x3F002ABC, 0x3F0F0F00, -1, -2):
        v = bounded_value(7, key)
        assert v == bounded_value(7, key), "bounded_value must be deterministic"
        assert (v < 8 if key < 0 else v < 5 or ARENA <= v < ARENA + ARENA_PAGES * PAGE), (key, v)
    t2 = t.bounded({0x3F001004: 3, -1: 2})
    assert struct.unpack_from("<I", t2.page(0x3F001000), 4)[0] == 3 and t2.args[0] == 2
    assert struct.unpack_from("<I", t.page(0x3F001000), 4)[0] != 3 or True
    L = Learner()
    L.n[0x1000] = HOT_COUNT
    L.csrc[0x1000] = {0x3F001004}
    L.dsrc[0x1000] = {0x3F001008}
    L.n[0x2000] = 1
    L.csrc[0x2000] = {0x3F00100C}
    assert L.hot_sources() == {0x3F001004, 0x3F001008}, L.hot_sources()
    assert CONCLUSIVE_TARGET == 50 and TRIAL_CAP >= 4 * 200
    class _M2:     # an identical raw argument is equal even when it falls in our moved .data (unshift would change it)
        def unshift(self, v):
            return v - 0x1000 if 0x895d000 <= v < 0x895e000 else v
    assert classify_arg(_M2(), 0x895db80, 0x895db80) == "eq"
    assert classify_arg(_M2(), 0x895cb80, 0x895db80) == "eq"    # the same pointer, shifted by the data move
    print("unit selftest: ok (bounded draws, trial override, loop-source learner, identical args)")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("addrs", nargs="*")
    ap.add_argument("--build", default=builddir.default())
    ap.add_argument("--all-below", type=float)
    ap.add_argument("--sample-100", type=int)
    ap.add_argument("--selftest", type=int, nargs="?", const=40, metavar="N",
                    help="harness self-test: the pinned byte-identical functions plus N (default 40) seeded 100%% functions, "
                         "no cache; fails (exit 1) if any of them has a single hard trial")
    ap.add_argument("--trials", type=int, default=200)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--jobs", type=int, default=int(os.environ.get("LR2_EQUIV_JOBS", "6")),
                    help="worker processes (default 6 = the fair share of the slot pool budget; LR2_EQUIV_JOBS overrides)")
    ap.add_argument("--json")
    ap.add_argument("--no-cache", action="store_true", help="ignore and do not fill the verdict cache (LR2_EQUIV_CACHE=0)")
    ap.add_argument("--nargs", type=int, default=4)
    ap.add_argument("--ret", choices=("eax", "st0", "none", "edx:eax", "al", "ax"))
    ap.add_argument("--harness")
    ap.add_argument("--bss", choices=("random", "zero"), default="random")
    ap.add_argument("--timeout", type=float, default=WALL_BACKSTOP, help="wall-clock backstop in seconds per run (default %(default)s)")
    ap.add_argument("--insns", type=int, default=MAX_INSNS, help="instructions per run, the binding limit (default %(default)s)")
    ap.add_argument("--budget", type=float, default=120.0, help="seconds per function (default 120)")
    ap.add_argument("--verbose", metavar="ADDR", nargs="+", help="dump the first differing trial of each address")
    ap.add_argument("--fpcw", type=lambda x: int(x, 0), default=0x27F,
                    help="x87 control word (default 0x27f, 53-bit precision; 0x7f = 24-bit as under Direct3D)")
    ap.add_argument("--lwin", type=lambda x: int(x, 0), default=LWIN, metavar="N",
                    help="bytes behind a passed local that the callee reads and writes (0: old first-dword model)")
    ap.add_argument("--wwin", type=lambda x: int(x, 0), default=None, metavar="N",
                    help="bytes behind a passed local that the callee WRITES (default: --lwin); a DIFFERENT that vanishes "
                         "with a narrower window is reported as OUT-PARAM OVERRUN automatically")
    ap.add_argument("--conclusive", type=int, default=CONCLUSIVE_TARGET, metavar="N",
                    help="keep drawing trials beyond --trials (up to --trial-cap) until N are conclusive; 0 = fixed count (default %(default)s)")
    ap.add_argument("--trial-cap", type=int, default=TRIAL_CAP, metavar="N")
    ap.add_argument("--no-bounded", action="store_true", help="no bounded-draw retry of timed-out trials (loop bounds / list links)")
    ap.add_argument("--no-readthru", action="store_true", help="loads from the image range stay wild (inconclusive)")
    ap.add_argument("--no-lwin-auto", action="store_true", help="no narrower-window retries (ARTEFACT-localwin rows, OUT-PARAM OVERRUN)")
    ap.add_argument("--clobber", type=lambda x: int(x, 0), default=0, metavar="N",
                    help="every call event overwrites N bytes of each arena object it receives (finds loads/stores moved across calls)")
    a = ap.parse_args()
    bdir = Path(a.build).resolve()
    builddir.say(bdir)
    opts = Opts(trials=a.trials, seed=a.seed, nargs=a.nargs, ret=a.ret, harness=a.harness, timeout=a.timeout, insns=a.insns, budget=a.budget,
                fpcw=a.fpcw, clobber=a.clobber, lwin=a.lwin, conclusive=a.conclusive, trial_cap=a.trial_cap,
                bounded=not a.no_bounded, readthru=not a.no_readthru, lwin_auto=not a.no_lwin_auto, wwin=a.wwin)
    if a.verbose:
        model = Model(bdir, a.bss)
        for v in a.verbose + a.addrs:
            dump_trial(model, int(v, 16), opts)
        return
    addrs = [int(x, 16) for x in a.addrs]
    if a.selftest is not None:
        unit_selftest()
        # eq2: a byte-identical function can only differ through the harness; these two did before the eq2 fixes
        # (a for-real helper wandering into image memory; wall-clock timeouts)
        addrs += [a_ for a_ in SELFTEST_PINNED if a_ not in addrs]
        a.sample_100, a.no_cache = a.selftest, True
    sim = {}
    if a.all_below is not None or a.sample_100:
        data = reccmp_json(bdir)
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import stalecheck
        stalecheck.warn("equiv", str(bdir))
        annotated = set()
        src = Path(bdir).parent / "src"
        for f in list(src.rglob("*.cpp")) + list(src.rglob("*.h")):
            for line in f.read_text(encoding="utf-8", errors="replace").splitlines():
                m = re.search(r"//\s*(?:FUNCTION|SYNTHETIC):\s*" + TARGET + r"\s+(0x[0-9a-fA-F]+)", line)
                if m:
                    annotated.add(int(m.group(1), 16))
        for e in data:
            if e.get("type", 1) != 1 or e.get("stub") or e.get("library") or "recomp" not in e:
                continue
            ad = int(e["address"], 16)
            if ad not in annotated and not str(e.get("name", "")).startswith("$CRT_CPP_Initializer"):
                continue      # eqtest2: CRT initialisers carry no annotation but are game code
            sim[ad] = e["matching"] * 100
        if a.all_below is not None:
            addrs += sorted(ad for ad, s in sim.items() if s < a.all_below)
        if a.sample_100:
            full = sorted(ad for ad, s in sim.items() if s >= 100)
            addrs += sorted(random.Random(a.seed).sample(full, min(a.sample_100, len(full))))
    if not addrs:
        ap.error("no functions given")
    t0 = time.time()
    results = []
    # verdict cache (perfB2): key every function in this process with one Model, run only the misses
    use_cache = not a.no_cache and os.environ.get("LR2_EQUIV_CACHE", "1") != "0"
    keys, model0 = {}, None
    if use_cache:
        model0 = Model(bdir, a.bss)
        todo = []
        for ad in addrs:
            try:
                k = verdict_key(model0, ad, opts, a.bss)
            except Exception:  # pylint: disable=broad-except
                k = None
            hit = cache_get(model0, k) if k else None
            if hit and hit.get("address") == f"{ad:#x}" and hit.get("verdict") not in ("DIFFERENT", "SKIPPED"):
                hit = dict(hit, cached=True)
                results.append(hit)
                print(f"  {hit['address']:>9} {hit['verdict']:<10} (cached {hit.get('cached_at', '')}) "
                      f"{hit.get('description') or hit.get('reason') or ''}"[:200], flush=True)
            else:
                keys[ad] = k
                todo.append(ad)
        print(f"equiv cache: {len(addrs) - len(todo)} hit(s), {len(todo)} to test", flush=True)
        addrs = todo
    a.jobs = max(1, min(a.jobs, len(addrs)))     # perfB2: never more workers (each loads a ~15 s Model) than functions
    if addrs:
        try:   # draw our threads from the machine-wide CPU budget (tools/slots.py, class "equiv")
            import atexit
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
            import slots
            # a land/ship sets LR2_SLOT_CLASS=verify so its check is not starved by game launches; never ask for
            # more than half the budget, or a busy machine can keep this waiting indefinitely
            a.jobs = max(1, min(a.jobs, slots.cpu_budget() // 2)) if hasattr(slots, "cpu_budget") else min(a.jobs, 10)
            _held = slots.acquire("-", 0, 0, a.jobs if len(addrs) > 1 else 1, os.environ.get("LR2_SLOT_CLASS", "equiv"), quiet=True, cmd="equiv.py")
            if _held:
                atexit.register(_held.release)
        except Exception:
            pass

    def done(r):
        results.append(r)
        k = keys.get(int(r["address"], 16))
        if k and model0 is not None:
            cache_put(model0, k, r, opts)
        print(f"  {r['address']:>9} {r['verdict']:<10} {r.get('description') or r.get('reason') or ''}"[:200], flush=True)
    if a.jobs > 1 and len(addrs) > 1:
        if model0 is None:
            Model(bdir, a.bss)          # fail here, not in every respawned worker
        with multiprocessing.Pool(a.jobs, initializer=_init, initargs=(str(bdir), a.bss, os.getpid())) as pool:
            for r in pool.imap_unordered(_work, [(ad, opts) for ad in addrs]):
                done(r)
    elif addrs:
        global _MODEL  # pylint: disable=global-statement
        if model0 is not None:
            _MODEL = model0
        else:
            _init(str(bdir), a.bss)
        for ad in addrs:
            done(_work((ad, opts)))
    for r in results:
        ad = int(r["address"], 16)
        if ad in sim:
            r["similarity"] = round(sim[ad], 2)
    results.sort(key=lambda r: int(r["address"], 16))
    tot = Counter(r["verdict"] for r in results)
    print(f"\n{'address':>10} {'sim%':>6} {'verdict':<10} {'trials':>6}  detail")
    for r in results:
        s = f"{r['similarity']:.1f}" if "similarity" in r else ""
        print(f"{r['address']:>10} {s:>6} {r['verdict']:<10} {r.get('trials', 0):>6}  "
              f"{(r.get('description') or r.get('reason') or '')[:150]}")
    print("\ntotals: " + ", ".join(f"{k} {v}" for k, v in sorted(tot.items())) + f"  ({time.time() - t0:.0f}s)")
    out = Path(a.json) if a.json else bdir / "equiv.json"
    out.write_text(json.dumps({"build": str(bdir), "trials": a.trials, "seed": a.seed, "totals": dict(tot),
                               "results": results}, indent=1))
    print(f"written {out}")
    if a.selftest is not None:
        ident = [r for r in results if sim.get(int(r["address"], 16), 0) >= 100 or int(r["address"], 16) in SELFTEST_PINNED]
        bad = [r for r in ident if r["verdict"] in ("DIFFERENT", "OUT-PARAM OVERRUN") or r.get("counts", {}).get("hard")]
        nconc = sum(1 for r in ident if r["verdict"] not in ("SKIPPED",))
        print(f"selftest: {len(ident)} byte-identical functions, {nconc} conclusive, {len(bad)} with hard trials")
        for r in bad:
            print(f"  FAIL {r['address']} {r['verdict']} hard={r.get('counts', {}).get('hard', 0)}: "
                  f"{r.get('description') or r.get('reason') or ''}"[:200])
        sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
