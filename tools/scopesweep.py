#!/usr/bin/env python
"""scopesweep.py - declaration-SCOPE variants of one function, scored with tools/fscore.py.

  python tools/scopesweep.py 0xADDR [0xADDR ...] [--list FILE] [--jobs N] [--fjobs M]
                 [--out F.tsv] [--kinds a,b,c,d,e] [--skip P1,P2] [--only P1,P2] [--desc REGEX] [--max N]
                 [--dry] [--show NAME] [--src FILE] [--depth2 K]
  python tools/scopesweep.py --selftest     (0x4d8950 before b7d6c1d2 rebuilt from git: a hoist must reach 100; ~25 s)
  --depth2 K: per function, the K best gaining variants combined 2 and 3 at a time (rows of kind `combo`, desc names
  the parts). Work dir $LR2_WORK (default build/work-scopesweep): specs/<out name>/0xADDR.py; fscore compiles in its
  own pid-keyed scratch, so concurrent runs with different --out are safe.
  typical: --list targets.txt --jobs 2 --fjobs 3 --skip initsplit,decltop --out F.tsv   (initsplit is measured
  code-neutral, 152/152; decltop only matters for aggregates: --only decltop --desc '\\[(class|array)\\]')
  --skip / --only filter variant NAMES by prefix, --desc filters by description regex. Resume: addresses already
  in --out are skipped (functions whose fscore gave no base score are not written, so a rerun retries them).
  Companions: stats.py F.tsv [V.tsv] [--perfn] (per-family tables, hits, prior at 100), combos.py F.tsv C.tsv
  (pairs / all of a function's hits combined).

For each function (marked `// FUNCTION: LEGORACERS2 0xADDR` in src/*.cpp) the body is parsed (statements, blocks,
declarations, identifier resolution with VC6's old for-scope rule: a for-init variable lives in the enclosing block)
and meaning-preserving declaration-scope variants are generated:
  a  hoist      same-named, same-typed locals declared in disjoint sibling scopes -> ONE declaration at the top of
                their common block (`@lca`) or of the function (`@top`), assigned where they were declared; each twin
                set alone and all sets together.
  b  split/sink a local whose uses lie in child blocks only, each block starting with a plain `x = e;` ->
                one declaration per block (`T x = e;` there); with one block = sink into it.
     unreuse    a local re-assigned at the top level of its block after all earlier uses -> the later segment gets
                its own variable (reverse of d).
  c  decltop    declaration moved to the top of the function (`T x = e;` -> `T x;` at top + `x = e;`);
     declfirst  `T x; ... x = e;` (no use between) -> `T x = e;` at the assignment;
     initsplit  `T x = e;` -> `T x;` + `x = e;` in place;
     forout     `for (T i = e; ...)` -> `T i;` before the loop + `for (i = e; ...)`;   forin = the reverse.
  d  reuse      two locals of one type with disjoint lifetimes -> one name (the later one renamed to the earlier;
                sibling scopes are hoisted to their common block). Hypothesis: counts only at 100.
  e  scope      `{ }` around the statements from a struct / array local's declaration to its last use.
Every variant is checked by re-parsing (all uses still resolve to the intended variable); then all variants of the
function are compiled and scored in ONE fscore run (`--variant` spec written to
build/work-scopesweep/specs/<out name>/0xADDR.py, usable with fscore / regprio --variant by hand); variants that
beat the base are re-scored with `--others`. A run refused by fscore (its shared snapshot caught a half-finished
build) refreshes the snapshot once (`--fresh-snapshot`) and retries.
Safety: a declaration that a later `case` label would jump over (C2360) is never generated; a merge (d) is refused
when the first variable is used inside a loop that also contains the second one's declaration.
Output: one TSV row per variant (addr unit base kind name score delta others desc) to --out (appended) and a
summary per function on stdout. --dry prints the variants without compiling; --show NAME prints one variant's
function text. --jobs N = functions in parallel (each fscore run uses --fjobs compiles, CPU budget via slots.py).
Not edited: the worktree's src/ (variants exist only in fscore's scratch copies).
"""
import argparse
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-scopesweep')
os.makedirs(HERE, exist_ok=True)
WT = ROOT
SRC = os.path.join(WT, 'src')

KEYWORDS = set('''return if else for while do switch case default break continue goto delete new throw try catch
sizeof typedef using namespace operator this true false NULL __asm _asm asm template typename public private
protected friend virtual inline __inline __forceinline extern'''.split())
QUALS = {'const', 'volatile', 'register', 'struct', 'class', 'enum', 'union'}
BUILTIN_WORDS = {'unsigned', 'signed', 'short', 'long', 'int', 'char', 'float', 'double', 'bool', 'void', '__int64',
                 '__int32', '__int16', '__int8', 'wchar_t'}
SCALAR_TYPES = BUILTIN_WORDS | {'BOOL', 'DWORD', 'WORD', 'BYTE', 'UINT', 'LONG', 'ULONG', 'HRESULT', 'size_t',
                                'undefined', 'undefined1', 'undefined2', 'undefined4', 'uint', 'ushort', 'uchar',
                                'byte', 'MxU32', 'MxS32', 'MxFloat', 'HANDLE', 'HWND', 'LPARAM', 'WPARAM', 'FLOAT',
                                'INT', 'SHORT', 'USHORT', 'UCHAR', 'CHAR', 'LPVOID', 'LPSTR', 'LPCSTR', 'D3DCOLOR'}

TOK = re.compile(r'''(?P<ws>\s+)|(?P<lc>//[^\n]*)|(?P<bc>/\*.*?\*/)|(?P<pp>^[ \t]*\#[^\n]*(?:\\\n[^\n]*)*)|
(?P<str>"(?:\\.|[^"\\])*")|(?P<chr>'(?:\\.|[^'\\])*')|(?P<id>[A-Za-z_]\w*)|(?P<num>(?:0[xX][0-9a-fA-F]+|\d+\.?\d*(?:[eE][+-]?\d+)?|\.\d+(?:[eE][+-]?\d+)?)[uUlLfF]*)|
(?P<op><<=|>>=|->\*|\.\.\.|::|->|\+\+|--|==|!=|<=|>=|&&|\|\||\+=|-=|\*=|/=|%=|&=|\|=|\^=|<<|>>|[^\s])''', re.S | re.M | re.X)


