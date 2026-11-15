"""Demangler for the Visual C++ 6.0 (32-bit) name decoration scheme, enough for this project.

parse(symbol) -> Symbol or raises DemangleError. A Symbol knows its kind ('func' or 'data'), its
qualified name, and for functions the calling convention, access, return type, argument types and
const-ness, so that a correctly typed definition can be written:

    s = parse('?FUN_004037b0@cCarBuilderBrick@@QAEXHHPAVcModel@@@Z')
    s.definition_head()  ->  'void cCarBuilderBrick::FUN_004037b0(int, int, cModel*)'

Types are kept as small trees so the caller can decide what a dummy body returns (void, scalar,
pointer, reference, class by value). Unsupported encodings (pointers to members, based pointers,
thunks, most template arguments) raise DemangleError.
"""

BASIC = {
	'C': 'signed char', 'D': 'char', 'E': 'unsigned char', 'F': 'short', 'G': 'unsigned short',
	'H': 'int', 'I': 'unsigned int', 'J': 'long', 'K': 'unsigned long', 'M': 'float', 'N': 'double',
	'O': 'long double', 'X': 'void',
}
EXT_BASIC = {'J': '__int64', 'K': 'unsigned __int64', 'N': 'bool', 'W': 'wchar_t'}
CCONV = {'A': '__cdecl', 'B': '__cdecl', 'C': '__pascal', 'E': '__thiscall', 'G': '__stdcall', 'I': '__fastcall'}
CV = {'A': '', 'B': 'const', 'C': 'volatile', 'D': 'const volatile'}
OPERATORS = {
	'2': 'operator new', '3': 'operator delete', '4': 'operator=', '5': 'operator>>', '6': 'operator<<',
	'7': 'operator!', '8': 'operator==', '9': 'operator!=', 'A': 'operator[]', 'C': 'operator->',
	'D': 'operator*', 'E': 'operator++', 'F': 'operator--', 'G': 'operator-', 'H': 'operator+',
	'I': 'operator&', 'J': 'operator->*', 'K': 'operator/', 'L': 'operator%', 'M': 'operator<',
	'N': 'operator<=', 'O': 'operator>', 'P': 'operator>=', 'Q': 'operator,', 'R': 'operator()',
	'S': 'operator~', 'T': 'operator^', 'U': 'operator|', 'V': 'operator&&', 'W': 'operator||',
	'X': 'operator*=', 'Y': 'operator+=', 'Z': 'operator-=',
	'_0': 'operator/=', '_1': 'operator%=', '_2': 'operator>>=', '_3': 'operator<<=', '_4': 'operator&=',
	'_5': 'operator|=', '_6': 'operator^=', '_U': 'operator new[]', '_V': 'operator delete[]',
}
# access letter -> (access, storage) ; storage: 'member', 'static', 'virtual', 'global'
ACCESS = {}
for _l, _a in (('A', 'private'), ('I', 'protected'), ('Q', 'public')):
	ACCESS[_l] = (_a, 'member')
	ACCESS[chr(ord(_l) + 1)] = (_a, 'member')
for _l, _a in (('C', 'private'), ('K', 'protected'), ('S', 'public')):
	ACCESS[_l] = (_a, 'static')
	ACCESS[chr(ord(_l) + 1)] = (_a, 'static')
for _l, _a in (('E', 'private'), ('M', 'protected'), ('U', 'public')):
	ACCESS[_l] = (_a, 'virtual')
	ACCESS[chr(ord(_l) + 1)] = (_a, 'virtual')
ACCESS['Y'] = ('', 'global')
ACCESS['Z'] = ('', 'global')


class DemangleError(Exception):
	pass


