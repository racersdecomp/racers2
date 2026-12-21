#!/usr/bin/env python
"""tools/inlclone.py - hand-written copies of existing inline helpers (worker cln1, 2026-12-10)

    python tools/inlclone.py                    # ranked report: hosts < 100% and hosts with pads first
    python tools/inlclone.py --all              # include hosts already at 100%
    python tools/inlclone.py --fn 0xADDR [..]   # only these host functions
    python tools/inlclone.py --helper NAME      # only helpers whose name (or Class::Name) contains NAME
    python tools/inlclone.py --list-helpers     # the patterns that were extracted
    options: --min-tokens N (pattern size floor, default 7), --reccmp FILE (default build/reccmp.json),
             --loose (also match commutative swaps of + and * operands), --top N

Why: a recurring class of diff (inp4 network 0x4f4190, shp16 / pad4-6 Dot / DistanceSquared / AddScaled / GetColumn):
our source spells out by hand what the original got from an inline accessor. Every missing inline site shifts the
inliner's per-caller budget and the nested shares (rules INLINE-BUDGET, MISSING-SITE-INVERTS-ORDER), so the
call / inline split of OTHER helpers in the same function moves; INLINE-PAD / DEAD-DEBUG-PAD devices stand in for
exactly these sites.

How: every inline function body in src/*.h (class-body definitions and `inline` definitions), plus `static inline` /
`inline` helpers defined in a .cpp (searched in that .cpp only), becomes a token pattern:
  - `return EXPR;` bodies match EXPR; other bodies match their statement list;
  - members of the owner class (or `this->x`) become MEMBER(x): matches `x` with no receiver (inside a member
    function) or `R.x` / `R->x` for any postfix expression R; ONE receiver per match (`p->` == `(*p).`);
  - parameters become PARAM(i): any operand (postfix expression, optionally with unary - * &, a literal or a
    parenthesised expression), the SAME text at every use; `P.x` in the pattern also takes `Q->x` (P = *Q);
  - locals declared in the body become LOCAL(k): any identifier, consistent, distinct;
  - numbers compare by value (1.0f == 1.0 == 1.f).
Hits inside the helper's own definition are skipped. Each hit is attributed to its host function (the
`// FUNCTION: LEGORACERS2` annotation above it, else the enclosing definition's name), with the host's reccmp score
and the number of match-only pads (FUN_inline_Pad* calls / DEAD-DEBUG-PAD tags) in the host.

A hit is a LEAD: replace the clone with the real call only where PS2 (tools/ps2/dossier.py) or the original's
shape supports it, then build and measure (FINISH THE SWING: every site of a normalisation, drops listed).
"""
import argparse
import json
import os
import re
import sys
import lr2paths

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC = os.path.join(ROOT, 'src')

KEYWORDS = set('''if else for while do return switch case default break continue goto sizeof new delete this
const static inline virtual void int float double char short long unsigned signed bool struct class union enum
public private protected operator typedef template typename extern register volatile true false NULL'''.split())
TYPES_HINT = set('void int float double char short long unsigned signed bool const'.split())

TOK_RX = re.compile(r'''
    (?P<ws>\s+)
  | (?P<num>0[xX][0-9a-fA-F]+[uUlL]*|(?:\d+\.\d*|\.\d+|\d+)(?:[eE][-+]?\d+)?[fFlLuU]*)
  | (?P<id>[A-Za-z_]\w*)
  | (?P<str>"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')
  | (?P<op>->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||\+=|-=|\*=|/=|%=|&=|\|=|\^=|::|[-+*/%&|^~!<>=?:;,.()\[\]{}])
''', re.X)


def read_text(path):
    return open(path, 'rb').read().decode('latin-1').replace('\r\n', '\n')


def strip_comments(t):
    """remove comments and preprocessor lines, keep newlines (line numbers)"""
    out = []
    i, n = 0, len(t)
    while i < n:
        c = t[i]
        if t.startswith('//', i):
            j = t.find('\n', i)
            j = n if j < 0 else j
            out.append(' ' * (j - i))
            i = j
        elif t.startswith('/*', i):
            j = t.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r'[^\n]', ' ', t[i:j]))
            i = j
        elif c in '"\'':
            j = i + 1
            while j < n and t[j] != c:
                j += 2 if t[j] == '\\' else 1
            out.append(t[i:j + 1])
            i = j + 1
        else:
            out.append(c)
            i += 1
    s = ''.join(out)
    return re.sub(r'(?m)^[ \t]*#.*$', lambda m: ' ' * len(m.group()), s)