class Tok:
    __slots__ = ('t', 'k', 's', 'e')

    def __init__(self, t, k, s, e):
        self.t, self.k, self.s, self.e = t, k, s, e

    def __repr__(self):
        return self.t


def tokenize(text, s0, e0):
    out = []
    pos = s0
    while pos < e0:
        m = TOK.match(text, pos)
        if not m:
            raise ValueError('tokenize at %d' % pos)
        k = m.lastgroup
        if k not in ('ws', 'lc', 'bc', 'pp'):
            out.append(Tok(m.group(), k, m.start(), m.end()))
        pos = m.end()
    return out


class Stmt:
    def __init__(self, kind, a, b, parent):
        self.kind, self.a, self.b, self.parent = kind, a, b, parent
        self.items = []      # block: statements
        self.subs = []       # if/for/while/do/switch: bodies
        self.decls = []      # decl stmt / for-init: Decl list
        self.hdr = None      # (a, b) paren range of for/if/while/switch

    def __repr__(self):
        return '<%s %d-%d>' % (self.kind, self.a, self.b)


class Decl:
    def __init__(self):
        self.name = None
        self.ntok = None      # index of the name token
        self.stmt = None      # declaring stmt (decl stmt or the for stmt)
        self.scope = None     # block Stmt the name lives in
        self.type = ''        # normalised type text incl. pointer stars
        self.typetext = ''    # source text of the type (without pointer prefix)
        self.ptr = ''
        self.arr = ''
        self.init = None      # None / ('=', a, b) / ('brace'| 'ctor', a, b)
        self.static = False
        self.single = True
        self.forinit = False
        self.uses = []        # token indices resolving to this decl (excluding ntok)


