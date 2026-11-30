"""Scoring a candidate .obj against the original exe with reccmp's OWN comparator.

The full build (build dir with LEGORacers2.exe/.pdb/.map and reccmp-build.yml) is loaded once with
reccmp's Compare.from_target (the database `reccmp-reccmp` uses). For a candidate:
  1. take the function's COMDAT section from the candidate .obj (bytes + relocations);
  2. "link" it in place: put it at the address the function has in the full build, and patch every
     relocation with the full build's address of its target symbol (.map: publics and statics by
     object; section-relative relocations through the same object's section bases, derived from the
     baseline object; the function's own section -> its own address);
  3. hand those bytes to reccmp's FunctionComparator.compare_function, with the recompiled image's
     read() overlaid for that range, so sanitising (placeholders, names, jump tables, assert fixup,
     effective-match detection) is exactly reccmp's.
Score = reccmp's match_ratio; perfect = ratio == 1.0 (reccmp prints 100%). An "effective match"
(register swap only) is reported separately and is NOT perfect.
Unresolvable symbols (a candidate referencing something the full build does not contain) get
unique fake addresses outside the image (reccmp would show placeholders / raw values).
"""
import logging
import os
import re
import struct
import threading

from . import coff

MAP_RE = re.compile(r"^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f\s+)?(i\s+)?(\S.*)?$")
TARGET = "LEGORACERS2"
ABSOLUTE = {"__except_list": 0}  # CRT absolute symbols the .map does not list


def parse_map(path):
    pub, by_obj = {}, {}
    static = False
    for line in open(path, errors="replace"):
        if line.startswith(" Static symbols"):
            static = True
        m = MAP_RE.match(line)
        if not m or m.group(1) == "0000":
            continue
        addr, name, obj = int(m.group(4), 16), m.group(3), (m.group(7) or "").strip()
        objn = obj.split(":")[-1]
        by_obj[(name, objn)] = addr
        if not static:
            pub.setdefault(name, addr)
    return pub, by_obj


class FakeMatch:
    def __init__(self, real, recomp_size):
        self.real = real
        self.orig_addr, self.recomp_addr, self.name = real.orig_addr, real.recomp_addr, real.name
        self._rsize = recomp_size

    def size(self, image_id):
        from reccmp.types import ImageId
        if image_id == ImageId.RECOMP:
            return self._rsize
        return self.real.size(image_id)

    def max_size(self, image_id):
        return self.real.max_size(image_id)

    def get(self, k, d=None):
        return self.real.get(k, d)