class Type:
	"""kind: basic | class | enum | ptr | ref | func | array"""

	def __init__(self, kind, name=None, inner=None, cv='', ptr_cv='', args=None, varargs=False, cconv='', dims=None):
		self.kind, self.name, self.inner, self.cv, self.ptr_cv = kind, name, inner, cv, ptr_cv
		self.args, self.varargs, self.cconv, self.dims = args or [], varargs, cconv, dims or []

	def with_cv(self, cv):
		t = Type(self.kind, self.name, self.inner, cv, self.ptr_cv, self.args, self.varargs, self.cconv, self.dims)
		return t

	def render(self, decl=''):
		"""C++ text of this type around the declarator text `decl`."""
		if self.kind in ('basic', 'class', 'enum'):
			s = (self.cv + ' ' if self.cv else '') + self.name
			if not decl:
				return s
			return s + decl if decl[0] in '*&' else s + ' ' + decl
		if self.kind in ('ptr', 'ref'):
			d = ('*' if self.kind == 'ptr' else '&') + (' ' + self.ptr_cv if self.ptr_cv else '')
			if decl:
				d += decl if decl[0] in '*&' and not self.ptr_cv else ' ' + decl
			if self.inner.kind in ('func', 'array'):
				d = '(' + d + ')'
			return self.inner.render(d)
		if self.kind == 'func':
			cc = self.cconv + ' ' if self.cconv and self.cconv != '__cdecl' else ''
			inner = decl
			if inner.startswith('(') and cc:
				inner = '(' + cc + inner[1:]
			elif cc:
				inner = cc + inner
			return self.inner.render(inner + '(' + args_text(self.args, self.varargs) + ')')
		if self.kind == 'array':
			return self.inner.render(decl + ''.join('[%d]' % n for n in self.dims))
		raise DemangleError('render ' + self.kind)

	def text(self):
		return self.render('')


def args_text(args, varargs):
	parts = [a.text() for a in args]
	if varargs:
		parts.append('...')
	return ', '.join(parts)


class Symbol:
	def __init__(self):
		self.kind = None          # 'func' or 'data'
		self.scope = []           # outermost first, e.g. ['cFoo']
		self.name = None          # last component ('FUN_004037b0', 'cFoo' for ctors, '~cFoo')
		self.special = None       # 'ctor', 'dtor', 'operator', None
		self.access = ''
		self.storage = ''         # member | static | virtual | global (functions); global | static (data)
		self.this_cv = ''
		self.cconv = ''
		self.ret = None
		self.args = []
		self.varargs = False
		self.type = None          # data type
		self.data_cv = ''

	@property
	def qualname(self):
		return '::'.join(self.scope + [self.name])

	@property
	def cls(self):
		return '::'.join(self.scope) if self.scope else None

	def signature(self):
		"""Canonical, human-readable key: 'cFoo::FUN_x(int, cModel*) const' / 'g_unk0x...'."""
		if self.kind == 'data':
			return self.qualname
		s = self.qualname + '(' + args_text(self.args, self.varargs) + ')'
		if self.this_cv:
			s += ' ' + self.this_cv
		return s

	def definition_head(self):
		if self.kind == 'data':
			t = self.type.with_cv(self.data_cv) if self.data_cv and self.type.kind not in ('ptr', 'ref') else self.type
			if self.data_cv and self.type.kind in ('ptr', 'ref'):
				t = Type(self.type.kind, inner=self.type.inner, cv=self.type.cv, ptr_cv=self.data_cv)
			return t.render(self.qualname)
		cc = ''
		if self.storage == 'global':
			if self.cconv not in ('__cdecl', ''):
				cc = self.cconv + ' '
		elif self.cconv != '__thiscall':
			cc = self.cconv + ' '
		decl = cc + self.qualname + '(' + args_text(self.args, self.varargs) + ')'
		if self.this_cv:
			decl += ' ' + self.this_cv
		if self.special in ('ctor', 'dtor'):
			return decl
		if self.ret.kind in ('ptr', 'ref', 'func', 'array') and cc:
			# keep the calling convention next to the name: T* __stdcall f()
			return self.ret.render(decl)
		return self.ret.render(decl)


