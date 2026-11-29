#!/usr/bin/env python
"""sibidiom.py - sibling-idiom finder: for a non-exact function, find already-exact functions whose ORIGINAL listing
contains the same idiom (same callee called with the same surrounding instruction pattern) and print the exact
sibling's source lines for it next to ours.

  sibidiom.py 0xADDR [--top 5]         sites of one function where ours differs and an exact sibling has the idiom
  sibidiom.py --all [--out F] [--min-bytes 0]   rank every non-exact function (writes a report)

How it works (sib1, 2026-11-29). An IDIOM SITE is one direct call in a listing: key = callee (original address; our
callees are mapped back through build/reccmp.json recomp addresses), window = the normalised tokens (similar.py
norm_insn, register class mode: offsets/immediates masked into classes) of the W_BEFORE instructions before the call
and W_AFTER after it. For a non-exact function N, its original sites are aligned with OUR sites by callee sequence
(difflib); a site DIFFERS when our window is not token-equal to the original's (or the call is missing in ours).
For each differing site, candidate siblings are exact (100%) functions with a site on the same callee whose ORIGINAL
window is equal / similar to N's original window: their source spelled that idiom correctly. Also reported:
callees the original calls that ours does not (inlined or a different helper in ours, b302 kind) and callees we call
that the original does not (with the exact siblings that call them and the original window they produce).
Score per site = (1 - sim(our window, orig window)) * sim(sibling orig window, N orig window) * window length.
Second anchor kind [pattern]: every differing region of N (orig vs our token diff) whose ORIGINAL tokens (+3 context
each side) occur verbatim in an exact function (<= 40 such functions, else too generic): that sibling's source
spells the region the way the original compiled it. Source lines are exact: our VA -> file:line from the build PDB
(reccmp's bundled cvdump -l); exact siblings are byte-identical, so their instruction index gives the line.
Inputs: original exe (LR2_SHARED), this tree's build/LEGORacers2.exe + .pdb + build/reccmp.json (run tools/cmp.sh
first), src/ annotations. --all marks rows claimed in notes/il_targets.md or in FN lines of worker notes < 8 h old (C).
First use (sib1): 0x4857b0 98.18 -> 100 (sibling 0x48c740), 0x486700 99.16 -> 100 (hint + ilsolve). Cache: build/sibidiom_cache.pkl (invalidated by the build's reccmp.json mtime).
"""
import argparse, bisect, difflib, json, os, pickle, re, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import similar as S


def _immcls(v, signed32):
	if v == 0:
		return '0'
	if v == 1:
		return '1'
	if v == -1 or v == 0xffffffff:
		return 'm1'
	if S.IMGBASE <= v < 0x2000000:  # our build's .bss lies above the original's 0x700000 bound
		return 'A'
	if -0x80 <= v <= 0x7f:
		return 's'
	return 'i'


def _dispcls(d, base, index):
	if not base and not index:
		return 'A' if S.IMGBASE <= (d & 0xffffffff) < 0x2000000 else 'a'
	if d == 0:
		return ''
	return 'd'


S.immcls, S.dispcls = _immcls, _dispcls

ROOT = S.ROOT
BUILD = os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build'))
OURS = os.path.join(BUILD, 'LEGORacers2.exe')
RJSON = os.path.join(BUILD, 'reccmp.json')
CACHEP = os.path.join(BUILD, 'sibidiom_cache.pkl')
W_BEFORE, W_AFTER = 6, 2
MINSIM = 0.75
VER = 5
GRAM = 6


