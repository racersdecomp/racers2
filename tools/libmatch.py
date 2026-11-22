"""Identify statically-linked library code in LEGO Racers 2.exe.

Every function in the object files of a set of static libraries (DirectX 8 SDK: d3dx8 and the
small dinput8/dsound/dxerr8/dxguid libs; VC6 CRT: LIBCMT) is turned into a byte pattern with
its relocated bytes masked out, and the pattern is searched for in the exe's .text.  Nothing
from the libraries or the exe is stored in this file; it reads the local (git-ignored) copies.

usage:
  python tools/libmatch.py [--out notes/library_functions.csv] [--min-bytes 16]
                           [--near-threshold 0.9] [--local-threshold 0.5] [--no-near]

Prints per-library totals, the contiguous library address ranges and a cross-check against
the CRT functions Ghidra named itself (ghidra_out/functions.csv).

Output CSV columns:
  address    0x-prefixed VA in the exe
  size       bytes covered: the library function's length (exact/ambiguous), or the Ghidra
             function's length (near)
  name       symbol name as it appears in the library ('|'-joined if several remain possible)
  library    library file name
  member     archive member (object) the symbol came from
  match      exact     - every unmasked byte matches here, and this address is the only
                         candidate (or the other candidates were ruled out, see evidence)
             near      - the code here differs from the library's (the exe's CRT is a later
                         service pack), but the name is pinned by callers or fuzzy matching
             ambiguous - identical code occurs at several addresses, unresolved
  fraction   near matches: share of the library function's unmasked bytes found, in order,
             in the exe function
  evidence   unique    the pattern occurs once in .text
             section   part of a non-COMDAT (assembler) section that matched as a whole
             callers   an exactly matched function calls this address by this name
             callees   several sites match; only this one calls the right library functions
             samecode  exact, but several symbols have the same masked code (identical COMDAT
                       folding, or stubs differing only in a relocated operand); all listed
             fuzzy     best similarity (difflib) against an unclaimed Ghidra function
             N sites   ambiguous: the number of places the code occurs
  kind       code, or data for data tables that live in a library's code section

Method / limitations:
  * Functions are COMDAT sections, or for non-COMDAT sections (assembler objects) the ranges
    between consecutive function symbols; trailing int3/nop padding is trimmed.  Exception
    unwind funclets ($L labels in .text$x) are not attributed.
  * Relocations are masked (4 bytes; 2 for SECTION), so functions that differ only in the
    symbols they reference look alike; call targets are used to tell them apart: a reference
    to a library function is consistent if that function's pattern matches at the target.
  * Patterns with fewer than --min-bytes unmasked bytes are accepted only where a matched
    function calls them by name, or at the single site whose call targets check out.
  * When several symbols remain for one address, those from the same object as the
    neighbouring unambiguous matches are preferred (the linker keeps an object together).
  * Near matching considers only Ghidra functions not already claimed.  Names pinned by
    callers are certain even when the fraction is low (e.g. the game's own operator new);
    fuzzy matches use --local-threshold between two matches of the same library and the
    stricter --near-threshold anywhere else.
"""
import argparse
import bisect
import collections
import csv
import difflib
import os
import builddir
import re
import struct
import sys

# LR2_SHARED (tools/env.sh) = the main checkout that holds the local-only exe, toolchains and notes, so the tool
# also runs from a worktree.  LR2_LIBMATCH_VC picks the toolchain directory whose LIBCMT is compared: the exe's
# rich header says its CRT objects are compiler build 8047 = tools/msvc600-sp5 (tools/msvc600 is build 8168, which
# is what made the heap functions "near"; notes/library_versions.md).
ROOT = os.environ.get('LR2_SHARED') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, 'iso', 'install', 'LEGO Racers 2.exe')
GHIDRA_FUNCS = os.path.join(ROOT, 'ghidra_out', 'functions.csv')
BASE = 0x400000

DX = os.path.join(ROOT, 'tools', 'dx8sdk', 'lib')
_vc = os.environ.get('LR2_LIBMATCH_VC') or ('msvc600-sp5' if os.path.isdir(os.path.join(ROOT, 'tools', 'msvc600-sp5')) else 'msvc600')
VC = os.path.join(ROOT, 'tools', _vc, 'VC98', 'Lib')
LIBRARIES = [
	os.path.join(DX, 'd3dx8.lib'),
	os.path.join(DX, 'dxguid.lib'),
	os.path.join(DX, 'dinput8.lib'),
	os.path.join(DX, 'dsound.lib'),
	os.path.join(DX, 'dxerr8.lib'),
	os.path.join(VC, 'LIBCMT.LIB'),
]
# LR2_LIBMATCH_ONLY="a.lib;b.lib": compare just these archives (e.g. a library rebuilt with another compiler build).
if os.environ.get('LR2_LIBMATCH_ONLY'):
	LIBRARIES = [p for p in os.environ['LR2_LIBMATCH_ONLY'].split(';') if p]

