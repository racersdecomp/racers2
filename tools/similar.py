#!/usr/bin/env python
"""similar.py - find matched (reccmp 100%) functions that look like a given original function.

  similar.py <addr> [-k 5] [--show]      top-k matched functions most similar to <addr>
  similar.py --clones [--min 0.9]        write notes/similar_clones.md (unmatched with a matched cousin,
                                         plus clusters of unmatched near-duplicates) and print numbers
  similar.py --rebuild                   drop and rebuild the cache

The ORIGINAL exe is disassembled with capstone; every game function becomes a sequence of normalised
instruction tokens: mnemonic + operand shape. Absolute addresses, call/jump targets, stack and struct
displacements and immediates are masked into classes (0, 1, -1, small, big, ADDR, ...); general registers
are reduced to their size class (--regs canon: renamed by first appearance, --regs exact: kept).
Similarity = 0.5 * weighted trigram Jaccard + 0.5 * aligned edit ratio (difflib over the token sequences).
Index cache: notes/similar_cache/ (in the main checkout); a query takes well under 2 s once cached.
Inputs (local, found through LR2_SHARED or the git common dir): iso/install exe, ghidra_out2/functions.csv,
notes/reccmp.json (matched set), notes/library_functions*.csv. Source: this tree's src/ (annotations).
"""
import argparse, csv, difflib, glob, os, pickle, re, struct, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)


def _shared():
	v = os.environ.get('LR2_SHARED')
	if v:
		return v
	try:
		c = subprocess.check_output(['git', '-C', ROOT, 'rev-parse', '--path-format=absolute', '--git-common-dir'],
		                            text=True).strip()
		return os.path.dirname(c)
	except Exception:
		return ROOT


SHARED = _shared()
EXE = os.path.join(SHARED, 'iso', 'install', 'LEGO Racers 2.exe')
FUNCS = os.path.join(SHARED, 'ghidra_out2', 'functions.csv')
RECCMP = os.path.join(SHARED, 'notes', 'reccmp.json')
CACHE = os.path.join(SHARED, 'notes', 'similar_cache')
LIBCSV = sorted(glob.glob(os.path.join(SHARED, 'notes', 'library_functions*.csv')))
GAME_END = 0x519e90
IMGBASE = 0x400000
VERSION = 4
N = 3  # n-gram size
MINLEN_CLONE = 8  # instructions; shorter functions are not listed as clone targets


# ----------------------------------------------------------------------------------------------- exe
class Image:
	def __init__(self, path):
		self.d = open(path, 'rb').read()
		pe = struct.unpack_from('<I', self.d, 0x3c)[0]
		nsec = struct.unpack_from('<H', self.d, pe + 6)[0]
		osz = struct.unpack_from('<H', self.d, pe + 20)[0]
		self.secs = []
		o = pe + 24 + osz
		for i in range(nsec):
			vs, va, rs, rp = struct.unpack_from('<IIII', self.d, o + 8)
			self.secs.append((va + IMGBASE, max(vs, rs), rp))
			o += 40

	def read(self, addr, n):
		for va, sz, rp in self.secs:
			if va <= addr < va + sz:
				return self.d[rp + addr - va: rp + addr - va + n]
		return b''


_cs = None


def cs():
	global _cs
	if _cs is None:
		import capstone
		_cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
		_cs.detail = True
	return _cs


# ----------------------------------------------------------------------------------------- normalise
REGFAM = {}
for _i, _f in enumerate(['ax', 'cx', 'dx', 'bx', 'sp', 'bp', 'si', 'di']):
	REGFAM['e' + _f] = (_f, 32)
	REGFAM[_f] = (_f, 16)
for _f, _lo, _hi in (('ax', 'al', 'ah'), ('cx', 'cl', 'ch'), ('dx', 'dl', 'dh'), ('bx', 'bl', 'bh')):
	REGFAM[_lo] = (_f, 8)
	REGFAM[_hi] = (_f, 8)


def immcls(v, signed32):
	if v == 0:
		return '0'
	if v == 1:
		return '1'
	if v == -1 or v == 0xffffffff:
		return 'm1'
	if IMGBASE <= v < 0x700000:
		return 'A'
	if -0x80 <= v <= 0x7f:
		return 's'
	return 'i'


def dispcls(d, base, index):
	if not base and not index:
		return 'A' if IMGBASE <= (d & 0xffffffff) < 0x700000 else 'a'
	if d == 0:
		return ''
	return 'd'


