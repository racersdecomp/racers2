#!/usr/bin/env python
"""sizecheck.py - independent full-extent test for every function reccmp reports at 100%.

  tools/sizecheck.py [--build DIR] [--json FILE] [--all] [-v] [--out FILE]

Why: reccmp has no size for an ORIGINAL function, so it reads the original over OUR function's byte length
(`orig_size = min(orig_max, recomp_size)`). A function of ours that is a PREFIX of the original (missing a tail,
branch bodies after a `ret`, switch bodies, a jump table) can therefore score 100%. This tool does not use that
window. For each function at 100% (type FUNCTION, not stub; "effective" matches are reported separately) it
  1. takes the ORIGINAL extent = distance to the next function start (union of the annotated entities and
     ghidra_out2/functions.csv, when present), trailing 0xCC padding trimmed; OUR extent likewise (next entity in
     our image), trailing padding trimmed;
  2. walks OUR code (PDB size) instruction by instruction with capstone and compares the original bytes of the
     same length with address operands masked (absolute imm32/disp32 inside the image, external rel32 targets;
     internal branches are compared as offsets from the function start);
  3. compares the TAIL (everything after our code up to the end of the extent: jump tables, index tables, code we
     lack) with function-internal dwords turned into offsets; the tails must be equal in length and content.
A function passes only if both extents have the same length and every compared byte agrees.
Exit status 1 and a list of offenders if any raw-100% function fails. Run after tools/cmp.sh (it reads the build).
Needs LR2_SHARED/env (tools/env.sh): the original exe and Ghidra csv live in the shared checkout.
"""
import argparse, csv, json, os, struct, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def _shared():
	v = os.environ.get('LR2_SHARED')
	if v:
		return v
	c = subprocess.check_output(['git', '-C', ROOT, 'rev-parse', '--path-format=absolute', '--git-common-dir'],
	                            text=True).strip()
	return os.path.dirname(c)


SHARED = _shared()
FUNCS = os.path.join(SHARED, 'ghidra_out2', 'functions.csv')
IMG_LO, IMG_HI = 0x400000, 0x800000
BRANCH_GRPS = None


# Ghidra splits one original function into two entries; the second piece has 0 callers and our function covers both.
# The size given to reccmp must be the merged extent (== our code size, verified by the full-extent test).
SPLIT_SIZES = {0x404e70: 278, 0x419680: 67, 0x42c810: 105, 0x475af0: 43, 0x473f00: 114}


def trim_cc(b):
	n = len(b)
	while n and b[n - 1] in (0xCC, 0x90):
		n -= 1
	return n


def load_csv():
	out = {}
	if not os.path.isfile(FUNCS):
		return out
	for r in csv.DictReader(open(FUNCS, encoding='utf-8', errors='replace')):
		try:
			out[int(r['address'], 16)] = int(r['size'])
		except Exception:
			pass
	return out


class Ctx:
	def __init__(self, build):
		import logging
		from capstone import Cs, CS_ARCH_X86, CS_MODE_32
		from reccmp.compare import Compare
		from reccmp.project.detect import RecCmpProject
		from pathlib import Path
		logging.disable(logging.WARNING)
		os.chdir(build)
		proj = RecCmpProject.from_directory(Path.cwd())
		self.target = proj.get('LEGORACERS2')
		self.cmp = Compare.from_target(self.target)
		self.db = self.cmp._db
		self.cs = Cs(CS_ARCH_X86, CS_MODE_32)
		self.cs.detail = True
		self.csv = load_csv()
		from reccmp.compare.db import ImageId
		self.ImageId = ImageId
		self.orig_starts = None
		self.recomp_starts = None

	def starts(self, which):
		"""Sorted function-start addresses of one image (annotated entities + csv for the original)."""
		I = self.ImageId
		img = I.ORIG if which == 'orig' else I.RECOMP
		s = set()
		for e in self.db.get_all():
			a = e.addr(img)
			if a is not None and e.entity_type is not None:
				s.add(a)
		if which == 'orig':
			s.update(self.csv)
		return sorted(s)

	def extent(self, img_name, addr, starts, image):
		import bisect
		i = bisect.bisect_right(starts, addr)
		nxt = starts[i] if i < len(starts) else None
		cap = None
		for sec in self.db.sections(self.ImageId.ORIG if img_name == 'orig' else self.ImageId.RECOMP):
			if addr in sec:
				cap = sec.stop
		if nxt is None or (cap is not None and nxt > cap):
			nxt = cap or addr + 16
		# a data entity (vtable, string) after the function is also a start: already in `starts`.
		raw = image.read(addr, nxt - addr)
		return raw, trim_cc(raw)