class Fn:
    def __init__(self, text, addr):
        self.text, self.addr = text, addr
        m = re.search(r'//\s*(?:FUNCTION|STUB):\s*LEGORACERS2\s+0x0*%x\b' % addr, text, re.I)
        if not m:
            raise ValueError('no annotation for 0x%x' % addr)
        self.ann = m.start()
        i = text.index('{', m.end())
        # skip `{` inside the signature? (default args) - signatures here have none
        toks = tokenize(text, i, len(text))
        d = 0
        for j, t in enumerate(toks):
            if t.t == '{':
                d += 1
            elif t.t == '}':
                d -= 1
                if d == 0:
                    break
        self.toks = toks[:j + 1]
        self.s, self.e = self.toks[0].s, self.toks[-1].e
        self.parse()

    # ---------------- parsing
    def parse(self):
        T = self.toks
        self.body = self.block(0, None)
        self.decls = []
        self.collect(self.body)
        self.resolve()

    def match(self, i, o, c):
        d = 0
        T = self.toks
        while True:
            if T[i].t == o:
                d += 1
            elif T[i].t == c:
                d -= 1
                if d == 0:
                    return i
            i += 1

    def block(self, i, parent):
        T = self.toks
        assert T[i].t == '{', (i, T[i].t)
        st = Stmt('block', i, None, parent)
        i += 1
        while T[i].t != '}':
            s = self.stmt(i, st)
            st.items.append(s)
            i = s.b + 1
        st.b = i
        return st

    def stmt(self, i, parent):
        T = self.toks
        t = T[i].t
        if t == '{':
            return self.block(i, parent)
        if t in ('__asm', '_asm', 'asm'):
            if T[i + 1].t == '{':
                j = self.match(i + 1, '{', '}')
            else:
                ln = self.text.count('\n', 0, T[i].s)
                j = i
                while j + 1 < len(T) and self.text.count('\n', 0, T[j + 1].s) == ln and T[j + 1].t != '}':
                    j += 1
            return Stmt('asm', i, j, parent)
        if t in ('if', 'while', 'switch', 'for'):
            st = Stmt(t, i, None, parent)
            j = self.match(i + 1, '(', ')')
            st.hdr = (i + 1, j)
            body = self.stmt(j + 1, st)
            st.subs.append(body)
            end = body.b
            if t == 'if' and end + 1 < len(T) and T[end + 1].t == 'else':
                eb = self.stmt(end + 2, st)
                st.subs.append(eb)
                end = eb.b
            st.b = end
            if t == 'for':
                self.forinit(st)
            return st
        if t == 'do':
            st = Stmt('do', i, None, parent)
            body = self.stmt(i + 1, st)
            st.subs.append(body)
            j = body.b + 1
            assert T[j].t == 'while'
            k = self.match(j + 1, '(', ')')
            st.hdr = (j + 1, k)
            st.b = k + 1
            return st
        if t in ('case', 'default'):
            j = i
            while not (T[j].t == ':'):
                j += 1
            return Stmt('label', i, j, parent)
        if T[i].k == 'id' and i + 1 < len(T) and T[i + 1].t == ':' and t not in KEYWORDS:
            return Stmt('label', i, i + 1, parent)
        if t == ';':
            return Stmt('empty', i, i, parent)
        # simple statement up to ';' at depth 0
        j = i
        d = 0
        while True:
            x = T[j].t
            if x in '([{':
                d += 1
            elif x in ')]}':
                d -= 1
            elif x == ';' and d == 0:
                break
            j += 1
        st = Stmt('simple', i, j, parent)
        self.declparse(st, i, j)
        if st.decls:
            st.kind = 'decl'
        return st

    def declparse(self, st, i, j, forinit=False):
        """Parse T[i..j) (j = ';') as a declaration; fill st.decls."""
        T = self.toks
        k = i
        static = False
        while k < j and T[k].t in QUALS | {'static'}:
            if T[k].t == 'static':
                static = True
            k += 1
        if k >= j or T[k].k != 'id' or T[k].t in KEYWORDS:
            return
        if T[k].t in BUILTIN_WORDS:
            while k < j and T[k].t in BUILTIN_WORDS:
                k += 1
        else:
            k += 1
            while k + 1 < j and T[k].t == '::' and T[k + 1].k == 'id':
                k += 2
            if k < j and T[k].t == '<':
                d = 0
                while k < j:
                    if T[k].t == '<':
                        d += 1
                    elif T[k].t == '>':
                        d -= 1
                        if d == 0:
                            break
                    elif T[k].t == '>>':
                        d -= 2
                        if d <= 0:
                            break
                    k += 1
                k += 1
        while k < j and T[k].t in ('const', 'volatile'):
            k += 1
        typeend = k
        tt = self.text[T[i].s:T[typeend - 1].e]
        tt = re.sub(r'^\s*static\s+', '', tt)
        decls = []
        while k < j:
            p0 = k
            while k < j and T[k].t in ('*', '&', 'const', '__cdecl', '__stdcall'):
                k += 1
            if k >= j or T[k].k != 'id' or T[k].t in KEYWORDS:
                return
            ptr = ''.join(x.t for x in T[p0:k] if x.t in '*&')
            nk = k
            k += 1
            arr = ''
            while k < j and T[k].t == '[':
                e = self.match(k, '[', ']')
                arr += self.text[T[k].s:T[e].e]
                k = e + 1
            init = None
            if k < j and T[k].t == '=':
                a = k + 1
                d = 0
                while k < j and not (T[k].t == ',' and d == 0):
                    if T[k].t in '([{':
                        d += 1
                    elif T[k].t in ')]}':
                        d -= 1
                    k += 1
                init = ('brace' if T[a].t == '{' else '=', a, k - 1)
            elif k < j and T[k].t == '(':
                e = self.match(k, '(', ')')
                init = ('ctor', k, e)
                k = e + 1
            if k < j and T[k].t != ',':
                return
            dd = Decl()
            dd.name, dd.ntok, dd.ptr, dd.arr, dd.init, dd.static = T[nk].t, nk, ptr, arr, init, static
            dd.typetext = tt
            dd.type = re.sub(r'\s+', ' ', tt.replace('struct ', '').replace('class ', '')).strip() + ptr + arr
            dd.stmt = st
            dd.forinit = forinit
            dd.first = p0
            decls.append(dd)
            if k < j:
                k += 1
        if not decls:
            return
        if len(decls) > 1:
            for dd in decls:
                dd.single = False
        st.decls = decls

    def forinit(self, st):
        T = self.toks
        a, b = st.hdr
        j = a + 1
        while T[j].t != ';':
            j += 1
        if j > a + 1:
            tmp = Stmt('x', a + 1, j, st)
            self.declparse(tmp, a + 1, j, forinit=True)
            for d in tmp.decls:
                d.stmt = st
            st.decls = tmp.decls
        st.initend = j

    def collect(self, st, scope=None):
        if st.kind == 'block':
            for x in st.items:
                self.collect(x, st)
            return
        for d in st.decls:
            d.scope = scope  # VC6: for-init lives in the enclosing block
            self.decls.append(d)
        for x in st.subs:
            # a non-block body: give it its own pseudo scope (the body stmt)
            self.collect(x, x if x.kind != 'block' else scope)

    def resolve(self):
        T = self.toks
        by = {}
        for d in self.decls:
            by.setdefault(d.name, []).append(d)
            d.uses = []
        self.unres = {}
        for k, t in enumerate(T):
            if t.k != 'id' or t.t not in by:
                continue
            if k > 0 and T[k - 1].t in ('.', '->', '::'):
                continue
            if k + 1 < len(T) and T[k + 1].t == '::':
                continue
            best = None
            for d in by[t.t]:
                if d.ntok == k:
                    best = 'self'
                    break
                if d.ntok < k and d.scope.a <= k <= d.scope.b:
                    if best is None or d.scope.a > best.scope.a or (d.scope.a == best.scope.a and d.ntok > best.ntok):
                        best = d
            if best == 'self':
                continue
            if best is None:
                self.unres.setdefault(t.t, []).append(k)
            else:
                best.uses.append(k)

    # ---------------- helpers
    def chain(self, st):
        out = []
        while st is not None:
            out.append(st)
            st = st.parent
        return out

    def owner(self, k):
        """Deepest statement containing token k."""
        st = self.body
        while True:
            nxt = None
            for x in (st.items if st.kind == 'block' else st.subs):
                if x.a <= k <= x.b:
                    nxt = x
                    break
            if nxt is None:
                return st
            st = nxt

    def top_item(self, blk, k):
        for idx, x in enumerate(blk.items):
            if x.a <= k <= x.b:
                return idx
        return None

    def linestart(self, pos):
        return self.text.rfind('\n', 0, pos) + 1

    def indent_of(self, pos):
        ls = self.linestart(pos)
        m = re.match(r'[ \t]*', self.text[ls:])
        return m.group()

    def block_indent(self, blk):
        if blk.items:
            return self.indent_of(self.toks[blk.items[0].a].s)
        return self.indent_of(self.toks[blk.a].s) + '\t'

    def is_assign_stmt(self, st, d):
        """st is `x = e;` with x the decl d and e not using d."""
        T = self.toks
        if st.kind != 'simple' or st.a not in d.uses or T[st.a + 1].t != '=':
            return False
        return not any(st.a < u <= st.b for u in d.uses)

    def assign_start(self, st, d):
        """Token where `T ` can be inserted if st starts d's value afresh: `x = e;` or `for (x = e; ...)`."""
        T = self.toks
        if self.is_assign_stmt(st, d):
            return st.a
        if st.kind == 'for' and not st.decls:
            k = st.hdr[0] + 1
            if k in d.uses and T[k + 1].t == '=' and not any(k < u <= st.initend for u in d.uses):
                return k
        return None

    def editable(self, d):
        return d.single and not d.static and d.init is None or (d.single and not d.static and d.init[0] == '=')

    def decl_text(self, d, name=None):
        return '%s %s%s%s;' % (d.typetext, d.ptr, name or d.name, d.arr)


class Edit:
    def __init__(self, fn):
        self.fn = fn
        self.reps = []   # (s, e, text)

    def rep(self, s, e, t):
        self.reps.append((s, e, t))
        return self

    def apply(self):
        fn = self.fn
        r = sorted(self.reps, key=lambda x: (x[0], x[1]))
        for a, b in zip(r, r[1:]):
            if a[1] > b[0] and not (a[0] == a[1] == b[0]):
                raise ValueError('overlap')
        out = fn.text[fn.ann:fn.s]
        pos = fn.s
        for s, e, t in r:
            out += fn.text[pos:s] + t
            pos = e
        out += fn.text[pos:fn.e]
        return out