IMAGE_SCN_CNT_CODE = 0x20
IMAGE_SCN_LNK_COMDAT = 0x1000
IMAGE_SYM_CLASS_EXTERNAL = 2
IMAGE_SYM_CLASS_STATIC = 3
# i386 relocation types -> number of bytes they patch
RELOC_SIZES = {0x06: 4, 0x07: 4, 0x14: 4, 0x0A: 2, 0x0B: 4, 0x0D: 4, 0x01: 2, 0x02: 2}
IMAGE_REL_I386_DIR32 = 0x06
IMAGE_REL_I386_REL32 = 0x14
WILD = -1
COLUMNS = ['address', 'size', 'name', 'library', 'member', 'match', 'fraction', 'evidence',
	'kind']


# ----------------------------------------------------------------------------- archive / COFF

def read_archive(path):
	"""Yield (member_name, bytes) for each object member of an `!<arch>` library."""
	data = open(path, 'rb').read()
	if data[:8] != b'!<arch>\n':
		raise ValueError('%s: not an archive' % path)
	pos = 8
	longnames = b''
	while pos + 60 <= len(data):
		hdr = data[pos:pos + 60]
		name = hdr[:16].decode('latin-1').rstrip()
		size = int(hdr[48:58].decode('latin-1').strip())
		body = data[pos + 60:pos + 60 + size]
		pos += 60 + size + (size & 1)
		if name == '/':
			continue  # first/second linker member (symbol index)
		if name == '//':
			longnames = body
			continue
		if name.startswith('/') and name[1:].isdigit():
			off = int(name[1:])
			end = longnames.find(b'\0', off)
			name = longnames[off:end].decode('latin-1')
		elif name.endswith('/'):
			name = name[:-1]
		yield name, body


class Section:
	__slots__ = ('index', 'name', 'data', 'flags', 'relocs')


class Symbol:
	__slots__ = ('index', 'name', 'value', 'section', 'type', 'cls', 'naux')


def parse_coff(obj):
	"""Return (sections dict by 1-based index, symbols list indexed by symbol index) or None."""
	if len(obj) < 20:
		return None
	machine, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from('<HHIIIHH', obj, 0)
	if machine != 0x14c:
		return None  # import object (0x0000/0xFFFF) or anonymous/other-machine object
	strtab_off = symptr + nsym * 18

	def longname(raw):
		if raw[:4] == b'\0\0\0\0':
			off = struct.unpack_from('<I', raw, 4)[0]
			end = obj.find(b'\0', strtab_off + off)
			return obj[strtab_off + off:end].decode('latin-1')
		return raw.rstrip(b'\0').decode('latin-1')

	sections = {}
	for i in range(nsec):
		off = 20 + optsz + i * 40
		raw = obj[off:off + 8]
		vsize, vaddr, rawsz, rawptr, relptr, _, nrel, _, flags = struct.unpack_from(
			'<IIIIIIHHI', obj, off + 8)
		s = Section()
		s.index = i + 1
		if raw[:1] == b'/' and raw[1:].rstrip(b'\0').isdigit():
			soff = int(raw[1:].rstrip(b'\0'))
			s.name = obj[strtab_off + soff:obj.find(b'\0', strtab_off + soff)].decode('latin-1')
		else:
			s.name = raw.rstrip(b'\0').decode('latin-1')
		s.flags = flags
		s.data = obj[rawptr:rawptr + rawsz] if rawptr else b''
		s.relocs = [struct.unpack_from('<IIH', obj, relptr + j * 10) for j in range(nrel)]
		sections[s.index] = s

	symbols = [None] * nsym
	i = 0
	while i < nsym:
		off = symptr + i * 18
		raw = obj[off:off + 8]
		value, secno, typ, cls, naux = struct.unpack_from('<IhHBB', obj, off + 8)
		sym = Symbol()
		sym.index, sym.name, sym.value, sym.section = i, longname(raw), value, secno
		sym.type, sym.cls, sym.naux = typ, cls, naux
		symbols[i] = sym
		i += 1 + naux
	return sections, symbols


# ----------------------------------------------------------------------------- patterns

class LibFunc:
	"""A library function (or, with `parts`, a whole non-COMDAT code section) as a masked pattern."""
	__slots__ = ('name', 'lib', 'member', 'pattern', 'relocs', 'nlit', 'key', 'parts', 'kind', 'alts')

	def __init__(self, name, lib, member, pattern, relocs, parts=None):
		self.name, self.lib, self.member = name, lib, member
		self.pattern = pattern            # list of ints, WILD for masked bytes
		self.relocs = relocs              # [(offset, reloc type, target symbol name)]
		self.nlit = sum(1 for b in pattern if b != WILD)
		self.key = (tuple(pattern), tuple(relocs))
		self.parts = parts                # [(offset, LibFunc)] for a section unit
		self.kind = 'code'                # 'data' for data tables found in code sections
		self.alts = []                    # members of identical same-name functions dropped as duplicates


def is_func_symbol(sym, sec):
	if sym.section != sec.index:
		return False
	if sym.cls == IMAGE_SYM_CLASS_EXTERNAL:
		return True
	# static function (MSVC gives functions complex type 0x20); skips section symbols and labels
	return sym.cls == IMAGE_SYM_CLASS_STATIC and (sym.type >> 4) == 2 and sym.naux == 0


def trim_padding(pattern, end, start):
	while end > start and pattern[end - 1] in (0xCC, 0x90):
		end -= 1
	return end


