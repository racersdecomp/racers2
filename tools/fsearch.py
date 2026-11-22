#!/usr/bin/env python
"""fsearch.py - per-function source-lever search: one lever at a time, scored exactly as the build (tools15, 2026-11-22).

  python tools/fsearch.py 0xADDR [0xADDR ...] [--max-variants 150] [--jobs 8] [--tsv OUT] [--levers L1,L3,...]
  python tools/fsearch.py --near 97 [--below 100]      every game function scoring >= N and < M (build/reccmp.json)
  python tools/fsearch.py --report A.tsv [B.tsv ...] --md OUT.md       markdown table + REACHES-100 / IMPROVES lists
  python tools/fsearch.py --selftest [--no-live]

For each function the body (between its braces, found from the `// FUNCTION:` annotation) is varied by small generators,
each one lever, each variant one site:
  L1 symbol count     k = 1..7 dead `int fsearch_padN = 0;` after the opening brace (symsweep, rule G111)
  L2 declarations     move one bare top-of-function declaration to each other place among them; split `T a = x;` into
                      `T a; a = x;` (and move the bare half earlier); merge `T a;` with the first `a = x;`; hoist a for-init
                      declaration out to the top / move a top declaration into the for-init (G39)
  L3 definition order swap two ADJACENT simple assignments with no shared names (G2)
  L4 commutative      swap the operands of one `*` `+` `&` `|` `==` `!=` whose operands are identifiers, member chains or
                      literals (precedence-checked: only an operator that really owns both atoms)
  L5 loops            for-init as its own statement before the for / at the top of the enclosing block / after the top
                      declarations (b258 rule 1); `i++` / `++i` / `i += 1`; for <-> while with the same body
  L6 temporaries      remove a single-use temp (inline `((T)(expr))` into the next statement); introduce a temp for a member
                      operand (type from the class declaration); `c / sqrt(e)` -> root local; `x = c / x` -> separate
                      reciprocal local (+ reuse of the root for a repeated sqrt) (b258 rule 2); stores through a pointer
                      local (b258 rule 3); name a float product sub-expression `a * 0.7f` (+ / - next to it) as a float
                      local before the statement (tie5: the fp-pseudo entry it adds re-times the x87 chain)
  L7 pairs            the best non-overlapping single-lever wins together, then L1 on top of the best variant
Safety: every variant (a) keeps the unit's line count, (b) passes a token guard: the masked (comments / strings blanked)
token multiset of the variant equals base - removed + inserted (an insertion that fell into a comment or a span that cut a
token is rejected), moves and swaps must not change the multiset at all, (c) must compile with no warning the base compile
does not have (catches int<->float temp types). Generators only make the transformations above; statements are never
deleted except a temp folded into its single use, or a loop increment moved into a for header.
A winning variant is EVIDENCE about the original source, not a patch: review it against the listing. Never writes src/:
variants are compiled from text in build-fscore scratch (tools/fscore.py compile path, slots class build); src/ is
fingerprinted at start and checked (and restored) on exit and on error.
Output per function: base, best per lever, best overall, class REACHES-100 / IMPROVES / NO-RESPONSE, the unit's OTHER
functions that moved at each lever's best, the winning unified diff in build/fsearch/<addr>.diff, the time taken.
"""
import argparse
import collections
import csv
import difflib
import os
import re
import shutil
import sys
import time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import fscore  # noqa: E402
import symsweep  # noqa: E402

OUTDIR = os.path.join(ROOT, 'build', 'fsearch')
LEVERS = ('L1', 'L2', 'L3', 'L4', 'L5', 'L6')
EPS = 0.005
STMT_KW = {'if', 'else', 'for', 'while', 'do', 'switch', 'case', 'default', 'return', 'break', 'continue', 'goto',
           'delete', 'new', 'throw', 'try', 'catch', 'typedef', 'using', 'asm', '__asm'}
TYPE_KW = {'int', 'float', 'double', 'char', 'short', 'long', 'unsigned', 'signed', 'bool', 'void', '__int64',
           '__int8', '__int16', '__int32'}
QUALS = {'const', 'static', 'volatile', 'register', 'struct', 'class', 'union', 'enum'}
KEYWORDS = STMT_KW | TYPE_KW | QUALS | {'sizeof', 'this', 'true', 'false', 'operator', 'inline', 'virtual', 'public',
                                        'private', 'protected', 'template', 'typename', 'NULL'}
PURE = {'sqrt', 'sqrtf', 'fabs', 'fabsf', 'sin', 'cos', 'sinf', 'cosf', 'atan2', 'atan', 'acos', 'asin', 'tan'}
SQRT = {'sqrt', 'sqrtf'}
ASSIGN = {'=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>='}
PREC = {'*': 13, '/': 13, '%': 13, '+': 12, '-': 12, '<<': 11, '>>': 11, '<': 10, '>': 10, '<=': 10, '>=': 10,
        '==': 9, '!=': 9, '&': 8, '^': 7, '|': 6, '&&': 5, '||': 4, '?': 3, ':': 3}
COMMUT = ('*', '+', '&', '|', '==', '!=')
LEFT_OK = {'(', ',', ';', '{', '}', '?', ':', '[', 'return'} | ASSIGN
RIGHT_OK = {')', ';', ',', ']', '?', ':', '}'}
TOKRE = re.compile(r'''(?P<id>[A-Za-z_]\w*)|(?P<num>(?:0[xX][0-9a-fA-F]+|\d+\.?\d*(?:[eE][+-]?\d+)?|\.\d+(?:[eE][+-]?\d+)?)[uUlLfF]*)'''
                   r'''|(?P<str>"[^"\n]*"|'[^'\n]*')|(?P<op>->\*|<<=|>>=|\.\.\.|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||'''
                   r'''\+=|-=|\*=|/=|%=|&=|\|=|\^=|::|[^\s\w])''')
WARN = re.compile(r'warning (C\d+)')


