"""C++ (VC6 dialect) source model for the permuter: tokenizer, function locator, statement and
expression parsers. No external parser is available offline (no tree-sitter in the venv), so this
is a hand-written structural model that is good enough for body-local rewrites:

  tokenize(text)            -> [Tok]  (each token carries the whitespace/comments before it)
  find_function(text, addr) -> FuncLoc (annotation line, signature, body token range)
  parse_block(toks, i)      -> Stmt tree over SIGNIFICANT tokens (index ranges into toks)
  parse_expr(toks, lo, hi)  -> Expr tree (Pratt parser; raises ParseError on anything odd)

Rendering: render(toks) joins ws+text. New tokens get ws " " (or "" after/before brackets).
"""
import re
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
import lr2paths

PUNCT = sorted("""
>>= <<= ->* ... :: -> ++ -- << >> <= >= == != && || += -= *= /= %= &= |= ^= .*
{ } [ ] ( ) ; : , . ? ~ ! + - * / % & | ^ = < > #
""".split(), key=len, reverse=True)

_tok_re = re.compile(r"""
 (?P<ws>(?:\s+|//[^\n]*|/\*.*?\*/|^[ \t]*\#[^\n]*(?:\\\n[^\n]*)*)+)
|(?P<str>L?"(?:\\.|[^"\\\n])*")
|(?P<chr>L?'(?:\\.|[^'\\\n])*')
|(?P<num>(?:0[xX][0-9a-fA-F]+|(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?)[uUlLfF]*)
|(?P<id>[A-Za-z_]\w*)
|(?P<p>""" + "|".join(re.escape(p) for p in PUNCT) + r""")
""", re.S | re.X | re.M)


class Tok:
    __slots__ = ("kind", "text", "ws")

    def __init__(self, kind, text, ws=" "):
        self.kind, self.text, self.ws = kind, text, ws

    def __repr__(self):
        return "Tok(%s,%r)" % (self.kind, self.text)


def tokenize(text):
    out, pos, ws = [], 0, ""
    n = len(text)
    while pos < n:
        m = _tok_re.match(text, pos)
        if not m or m.end() == pos:
            # unknown character: keep it as punctuation so nothing is lost
            out.append(Tok("p", text[pos], ws))
            ws = ""
            pos += 1
            continue
        k = m.lastgroup
        if k == "ws":
            ws += m.group()
        else:
            out.append(Tok(k, m.group(), ws))
            ws = ""
        pos = m.end()
    return out, ws


def _ws(prev, t):
    """Whitespace before t. A single space (what inserted/moved tokens carry) is tidied: none after
    ( [ ! ~ . -> and none before ) ] ; , . -> [ ++ -- (postfix)."""
    if t.ws != " " or prev is None:
        return t.ws
    if prev.text in ("(", "[", "!", "~", ".", "->", "::") or t.text in (")", "]", ";", ",", ".", "->", "[", "::"):
        return ""
    if t.text in ("++", "--") and (prev.kind == "id" or prev.text in (")", "]")):
        return ""
    return " "


def render(toks, tail=""):
    out = []
    prev = None
    for t in toks:
        out.append(_ws(prev, t))
        out.append(t.text)
        prev = t
    return "".join(out) + tail


def new_toks(text):
    """Tokens for inserted code: single spaces between tokens (render() tidies them)."""
    toks, _ = tokenize(text)
    for t in toks:
        t.ws = " "
    return toks


def clone(t, ws=None):
    return Tok(t.kind, t.text, t.ws if ws is None else ws)


def text_of(toks, lo, hi):
    return " ".join(t.text for t in toks[lo:hi])


class ParseError(Exception):
    pass


# --------------------------------------------------------------------------------------------
# function location

ANN_RE = re.compile(r"^//\s*(FUNCTION|STUB|TEMPLATE|SYNTHETIC|LIBRARY):\s*LEGORACERS2\s+0x([0-9a-fA-F]+)", re.M)


