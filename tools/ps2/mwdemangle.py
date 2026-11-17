"""Demangler for the Metrowerks CodeWarrior (cfront / gcc-2 style) names of the PS2 build.

    name__<qual>[C]F<params>     member function (C = const method)
    name__F<params>              free function
    __ct / __dt / __as / __pl ...  constructors, destructors, operators
    <qual> = <len><id> | Q<n><len><id>...   (templates: <len><id<args>> kept verbatim)
    types: v i f d c s l x b w e(...) U/S prefix, P ptr, R ref, C const, V volatile,
           A<n>_<t> array, F<params>_<ret> function, M<qual><t> member pointer,
           T<k> / N<n><k> repeat earlier parameter(s)

demangle(s) -> "Class::method(params) const" in the map's own spelling, or None.
parse(s)    -> dict(cls, method, params=[...], const=bool, kind=ctor|dtor|op|method|func) or None.
"""
import re

OPS = {
    "as": "operator=", "eq": "operator==", "ne": "operator!=", "pl": "operator+", "mi": "operator-",
    "ml": "operator*", "dv": "operator/", "md": "operator%", "apl": "operator+=", "ami": "operator-=",
    "amu": "operator*=", "adv": "operator/=", "amd": "operator%=", "vc": "operator[]", "cl": "operator()",
    "nw": "operator new", "dl": "operator delete", "nwa": "operator new[]", "dla": "operator delete[]",
    "rf": "operator->", "lt": "operator<", "gt": "operator>", "le": "operator<=", "ge": "operator>=",
    "nt": "operator!", "aa": "operator&&", "oo": "operator||", "ls": "operator<<", "rs": "operator>>",
    "als": "operator<<=", "ars": "operator>>=", "er": "operator^", "ad": "operator&", "or": "operator|",
    "aer": "operator^=", "aad": "operator&=", "aor": "operator|=", "co": "operator~", "pp": "operator++",
    "mm": "operator--", "cm": "operator,", "rm": "operator->*",
}
BASIC = {"v": "void", "i": "int", "f": "float", "d": "double", "c": "char", "s": "short", "l": "long",
         "x": "long long", "b": "bool", "w": "wchar_t", "e": "...", "r": "long double"}


class Fail(Exception):
    pass


class P:
    def __init__(self, s, i=0):
        self.s, self.i = s, i

    def peek(self):
        return self.s[self.i] if self.i < len(self.s) else ""

    def take(self, n=1):
        r = self.s[self.i:self.i + n]
        if len(r) < n:
            raise Fail()
        self.i += n
        return r

    def num(self):
        m = re.match(r"\d+", self.s[self.i:])
        if not m:
            raise Fail()
        self.i += len(m.group(0))
        return int(m.group(0))


def _ident(p):
    n = p.num()
    s = p.take(n)
    return _fix_template(s)


def _fix_template(s):
    # template args inside an identifier are themselves mangled types: cList<6Vector> -> cList<Vector>
    if "<" not in s:
        return s
    head, rest = s.split("<", 1)
    if not rest.endswith(">"):
        return s
    inner = rest[:-1]
    out = []
    q = P(inner)
    try:
        while q.i < len(inner):
            if q.peek() == ",":
                q.take()
                continue
            if q.peek().isdigit() or q.peek() == "-":
                m = re.match(r"-?\d+", inner[q.i:])
                # a number argument: either a value or a length-prefixed name
                pass
            out.append(_type(q, []))
        return head + "<" + ",".join(out) + ">"
    except Fail:
        return s


def _qual(p):
    if p.peek() == "Q":
        p.take()
        n = int(p.take())
        if n == 0:
            raise Fail()
        return "::".join(_ident(p) for _ in range(n))
    return _ident(p)


def _type(p, prev):
    c = p.peek()
    if c == "C":
        p.take()
        t = _type(p, prev)
        return _cv(t, "const")
    if c == "V":
        p.take()
        return _cv(_type(p, prev), "volatile")
    if c == "P":
        p.take()
        return _ptr(_type(p, prev), "*")
    if c == "R":
        p.take()
        return _ptr(_type(p, prev), "&")
    if c == "U":
        p.take()
        return "unsigned " + BASIC[p.take()]
    if c == "S":
        p.take()
        return "signed " + BASIC[p.take()]
    if c in BASIC:
        p.take()
        return BASIC[c]
    if c.isdigit() or c == "Q":
        return _qual(p)
    if c == "A":
        p.take()
        n = p.num()
        if p.take() != "_":
            raise Fail()
        return _type(p, prev) + "[%d]" % n
    if c == "F":
        p.take()
        params = _params(p, stop="_")
        p.take()  # _
        ret = _type(p, prev)
        return "%s (*)(%s)" % (ret, ",".join(params))
    if c == "M":
        p.take()
        cls = _qual(p)
        t = _type(p, prev)
        return t.replace("(*)", "(%s::*)" % cls) if "(*)" in t else "%s %s::*" % (t, cls)
    raise Fail()