class Tok:
    __slots__ = ('k', 'v', 'line', 'val', 'pos')

    def __init__(self, k, v, line, pos=-1):
        self.k, self.v, self.line, self.pos = k, v, line, pos
        self.val = None
        if k == 'num':
            try:
                s = v.rstrip('fFlLuU')
                self.val = float(int(s, 16)) if s[:2] in ('0x', '0X') else float(s)
            except ValueError:
                self.val = None

    def __repr__(self):
        return self.v


def tokenize(text):
    toks = []
    line = 1
    pos = 0
    for m in TOK_RX.finditer(text):
        if m.start() != pos:  # unknown char: skip
            line += text.count('\n', pos, m.start())
        pos = m.end()
        k = m.lastgroup
        if k == 'ws':
            line += m.group().count('\n')
            continue
        toks.append(Tok(k, m.group(), line, m.start()))
    return toks


def match_close(toks, i):
    """index of the bracket closing toks[i]"""
    o = toks[i].v
    c = {'(': ')', '[': ']', '{': '}'}[o]
    d = 0
    for j in range(i, len(toks)):
        if toks[j].v == o:
            d += 1
        elif toks[j].v == c:
            d -= 1
            if d == 0:
                return j
    return len(toks) - 1


# ---------------------------------------------------------------- definitions (helpers and hosts)
class Def:
    def __init__(self, **kw):
        self.__dict__.update(kw)


def split_params(toks):
    """toks of a parameter list (without parens) -> list of names (None for unnamed)"""
    out, cur, d = [], [], 0
    for t in toks + [Tok('op', ',', 0)]:
        if t.v in '([':
            d += 1
        elif t.v in ')]':
            d -= 1
        if t.v == ',' and d == 0:
            if cur and not (len(cur) == 1 and cur[0].v == 'void'):
                c = cur
                if '=' in [x.v for x in c]:
                    c = c[:[x.v for x in c].index('=')]
                while c and c[-1].v == ']':  # name[N]
                    k = len(c) - 1
                    while k > 0 and c[k].v != '[':
                        k -= 1
                    c = c[:k]
                name = c[-1].v if c and c[-1].k == 'id' and len(c) > 1 else None
                out.append(name)
            cur = []
        else:
            cur.append(t)
    return out


