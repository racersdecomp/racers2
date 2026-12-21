#!/usr/bin/env python
"""Pre-report gate for workers and integrators (run through tools/precheck.sh from a worktree root).

  tools/precheck.sh [--base REF] [--notes FILE] [--no-build] [--static] [--all-low]

Checks (each prints PASS / FAIL / INFO with file:line details; the exit code is 1 if any FAILs):
  a  no address annotated twice in src/ and third_party/ (duplicates marked FOLDED are allowed)
  b  no // GLOBAL: on a MEMBER inside the cGameManager object (0x5543f8-0x55dfd8; the object's own
     annotation at exactly 0x5543f8 is allowed), on the shared float pool
     (0x52f2d0-0x52f408) or on any constant of tools/shared_constants.txt
  c  no collapsed backslashes in string literals that look like file paths (checked against the
     original's strings in <shared>/notes/exe_strings.txt when that file exists)
  d  no empty placeholder class (sizeof 1) that is allocated with new or embedded by value
  e  regression gate: every function at 100% on the base (default: merge-base with integration)
     is still at 100%. The base is built once per commit in a temporary git worktree and its
     reccmp JSON cached in <shared>/notes/reccmp_cache/<commit>.json
  s  independent full-extent test of every function reccmp reports at 100% (tools/sizecheck.py; with --quick
     only the in-scope functions): reccmp reads the original over OUR function's length, so a function that is
     a prefix of the original, or whose original continues after an int3, can score 100% falsely
  g  no generated stub (src/stubs_auto.cpp) named FUN_<address> for an address that a FUNCTION annotation
     implements elsewhere ("view class shadowing": the stub silently replaces the real function for
     callers that use the view class)
  n  no // GLOBAL: in a .cpp on a variable named like a `static` of a header (reccmp resolves the name
     ambiguously across the header's per-unit copies; b231's g_unkHalf / g_noname drops)
  h  no address that had a real FUNCTION body at the base is now a generated (empty) or hand STUB annotation:
     `inline`-ing / deleting an annotated function makes autostub write an empty stub for other units' callers
  t  (INFO) slight drops of functions whose own source did not change, with a declaration added/removed earlier in the unit or
     in an included header: labelled `tie-flip candidate`, appended to <shared>/notes/tieflips.tsv (see tools/tieflip.py)
  f  functions below 70% that this branch annotates (lines added since the base; --all-low: all)
     and that have no CLOSE-REVIEWED / REVIEWED-OK mark in the --notes file (INFO without --notes)
  bss  (needs a build) tools/exe_score.py --guards: .bss once-guards in place, paired-variable order and .bss size must not
     fall below tools/bss_baseline.json; prints the units affected (~15 s)
  foldpins  (needs a build) tools/foldpins.py --check: every fold pin of third_party/strmbase/library_folds.txt still
     names a symbol of the build, at the body the original's vtable slots pair with
  lint  reccmp-decomplint error count (total and per kind) must not exceed tools/lint_baseline.txt (tools/lintgate.py)
  spec  when docs/spec/ (or tools/speclint.py) changed since the base or in the working tree: tools/speclint.py
     must pass (no addresses, placeholder identifiers, C/asm code fences, code vocabulary or links out of the
     clean-room specification set; see docs/spec/CONTRIBUTING.md). Runs with the static checks.
  data  referenced-data mismatches (tools/datacheck.py) in functions at 100%: all of them (~1 min), so a change that
     shifts data or lifts a function to 100% elsewhere is caught; --quick without header changes: changed units only
  namefit  tools/namefit.tsv (order-fit names, rule D10): every row is defined in its unit under a
     `UNSURE-NAME (NAME-FIT)` comment and every such comment in src/ has a row. Runs with the static checks.
  helperfit  tools/helperfit.tsv (fitted file-local helpers, plan_1214 M0 f): rows and `HELPER-FIT` comments in src/
     agree. Runs with the static checks.
  short  (WARN only, never FAILs) tools/dataaudit.py POSSIBLY-SHORT: tables our build declares shorter than the original's object;
         waivers in tools/dataaudit_waivers.txt. ~10 s, also in --quick.
  readme (WARN only, never FAILs) a tools/*.py|*.sh (or kept subdirectory script) with no line in tools/README.md.
  order  (WARN only, never FAILs) tools/ordercheck.py on the functions whose source changed vs the base and are
     below 100%: a memory load/store that crossed a call in a different direction than in the original (automated
     statement moves can raise the score while contradicting the original's order; equiv.py cannot see it).
--equiv (needs a build): run tools/equiv.py on the functions this branch changed (FUNCTION lines
added, or similarity different from the base) and FAIL on DIFFERENT. Part of the default FULL precheck
(skipped by --quick; --no-equiv turns it off).
--static runs a-d and g only; --no-build reuses the exe in build/ for e and f.
"""
import argparse
import bisect
import json
import os
import re
import shutil
import subprocess
import sys
import time
import lr2paths

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lr2ann   # noqa: E402
import reccmp_noise   # noqa: E402  known false drops (immediate equal to one of our function addresses)
import expected_drops   # noqa: E402

ROOT = os.getcwd()
SHARED = os.environ.get('LR2_SHARED', ROOT)
GM = (0x5543f8, 0x55dfd8)            # cGameManager object, size 0x9be0
FLOAT_POOL = (0x52f2d0, 0x52f408)    # inclusive
LOCK_STALE_S = 20 * 60
results = []
timings = []


class stage:
	"""with stage('name'): ... prints and records the wall time of a precheck stage."""
	def __init__(self, name):
		self.name = name

	def __enter__(self):
		self.t = time.time()
		return self

	def __exit__(self, *a):
		d = time.time() - self.t
		timings.append((self.name, d))
		print('[TIME] %-28s %6.1f s' % (self.name, d))
		sys.stdout.flush()


def report(check, status, title, details=()):
	results.append(status)
	print('[%s] %s  %s' % (status, check, title))
	for d in list(details)[:60]:
		print('       ' + d)
	if len(details) > 60:
		print('       ... and %d more' % (len(details) - 60))
	sys.stdout.flush()


def rel(p):
	return os.path.relpath(p, ROOT).replace('\\', '/')


from lr2common import git  # the one copy (lr2common.py; was local, sco36)
# ----------------------------------------------------------------------------------- a: duplicates

def check_a(anns):
	cat = {'FUNCTION': 'code', 'STUB': 'code', 'LIBRARY': 'code', 'TEMPLATE': 'code', 'SYNTHETIC': 'code',
	       'GLOBAL': 'data', 'STRING': 'data', 'VTABLE': 'vtable'}
	groups = {}
	for p, n, kind, addr, rest in anns:
		groups.setdefault((cat[kind], addr), []).append((p, n, kind, rest))
	bad = []
	for (c, addr), g in sorted(groups.items(), key=lambda x: x[0][1]):
		if len(g) < 2:
			continue
		if len([x for x in g if 'FOLDED' not in x[3].split()]) <= 1:
			continue
		bad.append('0x%x: %s' % (addr, '; '.join('%s:%d %s' % (rel(p), n, k) for p, n, k, _ in g)))
	# A comment between // FUNCTION: / // STUB: and the definition makes reccmp drop the function
	# (a single name comment followed by a blank line is a name reference and is fine).
	lost = []
	cache = {}
	for p, n, kind, addr, rest in anns:
		if kind not in ('FUNCTION', 'STUB'):
			continue
		lines = cache.setdefault(p, open(p, encoding='latin-1').read().split('\n'))
		k = n
		while k < len(lines) and lines[k].strip().startswith('//') and not lr2ann.ANN.match(lines[k]):
			k += 1
		if k > n and k < len(lines) and lines[k].strip() and not lines[k].strip().startswith('//'):
			lost.append('%s:%d %s 0x%x is separated from its definition by a comment: reccmp ignores it' % (rel(p), n, kind, addr))
	report('a', 'FAIL' if bad or lost else 'PASS', 'addresses annotated twice: %d, annotations reccmp drops: %d' % (len(bad), len(lost)), bad + lost)


# ------------------------------------------------------------------------------ b: forbidden GLOBALs

def load_shared_constants():
	p = os.path.join(ROOT, 'tools', 'shared_constants.txt')
	if not os.path.exists(p):
		return None
	out = {}
	for l in open(p):
		if l.strip() and not l.startswith('#'):
			w = l.split()
			out[int(w[0], 16)] = int(w[1])
	return out


def check_b(anns):
	shared = load_shared_constants()
	bad, note = [], []
	for p, n, kind, addr, rest in anns:
		if kind != 'GLOBAL':
			continue
		why = None
		if addr == GM[0]:
			note.append('%s:%d GLOBAL 0x%x is the cGameManager object itself (its base address): allowed' % (rel(p), n, addr))
		elif GM[0] <= addr < GM[1]:
			why = 'inside the cGameManager object 0x5543f8-0x55dfd8 (+0x%x)' % (addr - GM[0])
		elif FLOAT_POOL[0] <= addr <= FLOAT_POOL[1]:
			units = shared.get(addr) if shared is not None else None
			if units is None and shared is not None:
				note.append('%s:%d GLOBAL 0x%x in the float pool, not referenced as a memory operand by the original' % (rel(p), n, addr))
			elif units is not None and units <= 1:
				note.append('%s:%d GLOBAL 0x%x in the float pool, used by 1 unit only (its own constant): allowed' % (rel(p), n, addr))
			else:
				why = 'in the shared float pool 0x52f2d0-0x52f408%s' % (' (%d units)' % units if units else '')
		elif shared and shared.get(addr, 0) >= 3:
			why = 'shared constant used by %d units (tools/shared_constants.txt)' % shared[addr]
		if why:
			bad.append('%s:%d GLOBAL 0x%x %s' % (rel(p), n, addr, why))
	if shared is None:
		note.append('tools/shared_constants.txt missing: only the fixed ranges were checked')
	report('b', 'FAIL' if bad else 'PASS', 'forbidden GLOBAL annotations: %d' % len(bad), bad + note)