def extract_functions(path):
	"""Return (functions, section units) found in the object members of one library."""
	lib = os.path.basename(path)
	funcs, units = [], []
	for member, obj in read_archive(path):
		parsed = parse_coff(obj)
		if not parsed:
			continue
		sections, symbols = parsed
		for sec in sections.values():
			if not (sec.flags & IMAGE_SCN_CNT_CODE) or not sec.data:
				continue
			mask = list(sec.data)
			rl = []
			for vaddr, symidx, rtype in sec.relocs:
				for k in range(vaddr, min(vaddr + RELOC_SIZES.get(rtype, 4), len(mask))):
					mask[k] = WILD
				tgt = symbols[symidx] if symidx < len(symbols) else None
				rl.append((vaddr, rtype, tgt.name if tgt else '?'))
			rl.sort()
			kind = 'code'
			syms = [s for s in symbols if s and is_func_symbol(s, sec)]
			if not syms:
				# code section holding only static data (dinput8's c_rgodfDI* format tables)
				kind = 'data'
				syms = [s for s in symbols if s and s.section == sec.index and s.naux == 0
					and s.cls == IMAGE_SYM_CLASS_STATIC]
			by_off = {}
			for s in syms:
				# several names at one offset: prefer the external one
				old = by_off.get(s.value)
				if old is None or (s.cls == IMAGE_SYM_CLASS_EXTERNAL
						and old.cls != IMAGE_SYM_CLASS_EXTERNAL):
					by_off[s.value] = s
			offs = sorted(by_off)
			parts = []
			for j, off in enumerate(offs):
				end = offs[j + 1] if j + 1 < len(offs) else len(mask)
				end = trim_padding(mask, end, off)
				if end <= off:
					continue
				frel = [(o - off, t, n) for o, t, n in rl if off <= o < end]
				fn = LibFunc(by_off[off].name, lib, member, mask[off:end], frel)
				fn.kind = kind
				funcs.append(fn)
				parts.append((off, fn))
			if len(parts) > 1 and not (sec.flags & IMAGE_SCN_LNK_COMDAT):
				end = trim_padding(mask, len(mask), 0)
				units.append(LibFunc('<%s %s>' % (member, sec.name), lib, member, mask[:end],
					[r for r in rl if r[0] < end], parts))
	return funcs, units


# ----------------------------------------------------------------------------- the exe

class Text:
	"""The exe's .text section; offsets are file offsets (== RVA for this binary)."""

	def __init__(self, exe):
		import pefile
		pe = pefile.PE(exe, fast_load=True)
		self.data = open(exe, 'rb').read()
		sec = next(s for s in pe.sections if s.Name.rstrip(b'\0') == b'.text')
		self.start = sec.PointerToRawData
		self.end = self.start + sec.Misc_VirtualSize
		assert self.start == sec.VirtualAddress, 'expected file offset == RVA'

	@staticmethod
	def runs(pat, minlen=1):
		"""Literal runs [(offset, bytes)] of a pattern."""
		res, cur, cs = [], [], 0
		for i, b in enumerate(pat + [WILD]):
			if b == WILD:
				if len(cur) >= minlen:
					res.append((cs, bytes(cur)))
				cur = []
			else:
				if not cur:
					cs = i
				cur.append(b)
		return res

	def find_all(self, pat):
		"""All offsets where the pattern matches, found via its longest literal run."""
		runs = self.runs(pat)
		if not runs:
			return []
		aoff, anchor = max(runs, key=lambda r: len(r[1]))
		hits, i = [], self.start
		while True:
			i = self.data.find(anchor, i, self.end)
			if i < 0:
				break
			if self.matches_at(pat, i - aoff):
				hits.append(i - aoff)
			i += 1
		return hits

	def matches_at(self, pat, s):
		if s < self.start or s + len(pat) > self.end:
			return False
		d = self.data
		for k, b in enumerate(pat):
			if b != WILD and d[s + k] != b:
				return False
		return True

	def reloc_target(self, s, rel):
		"""File offset in .text that a relocation of a function placed at s points to, or None."""
		off, rtype, _ = rel
		v = struct.unpack_from('<I', self.data, s + off)[0]
		if rtype == IMAGE_REL_I386_REL32:
			t = (s + off + 4 + v) & 0xFFFFFFFF
		elif rtype == IMAGE_REL_I386_DIR32:
			t = (v - BASE) & 0xFFFFFFFF
		else:
			return None
		return t if self.start <= t < self.end else None


def load_ghidra_funcs():
	"""[(file offset, size, name)] of the non-thunk functions Ghidra found."""
	funcs = []
	if os.path.exists(GHIDRA_FUNCS):
		with open(GHIDRA_FUNCS, newline='') as f:
			for row in csv.DictReader(f):
				if row['thunk'] != 'true':
					funcs.append((int(row['address'], 16) - BASE, int(row['size']), row['name']))
	funcs.sort()
	return funcs


# ----------------------------------------------------------------------------- matching

