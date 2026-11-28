#!/usr/bin/env python
"""hierscan.py - class hierarchy evidence from the ORIGINAL's constructors / destructors vs our class model.

  python tools/hierscan.py [--json build/reccmp.json] [--pdb build/LEGORacers2.pdb] [--out notes/hierscan.md]
                           [--fn 0xADDR] [--top N]

Original side (LEGO Racers 2.exe, every function of ghidra_out2/functions.csv):
  * every `mov dword ptr [reg + K], <vtable>` (vtable = an address in ghidra_out2/vtables.csv) is a VPTR STORE;
    registers are followed through `mov r, r2` / `lea r, [r2 + N]` / `add|sub r, imm` so stores through different
    registers into one object share a ROOT (the object pointer), keyed by the offset from that root;
  * two different vtables stored at the SAME root offset in one function = a base / derived pair (an inlined base
    ctor, or a dtor storing the derived then the base vtable). Which one is the base: fewer slots, then more
    __purecall slots, then the store order of a constructor (first = base);
  * the vptr stored LAST in a function that stores >= 2 other members of the same object first = the members live in
    non-virtual bases (mi1, b70 g);
  * `test r, r; je A; lea r2, [r + N]; jmp B; A: xor r2, r2` = `this ? this + N : 0`, a derived-to-base conversion
    to a base at +N (an inlined base dtor, hv1). Attributed to the vtable stored through the same root.
Our side: reccmp.json pairs each original vtable with ours (`C::`vftable'` or `C::`vftable'{for `B'}`); the PDB's
type records (cvdump -t) give each class's bases and members with offsets, flattened to (offset, class, kind).
A finding DISAGREES when our flattened layout of the most derived class has no subobject of the base class at that
offset (pair / adjustment), or when the original's vtable is not paired with any of ours (UNMODELLED).
Ranking: unmatched bytes (size x (1 - match)) of the functions that show the evidence, plus of every function of the
classes involved (methods named C::...). Exit status 0; the report is markdown.
"""
import argparse
import bisect
import collections
import csv
import json
import os
import builddir
import re
import struct
import subprocess
import sys

import capstone
from capstone import x86

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHARED = os.environ.get('LR2_SHARED', __import__('lr2paths').SHARED)
EXE = os.path.join(SHARED, 'iso', 'install', 'LEGO Racers 2.exe')
GH = os.path.join(SHARED, 'ghidra_out2')
BASE = 0x400000
PURECALL = 0x51a08f


# ---------------------------------------------------------------- original side
def load_vtables():
	vt = {}
	for row in csv.DictReader(open(os.path.join(GH, 'vtables.csv'))):
		slots = [int(x, 16) for x in row['functions'].split(';') if x]
		vt[int(row['address'], 16)] = slots
	return vt


def load_functions():
	fns = []
	for row in csv.DictReader(open(os.path.join(GH, 'functions.csv'))):
		if row['thunk'] == 'true':
			continue
		fns.append((int(row['address'], 16), int(row['size']), row['name']))
	fns.sort()
	return fns


class Root:
	__slots__ = ('id',)
	_n = 0

	def __init__(self):
		Root._n += 1
		self.id = Root._n