class FuncLoc:
    def __init__(self, path, toks, tail, sig_lo, body_lo, body_hi, name):
        self.path, self.toks, self.tail = path, toks, tail
        self.sig_lo, self.body_lo, self.body_hi, self.name = sig_lo, body_lo, body_hi, name


def match_brace(toks, i):
    """toks[i] is an opening bracket; return the index of its partner."""
    pairs = {"{": "}", "(": ")", "[": "]"}
    o = toks[i].text
    c = pairs[o]
    depth = 0
    for j in range(i, len(toks)):
        t = toks[j].text
        if toks[j].kind != "p":
            continue
        if t == o:
            depth += 1
        elif t == c:
            depth -= 1
            if depth == 0:
                return j
    raise ParseError("unbalanced " + o)


def annotation_index(src_dir):
    """{orig addr: (path, kind)} for every annotation in src_dir/*.cpp."""
    import os
    idx = {}
    for fn in lr2paths.src_names(srcdir=src_dir):
        if not fn.endswith((".cpp", ".c")):
            continue
        p = lr2paths.srcfile(fn, src_dir)
        try:
            text = open(p, encoding="latin-1").read()
        except OSError:
            continue
        for m in ANN_RE.finditer(text):
            idx.setdefault(int(m.group(2), 16), (p, m.group(1)))
    return idx


def find_function(path, addr):
    text = open(path, encoding="latin-1", newline="").read()
    toks, tail = tokenize(text)
    pat = re.compile(r"//\s*(?:FUNCTION|STUB|TEMPLATE|SYNTHETIC):\s*LEGORACERS2\s+0x0*%x\b" % addr, re.I)
    # the annotation lives in the whitespace of the first token of the signature
    for i, t in enumerate(toks):
        if pat.search(t.ws):
            # body = first '{' at paren depth 0 after the signature (skip init lists' parens)
            j = i
            depth = 0
            while j < len(toks):
                x = toks[j].text
                if x == "(":
                    depth += 1
                elif x == ")":
                    depth -= 1
                elif x == ";" and depth == 0:
                    raise ParseError("annotation is on a declaration, not a definition")
                elif x == "{" and depth == 0:
                    break
                j += 1
            else:
                raise ParseError("no body")
            k = match_brace(toks, j)
            name = ""
            for q in range(i, j):
                if toks[q].text == "(":
                    name = toks[q - 1].text
                    if q >= 2 and toks[q - 2].text == "~":
                        name = "~" + name
                    if q >= 3 and toks[q - 2].text == "::" or (q >= 3 and toks[q - 3].text == "::"):
                        pass
                    break
            return FuncLoc(path, toks, tail, i, j, k, name)
    raise ParseError("annotation 0x%x not found in %s" % (addr, path))


# --------------------------------------------------------------------------------------------
# statements

class Stmt:
    """kind in: block decl expr if for while do switch return break continue goto label case
    default empty other. lo/hi: token range [lo, hi) including the terminating ';' or '}'.
    Fields by kind: block: body; if: cond(lo,hi) then els; for: init cond step (ranges) body;
    while/do: cond body; switch: cond body; decl: type_lo type_hi, names; return: expr range."""

    def __init__(self, kind, lo, hi, **kw):
        self.kind, self.lo, self.hi = kind, lo, hi
        self.body = None
        self.__dict__.update(kw)

    def children(self):
        if self.kind == "block":
            return list(self.body)
        out = []
        for a in ("then", "els", "body"):
            v = getattr(self, a, None)
            if isinstance(v, Stmt):
                out.append(v)
        return out

    def walk(self, parent=None):
        yield self, parent
        for c in self.children():
            yield from c.walk(self)