def internal_dword(v, base, ext):
	return base <= v < base + max(ext, 1)


def compare_code(ctx, o, r, obase, rbase, rcode, oext, rext):
	"""Walk OUR code r[:rcode]; compare against o. Returns list of problems (empty = equal)."""
	probs = []
	off = 0
	cs = ctx.cs
	while off < rcode and not probs:
		insns = list(cs.disasm(bytes(r[off:min(off + 16, len(r))]), rbase + off, 1))
		if not insns:
			n = 1  # data byte inside our code: raw compare
			if off >= len(o) or o[off] != r[off]:
				probs.append('raw byte @+0x%x' % off)
			off += n
			continue
		ins = insns[0]
		n = ins.size
		rb = bytes(r[off:off + n])
		ob = bytes(o[off:off + n])
		if len(ob) < n:
			probs.append('orig ends inside insn @+0x%x' % off)
			break
		mask = [False] * n
		g = ins.groups
		# relative branches / calls
		rel_len = 0
		if n == 5 and rb[0] in (0xE8, 0xE9):
			rel_len = 4
		elif n == 6 and rb[0] == 0x0F and 0x80 <= rb[1] <= 0x8F:
			rel_len = 4
		elif n == 2 and (0x70 <= rb[0] <= 0x7F or rb[0] in (0xEB, 0xE0, 0xE1, 0xE2, 0xE3)):
			rel_len = 1
		if rel_len:
				rrel = int.from_bytes(rb[n - rel_len:], 'little', signed=True)
				orel = int.from_bytes(ob[n - rel_len:], 'little', signed=True)
				rt = rbase + off + n + rrel
				ot = obase + off + n + orel
				r_int = rbase <= rt < rbase + rext
				o_int = obase <= ot < obase + oext
				if r_int and o_int:
					if rt - rbase != ot - obase:
						probs.append('branch target @+0x%x (ours +0x%x, orig +0x%x)' % (off, rt - rbase, ot - obase))
					for k in range(n - rel_len, n):
						mask[k] = True
				elif not r_int and not o_int and rel_len == 4:
					for k in range(n - rel_len, n):
						mask[k] = True
				elif rel_len == 1:
					pass  # raw compare below
				else:
					probs.append('branch internal/external mismatch @+0x%x' % off)
					for k in range(n - rel_len, n):
						mask[k] = True
		# absolute address operands
		if ins.disp_size == 4 and ins.disp_offset:
			rv = int.from_bytes(rb[ins.disp_offset:ins.disp_offset + 4], 'little')
			ov = int.from_bytes(ob[ins.disp_offset:ins.disp_offset + 4], 'little')
			if IMG_LO <= rv < IMG_HI or IMG_LO <= ov < IMG_HI:
				for k in range(ins.disp_offset, ins.disp_offset + 4):
					mask[k] = True
		if ins.imm_size == 4 and ins.imm_offset and rb[0] not in (0xE8, 0xE9):
			rv = int.from_bytes(rb[ins.imm_offset:ins.imm_offset + 4], 'little')
			ov = int.from_bytes(ob[ins.imm_offset:ins.imm_offset + 4], 'little')
			if IMG_LO <= rv < IMG_HI or IMG_LO <= ov < IMG_HI:
				for k in range(ins.imm_offset, ins.imm_offset + 4):
					mask[k] = True
		for k in range(n):
			if not mask[k] and rb[k] != ob[k]:
				probs.append('bytes @+0x%x ours %s orig %s' % (off, rb.hex(), ob.hex()))
				break
		if not probs:
			off += n
	return probs, off