def find_defs(toks, fname):
    """function definitions: (owner class, name, params, body span, flags). Walks class bodies."""
    defs = []
    classes = {}  # class -> member names

    def walk(lo, hi, cls):
        i = lo
        while i < hi:
            t = toks[i]
            if t.v in ('class', 'struct', 'union') and i + 1 < hi and toks[i + 1].k == 'id':
                # class Name [: bases] { ... }
                j = i + 2
                while j < hi and toks[j].v not in ('{', ';'):
                    j += 1
                if j < hi and toks[j].v == '{':
                    e = match_close(toks, j)
                    name = toks[i + 1].v
                    bases = [x.v for x in toks[i + 2:j] if x.k == 'id' and x.v not in
                             ('public', 'private', 'protected', 'virtual')]
                    classes.setdefault(name, {'members': set(), 'methods': set(), 'bases': bases})
                    walk(j + 1, e, name)
                    i = e + 1
                    continue
                i = j + 1
                continue
            isop = t.v == '(' and i > lo + 1 and toks[i - 1].k == 'op' and toks[i - 2].v == 'operator'
            if t.v == '(' and i > lo and (isop or toks[i - 1].k == 'id' and toks[i - 1].v not in KEYWORDS | {'operator'}):
                e = match_close(toks, i)
                # qualifiers after the parameter list
                j = e + 1
                while j < hi and toks[j].v in ('const', 'throw'):
                    j += 1
                if j < hi and toks[j].v == ':' and cls is not None or (j < hi and toks[j].v == ':'
                                                                         and toks[i - 2].v == '::'):
                    # ctor init list: skip to {
                    k = j
                    while k < hi and toks[k].v != '{':
                        if toks[k].v == '(':
                            k = match_close(toks, k)
                        k += 1
                    j = k
                if j < hi and toks[j].v == '{':
                    be = match_close(toks, j)
                    name = toks[i - 1].v
                    owner = cls
                    k = i - 2
                    if isop:
                        name = 'operator' + name
                        k = i - 3
                    if k >= lo and toks[k].v == '::' and toks[k - 1].k == 'id':
                        owner = toks[k - 1].v
                        k -= 2
                    if k >= lo and toks[k].v == '~':
                        name = '~' + name
                        k -= 1
                    # declaration head (back to ; } { or access label)
                    h = k
                    while h >= lo and toks[h].v not in (';', '}', '{', ':') or (h >= lo and toks[h].v == ':'
                                                                                 and toks[h - 1].v == '::'):
                        h -= 1
                    head = [x.v for x in toks[h + 1:i - 1]]
                    is_inline = cls is not None or 'inline' in head or '__inline' in head or '__forceinline' in head
                    if cls is not None:
                        classes[cls]['methods'].add(name)
                    defs.append(Def(owner=owner, name=name, params=split_params(toks[i + 1:e]),
                                    body=(j + 1, be), head_start=h + 1, inline=is_inline,
                                    static='static' in head, file=fname, line=toks[i - 1].line,
                                    in_class=cls is not None))
                    i = be + 1
                    continue
                i = e + 1
                continue
            if t.v == '{':  # other blocks (namespace, extern "C", initialisers)
                e = match_close(toks, i)
                if i > lo and toks[i - 1].v in ('=', ',', '(', '{'):
                    i = e + 1
                    continue
                walk(i + 1, e, cls if i > lo and toks[i - 1].k == 'id' and toks[i - 2].v == 'namespace' else cls)
                i = e + 1
                continue
            if cls is not None and t.k == 'id' and i + 1 < hi and toks[i + 1].v in (';', '[', ',', ':') \
                    and i > lo and (toks[i - 1].k == 'id' or toks[i - 1].v in ('*', '&')) \
                    and t.v not in KEYWORDS:
                classes[cls]['members'].add(t.v)
            i += 1

    walk(0, len(toks), None)
    return defs, classes


# ---------------------------------------------------------------- patterns
class P:
    """pattern element: ('lit', tok) ('mem', name) ('par', i) ('loc', k)"""
    __slots__ = ('k', 'a')

    def __init__(self, k, a):
        self.k, self.a = k, a

    def __repr__(self):
        return {'lit': lambda: self.a.v, 'mem': lambda: '@' + self.a, 'par': lambda: '$%d' % self.a,
                'loc': lambda: '%%%d' % self.a}[self.k]()


def all_members(cls, classes, depth=0):
    c = classes.get(cls)
    if not c or depth > 6:
        return set(), set()
    mem, meth = set(c['members']), set(c['methods'])
    for b in c['bases']:
        m2, f2 = all_members(b, classes, depth + 1)
        mem |= m2
        meth |= f2
    return mem, meth


def make_pattern(d, toks, classes):
    lo, hi = d.body
    body = toks[lo:hi]
    if not body:
        return None
    kind = 'stmts'
    if body[0].v == 'return' and body[-1].v == ';' and [x.v for x in body].count(';') == 1:
        body = body[1:-1]
        kind = 'expr'
    elif len(body) >= 2 and body[-2].v == 'return' and body[-1].v == ';':
        body = body[:-2]
    elif len(body) >= 4 and [x.v for x in body[-4:]] == ['return', '*', 'this', ';']:
        body = body[:-4]
    if not body:
        return None
    mem, meth = all_members(d.owner, classes) if d.owner else (set(), set())
    params = {p: i for i, p in enumerate(d.params) if p}
    # locals: identifier declared in the body (type-ish token before, = ; , [ after)
    locs = {}
    for i, t in enumerate(body):
        if t.k == 'id' and t.v not in KEYWORDS and i > 0 and i + 1 < len(body) and \
                body[i + 1].v in ('=', ';', ',', '[') and (body[i - 1].k == 'id' and body[i - 1].v not in
                                                             ('return', 'else') or body[i - 1].v in ('*', '&')) \
                and t.v not in params and t.v not in mem:
            if i < 2 or body[i - 2].v not in ('.', '->'):
                locs.setdefault(t.v, len(locs))
    out = []
    i = 0
    while i < len(body):
        t = body[i]
        prev = body[i - 1].v if i else None
        if t.v == 'this' and i + 2 < len(body) and body[i + 1].v == '->' and body[i + 2].k == 'id':
            out.append(P('mem', body[i + 2].v))
            i += 3
            continue
        if t.k == 'id' and prev not in ('.', '->', '::'):
            if t.v in params:
                out.append(P('par', params[t.v]))
            elif t.v in locs:
                out.append(P('loc', locs[t.v]))
            elif d.owner and (t.v in mem or (t.v in meth and i + 1 < len(body) and body[i + 1].v == '(')) \
                    and not d.static:
                out.append(P('mem', t.v))
            else:
                out.append(P('lit', t))
        else:
            out.append(P('lit', t))
        i += 1
    nlit = sum(1 for p in out if p.k == 'lit')
    nref = sum(1 for p in out if p.k in ('mem', 'par'))
    return dict(def_=d, kind=kind, pat=out, size=len(out), nlit=nlit, nref=nref)