class Matcher:
	def __init__(self, text, funcs, units, min_bytes):
		self.text = text
		self.funcs = funcs
		self.units = units
		self.min_bytes = min_bytes
		self.byname = collections.defaultdict(list)
		for f in funcs:
			self.byname[f.name].append(f)
		self.hits = {}        # LibFunc -> [offsets]
		self.assign = {}      # LibFunc -> (offset, evidence)
		self.placed_at = collections.defaultdict(set)    # offset -> names placed there
		self.placed_name = collections.defaultdict(set)  # name -> offsets
		self.short_hits = {}  # LibFunc -> [offsets], for patterns below min_bytes

	def callee_check(self, fn, s):
		"""(consistent, inconsistent) relocations of fn if it were placed at s.

		A relocation naming a library function is consistent if that function's pattern
		matches at the address the exe's code refers to.  It is inconsistent if the address
		holds a different placed library function, if the name is placed somewhere else, or
		if a call leaves .text.  Anything else (imports, data, callees that differ in this
		build of the library) is neutral."""
		good = bad = 0
		for rel in fn.relocs:
			name = rel[2]
			cands = self.byname.get(name)
			if not cands or name == fn.name:
				continue
			t = self.text.reloc_target(s, rel)
			if t is None:
				if rel[1] == IMAGE_REL_I386_REL32:
					bad += 1
				continue
			if any(c.nlit and self.text.matches_at(c.pattern, t) for c in cands):
				good += 1
			elif self.placed_at.get(t, {name}) - {name} or self.placed_name.get(name, {t}) - {t}:
				bad += 1
		return good, bad

	def place(self, fn, s, evidence):
		if fn in self.assign:
			return False
		self.assign[fn] = (s, evidence)
		self.hits[fn] = [s]
		self.placed_at[s].add(fn.name)
		self.placed_name[fn.name].add(s)
		return True

	def run(self):
		text = self.text
		for fn in self.funcs:
			if fn.nlit >= self.min_bytes:
				h = text.find_all(fn.pattern)
				if h:
					self.hits[fn] = h
		# whole non-COMDAT sections (assembler objects): internal labels are often shared
		# between sources (memcpy/memmove), but the section as a whole is unique
		self.unit_hits = {}
		for u in self.units:
			h = text.find_all(u.pattern)
			if len(h) == 1:
				for off, part in u.parts:
					self.place(part, h[0] + off, 'section')
			elif h:
				self.unit_hits[u] = h
		for fn, h in list(self.hits.items()):
			if len(h) == 1:
				self.place(fn, h[0], 'unique')
		for _ in range(20):
			if not self.resolve_round():
				break

	def caller_refs(self, include_dir32=False):
		"""symbol name -> offsets that placed functions call (or, optionally, take the address
		of) under that name."""
		kinds = (IMAGE_REL_I386_REL32, IMAGE_REL_I386_DIR32) if include_dir32 else (
			IMAGE_REL_I386_REL32,)
		refs = collections.defaultdict(set)
		for fn, (s, _) in self.assign.items():
			for rel in fn.relocs:
				if rel[1] in kinds:
					t = self.text.reloc_target(s, rel)
					if t is not None:
						refs[rel[2]].add(t)
		return refs

	def resolve_round(self):
		progress = False
		refs = self.caller_refs()
		for fn in self.funcs:
			if fn in self.assign:
				continue
			h = self.hits.get(fn)
			if h is None:
				# too short to search on its own: accept where a placed caller points
				if fn.nlit == 0:
					continue
				h = [s for s in refs.get(fn.name, ()) if self.text.matches_at(fn.pattern, s)]
				if len(h) == 1:
					progress |= self.place(fn, h[0], 'callers')
					continue
				# ...or the one site whose call targets are confirmed library functions
				# (wrappers such as atoi -> atol)
				if fn.nlit >= 4 and any(r[2] in self.placed_name for r in fn.relocs):
					if fn not in self.short_hits:
						self.short_hits[fn] = self.text.find_all(fn.pattern)
					ok = []
					for s in self.short_hits[fn]:
						g, b = self.callee_check(fn, s)
						if g and not b:
							ok.append(s)
					if len(ok) == 1:
						progress |= self.place(fn, ok[0], 'callees')
				continue
			byref = [s for s in h if s in refs.get(fn.name, ())]
			if len(byref) == 1:
				progress |= self.place(fn, byref[0], 'callers')
				continue
			scores = {s: self.callee_check(fn, s) for s in h}
			ok = [s for s in h if scores[s][1] == 0 and scores[s][0] > 0]
			if len(ok) == 1:
				progress |= self.place(fn, ok[0], 'callees')
		# a section unit found several times (e.g. memcpy.asm and memmove.asm assemble to the
		# same bytes): pick the copy in which one of its functions has been placed already
		for u, h in self.unit_hits.items():
			good = [s for s in h if any(
				self.assign.get(p, (None,))[0] == s + off for off, p in u.parts)]
			if len(good) == 1:
				for off, part in u.parts:
					progress |= self.place(part, good[0] + off, 'section')
		return progress


def filter_names(m, s, fns):
	"""Names for an address that several identical library functions match: those whose call
	targets are confirmed if there are any, else the non-contradicted ones, else all."""
	scored = [(m.callee_check(f, s), f.name) for f in fns]
	conf = sorted({n for (g, b), n in scored if g > 0 and b == 0})
	if conf:
		return conf
	clean = sorted({n for (g, b), n in scored if b == 0})
	return clean or sorted({n for _, n in scored})