def disasm_sites(img, addr, size, r2o=None):
	"""-> (tokens, [(call_index, key)]) ; key = orig callee address or 'ind:<tok>' for indirect calls"""
	from capstone import x86
	code = img.read(addr, size)
	toks, sites, addrs = [], [], []
	for ins in S.cs().disasm(code, addr):
		addrs.append(ins.address)
		t = S.norm_insn(ins, 'class', {})
		if ins.mnemonic == 'call':
			op = ins.operands[0] if ins.operands else None
			if op is not None and op.type == x86.X86_OP_IMM:
				tgt = op.imm
				if r2o is not None:
					tgt = r2o.get(tgt, 'u%x' % tgt)
				sites.append((len(toks), tgt))
			elif op is not None and op.type == x86.X86_OP_MEM and op.mem.base and not op.mem.index:
				# virtual / member-pointer call: key on the slot displacement
				sites.append((len(toks), 'v+%x' % op.mem.disp))
		toks.append(t)
		if ins.mnemonic == 'ret' and ins.address + ins.size >= addr + size - 1:
			break
	disasm_sites.addrs = addrs
	return toks, sites


def window(toks, i):
	return tuple(toks[max(0, i - W_BEFORE):i + 1 + W_AFTER])


def build():
	st = os.stat(RJSON).st_mtime
	if os.path.exists(CACHEP):
		try:
			c = pickle.load(open(CACHEP, 'rb'))
			if c['stamp'] == st and c['ver'] == VER:
				return c
		except Exception:
			pass
	t0 = time.time()
	d = json.load(open(RJSON))['data']
	fns = [x for x in d if x.get('type') == 1 and x.get('recomp')]
	r2o = {int(x['recomp'], 16): int(x['address'], 16) for x in fns}
	starts = sorted(r2o)
	orig_funcs = {a: (sz, name) for a, sz, name, th in S.load_funcs()}
	img_o, img_r = S.Image(S.EXE), S.Image(OURS)
	info = {}
	for x in fns:
		if x.get('library'):
			continue
		a = int(x['address'], 16)
		if a not in orig_funcs:
			continue
		sz = orig_funcs[a][0]
		r = int(x['recomp'], 16)
		k = bisect.bisect_right(starts, r)
		rsz = (starts[k] - r) if k < len(starts) else sz * 2
		rsz = min(rsz, sz * 3 + 64)
		ot, osites = disasm_sites(img_o, a, sz)
		if x.get('stub'):
			kind = 'stub'
		else:
			kind = 'ok' if x['matching'] >= 0.99999 else 'below'
		rec = {'name': x['name'], 'size': sz, 'm': x['matching'], 'kind': kind, 'ot': ot, 'os': osites, 'r': r}
		if kind == 'below':
			rt, rsites = disasm_sites(img_r, r, rsz, r2o)
			rec['rt'], rec['rs'] = rt, rsites
			rec['ra'] = disasm_sites.addrs
		info[a] = rec
	# callee -> [(fn, call_index)] over exact functions' original listings
	bycallee = {}
	for a, rec in info.items():
		if rec['kind'] != 'ok':
			continue
		for i, k in rec['os']:
			bycallee.setdefault(k, []).append((a, i))
	# GRAM-token n-gram -> [(fn, pos)] over exact functions' original listings (store / arithmetic patterns)
	grams = {}
	for a, rec in info.items():
		if rec['kind'] != 'ok':
			continue
		t = rec['ot']
		for i in range(len(t) - GRAM + 1):
			grams.setdefault(tuple(t[i:i + GRAM]), []).append((a, i))
	names = {int(x['address'], 16): x['name'] for x in fns}
	c = {'stamp': st, 'ver': VER, 'info': info, 'bycallee': bycallee, 'names': names, 'grams': grams,
	     'lines': pdb_lines()}
	pickle.dump(c, open(CACHEP, 'wb'), pickle.HIGHEST_PROTOCOL)
	print('sibidiom: indexed %d functions in %.0fs' % (len(info), time.time() - t0), file=sys.stderr)
	return c