# ---------------------------------------------------------------- matcher
def same_tok(a, b):
    if a.k == 'num' and b.k == 'num':
        return a.val is not None and a.val == b.val
    return a.v == b.v


def postfix_ends(toks, i, hi):
    """end indices (exclusive) of postfix expressions starting at i: primary then .x ->x [..] (..)"""
    ends = []
    if i >= hi:
        return ends
    t = toks[i]
    if t.k == 'id' and t.v not in KEYWORDS or t.v == 'this':
        j = i + 1
        while j + 1 < hi and toks[j].v == '::' and toks[j + 1].k == 'id':
            j += 2
    elif t.v == '(':
        j = match_close(toks, i) + 1
        if j > hi:
            return ends
    elif t.v == '*' or t.v == '&':  # *p as a primary inside a receiver: handled by caller via parens only
        return ends
    else:
        return ends
    ends.append(j)
    while j < hi:
        v = toks[j].v
        if v in ('.', '->') and j + 1 < hi and toks[j + 1].k == 'id':
            j += 2
        elif v in ('[', '('):
            j = match_close(toks, j) + 1
            if j > hi:
                break
        else:
            break
        ends.append(j)
    return ends


def operand_ends(toks, i, hi):
    """operand for a PARAM: [unary -*&!]* (postfix | literal)"""
    k = i
    while k < hi and toks[k].v in ('-', '*', '&', '!', '~'):
        k += 1
    if k < hi and toks[k].k in ('num', 'str'):
        return [k + 1]
    return postfix_ends(toks, k, hi)


def norm_text(toks, a, b):
    s = ' '.join(t.v for t in toks[a:b])
    return s


def norm_recv(text, op):
    """receiver text + access op -> canonical object expression"""
    if text in ('', 'this') and op in ('', '->'):
        return ''
    if op == '->':
        return '*' + text if not text.startswith('&') else text[1:].strip()
    m = re.match(r'^\(\s*\*\s*(.*)\)$', text)
    if m:
        return '*' + m.group(1).strip()
    return text


def paren_pairs(pat):
    """pattern index of '(' -> index of its ')' for grouping parens (not call / cast-free check: prev not id)"""
    out, st = {}, []
    for k, p in enumerate(pat):
        if p.k == 'lit' and p.a.v == '(':
            grp = k == 0 or not (pat[k - 1].k in ('mem', 'par', 'loc') or pat[k - 1].a.k == 'id'
                                 or pat[k - 1].a.v in (')', ']'))
            st.append((k, grp))
        elif p.k == 'lit' and p.a.v == ')' and st:
            o, grp = st.pop()
            if grp:
                out[o] = k
    return out