def resolve_ambiguous(m, records):
	"""Settle ambiguous records that the call graph and the object layout decide (b225: this used to be edited into the
	CSV by hand).
	  * one symbol defined by two objects (d3dx8's F2IBegin is in cd3dxblt.obj and cd3dxcodec.obj): the copy at an
	    address belongs to the object whose placed functions span that address;
	  * identical-code folds of the compiler-generated scalar deleting destructors (??_G<class>): each class's
	    destructor is a tail jump to its base's destructor, so a folded copy that calls a destructor which jumps to a
	    placed base destructor can only be a class of that base."""
	ranges = {}
	for fn, (s, _) in m.assign.items():
		lo, hi = ranges.get(fn.member, (s, s))
		ranges[fn.member] = (min(lo, s), max(hi, s + len(fn.pattern)))
	for r in records:
		if r['match'] != 'ambiguous':
			continue
		s = r['address'] - BASE
		fns = r['fns']
		names = {f.name for f in fns}
		if len(names) == 1 and (len({f.member for f in fns}) > 1 or any(f.alts for f in fns)):
			inside = []
			for f in fns:
				for mem in [f.member] + f.alts:
					if mem in ranges and ranges[mem][0] <= s < ranges[mem][1]:
						g = LibFunc(f.name, f.lib, mem, f.pattern, f.relocs)
						inside.append(g)
			if len({f.member for f in inside}) != 1:
				continue
			f = inside[0]
			callers = sorted(g.name for g, (gs, _) in m.assign.items() if g.member == f.member and any(
				rel[1] == IMAGE_REL_I386_REL32 and rel[2] == f.name and m.text.reloc_target(gs, rel) == s
				for rel in g.relocs))
			r.update(fns=[f], match='exact', evid='both objects define it; this copy lies in the %s range%s' % (
				f.member.split('\\')[-1], ' and %s calls it' % callers[0] if callers else ''))
		elif all(n.startswith('??_G') for n in names):
			kept, base_of = [], None
			for f in fns:
				call = next((rel for rel in f.relocs if rel[1] == IMAGE_REL_I386_REL32 and rel[2].startswith('??1')), None)
				dtors = [d for d in m.byname.get(call[2], ()) if d.relocs] if call else []
				if not dtors:
					continue
				t = m.text.reloc_target(s, call)
				if t is None or m.text.data[t] != 0xE9:
					continue
				u = (t + 5 + struct.unpack_from('<i', m.text.data, t + 1)[0]) & 0xFFFFFFFF
				base = dtors[0].relocs[0][2]
				if u in m.placed_name.get(base, ()):
					kept.append(f)
					base_of = base
			if kept and len(kept) < len(fns):
				r.update(fns=kept, match='exact', evid='samecode: ICF fold; each class destructor tail-jumps to %s (%d classes)' % (
					base_of, len(kept)))


def build_records(m):
	"""Collapse assignments and unresolved hits into one record per exe address."""
	at = collections.defaultdict(list)
	for fn, (s, ev) in m.assign.items():
		at[s].append((fn, ev))
	records, claimed = [], []
	for s, lst in at.items():
		fns = [f for f, _ in lst]
		records.append(dict(address=BASE + s, fns=fns, match='exact', fraction='',
			evidence=lst[0][1]))
		claimed.append((s, s + max(len(f.pattern) for f in fns)))
	claimed.sort()
	starts = [c[0] for c in claimed]

	def inside_claimed(s):
		i = bisect.bisect_right(starts, s) - 1
		return i >= 0 and claimed[i][0] <= s < claimed[i][1]

	# unresolved multi-hit patterns: keep the sites outside anything already claimed whose
	# call targets do not contradict the candidate
	amb = collections.defaultdict(list)
	for fn, h in m.hits.items():
		if fn in m.assign:
			continue
		for s in h:
			if not inside_claimed(s) and m.callee_check(fn, s)[1] == 0:
				amb[s].append(fn)
	for s, fns in amb.items():
		records.append(dict(address=BASE + s, fns=fns, match='ambiguous', fraction='',
			evidence='%d sites' % max(len(m.hits[f]) for f in fns)))

	resolve_ambiguous(m, records)
	# name the records.  Several candidates for one address: keep those whose call targets
	# check out, then those from the same object as the neighbouring unambiguous records
	# (the linker keeps an object's functions together).
	records.sort(key=lambda r: r['address'])
	for r in records:
		r['names'] = filter_names(m, r['address'] - BASE, r['fns'])
	single = [(r['address'], r['fns'][0].member) for r in records
		if len(r['names']) == 1 and r['match'] == 'exact']
	saddr = [a for a, _ in single]
	for r in records:
		if len(r['names']) > 1:
			i = bisect.bisect_left(saddr, r['address'])
			near = {mem for a, mem in single[max(0, i - 1):i + 1] if abs(a - r['address']) < 0x800}
			local = sorted({f.name for f in r['fns'] if f.name in r['names'] and f.member in near})
			if local:
				r['names'] = local
		if len(r['names']) > 1 and r['match'] == 'exact':
			r['evidence'] = 'samecode'
		if r.get('evid'):
			r['evidence'] = r['evid']
		f0 = max((f for f in r['fns'] if f.name in r['names']), key=lambda f: len(f.pattern))
		r.update(size=len(f0.pattern), name='|'.join(r['names']), library=f0.lib,
			member=f0.member, kind=f0.kind)
		r.pop('evid', None)
		del r['fns'], r['names']
	return records