BUILTIN_TYPES = {"void", "char", "short", "int", "long", "float", "double", "signed", "unsigned", "bool",
                 "__int64", "__int8", "__int16", "__int32", "const", "volatile", "register", "static",
                 "struct", "class", "enum", "union", "BOOL", "DWORD", "WORD", "BYTE", "UINT", "LONG",
                 "HRESULT", "size_t", "ULONG", "USHORT", "UCHAR", "HANDLE", "LPVOID", "LPCSTR", "LPSTR",
                 "FLOAT", "INT", "SHORT", "CHAR", "HWND", "u8", "u16", "u32", "s8", "s16", "s32"}
INT_TYPES = {"char", "short", "int", "long", "signed", "unsigned", "bool", "__int64", "__int8", "__int16",
             "__int32", "BOOL", "DWORD", "WORD", "BYTE", "UINT", "LONG", "HRESULT", "size_t", "ULONG",
             "USHORT", "UCHAR", "INT", "SHORT", "CHAR", "u8", "u16", "u32", "s8", "s16", "s32"}
FP_TYPES = {"float", "double", "FLOAT"}
KEYWORDS = {"if", "else", "for", "while", "do", "switch", "case", "default", "return", "break", "continue",
            "goto", "sizeof", "new", "delete", "this", "operator", "throw", "try", "catch", "typedef",
            "true", "false", "NULL"}