# ------------- edit primitives
def remove_decl_type(fn, ed, d, newname=None):
    """`T x = e;` -> `x = e;`  /  `T x;` -> removed  /  for (T i = e; -> for (i = e;"""
    T = fn.toks
    st = d.stmt
    if d.forinit:
        a = st.hdr[0] + 1
        ed.rep(T[a].s, T[d.ntok].e, newname or d.name)
        return True
    if d.init is None:
        if d.arr and False:
            return False
        ls = fn.linestart(T[st.a].s)
        e = T[st.b].e
        if fn.text[ls:T[st.a].s].strip() == '' and fn.text[e:e + 1] == '\n' and \
                fn.text[e:fn.text.find('\n', e) + 1].strip() == '':
            ed.rep(ls, e + 1, '')
        else:
            ed.rep(T[st.a].s, e, '')
        return True
    if d.init[0] != '=' or d.arr:
        return False
    ed.rep(T[st.a].s, T[d.ntok].e, newname or d.name)
    return True


def insert_top(fn, ed, blk, text):
    T = fn.toks
    ind = fn.block_indent(blk)
    ed.rep(T[blk.a].e, T[blk.a].e, '\n' + ind + text)


def insert_before(fn, ed, st, text):
    T = fn.toks
    ind = fn.indent_of(T[st.a].s)
    ls = fn.linestart(T[st.a].s)
    if fn.text[ls:T[st.a].s].strip() == '':
        ed.rep(ls, ls, ind + text + '\n')
    else:
        ed.rep(T[st.a].s, T[st.a].s, text + ' ')


def rename(fn, ed, d, new):
    T = fn.toks
    for u in d.uses:
        ed.rep(T[u].s, T[u].e, new)


def lca(fn, blocks):
    chains = [list(reversed(fn.chain(b))) for b in blocks]
    best = None
    for xs in zip(*chains):
        if all(x is xs[0] for x in xs):
            if xs[0].kind == 'block':
                best = xs[0]
        else:
            break
    return best


def classy(d):
    base = d.typetext.replace('const ', '').replace('struct ', '').replace('class ', '').strip()
    if not d.ptr and not d.arr and base not in SCALAR_TYPES and base.split()[-1] not in SCALAR_TYPES:
        return ' [class]'
    return ''


def nested(x, y):
    return x.a <= y.a and y.b <= x.b or y.a <= x.a and x.b <= y.b


def uses_name_in(fn, name, blk, exclude):
    """any decl (other than exclude) named `name` whose scope overlaps blk, or unresolved use in blk."""
    for d in fn.decls:
        if d.name == name and d not in exclude and d.scope.a <= blk.b and blk.a <= d.scope.b:
            return True
    for k in fn.unres.get(name, []):
        if blk.a <= k <= blk.b:
            return True
    return False


def fresh(fn, base):
    names = {d.name for d in fn.decls} | {t.t for t in fn.toks if t.k == 'id'}
    for i in range(2, 50):
        n = '%s%d' % (base, i)
        if n not in names:
            return n


# ------------- variant generators: each yields (kind, name, desc, Edit, expect) with expect = check function
def gen_hoist(fn):
    out = []
    by = {}
    for d in fn.decls:
        if fn.editable(d):
            by.setdefault(d.name, []).append(d)
    sets = []
    for name, ds in by.items():
        if len(ds) < 2:
            continue
        # group by type, keep only scopes not nested pairwise
        bt = {}
        for d in ds:
            bt.setdefault(d.type, []).append(d)
        for ty, g in bt.items():
            if len(g) < 2:
                continue
            if any(nested(x.scope, y.scope) for i, x in enumerate(g) for y in g[i + 1:]):
                continue
            g.sort(key=lambda d: d.ntok)
            sets.append((name, name, g))
            if len(g) >= 3:
                for i in range(len(g) - 1):
                    sets.append(('%s_p%d' % (name, i), name, g[i:i + 2]))
    combos = []
    for label, name, g in sets:
        L = lca(fn, [d.scope for d in g])
        if L is None:
            continue
        targets = [('lca', L)] + ([('top', fn.body)] if L is not fn.body else [])
        for tn, tb in targets:
            if uses_name_in(fn, name, tb, g):
                continue
            ed = Edit(fn)
            ok = all(remove_decl_type(fn, ed, d) for d in g)
            if not ok:
                continue
            insert_top(fn, ed, tb, fn.decl_text(g[0]))
            out.append(('a', 'hoist_%s_%s' % (label, tn), 'hoist %s x%d (%s%s) to %s' % (
                name, len(g), g[0].type, classy(g[0]), tn), ed, None))
            if label == name:
                combos.append((tn, name, g, tb))
    for tn in ('lca', 'top'):
        cs = [c for c in combos if c[0] == tn]
        if len(cs) > 1:
            ed = Edit(fn)
            for _, name, g, tb in cs:
                for d in g:
                    remove_decl_type(fn, ed, d)
                insert_top(fn, ed, tb, fn.decl_text(g[0]))
            out.append(('a', 'hoistall_%s' % tn, 'hoist all twin sets (%s) to %s' % (
                ','.join(c[1] for c in cs), tn), ed, None))
    return out


def switch_skip(fn, blk, k):
    """True when a declaration with an initialiser at token k of block blk would be jumped over by a later case
    label (C2360): blk is a switch body and a label follows k."""
    if blk.kind != 'block' or blk.parent is None or blk.parent.kind != 'switch':
        return False
    return any(x.kind == 'label' and x.a > k for x in blk.items)


def regions_in(fn, d, st):
    """Blocks inside st (st itself included when it is a block) each of which starts its uses of d with a top-level
    `x = e;` and holds all uses of d in st between them. Returns [(C, assignstmt)] or None."""
    us = [u for u in d.uses if st.a <= u <= st.b]
    if not us:
        return []
    if st.kind == 'block':
        items = [it for it in st.items if any(it.a <= u <= it.b for u in us)]
        k = fn.assign_start(items[0], d)
        if k is not None and not switch_skip(fn, st, k):
            return [(st, k)]
        out = []
        for it in items:
            r = regions_in(fn, d, it)
            if r is None:
                return None
            out += r
        return out
    if st.kind in ('if', 'for', 'while', 'do', 'switch'):
        if any(st.hdr[0] <= u <= st.hdr[1] for u in us):
            return None
        out = []
        for sb in st.subs:
            if not any(sb.a <= u <= sb.b for u in us):
                continue
            if sb.kind == 'simple':
                return None
            r = regions_in(fn, d, sb)
            if r is None:
                return None
            out += r
        return out
    return None