# ---------------------------------------------------------------------------- c: collapsed slashes

ESC = {'n': '\n', 't': '\t', 'r': '\r', 'a': '\a', 'b': '\b', 'f': '\f', 'v': '\v', '0': '\0',
       '\\': '\\', '"': '"', "'": "'", '?': '?'}


def c_decode(lit):
	out, i = [], 0
	while i < len(lit):
		c = lit[i]
		if c == '\\' and i + 1 < len(lit):
			d = lit[i + 1]
			if d == 'x':
				m = re.match(r'[0-9a-fA-F]+', lit[i + 2:])
				out.append(chr(int(m.group(0), 16) & 0xff) if m else 'x')
				i += 2 + (len(m.group(0)) if m else 0)
				continue
			if d in '01234567':
				m = re.match(r'[0-7]{1,3}', lit[i + 1:])
				out.append(chr(int(m.group(0), 8)))
				i += 1 + len(m.group(0))
				continue
			out.append(ESC.get(d, d))
			i += 2
			continue
		out.append(c)
		i += 1
	return ''.join(out)


def literals(path):
	raw = open(path, encoding='latin-1').read()
	code = lr2ann.strip_code(raw)
	i = 0
	while True:
		i = code.find('"', i)
		if i < 0:
			return
		j = code.find('"', i + 1)
		if j < 0:
			return
		if i > 0 and code[i - 1] == "'":     # the character literal '"'
			i += 1
			continue
		yield raw.count('\n', 0, i) + 1, raw[i + 1:j]
		i = j + 1


def check_c(src_files):
	sp = os.path.join(SHARED, 'notes', 'exe_strings.txt')
	exe = None
	if os.path.exists(sp):
		exe = '\0'.join(l.rstrip('\n').split(' ', 1)[1] for l in open(sp, encoding='latin-1') if ' ' in l)
	bad = []
	for p in src_files:
		for line, lit in literals(p):
			escs = re.findall(r'\\(.)', lit.replace('\\\\', ''))
			if not [e for e in escs if e not in '"\'?x01234567']:
				continue
			pathlike = re.search(r'(?i)\\\\|/|:\\|\.[a-z0-9]{3}\b|game ?data', lit) is not None
			verdict = None
			if exe is not None:
				pieces = [x for x in re.split(r'[\x00-\x1f]', c_decode(lit)) if len(x) >= 4]
				literal_bs = lit.replace('\\\\', '\\')       # what the source means if every \ were literal
				if len(literal_bs) >= 4 and literal_bs in exe:
					verdict = 'the original has "%s" (backslashes lost)' % literal_bs
				elif not pieces or all(x in exe for x in pieces):
					continue
			if verdict is None and pathlike and re.search(r'\\[A-Za-z0-9 ]', lit.replace('\\\\', '')):
				verdict = 'path-like literal with a single-backslash escape'
			if verdict:
				bad.append('%s:%d "%s": %s' % (rel(p), line, lit, verdict))
	report('c', 'FAIL' if bad else 'PASS', 'collapsed backslashes in string literals: %d' % len(bad), bad)


# --------------------------------------------------------------------------- d: empty placeholders

DECL_KW = re.compile(r'^(typedef|enum|friend|static|using|template|operator|virtual\b.*\()')


def class_is_empty(body):
	"""No data members, no virtuals (body is comment/string-stripped text between the braces)."""
	if re.search(r'\bvirtual\b', body):
		return False
	out, i, n = [], 0, len(body)
	while i < n:
		c = body[i]
		if c == '{':
			d, j = 1, i + 1
			while j < n and d:
				d += {'{': 1, '}': -1}.get(body[j], 0)
				j += 1
			before = ''.join(out).rstrip()
			if before.endswith(')') or before.endswith('const') or re.search(r'\)\s*:[^;]*$', before):
				out.append(';')          # inline function body
			else:
				out.append(' {} ')       # nested aggregate
			i = j
			continue
		out.append(c)
		i += 1
	text = re.sub(r'\b(public|private|protected)\s*:', ';', ''.join(out))
	for st in text.split(';'):
		st = ' '.join(st.split())
		if not st:
			continue
		if re.match(r'^(class|struct|union)\b', st):
			if '{}' in st and (re.match(r'^(class|struct|union)\s*\{\}', st) or re.search(r'\{\}\s*\**\s*\w', st)):
				return False         # anonymous aggregate or member of a nested type
			continue
		if DECL_KW.match(st):
			continue
		if '(' in st and not re.search(r'\(\s*\*', st):
			continue                 # member function / constructor declaration
		return False                 # a data member
	return True


def check_d(src_files):
	defs, typedefs, texts = {}, {}, {}
	for p in src_files:
		raw = open(p, encoding='latin-1').read()
		code = lr2ann.strip_code(raw)
		texts[p] = (raw, code)
		for m in lr2ann.CLASS_DEF.finditer(code):
			k, d = m.end(), 1
			while k < len(code) and d:
				d += {'{': 1, '}': -1}.get(code[k], 0)
				k += 1
			bases = [b.split()[-1] for b in m.group(3)[1:].split(',')] if m.group(3) else []
			line = raw.count('\n', 0, m.start()) + 1
			above = '\n'.join(raw.split('\n')[max(0, line - 4):line])
			if 'EMPTY-OK' in above or '(empty)' in above:
				bases = bases + ['<intentionally empty>']    # documented empty instance: never flagged
			defs.setdefault(m.group(2), []).append((p, line, bases, code[m.end():k - 1]))
		for m in re.finditer(r'\btypedef\s+(?:class\s+|struct\s+)?(\w+)\s+(\w+)\s*;', code):
			typedefs[m.group(2)] = m.group(1)
	memo = {}

	def empty(name, depth=0):
		if name in memo:
			return memo[name]
		if depth > 20 or name not in defs:
			return False
		memo[name] = False
		r = all(class_is_empty(body) and all(empty(b, depth + 1) for b in bases) for _, _, bases, body in defs[name])
		memo[name] = r
		return r

	names = {n for n in defs if empty(n)}
	names |= {a for a, t in typedefs.items() if t in names}
	if not names:
		report('d', 'PASS', 'empty placeholder classes allocated or embedded: 0')
		return
	pat = re.compile(r'(?<![\w:~])(new\s+)?(%s)\b(?!\s*::)' % '|'.join(sorted(map(re.escape, names), key=len, reverse=True)))
	bad = []
	for p, (raw, code) in texts.items():
		for m in pat.finditer(code):
			cls = m.group(2)
			after = code[m.end():m.end() + 80]
			before = code[max(0, m.start() - 20):m.start()]
			if m.group(1):
				if re.match(r'\s*\*', after):
					continue
				what = 'new ' + cls
			else:
				if re.search(r'\b(class|struct|union|typedef|friend|sizeof|return|enum|extern)\s*$', before) or before.rstrip().endswith(('<', ',', '(')):
					continue
				mm = re.match(r'\s+([A-Za-z_]\w*)\s*(\[[^\]]*\]\s*)*(;|=)', after)
				if not mm or mm.group(1) in ('const', 'operator'):
					continue
				what = '%s %s (by value)' % (cls, mm.group(1))
			real = typedefs.get(cls, cls)
			dp, dl = defs[real][0][0], defs[real][0][1]
			bad.append('%s:%d %s - %s is empty (sizeof 1), defined at %s:%d' % (
				rel(p), raw.count('\n', 0, m.start()) + 1, what, real, rel(dp), dl))
	report('d', 'FAIL' if bad else 'PASS', 'empty placeholder classes allocated or embedded: %d' % len(bad), bad)


# ------------------------------------------------------------------------- g: view class shadowing

def check_g(anns, src_root):
	stub_file = os.path.normcase(os.path.abspath(os.path.join(src_root, 'stubs_auto.cpp')))
	impl = {}
	for path, line, kind, addr, rest in anns:
		if kind == 'FUNCTION' and os.path.normcase(os.path.abspath(path)) != stub_file:
			impl.setdefault(addr, (path, line))
	bad = []
	if os.path.exists(stub_file):
		with open(stub_file, encoding='latin-1') as f:
			for n, line in enumerate(f, 1):
				m = re.match(r'// autostub: \?FUN_([0-9a-f]{8})@(.*)', line)
				if m and int(m.group(1), 16) in impl and int(m.group(1), 16) not in lr2ann.FOLDED_SHARED:
					a = int(m.group(1), 16)
					cls = [c for c in m.group(2).split('@') if c][:1]
					bad.append('%s:%d stub %s::FUN_%08x shadows the FUNCTION at %s:%d' % (
						rel(stub_file), n, cls[0] if cls else '?', a, rel(impl[a][0]), impl[a][1]))
	report('g', 'FAIL' if bad else 'PASS', 'generated stubs shadowing an implemented function: %d' % len(bad), bad)


# ------------------------------------------------------------------ n: annotated global named like a header static