def scan_function(md, data, addr, size, vtables, base=None):
	"""Return (stores, adjusts, member_stores) for one original function.
	stores: [(idx, root, off, vt)]; adjusts: [(idx, root, off_of_base)]; member_stores: [(idx, root, off)]."""
	o = addr - BASE if base is None else addr - base
	insns = list(md.disasm(data[o:o + size], addr))
	regs = {}  # reg name -> (Root, offset)

	def val(r):
		if r not in regs:
			regs[r] = (Root(), 0)
		return regs[r]

	stores, adjusts, members = [], [], []
	for i, ins in enumerate(insns):
		ops = ins.operands
		mn = ins.mnemonic
		if mn == 'mov' and len(ops) == 2 and ops[0].type == x86.X86_OP_MEM and ops[0].size == 4 \
				and ops[0].mem.base and not ops[0].mem.index:
			b = ins.reg_name(ops[0].mem.base)
			if b not in ('esp', 'ebp') or b in regs:
				root, off = val(b)
				k = off + ops[0].mem.disp
				if ops[1].type == x86.X86_OP_IMM and (ops[1].imm & 0xffffffff) in vtables:
					stores.append((i, root, k, ops[1].imm & 0xffffffff))
				else:
					members.append((i, root, k))
			continue
		if mn.startswith('rep') and ('movs' in mn or 'stos' in mn):
			if 'edi' in regs:
				root, off = regs['edi']
				members.append((i, root, off))
			regs.pop('edi', None)
			regs.pop('esi', None)
			continue
		if mn in ('mov', 'movzx', 'movsx', 'lea', 'add', 'sub', 'xor', 'or', 'and', 'pop', 'inc', 'dec',
				  'neg', 'sbb', 'adc', 'shl', 'shr', 'sar', 'imul') and ops and ops[0].type == x86.X86_OP_REG:
			d = ins.reg_name(ops[0].reg)
			if d not in ('eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp'):
				continue
			if mn == 'mov' and ops[1].type == x86.X86_OP_REG:
				regs[d] = val(ins.reg_name(ops[1].reg))
			elif mn == 'lea' and ops[1].mem.base and not ops[1].mem.index:
				r, off = val(ins.reg_name(ops[1].mem.base))
				regs[d] = (r, off + ops[1].mem.disp)
				# this ? this + N : 0  ->  test b,b ; je X ; lea d,[b+N] ; jmp Y ; X: xor d,d
				if i >= 2 and insns[i - 2].mnemonic == 'test' and insns[i - 1].mnemonic == 'je' \
						and i + 1 < len(insns) and insns[i + 1].mnemonic == 'jmp' and ops[1].mem.disp > 0:
					t = insns[i - 2].operands
					if t[0].type == x86.X86_OP_REG and ins.reg_name(t[0].reg) == ins.reg_name(ops[1].mem.base):
						adjusts.append((i, r, off + ops[1].mem.disp, off))
			elif mn in ('add', 'sub') and ops[1].type == x86.X86_OP_IMM and d in regs:
				r, off = regs[d]
				regs[d] = (r, off + (ops[1].imm if mn == 'add' else -ops[1].imm))
			elif mn in ('inc', 'dec') and d in regs:
				pass  # counters, not object pointers: keep (harmless)
			else:
				regs[d] = (Root(), 0)
		elif mn == 'call':
			for r in ('eax', 'ecx', 'edx'):
				regs.pop(r, None)
		elif mn in ('ret', 'jmp') and mn == 'ret':
			regs.clear()
	return insns, stores, adjusts, members


def purecount(slots):
	return sum(1 for s in slots if s == PURECALL)


def which_base(a, b, vtables, first):
	"""Return (base, derived, how) for two vtables stored at one offset; `first` was stored first."""
	sa, sb = vtables[a], vtables[b]
	if len(sa) != len(sb):
		return (a, b, 'slots') if len(sa) < len(sb) else (b, a, 'slots')
	pa, pb = purecount(sa), purecount(sb)
	if pa != pb:
		return (a, b, 'pure') if pa > pb else (b, a, 'pure')
	other = b if first == a else a
	return first, other, 'order'


def features(insns, st, adj, mem, vtables):
	"""Evidence keys of one function: ('pair', vtA, vtB) (unordered: min, max) -> (base, derived, how);
	('adj', vt, N) -> None; ('last', vt) -> member store count."""
	out = {}
	byroot = collections.defaultdict(list)
	for i, r, k, v in st:
		byroot[r.id].append((i, k, v))
	for rid, evs in byroot.items():
		peroff = collections.OrderedDict()
		for i, k, v in evs:
			lst = peroff.setdefault(k, [])
			if not lst or lst[-1] != v:
				lst.append(v)
		for k, lst in peroff.items():
			for x, y in zip(lst, lst[1:]):
				if x != y:
					out[('pair', min(x, y), max(x, y))] = which_base(x, y, vtables, x)
	for i, r, k, rootoff in adj:
		evs = [(kk, v) for j, rr, kk, v in st if rr is r]
		if not evs:
			continue
		at = [v for kk, v in evs if kk == rootoff]
		out[('adj', at[0] if at else evs[0][1], k - rootoff)] = None
	for rid, evs in byroot.items():
		i, k, v = evs[-1]
		if len(evs) != 1:
			continue
		before = [j for j, rr, kk in mem if rr.id == rid and j < i and kk != k]
		later = [j for j, rr, kk in mem if rr.id == rid and j > i]
		if len(before) >= 2 and not later:
			out[('last', v)] = len(before)
	# secondary vptrs: the most derived vtable at each offset of one object, relative to the lowest offset
	for rid, evs in byroot.items():
		peroff = collections.OrderedDict()
		for i, k, v in evs:
			peroff.setdefault(k, []).append(v)
		if len(peroff) < 2:
			continue
		final = {}
		for k, lst in peroff.items():
			cand = list(dict.fromkeys(lst))
			bases = set()
			for x, y in zip(cand, cand[1:]):
				bases.add(which_base(x, y, vtables, x)[0])
			rest = [x for x in cand if x not in bases]
			final[k] = rest[-1] if rest else cand[-1]
		k0 = min(final)
		for k, v in final.items():
			if k != k0:
				out[('at', final[k0], k - k0, v)] = None
	return out