def segments(fn, d):
    """Split d's uses by the top-level statements of its scope block: list of (item index, kind, info).
    kind 'top' = the item is `x = e;`; 'child' = compound item whose uses lie in regions (regions_in) - info = the
    region list; 'decl' = the declaring statement; 'cont' = anything else (value may flow in)."""
    blk = d.scope
    if blk.kind != 'block':
        return None
    di = fn.top_item(blk, d.ntok)
    by_item = {}
    for u in d.uses:
        i = fn.top_item(blk, u)
        if i is None:
            return None
        by_item.setdefault(i, []).append(u)
    segs = []
    for i in sorted(by_item):
        it = blk.items[i]
        if i == di:
            segs.append((i, 'decl', None))
            continue
        k = fn.assign_start(it, d)
        if k is not None:
            segs.append((i, 'top' if not switch_skip(fn, blk, k) else 'cont', [(blk, k)]))
            continue
        if it.kind != 'simple':
            r = regions_in(fn, d, it)
            if r:
                segs.append((i, 'child', r))
                continue
        segs.append((i, 'cont', None))
    return segs


def gen_split(fn):
    out = []
    splits = []
    T = fn.toks
    for d in fn.decls:
        if not fn.editable(d) or d.forinit or d.arr or not d.uses:
            continue
        initcall = d.init is not None and any(T[k].t == '(' and T[k - 1].k == 'id'
                                              for k in range(d.init[1], d.init[2] + 1))
        segs = segments(fn, d)
        if not segs:
            continue
        kinds = [s[1] for s in segs]
        if all(k == 'child' for k in kinds) and not initcall:
            ed = Edit(fn)
            if d.init is None:
                remove_decl_type(fn, ed, d)
            else:
                ed.rep(T[d.stmt.a].s, T[d.stmt.b].e, '')
            n = 0
            for i, k, regs in segs:
                for C, k0 in regs:
                    ed.rep(T[k0].s, T[k0].s, '%s %s' % (d.typetext, d.ptr))
                    n += 1
            nm = 'split' if n > 1 else 'sink'
            out.append(('b', '%s_%s' % (nm, d.name), '%s %s into %d block(s)' % (nm, d.name, n), ed, None))
            if nm == 'split':
                splits.append(ed.reps)
        for si in range(1, len(segs)):
            i, k, regs = segs[si]
            if k not in ('top', 'child'):
                continue
            end = len(segs)
            for sj in range(si + 1, len(segs)):
                if segs[sj][1] in ('top', 'child'):
                    end = sj
                    break
            items = {segs[sj][0] for sj in range(si, end)}
            if k == 'child' and end > si + 1:
                continue
            nn = fresh(fn, d.name)
            ed = Edit(fn)
            for u in d.uses:
                if fn.top_item(d.scope, u) in items:
                    ed.rep(T[u].s, T[u].e, nn)
            for C, k0 in regs:
                ed.rep(T[k0].s, T[k0].s, '%s %s' % (d.typetext, d.ptr))
            out.append(('b', 'unreuse_%s_%d' % (d.name, si), 'segment %d of %s (%s) -> own variable %s' % (
                si, d.name, k, nn), ed, None))
    if len(splits) > 1:
        ed = Edit(fn)
        for r in splits:
            ed.reps += r
        out.append(('b', 'splitall', 'all %d splits together' % len(splits), ed, None))
    return out


def gen_move(fn):
    out = []
    T = fn.toks
    names = {}
    for d in fn.decls:
        names.setdefault(d.name, []).append(d)
    for d in fn.decls:
        if not fn.editable(d) or d.arr and d.init is not None:
            continue
        uniq = len(names[d.name]) == 1 and not fn.unres.get(d.name)
        at_top = d.scope is fn.body and (fn.top_item(fn.body, d.ntok) == 0 or all(
            x.kind == 'decl' for x in fn.body.items[:fn.top_item(fn.body, d.ntok)]))
        # decltop
        if uniq and d.scope is not fn.body:
            ed = Edit(fn)
            if remove_decl_type(fn, ed, d):
                insert_top(fn, ed, fn.body, fn.decl_text(d))
                out.append(('c', 'decltop_%s' % d.name, 'declaration of %s to function top%s%s' % (
                    d.name, classy(d), ' [array]' if d.arr else ''),
                            ed, None))
        # initsplit
        if d.init is not None and d.init[0] == '=' and not d.forinit:
            ed = Edit(fn)
            st = d.stmt
            ed.rep(T[st.a].s, T[d.ntok].e, d.name)
            insert_before(fn, ed, st, fn.decl_text(d))
            out.append(('c', 'initsplit_%s' % d.name, '%s: T x = e; -> T x; x = e;' % d.name, ed, None))
        # declfirst
        if d.init is None and not d.forinit and d.uses and d.scope.kind == 'block':
            u0 = min(d.uses)
            i = fn.top_item(d.scope, u0)
            if i is not None:
                it = d.scope.items[i]
                if switch_skip(fn, d.scope, it.a):
                    pass
                elif fn.is_assign_stmt(it, d):
                    ed = Edit(fn)
                    remove_decl_type(fn, ed, d)
                    ed.rep(T[it.a].s, T[it.a].s, '%s %s' % (d.typetext, d.ptr))
                    out.append(('c', 'declfirst_%s' % d.name, '%s: T x; .. x = e; -> T x = e;' % d.name, ed, None))
                elif it.kind == 'for' and T[it.hdr[0] + 1].t == d.name and T[it.hdr[0] + 2].t == '=' and \
                        not it.decls:
                    ed = Edit(fn)
                    remove_decl_type(fn, ed, d)
                    ed.rep(T[it.hdr[0] + 1].s, T[it.hdr[0] + 1].s, '%s %s' % (d.typetext, d.ptr))
                    out.append(('c', 'forin_%s' % d.name, '%s: T i; for (i = ..) -> for (T i = ..)' % d.name, ed, None))
        # forout
        if d.forinit and d.single:
            ed = Edit(fn)
            remove_decl_type(fn, ed, d)
            insert_before(fn, ed, d.stmt, fn.decl_text(d))
            out.append(('c', 'forout_%s' % d.name, '%s: for (T i = ..) -> T i; for (i = ..)' % d.name, ed, None))
    return out