def check_n(anns, src_root):
	"""b231: a // GLOBAL: in a .cpp whose variable has the name of a `static` declared in a header (every includer
	gets a copy, e.g. gamestatics.h g_unkHalf) makes reccmp resolve the name ambiguously and drops other units."""
	hstat = {}
	for h in lr2paths.src_names(srcdir=src_root):
		if not h.endswith('.h'):
			continue
		with open(lr2paths.srcfile(h, src_root), encoding='latin-1') as f:
			for n, line in enumerate(f, 1):
				m = re.match(r'static\s+(?:const\s+)?[\w:<>]+[\s*&]+(\w+)\s*(?:=|;|\[|\()', line)
				if m:
					hstat.setdefault(m.group(1), '%s:%d' % (h, n))
	bad = []
	cache = {}
	for path, line, kind, addr, rest in anns:
		if kind != 'GLOBAL' or not path.endswith('.cpp'):
			continue
		if path not in cache:
			with open(path, encoding='latin-1') as f:
				cache[path] = f.read().split('\n')
		nxt = cache[path][line] if line < len(cache[path]) else ''
		m = re.match(r'\s*(?:static\s+|extern\s+)?(?:const\s+)?[\w:<>]+[\s*&]+(\w+)\s*(?:=|;|\[|\()', nxt)
		if m and m.group(1) in hstat:
			bad.append('%s:%d GLOBAL 0x%x names %s, a header static (%s)' % (rel(path), line + 1, addr, m.group(1), hstat[m.group(1)]))
	report('n', 'FAIL' if bad else 'PASS', 'annotated globals named like a header static: %d' % len(bad), bad)


# ------------------------------------------------------------------ l: GLOBAL annotation on a function-local static

def local_global_lines(path):
	"""Line numbers (1-based) of `// GLOBAL:` comments that sit inside a function body (rule D8: a function-local
	static has no symbol in our PDB, the annotation names only the original's side). Brace tracker: a `{` whose
	preceding code ends in `)` (or const) opens a function-body-like block; class/struct/namespace/extern/initialiser
	braces do not count as function scope."""
	with open(path, encoding='latin-1') as f:
		text = f.read()
	out = []
	stack = []          # True = function-body-like block
	prev = ''           # code text since the last ; { }
	i, n, line = 0, len(text), 1
	while i < n:
		c = text[i]
		if c == '\n':
			line += 1
		elif text.startswith('//', i):
			j = text.find('\n', i)
			j = n if j < 0 else j
			if any(stack) and re.match(r'//\s*GLOBAL:', text[i:j]):
				# D8 exemption: statics with a dtor that have a PDB public carry the mangled name on the next comment line
				nxt = re.match(r'\s*//\s*\?', text[j + 1:j + 200])
				if not nxt:
					out.append(line)
			i = j
			continue
		elif text.startswith('/*', i):
			j = text.find('*/', i + 2)
			j = n - 2 if j < 0 else j
			line += text.count('\n', i, j + 2)
			i = j + 2
			continue
		elif c in '"\'':
			j = i + 1
			while j < n and text[j] != c and text[j] != '\n':
				j += 2 if text[j] == '\\' else 1
			prev += c + c
			i = j + 1
			continue
		elif c == '{':
			p = prev.rstrip()
			fn = bool(re.search(r'\)\s*(const)?$', p)) and not re.search(r'\b(struct|class|union|enum|namespace)\b[^;)]*$', p)
			if any(stack):
				fn = True    # nested block inside a function
			stack.append(fn)
			prev = ''
		elif c == '}':
			if stack:
				stack.pop()
			prev = ''
		elif c == ';':
			prev = ''
		else:
			prev += c
			if len(prev) > 400:
				prev = prev[-200:]
		i += 1
	return out


def check_l(src_files):
	bad = []
	for path in src_files:
		if path.endswith('.cpp') or path.endswith('.h'):
			for ln in local_global_lines(path):
				bad.append('%s:%d // GLOBAL: on a function-local static (D8: remove it)' % (rel(path), ln))
	report('l', 'FAIL' if bad else 'PASS', 'GLOBAL annotations on function-local statics: %d' % len(bad), bad)


# ------------------------------------------------------------------ h: real function became an empty stub

def check_pads(base_sha):
	"""son212: the UNIT-COUNT-PAD tag and extern lines belong to the queue runner (tools/land.py re-solves them at land
	time): a branch must not change them. Adding or removing a whole pad is not an edit of them."""
	import g10system
	bad = []
	for f in git('grep', '-l', 'UNIT-COUNT-PAD:', base_sha, '--', 'src/*.cpp', check=False).splitlines():
		f = f.split(':', 1)[-1]
		path = os.path.join(ROOT, f)
		if not os.path.exists(path):
			continue
		old = g10system.pad_lines(git('show', base_sha + ':' + f, check=False))
		new = g10system.pad_lines(open(path, encoding='utf-8', errors='surrogateescape').read())
		if old and new and old != new:
			bad.append('%s: %s  (restore: git checkout %s -- %s, or edit the two lines back)' % (f, new[0][:40], base_sha[:10], f))
	if os.environ.get('LR2_PADS_OWNER'):     # inside land.py: the runner's own re-solve
		report('pads', 'INFO', 'unit-count pad lines re-solved by the land: %d' % len(bad))
	else:
		report('pads', 'FAIL' if bad else 'PASS', 'unit-count pad lines edited (the queue runner owns them): %d' % len(bad), bad)


def check_h(anns, base_sha, src_root, label='h'):
	"""Every address that had a FUNCTION annotation (a real body) at the base and is now a STUB annotation - the
	generated stubs of src/stubs_auto.cpp or a hand-written // STUB: - is lost behaviour: typically someone made
	the function `inline` (or deleted the body) and tools/autostub.py wrote an EMPTY out-of-line stub for the callers
	in other units. FAIL, naming the function and the commit that removed the body."""
	out = git('grep', '-h', '-I', '-E', r'^\s*// FUNCTION: LEGORACERS2 0x[0-9a-fA-F]+', base_sha, '--', 'src', 'third_party', check=False)
	base_fn = {int(m, 16) for m in re.findall(r'LEGORACERS2 (0x[0-9a-fA-F]+)', out)}
	stub_file = os.path.normcase(os.path.abspath(os.path.join(src_root, 'stubs_auto.cpp')))
	cur_fn = {a for p, n, k, a, r in anns if k == 'FUNCTION'}
	bad = []
	stubs = [(p, n, k, a, r) for p, n, k, a, r in anns if k == 'STUB']
	# generated stubs of functions that are annotated elsewhere carry no // STUB: line, only the autostub marker:
	#   // autostub: ?FUN_004e0d40@cDisplay@@QAEXHHH@Z - 0x4e0d40 is annotated at src/displayrender.cpp:2004
	if os.path.exists(stub_file):
		with open(stub_file, encoding='latin-1') as f:
			for n, text in enumerate(f, 1):
				m = re.match(r'// autostub: .*?FUN_([0-9a-f]{8})@', text) or re.match(r'// autostub: .* - (0x[0-9a-f]+) is annotated', text)
				if m:
					stubs.append((stub_file, n, 'STUB', int(m.group(1), 16), ''))
	# already (empty) stubs at the base are not new losses (e.g. the folded shared bodies)
	bst = git('show', base_sha + ':src/stubs_auto.cpp', check=False)
	base_stub = {int(m, 16) for m in re.findall(r'(?m)^// autostub: .*?FUN_([0-9a-f]{8})@', bst)}
	base_stub |= {int(m, 16) for m in re.findall(r'STUB: LEGORACERS2 (0x[0-9a-f]+)', bst)}
	base_stub |= {int(m, 16) for m in re.findall(r'autostub: .* - (0x[0-9a-f]+) is annotated', bst)}
	seen = set()
	for path, line, kind, addr, rest in stubs:
		if addr not in base_fn or addr in base_stub or addr in lr2ann.FOLDED_SHARED or (addr, path) in seen:
			continue
		seen.add((addr, path))
		auto = os.path.normcase(os.path.abspath(path)) == stub_file
		sig = ''
		try:
			ls = open(path, encoding='latin-1').read().split(chr(10))
			k = line
			while k < len(ls) and (not ls[k].strip() or ls[k].strip().startswith('//')):
				k += 1
			sig = ls[k].strip() if k < len(ls) else ''
		except OSError:
			pass
		who = git('log', '-i', '--format=%h %s', '-G', r'(LEGORACERS2 0x|FUN_0*)0*%x\b' % addr, base_sha + '..HEAD', '--', 'src', 'third_party',
		          ':!src/stubs_auto.cpp', check=False).splitlines()
		cul = who[-1] if who else 'not found in %s..HEAD (working tree change or merge)' % base_sha[:7]
		bad.append('0x%x %s: had a real body at base, now %s %s:%d%s; body removed in: %s' % (
			addr, sig[:90] or '?', 'a GENERATED EMPTY STUB' if auto else 'a STUB', rel(path), line,
			' (still annotated FUNCTION elsewhere)' if addr in cur_fn else '', cul))
	if bad:
		bad.append('fix: keep an out-of-line copy (not `inline`) or give the callers a real definition; do not let autostub fill it in')
	report(label, 'FAIL' if bad else 'PASS', 'functions with a real body at base %s that are now (empty) stubs: %d' % (base_sha[:10], len(bad) - bool(bad)), bad)


# ------------------------------------------------------------------ tf: tie-flip candidates (informational)

INC = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)