def match_at(pat, toks, i, hi, loose=False, parens=None):
    """try to match pat at toks[i]; returns (end, bindings) or None. Backtracking over operand spans.
    Grouping parens of the pattern are optional in the source (a*b + c*d == (a*b) + (c*d))."""
    sys.setrecursionlimit(10000)
    n = len(pat)
    if parens is None:
        parens = paren_pairs(pat)

    def rec(pi, ti, b):
        if pi == n:
            return ti, b
        p = pat[pi]
        if p.k == 'lit' and p.a.v == ')' and ('skip', pi) in b:
            return rec(pi + 1, ti, b)
        if ti >= hi:
            return None
        if p.k == 'lit':
            if same_tok(p.a, toks[ti]):
                r = rec(pi + 1, ti + 1, b)
                if r:
                    return r
            if pi in parens:
                nb = dict(b)
                nb[('skip', parens[pi])] = 1
                return rec(pi + 1, ti, nb)
            return None
        if p.k == 'loc':
            t = toks[ti]
            if t.k != 'id' or t.v in KEYWORDS:
                return None
            key = ('loc', p.a)
            if key in b:
                return rec(pi + 1, ti + 1, b) if b[key] == t.v else None
            if t.v in [v for k, v in b.items() if k[0] == 'loc']:
                return None
            nb = dict(b)
            nb[key] = t.v
            return rec(pi + 1, ti + 1, nb)
        if p.k == 'mem':
            # implicit receiver
            t = toks[ti]
            cands = []
            if t.v == p.a and (ti == 0 or toks[ti - 1].v not in ('.', '->', '::')):
                cands.append(('', ti + 1))
            for e in postfix_ends(toks, ti, hi):
                if e + 1 < hi and toks[e].v in ('.', '->') and toks[e + 1].v == p.a:
                    cands.append((norm_recv(norm_text(toks, ti, e), toks[e].v), e + 2))
            for recv, nt in cands:
                if ('recv',) in b and b[('recv',)] != recv:
                    continue
                nb = dict(b)
                nb[('recv',)] = recv
                r = rec(pi + 1, nt, nb)
                if r:
                    return r
            return None
        if p.k == 'par':
            nxt = pat[pi + 1] if pi + 1 < n else None
            arrow_ok = nxt is not None and nxt.k == 'lit' and nxt.a.v == '.'
            key = ('par', p.a)
            for e in sorted(operand_ends(toks, ti, hi), reverse=True):
                txt = norm_text(toks, ti, e)
                variants = [(txt, e, None)]
                if arrow_ok and e < hi and toks[e].v == '->':
                    variants = [('*' + txt, e, '->')] + variants
                for val, end, sub in variants:
                    if key in b and b[key] != val:
                        continue
                    nb = dict(b)
                    nb[key] = val
                    if sub == '->':
                        # pattern '.' consumed by source '->'
                        r = rec(pi + 2, end + 1, nb)
                    else:
                        r = rec(pi + 1, end, nb)
                    if r:
                        return r
            return None
        return None

    return rec(0, i, {})


_FIRSTS = {}


def firsts(pat):
    """fast pre-filter: the first source token when the pattern starts with a fixed literal (else empty = any)"""
    k = id(pat)
    if k not in _FIRSTS:
        p = pat[0]
        _FIRSTS[k] = {p.a.v} if p.k == 'lit' and p.a.v != '(' and p.a.k != 'num' else set()
    return _FIRSTS[k]


def anchor(pat):
    """(token that must occur, max tokens a match can start before it): the first mem name / id literal"""
    for k, p in enumerate(pat):
        if p.k == 'mem' or (p.k == 'lit' and p.a.k == 'id'):
            return (p.a if p.k == 'mem' else p.a.v), 4 * k + 12
    return None, 0


def assign_variants(pat):
    """`X = X op Y;` / `X = Y op X;` (op + *; X = X - Y too) statements -> `X op= Y;` (all statements at once)"""
    stmts, cur = [], []
    for p in pat:
        cur.append(p)
        if p.k == 'lit' and p.a.v == ';':
            stmts.append(cur)
            cur = []
    if cur:
        stmts.append(cur)
    changed = False
    out = []
    for s in stmts:
        eq = [k for k, p in enumerate(s) if p.k == 'lit' and p.a.v == '=']
        done = False
        if len(eq) == 1 and s[-1].k == 'lit' and s[-1].a.v == ';':
            k = eq[0]
            lhs, rhs = s[:k], s[k + 1:-1]
            key = list(map(repr, lhs))
            L = len(lhs)
            if L and len(rhs) > L + 1:
                if list(map(repr, rhs[:L])) == key and rhs[L].k == 'lit' and rhs[L].a.v in ('+', '*', '-'):
                    tail = rhs[L + 1:]
                    if not any(p.k == 'lit' and p.a.v in ('+', '-') for p in tail) or rhs[L].a.v != '-':
                        out.extend(lhs + [P('lit', Tok('op', rhs[L].a.v + '=', 0))] + tail + [s[-1]])
                        done = True
                elif list(map(repr, rhs[-L:])) == key and rhs[-L - 1].k == 'lit' and rhs[-L - 1].a.v in ('+', '*'):
                    out.extend(lhs + [P('lit', Tok('op', rhs[-L - 1].a.v + '=', 0))] + rhs[:-L - 1] + [s[-1]])
                    done = True
        if done:
            changed = True
        else:
            out.extend(s)
    return [out] if changed else []