# ----------------------------------------------------------------------------- near matches

def near_matches(m, records, threshold, local):
	"""Fuzzy-match unplaced library functions against Ghidra functions nobody claimed."""
	text = m.text
	gfuncs = [g for g in load_ghidra_funcs() if 16 <= g[1] <= 0x4000]
	claimed = sorted((r['address'] - BASE, r['address'] - BASE + r['size']) for r in records)
	cstarts = [c[0] for c in claimed]

	def overlaps(s, n):
		i = bisect.bisect_right(cstarts, s + n - 1) - 1
		return i >= 0 and claimed[i][1] > s

	free = {s: n for s, n, _ in gfuncs if not overlaps(s, n)}
	placed_names = {n for r in records for n in r['name'].split('|')}
	gsize = {s: n for s, n, _ in load_ghidra_funcs()}
	out = []

	def claim(t, n):
		bisect.insort(claimed, (t, t + n))
		cstarts[:] = [c[0] for c in claimed]

	# (a) library functions that matched code calls by name: the address is certain, the
	# code differs (later CRT service pack, or a function the game supplies itself).  Calls
	# made by such near matches are paired in order with the library function's calls,
	# which pins further names.
	refs = collections.defaultdict(set, m.caller_refs(include_dir32=True))
	queue = sorted(refs)
	while queue:
		name = queue.pop(0)
		targets = refs[name]
		if name in placed_names or name not in m.byname or len(targets) != 1:
			continue
		t = next(iter(targets))
		if overlaps(t, 1):
			continue
		cands = [f for f in m.byname[name] if f.nlit]
		if not cands:
			continue
		n = gsize.get(t) or max(len(f.pattern) for f in cands)
		frac, f0 = max(((similarity(f.pattern, list(text.data[t:t + n]))[0], f) for f in cands),
			key=lambda x: x[0])
		out.append(dict(address=BASE + t, size=n, name=name, library=f0.lib, member=f0.member, kind=f0.kind,
			match='near', fraction='%.3f' % frac, evidence='callers'))
		placed_names.add(name)
		claim(t, n)
		lib_calls = [r[2] for r in f0.relocs
			if r[1] == IMAGE_REL_I386_REL32 and r[0] > 0 and f0.pattern[r[0] - 1] == 0xE8]
		exe_calls = direct_calls(text, t, n)
		if len(lib_calls) == len(exe_calls):
			for cname, ct in zip(lib_calls, exe_calls):
				if cname not in placed_names and cname in m.byname:
					refs[cname].add(ct)
					queue.append(cname)
	free = {s: n for s, n in free.items() if not overlaps(s, n)}

	# (b) fuzzy matching of what is left.  A Ghidra function between two matches from the same
	# library is compared with every unplaced function of that library (threshold `local`);
	# anywhere else candidates come from shared 8-byte runs and must pass `threshold`.
	known = sorted([(r['address'] - BASE, r['address'] - BASE + r['size'], r['library'])
		for r in records + out])
	kstarts = [k[0] for k in known]

	def sandwich_lib(s, n):
		i = bisect.bisect_left(kstarts, s)
		if 0 < i < len(known):
			p, q = known[i - 1], known[i]
			if p[2] == q[2] and s - p[1] < 0x1000 and q[0] - (s + n) < 0x1000:
				return p[2]
		return None

	def grams(seq):
		return {bytes(seq[k:k + 4]) for k in range(len(seq) - 3) if WILD not in seq[k:k + 4]}

	unplaced = [f for f in m.funcs if f.name not in placed_names and f.nlit >= m.min_bytes]
	fgrams = {}
	best_for_site = {}

	def offer(s, fn, frac, cover):
		score = frac + cover
		cur = best_for_site.get(s)
		if cur is None or score > cur[0] + 1e-9:
			best_for_site[s] = (score, frac, [fn])
		elif abs(score - cur[0]) <= 1e-9:
			cur[2].append(fn)

	for s, n in sorted(free.items()):
		lib = sandwich_lib(s, n)
		if not lib:
			continue
		exe = list(text.data[s:s + n])
		eg = grams(exe)
		cands = []
		for fn in unplaced:
			if fn.lib != lib or not (0.4 * n <= len(fn.pattern) <= 2.5 * n):
				continue
			if fn not in fgrams:
				fgrams[fn] = grams(fn.pattern)
			g = fgrams[fn]
			if g:
				cands.append((len(g & eg) / len(g | eg), fn))
		cands.sort(key=lambda c: c[0], reverse=True)
		scored = sorted(((similarity(fn.pattern, exe), fn) for _, fn in cands[:12]),
			key=lambda c: c[0][0] + c[0][1], reverse=True)
		if not scored:
			continue
		(frac, cover), fn = scored[0]
		runner = scored[1][0][0] + scored[1][0][1] if len(scored) > 1 else 0.0
		if frac >= local and cover >= local and frac + cover - runner >= 0.15:
			offer(s, fn, frac, cover)

	gram = 8
	index = collections.defaultdict(set)
	for s, n in free.items():
		if s in best_for_site:
			continue
		blob = text.data[s:s + n]
		for k in range(n - gram + 1):
			index[blob[k:k + gram]].add(s)
	for fn in unplaced:
		if fn.nlit < 48:
			continue
		votes = collections.Counter()
		for off, run in text.runs(fn.pattern, gram):
			for k in range(0, len(run) - gram + 1, 2):
				for s in index.get(run[k:k + gram], ()):
					votes[s] += 1
		for s, _ in votes.most_common(3):
			frac, cover = similarity(fn.pattern, list(text.data[s:s + free[s]]))
			if frac >= threshold and cover >= threshold:
				offer(s, fn, frac, cover)

	# a library function claims only its best site
	best_for_name = {}
	for s, (score, frac, fns) in best_for_site.items():
		for fn in fns:
			if fn.name not in best_for_name or score > best_for_name[fn.name][0]:
				best_for_name[fn.name] = (score, s)
	for s, (score, frac, fns) in sorted(best_for_site.items()):
		names = sorted({f.name for f in fns if best_for_name[f.name][1] == s})
		if not names:
			continue
		out.append(dict(address=BASE + s, size=free[s], name='|'.join(names), library=fns[0].lib,
			member=fns[0].member, kind=fns[0].kind, match='near' if len(names) == 1 else 'ambiguous',
			fraction='%.3f' % frac, evidence='fuzzy'))
	return out