def includes_of(path, cache):
	"""transitive set of src/ headers (repo-relative paths) included by path"""
	out, todo = set(), [path]
	while todo:
		p = todo.pop()
		if p not in cache:
			try:
				cache[p] = INC.findall(open(os.path.join(ROOT, p), encoding='latin-1').read())
			except OSError:
				cache[p] = []
		for h in cache[p]:
			hp = lr2paths.srcrel(h)
			if hp not in out and os.path.exists(os.path.join(ROOT, hp)):
				out.add(hp)
				todo.append(hp)
	return out


def fn_body(text, addr):
	lines = text.split(chr(10))
	pat = re.compile(r'// FUNCTION: LEGORACERS2 0x0*%x\b' % addr, re.I)
	for i, l in enumerate(lines):
		if pat.search(l):
			j = i + 1
			while j < len(lines) and not lr2ann.ANN.match(lines[j]):
				j += 1
			return i + 1, re.sub(r'\s+', ' ', ' '.join(lines[i:j]))
	return None, None


def check_tf(base_sha, cur_json, anns):
	"""Functions that dropped slightly (base < 100%) although their own source text is unchanged, while something
	was added/removed before them in their unit or in an included header, are labelled `tie-flip candidate`
	(VC6 breaks ties between equally weighted register candidates with a file-wide symbol counter mod 64, so a
	declaration earlier in the translation unit can flip registers in untouched functions; see tools/tieflip.py).
	INFO only; candidates are appended to <shared>/notes/tieflips.tsv."""
	cache = os.path.join(SHARED, 'notes', 'reccmp_cache', base_sha + '.json')
	if not os.path.exists(cache):
		return
	base, cur = load_funcs(cache), load_funcs(cur_json)
	drops = [(a, base[a][1], cur[a][1]) for a in sorted(base) if a in cur and base[a][1] < 1.0 and cur[a][1] < base[a][1] - 1e-6]
	if not drops:
		report('t', 'PASS', 'slight drops (base < 100%): 0')
		return
	where = {}
	for p, n, kind, addr, rest in anns:
		if kind == 'FUNCTION' and p.endswith('.cpp'):
			where.setdefault(addr, (rel(p), n))
	changed = set(git('diff', '--name-only', base_sha, check=False).splitlines())
	icache, dcache, cand, plain, rows = {}, {}, [], [], []
	head = git('rev-parse', '--short', 'HEAD')
	for a, b, c in drops:
		desc = '0x%x %s %.2f%% -> %.2f%%' % (a, cur[a][0], b * 100, c * 100)
		w = where.get(a)
		if not w:
			plain.append(desc)
			continue
		unit, line = w
		old = git('show', base_sha + ':' + unit, check=False)
		new = open(os.path.join(ROOT, unit), encoding='latin-1', newline='').read().replace(chr(13) + chr(10), chr(10))
		_, ob = fn_body(old.replace(chr(13) + chr(10), chr(10)), a)
		_, nb = fn_body(new, a)
		if ob is None or ob != nb:
			plain.append(desc + ' (function source changed)')
			continue
		why = []
		if unit in changed:
			hunks = dcache.setdefault(unit, git('diff', '-U0', base_sha, '--', unit, check=False))
			for m in re.finditer(r'^@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@', hunks, re.M):
				if int(m.group(1)) < line:
					why.append('%s changed before the function (new line %s)' % (unit, m.group(1)))
					break
		hdrs = [h for h in sorted(includes_of(unit, icache)) if h in changed]
		if hdrs:
			why.append('included header changed: ' + ', '.join(hdrs[:4]))
		if why:
			cand.append('tie-flip candidate  ' + desc + '  [' + '; '.join(why) + ']')
			rows.append('%s	%s	%.4f	%.4f	%s' % ('0x%x' % a, unit, b, c, head))
		else:
			plain.append(desc + ' (unchanged source, no earlier change found)')
	report('t', 'INFO', 'slight drops (base < 100%%): %d, tie-flip candidates: %d (list: notes/tieflips.tsv; tools/tieflip.py 0xADDR)' % (
		len(drops), len(cand)), cand + ['plain drop  ' + d for d in plain])
	if rows:
		tsv = os.path.join(SHARED, 'notes', 'tieflips.tsv')
		try:
			have = open(tsv).read() if os.path.exists(tsv) else '#address' + chr(9) + 'unit' + chr(9) + 'before' + chr(9) + 'after' + chr(9) + 'commit' + chr(10)
			add = [r for r in rows if r not in have.split(chr(10))]
			if add:
				open(tsv, 'w', newline=chr(10)).write(have + chr(10).join(add) + chr(10))
		except OSError:
			pass


# ------------------------------------------------------------------------------- e/f: build checks

def reccmp_json(bdir, out):
	# perfB: the cmp.sh that just ran already wrote <bdir>/reccmp.json; reuse it when nothing reccmp reads changed since
	# (tools/reccmp_fresh.py), instead of a second identical 30-60 s reccmp run
	fr = os.path.join(ROOT, 'tools', 'reccmp_fresh.py')
	if os.path.exists(fr) and subprocess.run([sys.executable, fr, bdir, '--copy-to', out]).returncode == 0 and os.path.exists(out):
		print('[INFO] reccmp  reused %s (up to date)' % os.path.join(bdir, 'reccmp.json'))
		return
	p = subprocess.run(['reccmp-reccmp', '--target', 'LEGORACERS2', '--json', out, '--silent'], cwd=bdir,
	                   capture_output=True, text=True, errors='replace')
	if not os.path.exists(out):
		raise RuntimeError('reccmp failed in %s: %s' % (bdir, (p.stdout + p.stderr)[-500:]))