class Parser:
    """Statement parser over toks; `types` is a set of known type names (classes, typedefs)."""

    def __init__(self, toks, types=()):
        self.t = toks
        self.types = set(types) | BUILTIN_TYPES

    def tx(self, i):
        return self.t[i].text if i < len(self.t) else ""

    def expect(self, i, s):
        if self.tx(i) != s:
            raise ParseError("expected %r at %d, got %r" % (s, i, self.tx(i)))
        return i + 1

    def block(self, i):
        """toks[i] == '{'"""
        j = match_brace(self.t, i)
        body = []
        k = i + 1
        while k < j:
            s = self.stmt(k, j)
            body.append(s)
            k = s.hi
        return Stmt("block", i, j + 1, body=body)

    def find(self, i, hi, s):
        """next top-level token s in [i, hi)"""
        k = i
        while k < hi:
            x = self.tx(k)
            if x == s and self.t[k].kind == "p":
                return k
            if x in "([{" and self.t[k].kind == "p":
                k = match_brace(self.t, k) + 1
                continue
            k += 1
        raise ParseError("missing " + s)

    def paren(self, i):
        i = self.expect(i, "(")
        j = match_brace(self.t, i - 1)
        return i, j  # inner range [i, j), j is ')'

    def stmt(self, i, hi):
        x = self.tx(i)
        if x == "{":
            return self.block(i)
        if x == ";":
            return Stmt("empty", i, i + 1)
        if x == "if":
            clo, chi = self.paren(i + 1)
            then = self.stmt(chi + 1, hi)
            els = None
            end = then.hi
            if self.tx(then.hi) == "else":
                els = self.stmt(then.hi + 1, hi)
                end = els.hi
            return Stmt("if", i, end, cond=(clo, chi), then=then, els=els)
        if x == "while":
            clo, chi = self.paren(i + 1)
            body = self.stmt(chi + 1, hi)
            return Stmt("while", i, body.hi, cond=(clo, chi), body=body)
        if x == "do":
            body = self.stmt(i + 1, hi)
            k = self.expect(body.hi, "while")
            clo, chi = self.paren(k)
            end = self.expect(chi + 1, ";")
            return Stmt("do", i, end, cond=(clo, chi), body=body)
        if x == "for":
            plo, phi = self.paren(i + 1)
            a = self.find(plo, phi, ";")
            b = self.find(a + 1, phi, ";")
            body = self.stmt(phi + 1, hi)
            return Stmt("for", i, body.hi, init=(plo, a), cond=(a + 1, b), step=(b + 1, phi), body=body)
        if x == "switch":
            clo, chi = self.paren(i + 1)
            body = self.stmt(chi + 1, hi)
            return Stmt("switch", i, body.hi, cond=(clo, chi), body=body)
        if x == "case":
            k = self.find(i + 1, hi, ":")
            return Stmt("case", i, k + 1, expr=(i + 1, k))
        if x == "default" and self.tx(i + 1) == ":":
            return Stmt("default", i, i + 2)
        if x == "return":
            k = self.find(i, hi, ";")
            return Stmt("return", i, k + 1, expr=(i + 1, k))
        if x in ("break", "continue"):
            return Stmt(x, i, self.expect(i + 1, ";"))
        if x == "goto":
            return Stmt("goto", i, self.find(i, hi, ";") + 1)
        if self.t[i].kind == "id" and self.tx(i + 1) == ":" and x not in KEYWORDS:
            return Stmt("label", i, i + 2)
        if x in ("try", "__try", "asm", "__asm", "_asm"):
            raise ParseError("unsupported statement " + x)
        k = self.find(i, hi, ";")
        d = self.decl(i, k)
        if d is not None:
            return d
        return Stmt("expr", i, k + 1, expr=(i, k))

    def decl(self, i, k):
        """Try to read [i, k) as a declaration `T a, *b = e, c[4];`."""
        j = i
        quals = 0
        while j < k and self.tx(j) in ("const", "static", "register", "volatile", "unsigned", "signed",
                                       "struct", "class", "enum", "union"):
            j += 1
            quals += 1
        if j >= k or self.t[j].kind != "id" or self.tx(j) in KEYWORDS:
            return None
        name = self.tx(j)
        builtin_run = name in BUILTIN_TYPES
        if not (builtin_run or name in self.types or quals):
            # unknown identifier: a declaration only if `X Y` / `X* Y` / `X::Y Z` follows
            pass
        j += 1
        while j < k and (self.tx(j) == "::" or (self.tx(j - 1) == "::" and self.t[j].kind == "id")):
            j += 1
        while j < k and self.tx(j) in BUILTIN_TYPES and self.tx(j - 1) in BUILTIN_TYPES:
            j += 1
        if j < k and self.tx(j) == "<":
            depth = 0
            while j < k:
                if self.tx(j) == "<":
                    depth += 1
                elif self.tx(j) == ">":
                    depth -= 1
                    if depth == 0:
                        j += 1
                        break
                j += 1
        type_hi = j
        while j < k and self.tx(j) == "const":
            j += 1
        # declarators
        names = []
        p = j
        while p < k:
            q = p
            while q < k and self.tx(q) in ("*", "&", "const"):
                q += 1
            if q >= k or self.t[q].kind != "id" or self.tx(q) in KEYWORDS:
                return None
            nm = q
            q += 1
            if not (builtin_run or name in self.types) and q - p == 1 and p == type_hi:
                # `Foo bar` with no pointer: still a decl if Foo is not followed by an operator
                pass
            init = None
            arr = False
            while q < k and self.tx(q) == "[":
                q = match_brace(self.t, q) + 1
                arr = True
            if q < k and self.tx(q) == "(":
                # constructor-style init `T x(args)` (or a function declaration): treat as init
                e = match_brace(self.t, q)
                init = (q, e + 1, "ctor")
                q = e + 1
            elif q < k and self.tx(q) == "=":
                try:
                    e = self.find(q + 1, k, ",")
                except ParseError:
                    e = k
                init = (q + 1, e, "=")
                q = e
            names.append(dict(lo=p, name_i=nm, name=self.tx(nm), hi=q, init=init, ptr=self.tx(nm - 1) == "*"
                              if nm > p else False, arr=arr, decl_lo=p))
            if q < k and self.tx(q) == ",":
                p = q + 1
                continue
            if q != k:
                return None
            break
        if not names:
            return None
        if not (builtin_run or name in self.types or quals or len(names) > 1 or names[0]["init"] or
                self.tx(type_hi) in ("*", "&")):
            # `a b;` with unknown `a`: still most likely a declaration in this code base
            pass
        if not builtin_run and name not in self.types and not quals:
            # require the first declarator to start right after the type (no operators other than * &)
            if self.t[type_hi].kind != "id" and self.tx(type_hi) not in ("*", "&"):
                return None
        return Stmt("decl", i, k + 1, type_lo=i, type_hi=type_hi, names=names, tname=name,
                    static="static" in [self.tx(x) for x in range(i, type_hi)])