def pdb_lines():
	"""our VA -> (src path, line) from the build PDB (reccmp's bundled cvdump -l); sorted list of (va, path, line)"""
	import subprocess, reccmp
	cv = os.path.join(os.path.dirname(reccmp.__file__), 'bin', 'cvdump.exe')
	pdb = os.path.join(BUILD, 'LEGORacers2.pdb')
	out = subprocess.run([cv, '-l', pdb], capture_output=True, text=True, errors='replace').stdout
	cur, res = None, []
	hdr = re.compile(r'^\s+(\S.*?) \(.*\), (\w{4}):(\w{8})-')
	pair = re.compile(r'(\d+) (\w{8})')
	for ln in out.splitlines():
		m = hdr.match(ln)
		if m:
			f = m.group(1).replace('\\', '/')
			if f.startswith('../'):
				f = f[3:]
			cur = f if m.group(2) == '0001' else None
			continue
		if cur and ln.startswith('  ') and ln.strip()[:1].isdigit():
			for n, off in pair.findall(ln):
				res.append((0x401000 + int(off, 16), cur, int(n)))
	res.sort()
	return res


def line_of(c, va):
	L = c['lines']
	k = bisect.bisect_right(L, (va, '\xff', 1 << 30)) - 1
	if k < 0:
		return None
	return L[k][1], L[k][2]


_ftext = {}


def show_line(c, va, tag, ctx=0):
	r = line_of(c, va)
	if not r:
		return ['    %s (no line)' % tag]
	f, n = r
	p = os.path.join(ROOT, f)
	if p not in _ftext:
		try:
			_ftext[p] = open(p, encoding='latin-1').read().splitlines()
		except OSError:
			_ftext[p] = []
	L = _ftext[p]
	return ['    %s %s:%d  %s' % (tag, f, k, L[k - 1].strip() if 0 < k <= len(L) else '?') for k in range(n - ctx, n + ctx + 1)]


def patterns(c, a, maxsib=3):
	"""differing regions of N whose ORIGINAL token pattern occurs verbatim in an exact sibling"""
	info, grams = c['info'], c['grams']
	rec = info[a]
	ot, rt = rec['ot'], rec['rt']
	out = []
	for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, ot, rt, autojunk=False).get_opcodes():
		if tag == 'equal':
			continue
		lo, hi = max(0, i1 - 3), min(len(ot), max(i2, i1 + 1) + 3)
		needle = tuple(ot[lo:hi])
		if len(needle) < GRAM + 1:
			continue
		hits = []
		for b, i in grams.get(needle[:GRAM], ()):
			if b != a and tuple(info[b]['ot'][i:i + len(needle)]) == needle:
				hits.append((b, i))
		nb = len({b for b, _ in hits})
		if not hits or nb > 40:  # absent, or too generic to mean anything
			continue
		seen, sibs = set(), []
		for b, i in sorted(hits, key=lambda t: info[t[0]]['size']):
			if b not in seen:
				seen.add(b)
				sibs.append((1.0, b, i + (i1 - lo)))
		w = (i2 - i1) + (j2 - j1)
		out.append({'kind': 'pattern', 'callee': None, 'score': w * len(needle) / 8.0 / (1 + nb / 10.0), 'd': 1.0,
		            'nexact': nb, 'nsib': nb, 'sibs': sibs[:maxsib], 'ow': needle, 'rw': tuple(rt[max(0, j1 - 3):j2 + 3]),
		            'oi': i1, 'rj': j1})
	return out


def sim(a, b):
	if a == b:
		return 1.0
	return difflib.SequenceMatcher(None, a, b, autojunk=False).ratio()


def align(osites, rsites):
	"""-> list of (orig site or None, our site or None) aligned by callee sequence"""
	ok = [k for _, k in osites]
	rk = [k for _, k in rsites]
	out = []
	for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, ok, rk, autojunk=False).get_opcodes():
		if tag == 'equal':
			out += [(osites[i1 + n], rsites[j1 + n]) for n in range(i2 - i1)]
		else:
			out += [(osites[i], None) for i in range(i1, i2)]
			out += [(None, rsites[j]) for j in range(j1, j2)]
	return out


def short(names, k):
	if isinstance(k, int):
		return '%s@%x' % (names.get(k, 'FUN_%08x' % k), k)
	return str(k)


