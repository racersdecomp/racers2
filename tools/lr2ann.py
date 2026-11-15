"""Shared helpers for the workflow tools: reccmp annotation scanning and C++ header indexing."""
import os
import re

ANN = re.compile(r'^\s*// (FUNCTION|STUB|GLOBAL|LIBRARY|VTABLE|STRING|TEMPLATE|SYNTHETIC): LEGORACERS2 (0x[0-9a-fA-F]+)(.*)$')
SRC_EXT = ('.cpp', '.h', '.c', '.hpp', '.inl')
# Linker-folded tiny bodies shared by many functions (CONTRIBUTING / worktree brief).
FOLDED_SHARED = {0x4038d0, 0x4038e0, 0x4038f0, 0x403900, 0x403910, 0x403920, 0x403930, 0x40ec90,
                 0x479030, 0x409190, 0x4bcef0}


def source_files(dirs):
	out = []
	for d in dirs:
		if not os.path.isdir(d):
			continue
		for dp, dn, fn in os.walk(d):
			dn.sort()
			for f in sorted(fn):
				if f.endswith(SRC_EXT):
					out.append(os.path.join(dp, f))
	return out


def scan(dirs, exclude=()):
	"""-> list of (path, line, kind, addr, rest)"""
	ex = {os.path.normcase(os.path.abspath(e)) for e in exclude}
	res = []
	for p in source_files(dirs):
		if os.path.normcase(os.path.abspath(p)) in ex:
			continue
		with open(p, encoding='latin-1') as f:
			for n, line in enumerate(f, 1):
				m = ANN.match(line)
				if m:
					res.append((p, n, m.group(1), int(m.group(2), 16), m.group(3).strip()))
	return res


def strip_code(text):
	"""Blank out comments and the contents of string/char literals, keeping offsets and newlines."""
	out = list(text)
	i, n = 0, len(text)
	while i < n:
		c = text[i]
		if c == '/' and i + 1 < n and text[i + 1] == '/':
			j = text.find('\n', i)
			j = n if j < 0 else j
			for k in range(i, j):
				out[k] = ' '
			i = j
		elif c == '/' and i + 1 < n and text[i + 1] == '*':
			j = text.find('*/', i + 2)
			j = n if j < 0 else j + 2
			for k in range(i, j):
				if out[k] != '\n':
					out[k] = ' '
			i = j
		elif c in '"\'':
			j = i + 1
			while j < n and text[j] != c and text[j] != '\n':
				j += 2 if text[j] == '\\' else 1
			for k in range(i + 1, min(j, n)):
				out[k] = ' '
			i = j + 1
		else:
			i += 1
	return ''.join(out)


CLASS_DEF = re.compile(r'\b(class|struct|union)\s+(\w+)\s*(:[^{;()]*)?\{')
TRANSPARENT = re.compile(r'(extern\s*"\s*"|namespace(\s+\w+)?)\s*$')


class HeaderIndex:
	"""Where classes, free functions and extern data are declared in a set of headers."""

	def __init__(self, headers):
		self.classes = {}      # name -> (header, bases, body)
		self.free = {}         # identifier followed by '(' at namespace scope -> [headers]
		self.externs = {}      # data name -> (header, decl text)
		self.headers = headers
		for h in headers:
			try:
				raw = open(h, encoding='latin-1').read()
			except OSError:
				continue
			self._index(h, raw)

	def _index(self, h, raw):
		code = strip_code(raw)
		# depth map: brace depth at every offset, namespace / extern "C" blocks are transparent
		depth = [0] * (len(code) + 1)
		d, stack = 0, []
		for i, c in enumerate(code):
			depth[i] = d
			if c == '{':
				t = bool(TRANSPARENT.search(code[max(0, i - 40):i]))
				stack.append(t)
				if not t:
					d += 1
			elif c == '}':
				if stack and not stack.pop():
					d -= 1
		depth[len(code)] = d
		for m in CLASS_DEF.finditer(code):
			if depth[m.start()] != 0:
				continue
			name = m.group(2)
			bases = []
			if m.group(3):
				for b in m.group(3)[1:].split(','):
					w = b.split()
					if w:
						bases.append(w[-1].strip())
			start = m.end()
			k, dd = start, 1
			while k < len(code) and dd:
				if code[k] == '{':
					dd += 1
				elif code[k] == '}':
					dd -= 1
				k += 1
			self.classes.setdefault(name, (h, bases, code[start:k]))
		for m in re.finditer(r'\b([A-Za-z_]\w*)\s*\(', code):
			if depth[m.start()] == 0:
				self.free.setdefault(m.group(1), [])
				if h not in self.free[m.group(1)]:
					self.free[m.group(1)].append(h)
		for m in re.finditer(r'\bextern\b([^;{}]*);', code):
			if depth[m.start()] != 0:
				continue
			decl = m.group(1)
			ids = re.findall(r'[A-Za-z_]\w*', re.sub(r'\[[^\]]*\]', '', decl))
			if not ids:
				continue
			name = ids[-1]
			if ',' in re.sub(r'\[[^\]]*\]|\([^)]*\)', '', decl):
				continue
			if '(' in decl and not re.search(r'\(\s*\*', decl):
				continue   # a function declaration
			text = raw[m.start(1):m.end(1)].strip()
			text = re.sub(r'//[^\n]*', '', text)
			self.externs.setdefault(name, (h, ' '.join(text.split())))

	def class_header(self, name):
		c = self.classes.get(name.split('::')[0].split('<')[0])
		return c[0] if c else None

	def declares(self, cls, method):
		c = self.classes.get(cls)
		return bool(c and re.search(r'\b%s\s*\(' % re.escape(method), c[2]))

	def bases(self, cls, seen=None):
		seen = seen or set()
		c = self.classes.get(cls)
		for b in (c[1] if c else []):
			if b not in seen:
				seen.add(b)
				self.bases(b, seen)
		return seen