class Target:
    """Everything needed to score one function."""

    def __init__(self, scorer, orig_addr):
        self.scorer = scorer
        self.orig_addr = orig_addr
        m = scorer.db.get_one_match(orig_addr)
        if m is None or m.recomp_addr is None:
            raise LookupError("0x%x is not paired by reccmp" % orig_addr)
        self.match = m
        self.recomp_addr = m.recomp_addr
        self.name = m.name
        cands = scorer.addr2sym.get(self.recomp_addr, [])
        if not cands:
            raise LookupError("no map symbol at our address 0x%x" % self.recomp_addr)
        self.mangled, self.objname = cands[0]
        self.section_bases = None

    def learn_sections(self, base_obj):
        """Linked address of every non-COMDAT section of the baseline object (by name + ordinal)."""
        bases = {}
        ordinal = {}
        for sec in base_obj.sections[1:]:
            key = (sec.name, ordinal.get(sec.name, 0))
            ordinal[sec.name] = key[1] + 1
            sec._key = key  # pylint: disable=protected-access
        for s in base_obj.symbols.values():
            if s.sclass in (2, 3) and s.secnum > 0 and s.name and not s.name.startswith("."):
                sec = base_obj.sections[s.secnum]
                if sec.is_comdat:
                    continue
                a = self.scorer.resolve_name(s.name, self.objname)
                if a is not None:
                    bases.setdefault(sec._key, a - s.value)  # pylint: disable=protected-access
        # File-static data (const tables, `static` globals) is not in the map: recover the section
        # bases from what the linker wrote into the full build's code of this object's functions.
        rb = self.scorer.recomp_bin
        for fname in base_obj.text_symbols():
            fa = self.scorer.resolve_name(fname, self.objname)
            f = base_obj.function(fname)
            if fa is None or f is None:
                continue
            body, relocs, _sec = f
            try:
                linked = rb.read(fa, len(body))
            except Exception:  # pylint: disable=broad-except
                continue
            for off, typ, sym in relocs:
                if typ != coff.REL_DIR32 or sym is None or sym.secnum <= 0 or off + 4 > len(body):
                    continue
                sec = base_obj.sections[sym.secnum]
                if sec.is_comdat or sec._key in bases or not (sym.name.startswith(".") or sym.sclass != 2):  # pylint: disable=protected-access
                    continue
                addend, = struct.unpack_from("<i", body, off)
                v, = struct.unpack_from("<I", linked, off)
                bases[sec._key] = v - addend - sym.value  # pylint: disable=protected-access
        self.section_bases = bases
        # Relocations of the target into COMDAT sections that are not in the map (EH funclets in
        # .text$x, their $L labels get new numbers on every compile): remember, per section name, the
        # linked values in order of appearance; candidates reuse them by ordinal.
        self.assoc = {}
        f = base_obj.function(self.mangled)
        if f is not None:
            body, relocs, own = f
            linked = rb.read(self.recomp_addr, len(body))
            for off, typ, sym in relocs:
                if typ != coff.REL_DIR32 or sym is None or sym.secnum <= 0 or sym.secnum == own.index or off + 4 > len(body):
                    continue
                sec = base_obj.sections[sym.secnum]
                if not sec.is_comdat or self.scorer.resolve_name(sym.name, self.objname) is not None:
                    continue
                v, = struct.unpack_from("<I", linked, off)
                addend, = struct.unpack_from("<i", body, off)
                self.assoc.setdefault(sec.name, []).append(v - addend)


