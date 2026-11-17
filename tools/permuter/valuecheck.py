"""Independent value-equivalence guard for permuter / lastmile variants (worker lm3).

value_ok(old_toks, new_toks) -> (ok, why)

Why: the shared ExprParser once mis-parsed `a*b + c*d` as `(a*b + c) * d` (precedence climbing broke at
p == minp), so passes that rewrite an expression through the tree emitted variants that CHANGE THE VALUE
(b30: `(z*z + y*y) + x*x` -> `(y + z*z*y) + x*x`). This module does not use that parser. It cuts out the
changed token window, widens it to the enclosing statement(s), parses both sides with its own precedence
table and compares canonical forms: sums are multisets of signed product terms, products are multisets of
factors, comparisons are normalised to <, <= with swapped operands, == != & | ^ are unordered. Two
expressions are accepted only when the canonical forms are equal. A window that is not a plain expression
(statement moves, declarations, control flow, anything the mini parser cannot read) is not judged here
(returns ok, 'skip'); equiv.py remains the second gate for those.
"""
import re

_NUM = re.compile(r"^(0[xX][0-9a-fA-F]+|\d+\.?\d*([eE][-+]?\d+)?|\.\d+([eE][-+]?\d+)?)[fFlLuU]*$")
TYPEWORDS = {"void", "char", "short", "int", "long", "float", "double", "signed", "unsigned", "const", "volatile",
             "struct", "class", "enum", "bool", "__int64", "BOOL", "DWORD", "WORD", "BYTE", "UINT", "size_t"}
BIN = {",": 1, "=": 2, "+=": 2, "-=": 2, "*=": 2, "/=": 2, "%=": 2, "&=": 2, "|=": 2, "^=": 2, "<<=": 2, ">>=": 2,
       "?": 3, "||": 4, "&&": 5, "|": 6, "^": 7, "&": 8, "==": 9, "!=": 9, "<": 10, ">": 10, "<=": 10, ">=": 10,
       "<<": 11, ">>": 11, "+": 12, "-": 12, "*": 13, "/": 13, "%": 13}
RIGHT = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "?"}
UNARY = {"-", "+", "!", "~", "*", "&", "++", "--"}
STMT_KW = {"if", "else", "for", "while", "do", "switch", "case", "default", "goto", "break", "continue", "try",
           "catch", "throw", "asm", "__asm", "typedef"}


class Unreadable(Exception):
    pass


class P:
    def __init__(self, t):
        self.t = t
        self.n = len(t)

    def tx(self, i):
        return self.t[i] if i < self.n else None

    def is_cast(self, i):
        """t[i] == '(' : a cast `(type)` followed by an operand?"""
        j = i + 1
        words = []
        while j < self.n and self.t[j] != ")":
            words.append(self.t[j])
            j += 1
        if j >= self.n or not words:
            return None
        if not all(re.match(r"^[A-Za-z_]\w*$|^\*$|^&$|^::$", w) for w in words):
            return None
        has_type = any(w in TYPEWORDS for w in words) or (len(words) >= 2 and words[-1] in ("*", "&"))
        if not has_type:
            return None
        nx = self.tx(j + 1)
        if nx is None or nx in (")", "]", ",", ";") or nx in BIN and nx not in ("-", "+", "*", "&"):
            return None
        return j + 1, " ".join(words)

    def primary(self, i):
        x = self.tx(i)
        if x is None:
            raise Unreadable("end")
        if x == "(":
            c = self.is_cast(i)
            if c:
                e, k = self.unary(c[0])
                return ("cast", c[1], e), k
            e, k = self.expr(i + 1, 0)
            if self.tx(k) != ")":
                raise Unreadable("paren")
            return e, k + 1
        if x == "sizeof":
            raise Unreadable("sizeof")
        if x == "new" or x == "delete":
            raise Unreadable("new")
        if _NUM.match(x):
            try:
                v = float(int(x.rstrip("uUlL"), 16)) if x[:2] in ("0x", "0X") else float(re.sub(r"[fFlLuU]+$", "", x))
            except ValueError:
                v = x
            return ("n", v), i + 1
        if re.match(r"^[A-Za-z_]\w*$", x) or x.startswith('"') or x.startswith("'") or x == "::":
            if x in STMT_KW:
                raise Unreadable("kw")
            k = i + 1
            while self.tx(k) == "::" and k + 1 < self.n:
                x += "::" + self.t[k + 1]
                k += 2
            return ("a", x), k
        raise Unreadable("primary " + x)

    def postfix(self, i):
        e, k = self.primary(i)
        while True:
            x = self.tx(k)
            if x in (".", "->"):
                nm = self.tx(k + 1)
                if nm is None or not re.match(r"^[A-Za-z_~]\w*$", nm):
                    raise Unreadable("member")
                e = ("m", x, e, nm)
                k += 2
            elif x == "[":
                ix, k2 = self.expr(k + 1, 0)
                if self.tx(k2) != "]":
                    raise Unreadable("index")
                e = ("ix", e, ix)
                k = k2 + 1
            elif x == "(":
                args = []
                k += 1
                if self.tx(k) == ")":
                    k += 1
                else:
                    while True:
                        a, k = self.expr(k, 2)
                        args.append(a)
                        if self.tx(k) == ",":
                            k += 1
                            continue
                        if self.tx(k) == ")":
                            k += 1
                            break
                        raise Unreadable("call")
                e = ("call", e) + tuple(args)
            elif x in ("++", "--"):
                e = ("post", x, e)
                k += 1
            else:
                return e, k

    def unary(self, i):
        x = self.tx(i)
        if x in UNARY:
            e, k = self.unary(i + 1)
            return ("u", x, e), k
        return self.postfix(i)

    def expr(self, i, minp):
        lhs, k = self.unary(i)
        while True:
            x = self.tx(k)
            if x not in BIN:
                break
            p = BIN[x]
            if p < minp:
                break
            if x == "?":
                mid, m = self.expr(k + 1, 1)
                if self.tx(m) != ":":
                    raise Unreadable("ternary")
                rhs, n = self.expr(m + 1, 3)
                lhs = ("?", lhs, mid, rhs)
                k = n
                continue
            rhs, n = self.expr(k + 1, p if x in RIGHT else p + 1)
            lhs = ("b", x, lhs, rhs)
            k = n
        return lhs, k