def tokenise_tail(b, base, ext):
	"""Function-internal dwords (jump-table entries) -> offsets; everything else raw."""
	out = []
	i = 0
	while i < len(b):
		if i + 4 <= len(b):
			v = struct.unpack_from('<I', b, i)[0]
			if base <= v < base + ext:
				out.append(('T', v - base))
				i += 4
				continue
		out.append(('B', b[i]))
		i += 1
	return out


def check_function(ctx, m, ostarts, rstarts):
	oaddr, raddr = m.orig_addr, m.recomp_addr
	rsize = m.size(ctx.ImageId.RECOMP) or 0
	oraw, otrim = ctx.extent('orig', oaddr, ostarts, ctx.cmp.orig_bin)
	rraw, rtrim = ctx.extent('recomp', raddr, rstarts, ctx.cmp.recomp_bin)
	if rsize and rsize < len(rraw):
		# our linked image does not annotate every neighbour (CRT/library objects): the PDB size bounds the
		# function; padding after it is not part of the extent.
		rraw = rraw[:rsize]
		rtrim = trim_cc(rraw)
	info = {'orig_extent': otrim, 'ours_extent': rtrim, 'ours_code': rsize,
	        'csv_size': ctx.csv.get(oaddr), 'reccmp_window': min(len(oraw), rsize)}
	probs = []
	rcode = min(rsize, len(rraw))
	if rcode <= 0:
		rcode = rtrim
	split = False
	if otrim < rtrim and rtrim > 0:
		# The original's csv/annotated extent ends inside our function: a Ghidra split (the continuation was
		# made a separate "function"). Retry with the original read over OUR full extent.
		oraw2 = ctx.cmp.orig_bin.read(oaddr, len(rraw))
		oc, ostop = compare_code(ctx, oraw2, rraw, oaddr, raddr, min(rcode, rtrim), rtrim, rtrim)
		if not oc and trim_cc(oraw2) == rtrim and 				tokenise_tail(oraw2[ostop:rtrim], oaddr, rtrim) == tokenise_tail(rraw[ostop:rtrim], raddr, rtrim):
			split = True
			info['split_merged_at'] = otrim
			oraw, otrim = oraw2, trim_cc(oraw2)
	info['split'] = split
	cprobs, stop = compare_code(ctx, oraw, rraw, oaddr, raddr, min(rcode, rtrim), otrim, rtrim)
	# Everything from the first disagreement (or the end of our code) to the end of each trimmed extent must be
	# equal as data: jump tables / index tables / padding-free tails, function-internal dwords as offsets.
	# The lockstep walk may have run a few bytes into a jump table (data that decodes): retreat to find the
	# table start so the dwords line up (all bytes before the first disagreement already compared equal).
	equal = False
	for s0 in range(stop, max(-1, stop - 33), -1):
		if tokenise_tail(oraw[s0:otrim], oaddr, otrim) == tokenise_tail(rraw[s0:rtrim], raddr, rtrim):
			equal = True
			break
	info['orig_tail'] = max(0, otrim - stop)
	info['ours_tail'] = max(0, rtrim - stop)
	info['stop'] = stop
	if not equal:
		probs += cprobs
		if info['orig_tail'] != info['ours_tail']:
			probs.append('tail length: orig %d bytes beyond +0x%x, ours %d' % (info['orig_tail'], stop, info['ours_tail']))
		else:
			probs.append('tail bytes differ (%d bytes after +0x%x)' % (info['orig_tail'], stop))
	if otrim != rtrim:
		probs.append('extent differs: orig %d, ours %d' % (otrim, rtrim))
	info.update(code_facts(ctx, oraw, oaddr, min(s0 if equal else stop, otrim), otrim))
	return probs, info