class Scorer:
    def __init__(self, bdir, locked=True):
        logging.disable(logging.CRITICAL)
        # compare_bytes keeps the candidate in ONE overlay slot of the shared recomp image: two threads
        # scoring at once read each other's bytes (phantom 100%s, found by sched1). All scoring goes
        # through this lock; `locked=False` exists only so the self-test can show the failure mode.
        self.lock = threading.RLock() if locked else None
        from reccmp.compare.core import Compare
        from reccmp.project.detect import RecCmpProject
        self.bdir = os.path.abspath(bdir)
        from pathlib import Path
        tgt = RecCmpProject.from_directory(Path(self.bdir)).get(TARGET)
        self.cmp = Compare.from_target(tgt)
        self.db = self.cmp._db  # pylint: disable=protected-access
        self.fc = self.cmp.function_comparator
        self.recomp_bin = self.fc.recomp_bin
        self.pub, self.by_obj = parse_map(os.path.join(self.bdir, "LEGORacers2.map"))
        self.addr2sym = {}
        for (name, obj), a in self.by_obj.items():
            self.addr2sym.setdefault(a, []).append((name, obj))
        for a in self.addr2sym:
            # prefer real (mangled / extern) names over compiler labels
            self.addr2sym[a].sort(key=lambda no: (no[0].startswith(("$", "_$E")), len(no[0])))
        self._fake = {}
        self._overlay = None
        orig_read = self.recomp_bin.read

        def read(addr, size):
            ov = self._overlay
            if ov is not None and addr == ov[0]:
                return ov[1][:size]
            if ov is not None and ov[0] < addr < ov[0] + len(ov[1]):   # inside the candidate (jump tables)
                k = addr - ov[0]
                got = ov[1][k:k + size]
                return got + orig_read(addr + len(got), size - len(got)) if len(got) < size else got
            return orig_read(addr, size)
        self.recomp_bin.read = read

    def target_for(self, orig_addr, base_obj_path=None):
        with self._lk():
            return self._target_for(orig_addr, base_obj_path)

    def _lk(self):
        import contextlib
        return self.lock if self.lock is not None else contextlib.nullcontext()

    def _target_for(self, orig_addr, base_obj_path=None):
        if not hasattr(self, "_targets"):
            self._targets = {}
        t = self._targets.get(orig_addr)
        if t is None:
            t = Target(self, orig_addr)
            if base_obj_path:
                # ICF-folded addresses carry several symbols: take the one this unit's object defines (perfB: the
                # shortest name can belong to another unit's identical function and pair the wrong body)
                objn = os.path.basename(base_obj_path)
                mine = [c for c in self.addr2sym.get(t.recomp_addr, []) if c[1] == objn]
                if mine and mine[0] != (t.mangled, t.objname):
                    if os.path.exists(base_obj_path):
                        defined = coff.Obj(base_obj_path).by_name
                        mine = [c for c in mine if c[0] in defined] or mine
                    t.mangled, t.objname = mine[0]
            if base_obj_path and os.path.exists(base_obj_path):
                t.learn_sections(coff.Obj(base_obj_path))
            self._targets[orig_addr] = t
        return t

    def resolve_name(self, name, objname):
        a = self.by_obj.get((name, objname))
        if a is None:
            a = self.pub.get(name)
        return a

    def fake(self, key):
        if key not in self._fake:
            self._fake[key] = 0x7E000000 + 0x10 * len(self._fake)
        return self._fake[key]

    def link(self, tgt, obj, mangled=None):
        """Bytes of the function in `obj`, relocated as if linked at the full build's address."""
        f = obj.function(mangled or tgt.mangled)
        if f is None:
            return None
        body, relocs, sec = f
        name = mangled or tgt.mangled
        fn_off = obj.fn_offset(name) if not sec.is_comdat else 0
        # our size = the CodeView proc length (what the PDB, and so reccmp, uses); without debug info: the COMDAT is
        # padded with nops to 16 bytes and the PDB size stops before them. The bytes after the code (jump tables of a
        # function in a shared /Ox /Gf .text section) are kept in the overlay but not counted (perfB).
        n = obj.proc_lengths().get(name) if hasattr(obj, "proc_lengths") else None
        if not n or n > len(body):
            n = len(body)
            while n > 0 and body[n - 1] == 0x90:
                n -= 1
        out = bytearray(body)
        base = tgt.recomp_addr
        ordinal = {}
        keys = {}
        for s in obj.sections[1:]:
            k = (s.name, ordinal.get(s.name, 0))
            ordinal[s.name] = k[1] + 1
            keys[s.index] = k
        unresolved = []
        assoc_seen = {}
        for off, typ, sym in relocs:
            if typ not in (coff.REL_DIR32, coff.REL_REL32) or sym is None or off + 4 > len(out):
                continue
            if sym.secnum == sec.index and (sec.is_comdat or sym.value == fn_off or sym.name.startswith(".")
                                            or sym.sclass not in (2, 3)):
                s_addr = base - fn_off + sym.value   # own code / own jump tables (section-relative)
            elif sym.secnum == sec.index:   # another function of the same shared .text section: by name
                a = self.resolve_name(sym.name, tgt.objname)
                s_addr = a if a is not None else self.fake(("sym", sym.name))
            elif sym.secnum == -1:  # absolute symbol (e.g. __except_list)
                s_addr = sym.value
            elif sym.secnum > 0 and (sym.name.startswith(".") or sym.sclass != 2) and not obj.sections[sym.secnum].is_comdat:
                k = keys[sym.secnum]
                b = (tgt.section_bases or {}).get(k)
                if b is None and not sym.name.startswith("."):
                    a = self.resolve_name(sym.name, tgt.objname)
                    s_addr = a if a is not None else self.fake(("sym", sym.name))
                elif b is None:
                    s_addr = self.fake(("sec", k))
                    unresolved.append(sym.name)
                else:
                    s_addr = b + sym.value
            else:
                a = self.resolve_name(sym.name, tgt.objname)
                if a is None and sym.name in ABSOLUTE:
                    a = ABSOLUTE[sym.name]
                if a is None and sym.secnum > 0 and obj.sections[sym.secnum].is_comdat:
                    sname = obj.sections[sym.secnum].name
                    seen = assoc_seen.get(sname, 0)
                    vals = getattr(tgt, "assoc", {}).get(sname, [])
                    assoc_seen[sname] = seen + 1
                    if seen < len(vals):
                        a = vals[seen]  # S (label value included) as linked in the full build
                if a is None:
                    a = self.fake(("sym", sym.name))
                    unresolved.append(sym.name)
                s_addr = a
            addend, = struct.unpack_from("<i", out, off)
            if typ == coff.REL_DIR32:
                v = s_addr + addend
            else:
                v = s_addr + addend - (base + off + 4)
            struct.pack_into("<I", out, off, v & 0xFFFFFFFF)
        self._extent = bytes(out)
        return bytes(out[:n]), unresolved

    def compare_bytes(self, tgt, code):
        if self.lock is None:
            return self._compare_bytes(tgt, code)
        with self.lock:
            return self._compare_bytes(tgt, code)

    def _compare_bytes(self, tgt, code):
        fm = FakeMatch(tgt.match, len(code))
        ext = getattr(self, "_extent", None)
        self._overlay = (tgt.recomp_addr, ext if ext and ext[:len(code)] == code else code)
        self._extent = None
        try:
            res = self.fc.compare_function(fm)
        finally:
            self._overlay = None
        return res

    def score_obj(self, tgt, objpath=None, obj=None):
        """-> dict(ratio, effective, perfect, unresolved, size) or None if the function is missing."""
        with self._lk():
            return self._score_obj(tgt, objpath, obj)

    def _score_obj(self, tgt, objpath=None, obj=None):
        if obj is None:
            obj = coff.Obj(objpath)
        if tgt.section_bases is None:
            tgt.learn_sections(obj)
        linked = self.link(tgt, obj)
        if linked is None:
            return None
        code, unresolved = linked
        f = obj.function(tgt.mangled)
        with self._lk():
            # tools/immrelocs.py: the relocations of the candidate, not of the build's objects, describe these bytes
            self.fc.lr2_sections = [(f[0], sorted(r[0] for r in f[1]), [0])] if f else None
            try:
                res = self.compare_bytes(tgt, code)
            finally:
                self.fc.lr2_sections = None
        return dict(ratio=res.match_ratio, effective=bool(res.is_effective_match),
                    perfect=res.match_ratio == 1.0, unresolved=unresolved, size=len(code), result=res)

    def score_linked(self, tgt):
        """reccmp's own score of the full build (for calibration)."""
        with self._lk():
            return self._score_linked(tgt)

    def _score_linked(self, tgt):
        res = self.fc.compare_function(tgt.match)
        return res.match_ratio, bool(res.is_effective_match)


def diff_text(res, context=2):
    """Short unified-ish diff of a compare result (orig '-' / ours '+')."""
    d = res.diff
    out = []
    for tag, i1, i2, j1, j2 in d.codes:
        if tag == "equal":
            if os.environ.get("LR2_DIFF_FULL"):  # full listing (both sides) for block maps
                for i in range(i1, i2):
                    out.append(" %s %s" % d.orig_inst[i])
            continue
        for i in range(i1, i2):
            out.append("-%s %s" % d.orig_inst[i])
        for j in range(j1, j2):
            out.append("+%s %s" % d.recomp_inst[j])
    return "\n".join(out)