def norm_insn(ins, regmode, canon):
	"""-> token string for one capstone instruction"""
	from capstone import x86
	mn = ins.mnemonic
	if mn.startswith('j') or mn.startswith('loop') or mn == 'call':
		# control transfer: keep condition, mask the target
		ops = ins.operands
		if len(ops) == 1 and ops[0].type == x86.X86_OP_IMM:
			return mn + ' T'
	parts = []
	for op in ins.operands:
		if op.type == x86.X86_OP_REG:
			parts.append(regtok(ins.reg_name(op.reg), regmode, canon))
		elif op.type == x86.X86_OP_IMM:
			parts.append(immcls(op.imm, True))
		elif op.type == x86.X86_OP_MEM:
			m = op.mem
			b = ins.reg_name(m.base) if m.base else ''
			x = ins.reg_name(m.index) if m.index else ''
			seg = ins.reg_name(m.segment) + ':' if m.segment else ''
			if b in ('esp', 'ebp'):
				bt = 'S' + b[1:]
			else:
				bt = regtok(b, regmode, canon) if b else ''
			s = '%s[%s%s%s%s]%d' % (seg, bt, '+' + regtok(x, regmode, canon) + '*%d' % m.scale if x else '',
			                         '+' + dispcls(m.disp, b, x), '', op.size)
			parts.append(s)
	return mn + ' ' + ','.join(parts) if parts else mn


def regtok(r, regmode, canon):
	if not r:
		return ''
	if regmode == 'exact':
		return r
	fam = REGFAM.get(r)
	if fam is None:  # st0, xmm, ...
		return 'st' if r.startswith('st') else r
	f, w = fam
	if f in ('sp', 'bp'):
		return r
	if regmode == 'canon':
		if f not in canon:
			canon[f] = 'r%d' % len(canon)
		return canon[f] + ('' if w == 32 else str(w))
	return 'r' + ('' if w == 32 else str(w))


def tokenize(img, addr, size, regmode='class'):
	code = img.read(addr, size)
	toks, raws = [], []
	canon = {}
	for ins in cs().disasm(code, addr):
		toks.append(norm_insn(ins, regmode, canon))
	return toks


# ---------------------------------------------------------------------------------------------- index
def ngrams(ids, n=N):
	"""multiset of n-grams over token ids (ints); grams are ints"""
	seq = [0] * (n - 1) + list(ids) + [1]
	out = {}
	for i in range(len(seq) - n + 1):
		g = 0
		for t in seq[i:i + n]:
			g = g * 65536 + t
		out[g] = out.get(g, 0) + 1
	return out


def jac(a, b):
	if len(a) > len(b):
		a, b = b, a
	inter = 0
	for g, c in a.items():
		d = b.get(g)
		if d:
			inter += c if c < d else d
	ta, tb = sum(a.values()), sum(b.values())
	un = ta + tb - inter
	return inter / un if un else 1.0


def ratio(a, b):
	if not a and not b:
		return 1.0
	return difflib.SequenceMatcher(None, a, b, autojunk=False).ratio()


class Index:
	pass


def load_funcs():
	libs = set()
	for p in LIBCSV:
		for r in csv.DictReader(open(p)):
			libs.add(int(r['address'], 16))
	out = []
	for r in csv.DictReader(open(FUNCS)):
		a = int(r['address'], 16)
		if a >= GAME_END or a in libs:
			continue
		out.append((a, int(r['size']), r['name'], r['thunk'] == 'true'))
	return out


def build_index(regmode='class', verbose=True):
	t0 = time.time()
	img = Image(EXE)
	idx = Index()
	idx.funcs = {}
	vocab = {'^': 0, '$': 1}
	for a, sz, name, thunk in load_funcs():
		if thunk:
			continue
		toks = tokenize(img, a, sz, regmode)
		ids = [vocab.setdefault(t, len(vocab)) for t in toks]
		idx.funcs[a] = (sz, name, ids)
	idx.vocab = [t for t, _ in sorted(vocab.items(), key=lambda kv: kv[1])]
	idx.regmode = regmode
	idx.version = VERSION
	idx.stamp = os.stat(EXE).st_mtime, os.stat(FUNCS).st_mtime
	idx.grams = {a: ngrams(t[2]) for a, t in idx.funcs.items()}
	idx.post = None
	if verbose:
		print('index built: %d functions in %.1fs' % (len(idx.funcs), time.time() - t0), file=sys.stderr)
	return idx