def loose_variants(pat):
    """commutative swaps a*b / a+b of single-element operands (one swap per variant)"""
    out = []
    for k in range(1, len(pat) - 1):
        if pat[k].k == 'lit' and pat[k].a.v in ('*', '+'):
            # single-element operands only: X op Y -> Y op X (X, Y = one pattern element or A.m chains)
            def span_left(j):
                s = j
                while s - 2 >= 0 and pat[s - 1].k == 'lit' and pat[s - 1].a.v in ('.', '->'):
                    s -= 2
                return s

            def span_right(j):
                e = j + 1
                while e + 1 < len(pat) and pat[e].k == 'lit' and pat[e].a.v in ('.', '->'):
                    e += 2
                return e
            ls = span_left(k - 1)
            re_ = span_right(k + 1)
            left = pat[ls:k]
            right = pat[k + 1:re_]
            if any(p.k == 'lit' and p.a.v in ('(', ')', '[', ']') for p in left + right):
                continue
            out.append(pat[:ls] + right + [pat[k]] + left + pat[re_:])
    return out


# ---------------------------------------------------------------- hosts, scores, pads
def load_scores(path):
    try:
        d = json.load(open(path))
    except (OSError, ValueError):
        return {}
    out = {}
    for r in d.get('data', []):
        try:
            out[int(r['address'], 16)] = r.get('matching')
        except (KeyError, ValueError, TypeError):
            pass
    return out


ANN_RX = re.compile(r'^// FUNCTION: LEGORACERS2 (0x[0-9a-fA-F]+)', re.M)


def host_table(raw, defs):
    """per definition: annotated address (the FUNCTION line just above its head), pad count"""
    lines = raw.split('\n')
    ann_at = {}
    for m in ANN_RX.finditer(raw):
        ann_at[raw.count('\n', 0, m.start()) + 1] = int(m.group(1), 16)
    out = []
    for d in defs:
        addr = None
        for k in range(d.line, max(0, d.line - 6), -1):
            if k in ann_at:
                addr = ann_at[k]
                break
        out.append((d, addr))
    return out


def pads_in(raw_lines, a, b):
    seg = '\n'.join(raw_lines[a - 1:b])
    return len(re.findall(r'\bFUN_inline_Pad\w*\s*\(', seg)) + len(re.findall(r'DEAD-DEBUG-PAD', seg))