def pe_sections(img):
	pe = struct.unpack_from('<I', img, 0x3c)[0]
	n = struct.unpack_from('<H', img, pe + 6)[0]
	opt = struct.unpack_from('<H', img, pe + 20)[0]
	off = pe + 24 + opt
	out = []
	for i in range(n):
		vsz, va, rsz, rptr = struct.unpack_from('<IIII', img, off + 8)
		out.append((BASE + va, rsz, rptr))
		off += 40
	return out


def va_bytes(img, secs, va, n):
	for sva, rsz, rptr in secs:
		if sva <= va < sva + rsz:
			o = rptr + (va - sva)
			return img[o:o + min(n, sva + rsz - va)]
	return None


# ---------------------------------------------------------------- our side
class Types:
	def __init__(self, path):
		self.byidx = {}     # type index -> (kind, name, size, fieldlist)
		self.fields = {}    # fieldlist index -> [(kind, type, offset, name)]
		self.byname = {}    # class name -> type index of the definition (not a forward ref)
		self.arrays = {}    # array index -> (element type, total bytes)
		self._parse(path)

	def _parse(self, path):
		cur = None
		curkind = None
		for line in open(path, encoding='utf-8', errors='replace'):
			m = re.match(r'^0x([0-9a-f]+) : Length = \d+, Leaf = 0x[0-9a-f]+ (\w+)', line)
			if m:
				cur = int(m.group(1), 16)
				curkind = m.group(2)
				if curkind == 'LF_FIELDLIST':
					self.fields[cur] = []
				continue
			if cur is None:
				continue
			if curkind in ('LF_CLASS', 'LF_STRUCTURE'):
				m = re.search(r'field list type 0x([0-9a-f]+)', line)
				if m:
					self.byidx[cur] = [curkind, None, 0, int(m.group(1), 16), 'FORWARD REF' in line]
				m = re.search(r'Size = (\d+), class name = ([^,]+),', line)
				if m and cur in self.byidx:
					e = self.byidx[cur]
					e[1], e[2] = m.group(2), int(m.group(1))
					if not e[4]:
						self.byname[e[1]] = cur
			elif curkind == 'LF_ARRAY':
				m = re.search(r'Element type = (?:0x([0-9A-Fa-f]+)|\w+)', line)
				if m:
					self.arrays[cur] = [int(m.group(1), 16) if m.group(1) else None, 0]
				m = re.search(r'length = (\d+)', line)
				if m and cur in self.arrays:
					self.arrays[cur][1] = int(m.group(1))
			elif curkind == 'LF_FIELDLIST':
				m = re.search(r'= LF_BCLASS, \w+, type = 0x([0-9A-Fa-f]+), offset = (\d+)', line)
				if m:
					self.fields[cur].append(('base', int(m.group(1), 16), int(m.group(2)), None))
				m = re.search(r'= LF_MEMBER, \w+, type = 0x([0-9A-Fa-f]+), offset = (\d+)', line)
				if m:
					self._pending = ('member', int(m.group(1), 16), int(m.group(2)))
					continue
				m = re.search(r'member name = \'([^\']*)\'', line)
				if m and getattr(self, '_pending', None):
					k, t, o = self._pending
					self.fields[cur].append((k, t, o, m.group(1)))
					self._pending = None
				if 'LF_VFUNCTAB' in line:
					self.fields[cur].append(('vfptr', None, 0, None))

	def resolve(self, t):
		"""Type index -> definition index (forward refs by name)."""
		e = self.byidx.get(t)
		if not e:
			return None
		if e[4]:
			return self.byname.get(e[1])
		return t

	def name(self, t):
		e = self.byidx.get(t)
		return e[1] if e else None

	def flatten(self, cname, depth=0):
		"""-> list of (offset, class name, kind, polymorphic) for cname itself (offset 0) and every base / member
		subobject of class type, recursively."""
		t = self.byname.get(cname)
		out = []
		if t is None or depth > 12:
			return out
		out.append((0, cname, 'self', self.has_vfptr(t)))
		for kind, ft, off, nm in self.fields.get(self.byidx[t][3], []):
			if kind == 'vfptr':
				continue
			r = self.resolve(ft)
			if r is None and ft in self.arrays:  # member array of class type: the first element only
				el = self.resolve(self.arrays[ft][0]) if self.arrays[ft][0] else None
				r = el
			if r is None:
				continue
			for o2, c2, k2, p2 in self.flatten(self.byidx[r][1], depth + 1):
				out.append((off + o2, c2, (kind if k2 == 'self' else k2), p2))
		return out

	def has_vfptr(self, t):
		for kind, ft, off, nm in self.fields.get(self.byidx[t][3], []):
			if kind == 'vfptr':
				return True
			if kind == 'base' and off == 0:
				r = self.resolve(ft)
				if r and self.has_vfptr(r):
					return True
		return False

	def bases(self, cname):
		t = self.byname.get(cname)
		if t is None:
			return []
		return [(self.name(ft), off) for kind, ft, off, nm in self.fields.get(self.byidx[t][3], []) if kind == 'base']