def get_index(regmode='class', rebuild=False):
	os.makedirs(CACHE, exist_ok=True)
	p = os.path.join(CACHE, 'index_%s.pkl' % regmode)
	if not rebuild and os.path.exists(p):
		try:
			idx = pickle.load(open(p, 'rb'))
			if idx.version == VERSION and idx.stamp == (os.stat(EXE).st_mtime, os.stat(FUNCS).st_mtime):
				return idx
		except Exception:
			pass
	idx = build_index(regmode)
	pickle.dump(idx, open(p, 'wb'), pickle.HIGHEST_PROTOCOL)
	return idx


def get_status(rebuild=False):
	"""addr -> (matching, name, kind) for every function reccmp knows. kind: ok|below|stub"""
	p = os.path.join(CACHE, 'status.pkl')
	st = os.stat(RECCMP).st_mtime
	if not rebuild and os.path.exists(p):
		try:
			s = pickle.load(open(p, 'rb'))
			if s['stamp'] == st:
				return s['map']
		except Exception:
			pass
	import json
	d = json.load(open(RECCMP))['data']
	m = {}
	for x in d:
		if x.get('type') != 1 or x.get('library'):
			continue
		a = int(x['address'], 16)
		mt = x['matching']
		kind = 'stub' if x.get('stub') else ('ok' if mt >= 0.99999 else 'below')
		m[a] = (mt, x['name'], kind)
	pickle.dump({'stamp': st, 'map': m}, open(p, 'wb'))
	return m


# -------------------------------------------------------------------------------------------- source
def get_sources():
	"""addr -> (relpath, startline, endline) of every `// FUNCTION:` annotated body in this tree's src/"""
	import lr2ann
	srcdir = os.path.join(ROOT, 'src')
	files = lr2ann.source_files([srcdir])
	stamp = max(os.stat(f).st_mtime for f in files), len(files)
	key = re.sub(r'\W', '_', os.path.abspath(ROOT))
	p = os.path.join(CACHE, 'src_%s.pkl' % key)
	if os.path.exists(p):
		try:
			s = pickle.load(open(p, 'rb'))
			if s['stamp'] == stamp:
				return s['map']
		except Exception:
			pass
	m = {}
	for f in files:
		text = open(f, encoding='latin-1').read()
		if '// FUNCTION: LEGORACERS2' not in text and '// STUB: LEGORACERS2' not in text:
			continue
		code = lr2ann.strip_code(text)
		lines = text.split('\n')
		offs = [0]
		for ln in lines:
			offs.append(offs[-1] + len(ln) + 1)
		for n, ln in enumerate(lines, 1):
			mm = lr2ann.ANN.match(ln)
			if not mm or mm.group(1) not in ('FUNCTION', 'STUB'):
				continue
			a = int(mm.group(2), 16)
			i = offs[n]  # start of next line
			j = code.find('{', i)
			k = code.find(';', i)
			if j < 0 or (0 <= k < j):
				end = n + 1
			else:
				depth, q = 0, j
				while q < len(code):
					c = code[q]
					if c == '{':
						depth += 1
					elif c == '}':
						depth -= 1
						if depth == 0:
							break
					q += 1
				end = code.count('\n', 0, q) + 1
			rel = os.path.relpath(f, ROOT).replace('\\', '/')
			m[a] = (rel, n, end, mm.group(1) == 'STUB')
	pickle.dump({'stamp': stamp, 'map': m}, open(p, 'wb'))
	return m


def src_text(srcs, a):
	if a not in srcs:
		return None
	rel, s, e, _ = srcs[a]
	lines = open(os.path.join(ROOT, rel), encoding='latin-1').read().split('\n')
	return '\n'.join(lines[s - 1:e])


# -------------------------------------------------------------------------------------------- search
def candidates(idx, a, pool, maxpost=300, top=40):
	"""pool: set of addresses allowed. Rare-trigram overlap prefilter -> exact Jaccard."""
	if idx.post is None:
		post = {}
		for x, g in idx.grams.items():
			for k in g:
				post.setdefault(k, []).append(x)
		idx.post = post
	ga = idx.grams[a]
	score = {}
	for g in ga:
		pl = idx.post[g]
		if len(pl) > maxpost:
			continue
		for b in pl:
			if b != a and b in pool:
				score[b] = score.get(b, 0) + 1
	la = len(idx.funcs[a][2])
	cand = sorted(score.items(), key=lambda kv: -kv[1])[:top * 3]
	out = []
	for b, _ in cand:
		lb = len(idx.funcs[b][2])
		if min(la, lb) < 0.5 * max(la, lb):
			continue
		out.append((jac(ga, idx.grams[b]), b))
	out.sort(reverse=True)
	return out[:top]