class _P:
	def __init__(self, s):
		self.s, self.i = s, 0
		self.names = []      # name back-references
		self.types = []      # argument type back-references

	def peek(self, n=1):
		return self.s[self.i:self.i + n]

	def get(self, n=1):
		if self.i + n > len(self.s):
			raise DemangleError('unexpected end')
		r = self.s[self.i:self.i + n]
		self.i += n
		return r

	def expect(self, c):
		if self.get(len(c)) != c:
			raise DemangleError('expected %r at %d in %s' % (c, self.i, self.s))

	def simple_name(self):
		j = self.s.find('@', self.i)
		if j < 0:
			raise DemangleError('unterminated name')
		n = self.s[self.i:j]
		self.i = j + 1
		return n

	def name_fragment(self, remember=True):
		c = self.peek()
		if c.isdigit():
			self.i += 1
			k = int(c)
			if k >= len(self.names):
				raise DemangleError('bad name backref')
			return self.names[k]
		if self.peek(2) == '?$':
			self.i += 2
			n = self.template_name()
			if remember and len(self.names) < 10:
				self.names.append(n)
			return n
		if c == '?':
			raise DemangleError('nested special name')
		n = self.simple_name()
		if remember and len(self.names) < 10 and n not in self.names:
			self.names.append(n)
		return n

	def template_name(self):
		saved_n, saved_t = self.names, self.types
		self.names, self.types = [], []
		base = self.simple_name()
		self.names.append(base)
		targs = []
		while self.peek() != '@':
			if self.peek() == '$':
				self.i += 1
				k = self.get()
				if k == '0':
					targs.append(str(self.number()))
				else:
					raise DemangleError('template arg $' + k)
			else:
				targs.append(self.type_arg().text())
		self.i += 1
		self.names, self.types = saved_n, saved_t
		return '%s<%s>' % (base, ','.join(targs))

	def number(self):
		neg = False
		if self.peek() == '?':
			neg = True
			self.i += 1
		c = self.get()
		if c.isdigit():
			v = int(c) + 1
		else:
			v = 0
			while c != '@':
				if not 'A' <= c <= 'P':
					raise DemangleError('bad number')
				v = v * 16 + (ord(c) - ord('A'))
				c = self.get()
		return -v if neg else v

	def scope(self):
		parts = []
		while self.peek() != '@':
			parts.append(self.name_fragment())
		self.i += 1
		return list(reversed(parts))

	def class_name(self):
		parts = []
		while self.peek() != '@':
			parts.append(self.name_fragment())
		self.i += 1
		return '::'.join(reversed(parts))

	def type_arg(self):
		"""An argument type (with back-reference handling)."""
		c = self.peek()
		if c.isdigit():
			self.i += 1
			k = int(c)
			if k >= len(self.types):
				raise DemangleError('bad type backref')
			return self.types[k]
		start = self.i
		t = self.type()
		if self.i - start > 1 and len(self.types) < 10:
			self.types.append(t)
		return t

	def type(self, ret=False):
		c = self.get()
		if c in BASIC:
			return Type('basic', BASIC[c])
		if c == '_':
			k = self.get()
			if k in EXT_BASIC:
				return Type('basic', EXT_BASIC[k])
			raise DemangleError('ext type _' + k)
		if c in 'TUV':
			return Type('class', self.class_name())
		if c == 'W':
			self.get()   # enum underlying type, '4' = int
			return Type('enum', self.class_name())
		if c in 'PQRS':
			ptr_cv = {'P': '', 'Q': 'const', 'R': 'volatile', 'S': 'const volatile'}[c]
			if self.peek() == '6':
				self.i += 1
				return Type('ptr', inner=self.func_type(), ptr_cv=ptr_cv)
			if self.peek() == '8':
				raise DemangleError('pointer to member function')
			cv = self.get()
			if cv not in CV:
				raise DemangleError('pointer cv ' + cv)
			inner = self.pointee()
			return Type('ptr', inner=inner.with_cv(CV[cv]) if inner.kind not in ('ptr', 'ref', 'func') else inner, ptr_cv=ptr_cv)
		if c in 'AB':
			cv = self.get()
			if cv not in CV:
				raise DemangleError('reference cv ' + cv)
			inner = self.pointee()
			return Type('ref', inner=inner.with_cv(CV[cv]) if inner.kind not in ('ptr', 'ref', 'func') else inner)
		if c == '?' and ret:
			cv = self.get()
			return self.type().with_cv(CV.get(cv, ''))
		if c == '?':
			# a by-value class argument may also be written ?A...
			cv = self.get()
			return self.type().with_cv(CV.get(cv, ''))
		raise DemangleError('type %r in %s' % (c, self.s))

	def pointee(self):
		if self.peek() == 'Y':
			self.i += 1
			n = self.number()
			dims = [self.number() for _ in range(n)]
			return Type('array', inner=self.type(), dims=dims)
		return self.type()

	def func_type(self):
		cc = CCONV.get(self.get())
		if cc is None:
			raise DemangleError('calling convention')
		ret = self.ret_type()
		args, var = self.arg_list()
		self.throw_spec()
		return Type('func', inner=ret, args=args, varargs=var, cconv=cc)

	def ret_type(self):
		if self.peek() == '@':
			self.i += 1
			return None
		return self.type(ret=True)

	def arg_list(self):
		if self.peek() == 'X':
			self.i += 1
			return [], False
		args = []
		while True:
			c = self.peek()
			if c == '@':
				self.i += 1
				return args, False
			if c == 'Z':
				self.i += 1
				return args, True
			if c == '':
				raise DemangleError('unterminated args')
			args.append(self.type_arg())

	def throw_spec(self):
		if self.peek() == 'Z':
			self.i += 1
		elif self.peek(2) == '_E':
			self.i += 2