def loops_ok(fn, d1, d2):
    """d1's uses must not sit in a loop that also contains d2 (the next iteration would read d2's value), unless
    d1 is declared inside that loop's body (fresh each iteration)."""
    st = d2.stmt.parent
    while st is not None:
        if st.kind in ('for', 'while', 'do'):
            if any(st.a <= u <= st.b for u in d1.uses + [d1.ntok]):
                b = st.subs[0]
                if not (b.a <= d1.ntok <= b.b):
                    return False
        st = st.parent
    return True


def gen_reuse(fn, maxpairs=12):
    out = []
    T = fn.toks
    cands = []
    for d2 in fn.decls:
        if not fn.editable(d2) or d2.arr:
            continue
        for d1 in fn.decls:
            if d1 is d2 or d1.name == d2.name or d1.type != d2.type or not fn.editable(d1) or d1.arr:
                continue
            if d1.ntok >= d2.ntok:
                continue
            last1 = max(d1.uses + [d1.ntok])
            if last1 >= d2.stmt.a:
                continue
            if not loops_ok(fn, d1, d2):
                continue
            gap = d2.stmt.a - last1
            sib = 0 if not nested(d1.scope, d2.scope) else 1
            cands.append((sib, gap, d1, d2))
    cands.sort(key=lambda x: x[:2])
    cands = [c[1:] for c in cands]
    seen2 = {}
    for gap, d1, d2 in cands:
        if seen2.get(id(d2), 0) >= 2:
            continue
        if nested(d1.scope, d2.scope) and d1.scope.a <= d2.scope.a:
            # d1's scope contains d2's: rename d2 -> d1, drop d2's type. No other `d1.name` inside d2's scope.
            if uses_name_in(fn, d1.name, d2.scope, [d1]):
                continue
            ed = Edit(fn)
            if not remove_decl_type(fn, ed, d2, newname=d1.name):
                continue
            rename(fn, ed, d2, d1.name)
            if d1.forinit and d2.forinit:
                pass
            desc = 'reuse %s for %s (%s)' % (d1.name, d2.name, d1.type)
        else:
            L = lca(fn, [d1.scope, d2.scope])
            if L is None or uses_name_in(fn, d1.name, L, [d1]) or uses_name_in(fn, d2.name, L, [d2]):
                continue
            ed = Edit(fn)
            if not (remove_decl_type(fn, ed, d1) and remove_decl_type(fn, ed, d2, newname=d1.name)):
                continue
            rename(fn, ed, d2, d1.name)
            insert_top(fn, ed, L, fn.decl_text(d1))
            desc = 'reuse+hoist %s for %s (%s)' % (d1.name, d2.name, d1.type)
        seen2[id(d2)] = seen2.get(id(d2), 0) + 1
        out.append(('d', 'reuse_%s_%s' % (d1.name, d2.name), desc, ed, None))
        if len(out) >= maxpairs:
            break
    return out


def gen_scope(fn, allkinds=False):
    out = []
    T = fn.toks
    for d in fn.decls:
        if d.static or d.forinit or not d.single:
            continue
        base = d.typetext.replace('const ', '').replace('struct ', '').replace('class ', '').strip()
        structy = (d.arr or (not d.ptr and base not in SCALAR_TYPES and base.split()[-1] not in SCALAR_TYPES))
        if not structy and not allkinds:
            continue
        blk = d.scope
        if blk.kind != 'block' or not d.uses:
            continue
        i = fn.top_item(blk, d.ntok)
        j = max(fn.top_item(blk, u) for u in d.uses)
        if j is None or j >= len(blk.items) - 1:
            # also try when the block continues only with a return / nothing: skip (no-op)
            continue
        rng = blk.items[i:j + 1]
        if any(x.kind == 'label' for x in rng):
            continue
        bad = False
        for d2 in fn.decls:
            if d2.scope is blk and i <= fn.top_item(blk, d2.ntok) <= j:
                if any(fn.top_item(blk, u) > j for u in d2.uses):
                    bad = True
        if bad:
            continue
        ed = Edit(fn)
        ind = fn.indent_of(T[rng[0].a].s)
        ls = fn.linestart(T[rng[0].a].s)
        ed.rep(ls, ls, ind + '{\n')
        e = T[rng[-1].b].e
        ed.rep(e, e, '\n' + ind + '}')
        out.append(('e', 'scope_%s' % d.name, '{ } from %s (%s) to its last use (items %d..%d of %d)' % (
            d.name, d.type, i, j, len(blk.items)), ed, None))
    return out


GENS = {'a': gen_hoist, 'b': gen_split, 'c': gen_move, 'd': gen_reuse, 'e': gen_scope}


def check_variant(fn, newtext, orig_unit_text):
    """Re-parse the variant: it must parse and keep the same set of unresolved identifier names."""
    t2 = orig_unit_text[:fn.ann] + newtext + orig_unit_text[fn.e:]
    try:
        f2 = Fn(t2, fn.addr)
    except Exception as ex:  # noqa
        return 'reparse failed: %s' % ex
    if set(f2.unres) - set(fn.unres):
        return 'new unresolved: %s' % ','.join(sorted(set(f2.unres) - set(fn.unres)))
    return None


EDS = {}


def variants(addr, kinds='abcde', srcfile=None):
    unit, path = find_unit(addr, srcfile)
    text = open(path, encoding='latin-1').read()
    fn = Fn(text, addr)
    fn.eds = {}                      # variant name -> Edit (per function: EDS is shared between threads)
    old = text[fn.ann:fn.e]
    out = []
    names = set()
    for k in kinds:
        for kind, name, desc, ed, _ in GENS[k](fn):
            try:
                new = ed.apply()
            except ValueError as ex:
                continue
            if new == old:
                continue
            why = check_variant(fn, new, text)
            if why:
                continue
            name = re.sub(r'\W', '_', name)[:60]
            while name in names:
                name += '_'
            names.add(name)
            out.append((kind, name, desc, new))
            EDS[name] = ed
            fn.eds[name] = ed
    return unit, path, fn, old, out