def analyse(c, a, maxsib=3):
	info, by, names = c['info'], c['bycallee'], c['names']
	rec = info[a]
	sites = []
	for o, r in align(rec['os'], rec['rs']):
		if o is not None:
			ow = window(rec['ot'], o[0])
			rw = window(rec['rt'], r[0]) if r is not None else ()
			d = 1.0 - sim(ow, rw)
			if d <= 0:
				continue
			sibs = []
			for b, i in by.get(o[1], ()):
				if b == a:
					continue
				sw = window(info[b]['ot'], i)
				s = sim(sw, ow)
				if s >= MINSIM:
					sibs.append((s, b, i))
			sibs.sort(key=lambda t: (-t[0], info[t[1]]['size']))
			if not sibs:
				continue
			# dedupe by sibling function
			seen, best = set(), []
			for s, b, i in sibs:
				if b not in seen:
					seen.add(b)
					best.append((s, b, i))
			nexact = sum(1 for t in best if t[0] >= 1.0)
			score = d * best[0][0] * len(ow) * (1.5 if nexact else 1.0)
			sites.append({'oi': o[0], 'rj': r[0] if r is not None else None, 'of': o[0] / max(1, len(rec['ot'])), 'kind': 'missing' if r is None else 'differs', 'callee': o[1], 'score': score,
			              'd': d, 'sibs': best[:maxsib], 'nsib': len(best), 'nexact': nexact, 'ow': ow, 'rw': rw})
		else:
			# we call something the original does not call here
			k = r[1]
			sibs = [(b, i) for b, i in by.get(k, ()) if b != a]
			if sibs:
				sites.append({'oi': None, 'rj': r[0], 'kind': 'extra', 'callee': k, 'score': 2.0, 'd': 1.0, 'nexact': 0,
				              'sibs': [(1.0, b, i) for b, i in sibs[:maxsib]], 'nsib': len(sibs),
				              'ow': (), 'rw': window(rec['rt'], r[0])})
	sites += patterns(c, a, maxsib)
	sites.sort(key=lambda s: -s['score'])
	return sites


def src_lines(srcs, fn, callee_name, ctx=1, maxl=6, frac=None):
	"""lines of fn's source mentioning the callee's last name component"""
	if fn not in srcs:
		return ['    (no source)']
	rel, s, e, _ = srcs[fn]
	lines = open(os.path.join(ROOT, rel), encoding='latin-1').read().split('\n')
	body = lines[s - 1:e]
	nm = re.sub(r'\(.*$', '', callee_name)
	nm = nm.split('::')[-1].strip()
	nm = re.sub(r'^[~`]+', '', nm)
	hits = [n for n, l in enumerate(body) if nm and re.search(r'\b' + re.escape(nm) + r'\b', l)] if nm else []
	if not hits:
		# constructors / operators: try the class name
		cls = callee_name.split('::')[0] if '::' in callee_name else ''
		if cls:
			hits = [n for n, l in enumerate(body) if re.search(r'\b' + re.escape(cls) + r'\b', l)]
	out = []
	shown = set()
	for h in hits[:3]:
		for n in range(max(0, h - ctx), min(len(body), h + ctx + 1)):
			if n not in shown:
				shown.add(n)
				out.append('    %s:%d  %s' % (rel, s + n, body[n].rstrip()))
	if not out and frac is not None:
		h = int(frac * (len(body) - 1))
		for n in range(max(0, h - 2), min(len(body), h + 3)):
			out.append('    %s:%d ~ %s' % (rel, s + n, body[n].rstrip()))
	if not out:
		out = ['    %s:%d  (callee %r not named in source; inline/operator)' % (rel, s, nm)]
	return out[:maxl * 3]


_imgr = None


def sib_va(c, b, i):
	"""our VA of instruction i of exact function b (byte-identical, so same index)"""
	global _imgr
	if _imgr is None:
		_imgr = S.Image(OURS)
	rec = c['info'][b]
	disasm_sites(_imgr, rec['r'], rec['size'])
	A = disasm_sites.addrs
	return A[min(i, len(A) - 1)] if A else rec['r']