def _neg(e):
    return ("u", "-", e)


def canon(e):
    """canonical hashable form; sums/products flattened and sorted"""
    k = e[0]
    if k in ("n", "a"):
        return e
    if k == "cast":
        return ("cast", e[1], canon(e[2]))
    if k == "m":
        return ("m", e[1], canon(e[2]), e[3])
    if k == "ix":                                       # a[i] == *(a + i)
        return ("u", "*", canon_sum(("b", "+", e[1], e[2])))
    if k == "call":
        return ("call",) + tuple(canon(x) for x in e[1:])
    if k == "post":                                     # statement-level i++ == ++i == i += 1
        return incdec(e[1], e[2])
    if k == "?":
        return ("?",) + tuple(canon(x) for x in e[1:])
    if k == "u":
        if e[1] in ("-", "+"):
            return canon_sum(e)
        if e[1] in ("++", "--"):
            return incdec(e[1], e[2])
        if e[1] == "&" and e[2][0] == "ix":             # &a[i] == a + i
            return canon_sum(("b", "+", e[2][1], e[2][2]))
        return ("u", e[1], canon(e[2]))
    op = e[1]
    if op in ("+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="):    # x op= y == x = x op y
        return ("b", "=", canon(e[2]), canon(("b", op[:-1], e[2], e[3])))
    if op in ("+", "-"):
        return canon_sum(e)
    if op == "*":
        return canon_prod(e)
    if op in (">", ">="):
        return ("b", {">": "<", ">=": "<="}[op], canon(e[3]), canon(e[2]))
    if op in ("==", "!=", "&", "|", "^"):
        a, b = canon(e[2]), canon(e[3])
        return ("b", op) + tuple(sorted((a, b), key=repr))
    return ("b", op, canon(e[2]), canon(e[3]))


def incdec(op, x):
    return ("b", "=", canon(x), canon(("b", "+" if op == "++" else "-", x, ("n", 1.0))))


def prod_terms(e, sign, out):
    """flatten a product into (sign, [factors])"""
    if e[0] == "b" and e[1] == "*":
        sign = prod_terms(e[2], sign, out)
        return prod_terms(e[3], sign, out)
    if e[0] == "u" and e[1] == "-":
        return prod_terms(e[2], -sign, out)
    if e[0] == "u" and e[1] == "+":
        return prod_terms(e[2], sign, out)
    out.append(canon(e))
    return sign


def canon_prod(e):
    return canon_sum(e)