# ---------------------------------------------------------------- main
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--fn', nargs='*', default=[])
    ap.add_argument('--helper')
    ap.add_argument('--list-helpers', action='store_true')
    ap.add_argument('--min-tokens', type=int, default=7)
    ap.add_argument('--reccmp', default=os.path.join(ROOT, 'build', 'reccmp.json'))
    ap.add_argument('--loose', action='store_true')
    ap.add_argument('--top', type=int, default=200)
    ap.add_argument('--emit', metavar='DIR', help='write fscore variant specs (one per unit) + DIR/run.txt')
    a = ap.parse_args()

    files = {}
    for n in sorted(lr2paths.src_names()):
        if n.endswith(('.h', '.cpp')):
            raw = read_text(lr2paths.srcfile(n))
            toks = tokenize(strip_comments(raw))
            defs, classes = find_defs(toks, n)
            files[n] = (raw, toks, defs, classes)
    classes = {}
    for n, (_, _, _, c) in files.items():
        for k, v in c.items():
            e = classes.setdefault(k, {'members': set(), 'methods': set(), 'bases': []})
            e['members'] |= v['members']
            e['methods'] |= v['methods']
            e['bases'] = e['bases'] or v['bases']

    pats = []
    for n, (raw, toks, defs, _) in files.items():
        for d in defs:
            if not d.inline:
                continue
            if n.endswith('.cpp') and not (d.static or d.inline and not d.in_class):
                continue
            if d.name.startswith('~') or d.name == d.owner or d.name.startswith('FUN_inline_Pad'):
                continue
            p = make_pattern(d, toks, classes)
            if not p or p['size'] < a.min_tokens or p['nref'] < 2:
                continue
            if a.helper and a.helper not in ('%s::%s' % (d.owner, d.name)):
                continue
            # patterns that are only one element repeated (a getter) are too generic
            if all(x.k != 'lit' or x.a.v in ('.', '->', ';', ',') for x in p['pat']):
                continue
            p['need'] = set(x.a for x in p['pat'] if x.k == 'mem') | set(
                x.a.v for x in p['pat'] if x.k == 'lit' and x.a.k == 'id')
            p['scope'] = n if n.endswith('.cpp') else None
            base = [p['pat']] + assign_variants(p['pat'])
            p['variants'] = base + ([v for b in base for v in loose_variants(b)] if a.loose else [])
            pats.append(p)
    if a.list_helpers:
        for p in pats:
            d = p['def_']
            print('%s::%s %s:%d [%s] %s' % (d.owner, d.name, d.file, d.line, p['kind'],
                                            ' '.join(map(repr, p['pat']))[:150]))
        print('%d patterns' % len(pats))
        return

    scores = load_scores(a.reccmp)
    want = set(int(x, 16) for x in a.fn)
    # index patterns by first literal token for speed
    hits = []
    for n, (raw, toks, defs, _) in files.items():
        if not n.endswith('.cpp'):
            continue
        rl = raw.split('\n')
        hosts = host_table(raw, defs)
        for d, addr in hosts:
            if want and addr not in want:
                continue
            lo, hi = d.body
            npads = pads_in(rl, toks[lo].line if lo < len(toks) else d.line, toks[hi].line if hi < len(toks) else d.line)
            sc = scores.get(addr) if addr else None
            hostset = set(t.v for t in toks[lo:hi])
            for p in pats:
                hd = p['def_']
                if p['scope'] and p['scope'] != n:
                    continue
                if not p['need'] <= hostset:
                    continue
                if hd.file == n and hd.line == d.line:
                    continue
                for var in p['variants']:
                    hi_done = lo
                    anc, back = anchor(var)
                    starts = sorted(set(k for j in range(lo, hi) if toks[j].v == anc
                                        for k in range(max(lo, j - back), j + 1)))
                    i, si = lo, 0
                    while si < len(starts):
                        i = starts[si]
                        si += 1
                        if i < hi_done:
                            continue
                        r = match_at(var, toks, i, hi) if toks[i].v in firsts(var) or not firsts(var) else None
                        if r:
                            end, b = r
                            # an operand that swallowed the whole match start is fine; record
                            bind = ', '.join('%s=%s' % ({'recv': 'this'}.get(k[0], k[0] + str(k[1]) if len(k) > 1
                                                                                  else k[0]), v)
                                             for k, v in sorted(b.items(), key=lambda kv: str(kv[0])) if k[0] != 'loc')
                            hits.append(dict(file=n, line=toks[i].line, host=d, addr=addr, score=sc, pads=npads,
                                             helper='%s::%s' % (hd.owner, hd.name) if hd.owner else hd.name,
                                             hfile='%s:%d' % (hd.file, hd.line), bind=bind, size=p['size'], span=(i, end),
                                             text=' '.join(t.v for t in toks[i:end]), b=b, pat=p,
                                             cpos=(toks[i].pos, toks[end - 1].pos + len(toks[end - 1].v))))
                            hi_done = end
    # dedupe (variants) and drop hits strictly inside a longer hit (sVec2::Set inside Vector::Set)
    seen = set()
    uniq = []
    for h in hits:
        k = (h['file'], h['span'], h['helper'])
        if k in seen:
            continue
        seen.add(k)
        uniq.append(h)
    hits = [h for h in uniq if not any(o is not h and o['file'] == h['file'] and o['span'][0] <= h['span'][0]
                                       and h['span'][1] <= o['span'][1] and o['span'] != h['span'] for o in uniq)]

    def rank(h):
        sc = h['score'] if h['score'] is not None else 1.0
        return (0 if h['pads'] else 1, 0 if sc < 1.0 else 1, sc, h['file'], h['line'])
    hits.sort(key=rank)
    shown = [h for h in hits if a.all or want or h['pads'] or (h['score'] is not None and h['score'] < 1.0)
             or h['addr'] is None]
    print('inlclone: %d patterns, %d hits (%d shown; --all for hosts at 100%%)' % (len(pats), len(hits), len(shown)))
    for h in shown[:a.top]:
        host = ('0x%x' % h['addr']) if h['addr'] else '(%s)' % h['host'].name
        sc = '%6.2f' % (100 * h['score']) if h['score'] is not None else '   n/a'
        print('%s %s pads=%d %s:%d  %s [%s]  {%s}  %s' % (
            host, sc, h['pads'], h['file'], h['line'], h['helper'], h['hfile'], h['bind'][:70], h['text'][:90]))

    if a.emit:
        emit(a.emit, shown, files)