def code_facts(ctx, o, base, n, ext):
	"""Facts about the ORIGINAL code that make a passing result suspicious (a Ghidra split in which ours is only
	the first piece would pass): conditional branches that leave the extent, a non-terminal last instruction,
	and `int3` inside the code (reccmp stops disassembling at the first int3)."""
	out = {'int3': 0, 'leaves_extent': 0, 'last_terminal': True}
	last = None
	off = 0
	while off < n:
		ins = next(iter(ctx.cs.disasm(bytes(o[off:off + 16]), base + off, 1)), None)
		if ins is None:
			off += 1
			continue
		b = ins.bytes
		last = ins
		if ins.mnemonic == 'int3':
			out['int3'] += 1
		tgt = None
		if len(b) == 6 and b[0] == 0x0F and 0x80 <= b[1] <= 0x8F or len(b) == 2 and 0x70 <= b[0] <= 0x7F:
			tgt = ins.address + ins.size + int.from_bytes(b[-4:] if len(b) == 6 else b[-1:], 'little', signed=True)
			if not (base <= tgt < base + ext):
				out['leaves_extent'] += 1
		off += ins.size
	if last is not None and last.mnemonic not in ('ret', 'jmp', 'int3', 'retf', 'iretd', 'ud2', 'call'):
		out['last_terminal'] = False
	return out


KNOWN = os.path.join(HERE, 'sizecheck_known.txt')


def load_known():
	"""tools/sizecheck_known.txt: `0xADDR  CLASS  reason` per line. CLASS is FALSE-MATCH (a real incomplete or
	different function that reccmp scores 100%: reopened, listed on every run, counted OUT of the verified total),
	LIBRARY (CRT code we link from a different libc: byte layout differs outside the game's control) or SPLIT
	(documentation only). A new failure that is not listed here makes the run fail."""
	out = {}
	if os.path.isfile(KNOWN):
		for ln in open(KNOWN, encoding='utf-8'):
			ln = ln.split('#', 1)[0].strip()
			if ln:
				p = ln.split(None, 2)
				out[int(p[0], 16)] = (p[1], p[2] if len(p) > 2 else '')
	return out