def find_unit(addr, srcfile=None):
    if srcfile:
        return os.path.basename(srcfile), srcfile
    pat = re.compile(r'//\s*(?:FUNCTION|STUB):\s*LEGORACERS2\s+0x0*%x\b' % addr, re.I)
    for n in sorted(os.listdir(SRC)):
        if n.endswith('.cpp'):
            p = os.path.join(SRC, n)
            if pat.search(open(p, encoding='latin-1').read()):
                return n, p
    raise ValueError('0x%x not found' % addr)


SCORE = re.compile(r'^(\S+)\s+0x([0-9a-f]+)\s+([\d.]+)%')


def run_fscore(addr, spec, names, fjobs, others=False, srcfile=None, _retry=True):
    r = _run_fscore(addr, spec, names, fjobs, others, srcfile)
    if _retry and not r[0] and ('REFUSING' in r[2] or 'PermissionError' in r[2]):
        # the shared fscore snapshot caught a half-finished build (the lead's cmp.sh): refresh once and retry
        subprocess.run([sys.executable, os.path.join(WT, 'tools', 'fscore.py'), '0x%x' % addr, '--fresh-snapshot'],
                       cwd=WT, capture_output=True, text=True, timeout=1800)
        r = _run_fscore(addr, spec, names, fjobs, others, srcfile)
    return r


def _run_fscore(addr, spec, names, fjobs, others=False, srcfile=None):
    cmd = [sys.executable, os.path.join(WT, 'tools', 'fscore.py'), '0x%x' % addr, '--variant', spec] + names + [
        '--jobs', str(fjobs)]
    if others:
        cmd.append('--others')
    if srcfile:
        cmd += ['--src', srcfile]
    try:
        p = subprocess.run(cmd, cwd=WT, capture_output=True, text=True, timeout=1800)
    except subprocess.TimeoutExpired:
        return {}, {}, 'timeout'
    res, oth, cur = {}, {}, None
    for l in p.stdout.splitlines():
        m = SCORE.match(l)
        if m:
            cur = m.group(1)
            res[cur] = float(m.group(3))
        elif 'COMPILE FAILED' in l:
            cur = l.split()[0]
            res[cur] = None
        elif l.strip().startswith('others changed:') and cur:
            oth[cur] = l.split(':', 1)[1].strip()
    err = '' if res else ((' REFUSING ' if 'REFUSING' in p.stdout else '') + p.stdout[-400:] + p.stderr[-400:])
    tm = [l for l in p.stderr.splitlines() if l.startswith('[fscore]')]
    return res, oth, err + (' ' + ' '.join(tm) if tm and os.environ.get('SCOPESWEEP_TIMING') else '')


def combos(fn, vs, res, base, k):
    """depth 2: the k best gaining variants of one function combined two (and three) at a time"""
    import itertools
    gain = sorted([(res[n], n) for _, n, _, _ in vs if res.get(n) is not None and res[n] > base + 1e-6], reverse=True)
    names = [n for _, n in gain[:k]]
    out, seen = [], {v[3] for v in vs}      # a combo equal to a single variant's text is not a new variant
    for r in (2, 3):
        for c in itertools.combinations(names, r):
            ed = Edit(fn)
            for n in c:
                for x in fn.eds[n].reps:
                    if x not in ed.reps:
                        ed.reps.append(x)
            try:
                new = ed.apply()
            except ValueError:
                continue
            if new in seen or check_variant(fn, new, fn.text):
                continue
            seen.add(new)
            out.append(('combo', 'cmb%d_%d' % (r, len(out)), ' + '.join(c), new))
    return out


def sweep(addr, a, lock):
    try:
        unit, path, fn, old, vs = variants(addr, a.kinds, a.src)
    except Exception as ex:  # noqa
        return ['0x%x\t?\t\tERR\t\t\t\t\tparse: %s' % (addr, str(ex)[:80])], 'parse error %s' % ex
    sk = tuple(x for x in a.skip.split(',') if x)
    if sk:
        vs = [v for v in vs if not v[1].startswith(sk)]
    if a.desc:
        vs = [v for v in vs if re.search(a.desc, v[2])]
    on = tuple(x for x in a.only.split(',') if x)
    if on:
        vs = [v for v in vs if v[1].startswith(on)]
    if a.max and len(vs) > a.max:
        vs = vs[:a.max]
    if not vs:
        return ['0x%x\t%s\t\t-\t(none)\t\t\t\t' % (addr, unit)], '0x%x %s: no variants' % (addr, unit)
    sd = os.path.join(HERE, 'specs', os.path.splitext(os.path.basename(a.out))[0] if a.out else 'tmp')
    os.makedirs(sd, exist_ok=True)
    spec = os.path.join(sd, '0x%x.py' % addr)
    with open(spec, 'w', encoding='latin-1') as f:
        f.write('# scopesweep variants of 0x%x (%s)\nVARIANTS = {\n' % (addr, unit))
        for kind, name, desc, new in vs:
            f.write('    # [%s] %s\n    %r: [(%r, %r)],\n' % (kind, desc, name, old, new))
        f.write('}\n')
    res, _, err = run_fscore(addr, spec, [], a.fjobs, srcfile=a.src)
    base = res.get('base')
    if base is None:
        return [], '0x%x %s: NO BASE SCORE (not written; rerun) %s' % (addr, unit, err.strip().replace('\n', ' | ')[-400:])
    hits = [n for k, n, d, _ in vs if res.get(n) is not None and base is not None and res[n] > base + 1e-6]
    oth = {}
    if hits:
        _, oth, _ = run_fscore(addr, spec, hits, a.fjobs, others=True, srcfile=a.src)
    if getattr(a, 'depth2', 0) and base is not None:
        cv = combos(fn, vs, res, base, a.depth2)
        if cv:
            spec2 = spec[:-3] + '_c.py'
            with open(spec2, 'w', encoding='latin-1') as f:
                f.write('# scopesweep depth-2 combos of 0x%x (%s)\nVARIANTS = {\n' % (addr, unit))
                for kind, name, desc, new in cv:
                    f.write('    # [%s] %s\n    %r: [(%r, %r)],\n' % (kind, desc, name, old, new))
                f.write('}\n')
            r2, _, _ = run_fscore(addr, spec2, [], a.fjobs, srcfile=a.src)
            h2 = [n for _, n, _, _ in cv if r2.get(n) is not None and r2[n] > base + 1e-6]
            o2 = run_fscore(addr, spec2, h2, a.fjobs, others=True, srcfile=a.src)[1] if h2 else {}
            res.update(r2)
            oth.update(o2)
            hits += h2
            vs = vs + cv
    rows = []
    for kind, name, desc, new in vs:
        s = res.get(name)
        rows.append('0x%x\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s' % (
            addr, unit, '' if base is None else '%.2f' % base, kind, name,
            'FAIL' if s is None else '%.2f' % s, '' if s is None or base is None else '%+.2f' % (s - base),
            oth.get(name, '' if name not in hits else '(none)'), desc))
    best = max([(res.get(n) or 0, n) for _, n, _, _ in vs])
    summ = '0x%x %-22s base %s: %d variants, %d fail, %d up, best %s %.2f%s' % (
        addr, unit, base, len(vs), sum(1 for _, n, _, _ in vs if res.get(n) is None), len(hits), best[1], best[0],
        (' ERR ' + err.strip().replace('\n', ' | ')[-200:]) if err else '')
    return rows, summ