def report(c, srcs, a, sites, top, fh, show_win):
	info, names = c['info'], c['names']
	rec = info[a]
	print('== 0x%x %s  %.2f%%  %d bytes' % (a, rec['name'], rec['m'] * 100, rec['size']), file=fh)
	for s in sites[:top]:
		what = 'callee ' + short(names, s['callee']) if s['callee'] is not None else 'orig pattern'
		print('  [%s] %s  score %.1f  (window diff %.2f, %d exact sibling(s), %d with the identical orig window)' % (
			s['kind'], what, s['score'], s['d'], s['nsib'], s['nexact']), file=fh)
		if s.get('rj') is not None:
			for l in show_line(c, rec['ra'][min(s['rj'], len(rec['ra']) - 1)], 'ours   ', 1):
				print(l, file=fh)
		else:
			print('    ours    (call missing in ours; orig position %d/%d)' % (s['oi'], len(rec['ot'])), file=fh)
		for sm, b, i in s['sibs']:
			print('   sibling 0x%x %s (orig window sim %.2f):' % (b, info[b]['name'], sm), file=fh)
			for l in show_line(c, sib_va(c, b, i), 'sibling', 1):
				print(l, file=fh)
		if show_win:
			print('   orig : ' + ' | '.join(s['ow']), file=fh)
			print('   ours : ' + ' | '.join(s['rw']), file=fh)


def claimed_set():
	sh = S.SHARED
	cl = set()
	p = os.path.join(sh, 'notes', 'il_targets.md')
	if os.path.exists(p):
		for m in re.finditer(r'0x[0-9a-f]{6}', open(p, encoding='utf-8', errors='replace').read()):
			cl.add(int(m.group(0), 16))
	wd = os.path.join(sh, 'notes', 'workers')
	now = time.time()
	for f in os.listdir(wd) if os.path.isdir(wd) else ():
		fp = os.path.join(wd, f)
		if f.endswith('.md') and f != 'sib1.md' and now - os.stat(fp).st_mtime < 8 * 3600:
			for m in re.finditer(r'^FN (0x[0-9a-f]{6})', open(fp, encoding='utf-8', errors='replace').read(), re.M):
				cl.add(int(m.group(1), 16))
	return cl


def main():
	ap = argparse.ArgumentParser()
	ap.add_argument('addr', nargs='?')
	ap.add_argument('--all', action='store_true')
	ap.add_argument('--top', type=int, default=5)
	ap.add_argument('--out')
	ap.add_argument('--win', action='store_true', help='print the token windows too')
	args = ap.parse_args()
	c = build()
	srcs = S.get_sources()
	if args.addr:
		a = int(args.addr, 16)
		if a not in c['info'] or c['info'][a]['kind'] != 'below':
			print('0x%x is not a non-exact function in this build' % a)
			return 1
		report(c, srcs, a, analyse(c, a), args.top, sys.stdout, args.win)
		return 0
	cl = claimed_set()
	rows = []
	for a, rec in c['info'].items():
		if rec['kind'] != 'below':
			continue
		sites = analyse(c, a)
		if not sites:
			continue
		gain = sum(s['score'] for s in sites[:5])
		rows.append((gain, a, sites))
	rows.sort(key=lambda r: -r[0])
	fh = open(args.out, 'w', encoding='utf-8') if args.out else sys.stdout
	print('# sibidiom ranking: %d non-exact functions with an exact sibling idiom (C = claimed in il_targets)' % len(rows), file=fh)
	for g, a, sites in rows:
		rec = c['info'][a]
		print('%7.1f 0x%x %6.2f%% %5d %s %s  top: %s' % (g, a, rec['m'] * 100, rec['size'], 'C' if a in cl else ' ',
		      rec['name'][:40], ', '.join('%s:%s' % (s['kind'][0], short(c['names'], s['callee'])[:40]) for s in sites[:3])), file=fh)
	print('\n# details', file=fh)
	for g, a, sites in rows:
		report(c, srcs, a, sites, args.top, fh, args.win)
	return 0


if __name__ == '__main__':
	sys.exit(main())