def bias_sample(ctx, rep, ostarts, n, seed, matches):
	"""For N random non-100% game functions: how far does reccmp's window (our length) differ from the original's
	true extent, and what would the score be over the true extent (and with the int3 cut-off removed)?"""
	import random, statistics
	from reccmp.compare.asm import instgen
	I = ctx.ImageId
	cand = [m for m in matches if rep.get(m.orig_addr) and not rep[m.orig_addr].get('stub')
	        and not rep[m.orig_addr].get('library') and rep[m.orig_addr]['matching'] < 1.0
	        and (m.size(I.RECOMP) or 0) > 0]
	random.Random(seed).shuffle(cand)
	rows = []
	fc = ctx.cmp.function_comparator
	orig_stop = instgen.stop_at_int3
	for m in cand[:n]:
		e = rep[m.orig_addr]
		L = m.size(I.RECOMP)
		oraw, T = ctx.extent('orig', m.orig_addr, ostarts, ctx.cmp.orig_bin)
		csvsz = ctx.csv.get(m.orig_addr)
		win0 = min(len(oraw), L)   # reccmp's own window (orig_max is the distance to the next entity)
		r0 = fc.compare_function(m).match_ratio
		m._kvstore['orig_size'] = T
		try:
			r1 = fc.compare_function(m).match_ratio
			instgen.stop_at_int3 = lambda g: g
			r2 = fc.compare_function(m).match_ratio
		finally:
			instgen.stop_at_int3 = orig_stop
			m._kvstore.pop('orig_size', None)
		rows.append({'addr': '0x%x' % m.orig_addr, 'name': e['name'], 'json': e['matching'], 'r0': r0, 'ours_len': L,
		             'orig_extent': T, 'csv': csvsz, 'window': win0, 'r_extent': r1, 'r_extent_no_int3cut': r2})
	d = [abs(r['ours_len'] - r['orig_extent']) for r in rows]
	dr = [r['r_extent'] - r['r0'] for r in rows]
	big = [r for r in rows if abs(r['ours_len'] - r['orig_extent']) > 16]
	print('bias sample: %d non-100%% game functions (seed %d)' % (len(rows), seed))
	print('  harness check: %d/%d baseline ratios equal the json value' % (
		sum(abs(r['r0'] - r['json']) < 1e-9 for r in rows), len(rows)))
	print('  our length != original extent: %d (%.0f%%); differ by more than 16 bytes: %d (%.0f%%); ours shorter %d,'
	      ' ours longer %d' % (sum(x > 0 for x in d), 100.0 * sum(x > 0 for x in d) / len(rows), len(big),
	                           100.0 * len(big) / len(rows),
	                           sum(r['ours_len'] < r['orig_extent'] for r in rows),
	                           sum(r['ours_len'] > r['orig_extent'] for r in rows)))
	print('  score over true extent minus reccmp score (points): mean %+.2f, median %+.2f, min %+.2f, max %+.2f' % (
		100 * statistics.mean(dr), 100 * statistics.median(dr), 100 * min(dr), 100 * max(dr)))
	print('  |change| > 1 pt: %d, > 5 pts: %d, > 10 pts: %d; score drops: %d, rises: %d' % (
		sum(abs(x) > .01 for x in dr), sum(abs(x) > .05 for x in dr), sum(abs(x) > .10 for x in dr),
		sum(x < -1e-9 for x in dr), sum(x > 1e-9 for x in dr)))
	big_dr = [r['r_extent'] - r['r0'] for r in big]
	if big_dr:
		print('  among the >16-byte cases: mean %+.2f pts, median %+.2f' % (100 * statistics.mean(big_dr),
		                                                                    100 * statistics.median(big_dr)))
	for r in sorted(rows, key=lambda r: -abs(r['r_extent'] - r['r0']))[:6]:
		print('    largest change %s %s: reccmp %.1f%% -> %.1f%% (ours %d bytes, original extent %d)' % (
			r['addr'], r['name'], 100 * r['r0'], 100 * r['r_extent'], r['ours_len'], r['orig_extent']))
	i3 = [r for r in rows if abs(r['r_extent_no_int3cut'] - r['r_extent']) > 1e-9]
	print('  int3 cut-off changes the score for %d of %d (mean %+.2f pts among those)' % (
		len(i3), len(rows), 100 * statistics.mean([r['r_extent_no_int3cut'] - r['r_extent'] for r in i3]) if i3 else 0))
	return rows