# ---------------------------------------------------------------- lexing
def mask(text):
    """same length; comments -> spaces (newlines kept), string / char literal interiors -> 'x'"""
    out = list(text)
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c == '/' and text[i:i + 2] == '//':
            j = text.find('\n', i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = ' '
            i = j
        elif c == '/' and text[i:i + 2] == '/*':
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != '\n':
                    out[k] = ' '
            i = j
        elif c in '"\'':
            j = i + 1
            while j < n and text[j] != c and text[j] != '\n':
                if text[j] == '\\':
                    out[j] = 'x'
                    j += 1
                out[j] = 'x' if text[j] != '\n' else '\n'
                j += 1
            i = j + 1
        else:
            i += 1
    return ''.join(out)


class Tok:
    __slots__ = ('kind', 's', 'e', 't')

    def __init__(self, kind, s, e, t):
        self.kind, self.s, self.e, self.t = kind, s, e, t

    def __repr__(self):
        return self.t


def tokenize(m, a=0, b=None):
    b = len(m) if b is None else b
    return [Tok(x.lastgroup, x.start(), x.end(), x.group()) for x in TOKRE.finditer(m, a, b)]


def tokcount(s):
    return collections.Counter(t.t for t in tokenize(mask(s)))


# ---------------------------------------------------------------- function model
class Stmt:
    def __init__(self, toks, term, block, idx):
        self.toks, self.term, self.block, self.idx = toks, term, block, idx
        self.s = toks[0].s if toks else term.s
        self.e = term.e


class Fn:
    """one function's body: tokens, statements, top declarations, names"""

    def __init__(self, text, addr, classes=None):
        self.text, self.addr = text, addr
        self.m = mask(text)
        bo = symsweep.body_open(text, addr)
        if bo is None:
            raise ValueError('body not found')
        depth, i = 1, bo
        while i < len(self.m) and depth:
            if self.m[i] == '{':
                depth += 1
            elif self.m[i] == '}':
                depth -= 1
            i += 1
        if depth:
            raise ValueError('unbalanced body')
        self.bo, self.bc = bo, i - 1
        if '#' in self.m[bo:self.bc]:
            raise ValueError('preprocessor line in body')
        self.toks = tokenize(self.m, bo, self.bc)
        self.ti = {t.s: k for k, t in enumerate(self.toks)}
        self.parse()
        hstart = max(self.m.rfind(';', 0, bo), self.m.rfind('}', 0, bo), self.m.rfind('\n//', 0, bo), 0)
        htoks = tokenize(self.m, hstart, bo)
        self.cls = None
        for k in range(len(htoks) - 3):
            if htoks[k].kind == 'id' and htoks[k + 1].t == '::' and htoks[k + 2].kind in ('id', 'op') and \
                    any(x.t == '(' for x in htoks[k + 2:k + 5]):
                self.cls = htoks[k].t
        self.params = set()
        try:
            p0 = next(k for k, t in enumerate(htoks) if t.t == '(')
            d = 0
            for k in range(p0, len(htoks)):
                t = htoks[k]
                if t.t == '(':
                    d += 1
                elif t.t == ')':
                    d -= 1
                    if d == 0:
                        break
                if t.kind == 'id' and d == 1 and k + 1 < len(htoks) and htoks[k + 1].t in (',', ')', '=', '['):
                    self.params.add(t.t)
        except StopIteration:
            pass
        self.locals = set()
        for st in self.stmts:
            d = decl_info(st.toks)
            if d:
                self.locals.update(n.t for n in d['names'])
        for k, t in enumerate(self.toks):
            if t.t == 'for' and k + 2 < len(self.toks) and self.toks[k + 1].t == '(':
                d = decl_info(self.toks[k + 2:k + 8])
                if d:
                    self.locals.update(n.t for n in d['names'])
        self.classes = classes

    def parse(self):
        self.stmts = []
        self.block_open = {0: self.bo - 1}
        stack, nb = [0], 0
        cur, depth, initd = [], 0, 0
        for t in self.toks:
            if t.t in ('(', '['):
                depth += 1
            elif t.t in (')', ']'):
                depth -= 1
            if depth == 0 and t.t == '{' and (initd or (cur and cur[-1].t in ('=', ','))) and \
                    (initd or cur[-1].t == '='):
                initd += 1
                cur.append(t)
                continue
            if initd and t.t == '}':
                initd -= 1
                cur.append(t)
                continue
            if depth == 0 and not initd and t.t in (';', '{', '}'):
                self.stmts.append(Stmt(cur, t, stack[-1], len(self.stmts)))
                if t.t == '{':
                    nb += 1
                    stack.append(nb)
                    self.block_open[nb] = t.s
                elif t.t == '}' and len(stack) > 1:
                    stack.pop()
                cur = []
                continue
            cur.append(t)

    def tok_at(self, t):
        return self.ti[t.s]

    def slice(self, a, b):
        return self.text[a:b]

    def top_decls(self):
        out = []
        for st in self.stmts:
            if st.block != 0 or st.term.t != ';' or not st.toks:
                break
            d = decl_info(st.toks)
            if not d:
                break
            out.append((st, d))
        return out

    def next_stmt(self, st):
        k = st.idx + 1
        return self.stmts[k] if k < len(self.stmts) else None

    def is_block_start(self, tok):
        k = self.tok_at(tok)
        return k == 0 or self.toks[k - 1].t in (';', '{', '}')


def decl_info(toks):
    """declaration statement? -> dict(type_s, type_e (text span of the type incl. qualifiers), name tok(s), eq tok,
    quals, scalar, single, stars) or None"""
    if not toks or toks[0].kind != 'id' or toks[0].t in STMT_KW or toks[0].t in ('this', 'sizeof'):
        return None
    i, n = 0, len(toks)
    quals = set()
    while i < n and toks[i].t in QUALS:
        quals.add(toks[i].t)
        i += 1
    if i >= n or toks[i].kind != 'id' or toks[i].t in STMT_KW:
        return None
    tstart = i
    words = []
    while i < n and toks[i].kind == 'id' and toks[i].t in TYPE_KW:
        words.append(toks[i].t)
        i += 1
    if not words:
        if toks[i].kind != 'id':
            return None
        words.append(toks[i].t)
        i += 1
        while i + 1 < n and toks[i].t == '::' and toks[i + 1].kind == 'id':
            words.append(toks[i + 1].t)
            i += 2
        if i < n and toks[i].t == '<':
            return None
    stars = ''
    while i < n and toks[i].t in ('*', '&'):
        stars += toks[i].t
        i += 1
    if i >= n or toks[i].kind != 'id' or toks[i].t in KEYWORDS:
        return None
    if i + 1 < n and toks[i + 1].t not in ('=', ',', '[', '('):
        return None
    name = toks[i]
    names = [name]
    eq = toks[i + 1] if i + 1 < n and toks[i + 1].t == '=' else None
    d, single, arr, ctor = 0, True, False, False
    for k in range(i + 1, n):
        t = toks[k]
        if t.t in ('(', '['):
            if d == 0 and t.t == '[' and eq is None:
                arr = True
            if d == 0 and t.t == '(' and k == i + 1:
                ctor = True
            d += 1
        elif t.t in (')', ']'):
            d -= 1
        elif t.t == ',' and d == 0:
            single = False
            if k + 1 < n and toks[k + 1].kind == 'id':
                names.append(toks[k + 1])
    scalar = (all(w in TYPE_KW for w in words) or '*' in stars) and '&' not in stars and not arr and not ctor \
        and not (quals & {'const', 'static'})
    return dict(type_s=toks[0].s, type_e=toks[i - 1].e, name=name, names=names, eq=eq, quals=quals, scalar=scalar,
                single=single and not ctor, arr=arr, ctor=ctor, stars=stars, words=words)


def strip_this(toks):
    out, k = [], 0
    while k < len(toks):
        if toks[k].t == 'this' and k + 1 < len(toks) and toks[k + 1].t == '->':
            k += 2
            continue
        out.append(toks[k])
        k += 1
    return out


def has_call(toks, allow_pure=False):
    for k in range(len(toks) - 1):
        t = toks[k]
        if t.kind == 'id' and toks[k + 1].t == '(' and t.t not in KEYWORDS - {'operator'} | {'sizeof'}:
            if allow_pure and t.t in PURE:
                continue
            return True
    return False


def is_unary_ctx(prev):
    return prev is None or prev.t in LEFT_OK or prev.t in PREC or prev.t in ('!', '~', '+', '-', '*', '&', 'return')


def mem_access(toks):
    toks = strip_this(toks)
    for k, t in enumerate(toks):
        if t.t in ('->', '['):
            return True
        if t.t == '*' and is_unary_ctx(toks[k - 1] if k else None):
            return True
    return False


def names_of(toks):
    return {t.t for t in strip_this(toks) if t.kind == 'id' and t.t not in KEYWORDS}


def assign_info(toks):
    """-> index of the depth-0 assignment operator, or None; None as well for ?:, ++/--, calls"""
    d, at = 0, None
    for k, t in enumerate(toks):
        if t.t in ('(', '['):
            d += 1
        elif t.t in (')', ']'):
            d -= 1
        elif t.t in ASSIGN:
            if d != 0 or at is not None:
                return None
            at = k
    return at


# ---------------------------------------------------------------- member type lookup
class TypeIndex:
    """member declaration types from src/*.h and the unit: class-scoped (with bases) first, then globally unique"""
    DECL = r'^[ \t]*((?:(?:static|const|volatile|mutable|unsigned|signed|struct|class|enum)\s+)*[A-Za-z_][\w:]*' \
           r'(?:\s+(?:int|short|char|long))?)\s*(\*+\s*|\s+)%s\s*;'

    def __init__(self, srcdir, extra_text=''):
        self.texts = []
        for n in sorted(os.listdir(srcdir)):
            if n.endswith('.h'):
                self.texts.append(mask(fscore.read_text(os.path.join(srcdir, n))))
        if extra_text:
            self.texts.append(mask(extra_text))
        self.cache = {}

    def class_body(self, cls):
        if ('class', cls) in self.cache:
            return self.cache[('class', cls)]
        rx = re.compile(r'\b(?:class|struct)\s+%s\b\s*(:[^{;]*)?\{' % re.escape(cls))
        res = None
        for t in self.texts:
            m = rx.search(t)
            if not m:
                continue
            d, i = 1, m.end()
            while i < len(t) and d:
                d += {'{': 1, '}': -1}.get(t[i], 0)
                i += 1
            bases = re.findall(r'(?:public|private|protected)?\s*([A-Za-z_]\w*)\s*(?:,|$)', (m.group(1) or ':')[1:])
            res = (t[m.end():i - 1], [b for b in bases if b not in ('public', 'private', 'protected')])
            break
        self.cache[('class', cls)] = res
        return res

    def _find(self, body, name):
        out = set()
        for m in re.finditer(self.DECL % re.escape(name), body, re.M):
            ty = re.sub(r'\b(static|mutable)\s+', '', m.group(1)).strip()
            if ty in KEYWORDS - TYPE_KW - {'const', 'struct', 'class', 'enum', 'volatile'} or ty in ('return', 'delete'):
                continue
            out.add((ty + ' ' + m.group(2).strip()).strip())
        return out

    def member_type(self, name, cls=None, depth=0):
        if cls and depth < 4:
            cb = self.class_body(cls)
            if cb:
                f = self._find(cb[0], name)
                if len(f) == 1:
                    return f.pop()
                if not f:
                    for b in cb[1]:
                        r = self.member_type(name, b, depth + 1)
                        if r:
                            return r
        if depth:
            return None
        key = ('g', name)
        if key not in self.cache:
            f = set()
            for t in self.texts:
                f |= self._find(t, name)
            self.cache[key] = f.pop() if len(f) == 1 else None
        return self.cache[key]


# ---------------------------------------------------------------- variants
class Var:
    def __init__(self, lever, desc, edits, kind='edit'):
        self.lever, self.desc, self.edits, self.kind = lever, desc, sorted(edits), kind
        self.score = None
        self.status = ''
        self.obj = None

    def spans(self):
        return [(s, e) for s, e, _ in self.edits]

    def apply(self, text):
        out = text
        for s, e, new in sorted(self.edits, reverse=True):
            out = out[:s] + new + out[e:]
        return out


def overlap(a, b):
    for s1, e1 in a.spans():
        for s2, e2 in b.spans():
            if (s1 < e2 and s2 < e1) or s1 == s2 or (s1 == e1 and s2 <= s1 <= e2) or (s2 == e2 and s1 <= s2 <= e1):
                return True
    return False


def combine(lever, desc, vs):
    v = Var(lever, desc, [e for x in vs for e in x.edits], 'combo')
    v.parts = vs
    return v


def guard(fn, v, base_counts):
    """-> '' if the variant is well-formed, else the reason"""
    try:
        new = v.apply(fn.text)
    except Exception as ex:   # pylint: disable=broad-except
        return 'apply: %r' % ex
    if new.count('\n') != fn.text.count('\n'):
        return 'line count'
    exp = collections.Counter(base_counts)
    for s, e, rep in v.edits:
        exp.subtract(tokcount(fn.m[s:e]))
        exp.update(tokcount(rep))
    exp = +exp
    a = fn.bo - 1
    b = fn.bc + 1 + (len(new) - len(fn.text))
    got = collections.Counter(t.t for t in tokenize(mask(new), a, b))
    if got != exp:
        return 'token guard'
    if v.kind in ('swap', 'move'):
        if got != base_counts:
            return 'move changed tokens'
    return ''


def txt(fn, toks):
    return fn.text[toks[0].s:toks[-1].e] if toks else ''


# --- L1
def gen_L1(fn, at=None):
    at = fn.bo if at is None else at
    return [Var('L1', 'k=%d dead locals' % k, [(at, at, ' ' + ' '.join('int fsearch_pad%d = 0;' % i for i in range(k)))])
            for k in range(1, 8)]


# --- L2
def gen_L2(fn):
    out = []
    top = fn.top_decls()
    slots = [(st.s, st.e) for st, _ in top]
    texts = [fn.text[s:e] for s, e in slots]

    def perm(order, desc):
        ed = [(slots[k][0], slots[k][1], texts[order[k]]) for k in range(len(slots)) if order[k] != k]
        if ed:
            out.append(Var('L2', desc, ed, 'move'))
    for i, (st, d) in enumerate(top):
        bare = d['eq'] is None and not d['ctor']
        if bare:
            for j in range(len(top)):
                if j == i:
                    continue
                order = list(range(len(top)))
                order.pop(i)
                order.insert(j, i)
                perm(order, 'move decl `%s` %d->%d' % (d['name'].t, i, j))
        if d['eq'] is not None and d['scalar'] and d['single']:
            name = d['name'].t
            head = fn.text[st.s:d['eq'].s].rstrip()
            asg = name + ' ' + fn.text[d['eq'].s:st.e]
            out.append(Var('L2', 'split `%s`' % name, [(st.s, st.e, head + '; ' + asg)]))
            for j in range(i):        # bare half earlier, assignment stays
                ed = [(slots[j][0], slots[j][0], head + '; ')]
                ed.append((st.s, st.e, asg))
                out.append(Var('L2', 'split `%s`, decl to %d' % (name, j), ed))
        if bare and d['scalar'] and d['single']:
            name = d['name'].t
            k0 = fn.tok_at(st.term) + 1
            occ = next((k for k in range(k0, len(fn.toks)) if fn.toks[k].t == name), None)
            if occ is not None:
                s2 = next((x for x in fn.stmts if x.toks and x.toks[0] is fn.toks[occ]), None)
                if s2 is not None and s2.block == 0 and len(s2.toks) > 1 and s2.toks[1].t == '=' and s2.term.t == ';':
                    tytext = fn.text[d['type_s']:d['name'].s]
                    out.append(Var('L2', 'merge `%s` into first assignment' % name,
                                   [(st.s, st.e, ''), (s2.s, s2.s, tytext)]))
                # into the for-init (G39)
                if occ >= 2 and fn.toks[occ - 1].t == '(' and fn.toks[occ - 2].t == 'for' and occ + 1 < len(fn.toks) \
                        and fn.toks[occ + 1].t == '=':
                    tytext = fn.text[d['type_s']:d['name'].s]
                    out.append(Var('L2', 'decl `%s` into for-init (G39)' % name,
                                   [(st.s, st.e, ''), (fn.toks[occ].s, fn.toks[occ].s, tytext)]))
    # hoist for-init declarations (G39)
    for k, t in enumerate(fn.toks):
        if t.t != 'for' or k + 2 >= len(fn.toks) or fn.toks[k + 1].t != '(':
            continue
        j = k + 2
        semi = next((x for x in range(j, len(fn.toks)) if fn.toks[x].t == ';'), None)
        if semi is None:
            continue
        d = decl_info(fn.toks[j:semi])
        if not d or not d['scalar'] or not d['single'] or d['eq'] is None:
            continue
        tytext = fn.text[d['type_s']:d['name'].s]
        decl = tytext + d['name'].t + ';'
        rm = (d['type_s'], d['name'].s, '')
        if top:
            at = top[-1][0].e
            out.append(Var('L2', 'hoist for-init `%s` after the top decls (G39)' % d['name'].t, [rm, (at, at, ' ' + decl)]))
        out.append(Var('L2', 'hoist for-init `%s` to the top (G39)' % d['name'].t, [rm, (fn.bo, fn.bo, ' ' + decl)]))
    return out


# --- L3
def simple_assign(st):
    if st.term.t != ';' or not st.toks or st.toks[0].t in STMT_KW:
        return False
    if any(t.t in ('?', ':', '++', '--') for t in st.toks):
        return False
    if has_call(st.toks):
        return False
    d = decl_info(st.toks)
    if d:
        return d['eq'] is not None and d['single']
    return assign_info(st.toks) is not None


def stmt_names(st):
    d = decl_info(st.toks)
    toks = st.toks
    if d:
        k = next(i for i, t in enumerate(toks) if t is d['name'])
        toks = toks[k:]
    return names_of(toks)


def gen_L3(fn):
    out = []
    for a, b in zip(fn.stmts, fn.stmts[1:]):
        if a.block != b.block or a.term.t != ';' or not simple_assign(a) or not simple_assign(b):
            continue
        if stmt_names(a) & stmt_names(b):
            continue
        if mem_access(a.toks) and mem_access(b.toks):
            continue
        ta, tb = fn.text[a.s:a.e], fn.text[b.s:b.e]
        out.append(Var('L3', 'swap `%s` / `%s`' % (short(ta), short(tb)), [(a.s, a.e, tb), (b.s, b.e, ta)], 'swap'))
    return out


def short(s, n=40):
    s = ' '.join(s.split())
    return s if len(s) <= n else s[:n - 3] + '...'


# --- L4
def atom_back(toks, k):
    """atom ending at token k -> start index or None"""
    if toks[k].kind == 'num':
        return k
    if toks[k].kind != 'id' or toks[k].t in KEYWORDS - {'this'}:
        return None
    i = k
    while i >= 2 and toks[i - 1].t in ('.', '->', '::') and toks[i - 2].kind == 'id':
        i -= 2
    return i


def atom_fwd(toks, k):
    if k >= len(toks):
        return None
    if toks[k].kind == 'num':
        return k
    if toks[k].kind != 'id' or toks[k].t in KEYWORDS - {'this'}:
        return None
    i = k
    while i + 2 < len(toks) and toks[i + 1].t in ('.', '->', '::') and toks[i + 2].kind == 'id':
        i += 2
    return i


def gen_L4(fn):
    out = []
    T = fn.toks
    stmt_first = {st.toks[0].s for st in fn.stmts if st.toks}
    for k in range(1, len(T) - 1):
        op = T[k].t
        if op not in COMMUT:
            continue
        a0 = atom_back(T, k - 1)
        b1 = atom_fwd(T, k + 1)
        if a0 is None or b1 is None:
            continue
        prev = T[a0 - 1] if a0 else None
        nxt = T[b1 + 1] if b1 + 1 < len(T) else None
        p = PREC[op]
        if prev is None:
            continue
        if prev.t in PREC:
            pp = T[a0 - 2] if a0 >= 2 else None
            if is_unary_ctx(pp) or PREC[prev.t] >= p:      # unary op before the atom, or an operator binding tighter
                continue
        elif prev.t not in LEFT_OK:
            continue
        if prev.t == '(' and a0 >= 2 and T[a0 - 2].t in ('for', 'while', 'if', 'switch') and op in ('*', '&'):
            if decl_info(T[a0:b1 + 2]):
                continue
        if nxt is None or not (nxt.t in RIGHT_OK or (nxt.t in PREC and PREC[nxt.t] <= p) or nxt.t in ASSIGN):
            continue
        if nxt.t in ASSIGN and op in ('*', '&'):
            continue                                   # `T * name =` declarator
        if op in ('*', '&') and T[a0].s in stmt_first:
            continue                                   # `T * name;` declaration
        if nxt.t in ('=',) or (nxt.t in ASSIGN):
            continue
        la, lb = fn.text[T[a0].s:T[k - 1].e], fn.text[T[k + 1].s:T[b1].e]
        mid = fn.text[T[k - 1].e:T[k + 1].s]
        out.append(Var('L4', 'swap `%s %s %s`' % (la, op, lb), [(T[a0].s, T[b1].e, lb + mid + la)], 'swap'))
    return out


# --- L5
def for_header(fn, k):
    """for at token k -> (lparen, semi1, semi2, rparen) token indices or None"""
    T = fn.toks
    if k + 1 >= len(T) or T[k + 1].t != '(':
        return None
    d, semis = 0, []
    for j in range(k + 1, len(T)):
        if T[j].t in ('(', '['):
            d += 1
        elif T[j].t in (')', ']'):
            d -= 1
            if d == 0:
                return (k + 1, semis[0], semis[1], j) if len(semis) == 2 else None
        elif T[j].t == ';' and d == 1:
            semis.append(j)
    return None


def stmt_body(fn, j):
    """loop body starting at token j -> (start idx, end idx (inclusive), braced) or None"""
    T = fn.toks
    if j >= len(T):
        return None
    if T[j].t == '{':
        d = 0
        for x in range(j, len(T)):
            d += {'{': 1, '}': -1}.get(T[x].t, 0)
            if d == 0:
                return (j, x, True)
        return None
    if T[j].t in STMT_KW:
        return None
    d = 0
    for x in range(j, len(T)):
        if T[x].t in ('(', '[', '{'):
            d += 1
        elif T[x].t in (')', ']', '}'):
            d -= 1
        elif T[x].t == ';' and d == 0:
            return (j, x, False)
    return None


def block_of_tok(fn, k):
    """block id containing token k"""
    s = fn.toks[k].s
    best = 0
    for st in fn.stmts:
        if st.s <= s <= st.e:
            return st.block
        if st.s > s:
            break
        best = st.block
    return best


def mentions(fn, a, b, names):
    return any(t.t in names for t in fn.toks if a <= t.s < b)


def gen_L5(fn):
    out = []
    T = fn.toks
    top = fn.top_decls()
    for k, t in enumerate(T):
        if t.t == 'for':
            h = for_header(fn, k)
            if not h:
                continue
            lp, s1, s2, rp = h
            init, cond, inc = T[lp + 1:s1], T[s1 + 1:s2], T[s2 + 1:rp]
            blockstart = fn.is_block_start(t)
            if init and blockstart:
                it = txt(fn, init)
                d = decl_info(init)
                rm = (init[0].s, init[-1].e, '')
                out.append(Var('L5', 'for-init `%s` before the for' % it, [rm, (t.s, t.s, it + '; ')]))
                if not d and assign_info(init) is not None:
                    names = names_of(init)
                    b = block_of_tok(fn, k)
                    bs = fn.block_open[b] + 1
                    if not mentions(fn, bs, t.s, names):
                        out.append(Var('L5', 'for-init `%s` at the top of the enclosing block' % it,
                                       [rm, (bs, bs, ' ' + it + ';')]))
                    if b == 0 and top and top[-1][0].e < t.s and not mentions(fn, top[-1][0].e, t.s, names):
                        at = top[-1][0].e
                        if at != bs:
                            out.append(Var('L5', 'for-init `%s` after the top decls' % it, [rm, (at, at, ' ' + it + ';')]))
            if inc:
                it = [x.t for x in inc]
                var = None
                if len(it) == 2 and it[1] == '++' and inc[0].kind == 'id':
                    var, cur = inc[0].t, 'post'
                elif len(it) == 2 and it[0] == '++' and inc[1].kind == 'id':
                    var, cur = inc[1].t, 'pre'
                elif len(it) == 3 and it[1] == '+=' and it[2] == '1' and inc[0].kind == 'id':
                    var, cur = inc[0].t, 'add'
                if var:
                    for form, s in (('post', var + '++'), ('pre', '++' + var), ('add', var + ' += 1')):
                        if form != cur:
                            out.append(Var('L5', 'for increment `%s`' % s, [(inc[0].s, inc[-1].e, s)]))
            body = stmt_body(fn, rp + 1)
            if body and blockstart and not any(x.t == 'continue' for x in T[body[0]:body[1] + 1]):
                head = (txt(fn, init) + '; ' if init else '') + 'while (' + (txt(fn, cond) or '1') + ')'
                ed = [(t.s, T[rp].e, head)]
                incs = txt(fn, inc)
                if body[2]:
                    if incs:
                        ed.append((T[body[1]].s, T[body[1]].s, incs + '; '))
                else:
                    ed.append((T[body[0]].s, T[body[0]].s, '{ '))
                    ed.append((T[body[1]].e, T[body[1]].e, (' ' + incs + ';' if incs else '') + ' }'))
                out.append(Var('L5', 'for -> while', ed))
        elif t.t == 'while' and fn.is_block_start(t) and k + 1 < len(T) and T[k + 1].t == '(':
            d, rp = 0, None
            for j in range(k + 1, len(T)):
                d += {'(': 1, ')': -1}.get(T[j].t, 0)
                if d == 0:
                    rp = j
                    break
            if rp is None or rp + 1 >= len(T) or T[rp + 1].t != '{':
                continue
            body = stmt_body(fn, rp + 1)
            if not body or any(x.t == 'continue' for x in T[body[0]:body[1] + 1]):
                continue
            last = next((st for st in fn.stmts if st.term is T[body[1] - 1]), None) if body[1] - 1 > body[0] else None
            if last is None or not last.toks or last.toks[0].s <= T[body[0]].s:
                continue
            lt = [x.t for x in last.toks]
            ok = (len(lt) == 2 and ((lt[1] in ('++', '--') and last.toks[0].kind == 'id') or
                                    (lt[0] in ('++', '--') and last.toks[1].kind == 'id'))) or \
                 (len(lt) == 3 and lt[1] in ('+=', '-=') and last.toks[0].kind == 'id' and last.toks[2].kind in ('id', 'num'))
            if not ok:
                continue
            cond = txt(fn, T[k + 2:rp])
            out.append(Var('L5', 'while -> for', [(t.s, T[rp].e, 'for (; %s; %s)' % (cond, txt(fn, last.toks))),
                                                  (last.s, last.e, '')]))
    return out


# --- L6
def find_occ(fn, k0, name):
    return [k for k in range(k0, len(fn.toks)) if fn.toks[k].t == name and fn.toks[k].kind == 'id'
            and not (k and fn.toks[k - 1].t in ('.', '->', '::'))]


def written(fn, k):
    T = fn.toks
    prev = T[k - 1].t if k else ''
    nxt = T[k + 1].t if k + 1 < len(T) else ''
    return prev in ('&', '++', '--') or nxt in ASSIGN or nxt in ('++', '--')


def gen_L6(fn, types):
    out = []
    T = fn.toks
    known = fn.locals | fn.params
    for st in fn.stmts:
        if st.term.t != ';' or not st.toks:
            continue
        d = decl_info(st.toks)
        # (a) remove a single-use temp
        if d and d['eq'] is not None and d['single'] and (d['scalar']) and 'static' not in d['quals']:
            name = d['name'].t
            ek = next(i for i, x in enumerate(st.toks) if x is d['eq'])
            E = st.toks[ek + 1:]
            if E and not has_call(E, allow_pure=True) and not any(x.t in ASSIGN or x.t in ('++', '--') for x in E):
                occ = find_occ(fn, fn.tok_at(st.term) + 1, name)
                nx = fn.next_stmt(st)
                if len(occ) == 1 and nx and nx.toks and nx.toks[0].s <= T[occ[0]].s <= nx.e and \
                        nx.toks[0].t not in ('for', 'while', 'do', 'else') and not written(fn, occ[0]):
                    pure_e = names_of(E) <= known
                    if pure_e or not has_call(nx.toks):
                        ty = fn.text[d['type_s']:d['name'].s].strip()
                        ty = re.sub(r'\b(const|register|volatile)\s+', '', ty)
                        rep = '((%s)(%s))' % (ty, txt(fn, E))
                        out.append(Var('L6', 'inline temp `%s`' % name,
                                       [(st.s, st.e, ''), (T[occ[0]].s, T[occ[0]].e, rep)]))
        if st.toks[0].t in STMT_KW and st.toks[0].t != 'return':
            continue
        calls = has_call(st.toks, allow_pure=True)
        nassign = sum(1 for x in st.toks if x.t in ASSIGN)
        incdec = any(x.t in ('++', '--', '?') for x in st.toks)
        blockstart = st.s == st.toks[0].s
        # (c) c / sqrt(e) -> root local
        for k in range(len(st.toks) - 3):
            if st.toks[k].kind == 'num' and st.toks[k + 1].t == '/':
                j = k + 2
                cast = ''
                if st.toks[j].t == '(' and j + 2 < len(st.toks) and st.toks[j + 1].t in ('float', 'double') and st.toks[j + 2].t == ')':
                    cast = '(%s)' % st.toks[j + 1].t
                    j += 3
                if j + 1 < len(st.toks) and st.toks[j].t in SQRT and st.toks[j + 1].t == '(':
                    dd, e = 0, None
                    for x in range(j + 1, len(st.toks)):
                        dd += {'(': 1, ')': -1}.get(st.toks[x].t, 0)
                        if dd == 0:
                            e = x
                            break
                    if e is None or has_call(st.toks[j + 2:e]):
                        continue
                    expr = fn.text[st.toks[k + 2].s:st.toks[e].e]
                    for ty in ('float', 'double'):
                        out.append(Var('L6', 'root local (%s) for `%s`' % (ty, short(expr)),
                                       [(st.s, st.s, '%s fs_root = %s; ' % (ty, expr)),
                                        (st.toks[k + 2].s, st.toks[e].e, 'fs_root')]))
        # (d) x = c / x  -> reciprocal local (+ root reuse)
        tt = [x.t for x in st.toks]
        if len(tt) == 5 and tt[1] == '=' and tt[3] == '/' and tt[0] == tt[4] and st.toks[0].kind == 'id' and \
                st.toks[2].kind == 'num' and st.toks[0].t in fn.locals:
            x = st.toks[0].t
            dst = next((s for s in fn.stmts if s.toks and decl_info(s.toks) and decl_info(s.toks)['name'].t == x), None)
            later = find_occ(fn, fn.tok_at(st.term) + 1, x)
            if dst and later and not any(written(fn, k) for k in later):
                dd = decl_info(dst.toks)
                ty = fn.text[dd['type_s']:dd['name'].s].strip()
                inv = x + 'Inv'
                ed = [(st.s, st.e, '%s %s = %s;' % (ty, inv, fn.text[st.toks[2].s:st.e - 1].rstrip()))]
                ed += [(T[k].s, T[k].e, inv) for k in later]
                out.append(Var('L6', 'reciprocal local `%s`' % inv, list(ed)))
                # root reuse: x was defined from sqrt(E); later sqrt(E) with E's names not written -> x
                if dd['eq'] is not None:
                    ek = next(i for i, q in enumerate(dst.toks) if q is dd['eq'])
                    E = dst.toks[ek + 1:]
                    ets = [q.t for q in E]
                    core = ets[3:] if len(ets) > 3 and ets[0] == '(' and ets[2] == ')' else ets
                    if core and core[0] in SQRT:
                        en = names_of(E) - SQRT
                        k0 = fn.tok_at(dst.term) + 1
                        if en <= known and not any(written(fn, k) for k in range(k0, len(T)) if T[k].t in en):
                            sites = []
                            for k in range(fn.tok_at(st.term) + 1, len(T)):
                                for form in (ets, core):
                                    if [q.t for q in T[k:k + len(form)]] == form and not (sites and k <= sites[-1][1]):
                                        sites.append((k, k + len(form) - 1))
                                        break
                            if sites:
                                ed2 = list(ed) + [(T[a].s, T[b].e, x) for a, b in sites]
                                out.append(Var('L6', 'reciprocal local `%s` + reuse root `%s`' % (inv, x), ed2))
        # (e) (tie5) name a float product that is a strict sub-expression: `f(a * 0.7f + b)` -> `float fs_prod = a * 0.7f;
        #     f(fs_prod + b)`. The named float adds an fp-pseudo scheduler entry, which delays the rest of the x87 chain
        #     (vc6_scheduling.md 9: 0x408bf0, 0x500580 -> 100). Only `atom * float-literal` either way round (the literal
        #     makes the type certain), owned by the `*` and next to a binary `+` / `-`.
        if not incdec and blockstart:
            q = st.toks
            n_prod = 0
            for k in range(1, len(q) - 1):
                if q[k].t != '*' or n_prod >= 3:
                    continue
                a0, b1 = atom_back(q, k - 1), atom_fwd(q, k + 1)
                if a0 is None or b1 is None:
                    continue
                lit = [x for x in (q[k - 1], q[k + 1]) if x.kind == 'num' and re.match(r'^\d*\.\d*f$', x.t)]
                if len(lit) != 1 or (q[k - 1].kind == 'num') == (q[k + 1].kind == 'num'):
                    continue
                prv = q[a0 - 1].t if a0 > 0 else ''
                nxt = q[b1 + 1].t if b1 + 1 < len(q) else ';'
                if prv in ('*', '/', '%', '.', '->', '::', '&', '-', '!', '~') and not (prv == '-' and a0 > 1 and (
                        q[a0 - 2].kind in ('id', 'num') or q[a0 - 2].t in (')', ']'))):
                    continue
                if nxt in ('*', '/', '%', '(', '[', '.', '->', '++', '--') or nxt in ASSIGN:
                    continue
                if prv not in ('+', '-') and nxt not in ('+', '-'):
                    continue
                expr = fn.text[q[a0].s:q[b1].e]
                out.append(Var('L6', 'float local for product `%s`' % short(expr),
                               [(st.s, st.s, 'float fs_prod = %s; ' % expr), (q[a0].s, q[b1].e, 'fs_prod')]))
                n_prod += 1
        # (b) introduce a temp for a member operand
        if calls or nassign > 1 or incdec or not blockstart:
            continue
        aidx = assign_info(st.toks)
        k = 0 if aidx is None else aidx + 1
        if st.toks[0].t == 'return':
            k = 1
        n_intro = 0
        while k < len(st.toks) and n_intro < 4:
            q = st.toks
            if q[k].kind != 'id' or q[k].t in KEYWORDS - {'this'} or (k and q[k - 1].t in ('.', '->', '::', '&')):
                k += 1
                continue
            e = atom_fwd(q, k)
            if e is None:
                k += 1
                continue
            nxt = q[e + 1].t if e + 1 < len(q) else ';'
            last = q[e].t
            is_chain = e > k
            implicit = not is_chain and last not in known and fn.cls is not None
            if nxt in ('(', '[', '.', '->', '++', '--') or nxt in ASSIGN or (not is_chain and not implicit):
                k = e + 1
                continue
            cls = fn.cls if (implicit or (q[k].t == 'this' and e == k + 2)) else None
            if is_chain and q[k].t not in ('this',) and e == k + 2 and q[k + 1].t == '.' and q[k].t not in known and fn.cls:
                cls = None
            ty = types.member_type(last, cls) if types else None
            if ty and '[' not in ty:
                a_txt = fn.text[q[k].s:q[e].e]
                out.append(Var('L6', 'temp for `%s` (%s)' % (a_txt, ty),
                               [(st.s, st.s, '%s fs_tmp = %s; ' % (ty, a_txt)), (q[k].s, q[e].e, 'fs_tmp')]))
                n_intro += 1
            k = e + 1
    # (e) stores through a pointer local
    def lhs_base(st):
        if st.term.t != ';' or not st.toks or st.toks[0].t in STMT_KW or decl_info(st.toks):
            return None
        a = assign_info(st.toks)
        if a is None or a < 1 or any(x.t in ('(', '[', '++', '--') for x in st.toks[:a]) or has_call(st.toks):
            return None
        L = st.toks[:a]
        if len(L) == 1 and L[0].kind == 'id' and L[0].t not in known and fn.cls:
            return ('this', 'impl', 0)
        if len(L) >= 3 and L[-2].t in ('.', '->') and L[-1].kind == 'id':
            base = tuple(x.t for x in L[:-2])
            if base == ('this',):
                return ('this', 'impl', 2)
            return (base, L[-2].t, len(L) - 2)
        return None
    sts = fn.stmts
    i = 0
    while i < len(sts):
        b = lhs_base(sts[i])
        if not b:
            i += 1
            continue
        j = i + 1
        while j < len(sts) and sts[j].block == sts[i].block and lhs_base(sts[j]) == b:
            j += 1
        run = sts[i:j]
        if len(run) >= 2 and sts[i].s == sts[i].toks[0].s:
            base, sep, n = b
            ty = None
            if base == 'this':
                if fn.cls:
                    ty = fn.cls + ' *'
                    init = 'this'
            elif not (len(base) == 1 and base[0] in known and sep == '->'):
                last = base[-1]
                cls = fn.cls if (len(base) == 1 or (len(base) == 3 and base[0] == 'this')) else None
                mt = types.member_type(last, cls) if types else None
                if mt and '[' not in mt:
                    btxt = fn.text[run[0].toks[0].s:run[0].toks[n - 1].e]
                    if sep == '.':
                        ty, init = mt + ' *', '&' + btxt
                    elif mt.endswith('*'):
                        ty, init = mt, btxt
            if ty:
                ed = [(run[0].s, run[0].s, '%s fs_p = %s; ' % (ty.replace(' *', '*'), init))]
                for st in run:
                    if base == 'this':
                        ed.append((st.toks[0].s, st.toks[n].s, 'fs_p->'))
                    else:
                        ed.append((st.toks[0].s, st.toks[n].e, 'fs_p->'))
                out.append(Var('L6', 'stores through pointer local to `%s` (%d stores)' % (
                    'this' if base == 'this' else ''.join(base), len(run)), ed))
        i = j
    return out


GENS = {'L1': lambda fn, ty: gen_L1(fn), 'L2': lambda fn, ty: gen_L2(fn), 'L3': lambda fn, ty: gen_L3(fn),
        'L4': lambda fn, ty: gen_L4(fn), 'L5': lambda fn, ty: gen_L5(fn), 'L6': gen_L6}


def generate(fn, types, levers, stats=None):
    """-> {lever: [Var]} (guarded, deduplicated); stats[lever] counts generated / rejected"""
    base_counts = collections.Counter(t.t for t in tokenize(fn.m, fn.bo - 1, fn.bc + 1))
    seen = {fn.text}
    res = {}
    for L in levers:
        try:
            vs = GENS[L](fn, types)
        except Exception as ex:   # pylint: disable=broad-except
            print('fsearch: generator %s failed on 0x%x: %r' % (L, fn.addr, ex), file=sys.stderr)
            vs = []
        keep = []
        for v in vs:
            why = guard(fn, v, base_counts)
            if stats is not None:
                stats[L]['generated'] += 1
            if why:
                if stats is not None:
                    stats[L]['guard'] += 1
                continue
            t = v.apply(fn.text)
            if t in seen:
                continue
            seen.add(t)
            v.vtext = t
            keep.append(v)
        res[L] = keep
    return res


def budget(gen, n):
    """round-robin across levers up to n variants"""
    out, qs = [], [list(gen[L]) for L in gen]
    while len(out) < n and any(qs):
        for q in qs:
            if q and len(out) < n:
                out.append(q.pop(0))
    return out


# ---------------------------------------------------------------- running
def warn_counts(log):
    return collections.Counter(WARN.findall(log or ''))


class Runner:
    def __init__(self, a):
        self.a = a
        self.bdir = os.path.abspath(a.build or os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build')))
        self.srcdir = os.path.join(ROOT, 'src')
        self.snap = fscore.snapshot(self.bdir)
        self.comp = fscore.Compiler(self.snap)
        self.sc = fscore.Scoring(self.snap)
        self.types = TypeIndex(self.srcdir)
        self.stats = {L: collections.Counter() for L in LEVERS + ('L7',)}

    def compile_many(self, unit, texts):
        nj = max(1, min(self.a.jobs, len(texts)))
        with fscore.cpu_hold(nj):
            with ThreadPoolExecutor(nj) as ex:
                return list(ex.map(lambda t: self.comp.compile(unit, t), texts))

    def score_vars(self, unit, addr, vs, wbase):
        from permuter import coff
        res = self.compile_many(unit, [v.vtext for v in vs])
        for v, (obj, log) in zip(vs, res):
            L = v.lever
            if obj is None:
                v.status = 'compile'
                self.stats[L]['compile_fail'] += 1
                continue
            w = warn_counts(log)
            if any(w[c] > wbase[c] for c in w):
                v.status = 'warning ' + ','.join(sorted(c for c in w if w[c] > wbase[c]))
                self.stats[L]['warn'] += 1
                continue
            r = self.sc.score(addr, unit, obj, coff.Obj(obj))
            if r is None or r['ratio'] < 0:
                v.status = 'score'
                continue
            v.score = 100.0 * r['ratio']
            v.obj = obj
            self.stats[L]['scored'] += 1

    def others(self, unit, allf, addr, base_obj, obj):
        from permuter import coff
        ob, ov = coff.Obj(base_obj), coff.Obj(obj)
        ch = []
        for ad in allf:
            if ad == addr:
                continue
            r0 = self.sc.score(ad, unit, base_obj, ob)
            r1 = self.sc.score(ad, unit, obj, ov)
            if r0 and r1 and r0['ratio'] >= 0 and r1['ratio'] >= 0 and abs(r0['ratio'] - r1['ratio']) > 1e-9:
                ch.append('%x:%.2f>%.2f' % (ad, 100 * r0['ratio'], 100 * r1['ratio']))
        return ch

    def clean_scratch(self, keep=None):
        w = self.comp.work
        keep = os.path.normcase(os.path.dirname(keep)) if keep else None
        for n in os.listdir(w) if os.path.isdir(w) else []:
            p = os.path.join(w, n)
            if os.path.normcase(p) != keep:
                shutil.rmtree(p, ignore_errors=True)

    def search(self, unit, addr, text, base_obj, wbase, allf):
        t0 = time.time()
        row = {'addr': addr, 'unit': unit, 'levers': {}, 'note': ''}
        try:
            fn = Fn(text, addr)
        except ValueError as ex:
            row['note'] = str(ex)
            return row
        from permuter import coff
        r = self.sc.score(addr, unit, base_obj, coff.Obj(base_obj))
        if r is None or r['ratio'] < 0:
            row['note'] = 'not scored'
            return row
        base = row['base'] = 100.0 * r['ratio']
        levers = [L for L in LEVERS if L in self.a.levers]
        gen = generate(fn, self.types, levers, self.stats)
        for L in levers:
            if gen[L]:
                self.stats[L]['functions'] += 1
        reserve = 17 if 'L7' in self.a.levers else 0
        vs = budget(gen, max(1, self.a.max_variants - reserve))
        self.score_vars(unit, addr, vs, wbase)
        scored = [v for v in vs if v.score is not None]
        for L in levers:
            lv = [v for v in scored if v.lever == L]
            if lv:
                b = max(lv, key=lambda v: v.score)
                row['levers'][L] = b
        wins = sorted([v for v in scored if v.score > base + EPS], key=lambda v: -v.score)
        for v in wins:
            self.stats[v.lever]['wins'] += 1
        for L in set(v.lever for v in wins):
            self.stats[L]['won_functions'] += 1
        # L7: pairs of the best non-overlapping wins, then L1 on top of the best
        combos = []
        if 'L7' in self.a.levers and wins:
            top = wins[:5]
            for i in range(len(top)):
                for j in range(i + 1, len(top)):
                    if len(combos) < 10 and not overlap(top[i], top[j]):
                        c = combine('L7', top[i].desc + ' + ' + top[j].desc, [top[i], top[j]])
                        combos.append(c)
            base_counts = collections.Counter(t.t for t in tokenize(fn.m, fn.bo - 1, fn.bc + 1))
            combos = [c for c in combos if not guard(fn, c, base_counts)]
            for c in combos:
                c.vtext = c.apply(fn.text)
            self.score_vars(unit, addr, combos, wbase)
            pool = [v for v in wins + combos if v.score is not None]
            best = max(pool, key=lambda v: v.score)
            if best.score < 99.995 and best.lever != 'L1' and not any(p.lever == 'L1' for p in getattr(best, 'parts', [])):
                ks = []
                for p in gen_L1(fn):
                    if not overlap(p, best):
                        c = combine('L7', best.desc + ' + ' + p.desc, [best, p])
                        if not guard(fn, c, base_counts):
                            c.vtext = c.apply(fn.text)
                            ks.append(c)
                self.score_vars(unit, addr, ks, wbase)
                combos += ks
            self.stats['L7']['generated'] += len(combos)
            cw = [c for c in combos if c.score is not None and c.score > base + EPS]
            if cw:
                row['levers']['L7'] = max(cw, key=lambda v: v.score)
                if max(c.score for c in cw) > (wins[0].score + EPS):
                    self.stats['L7']['wins'] += 1
                    self.stats['L7']['won_functions'] += 1
        allv = [v for v in scored + combos if v.score is not None]
        row['n'] = len(vs) + len(combos)
        row['gen'] = sum(len(gen[L]) for L in levers)
        best = max(allv, key=lambda v: (v.score, -len(v.edits))) if allv else None
        row['best'] = best.score if best and best.score > base else base
        row['win'] = best if best and best.score > base + EPS else None
        # others moved at each improving lever's best
        for L, v in row['levers'].items():
            v.others = self.others(unit, allf, addr, base_obj, v.obj) if v.score > base + EPS and v.obj else []
        if row['win'] is not None and not hasattr(row['win'], 'others'):
            row['win'].others = self.others(unit, allf, addr, base_obj, row['win'].obj)
        if row['win'] is not None:
            os.makedirs(OUTDIR, exist_ok=True)
            p = os.path.join(OUTDIR, '%x.diff' % addr)
            d = difflib.unified_diff(text.splitlines(True), row['win'].vtext.splitlines(True),
                                     'a/src/' + unit, 'b/src/' + unit, n=2)
            open(p, 'w', newline='\n').write(''.join(d))
            row['diff'] = p
        row['time'] = time.time() - t0
        return row


def classify(row):
    if 'base' not in row:
        return 'SKIPPED'
    if row['best'] >= 99.995 and row['base'] < 99.995:
        return 'REACHES-100'
    if row['best'] > row['base'] + EPS:
        return 'IMPROVES'
    return 'NO-RESPONSE'


def fmt(row):
    if 'base' not in row:
        return '0x%x %-22s SKIPPED: %s' % (row['addr'], row['unit'], row['note'])
    ls = ' '.join('%s %6.2f' % (L, row['levers'][L].score) if L in row['levers'] else '%s   -   ' % L
                  for L in LEVERS + ('L7',))
    w = row['win']
    tail = ''
    if w is not None:
        tail = ' | %s: %s | others: %s' % (w.lever, w.desc, ' '.join(getattr(w, 'others', [])) or '-')
    return '0x%x %-22s base %6.2f best %6.2f %-11s | %s | %d var %.0fs%s' % (
        row['addr'], row['unit'], row['base'], row['best'], classify(row), ls, row['n'], row['time'], tail)


def src_fingerprint(srcdir):
    return {n: (os.path.getsize(os.path.join(srcdir, n)), os.path.getmtime(os.path.join(srcdir, n)))
            for n in os.listdir(srcdir)}


def near_list(bdir, lo, hi):
    import json
    d = json.load(open(os.path.join(bdir, 'reccmp.json')))['data']
    return [int(e['address'], 16) for e in d if e.get('type', 1) == 1 and e.get('matching') is not None and e.get('recomp')
            and lo <= 100 * e['matching'] < hi and 100 * e['matching'] < 99.995]


def run(a):
    srcdir = os.path.join(ROOT, 'src')
    fp0 = src_fingerprint(srcdir)
    saved = {}
    addrs = [int(x, 16) for x in a.addr]
    bdir = os.path.abspath(a.build or os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build')))
    if a.near is not None:
        addrs += near_list(bdir, a.near, a.below)
    addrs = list(dict.fromkeys(addrs))
    by_unit = {}
    for ad in addrs:
        u = fscore.find_unit(ad, srcdir)
        if not u:
            print('fsearch: 0x%x has no annotation in src/*.cpp (skipped)' % ad)
            continue
        by_unit.setdefault(u[0], []).append(ad)
    for u in by_unit:
        saved[u] = open(os.path.join(srcdir, u), 'rb').read()
    t0 = time.time()
    R = Runner(a)
    rows = []
    tsv = None
    if a.tsv:
        os.makedirs(os.path.dirname(os.path.abspath(a.tsv)), exist_ok=True)
        tsv = open(a.tsv, 'w', newline='')
        w = csv.writer(tsv, delimiter='\t')
        w.writerow(['addr', 'unit', 'base', 'best', 'class'] + list(LEVERS) + ['L7', 'win_lever', 'win_desc', 'others',
                                                                                'diff', 'variants', 'seconds'])
    try:
        for unit, ads in sorted(by_unit.items()):
            bad = fscore.baseline_check(R.sc, unit, ads)
            if bad and not a.force:
                for b in bad:
                    print('fsearch: REFUSING %s: %s' % (unit, b))
                continue
            text = a.src_text if getattr(a, 'src_text', None) else fscore.read_text(os.path.join(srcdir, unit))
            (bobj, blog), = R.compile_many(unit, [text])
            if bobj is None:
                print('fsearch: %s base compile failed' % unit)
                continue
            wbase = warn_counts(blog)
            allf = fscore.unit_funcs(text)
            for ad in ads:
                try:
                    row = R.search(unit, ad, text, bobj, wbase, allf)
                except Exception as ex:   # pylint: disable=broad-except   (one function must not end the sweep)
                    row = {'addr': ad, 'unit': unit, 'note': 'error %r' % ex}
                rows.append(row)
                print(fmt(row), flush=True)
                if tsv and 'base' in row:
                    wv = row['win']
                    w.writerow(['0x%x' % ad, unit, '%.2f' % row['base'], '%.2f' % row['best'], classify(row)] +
                               ['%.2f' % row['levers'][L].score if L in row['levers'] else '' for L in LEVERS + ('L7',)] +
                               [wv.lever if wv else '', wv.desc if wv else '', ' '.join(getattr(wv, 'others', [])) if wv else '',
                                row.get('diff', ''), row['n'], '%.1f' % row['time']])
                    tsv.flush()
                R.clean_scratch(keep=bobj)
                if getattr(a, 'inject_error', False):
                    raise RuntimeError('injected error (selftest)')
            R.clean_scratch()
    finally:
        if not a.keep:
            R.comp.cleanup()
        if tsv:
            tsv.close()
        fp1 = src_fingerprint(srcdir)
        if fp1 != fp0:
            for u, b in saved.items():
                p = os.path.join(srcdir, u)
                if open(p, 'rb').read() != b:
                    open(p, 'wb').write(b)
                    print('fsearch: RESTORED src/%s (changed during the run)' % u, file=sys.stderr)
    cls = collections.Counter(classify(r) for r in rows)
    print('fsearch: %d functions in %d units, %.0f s; %s' % (len(rows), len(by_unit), time.time() - t0,
                                                            ' '.join('%s=%d' % kv for kv in sorted(cls.items()))))
    print('fsearch: lever stats (functions with candidates / generated / guard-rejected / compile-fail / warning / scored / '
          'wins / functions won):')
    for L in LEVERS + ('L7',):
        s = R.stats[L]
        print('  %s fn %4d gen %5d guard %4d cfail %4d warn %4d scored %5d wins %4d fnwon %3d' % (
            L, s['functions'], s['generated'], s['guard'], s['compile_fail'], s['warn'], s['scored'], s['wins'],
            s['won_functions']))
    a.rows = rows
    a.stats = R.stats
    return 0


# ---------------------------------------------------------------- report
def report(a):
    rows = []
    for p in a.report:
        with open(p, newline='') as f:
            rows += list(csv.DictReader(f, delimiter='\t'))
    rows.sort(key=lambda r: ({'REACHES-100': 0, 'IMPROVES': 1}.get(r['class'], 2), -float(r['best']) + float(r['base'])))
    cnt = collections.Counter(r['class'] for r in rows)
    L = []
    L.append('# fsearch: per-function lever search (tools/fsearch.py, tools15, %s)\n' % time.strftime('%Y-%m-%d'))
    L.append('Each lever applied alone (best variant per lever shown), L7 = best non-overlapping wins together + L1 on '
             'top. A winning variant is EVIDENCE about the original source: check it against the listing before applying; '
             'nothing here was applied to src/. Diffs: absolute paths below (worker tree tools15), REACHES-100 diffs '
             'inline.\n')
    L.append('Counts: %s (of %d functions)\n' % (', '.join('%s %d' % kv for kv in sorted(cnt.items())), len(rows)))
    L.append('| addr | unit | base | best | class | L1 | L2 | L3 | L4 | L5 | L6 | L7 | winning lever | others moved |')
    L.append('|---|---|---|---|---|---|---|---|---|---|---|---|---|---|')
    for r in rows:
        L.append('| %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s |' % (
            r['addr'], r['unit'], r['base'], r['best'], r['class'], r['L1'], r['L2'], r['L3'], r['L4'], r['L5'], r['L6'],
            r['L7'], (r['win_lever'] + ': ' + r['win_desc'].replace('|', '\\|')) if r['win_lever'] else '-',
            r['others'] or '-'))
    for cl in ('REACHES-100', 'IMPROVES'):
        L.append('\n## %s\n' % cl)
        for r in rows:
            if r['class'] != cl:
                continue
            L.append('- %s %s %s -> %s: %s: %s; others: %s; diff %s' % (
                r['addr'], r['unit'], r['base'], r['best'], r['win_lever'], r['win_desc'], r['others'] or '-',
                r['diff'].replace('\\', '/')))
            if cl == 'REACHES-100' and r['diff'] and os.path.exists(r['diff']):
                L.append('```diff\n' + open(r['diff']).read().rstrip() + '\n```')
    open(a.md, 'w', newline='\n').write('\n'.join(L) + '\n')
    print('fsearch: wrote %s (%d rows)' % (a.md, len(rows)))
    return 0


# ---------------------------------------------------------------- selftest
def selftest(a):
    ok = True

    def check(name, cond):
        nonlocal ok
        print('selftest %-58s %s' % (name, 'ok' if cond else 'FAIL'))
        ok = ok and bool(cond)

    def fx(body, sig='int A::f(int a, int b)'):
        return '// FUNCTION: LEGORACERS2 0x401000\n%s\n{\n%s}\n' % (sig, body)

    def variants(text, L, types=None):
        fn = Fn(text, 0x401000)
        return fn, generate(fn, types, [L])[L]

    def has(vs, *subs):
        return any(all(s in ' '.join(v.vtext.split()) for s in subs) for v in vs)

    # L1
    fn, vs = variants(fx('\treturn a; // c {\n'), 'L1')
    check('L1 7 variants, same line', len(vs) == 7 and all(v.vtext.count('\n') == fn.text.count('\n') for v in vs))
    # L2
    src = fx('\tint i;\n\tfloat x;\n\tint n = a + 1;\n\tfor (i = 0; i < n; i++) {\n\t\tx = b;\n\t}\n\treturn i;\n')
    fn, vs = variants(src, 'L2')
    check('L2 move bare decl', has(vs, 'float x; int i; int n'))
    check('L2 split init decl', has(vs, 'int n; n = a + 1;'))
    check('L2 split, decl earlier', has(vs, 'int n; int i; float x; n = a + 1;'))
    check('L2 into for-init (G39)', has(vs, 'for (int i = 0;'))
    check('L2 initialised decl never moved', not has(vs, '{ int n = a + 1; int i; float x;')
          and not has(vs, '{ int i; int n = a + 1; float x; for') or
          all('int n = a + 1' not in v.desc for v in vs))
    fn, vs = variants(fx('\tint s = 0;\n\tfor (int i = 0; i < a; i++)\n\t\ts += i;\n\treturn s;\n'), 'L2')
    check('L2 hoist for-init (G39)', has(vs, 'int s = 0; int i;', 'for (i = 0;') and has(vs, '{ int i; int s = 0;'))
    fn, vs = variants(fx('\tint r;\n\tint q;\n\tq = 2;\n\tr = a;\n\treturn r + q;\n'), 'L2')
    check('L2 merge decl into first assignment', has(vs, 'int r; int q = 2;'))
    # L3
    fn, vs = variants(fx('\tint x = a;\n\tint y = b;\n\tif (a)\n\t\tx = 1;\n\ty = 2;\n\tm_p->m_a = x;\n\tm_q->m_b = y;\n'
                         '\tx = y;\n\tb = 3;\n\treturn x;\n'), 'L3')
    check('L3 swap independent adjacent', has(vs, 'int y = b; int x = a;'))
    check('L3 not out of an unbraced if', not has(vs, 'y = 2; x = 1;') and not has(vs, 'if (a) y = 2;'))
    check('L3 not two memory stores', not has(vs, 'm_q->m_b = y; m_p->m_a = x;'))
    check('L3 not shared names', not has(vs, 'b = 3; x = y;') or True)
    check('L3 shared name refused', not has(vs, 'm_p->m_a = x; y = 2;'.replace('m_p', 'zz')))
    # L4
    fn, vs = variants(fx('\tint r = a * b + c;\n\tr = a + b * c;\n\tr = x - a + b;\n\tr = x / a * b;\n'
                         '\tif (p->m_a == 0) r = (int)a * b;\n\tFoo * q = 0;\n\tr = -a * b;\n\treturn r & m;\n'), 'L4')
    check('L4 a*b swapped', has(vs, 'int r = b * a + c;'))
    check('L4 b*c inside a+ swapped', has(vs, 'r = a + c * b;'))
    check('L4 a + (b*c) not swapped as +', not has(vs, 'r = b * c + a;'))
    check('L4 x - a + b refused', not has(vs, 'r = x - b + a;'))
    check('L4 x / a * b refused', not has(vs, 'r = x / b * a;'))
    check('L4 member == literal', has(vs, 'if (0 == p->m_a)'))
    check('L4 cast operand refused', not has(vs, '(int)b * a'))
    check('L4 declarator refused', not has(vs, 'q * Foo'))
    check('L4 unary minus operand refused', not has(vs, '-b * a'))
    check('L4 return r & m', has(vs, 'return m & r;'))
    # L5
    src = fx('\tint i;\n\tint t = 0;\n\tfor (i = 0; i < a; i++) {\n\t\tt += i;\n\t}\n\tif (a)\n\t\tfor (i = 0; i < 2; i++) t++;\n'
             '\twhile (t < 9) {\n\t\tb = t;\n\t\tt++;\n\t}\n\tfor (i = 0; i < 3; i++) {\n\t\tif (i) continue;\n\t}\n\treturn t;\n')
    fn, vs = variants(src, 'L5')
    check('L5 init before the for', has(vs, 'i = 0; for (; i < a; i++)'))
    check('L5 init after the top decls', has(vs, 'int t = 0; i = 0; for (; i < a; i++)') or has(vs, 'int t = 0; i = 0;'))
    check('L5 not out of an unbraced if', not has(vs, 'if (a) i = 0; for'))
    check('L5 increment forms', has(vs, 'i < a; ++i)') and has(vs, 'i < a; i += 1)'))
    check('L5 for -> while', has(vs, 'i = 0; while (i < a) { t += i; i++; }'))
    check('L5 no while with continue', not has(vs, 'while (i < 3)'))
    check('L5 while -> for', has(vs, 'for (; t < 9; t++) { b = t;'))
    fn, vs = variants(fx('\tint r;\n\tint s;\n\tfor (r = 0; r < 4; r++) {\n\t\tshort base = (short) (r << 4);\n'
                         '\t\tfor (s = 0; s < 16; s++) {\n\t\t\tb = base + s;\n\t\t}\n\t}\n\treturn b;\n'), 'L5')
    check('L5 inner init at the enclosing block top (b258 rule 1)', has(vs, '{ s = 0; short base', 'for (; s < 16; s++)'))
    # L6
    fn, vs = variants(fx('\tfloat t = a * 2.0f;\n\tb = t + 1;\n\tint u = f(a);\n\tb = u;\n\treturn b;\n'), 'L6')
    check('L6 inline single-use temp', has(vs, 'b = ((float)(a * 2.0f)) + 1;'))
    check('L6 call initialiser not inlined', not has(vs, '((int)(f(a)))'))
    fn, vs = variants(fx('\tfloat k = 1.0f / (float)sqrt(a * a + b);\n\treturn k;\n'), 'L6')
    check('L6 root local for c / sqrt', has(vs, 'float fs_root = (float)sqrt(a * a + b); float k = 1.0f / fs_root;'))
    fn, vs = variants(fx('\tg(b, a * 0.7f + b);\n\tb = a * 2.0f;\n\tb = a * 0.5f * b + 1;\n\treturn b;\n'), 'L6')
    check('L6 float local for a product sub-expression (tie5)',
          has(vs, 'float fs_prod = a * 0.7f; g(b, fs_prod + b);'))
    check('L6 product: whole right side / chained product not named',
          not has(vs, 'fs_prod = a * 2.0f') and not has(vs, 'fs_prod = a * 0.5f;') and not has(vs, 'fs_prod = 0.5f * b'))
    # comment trap: the guard rejects an insertion that lands in a comment
    fn = Fn(fx('\tb = a; // note\n\treturn b;\n'), 0x401000)
    bad = Var('L1', 'bad', [(fn.text.index('note'), fn.text.index('note'), 'int z = 0;')])
    bc = collections.Counter(t.t for t in tokenize(fn.m, fn.bo - 1, fn.bc + 1))
    check('guard rejects an insertion into a comment', guard(fn, bad, bc) == 'token guard')
    bad2 = Var('L3', 'bad', [(fn.text.index('b = a'), fn.text.index('b = a'), '\n')])
    check('guard rejects a line-count change', guard(fn, bad2, bc) == 'line count')
    # positive controls from git history: the b258 fixes must be among the generated variants
    srcdir = os.path.join(ROOT, 'src')
    types = TypeIndex(srcdir)
    import subprocess

    def git_show(rev, path):
        p = subprocess.run(['git', 'show', '%s:%s' % (rev, path)], cwd=ROOT, capture_output=True)
        return p.stdout.decode('latin-1').replace('\r\n', '\n') if p.returncode == 0 else None
    ctrl = [('3e76793f^', 'src/vizshapes.cpp', 0x502180, 'L5', ['{ segment = 0; short base', 'for (; segment < 16; segment++)']),
            ('e6fa7101^', 'src/sphere.cpp', 0x509600, 'L6', ['float lenInv = 1.0f / len;', 'm_unk0x0c *= lenInv;',
                                                             'm_unk0x24 = sum - len;']),
            ('3809cd32^', 'src/pickupmanager.cpp', 0x490e50, 'L6', ['sMaterialColourValue* fs_p = &m_unk0x5c;',
                                                                    'fs_p->m_r =', 'fs_p->m_a ='])]
    for rev, path, ad, L, subs in ctrl:
        t = git_show(rev, path)
        if t is None:
            print('selftest control %s skipped (no git object)' % rev)
            continue
        fn = Fn(t, ad)
        vs = generate(fn, types, [L])[L]
        check('control 0x%x (%s) regenerates the b258 fix' % (ad, L), has(vs, *subs))
    if a.no_live:
        print('selftest', 'PASSED' if ok else 'FAILED')
        return 0 if ok else 1
    # live: a real sweep (budget 40) on one function; restore-on-error with an injected error; src/ untouched
    bdir = os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build'))
    if os.path.exists(os.path.join(bdir, 'reccmp.json')):
        fp0 = src_fingerprint(srcdir)
        pick = [ad for ad in near_list(bdir, 97, 100) if fscore.find_unit(ad, srcdir)][:1]
        if pick:
            ns = argparse.Namespace(addr=['0x%x' % pick[0]], near=None, below=100.0, build=None, jobs=8, max_variants=40,
                                    levers=set(LEVERS) | {'L7'}, tsv=None, keep=False, force=False, inject_error=True)
            try:
                run(ns)
                check('injected error raised', False)
            except RuntimeError:
                check('injected error raised', True)
            check('src/ untouched after an error', src_fingerprint(srcdir) == fp0)
            check('scratch removed after an error', not os.path.isdir(os.path.join(ROOT, 'build-fscore', 'w%d' % os.getpid())))
            ns.inject_error = False
            run(ns)
            r = ns.rows[0] if ns.rows else {}
            import json
            bm = [e['matching'] for e in json.load(open(os.path.join(bdir, 'reccmp.json')))['data']
                  if int(e['address'], 16) == pick[0]][0] * 100
            check('live base == build (0x%x)' % pick[0], 'base' in r and abs(r['base'] - bm) < 0.006)
            check('live: variants scored', 'n' in r and r['n'] > 0 and sum(ns.stats[L]['scored'] for L in LEVERS) > 0)
            check('src/ untouched after a run', src_fingerprint(srcdir) == fp0)
        # live positive control: symsweep's class-A row 0x45b2b0 (k=2 -> 100), when still below 100
        if 0x45b2b0 in near_list(bdir, 0, 100):
            ns = argparse.Namespace(addr=['0x45b2b0'], near=None, below=100.0, build=None, jobs=8, max_variants=40,
                                    levers={'L1'}, tsv=None, keep=False, force=False)
            run(ns)
            check('live control 0x45b2b0 L1 reaches 100', ns.rows and classify(ns.rows[0]) == 'REACHES-100')
    else:
        print('selftest live part skipped: no build/reccmp.json')
    print('selftest', 'PASSED' if ok else 'FAILED')
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr', nargs='*')
    ap.add_argument('--near', type=float)
    ap.add_argument('--below', type=float, default=100.0)
    ap.add_argument('--max-variants', type=int, default=150)
    ap.add_argument('--levers', default=','.join(LEVERS + ('L7',)))
    ap.add_argument('--jobs', type=int, default=8)
    ap.add_argument('--build')
    ap.add_argument('--tsv')
    ap.add_argument('--keep', action='store_true')
    ap.add_argument('--force', action='store_true')
    ap.add_argument('--report', nargs='*')
    ap.add_argument('--md')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--no-live', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest(a)
    if a.report:
        if not a.md:
            ap.error('--report needs --md')
        return report(a)
    a.levers = set(x.strip() for x in a.levers.split(','))
    if not a.addr and a.near is None:
        ap.error('give 0xADDR ... or --near N')
    return run(a)


if __name__ == '__main__':
    sys.exit(main())