def call_text(h):
    """the helper call that replaces a hit, or None"""
    p, b = h['pat'], h['b']
    d = p['def_']
    if p['kind'] == 'stmts' and any(x.k == 'loc' for x in p['pat']):
        return None
    args = []
    for k in range(len(d.params)):
        if ('par', k) not in b:
            return None
        args.append(b[('par', k)])
    if any(x.k == 'mem' for x in p['pat']) and not d.static:
        r = b.get(('recv',), '')
        pre = '' if r == '' else (r[1:].strip() + '->' if r.startswith('*') else r + '.')
    elif d.owner and d.in_class:
        pre = d.owner + '::'
    else:
        pre = ''
    c = '%s%s(%s)' % (pre, d.name, ', '.join(args))
    if d.name.startswith('operator'):
        op = d.name[len('operator'):]
        if not pre or len(args) != 1:
            return None
        obj = pre[:-2] if pre.endswith('->') else pre[:-1]
        obj = ('*' + obj) if pre.endswith('->') else obj
        c = '%s %s %s' % (obj, op, args[0])
    return c + (';' if p['kind'] == 'stmts' else '')


def emit(outdir, hits, files):
    os.makedirs(outdir, exist_ok=True)
    per_unit = {}
    for h in hits:
        if not h['addr']:
            continue
        c = call_text(h)
        if c is None:
            continue
        d = h['pat']['def_']
        if d.file == h['file'] and d.line > h['host'].line:
            continue  # helper defined after the host in the same unit
        raw = files[h['file']][0]
        a, e = h['cpos']
        ls = raw.rfind('\n', 0, a) + 1
        le = raw.find('\n', e)
        le = len(raw) if le < 0 else le
        old = raw[ls:le]
        new = raw[ls:a] + c + raw[e:le]
        if raw.count(old) != 1:
            continue
        per_unit.setdefault(h['file'], {}).setdefault(h['addr'], []).append((old, new, h))
    run = []
    for unit, hosts in sorted(per_unit.items()):
        lines = ['# generated by tools/inlclone.py --emit (unit %s)' % unit, 'VARIANTS = {}']
        for addr, reps in sorted(hosts.items()):
            names = []
            for k, (old, new, h) in enumerate(reps):
                nm = 'a%x_%d' % (addr, k)
                names.append(nm)
                lines.append('# %s:%d %s' % (unit, h['line'], h['helper']))
                lines.append('VARIANTS[%r] = [(%r, %r)]' % (nm, old, new))
            if len(reps) > 1:
                nm = 'a%x_all' % addr
                names.append(nm)
                lines.append('VARIANTS[%r] = [%s]' % (nm, ', '.join('(%r, %r)' % (o, n) for o, n, _ in reps)))
            run.append('0x%x %s %s' % (addr, unit, ' '.join(names)))
        open(os.path.join(outdir, 'v_%s.py' % unit.replace('.', '_')), 'w').write('\n'.join(lines) + '\n')
    open(os.path.join(outdir, 'run.txt'), 'w').write('\n'.join(run) + '\n')
    print('emit: %d hosts in %d units -> %s/run.txt' % (len(run), len(per_unit), outdir))


if __name__ == '__main__':
    main()