def main():
	ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	ap.add_argument('--build', default=os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build')))
	ap.add_argument('--json', help='reccmp JSON of this build (default: run reccmp now)')
	ap.add_argument('--out', help='write all results as JSON here')
	ap.add_argument('--bias', type=int, metavar='N', help='also measure the window bias on N random non-100%% functions')
	ap.add_argument('--seed', type=int, default=1)
	ap.add_argument('--only', nargs='+', metavar='0xADDR', help='test only these original addresses (precheck --quick)')
	ap.add_argument('--suspects', action='store_true', help='list passing functions with split/int3 facts')
	ap.add_argument('--sizes-csv', metavar='FILE', help='write address,size of every annotated function (the '
	                'original extent measured here) as a reccmp data-sources csv')
	a = ap.parse_args()
	build = os.path.abspath(a.build)
	js = a.json
	if not js:
		js = os.path.join(tempfile.gettempdir(), 'sizecheck_reccmp_%d.json' % os.getpid())
		subprocess.run(['reccmp-reccmp', '--target', 'LEGORACERS2', '--json', js, '--silent'], cwd=build,
		               capture_output=True)
	js = os.path.abspath(js)
	rep = {}
	for e in json.load(open(js, encoding='utf-8'))['data']:
		if e.get('type') == 1:
			rep[int(e['address'], 16)] = e
	ctx = Ctx(build)
	ostarts, rstarts = ctx.starts('orig'), ctx.starts('recomp')
	known = load_known()
	only = {int(x, 16) for x in a.only} if a.only else None
	res, matches = [], list(ctx.db.get_functions())
	for m in matches:
		e = rep.get(m.orig_addr)
		if e is None or e.get('stub'):
			continue
		raw100 = e['matching'] >= 1.0
		eff = bool(e.get('effective'))
		if not (raw100 or eff) or (only is not None and m.orig_addr not in only):
			continue
		try:
			probs, info = check_function(ctx, m, ostarts, rstarts)
		except Exception as ex:  # report, never hide
			probs, info = ['exception %r' % ex], {}
		res.append({'addr': '0x%x' % m.orig_addr, 'name': e['name'], 'recomp': '0x%x' % m.recomp_addr,
		            'raw100': raw100, 'effective': eff, 'library': bool(e.get('library')),
		            'matching': e['matching'], 'problems': probs, **info})
	if a.out:
		json.dump(res, open(a.out, 'w'), indent=1)
	if a.sizes_csv:
		with open(a.sizes_csv, 'w', newline='') as f:
			f.write('address,size\n')
			for m in matches:
				if m.orig_addr in rep:
					_, t = ctx.extent('orig', m.orig_addr, ostarts, ctx.cmp.orig_bin)
					t = SPLIT_SIZES.get(m.orig_addr, t)
					f.write('0x%x,%d\n' % (m.orig_addr, t))
	raw = [r for r in res if r['raw100']]
	eff = [r for r in res if r['effective'] and not r['raw100']]
	bad = [r for r in raw if r['problems']]
	new = [r for r in bad if int(r['addr'], 16) not in known]
	fm = [r for r in bad if known.get(int(r['addr'], 16), ('',))[0] == 'FALSE-MATCH']
	split = [r for r in raw if r.get('split')]
	i3 = [r for r in raw if r.get('int3')]
	print('sizecheck: %d raw-100%% functions tested (%d library); %d pass the independent full-extent test'
	      % (len(raw), sum(r['library'] for r in raw), len(raw) - len(bad)))
	print('  %d fail (%d known: %d false matches to reopen, %d other; %d NEW); %d passed only after merging a Ghidra'
	      ' split; %d contain int3 (reccmp stops reading there); %d effective matches also tested' % (
		len(bad), len(bad) - len(new), len(fm), len(bad) - len(new) - len(fm), len(new), len(split), len(i3), len(eff)))
	for r in bad:
		k = known.get(int(r['addr'], 16))
		print('  %s %s %s (ours 0x%s): %s' % ('KNOWN-' + k[0] if k else 'FAIL', r['addr'], r['name'], r['recomp'][2:],
		                                     '; '.join(r['problems'][:3])))
	if a.suspects:
		for r in raw:
			if not r['problems'] and (r.get('leaves_extent') or r.get('split')):
				print('  suspect %s %s split=%s leaves_extent=%s' % (
					r['addr'], r['name'], r.get('split'), r.get('leaves_extent')))
	if a.bias:
		bias_sample(ctx, rep, ostarts, a.bias, a.seed, matches)
	stale = [] if only else [hex(k) for k in known if not any(int(r['addr'], 16) == k for r in bad)]
	if stale:
		print('  note: sizecheck_known.txt entries that now pass (remove them): ' + ' '.join(stale))
	return 1 if new else 0


if __name__ == '__main__':
	sys.exit(main())