# --------------------------------------------------------------------------------------------
# expressions

BINARY_PREC = {
    ",": 1,
    "=": 2, "+=": 2, "-=": 2, "*=": 2, "/=": 2, "%=": 2, "&=": 2, "|=": 2, "^=": 2, "<<=": 2, ">>=": 2,
    "?": 3,
    "||": 4, "&&": 5, "|": 6, "^": 7, "&": 8, "==": 9, "!=": 9,
    "<": 10, ">": 10, "<=": 10, ">=": 10, "<<": 11, ">>": 11, "+": 12, "-": 12, "*": 13, "/": 13, "%": 13,
    ".*": 14, "->*": 14,
}
RIGHT_ASSOC = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "?"}
UNARY = {"-", "+", "!", "~", "*", "&", "++", "--"}
ASSIGN_OPS = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}


class Expr:
    """kind: atom paren bin un post call index member cast tern sizeof new
    lo/hi token range; kids list; op token index (bin/un/post/tern) or text."""
    __slots__ = ("kind", "lo", "hi", "kids", "op", "opi")

    def __init__(self, kind, lo, hi, kids=(), op=None, opi=None):
        self.kind, self.lo, self.hi, self.kids, self.op, self.opi = kind, lo, hi, list(kids), op, opi

    def walk(self, parent=None):
        yield self, parent
        for k in self.kids:
            yield from k.walk(self)

    def prec(self):
        if self.kind == "bin":
            return BINARY_PREC[self.op]
        if self.kind == "tern":
            return 3
        if self.kind in ("un", "cast", "sizeof", "new"):
            return 15
        return 16