def build_base(sha, cache):
	"""Build `sha` in a temporary worktree (its own tools/cmp.sh) and cache its reccmp JSON.
	If another precheck is already building the same commit we wait for its result instead of failing."""
	os.makedirs(os.path.dirname(cache), exist_ok=True)
	lock = cache + '.lock'
	waited = 0
	while True:
		try:
			os.mkdir(lock)
			break
		except FileExistsError:
			if os.path.exists(cache):
				return
			# a killed run leaves its lock behind and would block everyone: take over locks older than 20 min
			age = time.time() - os.path.getmtime(lock)
			if age >= LOCK_STALE_S:
				print('       taking over stale lock %s (%d min old)' % (lock, age // 60), flush=True)
				os.utime(lock, None)
				break
			if not waited:
				print('       another precheck is building base %s (lock %d s old); waiting for its result ...' % (sha[:10], age), flush=True)
			waited += 1
			time.sleep(5)
	if os.path.exists(cache):          # finished while we were taking the lock
		os.rmdir(lock)
		return
	wt = os.path.join(ROOT, 'build', 'precheck-base-' + sha[:10])
	try:
		if os.path.exists(wt):
			git('worktree', 'remove', '--force', wt, check=False)
			shutil.rmtree(wt, ignore_errors=True)
		git('worktree', 'add', '--detach', wt, sha)
		print('       building base %s%s in %s (once per commit, cached for all worktrees) ...' % (
			sha[:10], '', rel(wt)), flush=True)
		log = os.path.join(ROOT, 'build', 'precheck_base_%s.log' % sha[:10])
		env = dict(os.environ)
		with open(log, 'w') as f:
			r = subprocess.run(['bash', 'tools/cmp.sh'], cwd=wt, stdout=f, stderr=subprocess.STDOUT, env=env)
		if r.returncode:
			raise RuntimeError('base %s does not build (see %s)' % (sha[:10], rel(log)))
		tmp = cache + '.tmp'
		reccmp_json(os.path.join(wt, 'build'), tmp)
		os.replace(tmp, cache)
	finally:
		git('worktree', 'remove', '--force', wt, check=False)
		shutil.rmtree(wt, ignore_errors=True)
		git('worktree', 'prune', check=False)
		try:
			os.rmdir(lock)
		except OSError:
			pass


def save_head_cache(cur_json):
	"""The tree we just built is HEAD when only generated stubs differ: keep its JSON as the base cache of
	HEAD, so whoever merges/lands on top of this commit never has to rebuild it."""
	try:
		dirty = [l for l in git('status', '--porcelain', '--untracked-files=no').splitlines() if not l.endswith('src/stubs_auto.cpp')]
		if dirty:
			return
		cache = os.path.join(SHARED, 'notes', 'reccmp_cache', git('rev-parse', 'HEAD') + '.json')
		if not os.path.exists(cache):
			os.makedirs(os.path.dirname(cache), exist_ok=True)
			shutil.copyfile(cur_json, cache + '.tmp')
			os.replace(cache + '.tmp', cache)
	except Exception:
		pass


EFFECTIVE_CAP = 0.9999   # an effective match (same instructions, other order) is never counted as exact 100%


def load_funcs(path):
	"""{address: (name, matching)}. Exact 100% only: an entry reccmp flags `effective` (the `100%*` of the dashboard) is
	capped below 1.0, so every regression check treats exact -> effective as a drop (lg1, 2026-11-21)."""
	out = {}
	waived = expected_drops.waived(ROOT)   # tools/gate_waivers.tsv
	for e in reccmp_noise.normalize(json.load(open(path))['data']):
		if e.get('type') == 1 and not e.get('stub') and not e.get('library') and int(e['address'], 16) not in waived:
			m = e.get('matching', 0.0)
			if e.get('effective'):   # any 100%* counts at the effective level (raw ratio may be < 1, e.g. 0x422710 98.86%)
				m = EFFECTIVE_CAP
			out[int(e['address'], 16)] = (e.get('name'), m)
	return out


def load_vtables(path):
	out = {}
	for e in json.load(open(path))['data']:
		if e.get('type') == 5 and not e.get('stub') and not e.get('library'):
			out[int(e['address'], 16)] = (e.get('name'), e.get('matching', 0.0))
	return out


def vtable_highwater():
	"""{vtable address: (commit, name)} for every vtable that was at 100% in the cached reccmp JSON of ANY ancestor of HEAD.
	The base commit alone is not enough: a branch that merged a state with a vtable at 100% and then lost it before it
	was landed (chk1: cMovieRenderer 0x534814/0x534828 after the cLegoCar destructor change) is compared against an
	integration head that never had it. Incremental: <shared>/notes/reccmp_cache/vtable_highwater2.json remembers the
	scanned commits. Waive a vtable that legitimately stopped being 100% by listing its address in
	<shared>/notes/reccmp_cache/vtable_waivers.txt (one per line, # comments)."""
	cdir = os.path.join(SHARED, 'notes', 'reccmp_cache')
	# v2 (ih1, 2026-11-16): the index records the 100% vtables PER COMMIT and filters by ancestry of HEAD at query time.
	# v1 (vtable_highwater.json) kept one global map: once any precheck scanned a commit, its vtables counted for every
	# later HEAD even when that commit was not an ancestor (w/b29's unlanded 535a74ce8e failed b28/b30 and integration).
	idx_path = os.path.join(cdir, 'vtable_highwater2.json')
	try:
		idx = json.load(open(idx_path))
		idx['hits'], idx['names']
	except (OSError, ValueError, KeyError, TypeError):
		idx = {'hits': {}, 'names': {}}
	anc = set(git('rev-list', 'HEAD', check=False).split())
	todo = [f for f in os.listdir(cdir) if f.endswith('.json') and f[:-5] in anc and f[:-5] not in idx['hits'] and len(f) == 45]
	for f in todo:
		try:
			hit = []
			for a, (nm, m) in load_vtables(os.path.join(cdir, f)).items():
				if m >= 1.0:
					hit.append(a)
					idx['names'].setdefault(str(a), nm)
			idx['hits'][f[:-5]] = hit
		except (OSError, ValueError):
			continue
	if todo:
		try:
			tmp = idx_path + '.%d.tmp' % os.getpid()
			json.dump(idx, open(tmp, 'w'))
			os.replace(tmp, idx_path)
		except OSError:
			pass
	waived = set()
	try:
		for line in open(os.path.join(cdir, 'vtable_waivers.txt')):
			t = line.split('#')[0].split()
			if t:
				waived.add(int(t[0], 16))
	except OSError:
		pass
	out = {}
	for sha, hit in idx['hits'].items():
		if sha not in anc:
			continue
		for a in hit:
			if a not in waived and a not in out:
				out[a] = (sha[:10], idx['names'].get(str(a)))
	return out


FOLD_HINT = 'fold group survivor changed: run tools/icffold.py --members --apply (then rebuild, tools/cmp.sh)'
EXPECTED = {}   # --expect-drops FILE: {address: row} (tools/expected_drops.py)


def integration_scores():
	"""-> (functions, vtables) of the current `integration` head from its cached reccmp JSON, or (None, None)"""
	try:
		p = os.path.join(SHARED, 'notes', 'reccmp_cache', git('rev-parse', 'integration^{commit}') + '.json')
		if os.path.exists(p):
			return load_funcs(p), load_vtables(p)
	except Exception:
		pass
	return None, None


def check_e(base_sha, cur_json, scope=None, hdr_full=False):
	"""scope: set of addresses (--quick: functions annotated in the changed units); None = everything.
	In quick mode an uncached base is NOT built (that is the slow part): e is skipped with an INFO line.
	Presence is ALWAYS checked for the whole set (a JSON diff, no build): every function / vtable at 100% in the base must
	still be compared in the current tree and, for functions outside the quick scope, still be at 100%% ... a function
	that is missing or paired elsewhere is how a changed ICF survivor shows up, and an unchanged unit cannot cause it."""
	cache = os.path.join(SHARED, 'notes', 'reccmp_cache', base_sha + '.json')
	if not os.path.exists(cache):
		if hdr_full:
			# --quick with a changed header: the full comparison is needed but building the base is the slow part
			print('[WARN] e  quick: a header changed (file-context ties, rule G10, can flip functions in UNTOUCHED units) '
			      'but base %s has no cached reccmp JSON, so the full regression check could not run. Get it: run the full '
			      '`tools/precheck.sh` once (builds the base and caches notes/reccmp_cache/%s.json), or merge a newer '
			      '`integration` whose head is cached. Do not rely on --quick for this branch. Without a build: `python tools/g10hdr.py` '
			      '(~4 min) lists every function whose code the header change alters, with its symbol shift D. BEFORE the edit: '
			      '`python tools/g10budget.py --free H.h` (which D are free) and `--plan "H.h=+D" --compile` (seconds: which of '
			      'the tie-sensitive functions in tools/g10_scan.tsv move, and the unit-local count that restores each).' % (base_sha[:10], base_sha[:10]))
			return
		if scope is not None:
			report('e', 'INFO', 'quick: base %s has no cached reccmp JSON (nobody built/landed it yet); regression check skipped - '
			       'run the full precheck once to create it' % base_sha[:10])
			return
		build_base(base_sha, cache)
	base, cur = load_funcs(cache), load_funcs(cur_json)
	full_b = {a for a, (_, m) in base.items() if m >= 1.0 and (scope is None or a in scope)}
	full_c = {a for a, (_, m) in cur.items() if m >= 1.0 and (scope is None or a in scope)}
	drops = []
	missing = 0
	# tools21 (2026-11-22): a row already below 100% (or gone) on the CURRENT integration is a carried repair item, not a new
	# drop of this branch (the 8 lay5 vtable rows every branch used to list). fi/vi: integration head's cached scores.
	fi, vi = integration_scores()
	# fix1 (2026-11-29): an EFFECTIVE 100% (100%*, capped at EFFECTIVE_CAP by load_funcs) in the base is also a score to keep:
	# before, only exact 100s were compared, so 0x4edc50 fell from effective 100 to 94.44% unnoticed. Exact -> effective is
	# still a drop (full_b - full_c); effective -> anything below effective is now one too.
	eff_b = {a for a, (_, m) in base.items() if m >= EFFECTIVE_CAP and m < 1.0 and (scope is None or a in scope)}
	eff_drop = {a for a in eff_b if a not in cur or cur[a][1] < EFFECTIVE_CAP}
	for a in sorted((full_b - full_c) | eff_drop):
		floor = EFFECTIVE_CAP if a in eff_b else 1.0
		if fi is not None and (a not in fi or fi[a][1] < floor):
			continue
		now = cur.get(a)
		missing += now is None
		drops.append('0x%x %s: 100%% -> %s' % (a, base[a][0], 'not compared (removed / stub)' if now is None else ('effective match only (100%*, no longer exact)' if now[1] == EFFECTIVE_CAP else '%.2f%%' % (now[1] * 100))))
	if scope is not None:
		# outside the quick scope only PRESENCE is checked (a drop in percent there needs a rebuilt unit to be real)
		for a, (nm, m) in sorted(base.items()):
			if m >= 1.0 and a not in scope and a not in cur:
				missing += 1
				drops.append('0x%x %s: 100%% -> not compared (removed / stub)' % (a, nm))
	vb, vc = load_vtables(cache), load_vtables(cur_json)
	for a, (nm, m) in sorted(vb.items()):
		if vi is not None and (a not in vi or vi[a][1] < 1.0):
			continue
		if m >= 1.0 and not (a in vc and vc[a][1] >= 1.0):
			missing += 1
			drops.append('vtable 0x%x %s: 100%% -> %s' % (a, nm, 'not compared' if a not in vc else '%.2f%%' % (vc[a][1] * 100)))
	try:
		hw = vtable_highwater()
	except Exception:   # the high-water check must never break the gate itself
		hw = {}
	for a, (sha, nm) in sorted(hw.items()):
		if a in vb and vb[a][1] >= 1.0:
			continue   # already reported above when it dropped from the base
		if a in vb or (vi is not None and (a not in vi or vi[a][1] < 1.0)):
			continue   # already below 100% on the base / on current integration: a carried repair item, not this branch's drop
		if not (a in vc and vc[a][1] >= 1.0):
			missing += 1
			drops.append('vtable 0x%x %s: was 100%% at %s (an ancestor), now %s (waive: notes/reccmp_cache/vtable_waivers.txt)' % (
				a, nm, sha, 'not compared' if a not in vc else '%.2f%%' % (vc[a][1] * 100)))
	if missing:
		drops.append(FOLD_HINT + ' (when the entries above are shared bodies of classes without their own destructors / inline functions)')
	# tools/g10watch.txt (son212): the header-count rows need no listing at all
	import expected_drops
	watch, drops = expected_drops.watch_split(ROOT, drops)
	if watch:
		print('[INFO] watch-row moves (tools/g10watch.txt, no listing needed): %d' % len(watch))
		for d in watch:
			print('       ' + d)
	if all(d.startswith(FOLD_HINT) for d in drops):
		drops = []
	if EXPECTED:
		# --expect-drops FILE (hdr1): the same split land.py makes; listed drops are printed, not counted
		import expected_drops
		exp, unexp = expected_drops.split(drops, EXPECTED)
		if exp:
			print('[INFO] expected drops (--expect-drops, correct-over-percent): %d' % len(exp))
			for d in exp:
				print('       ' + d)
		unlisted = sorted(set(EXPECTED) - {expected_drops.drop_addr(d) for d in exp})
		if unlisted:
			print('[INFO] listed in --expect-drops but did not drop: %s' % ', '.join('0x%x' % a for a in unlisted))
		drops = unexp
	# tools/tie_rows.tsv (sco20): header-edit tie rows need no per-branch listing while their own .cpp is untouched
	import expected_drops
	tie, drops = expected_drops.tie_split(ROOT, drops, set(git('diff', '--name-only', base_sha, check=False).splitlines()))
	if tie:
		print('[INFO] tie-set drops (tools/tie_rows.tsv, repaired once in the header solve): %d' % len(tie))
		for d in tie:
			print('       ' + d)
	report('e', 'FAIL' if drops else 'PASS','regressions vs base %s%s: %d dropped from 100%% (%d -> %d at 100%%, +%d new)' % (
		base_sha[:10], '' if scope is None else ' [quick: %d functions of the changed units + presence of all]' % len(scope), sum(not d.startswith(FOLD_HINT) for d in drops), len(full_b), len(full_c), len(full_c - full_b)), drops)


def check_s(bdir, cur_json, scope=None):
	"""Independent full-extent test of every function at 100% (tools/sizecheck.py): reccmp reads the ORIGINAL over
	OUR function's length, so a prefix of the original (or code after an int3) can score 100%."""
	cmd = [sys.executable, os.path.join(ROOT, 'tools', 'sizecheck.py'), '--build', bdir, '--json', cur_json]
	if os.environ.get('LR2_SKIP_SIZECHECK'):
		# set by land.py (2026-11-16): never failed in 168 lands; ship.py still runs the full sizecheck
		report('s', 'PASS', 'sizecheck skipped here (runs at ship: tools/ship.py)')
		return
	if scope is not None and not scope:
		report('s', 'PASS', 'sizecheck: no function in scope')
		return
	if scope is not None:
		cmd += ['--only'] + ['0x%x' % a for a in scope]
	p = subprocess.run(cmd, capture_output=True, text=True, errors='replace')
	lines = [l for l in p.stdout.splitlines() if l.strip()]
	if p.returncode == 0:
		report('s', 'PASS', lines[0] if lines else 'sizecheck ran', [l for l in lines[1:] if 'KNOWN' in l][:6])
	else:
		report('s', 'FAIL', 'sizecheck: functions at 100%% that fail the independent full-extent test (tools/sizecheck.py)',
		       [l for l in lines if 'FAIL' in l][:40] or (lines + p.stderr.splitlines())[-10:])


def branch_functions(base_sha):
	"""Addresses whose // FUNCTION: line was added since the base."""
	diff = git('diff', '-U0', base_sha, '--', 'src', 'third_party', check=False)
	return {int(m, 16) for m in re.findall(r'^\+\s*// FUNCTION: LEGORACERS2 (0x[0-9a-fA-F]+)', diff, re.M)}


def check_data(bdir, addrs):
	"""data: tools/datacheck.py on every function at 100% (--quick without header changes: the changed units') - the data (statics, pooled constants, description
	structs) that original and ours reference through ALIGNED instructions must hold the same initial bytes at the same
	offsets; reccmp pairs it by alignment and scores a function 100% regardless (b50: 0x47f0b0, 0x405ab0).
	Waive runtime-only differences in tools/datacheck_waivers.txt."""
	import datacheck
	addrs = sorted(addrs)
	if not addrs:
		report('data', 'PASS', 'datacheck: no function in scope')
		return
	res, n = datacheck.run(bdir, addrs)
	report('data', 'FAIL' if res else 'PASS', 'datacheck on %d function(s): %d referenced-data mismatch(es) between original and ours '
	       '(tools/datacheck.py; waive in tools/datacheck_waivers.txt)' % (n, len(res)), [datacheck.describe(f) for f in res])


def check_f(base_sha, cur_json, notes, all_low):
	cur = load_funcs(cur_json)
	scope = set(cur) if all_low else branch_functions(base_sha)
	low = sorted(a for a in scope if a in cur and cur[a][1] < 0.70)
	marked = set()
	if notes:
		for line in open(notes, encoding='utf-8', errors='replace'):
			if re.search(r'CLOSE-REVIEWED|REVIEWED-OK', line):
				for m in re.findall(r'0x0*([0-9a-fA-F]{5,8})', line):
					marked.add(int(m, 16))
				for a in low:
					if cur[a][0] and re.search(r'\b%s\b' % re.escape(cur[a][0]), line):
						marked.add(a)
	rows = ['0x%x %s %.2f%%' % (a, cur[a][0], cur[a][1] * 100) for a in low if a not in marked]
	what = 'all functions' if all_low else 'functions annotated on this branch'
	if not notes:
		report('f', 'INFO', '%s below 70%%: %d (pass --notes to require CLOSE-REVIEWED / REVIEWED-OK marks)' % (what, len(rows)), rows)
	else:
		report('f', 'FAIL' if rows else 'PASS', '%s below 70%% without a review mark in %s: %d' % (what, rel(notes), len(rows)), rows)


def check_order(base_sha, cur_json):
    """tools/ordercheck.py on the functions whose source changed since the base: WARN, never FAIL."""
    import ordercheck
    changed = ordercheck.source_changed(base_sha)
    n, res = ordercheck.run(cur_json, scope=changed)
    res = [r for r in res if r[2] * 100 >= ordercheck.MIN_SCORE]
    rows = []
    for addr, name, sc, ws in sorted(res, key=lambda x: -x[2]):
        for w in ws[:3]:
            rows.append('%s %s (%.1f%%): %s' % (addr, name, sc * 100, w))
        if len(ws) > 3:
            rows.append('%s ... and %d more' % (addr, len(ws) - 3))
    nw = sum(len(r[3]) for r in res)
    st = 'WARN' if nw else 'PASS'
    report('order', st, 'moved loads/stores across calls vs the original: %d in %d of %d changed function(s) below 100%% '
           '(read the original disassembly: tools/ordercheck.py --addr 0xADDR --trace)' % (nw, len(res), n), rows)
    return nw, [r[0] for r in res]


def check_short(bdir):
    """WARN only: tools/dataaudit.py POSSIBLY-SHORT (our table ends where the original's object does not), minus
    tools/dataaudit_waivers.txt (original address + reason; the known artefacts). ~10 s; skipped when it takes > 60 s."""
    import subprocess
    out = os.path.join(bdir, 'data_audit_precheck.md')
    try:
        subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'dataaudit.py'), '--build', bdir, '--out', out],
                       cwd=ROOT, capture_output=True, timeout=60, check=True)
    except Exception as ex:
        report('short', 'INFO', 'dataaudit did not run (%s); POSSIBLY-SHORT check skipped' % str(ex)[:80])
        return
    rows = json.load(open(os.path.splitext(out)[0] + '.json')).get('possibly_short', [])
    waived = set()
    wp = os.path.join(ROOT, 'tools', 'dataaudit_waivers.txt')
    if os.path.exists(wp):
        for l in open(wp, encoding='utf-8', errors='replace'):
            if l.strip() and not l.startswith('#'):
                waived.add(l.split()[0].lower())
    new = [r for r in rows if r['orig'].lower() not in waived]
    report('short', 'WARN' if new else 'PASS',
           'tables that may be declared too short (our end is not an object boundary in the original): %d new, %d waived '
           '(compare the original bytes past our end with the code that indexes it; waive artefacts in tools/dataaudit_waivers.txt)'
           % (len(new), len(rows) - len(new)),
           ['%s %s ours %#x bytes, original continues %s' % (r['orig'], r['symbol'], r['size'], r['tail']) for r in new])