def _cv(t, q):
    if t.endswith("*") or t.endswith("&"):
        return t + " " + q if False else "%s %s" % (t, q) if t.endswith("*") else "%s %s" % (q, t)
    return "%s %s" % (q, t)


def _ptr(t, k):
    if "(*)" in t:
        return t.replace("(*)", "(*%s)" % k) if k == "*" else t.replace("(*)", "(*&)")
    return t + k


def _params(p, stop=None):
    out = []
    while p.i < len(p.s) and p.peek() != stop:
        c = p.peek()
        if c == "T":
            p.take()
            k = int(p.take())
            out.append(out[k - 1])
            continue
        if c == "N":
            p.take()
            n = int(p.take())
            k = int(p.take())
            out.extend([out[k - 1]] * n)
            continue
        out.append(_type(p, out))
    return out


def _parse_rest(name, rest):
    """rest = what follows the '__' separator."""
    p = P(rest)
    cls = None
    if p.peek() != "F":
        cls = _qual(p)
    const = False
    if p.peek() == "C":
        p.take()
        const = True
    if p.peek() != "F":
        if p.i == len(rest) and cls is not None:
            # static data member / no signature
            return dict(cls=cls, method=name, params=None, const=False, kind="data")
        raise Fail()
    p.take()
    params = _params(p)
    if p.i != len(rest):
        raise Fail()
    if params == ["void"]:
        params = []
    kind = "func" if cls is None else "method"
    meth = name
    if name == "__ct":
        meth, kind = cls.split("::")[-1].split("<")[0], "ctor"
    elif name == "__dt":
        meth, kind = "~" + cls.split("::")[-1].split("<")[0], "dtor"
    elif name.startswith("__op"):
        q = P(name[4:])
        meth, kind = "operator " + _type(q, []), "op"
    elif name.startswith("__") and name[2:] in OPS:
        meth, kind = OPS[name[2:]], "op"
    return dict(cls=cls, method=meth, params=params, const=const, kind=kind)


def parse(s):
    if s.startswith(".mwcats_"):
        s = s[len(".mwcats_"):]
    # find a '__' separator after the name (names may themselves start with / contain '__')
    start = 0
    while True:
        k = s.find("__", start if start else (2 if s.startswith("__") else 1))
        if k < 0:
            return None
        # extend over runs of underscores: name 'foo_' + '__' ...
        name, rest = s[:k], s[k + 2:]
        if name:
            try:
                return _parse_rest(name, rest)
            except (Fail, KeyError, ValueError, IndexError):
                pass
        start = k + 1


def demangle(s):
    r = parse(s)
    if r is None or r["params"] is None:
        return None
    q = (r["cls"] + "::") if r["cls"] else ""
    return "%s%s(%s)%s" % (q, r["method"], ",".join(r["params"]), " const" if r["const"] else "")


def norm(s):
    return re.sub(r"\s+", "", s)


def parse_demangled(s):
    """Split the map's demangled spelling 'A::B::m(int,const X&) const' into parts."""
    const = s.endswith(" const")
    if const:
        s = s[:-6]
    if "(" not in s:
        return None
    # the parameter list is the last top-level (...)
    depth = 0
    k = None
    for i in range(len(s) - 1, -1, -1):
        if s[i] == ")":
            depth += 1
        elif s[i] == "(":
            depth -= 1
            if depth == 0:
                k = i
                break
    if k is None:
        return None
    head, args = s[:k], s[k + 1:-1]
    params, depth, cur = [], 0, ""
    for ch in args:
        if ch in "<(":
            depth += 1
        elif ch in ">)":
            depth -= 1
        if ch == "," and depth == 0:
            params.append(cur)
            cur = ""
        else:
            cur += ch
    if cur:
        params.append(cur)
    if params == ["void"]:
        params = []
    # split head at the last top-level '::' (ignoring template args and 'operator::')
    depth, cut = 0, None
    for i in range(len(head) - 1):
        if head[i] == "<":
            depth += 1
        elif head[i] == ">":
            depth -= 1
        elif head[i:i + 2] == "::" and depth == 0:
            cut = i
    cls, meth = (head[:cut], head[cut + 2:]) if cut is not None else (None, head)
    return dict(cls=cls, method=meth, params=params, const=const)


if __name__ == "__main__":
    import sys
    for a in sys.argv[1:]:
        print(a, "->", demangle(a), parse(a))