class ExprParser:
    def __init__(self, toks, types=()):
        self.t = toks
        self.types = set(types) | BUILTIN_TYPES

    def tx(self, i):
        return self.t[i].text if i < self.hi else ""

    def parse(self, lo, hi):
        self.hi = hi
        e, i = self.expr(lo, 0)
        if i != hi:
            raise ParseError("trailing tokens at %d" % i)
        return e

    def is_type_start(self, i):
        x = self.tx(i)
        return x in self.types or x in ("const", "unsigned", "signed", "struct", "class")

    def cast_end(self, i):
        """toks[i]=='(' : if it is a C cast `(T*)`, return index after ')' else None."""
        if not self.is_type_start(i + 1):
            return None
        try:
            j = match_brace(self.t, i)
        except ParseError:
            return None
        if j >= self.hi:
            return None
        for k in range(i + 1, j):
            if self.t[k].kind not in ("id", "p") or (self.t[k].kind == "p" and self.tx(k) not in ("*", "&", "::", "<", ">")):
                return None
            if self.t[k].kind == "id" and self.tx(k) not in self.types and self.tx(k) not in (
                    "const", "unsigned", "signed", "struct", "class") and self.tx(k - 1) != "::":
                return None
        nx = self.tx(j + 1)
        if j + 1 >= self.hi or nx in (")", "]", ",", ";", "?", ":") or (nx in BINARY_PREC and nx not in ("*", "&", "-", "+")):
            return None
        return j + 1

    def primary(self, i):
        if i >= self.hi:
            raise ParseError("unexpected end")
        t = self.t[i]
        x = t.text
        if x == "(":
            ce = self.cast_end(i)
            if ce is not None:
                operand, k = self.unary(ce)
                return Expr("cast", i, k, [operand], op=(i, ce)), k
            j = match_brace(self.t, i)
            inner, k = self.expr(i + 1, 0)
            if k != j:
                raise ParseError("paren mismatch")
            return Expr("paren", i, j + 1, [inner]), j + 1
        if x == "sizeof":
            if self.tx(i + 1) == "(":
                j = match_brace(self.t, i + 1)
                return Expr("sizeof", i, j + 1), j + 1
            operand, k = self.unary(i + 1)
            return Expr("sizeof", i, k, [operand]), k
        if x == "new" or x == "delete":
            raise ParseError("new/delete")
        if t.kind in ("num", "str", "chr"):
            k = i + 1
            while k < self.hi and self.t[k].kind == "str" and t.kind == "str":
                k += 1
            return Expr("atom", i, k), k
        if t.kind == "id" or x == "::":
            k = i
            if x == "::":
                k += 1
            k += 1
            while k + 1 < self.hi and self.tx(k) == "::" and self.t[k + 1].kind == "id":
                k += 2
            # functional cast / constructor call `T(x)` is just a call
            return Expr("atom", i, k), k
        raise ParseError("bad primary %r" % x)

    def postfix(self, i):
        e, k = self.primary(i)
        while k < self.hi:
            x = self.tx(k)
            if x == "(":
                j = match_brace(self.t, k)
                args = []
                if j > k + 1:
                    a = self.split_args(k + 1, j)
                    for lo, hi in a:
                        args.append(ExprParser(self.t, self.types).parse(lo, hi))
                e = Expr("call", e.lo, j + 1, [e] + args)
                k = j + 1
            elif x == "[":
                j = match_brace(self.t, k)
                idx = ExprParser(self.t, self.types).parse(k + 1, j)
                e = Expr("index", e.lo, j + 1, [e, idx])
                k = j + 1
            elif x in (".", "->"):
                if k + 1 >= self.hi or self.t[k + 1].kind != "id":
                    raise ParseError("member")
                m = k + 2
                if self.tx(k + 1) == "operator":
                    raise ParseError("operator member")
                e = Expr("member", e.lo, m, [e], op=x, opi=k)
                k = m
            elif x in ("++", "--"):
                e = Expr("post", e.lo, k + 1, [e], op=x, opi=k)
                k += 1
            else:
                break
        return e, k

    def split_args(self, lo, hi):
        out, s, k = [], lo, lo
        while k < hi:
            x = self.tx(k)
            if self.t[k].kind == "p" and x in "([{":
                k = match_brace(self.t, k) + 1
                continue
            if x == ",":
                out.append((s, k))
                s = k + 1
            k += 1
        out.append((s, hi))
        return out

    def unary(self, i):
        x = self.tx(i)
        if self.t[i].kind == "p" and x in UNARY if i < self.hi else False:
            operand, k = self.unary(i + 1)
            return Expr("un", i, k, [operand], op=x, opi=i), k
        return self.postfix(i)

    def expr(self, i, minp):
        lhs, k = self.unary(i)
        while k < self.hi:
            x = self.tx(k)
            if self.t[k].kind != "p" or x not in BINARY_PREC:
                break
            p = BINARY_PREC[x]
            if p < minp:
                break
            if p == 1 and minp > 0:
                break
            if x == "?":
                mid, m = self.expr(k + 1, 1)
                if self.tx(m) != ":":
                    raise ParseError("ternary")
                rhs, n = self.expr(m + 1, 3)
                lhs = Expr("tern", lhs.lo, n, [lhs, mid, rhs], op="?", opi=k)
                k = n
                continue
            rhs, n = self.expr(k + 1, p if x in RIGHT_ASSOC else p + 1)
            lhs = Expr("bin", lhs.lo, n, [lhs, rhs], op=x, opi=k)
            k = n
        return lhs, k


def parse_expr(toks, lo, hi, types=()):
    return ExprParser(toks, types).parse(lo, hi)


def has_side_effects(toks, e):
    for n, _ in e.walk():
        if n.kind == "call":
            return True
        if n.kind in ("un", "post") and n.op in ("++", "--"):
            return True
        if n.kind == "bin" and n.op in ASSIGN_OPS:
            return True
    return False


def idents(toks, e):
    return [toks[n.lo].text for n, _ in e.walk() if n.kind == "atom" and toks[n.lo].kind == "id"]