def parse(sym):
	if not sym.startswith('?'):
		raise DemangleError('not a C++ symbol: ' + sym)
	p = _P(sym)
	p.i = 1
	s = Symbol()
	if p.peek() == '?':
		p.i += 1
		c = p.get()
		if c == '_':
			c += p.get()
		if c == '0':
			s.special = 'ctor'
		elif c == '1':
			s.special = 'dtor'
		elif c in OPERATORS:
			s.special = 'operator'
			s.name = OPERATORS[c]
		else:
			raise DemangleError('special name ??' + c)
		s.scope = p.scope()
		if s.special == 'ctor':
			s.name = s.scope[-1].split('<')[0]
		elif s.special == 'dtor':
			s.name = '~' + s.scope[-1].split('<')[0]
	else:
		s.name = p.name_fragment()
		s.scope = p.scope()
	c = p.get()
	if c.isdigit():
		s.kind = 'data'
		if c not in '0123':
			raise DemangleError('data storage ' + c)
		s.storage = 'global' if c == '3' else 'static'
		s.type = p.type()
		cv = p.get()
		s.data_cv = CV.get(cv, '')
		return s
	if c not in ACCESS:
		raise DemangleError('access ' + c)
	s.kind = 'func'
	s.access, s.storage = ACCESS[c]
	if s.storage in ('member', 'virtual'):
		s.this_cv = CV.get(p.get(), '')
	cc = p.get()
	if cc not in CCONV:
		raise DemangleError('calling convention ' + cc)
	s.cconv = CCONV[cc]
	s.ret = p.ret_type()
	if s.ret is None and s.special not in ('ctor', 'dtor'):
		raise DemangleError('missing return type')
	s.args, s.varargs = p.arg_list()
	p.throw_spec()
	if p.i != len(sym):
		raise DemangleError('trailing characters in ' + sym)
	return s


if __name__ == '__main__':
	import sys
	for a in sys.argv[1:]:
		try:
			s = parse(a)
			print(s.kind, s.signature(), '|', s.definition_head())
		except DemangleError as e:
			print('ERROR', a, e)