def load_equiv_known():
	"""address -> set of difference classes of the DIFFERENT verdicts that were read and judged ARTEFACT
	(tools/equiv_known.txt; eq2: keyed on the class, tools/equiv_class.py, not on the trial's exact text)"""
	import equiv_class
	return equiv_class.load_known(os.path.join(ROOT, 'tools', 'equiv_known.txt'))


def check_equiv(base_sha, cur_json, bdir, limit=None):
	cache = os.path.join(SHARED, 'notes', 'reccmp_cache', base_sha + '.json')
	cur = load_funcs(cur_json)
	base = load_funcs(cache) if os.path.exists(cache) else {}
	scope = branch_functions(base_sha)
	scope |= {a for a, (_, m) in cur.items() if m < 1.0 and a in base and abs(base[a][1] - m) > 1e-9}
	scope = sorted(a for a in scope if a in cur and cur[a][1] < 1.0)    # 100% needs no test
	import equiv_class
	exempt = equiv_class.no_result_exempt(os.path.join(ROOT, 'tools', 'equiv_known.txt'))
	skipped = [a for a in scope if '0x%x' % a in exempt]
	scope = [a for a in scope if a not in skipped]
	if skipped:
		report('INFO-equiv', 'INFO', 'equiv not run (class=no-result in tools/equiv_known.txt): %s' % ' '.join('0x%x' % a for a in skipped))
	if not scope:
		report('equiv', 'PASS', 'no changed function below 100%')
		return
	if limit is not None and len(scope) > limit:
		report('equiv', 'INFO', 'default full precheck runs equiv on at most %d changed functions (20-50 s each); this branch has %d: '
		       'run `tools/precheck.sh --equiv` to force it' % (limit, len(scope)))
		return
	out = os.path.join(bdir, 'precheck_equiv.json')
	if os.path.exists(out):
		os.remove(out)
	cmd = [sys.executable, os.path.join(ROOT, 'tools', 'equiv.py'), '--build', bdir, '--json', out] + ['0x%x' % a for a in scope]
	try:
		subprocess.run(cmd, cwd=ROOT, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=1800)
	except subprocess.TimeoutExpired:
		pass
	if not os.path.exists(out):
		report('equiv', 'FAIL', 'tools/equiv.py produced no result (run it by hand: python tools/equiv.py %s)' % ' '.join('0x%x' % a for a in scope[:3]))
		return
	res = json.load(open(out))
	res = res['results'] if isinstance(res, dict) and 'results' in res else res
	items = [(r.get('address'), r) for r in res]
	known = load_equiv_known()
	counts, bad, judged, overrun = {}, [], [], []
	for k, r in items:
		v = r.get('verdict', '?')
		counts[v] = counts.get(v, 0) + 1
		if v == 'OUT-PARAM OVERRUN':
			# eqw1: differs only when a mocked callee writes past an object it was given: not a FAIL, but read it
			overrun.append('%s %s: OUT-PARAM OVERRUN: %s' % (k, r.get('name', ''), r.get('description', '')))
		if v == 'DIFFERENT':
			desc = r.get('description', r.get('reason', ''))
			line = '%s %s: %s' % (k, r.get('name', ''), desc)
			import equiv_class
			cls = r.get('class') or equiv_class.diff_class(desc)
			if cls in known.get(str(k).lower(), ()):
				judged.append(line + '   [hand-judged ARTEFACT class "%s", tools/equiv_known.txt]' % cls)
			else:
				bad.append(line)
	ncached = sum(1 for _, r in items if r.get('cached'))   # perfB2: verdicts served by the equiv cache
	report('equiv', 'FAIL' if bad else 'WARN' if overrun else 'PASS', 'equiv on %d changed functions: %s%s%s' % (
		len(scope), ', '.join('%s %d' % kv for kv in sorted(counts.items())),
		(' (%d DIFFERENT already hand-judged)' % len(judged)) if judged else '',
		(' [%d cached]' % ncached) if ncached else ''), bad + overrun + judged)