def sum_terms(e, sign, out):
    if e[0] == "b" and e[1] == "+":
        sum_terms(e[2], sign, out)
        sum_terms(e[3], sign, out)
    elif e[0] == "b" and e[1] == "-":
        sum_terms(e[2], sign, out)
        sum_terms(e[3], -sign, out)
    elif e[0] == "u" and e[1] == "-":
        sum_terms(e[2], -sign, out)
    elif e[0] == "u" and e[1] == "+":
        sum_terms(e[2], sign, out)
    else:
        fs0 = []
        s = prod_terms(e, sign, fs0)
        fs = []
        for f in fs0:                                   # a factor that is a one-term sum is spliced in: (c*2) * a
            if f[0] == "sum" and len(f[1]) == 1:
                fac, coef = f[1][0]
                fs.extend(fac)
                fs.append(("n", coef))
            else:
                fs.append(f)
        nums = [f for f in fs if f[0] == "n"]
        rest = sorted((f for f in fs if f[0] != "n"), key=repr)
        c = 1.0
        for f in nums:
            c *= f[1] if isinstance(f[1], float) else 1.0
        out.append((s * c, tuple(rest)))


def canon_sum(e):
    out = []
    sum_terms(e, 1, out)
    # a term with sign collapsed into the coefficient: (coef, factors); equal factors merge
    acc = {}
    for c, f in out:
        acc[f] = acc.get(f, 0.0) + c
    items = sorted(((f, c) for f, c in acc.items() if c != 0.0), key=repr)
    return ("sum", tuple(items))


def parse_window(toks):
    """expression statement / initialiser text -> canonical form, or raise Unreadable"""
    t = [x for x in toks]
    if not t:
        raise Unreadable("empty")
    if t[0] == "return":
        t = t[1:]
    if not t:
        raise Unreadable("empty")
    if t[0] in STMT_KW:
        raise Unreadable("kw")
    if "=" in t and t[0] in TYPEWORDS | {"static"}:       # `float t = expr`: judge the initialiser as `t = expr`
        t = t[t.index("=") - 1:]
    # a leading `type name =` declaration is a statement-level edit, not judged here
    p = P(t)
    e, k = p.expr(0, 0)
    if k != len(t):
        raise Unreadable("trailing")
    return canon(e)


def _texts(toks):
    return [t.text for t in toks]


BOUND = {";", "{", "}"}


def value_ok(old, new):
    """(ok, why). ok is False only when both sides of the changed expression window are readable and differ."""
    a, b = _texts(old), _texts(new)
    n = min(len(a), len(b))
    lo = 0
    while lo < n and a[lo] == b[lo]:
        lo += 1
    if lo == len(a) == len(b):
        return True, "same"
    hi = 0
    while hi < n - lo and a[-1 - hi] == b[-1 - hi]:
        hi += 1
    ea, eb = len(a) - hi, len(b) - hi            # changed windows a[lo:ea], b[lo:eb]
    s = lo
    while s > 0 and a[s - 1] not in BOUND:
        s -= 1
    ra, rb = ea, eb
    while ra < len(a) and a[ra] not in BOUND:
        ra += 1
    while rb < len(b) and b[rb] not in BOUND:
        rb += 1
    wa, wb = a[s:ra], b[s:rb]
    if any(x in BOUND for x in a[lo:ea]) or any(x in BOUND for x in b[lo:eb]):
        return True, "skip: statement-level edit"
    try:
        ca, cb = parse_window(wa), parse_window(wb)
    except Unreadable as ex:
        return True, "skip: unreadable (%s)" % ex
    except (IndexError, RecursionError):
        return True, "skip: unreadable"
    if ca == cb:
        return True, "equal"
    return False, "VALUE CHANGED: %s  ->  %s" % (" ".join(wa), " ".join(wb))


# Passes whose edit is a deliberate substitution / type change / restructuring that a window parse cannot judge:
# they are left to equiv.py. Every other pass (operand and expression shuffles) must be value-equivalent.
EXEMPT = {"add_cast", "cmp_sign", "fp_cast", "cast_variant", "fp_suffix", "fp_local_type", "local_type",
          "lm_dup_expr", "lm_single_exit", "cond_style", "lm_call_temp", "lm_global_local", "lm_param_reuse"}


def guard(pass_name, old, new):
    """True when the variant may be kept"""
    if pass_name in EXEMPT:
        return True
    return value_ok(old, new)[0]