def similarity(idx, a, b, j=None):
	if j is None:
		j = jac(idx.grams[a], idx.grams[b])
	r = ratio(idx.funcs[a][2], idx.funcs[b][2])
	return 0.5 * j + 0.5 * r, j, r


def brute(idx, a, pool, top):
	ga, la = idx.grams[a], len(idx.funcs[a][2])
	out = []
	for b in pool:
		lb = len(idx.funcs[b][2])
		if b == a or min(la, lb) < 0.5 * max(la, lb):
			continue
		out.append((jac(ga, idx.grams[b]), b))
	out.sort(reverse=True)
	return out[:top]


def topk(idx, a, pool, k, short_ok=True, fast=False):
	res = []
	cand = brute(idx, a, pool, max(k * 4, 12)) if fast else candidates(idx, a, pool, top=max(k * 4, 12))
	for j, b in cand:
		s, j, r = similarity(idx, a, b, j)
		res.append((s, b, j, r))
	res.sort(reverse=True)
	return res[:k]


# ---------------------------------------------------------------------------------------- operand diff
def disasm_raw(img, a, size):
	return [(i.address, i.mnemonic, i.op_str) for i in cs().disasm(img.read(a, size), a)]


NUM = re.compile(r'-?0x[0-9a-f]+|-?\b\d+\b')


def operand_diffs(idx, img, a, b, names, limit=12):
	"""Aligned instruction pairs of a (target) and b (cousin) whose raw operands differ."""
	ta, tb = idx.funcs[a][2], idx.funcs[b][2]
	ra, rb = disasm_raw(img, a, idx.funcs[a][0]), disasm_raw(img, b, idx.funcs[b][0])
	sm = difflib.SequenceMatcher(None, ta, tb, autojunk=False)
	diffs = []
	extra_a = extra_b = 0
	for tag, i1, i2, j1, j2 in sm.get_opcodes():
		if tag == 'equal':
			for k in range(i2 - i1):
				x, y = ra[i1 + k], rb[j1 + k]
				if (x[1], x[2]) != (y[1], y[2]):
					if x[1] in ('call', 'jmp') or x[1].startswith('j'):
						if x[1] in ('call',):
							diffs.append(('call', hexn(x[2], names), hexn(y[2], names)))
						continue  # jump targets differ by layout
					na, nb = NUM.findall(x[2]), NUM.findall(y[2])
					if na != nb:
						diffs.append((x[1], hexn(x[2], names), hexn(y[2], names)))
		else:
			extra_a += i2 - i1
			extra_b += j2 - j1
	return diffs, extra_a, extra_b


def hexn(s, names):
	def f(m):
		t = m.group(0)
		try:
			v = int(t, 16)
		except ValueError:
			return t
		return t + ('<%s>' % names[v] if v in names else '')
	return NUM.sub(f, s)


def name_of(idx, status, a):
	if a in status:
		return status[a][1]
	return idx.funcs[a][1] if a in idx.funcs else '?'


def fmt_src(srcs, a):
	if a not in srcs:
		return '(no source)'
	rel, s, e, st = srcs[a]
	return '%s:%d-%d%s' % (rel, s, e, ' [STUB]' if st else '')


# ------------------------------------------------------------------------------------------ commands
def cmd_query(args):
	t0 = time.time()
	idx = get_index(args.regs, args.rebuild)
	status = get_status(args.rebuild)
	srcs = get_sources()
	a = int(args.addr, 16)
	if a not in idx.funcs:
		sys.exit('0x%x is not a game function in the index' % a)
	matched = {x for x, (m, n, k) in status.items() if k == 'ok' and x in idx.funcs
	           and len(idx.funcs[x][2]) >= 3}
	res = topk(idx, a, matched - {a}, args.k, fast=True)
	st = status.get(a)
	print('target 0x%x %s  (%d bytes, %d insns)  reccmp: %s  src: %s' % (
		a, name_of(idx, status, a), idx.funcs[a][0], len(idx.funcs[a][2]),
		'%.1f%%' % (st[0] * 100) if st else 'no source', fmt_src(srcs, a) if a in srcs else '-'))
	img = Image(EXE)
	names = {x: n for x, (m, n, k) in status.items()}
	for s, b, j, r in res:
		print('%.3f  0x%x  %-44s %s  (jac %.2f edit %.2f, %d insns)' % (
			s, b, name_of(idx, status, b), fmt_src(srcs, b), j, r, len(idx.funcs[b][2])))
		if args.diffs:
			ds, ea, eb = operand_diffs(idx, img, a, b, names)
			for d in ds[:10]:
				print('        %-6s %-34s vs %s' % d)
			if ea or eb:
				print('        (%d insns only in target, %d only in cousin)' % (ea, eb))
		if args.show:
			t = src_text(srcs, b)
			print('----- source of 0x%x -----' % b)
			print(t if t else '(source not found in this tree)')
			print('-----')
	if a in srcs and args.show:
		print('===== current source of target 0x%x =====' % a)
		print(src_text(srcs, a))
	print('(%.2fs)' % (time.time() - t0), file=sys.stderr)