def check_spec(base_ref):
	"""spec: tools/speclint.py over docs/spec/ when this branch (or the working tree) changes anything under it."""
	if not os.path.isdir(os.path.join(ROOT, 'docs', 'spec')):
		return   # the spec set is maintained outside this repository
	try:
		base = base_ref or git('merge-base', 'HEAD', 'integration')
		names = set(git('diff', '--name-only', base, 'HEAD', check=False).splitlines())
	except Exception:
		names = set()
	names |= set(git('diff', '--name-only', 'HEAD', check=False).splitlines())
	names |= set(git('ls-files', '--others', '--exclude-standard', 'docs/spec', check=False).splitlines())
	changed = sorted(n for n in names if n.startswith('docs/spec/') or n == 'tools/speclint.py')
	if not changed:
		return
	r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'speclint.py')], stdout=subprocess.PIPE,
	                   stderr=subprocess.STDOUT, universal_newlines=True, encoding='utf-8', errors='replace')
	lines = [ln for ln in r.stdout.splitlines() if ln.strip()]
	summary = lines[-1] if lines else 'speclint produced no output'
	report('spec', 'FAIL' if r.returncode else 'PASS', 'docs/spec changed (%d file(s)): %s' % (len(changed), summary),
		lines[:-1] if r.returncode else ())


def check_foldpins(bdir):
	"""foldpins: every pin of third_party/strmbase/library_folds.txt names a symbol of the current build (op66, sco18)."""
	r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'foldpins.py'), '--check', '--build', bdir],
	                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True, errors='replace')
	lines = [ln for ln in r.stdout.splitlines() if ln.strip()]
	summary = lines[-1] if lines else 'foldpins.py produced no output'
	report('foldpins', 'FAIL' if r.returncode else 'PASS', summary + (
		' (fix: tools/foldpins.py --write after tools/cmp.sh)' if r.returncode else ''), lines[:-1] if r.returncode else ())


def check_bss(bdir):
	"""bss: .bss once-guards in place, adjacent-pair order and size must not fall below tools/bss_baseline.json
	(op312: a header edit silently broke 8 units' fitted guard pads). ~15 s. Raise the baseline with
	`python tools/exe_score.py --guards --update-baseline` after a landed improvement."""
	import exe_score
	bad = exe_score.guards_gate(bdir)
	report('bss', 'FAIL' if bad else 'PASS', 'guards / .bss order fell below tools/bss_baseline.json' if bad else '.bss guards, pair order and size at or above tools/bss_baseline.json', bad)


def check_registry(check, tsv, tag, what, ok):
	"""a name registry (tools/<tsv>: name, unit, ...) and the `tag` comments in src/ agree: every row's definition
	carries the tag (in the comment above it, or trailing on its line) and every tagged definition has a row. A row
	containing "not tagged" only needs its name in the unit."""
	reg, untagged = {}, set()
	for ln in open(os.path.join(ROOT, 'tools', tsv), encoding='utf-8'):
		if ln.strip() and not ln.startswith('#'):
			name, unit = ln.rstrip('\n').split('\t')[:2]
			reg.setdefault(unit, set()).add(name)
			if 'not tagged' in ln:
				untagged.add((unit, name))
	found, src = {}, os.path.join(ROOT, 'src')
	for f in lr2paths.src_names(srcdir=src):
		if not f.endswith(('.cpp', '.h')):
			continue
		text = open(lr2paths.srcfile(f, src), encoding='utf-8', errors='replace').read()
		for u, n in untagged:
			if u == f and re.search(r'\b%s\s*\(' % re.escape(n), text):
				found.setdefault(f, set()).add(n)
		lines = text.splitlines()
		for i, ln in enumerate(lines):
			if tag not in ln:
				continue
			j = i
			if ln.strip().startswith('//'):
				while j < len(lines) and lines[j].strip().startswith('//'):
					j += 1
			m = re.search(r'\b(\w+)\s*(?:\[[^\]]*\]\s*)*(?:=|;|\()', lines[j].split('//')[0]) if j < len(lines) else None
			found.setdefault(f, set()).add(m.group(1) if m else '?line %d' % (i + 1))
	bad = []
	for unit in sorted(set(reg) | set(found)):
		for n in sorted(reg.get(unit, set()) - found.get(unit, set())):
			bad.append('%s: %s is in tools/%s but has no tagged definition (%s)' % (unit, n, tsv, what))
		for n in sorted(found.get(unit, set()) - reg.get(unit, set())):
			bad.append('%s: %s is tagged %s but has no row in tools/%s' % (unit, n, tag, tsv))
	report(check, 'FAIL' if bad else 'PASS', ok % sum(len(v) for v in reg.values()), bad)


def check_namefit():
	"""namefit: order-fit names (plan_1213b d.5), so a rename pass cannot move one unknowingly."""
	check_registry('namefit', 'namefit.tsv', 'UNSURE-NAME (NAME-FIT)', 'renamed? the name keeps the original order',
	               '%d order-fit names registered')


def check_helperfit():
	"""helperfit: the fitted file-local helpers (plan_1214 M0 f), so they stay visible and countable."""
	check_registry('helperfit', 'helperfit.tsv', 'HELPER-FIT', 'removed or renamed? drop the row', '%d fitted helpers registered')


def check_lint():
	"""lint: reccmp-decomplint error count must not rise above tools/lint_baseline.txt (its exit status is always 1:
	the function_out_of_order errors are deliberate placements). Lower the baseline with tools/lintgate.py --update."""
	import lintgate
	r = lintgate.run_lint(ROOT)
	if r is None:
		report('lint', 'INFO', 'reccmp-decomplint not available: lint count not checked')
		return
	count, kinds = r
	base = lintgate.baseline()
	up = lintgate.rises(count, kinds, base)
	if up:
		report('lint', 'FAIL', 'reccmp-decomplint errors rose above the baseline in tools/lint_baseline.txt (run `reccmp-decomplint --module LEGORACERS2 src`)', up)
	elif base is not None and count < base[0]:
		report('lint', 'INFO', 'reccmp-decomplint errors %d < baseline %d: lower it with tools/lintgate.py --update' % (count, base[0]))
	else:
		report('lint', 'PASS', 'reccmp-decomplint errors %d (baseline %s)' % (count, base and base[0]))