def direct_calls(text, s, n):
	"""Targets of the direct (E8) calls in exe code [s, s+n), in order."""
	import capstone
	md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
	out = []
	for ins in md.disasm(text.data[s:s + n], BASE + s):
		if ins.bytes[0] == 0xE8 and len(ins.bytes) == 5:
			out.append(int(ins.op_str, 16) - BASE)
	return out


def similarity(pat, exe):
	"""(share of the pattern's literal bytes found in order in exe, share of exe covered)."""
	a = [b if b != WILD else 256 + i for i, b in enumerate(pat)]  # wildcards never match
	sm = difflib.SequenceMatcher(None, a, exe, autojunk=False)
	matched = sum(b.size for b in sm.get_matching_blocks())
	nwild = sum(1 for b in pat if b == WILD)
	lit = len(pat) - nwild
	if not lit or not exe:
		return 0.0, 0.0
	# wildcard bytes sit between matching runs; count them as covering the exe side
	return matched / lit, min(1.0, (matched + nwild) / len(exe))


# ----------------------------------------------------------------------------- main

def read_annotations(path):
	"""{exe address: name} from the `// LIBRARY: LEGORACERS2 0xADDR` + `// Name` comment pairs of a reccmp annotation header."""
	out = {}
	if not os.path.exists(path):
		return out
	lines = open(path, encoding='utf-8', errors='replace').read().split('\n')
	for i, ln in enumerate(lines[:-1]):
		m = re.match(r'// LIBRARY: LEGORACERS2 (0x[0-9a-fA-F]+)\s*$', ln.strip())
		if m and lines[i + 1].startswith('// '):
			out[int(m.group(1), 16)] = lines[i + 1][3:].strip()
	return out


def demangled(sym):
	"""'?M@C@@...' -> 'C::M', '??0C@@...' -> 'C::C', '??1C@@...' -> 'C::~C' (enough to compare with our annotations)."""
	m = re.match(r'\?\?([01])([^@]+)@@', sym)
	if m:
		return '%s::%s%s' % (m.group(2), '~' if m.group(1) == '1' else '', m.group(2))
	m = re.match(r'\?([^?@]+)@([^@]+)@@', sym)
	return '%s::%s' % (m.group(2), m.group(1)) if m else sym


def merge_parts(records):
	"""Add the rows of the libraries that have no archive to match against: the DirectShow base classes (strmbase) and
	Xiph (libvorbis / libogg) are compiled into the game from sources, so their rows come from the part files
	notes/library_functions_strmbase.csv and _xiph.csv (identified from the disassembly and the SDK / upstream sources).
	A part row that is not `exact` is promoted to exact when our own reccmp annotation header
	(third_party/<part>/library_annotations.h) names that address and build/reccmp.json scores the function 100%;
	the annotation's name replaces an unidentified or wrong one (b222: 16 strmbase rows, b220: 8 xiph rows were edited by
	hand before this)."""
	repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
	score = {}
	rj = os.path.join(repo, os.environ.get('LR2_BUILD') or 'build', 'reccmp.json')
	if os.path.exists(rj):
		import json
		for e in json.load(open(rj))['data']:
			a = e.get('address')
			if e.get('type') == 1 and a and e.get('matching') == 1.0:
				score[int(a, 16)] = True
	else:
		print('merge_parts: no build/reccmp.json: part rows are kept as stored', file=sys.stderr)
	have = {r['address'] for r in records}
	for part in ('strmbase', 'xiph'):
		path = os.path.join(ROOT, 'notes', 'library_functions_%s.csv' % part)
		if not os.path.exists(path):
			print('merge_parts: %s missing, skipped' % path, file=sys.stderr)
			continue
		ann = read_annotations(os.path.join(repo, 'third_party', part, 'library_annotations.h'))
		n = changed = 0
		for row in csv.DictReader(open(path, newline='')):
			a = int(row['address'], 16)
			if a in have:
				continue
			if row['match'] != 'exact' and a in ann and score.get(a):
				name = ann[a] if part == 'strmbase' else row['name']
				cands = row['name'].split('|')
				if row['name'].startswith('?'):
					keep = [c for c in cands if demangled(c) == name]
					name = '|'.join(keep) if keep else row['name']
				row['name'] = name
				row['match'] = 'exact'
				row['evidence'] = 'annotated (third_party/%s/library_annotations.h), reccmp 100%%' % part
				changed += 1
			row['address'], row['size'] = a, int(row['size'])
			records.append(row)
			n += 1
		print('merge_parts: %s %d rows (%d promoted by annotation)' % (part, n, changed), file=sys.stderr)