def band(m):
	if m is None:
		return 'no source'
	if m >= 0.9:
		return '90-99.9%'
	if m >= 0.8:
		return '80-90%'
	if m >= 0.5:
		return '50-80%'
	return '<50%'


BANDS = ['90-99.9%', '80-90%', '50-80%', '<50%', 'no source']


def cmd_clones(args):
	t0 = time.time()
	idx = get_index(args.regs, args.rebuild)
	status = get_status(args.rebuild)
	srcs = get_sources()
	img = Image(EXE)
	names = {x: n for x, (m, n, k) in status.items()}
	matched = {x for x, (m, n, k) in status.items() if k == 'ok' and x in idx.funcs
	           and len(idx.funcs[x][2]) >= 3}
	# folded shared bodies (several functions at one address) are not interesting
	targets = []
	for a, (sz, name, toks) in idx.funcs.items():
		if a in matched or len(toks) < args.minlen:
			continue
		st = status.get(a)
		targets.append((a, st[0] if st and st[2] != 'stub' else None))
	targets.sort()
	unmatched = {a for a, _ in targets}
	rows = []
	for n, (a, m) in enumerate(targets):
		top = topk(idx, a, matched, 3)
		if top and top[0][0] >= args.floor:
			rows.append((a, m, top))
	rows.sort(key=lambda r: -r[2][0][0])
	cnt = {}
	for th in (0.95, 0.9, 0.8):
		sel = [r for r in rows if r[2][0][0] >= th]
		cnt[th] = (len(sel), {b: sum(1 for r in sel if band(r[1]) == b) for b in BANDS})
	# clusters among unmatched (no matched cousin needed)
	parent = {a: a for a in unmatched}

	def find(x):
		while parent[x] != x:
			parent[x] = parent[parent[x]]
			x = parent[x]
		return x
	edges = {}
	for a in sorted(unmatched):
		for s, b, j, r in topk(idx, a, unmatched - {a}, 4):
			if s >= args.min:
				edges[(a, b)] = s
				parent[find(a)] = find(b)
	clusters = {}
	for a in unmatched:
		clusters.setdefault(find(a), []).append(a)
	clusters = [sorted(c) for c in clusters.values() if len(c) > 1]
	with_cousin = {r[0]: r[2][0][0] for r in rows if r[2][0][0] >= args.min}
	hist = {}
	for c in clusters:
		hist[len(c)] = hist.get(len(c), 0) + 1
	# write report
	out = []
	W = out.append
	W('# Clone candidates (tools/similar.py --clones, min %.2f)' % args.min)
	W('')
	W('Generated from the original exe (%d game functions indexed) and notes/reccmp.json (%d matched, '
	  'non-library). Targets: unmatched functions with >= %d instructions.' % (len(idx.funcs), len(matched), args.minlen))
	W('')
	W('## Numbers')
	W('')
	W('| best matched cousin | functions | ' + ' | '.join(BANDS) + ' |')
	W('|---|---|' + '---|' * len(BANDS))
	for th in (0.95, 0.9, 0.8):
		c, bb = cnt[th]
		W('| >= %.2f | %d | ' % (th, c) + ' | '.join(str(bb[b]) for b in BANDS) + ' |')
	W('')
	W('(%d unmatched targets in total; bands = current reccmp similarity of the target.)' % len(targets))
	W('')
	W('## Clusters of unmatched near-duplicates (similarity >= %.2f, single linkage)' % args.min)
	W('')
	W('Size histogram: ' + ', '.join('%d:%d' % (k, hist[k]) for k in sorted(hist)) + '  (size: number of clusters)')
	cl_nocousin = [c for c in clusters if not any(x in with_cousin for x in c)]
	W('')
	W('%d clusters, %d functions; %d clusters (%d functions) have no member with a matched cousin >= %.2f '
	  '(solve one, clone the rest).' % (len(clusters), sum(map(len, clusters)), len(cl_nocousin),
	                                    sum(map(len, cl_nocousin)), args.min))
	W('')
	for c in sorted(cl_nocousin, key=lambda c: (-len(c), c[0]))[:args.maxclusters]:
		W('- size %d, %d insns: ' % (len(c), len(idx.funcs[c[0]][2])) + ', '.join(
			'0x%x%s' % (x, '' if status.get(x) is None else ' (%d%%)' % int(status[x][0] * 100)) for x in c[:12])
		  + (' ...' if len(c) > 12 else ''))
	W('')
	W('## Unmatched functions with a matched near-duplicate')
	W('')
	W('Columns: target (current reccmp percent), best cousin + source, similarity. `diff` lists aligned instructions '
	  'whose operands differ (target vs cousin): these are the offsets/immediates/targets to change when you '
	  'clone the cousin source. Only the top %d are detailed.' % args.detail)
	W('')
	shown = 0
	for a, m, top in rows:
		if top[0][0] < args.min:
			break
		s, b, j, r = top[0]
		W('### 0x%x %s  [%s]  ->  0x%x %s (%.3f)' % (
			a, name_of(idx, status, a), '%d%%' % int(m * 100) if m is not None else 'no source',
			b, name_of(idx, status, b), s))
		W('- target src: %s ; cousin src: %s ; %d vs %d insns' % (
			fmt_src(srcs, a), fmt_src(srcs, b), len(idx.funcs[a][2]), len(idx.funcs[b][2])))
		if len(top) > 1:
			W('- also: ' + ', '.join('0x%x (%.2f)' % (x[1], x[0]) for x in top[1:]))
		if shown < args.detail:
			ds, ea, eb = operand_diffs(idx, img, a, b, names)
			if ds or ea or eb:
				W('- diff (%d operand diffs, %d insns only in target, %d only in cousin):' % (len(ds), ea, eb))
				for d in ds[:8]:
					W('  - `%s`: `%s` vs `%s`' % d)
			shown += 1
		W('')
	os.makedirs(os.path.join(SHARED, 'notes'), exist_ok=True)
	path = os.path.join(SHARED, 'notes', 'similar_clones.md')
	open(path, 'w', encoding='utf-8').write('\n'.join(out) + '\n')
	print('wrote', path, '(%.0fs)' % (time.time() - t0))
	for th in (0.95, 0.9, 0.8):
		print('>= %.2f: %d  %s' % (th, cnt[th][0], cnt[th][1]))
	print('clusters (>=%.2f): %d, hist %s; without matched cousin: %d clusters/%d funcs' % (
		args.min, len(clusters), hist, len(cl_nocousin), sum(map(len, cl_nocousin))))
	import json
	json.dump({'rows': [(a, m, [(x[1], round(x[0], 4)) for x in top]) for a, m, top in rows],
	           'clusters': clusters}, open(os.path.join(CACHE, 'clones.json'), 'w'))


def main():
	ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	ap.add_argument('addr', nargs='?')
	ap.add_argument('-k', type=int, default=5)
	ap.add_argument('--show', action='store_true', help='print the source text of each cousin (and the target)')
	ap.add_argument('--diffs', action='store_true', help='list differing operands per cousin')
	ap.add_argument('--clones', action='store_true')
	ap.add_argument('--min', type=float, default=0.9)
	ap.add_argument('--floor', type=float, default=0.8, help='clones: minimum best similarity kept in the counts')
	ap.add_argument('--minlen', type=int, default=MINLEN_CLONE)
	ap.add_argument('--detail', type=int, default=150)
	ap.add_argument('--maxclusters', type=int, default=80)
	ap.add_argument('--regs', choices=['class', 'canon', 'exact'], default='class')
	ap.add_argument('--rebuild', action='store_true')
	args = ap.parse_args()
	if args.clones:
		return cmd_clones(args)
	if args.rebuild and not args.addr:
		get_index(args.regs, True)
		get_status(True)
		return
	if not args.addr:
		ap.error('address or --clones required')
	cmd_query(args)


if __name__ == '__main__':
	main()