def check_readme():
	"""readme: every TOP-LEVEL tools/*.py has a line in tools/README.md (FAIL - a new tool must be indexed there,
	plan_1214 decision 7). Subdirectory tools and shell scripts are WARN only. Archived tools under tools/attic/
	are indexed there too but are not checked (they are one line each)."""
	rd = os.path.join(ROOT, 'tools', 'README.md')
	try:
		txt = open(rd, encoding='utf-8', errors='replace').read()
	except OSError:
		report('readme', 'FAIL', 'tools/README.md is missing')
		return
	named = set(re.findall(r'`([^`]+)`', txt))
	tdir = os.path.join(ROOT, 'tools')
	missing = [f for f in sorted(os.listdir(tdir))
	           if f.endswith('.py') and os.path.isfile(os.path.join(tdir, f)) and f not in named
	           and 'tools/' + f not in named]
	warn = []
	for root, dirs, files in os.walk(tdir):
		dirs[:] = [d for d in dirs if d not in ('attic', '__pycache__')]
		if os.path.abspath(root) == os.path.abspath(tdir):
			continue      # top level: the .py files were checked above; .sh files are indexed like before
		for f in sorted(files):
			if not f.endswith(('.py', '.sh')):
				continue
			rel = os.path.relpath(os.path.join(root, f), tdir).replace('\\', '/')
			if rel not in named and f not in named and 'tools/' + rel not in named:
				warn.append(rel)
	for f in sorted(os.listdir(tdir)):
		if f.endswith('.sh') and f not in named:
			warn.append(f)
	if missing:
		report('readme', 'FAIL', '%d top-level tools/*.py not listed in tools/README.md (add a line for each)'
		       % len(missing), missing)
	elif warn:
		report('readme', 'WARN', '%d tool(s) in subdirectories or .sh have no line in tools/README.md'
		       % len(warn), sorted(warn))
	else:
		report('readme', 'PASS', 'every top-level tools/*.py is in the README index')


def quick_scope(base_sha):
	"""(addresses annotated in the .cpp files changed since the base or in the working tree - at HEAD/working tree
	or at the base -, those files, changed headers)"""
	names = set(git('diff', '--name-only', base_sha, 'HEAD', check=False).splitlines())
	names |= set(git('diff', '--name-only', 'HEAD', check=False).splitlines())
	cpp = sorted(n for n in names if n.startswith('src/') and n.endswith('.cpp') and not n.endswith('stubs_auto.cpp'))
	hdr = sorted(n for n in names if n.endswith(('.h', '.hpp', '.inl')) and n.startswith(('src/', 'third_party/'))
	             and 'stubs_auto' not in n)
	pat = re.compile(r'^\s*// (?:FUNCTION|STUB): LEGORACERS2 (0x[0-9a-fA-F]+)', re.M)
	addrs = set()
	for n in cpp:
		texts = [git('show', base_sha + ':' + n, check=False)]
		if os.path.exists(os.path.join(ROOT, n)):
			texts.append(open(os.path.join(ROOT, n), encoding='latin-1').read())
		for t in texts:
			addrs |= {int(m, 16) for m in pat.findall(t)}
	return addrs, cpp, hdr


def main():
	ap = argparse.ArgumentParser(description='pre-report gate')
	ap.add_argument('--base', help='base ref for e/f (default: merge-base of HEAD and integration)')
	ap.add_argument('--notes', help='worker notes file for f')
	ap.add_argument('--no-build', action='store_true', help='reuse the exe in build/ (no tools/cmp.sh run)')
	ap.add_argument('--static', action='store_true', help='source checks a-d only')
	ap.add_argument('--quick', action='store_true', help='e only for the functions of the .cpp units this branch changed; incremental build in build/, '
	                'and an uncached base is not built (e skipped with INFO) - the real gate is the full run')
	ap.add_argument('--equiv', action='store_true', help='run tools/equiv.py on the functions changed since the base; FAIL on DIFFERENT '
	                '(already part of the full precheck; this flag also forces it with --quick)')
	ap.add_argument('--no-equiv', action='store_true', help='skip the equiv check of the full precheck')
	ap.add_argument('--all-low', action='store_true', help='f: consider every function, not only this branch')
	ap.add_argument('--expect-drops', metavar='FILE', help='e: drops of the addresses listed in FILE are INFO, not FAIL (tools/expected_drops.py; '
	                'the same split land.py makes for `queue.sh submit --expect-drops FILE`)')
	args = ap.parse_args()
	if args.expect_drops:
		import expected_drops
		rows, errs = expected_drops.load(args.expect_drops)
		if errs:
			sys.exit('precheck: --expect-drops %s: %s' % (args.expect_drops, '; '.join(errs)))
		EXPECTED.update(rows)
	if not os.path.exists(os.path.join(ROOT, 'tools', 'cmp.sh')):
		sys.exit('run from a worktree root')
	t_all = time.time()
	src = [os.path.join(ROOT, 'src'), os.path.join(ROOT, 'third_party')]
	print('precheck %s @ %s' % (ROOT, git('rev-parse', '--short', 'HEAD')))
	with stage('static checks a-d,g'):
		anns = lr2ann.scan(src)
		files = lr2ann.source_files([os.path.join(ROOT, 'src')])
		check_a(anns)
		check_b(anns)
		check_c(files)
		check_d(files)
		check_g(anns, os.path.join(ROOT, 'src'))
		check_n(anns, os.path.join(ROOT, 'src'))
		check_l(files)
		try:
			hbase = git('rev-parse', (args.base or git('merge-base', 'HEAD', 'integration')) + '^{commit}')
		except RuntimeError:
			hbase = None
		if hbase:
			check_h(anns, hbase, os.path.join(ROOT, 'src'))
			# the branch's own changes only: against the merge base, so a newer pad on integration is not an edit
			check_pads(git('merge-base', 'HEAD', hbase, check=False) or hbase)
		def stub_text():
			try:
				return open(lr2paths.srcfile('stubs_auto.cpp'), 'rb').read()
			except OSError:
				return None
		stub_before = stub_text()
		check_spec(args.base)
		check_lint()
		check_namefit()
		check_helperfit()
		check_readme()
	if not args.static:
		try:
			base_ref = args.base or git('merge-base', 'HEAD', 'integration')
			base_sha = git('rev-parse', base_ref + '^{commit}')
			scope = None
			data_scope = None
			hdr_full = False
			bdir = os.path.join(ROOT, 'build')
			if args.quick:
				scope, cpp, hdr = quick_scope(base_sha)
				data_scope = set(scope or ())
				if hdr:
					# a header edit can flip file-context ties (G10) in units nobody touched: compare EVERYTHING
					hdr_full = True
					scope = None
					print('[INFO] quick  %d header(s) changed (%s): full regression check against the base JSON (all units)' % (
						len(hdr), ', '.join(hdr[:5])))
				if not cpp and not hdr and not git('diff', '--name-only', base_sha, '--', 'third_party/strmbase/library_folds.txt', check=False):
					report('e', 'PASS', 'quick: no .cpp unit changed since base %s' % base_sha[:10])
					raise StopIteration
				if not hdr_full:
					print('[INFO] quick  %d changed unit(s), %d functions in scope: %s' % (len(cpp), len(scope), ', '.join(cpp[:8])))
			if not args.no_build:
				os.makedirs(bdir, exist_ok=True)
				env = dict(os.environ)
				with stage('current build (cmp.sh)'):
					with open(os.path.join(bdir, 'precheck_cmp.txt'), 'w') as f:
						r = subprocess.run(['bash', 'tools/cmp.sh'], stdout=f, stderr=subprocess.STDOUT, env=env)
					if r.returncode:
						raise RuntimeError('the tree does not build (see build/precheck_cmp.txt)')
			if hbase and not args.no_build and stub_text() != stub_before:
				# the build regenerated src/stubs_auto.cpp: check the regenerated file
				check_h(lr2ann.scan(src), hbase, os.path.join(ROOT, 'src'))
			with stage('fold pins'):
				check_foldpins(bdir)
			try:
				with stage('bss guards'):
					check_bss(bdir)
			except Exception as ex:
				report('bss', 'FAIL', 'bss gate failed to run: %s' % ex)
			cur_json = os.path.join(bdir, 'precheck_cur.json')
			if os.path.exists(cur_json):
				os.remove(cur_json)
			with stage('reccmp (current)'):
				reccmp_json(bdir, cur_json)
			save_head_cache(cur_json)
			with stage('regression check e (base build if uncached)'):
				check_e(base_sha, cur_json, scope, hdr_full)
			try:
				check_tf(base_sha, cur_json, lr2ann.scan(src))
			except Exception as ex:          # informational: never break the gate
				print('[INFO] t  tie-flip report failed: %s' % ex)
			with stage('sizecheck s (full original extent)'):
				check_s(bdir, cur_json, scope)
			check_f(base_sha, cur_json, args.notes, args.all_low)
			with stage('data check'):
				# 2026-11-16: check_data was defined (dv1) but never called; b56 found the gap
				# only functions at 100%: below that, misaligned instructions pair unrelated operands (noise)
				cur100 = {a for a, v in load_funcs(cur_json).items() if v[1] >= 1.0}
				# 2026-12-12 (dck1): a land, and any header edit, can shift data under functions nobody touched (fnm1 took
				# 0x446790 to 100% and exposed a .bss order mismatch), so check EVERY function at 100% there
				check_data(bdir, cur100 if data_scope is None or hdr_full else data_scope & cur100)
			try:
				with stage('order check'):
					check_order(base_sha, cur_json)
			except Exception as ex:          # advisory check: never break the gate
				print('[INFO] order  ordercheck failed: %s' % ex)
			try:
				with stage('short-table check'):
					check_short(bdir)
			except Exception as ex:          # advisory check: never break the gate
				print('[INFO] short  check failed: %s' % ex)
			if args.equiv or not (args.quick or args.no_equiv):
				with stage('equiv'):
					check_equiv(base_sha, cur_json, bdir, None if args.equiv else 8)
		except StopIteration:
			pass
		except RuntimeError as e:
			report('e', 'FAIL', str(e))
	print('[TIME] total %.1f s' % (time.time() - t_all))
	n = results.count('FAIL')
	print('precheck: %s (%d FAIL)' % ('FAIL' if n else 'PASS', n))
	return 1 if n else 0


if __name__ == '__main__':
	sys.exit(main())