def our_vtables(js):
	"""orig vtable address -> (class, for-subobject or None)."""
	out = {}
	for e in js['data']:
		if e.get('type') == 5 or e.get('name', '').find("`vftable'") >= 0:
			n = e.get('name', '')
			m = re.match(r"(.+?)::`vftable'(?:\{for `(.+)'\})?$", n)
			if m:
				out[int(e['address'], 16)] = (m.group(1), m.group(2))
	return out


def our_scores(js):
	sc = {}
	byclass = collections.defaultdict(list)
	for e in js['data']:
		if e.get('type') == 5:
			continue
		a = int(e['address'], 16)
		sc[a] = (e.get('name', ''), e.get('matching', 0.0))
		n = e.get('name', '')
		if '::' in n:
			byclass[n.rsplit('::', 1)[0]].append(a)
	return sc, byclass


# ---------------------------------------------------------------- analysis
def main():
	ap = argparse.ArgumentParser()
	ap.add_argument('--build', default=builddir.default(), help='build dir: LEGORacers2.exe / .map / .pdb / reccmp.json')
	ap.add_argument('--json')
	ap.add_argument('--pdb')
	ap.add_argument('--types', help='a saved `cvdump -t` output instead of running cvdump on --pdb')
	ap.add_argument('--out', help='write the markdown report here (default: stdout)')
	ap.add_argument('--fn', help='only print the raw events of one original function')
	ap.add_argument('--top', type=int, default=60)
	a = ap.parse_args()
	a.json = a.json or os.path.join(a.build, 'reccmp.json')
	a.pdb = a.pdb or os.path.join(a.build, 'LEGORacers2.pdb')

	data = open(EXE, 'rb').read()
	vtables = load_vtables()
	fns = load_functions()
	md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
	md.detail = True

	if a.fn:
		ad = int(a.fn, 16)
		sz = dict((f[0], f[1]) for f in fns).get(ad, 0x400)
		insns, st, adj, mem = scan_function(md, data, ad, sz, vtables)
		for i, r, k, v in st:
			print('store  %08x root%-4d %+#x  vt %#x (%d slots, %d pure)' % (insns[i].address, r.id, k, v,
				  len(vtables[v]), purecount(vtables[v])))
		for i, r, k, base in adj:
			print('adjust %08x root%-4d this ? this + %#x : 0  (from root offset %#x)' % (insns[i].address, r.id, k, base))
		return

	js = json.load(open(a.json))
	ours = our_vtables(js)
	scores, byclass = our_scores(js)
	if a.types:
		tpath = a.types
	else:
		cv = os.path.join(os.path.dirname(__import__('reccmp').__file__), 'bin', 'cvdump.exe')
		tpath = os.path.join(ROOT, 'build', 'hierscan_types.txt')
		with open(tpath, 'w') as f:
			subprocess.run([cv, '-t', a.pdb], stdout=f, check=True)
	types = Types(tpath)
	sizes = dict((f[0], f[1]) for f in fns)

	def unmatched(addr):
		sz = sizes.get(addr, 0)
		s = scores.get(addr)
		return int(round(sz * (1.0 - (s[1] if s else 0.0))))

	def cls(vt):
		o = ours.get(vt)
		return o[0] if o else None

	findings = collections.OrderedDict()  # key -> dict

	def add(key, kind, fn, text, classes, agree):
		f = findings.setdefault(key, {'kind': kind, 'fns': set(), 'text': text, 'classes': set(), 'agree': agree,
									   'evidence': []})
		f['fns'].add(fn)
		f['classes'].update(c for c in classes if c)
		f['agree'] = f['agree'] and agree

	def has_sub(cname, off, sub, kinds=None):
		for o, c, k, p in types.flatten(cname):
			if o == off and c == sub and (kinds is None or k in kinds):
				return True
		return False

	# our build: exe image, function sizes from the map, our vtable address -> original vtable address
	ourexe = open(os.path.join(a.build, 'LEGORacers2.exe'), 'rb').read()
	secs = pe_sections(ourexe)
	starts = sorted(int(m.group(1), 16) for m in re.finditer(r' ([0-9a-f]{8}) f ', open(
		os.path.join(a.build, 'LEGORacers2.map'), errors='replace').read()))
	ourvt = {}
	recomp = {}
	for e in js['data']:
		if e.get('recomp'):
			if e.get('type') == 5:
				ourvt[int(e['recomp'], 16)] = int(e['address'], 16)
			else:
				recomp[int(e['address'], 16)] = int(e['recomp'], 16)

	def our_features(addr):
		r = recomp.get(addr)
		if r is None:
			return None
		k = bisect.bisect_right(starts, r)
		size = (starts[k] - r) if k < len(starts) else 0x400
		img = va_bytes(ourexe, secs, r, min(size, 0x8000))
		if img is None:
			return None
		ins, st, adj, mem = scan_function(md, img, r, len(img), ourvt, base=r)
		st = [(i, rr, kk, ourvt[v]) for i, rr, kk, v in st]
		return features(ins, st, adj, mem, vtables)

	for addr, size, gname in fns:
		if size < 6 or size > 0x8000:
			continue
		try:
			insns, st, adj, mem = scan_function(md, data, addr, size, vtables)
		except Exception:
			continue
		if not st:
			continue
		feats = features(insns, st, adj, mem, vtables)
		if not feats:
			continue
		of = our_features(addr)
		for key, info in feats.items():
			same = of is not None and key in of
			code = 'ours: same pattern' if same else ('ours: MISSING' if of is not None else 'ours: not implemented')
			if key[0] == 'pair':
				b, d, how = info
				cb, cd = cls(b), cls(d)
				if cb is None or cd is None:
					add(('unmodelled', b, d), 'UNMODELLED', addr, 'vtable %#x (%s) base of %#x (%s) [%s]; %s' % (
						b, cb or 'not paired', d, cd or 'not paired', how, code), [cb, cd], same)
					continue
				ok = cb == cd or has_sub(cd, 0, cb, ('self', 'base')) or has_sub(cb, 0, cd, ('self', 'base'))
				if not ok and ours[d][1]:  # a secondary vtable: the base may sit in the for-subobject's chain
					ok = any(c == cb for o, c, kk, p in types.flatten(cd) if kk == 'base')
				add(key, 'PAIR', addr, '%s (vt %#x) derives from %s (vt %#x) [%s]; header: %s bases %s; %s' % (
					cd, d, cb, b, how, cd, types.bases(cd) or 'none', code), [cb, cd], same or ok)
			elif key[0] == 'adj':
				v, n = key[1], key[2]
				c = cls(v)
				if c is None:
					add(('unmodelled-adj', v, n), 'UNMODELLED', addr, 'vtable %#x (not paired): this ? this + %#x : 0; %s'
						% (v, n, code), [], same)
					continue
				fl = types.flatten(c)
				ok = any(o == n and kk == 'base' for o, cc, kk, p in fl)
				subs = sorted(set('%s %s' % (kk, cc) for o, cc, kk, p in fl if o == n and kk != 'self'))
				add(key, 'ADJUST', addr, '%s: this ? this + %#x : 0 = a BASE at +%#x; header there: %s; %s' % (
					c, n, n, ', '.join(subs) or 'nothing', code), [c], same or ok)
			elif key[0] == 'at':
				p0, rel, v = key[1], key[2], key[3]
				cp, cv = cls(p0), cls(v)
				if cp is None or cv is None:
					add(('unmodelled-at', p0, rel, v), 'UNMODELLED', addr, 'vtable %#x (%s) at +%#x of vtable %#x (%s); %s'
						% (v, cv or 'not paired', rel, p0, cp or 'not paired', code), [cp, cv], same)
					continue
				fl = types.flatten(cp)
				ok = any(o == rel and cc == cv for o, cc, kk, pp in fl) or (ours[v][0] == cp and ours[v][1] is not None)
				subs = sorted(set('%s %s' % (kk, cc) for o, cc, kk, pp in fl if o == rel and kk != 'self'))
				add(key, 'SECONDARY', addr, '%s: vtable of %s stored at +%#x; header there: %s; %s' % (
					cp, cv, rel, ', '.join(subs) or 'nothing', code), [cp, cv], same or ok)
			elif key[0] == 'last':
				v = key[1]
				c = cls(v)
				if c is None:
					add(('unmodelled-last', v), 'UNMODELLED', addr, 'vtable %#x (not paired): vptr stored after %d member '
						'stores (data in non-virtual bases); %s' % (v, info, code), [], same)
					continue
				bs = types.bases(c)
				nonpoly = [x for x, o in bs if types.byname.get(x) is not None and not types.has_vfptr(types.byname[x])]
				add(key, 'VPTR-LAST', addr, '%s: vptr stored after %d member stores = data in non-virtual bases; '
					'header: bases %s; %s' % (c, info, bs or 'none', code), [c], same or (of is None and bool(nonpoly)))

	lib = set()
	lp = os.path.join(SHARED, 'notes', 'library_functions.csv')
	if os.path.exists(lp):
		for row in csv.DictReader(open(lp)):
			lib.add(int(row['address'], 16))

	def is_lib(f):
		if any(x in lib for x in f['fns']):
			return True
		for k in f['key'][1:]:
			if isinstance(k, int) and k in vtables and k > 0x500000:
				sl = [x for x in vtables[k] if x != PURECALL]
				if sl and sum(1 for x in sl if x in lib) * 2 >= len(sl):
					return True
		return False

	rows = []
	for key, f in findings.items():
		f['key'] = key
		if f['agree']:
			continue
		if is_lib(f):
			f['kind'] = 'LIB ' + f['kind']
		ev = sum(unmatched(x) for x in f['fns'])
		clsfns = set()
		for c in f['classes']:
			clsfns.update(byclass.get(c, []))
		cl = sum(unmatched(x) for x in clsfns - f['fns'])
		rows.append((ev + cl, ev, cl, f))
	rows.sort(key=lambda r: -r[0])

	out = []
	out.append('# hierscan: class layouts the original\'s ctors / dtors disagree with')
	out.append('')
	out.append('Generated by `python tools/hierscan.py` (see its docstring). Kinds: PAIR = two vtables stored at one '
			   'offset (base / derived) but our derived class has no such base; ADJUST = an inlined dtor converts '
			   '`this ? this + N : 0` (a base at +N) but our class has no base there; VPTR-LAST = the vptr is stored '
			   'after the members (data in non-virtual bases) but our class has no non-polymorphic base; UNMODELLED = '
			   'a vtable of the evidence is not paired with any of ours. Score = unmatched bytes of the evidence '
			   'functions + of the other functions of the classes involved.')
	out.append('')
	out.append('| # | score | evid | class fns | kind | finding | evidence functions (orig, our %) |')
	out.append('|---|---|---|---|---|---|---|')
	for n, (tot, ev, cl, f) in enumerate(rows[:a.top], 1):
		fl = ', '.join('%#x %s' % (x, ('%.1f' % (scores[x][1] * 100)) if x in scores else '-')
					   for x in sorted(f['fns'])[:6])
		if len(f['fns']) > 6:
			fl += ', +%d' % (len(f['fns']) - 6)
		out.append('| %d | %d | %d | %d | %s | %s | %s |' % (n, tot, ev, cl, f['kind'], f['text'].replace('|', '/'), fl))
	agree = sum(1 for f in findings.values() if f['agree'])
	out.append('')
	out.append('%d findings, %d agree with our model, %d disagree (top %d shown).' % (
		len(findings), agree, len(rows), min(a.top, len(rows))))
	text = '\n'.join(out) + '\n'
	if a.out:
		open(a.out, 'w', encoding='utf-8').write(text)
		print('wrote %s (%d disagreements)' % (a.out, len(rows)))
	else:
		sys.stdout.write(text)


if __name__ == '__main__':
	main()