def selftest(a):
    """0x4d8950 displaytexture: the pre-fix copy (b7d6c1d2 reverted, rebuilt from git) has stepX / stepY / y declared
    in both bpp branches; the fix declares them once at function scope (deep1 LS23). Kind a + depth 2 must find 100."""
    import shutil
    sys.path.insert(0, TOOLDIR)
    import ilgens as G
    d = os.path.join(HERE, 'selftest_%d' % os.getpid())
    pre, ok, bad = G.write_prefix('b7d6c1d2', 'displaytexture.cpp', d, near='LEGORACERS2 0x4d8950')
    print('pre-fix copy %s (%d hunks reverted, %d failed)' % (pre, ok, bad))
    a.src, a.kinds, a.out, a.depth2 = pre, 'a', os.path.join(d, 'self.tsv'), max(a.depth2, 3)
    a.skip = a.only = a.desc = ''
    a.max = 0
    rows, summ = sweep(0x4d8950, a, None)
    print(summ)
    hit = []
    for r in rows:
        f = r.split('\t')
        if len(f) > 5 and f[5] not in ('FAIL', '') and float(f[5]) >= 99.995:
            hit.append(r)
            print('  100: %s %s (%s) others %s' % (f[3], f[4], f[8], f[7] or '-'))
    base = float(rows[0].split('\t')[2]) if rows and rows[0].split('\t')[2] else 100.0
    good = bool(hit) and ok >= 1 and bad == 0 and base < 99.995     # not vacuous: the revert applied, base below 100
    print('SELFTEST', 'PASS' if good else 'FAIL (revert %d/%d, base %.2f)' % (ok, bad, base))
    if good:
        shutil.rmtree(d, ignore_errors=True)
    return 0 if good else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--list')
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--fjobs', type=int, default=4)
    ap.add_argument('--out')
    ap.add_argument('--kinds', default='abcde')
    ap.add_argument('--max', type=int, default=0)
    ap.add_argument('--dry', action='store_true')
    ap.add_argument('--show')
    ap.add_argument('--desc', default='', help='regex: keep only variants whose description matches')
    ap.add_argument('--only', default='', help='comma list of variant-name prefixes to keep')
    ap.add_argument('--skip', default='', help='comma list of variant-name prefixes to drop (e.g. initsplit,decltop)')
    ap.add_argument('--src', help='score this copy of the unit (its file name must be the unit name)')
    ap.add_argument('--budget', type=float, default=0, metavar='SEC',
                    help='start no new function after SEC seconds (in-flight ones finish; rerun to resume)')
    ap.add_argument('--depth2', type=int, default=0, metavar='K',
                    help='also combine the K best gaining variants of each function 2 and 3 at a time (kind combo)')
    ap.add_argument('--selftest', action='store_true',
                    help='rebuild 0x4d8950 before b7d6c1d2 from git; the hoists of stepX/stepY/y must reach 100')
    a = ap.parse_args()
    a.kinds = a.kinds.replace(',', '')
    if a.selftest:
        return selftest(a)
    addrs = [int(x, 16) for x in a.addrs]
    if a.list:
        for l in open(a.list):
            l = l.split('#')[0].strip()
            if l:
                addrs.append(int(l.split()[0], 16))
    if a.dry or a.show:
        for ad in addrs:
            try:
                unit, path, fn, old, vs = variants(ad, a.kinds, a.src)
            except Exception as ex:  # noqa
                print('0x%x: %s' % (ad, ex))
                continue
            print('0x%x %s: %d variants' % (ad, unit, len(vs)))
            for kind, name, desc, new in vs:
                if a.show and name != a.show:
                    continue
                print('  [%s] %-32s %s' % (kind, name, desc))
                if a.show:
                    print(new)
        return
    import threading
    lock = threading.Lock()
    fo = open(a.out, 'a', encoding='utf-8') if a.out else None
    if fo and fo.tell() == 0:
        fo.write('addr\tunit\tbase\tkind\tvariant\tscore\tdelta\tothers\tdesc\n')

    import time
    t0 = time.time()
    skipped = []

    def one(ad):
        if a.budget and time.time() - t0 > a.budget:
            skipped.append(ad)      # not written: a rerun of the same command continues here
            return
        rows, summ = sweep(ad, a, lock)
        with lock:
            print(summ, flush=True)
            if fo and rows:
                fo.write('\n'.join(rows) + '\n')
                fo.flush()
    if a.out and os.path.exists(a.out):
        done = {l.split('	')[0] for l in open(a.out, encoding='utf-8')}
        addrs = [ad for ad in addrs if '0x%x' % ad not in done]
    with ThreadPoolExecutor(max(1, a.jobs)) as ex:
        list(ex.map(one, addrs))
    if fo:
        fo.close()
    if skipped:
        print('BUDGET reached after %.0f s: %d functions left; rerun the same command to continue' % (
            time.time() - t0, len(skipped)))


if __name__ == '__main__':
    sys.exit(main())