def main():
	ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
	ap.add_argument('--out', default=os.path.join(ROOT, 'notes', 'library_functions.csv'))
	ap.add_argument('--min-bytes', type=int, default=16,
		help='unmasked bytes a pattern needs to be searched on its own (default 16)')
	ap.add_argument('--near-threshold', type=float, default=0.90,
		help='minimum similarity for fuzzy matches anywhere in .text (default 0.90)')
	ap.add_argument('--local-threshold', type=float, default=0.50,
		help='minimum similarity for fuzzy matches between two matches of the same '
		'library (default 0.50)')
	ap.add_argument('--no-near', action='store_true', help='skip fuzzy matching')
	args = ap.parse_args()

	text = Text(EXE)
	funcs, units, seen = [], [], {}
	for path in LIBRARIES:
		if not os.path.exists(path):
			print('missing library %s, skipped' % path, file=sys.stderr)
			continue
		fs, us = extract_functions(path)
		n = 0
		for fn in fs:
			# COMDATs (inline functions, templates) repeat across objects and libraries
			k = (fn.name, fn.key)
			if k in seen:
				if seen[k].member != fn.member and fn.member not in seen[k].alts:
					seen[k].alts.append(fn.member)
			if k not in seen:
				seen[k] = fn
				funcs.append(fn)
				n += 1
		units += us
		print('%-12s %5d functions' % (os.path.basename(path), n), file=sys.stderr)

	m = Matcher(text, funcs, units, args.min_bytes)
	m.run()
	records = build_records(m)
	if not args.no_near:
		records += near_matches(m, records, args.near_threshold, args.local_threshold)
	if not os.environ.get('LR2_LIBMATCH_ONLY'):
		merge_parts(records)
	records.sort(key=lambda r: r['address'])

	os.makedirs(os.path.dirname(args.out), exist_ok=True)
	with open(args.out, 'w', newline='') as f:
		w = csv.writer(f)
		w.writerow(COLUMNS)
		for r in records:
			w.writerow(['0x%06x' % r['address'] if c == 'address' else r[c] for c in COLUMNS])

	tot = collections.defaultdict(lambda: [0, 0])
	for r in records:
		t = tot[(r['library'], r['match'])]
		t[0] += 1
		t[1] += r['size']
	print('%-12s %-10s %6s %8s' % ('library', 'match', 'funcs', 'bytes'), file=sys.stderr)
	for (lib, kind), (n, b) in sorted(tot.items()):
		print('%-12s %-10s %6d %8d' % (lib, kind, n, b), file=sys.stderr)
	print('contiguous library ranges (gaps under 0x400 bytes bridged):', file=sys.stderr)
	for lo, hi, lib, n in library_ranges(records):
		print('  0x%06x-0x%06x %-12s %4d entries' % (lo, hi, lib, n), file=sys.stderr)
	check_against_ghidra(records)
	print('wrote %s (%d rows)' % (args.out, len(records)), file=sys.stderr)


def library_ranges(records, bridge=0x400):
	"""Merge address-sorted records of one library into [(start, end, library, count)]."""
	out = []
	for r in sorted(records, key=lambda r: r['address']):
		a, e = r['address'], r['address'] + r['size']
		if out and out[-1][2] == r['library'] and a - out[-1][1] < bridge:
			out[-1][1] = max(out[-1][1], e)
			out[-1][3] += 1
		else:
			out.append([a, e, r['library'], 1])
	return out


def check_against_ghidra(records):
	"""Compare with the functions Ghidra already named (it recognises some CRT code)."""
	at = {r['address']: r['name'].split('|') for r in records}
	agree, differ = 0, []
	for off, _, name in load_ghidra_funcs():
		if name.startswith(('FUN_', 'Unwind@', 'entry')):
			continue
		got = at.get(BASE + off)
		if got is None:
			continue
		if name in got:
			agree += 1
		else:
			differ.append('0x%06x ghidra=%s here=%s' % (BASE + off, name, '|'.join(got)))
	print('Ghidra-named functions: %d agree, %d differ' % (agree, len(differ)), file=sys.stderr)
	for d in differ:
		print('  ' + d, file=sys.stderr)


if __name__ == '__main__':
	main()
