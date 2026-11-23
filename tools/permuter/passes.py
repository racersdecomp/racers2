"""Mutation passes over one function body.

A pass is fn(ctx) -> new token list for the body, or None when it found no site. It must pick ONE
random site (ctx.rng) and apply one rewrite. Registry entries: Pass(name, fn, preserving, fp, weight)
  preserving  True = meaning-preserving for every input (given the side conditions the pass checks)
              False = may change behaviour (type changes): only with --unsafe
  fp          True = the pass may reorder/rewrite floating-point operands: only with --fp
              (x87 operand order and spill points are semantics for this code base)
Add a pass: write fn(ctx), append a Pass(...) to PASSES, run `perm.sh selftest` (parses and
mutates every annotated function in src/ and reports crash/no-site counts per pass).
"""
from . import source as S

COMMUTATIVE = {"+", "*", "&", "|", "^", "==", "!="}
FLIP = {"<": ">", ">": "<", "<=": ">=", ">=": "<=", "==": "==", "!=": "!="}
NEGATE = {"<": ">=", ">=": "<", ">": "<=", "<=": ">", "==": "!=", "!=": "=="}


class Pass:
    def __init__(self, name, fn, preserving=True, fp=False, weight=1.0):
        self.name, self.fn, self.preserving, self.fp, self.weight = name, fn, preserving, fp, weight


class Ctx:
    def __init__(self, toks, tinfo, rng, params=(), allow_fp=False, allow_unsafe=False):
        self.toks = toks
        self.ti = tinfo
        self.rng = rng
        self.allow_fp = allow_fp
        self.allow_unsafe = allow_unsafe
        self.types = tinfo.type_names
        self.root = S.Parser(toks, self.types).block(0)
        self.locals = dict(params)
        self.decls = []
        parser = S.Parser(toks, self.types)
        for st, par in self.root.walk():
            d0 = None
            if st.kind == "for" and st.init[1] > st.init[0]:
                try:
                    d0 = parser.decl(st.init[0], st.init[1])
                except (S.ParseError, IndexError):
                    d0 = None
            if st.kind == "decl" or d0 is not None:
                if d0 is None:
                    self.decls.append((st, par))
                else:
                    st = d0
                k = tinfo.kind_of_type(S.text_of(toks, st.type_lo, st.type_hi), "", tinfo.typedef_kind)
                for d in st.names:
                    kk = "fp" if k == "fp" else ("ptr" if d["ptr"] else ("arr" if d["arr"] else k))
                    self.locals[d["name"]] = kk
        self._exprs = None

    # ---- helpers
    def expr(self, lo, hi):
        return S.parse_expr(self.toks, lo, hi, self.types)

    def all_exprs(self):
        """[(Expr root, stmt)] for every expression slot that parses."""
        if self._exprs is None:
            out = []
            for st, _ in self.root.walk():
                rngs = []
                if st.kind in ("expr", "return"):
                    rngs.append(st.expr)
                elif st.kind in ("if", "while", "do", "switch"):
                    rngs.append(st.cond)
                elif st.kind == "for":
                    rngs += [st.init, st.cond, st.step]
                elif st.kind == "decl":
                    for d in st.names:
                        if d["init"] and d["init"][2] == "=":
                            rngs.append(d["init"][:2])
                for lo, hi in rngs:
                    if hi > lo:
                        try:
                            out.append((self.expr(lo, hi), st))
                        except (S.ParseError, KeyError, IndexError, RecursionError):
                            pass
            self._exprs = out
        return self._exprs

    def kind(self, e):
        """int / ptr / fp / obj / unknown for an expression (name-based, conservative)."""
        t = self.toks
        if e.kind == "atom":
            tk = t[e.lo]
            if tk.kind == "num":
                x = tk.text.lower()
                if not x.startswith("0x") and ("." in x or "e" in x or x.endswith("f")):
                    return "fp"
                return "int"
            if tk.kind == "chr":
                return "int"
            if tk.kind == "str":
                return "ptr"
            nm = t[e.hi - 1].text
            if nm in self.locals:
                k = self.locals[nm]
                return "ptr" if k == "arr" else k
            if nm in ("this", "NULL", "true", "false"):
                return "ptr" if nm == "this" else "int"
            return self.ti.kind_of(nm)
        if e.kind == "paren":
            return self.kind(e.kids[0])
        if e.kind == "member":
            return self.ti.kind_of(t[e.hi - 1].text)
        if e.kind == "cast":
            lo, hi = e.op
            ty = S.text_of(t, lo + 1, hi - 1)
            base = ty.replace("*", " ").split()
            k = self.ti.kind_of_type(" ".join(base), "*" if "*" in ty else "", self.ti.typedef_kind)
            return k if k != "void" else "unknown"
        if e.kind == "index":
            b = self.kind(e.kids[0])
            if b == "fp":
                return "fp"
            base = e.kids[0]
            nm = t[base.hi - 1].text if base.kind in ("atom", "member") else None
            if nm and self.locals.get(nm) == "arr":
                return "unknown"
            return "unknown"
        if e.kind == "un":
            if e.op == "!":
                return "int"
            if e.op == "&":
                return "ptr"
            if e.op == "*":
                b = self.kind(e.kids[0])
                return "fp" if b == "fp" else "unknown"
            return self.kind(e.kids[0])
        if e.kind == "post":
            return self.kind(e.kids[0])
        if e.kind == "sizeof":
            return "int"
        if e.kind == "call":
            f = e.kids[0]
            nm = t[f.hi - 1].text
            if nm in S.BUILTIN_TYPES:
                return self.ti.kind_of_type(nm, "")
            return self.ti.kind_of(nm)
        if e.kind == "bin":
            a, b = self.kind(e.kids[0]), self.kind(e.kids[1])
            if e.op in ("<", ">", "<=", ">=", "==", "!=", "&&", "||"):
                return "int"
            if e.op in S.ASSIGN_OPS:
                return a
            if "fp" in (a, b):
                return "fp"
            if "obj" in (a, b) or "unknown" in (a, b):
                return "unknown"
            if "ptr" in (a, b):
                return "ptr"
            return "int"
        if e.kind == "tern":
            a, b = self.kind(e.kids[1]), self.kind(e.kids[2])
            return a if a == b else ("fp" if "fp" in (a, b) else "unknown")
        return "unknown"

    def int_only(self, e):
        """No float, class or unknown-typed value anywhere in e (operand order is then free)."""
        for n, _ in e.walk():
            if n.kind in ("atom", "member", "index", "call", "cast", "un"):
                if self.kind(n) not in ("int", "ptr"):
                    return False
        return True

    def order_ok(self, e):
        """Operands of the binary node e may swap: both are integer/pointer valued (what happens
        inside a pure operand, float or not, does not depend on the order), or --fp."""
        if self.allow_fp:
            return True
        if e.kind == "bin":
            return all(self.kind(k) in ("int", "ptr") for k in e.kids)
        return self.int_only(e)

    def pure(self, e):
        return not S.has_side_effects(self.toks, e)

    def splice(self, lo, hi, new):
        new = list(new)
        if new:
            new[0] = S.clone(new[0], self.toks[lo].ws if lo < len(self.toks) else " ")
        return self.toks[:lo] + new + self.toks[hi:]

    def sub(self, lo, hi):
        """copy of toks[lo:hi] with the first token's leading whitespace collapsed"""
        out = [S.clone(t) for t in self.toks[lo:hi]]
        if out:
            out[0].ws = " "
        return out

    def stmts(self, kinds=None):
        return [(st, p) for st, p in self.root.walk() if kinds is None or st.kind in kinds]

    def pick(self, items):
        return self.rng.choice(items) if items else None


def T(text):
    return S.new_toks(text)


def paren_if(ctx, e, minp):
    toks = ctx.sub(e.lo, e.hi)
    if e.prec() <= minp:
        return T("(") + toks + T(")")
    return toks


# ---------------------------------------------------------------------------------------- passes

def p_commute(ctx):
    sites = []
    for root, _ in ctx.all_exprs():
        for n, _p in root.walk():
            if n.kind == "bin" and n.op in COMMUTATIVE and ctx.pure(n) and ctx.order_ok(n):
                if n.op in ("+",) and "ptr" in (ctx.kind(n.kids[0]), ctx.kind(n.kids[1])):
                    pass  # p + i == i + p in C, fine
                sites.append(n)
    n = ctx.pick(sites)
    if n is None:
        return None
    a, b = n.kids
    p = BINP(n.op)
    new = paren_if(ctx, b, p - 1 if b.kind == "bin" and b.op == n.op and n.op in ("+", "*") else p) + T(n.op) + paren_if(ctx, a, p)
    return ctx.splice(n.lo, n.hi, new)


def BINP(op):
    return S.BINARY_PREC[op]


def p_flip_compare(ctx):
    sites = []
    for root, _ in ctx.all_exprs():
        for n, _p in root.walk():
            if n.kind == "bin" and n.op in ("<", ">", "<=", ">=") and ctx.pure(n) and ctx.order_ok(n):
                sites.append(n)
    n = ctx.pick(sites)
    if n is None:
        return None
    a, b = n.kids
    p = BINP(n.op)
    return ctx.splice(n.lo, n.hi, paren_if(ctx, b, p) + T(FLIP[n.op]) + paren_if(ctx, a, p))


def negate(ctx, e):
    """tokens of !(e), simplified for integer comparisons / && || (De Morgan)."""
    if e.kind == "paren":
        return negate(ctx, e.kids[0])
    if e.kind == "bin" and e.op in NEGATE and (ctx.int_only(e) or e.op in ("==", "!=")):
        a, b = e.kids
        p = BINP(e.op)
        return paren_if(ctx, a, p - 1) + T(NEGATE[e.op]) + paren_if(ctx, b, p)
    if e.kind == "un" and e.op == "!":
        inner = e.kids[0]
        return ctx.sub(inner.lo, inner.hi)
    return T("!(") + ctx.sub(e.lo, e.hi) + T(")")


def p_swap_if_else(ctx):
    sites = [st for st, _ in ctx.stmts(("if",)) if st.els is not None]
    st = ctx.pick(sites)
    if st is None:
        return None
    try:
        c = ctx.expr(*st.cond)
    except S.ParseError:
        return None
    then = ctx.sub(st.then.lo, st.then.hi)
    els = ctx.sub(st.els.lo, st.els.hi)
    if st.els.kind == "if":
        els = T("{") + els + T("}")
    if st.then.kind != "block":
        then = T("{") + then + T("}")
    new = T("if (") + negate(ctx, c) + T(")") + els + T("else") + then
    return ctx.splice(st.lo, st.hi, new)


def p_negate_cond_style(ctx):
    """`if (x)` <-> `if (x != 0)`, `if (!x)` <-> `if (x == 0)` on integer/pointer conditions."""
    sites = []
    for st, _ in ctx.stmts(("if", "while", "do", "for")):
        rng = st.cond
        if rng[1] <= rng[0]:
            continue
        try:
            e = ctx.expr(*rng)
        except S.ParseError:
            continue
        for n, par in e.walk():
            if par is not None and not (par.kind == "bin" and par.op in ("&&", "||")) and not (par.kind == "paren"):
                continue
            if n.kind == "bin" and n.op in ("!=", "==") and ctx.toks[n.kids[1].lo].text == "0" and n.kids[1].hi - n.kids[1].lo == 1 \
                    and ctx.kind(n.kids[0]) in ("int", "ptr"):
                sites.append(("drop", n))
            elif n.kind == "un" and n.op == "!" and ctx.kind(n.kids[0]) in ("int", "ptr"):
                sites.append(("eq0", n))
            elif n.kind in ("atom", "member", "index") and ctx.kind(n) in ("int", "ptr"):
                sites.append(("ne0", n))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, n = s
    if how == "drop":
        a = n.kids[0]
        new = (T("!") + paren_if(ctx, a, 15)) if n.op == "==" else paren_if(ctx, a, 15)
    elif how == "eq0":
        new = paren_if(ctx, n.kids[0], 9) + T("== 0")
    else:
        new = ctx.sub(n.lo, n.hi) + T("!= 0")
        new = T("(") + new + T(")")
    return ctx.splice(n.lo, n.hi, new)


def p_reorder_decls(ctx):
    """Swap two declarations in the same block (stack slot order follows declaration order in VC6).
    Allowed when neither initialiser reads a name the other declares and both are pure."""
    sites = []
    for st, _ in ctx.stmts(("block",)):
        ds = [i for i, s in enumerate(st.body) if s.kind == "decl" and not s.static]
        for x in range(len(ds)):
            for y in range(x + 1, len(ds)):
                sites.append((st, ds[x], ds[y]))
    s = ctx.pick(sites)
    if s is None:
        return None
    blk, i, j = s
    a, b = blk.body[i], blk.body[j]
    if not (decl_movable(ctx, a, blk, i, j) and decl_movable(ctx, b, blk, i, j)):
        return None
    if {x["name"] for x in a.names} & names_in(ctx, b):
        return None
    # move b to before a (rotation keeps the statements in between in order)
    ta = ctx.sub(a.lo, a.hi)
    tb = ctx.sub(b.lo, b.hi)
    mid = ctx.toks[a.hi:b.lo]
    new = tb + mid + ta
    if ctx.rng.random() < 0.5:
        new = tb + ta + mid
    return ctx.splice(a.lo, b.hi, new)


def scalar_decl(ctx, d):
    """Declaration of builtin / pointer / array-of-builtin locals only (no constructors run)."""
    k = ctx.ti.kind_of_type(S.text_of(ctx.toks, d.type_lo, d.type_hi), "", ctx.ti.typedef_kind)
    return all(x["ptr"] or k in ("int", "fp", "ptr") for x in d.names) and not d.static


def stmt_writes(ctx, s):
    """Any store, call or ++/-- in statement s (conservative: memory may change)."""
    for q in range(s.lo, s.hi):
        x = ctx.toks[q].text
        if x in S.ASSIGN_OPS or x in ("++", "--"):
            return True
        if x == "(" and q > s.lo and ctx.toks[q - 1].kind == "id" and ctx.toks[q - 1].text not in S.KEYWORDS:
            return True
    return False


def names_in(ctx, s):
    return {t.text for t in ctx.toks[s.lo:s.hi] if t.kind == "id"}


def decl_movable(ctx, d, blk, i, j):
    """d (blk.body[i] or blk.body[j]) may move anywhere within body[i..j]: its names are not used by
    the statements in between (no shadowing surprises), and its initialiser (pure) reads nothing those
    statements can change."""
    if not scalar_decl(ctx, d):
        return False
    names = {x["name"] for x in d.names}
    between = [blk.body[k] for k in range(i, j + 1) if blk.body[k] is not d]
    for s in between:
        if names & names_in(ctx, s):
            return False
    for x in d.names:
        if x["init"]:
            lo, hi, how = x["init"]
            if how == "ctor":
                return False
            try:
                e = ctx.expr(lo, hi)
            except S.ParseError:
                return False
            if not ctx.pure(e):
                return False
            ids = set(S.idents(ctx.toks, e))
            for s in between:
                if ids & names_in(ctx, s) and stmt_writes(ctx, s):
                    return False
                if s.kind != "decl" and stmt_writes(ctx, s) and reads_memory(ctx, e):
                    return False
    return True


def reads_memory(ctx, e):
    """e reads something other than locals/parameters/constants."""
    for n, _ in e.walk():
        if n.kind in ("member", "index") or (n.kind == "un" and n.op == "*"):
            return True
        if n.kind == "atom" and ctx.toks[n.lo].kind == "id":
            nm = ctx.toks[n.hi - 1].text
            if nm not in ctx.locals and nm not in ctx.ti.enum_consts and nm not in ("NULL", "true", "false"):
                return True
    return False


def p_split_decl_init(ctx):
    """`T x = e;` -> `T x; x = e;` (builtin/pointer types only) and the reverse merge."""
    sites = []
    for st, par in ctx.stmts(("decl",)):
        if len(st.names) == 1 and not st.static and st.names[0]["init"] and st.names[0]["init"][2] == "=" \
                and not st.names[0]["arr"] and "const" not in [t.text for t in ctx.toks[st.type_lo:st.type_hi]] \
                and (st.tname in S.BUILTIN_TYPES or st.names[0]["ptr"] or ctx.ti.kind_of_type(st.tname, "", ctx.ti.typedef_kind) in ("int", "fp")):
            if ctx.toks[st.names[0]["name_i"] - 1].text == "&":
                continue
            sites.append(("split", st, par))
    for st, _ in ctx.stmts(("block",)):
        for i in range(len(st.body) - 1):
            a, b = st.body[i], st.body[i + 1]
            if a.kind == "decl" and len(a.names) == 1 and not a.names[0]["init"] and not a.static and b.kind == "expr" \
                    and ctx.toks[b.lo].text == a.names[0]["name"] and ctx.toks[b.lo + 1].text == "=" \
                    and not a.names[0]["arr"]:
                try:
                    e = ctx.expr(b.lo + 2, b.hi - 1)
                except S.ParseError:
                    continue
                if a.names[0]["name"] in S.idents(ctx.toks, e):
                    continue
                sites.append(("merge", a, b))
    s = ctx.pick(sites)
    if s is None:
        return None
    if s[0] == "split":
        st = s[1]
        d = st.names[0]
        lo, hi, _ = d["init"]
        new = ctx.sub(st.lo, lo - 1) + T(";") + T(d["name"] + " =") + ctx.sub(lo, hi) + T(";")
        return ctx.splice(st.lo, st.hi, new)
    a, b = s[1], s[2]
    new = ctx.sub(a.lo, a.hi - 1) + T("=") + ctx.sub(b.lo + 2, b.hi)
    return ctx.splice(a.lo, b.hi, new)


def p_incdec(ctx):
    """i++ / ++i / i += 1 / i = i + 1 in statement position (expression statement or for step)."""
    sites = []
    for st, _ in ctx.stmts(("expr", "for")):
        rng = st.expr if st.kind == "expr" else st.step
        if rng[1] <= rng[0]:
            continue
        try:
            e = ctx.expr(*rng)
        except S.ParseError:
            continue
        parts = [e]
        if e.kind == "bin" and e.op == ",":
            parts = list(e.kids)
        for n in parts:
            if n.kind in ("post", "un") and n.op in ("++", "--"):
                sites.append(n)
            elif n.kind == "bin" and n.op in ("+=", "-=") and ctx.toks[n.kids[1].lo].text == "1" and n.kids[1].hi - n.kids[1].lo == 1:
                sites.append(n)
    n = ctx.pick(sites)
    if n is None:
        return None
    if n.kind in ("post", "un"):
        v = n.kids[0]
        op = n.op
    else:
        v = n.kids[0]
        op = "++" if n.op == "+=" else "--"
    if not ctx.pure(v) or ctx.kind(v) not in ("int", "ptr"):
        return None
    vt = ctx.sub(v.lo, v.hi)
    forms = [vt + T(op), T(op) + vt, vt + T(op[0] + "= 1")]
    cur = S.text_of(ctx.toks, n.lo, n.hi)
    forms = [f for f in forms if " ".join(t.text for t in f) != cur]
    return ctx.splice(n.lo, n.hi, ctx.rng.choice(forms))


def has_continue(ctx, st):
    """`continue` that binds to st's loop (not to a nested loop)."""
    def walk(s, top):
        if s.kind == "continue":
            return True
        if not top and s.kind in ("for", "while", "do"):
            return False
        return any(walk(c, False) for c in s.children())
    return walk(st.body, False) or st.body.kind == "continue"


def p_loop_form(ctx):
    sites = [(st, p) for st, p in ctx.stmts(("for", "while")) if p is not None and p.kind == "block"]
    s = ctx.pick(sites)
    if s is None:
        return None
    st, _ = s
    body = ctx.sub(st.body.lo, st.body.hi)
    if st.body.kind != "block":
        body = T("{") + body + T("}")
    if st.kind == "for":
        if has_continue(ctx, st):
            return None
        init = ctx.sub(*st.init)
        cond = ctx.sub(*st.cond) or T("1")
        step = ctx.sub(*st.step)
        r = ctx.rng.random()
        inner = body[1:-1]
        tail = (step + T(";")) if step else []
        if r < 0.5:
            new = T("{") + (init + T(";") if init else []) + T("while (") + cond + T(") {") + inner + tail + T("} }")
        else:
            # guarded do-while: `init; if (cond) do { body; step; } while (cond);`
            new = T("{") + (init + T(";") if init else []) + T("if (") + cond + T(") do {") + inner + tail + \
                T("} while (") + cond + T("); }")
        if init and any(t.text in S.BUILTIN_TYPES for t in init):
            return None  # declaration in for-init would change scope semantics in VC6 (it leaks) - skip
        return ctx.splice(st.lo, st.hi, new)
    cond = ctx.sub(*st.cond)
    if ctx.rng.random() < 0.5:
        new = T("for (;") + cond + T(";)") + body
    else:
        new = T("if (") + cond + T(") do") + body + T("while (") + cond + T(");")
        try:
            if not ctx.pure(ctx.expr(*st.cond)):
                return None
        except S.ParseError:
            return None
    return ctx.splice(st.lo, st.hi, new)


def p_and_chain(ctx):
    """`if (a && b) S` (no else) <-> `if (a) { if (b) S }`."""
    sites = []
    for st, _ in ctx.stmts(("if",)):
        if st.els is not None:
            continue
        try:
            e = ctx.expr(*st.cond)
        except S.ParseError:
            continue
        while e.kind == "paren":
            e = e.kids[0]
        if e.kind == "bin" and e.op == "&&":
            sites.append(("split", st, e))
        th = st.then
        if th.kind == "block" and len(th.body) == 1:
            th = th.body[0]
        if th.kind == "if" and th.els is None:
            sites.append(("merge", st, th))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, st, x = s
    if how == "split":
        a, b = x.kids
        new = T("if (") + ctx.sub(a.lo, a.hi) + T(") { if (") + ctx.sub(b.lo, b.hi) + T(")") + \
            ctx.sub(st.then.lo, st.then.hi) + T("}")
        return ctx.splice(st.lo, st.hi, new)
    inner = x
    new = T("if ((") + ctx.sub(*st.cond) + T(") && (") + ctx.sub(*inner.cond) + T("))") + ctx.sub(inner.then.lo, inner.then.hi)
    return ctx.splice(st.lo, st.hi, new)


def p_switch_order(ctx):
    """Swap two case groups of a switch when both end in break/return/continue/goto (no fallthrough)."""
    sites = []
    for st, _ in ctx.stmts(("switch",)):
        if st.body.kind != "block":
            continue
        groups = []
        cur = None
        for s in st.body.body:
            if s.kind in ("case", "default"):
                if cur is None or cur["closed"] or cur["stmts"]:
                    cur = dict(lo=s.lo, hi=s.hi, closed=False, stmts=0)
                    groups.append(cur)
                cur["hi"] = s.hi
            elif cur is not None:
                cur["hi"] = s.hi
                cur["stmts"] += 1
                cur["closed"] = s.kind in ("break", "return", "continue", "goto")
        if len(groups) >= 2 and all(g["closed"] for g in groups[:-1]):
            last_ok = groups[-1]["closed"]
            n = len(groups) if last_ok else len(groups) - 1
            for i in range(n):
                for j in range(i + 1, n):
                    sites.append((groups[i], groups[j]))
    s = ctx.pick(sites)
    if s is None:
        return None
    a, b = s
    new = ctx.sub(b["lo"], b["hi"]) + ctx.toks[a["hi"]:b["lo"]] + ctx.sub(a["lo"], a["hi"])
    return ctx.splice(a["lo"], b["hi"], new)


def p_compound_assign(ctx):
    """`x = x op e` <-> `x op= e` (integer x, pure x)."""
    sites = []
    for root, _ in ctx.all_exprs():
        for n, _p in root.walk():
            if n.kind == "bin" and n.op in ("+=", "-=", "*=", "&=", "|=", "^=", "<<=", ">>=") and ctx.pure(n.kids[0]) \
                    and ctx.kind(n.kids[0]) in ("int", "ptr", "fp"):
                sites.append(("expand", n))
            if n.kind == "bin" and n.op == "=" and n.kids[1].kind == "bin" and n.kids[1].op in ("+", "-", "*", "&", "|", "^", "<<", ">>"):
                a = n.kids[0]
                l = n.kids[1].kids[0]
                if S.text_of(ctx.toks, a.lo, a.hi) == S.text_of(ctx.toks, l.lo, l.hi) and ctx.pure(a) and \
                        ctx.kind(a) in ("int", "ptr", "fp"):
                    sites.append(("contract", n))
                rr = n.kids[1].kids[1]
                if n.kids[1].op in ("+", "*", "&", "|", "^") and S.text_of(ctx.toks, a.lo, a.hi) == S.text_of(ctx.toks, rr.lo, rr.hi) \
                        and ctx.pure(a) and ctx.kind(a) == "int" and ctx.pure(l):
                    sites.append(("contract_r", n))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, n = s
    a = n.kids[0]
    if how == "contract_r":
        r = n.kids[1]
        return ctx.splice(n.lo, n.hi, ctx.sub(a.lo, a.hi) + T(r.op + "=") + paren_if(ctx, r.kids[0], BINP(r.op)))
    if how == "expand":
        op = n.op[:-1]
        new = ctx.sub(a.lo, a.hi) + T("=") + ctx.sub(a.lo, a.hi) + T(op) + paren_if(ctx, n.kids[1], BINP(op))
    else:
        r = n.kids[1]
        new = ctx.sub(a.lo, a.hi) + T(r.op + "=") + ctx.sub(r.kids[1].lo, r.kids[1].hi)
    return ctx.splice(n.lo, n.hi, new)


def p_ternary(ctx):
    """`x = c ? a : b;` <-> `if (c) x = a; else x = b;`"""
    sites = []
    for st, par in ctx.stmts(("expr",)):
        try:
            e = ctx.expr(*st.expr)
        except S.ParseError:
            continue
        if e.kind == "bin" and e.op == "=" and e.kids[1].kind == "tern" and ctx.pure(e.kids[0]):
            sites.append(("to_if", st, e))
    for st, par in ctx.stmts(("if",)):
        if st.els is None:
            continue
        a, b = st.then, st.els
        if a.kind == "block" and len(a.body) == 1:
            a = a.body[0]
        if b.kind == "block" and len(b.body) == 1:
            b = b.body[0]
        if a.kind == b.kind == "expr":
            try:
                ea, eb = ctx.expr(*a.expr), ctx.expr(*b.expr)
            except S.ParseError:
                continue
            if ea.kind == eb.kind == "bin" and ea.op == eb.op == "=" and \
                    S.text_of(ctx.toks, ea.kids[0].lo, ea.kids[0].hi) == S.text_of(ctx.toks, eb.kids[0].lo, eb.kids[0].hi) \
                    and ctx.pure(ea.kids[0]):
                k1, k2 = ctx.kind(ea.kids[1]), ctx.kind(eb.kids[1])
                if k1 == k2 and k1 in ("int", "ptr", "fp"):
                    sites.append(("to_tern", st, (ea, eb)))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, st, x = s
    if how == "to_if":
        lhs = ctx.sub(x.kids[0].lo, x.kids[0].hi)
        c, a, b = x.kids[1].kids
        new = T("if (") + ctx.sub(c.lo, c.hi) + T(")") + lhs + T("=") + ctx.sub(a.lo, a.hi) + T("; else") + \
            [S.clone(t) for t in lhs] + T("=") + ctx.sub(b.lo, b.hi) + T(";")
        return ctx.splice(st.lo, st.hi, new)
    ea, eb = x
    new = ctx.sub(ea.kids[0].lo, ea.kids[0].hi) + T("= (") + ctx.sub(*st.cond) + T(") ?") + \
        paren_if(ctx, ea.kids[1], 3) + T(":") + paren_if(ctx, eb.kids[1], 3) + T(";")
    return ctx.splice(st.lo, st.hi, new)


def p_inline_temp(ctx):
    """Eliminate a temporary: `T t = e; S(t)` with t used exactly once in the next statement and e
    pure, nothing in between -> `S(e)`; the declaration disappears."""
    sites = []
    for st, _ in ctx.stmts(("block",)):
        for i in range(len(st.body) - 1):
            d, nx = st.body[i], st.body[i + 1]
            if d.kind != "decl" or len(d.names) != 1 or d.static or not d.names[0]["init"] or d.names[0]["init"][2] != "=":
                continue
            nm = d.names[0]["name"]
            uses_next = [k for k in range(nx.lo, nx.hi) if ctx.toks[k].text == nm]
            rest_uses = [k for s in st.body[i + 2:] for k in range(s.lo, s.hi) if ctx.toks[k].text == nm]
            if len(uses_next) != 1 or rest_uses:
                continue
            k = uses_next[0]
            if ctx.toks[k + 1].text in S.ASSIGN_OPS or ctx.toks[k + 1].text in ("++", "--"):
                continue
            if ctx.toks[k - 1].text in ("&", "++", "--", ".", "->", "::"):
                continue
            lo, hi, _ = d.names[0]["init"]
            try:
                e = ctx.expr(lo, hi)
            except S.ParseError:
                continue
            if not ctx.pure(e):
                continue
            # the use must not be inside a loop body of nx (evaluated more often) - require nx not a loop
            if nx.kind in ("for", "while", "do"):
                continue
            # writes in nx before the use could change e's value: allow only if nx writes no ident of e
            ids = set(S.idents(ctx.toks, e))
            if any(ctx.toks[q].text in ids and ctx.toks[q + 1].text in S.ASSIGN_OPS for q in range(nx.lo, nx.hi)):
                continue
            if reads_memory(ctx, e) and stmt_writes(ctx, S.Stmt("x", nx.lo, k)):
                continue  # a call/store before the use could change what e reads
            # the declared type must equal e's type (else an implicit conversion disappears)
            dk = ctx.locals.get(nm)
            if dk != ctx.kind(e) or dk not in ("int", "ptr", "fp"):
                continue
            if dk == "int" and d.tname not in ("int", "long", "DWORD", "BOOL", "unsigned", "UINT", "LONG", "ULONG"):
                continue
            sites.append((d, nx, k, lo, hi, e))
    s = ctx.pick(sites)
    if s is None:
        return None
    d, nx, k, lo, hi, e = s
    rep = T("(") + ctx.sub(lo, hi) + T(")")
    toks = ctx.toks[:d.lo] + [S.clone(ctx.toks[nx.lo], ctx.toks[d.lo].ws)] + ctx.toks[nx.lo + 1:k] + rep + ctx.toks[k + 1:]
    if nx.lo == k:
        toks = ctx.toks[:d.lo] + rep + ctx.toks[k + 1:]
    return toks


def p_early_return(ctx):
    """`if (c) { ...; return; } rest` <-> `if (c) { ...; return; } else { rest }` at the end of a block."""
    sites = []
    for st, _ in ctx.stmts(("block",)):
        for i, s in enumerate(st.body[:-1]):
            if s.kind == "if" and s.els is None:
                th = s.then
                last = th.body[-1] if th.kind == "block" and th.body else th
                if last.kind == "return":
                    if any(x.kind in ("decl", "case", "default", "label") for x in st.body[i + 1:]):
                        continue
                    sites.append(("wrap", st, i))
            if s.kind == "if" and s.els is not None and i == len(st.body) - 1:
                pass
        if st.body and st.body[-1].kind == "if" and st.body[-1].els is not None and st.body[-1].els.kind == "block":
            s = st.body[-1]
            th = s.then
            last = th.body[-1] if th.kind == "block" and th.body else th
            if last.kind == "return" and not any(x.kind == "decl" for x in s.els.body):
                sites.append(("unwrap", st, len(st.body) - 1))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, blk, i = s
    st = blk.body[i]
    if how == "wrap":
        rest_lo, rest_hi = blk.body[i + 1].lo, blk.body[-1].hi
        new = ctx.sub(st.lo, st.hi) + T("else {") + ctx.sub(rest_lo, rest_hi) + T("}")
        return ctx.splice(st.lo, rest_hi, new)
    els = st.els
    new = ctx.sub(st.lo, st.then.hi) + ctx.sub(els.lo + 1, els.hi - 1)
    return ctx.splice(st.lo, st.hi, new)


def p_move_decl(ctx):
    """Move an uninitialised local declaration to the top of the function body or to just before
    its first use in the same block (changes VC6's stack-slot assignment, not behaviour)."""
    sites = []
    for st, par in ctx.decls:
        if st.static or par is None or any(d["init"] for d in st.names) or not scalar_decl(ctx, st):
            continue
        if par.kind != "block":
            continue
        sites.append((st, par))
    s = ctx.pick(sites)
    if s is None:
        return None
    st, par = s
    names = {d["name"] for d in st.names}
    decl = ctx.sub(st.lo, st.hi)
    i = par.body.index(st)
    without = ctx.toks[:st.lo] + ctx.toks[st.hi:]
    shift = st.hi - st.lo
    r = ctx.rng.random()
    if r < 0.4 and par is not ctx.root:
        # to the top of the function body (after the leading declarations)
        if any(x.kind == "decl" and ({d["name"] for d in x.names} & names) for x, _ in ctx.decls if x is not st):
            return None  # shadowing: moving would be ambiguous
        outside = {t.text for q, t in enumerate(ctx.toks) if not (par.lo <= q < par.hi)}
        if names & outside:
            return None  # the name means something else outside its block
        pos = 1
        for x in ctx.root.body:
            if x.kind == "decl":
                pos = x.hi
            else:
                break
        return without[:pos] + decl + without[pos:]
    # within its block: to a random earlier/later position not after the first use
    first_use = None
    for j in range(i + 1, len(par.body)):
        x = par.body[j]
        if names & {t.text for t in ctx.toks[x.lo:x.hi]}:
            first_use = j
            break
    lim = first_use if first_use is not None else len(par.body)
    choices = [j for j in range(0, lim + 1) if j != i and j != i + 1]
    # moving earlier past a statement that names it would rebind an outer entity of the same name
    choices = [j for j in choices if j > i or not any(names & names_in(ctx, par.body[q]) for q in range(j, i))]
    choices = [j for j in choices if j >= len(par.body) or par.body[j].kind not in ("case", "default", "label")]
    if not choices:
        return None
    j = ctx.rng.choice(choices)
    # skip positions before a label / case
    pos = par.body[j].lo if j < len(par.body) else par.hi - 1
    if j > i:
        pos -= shift
    return without[:pos] + decl + without[pos:]


def p_index_form(ctx):
    """`p[i]` <-> `*(p + i)`, `&p[i]` <-> `p + i` (pointer p, integer i)."""
    sites = []
    for root, _ in ctx.all_exprs():
        for n, par in root.walk():
            if n.kind == "index" and ctx.kind(n.kids[1]) == "int" and ctx.pure(n):
                base_k = ctx.kind(n.kids[0])
                if base_k in ("ptr", "fp") or (n.kids[0].kind == "atom" and ctx.locals.get(ctx.toks[n.kids[0].lo].text) in ("arr", "ptr")):
                    if par is not None and par.kind == "un" and par.op == "&":
                        sites.append(("addr", par, n, None))
                    else:
                        sites.append(("deref", n, n, par))
            if n.kind == "un" and n.op == "*" and n.kids[0].kind == "paren" and n.kids[0].kids[0].kind == "bin" \
                    and n.kids[0].kids[0].op == "+" and ctx.kind(n.kids[0].kids[0].kids[1]) == "int":
                sites.append(("index", n, n.kids[0].kids[0], None))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, outer, n, par = s
    if how == "deref":
        new = T("*(") + paren_if(ctx, n.kids[0], 12) + T("+") + paren_if(ctx, n.kids[1], 12) + T(")")
        if par is not None and par.kind in ("member", "index", "call", "post"):
            new = T("(") + new + T(")")      # lm3: `*(a+i)->f()` / `*(a+i)[j]` would bind the postfix operator first
    elif how == "addr":
        new = T("(") + paren_if(ctx, n.kids[0], 12) + T("+") + paren_if(ctx, n.kids[1], 12) + T(")")
    else:
        new = paren_if(ctx, n.kids[0], 15) + T("[") + ctx.sub(n.kids[1].lo, n.kids[1].hi) + T("]")
    return ctx.splice(outer.lo, outer.hi, new)


def p_local_type(ctx):
    """Change an integer local's type among int/unsigned/short/char/... (NOT meaning-preserving)."""
    opts = ["int", "unsigned int", "short", "unsigned short", "char", "unsigned char", "long", "unsigned long"]
    sites = [st for st, _ in ctx.decls if ctx.ti.kind_of_type(S.text_of(ctx.toks, st.type_lo, st.type_hi), "") == "int"
             and not any(d["ptr"] for d in st.names) and not st.static]
    st = ctx.pick(sites)
    if st is None:
        return None
    cur = S.text_of(ctx.toks, st.type_lo, st.type_hi)
    new = ctx.rng.choice([o for o in opts if o != cur])
    return ctx.splice(st.type_lo, st.type_hi, T(new))


def p_add_cast(ctx):
    """Wrap an integer operand in an explicit (int)/(unsigned int) cast (NOT meaning-preserving in general)."""
    sites = []
    for root, _ in ctx.all_exprs():
        for n, par in root.walk():
            if n.kind in ("atom", "member", "index") and ctx.kind(n) == "int" and par is not None and par.kind == "bin" \
                    and par.op not in S.ASSIGN_OPS:
                sites.append(n)
    n = ctx.pick(sites)
    if n is None:
        return None
    ty = ctx.rng.choice(["int", "unsigned int", "unsigned char", "short"])
    return ctx.splice(n.lo, n.hi, T("(" + ty + ")") + paren_if(ctx, n, 15))


def p_hoist_temp(ctx):
    """Introduce a temporary for a member read (`p->m_x`, `this->m_a.m_b`) whose declared type is
    known: `T tmp = <e>;` before the statement, every occurrence of e in that statement replaced.
    The statement must not write memory or call anything before/between the occurrences (only a
    top-level `lhs = ...` store is allowed, and e must not be in its lhs)."""
    sites = []
    for st, par in ctx.stmts(("expr", "return", "if", "decl")):
        if par is None or par.kind != "block":
            continue
        if st.kind == "decl":
            if len(st.names) != 1 or not st.names[0]["init"] or st.names[0]["init"][2] != "=":
                continue
            rng = st.names[0]["init"][:2]
        elif st.kind == "if":
            rng = st.cond
        else:
            rng = st.expr
        if rng[1] <= rng[0]:
            continue
        try:
            e = ctx.expr(*rng)
        except S.ParseError:
            continue
        top = e
        lhs_txt = None
        if e.kind == "bin" and e.op == "=":
            lhs_txt = S.text_of(ctx.toks, e.kids[0].lo, e.kids[0].hi)
            top = e.kids[1]
            if S.has_side_effects(ctx.toks, e.kids[0]):
                continue
        if S.has_side_effects(ctx.toks, top):
            continue
        groups = {}
        for n, _ in top.walk():
            if n.kind == "member" and ctx.pure(n):
                txt = S.text_of(ctx.toks, n.lo, n.hi)
                groups.setdefault(txt, []).append(n)
        for txt, ns in groups.items():
            if lhs_txt is not None and txt in lhs_txt:
                continue
            ty = ctx.ti.type_text(ctx.toks[ns[0].hi - 1].text)
            if not ty or ctx.ti.kind_of(ctx.toks[ns[0].hi - 1].text) not in ("int", "ptr", "fp"):
                continue
            if ctx.ti.kind_of(ctx.toks[ns[0].hi - 1].text) == "fp" and not ctx.allow_fp and len(ns) < 2:
                pass
            # nested occurrences (one inside another) cannot both be replaced: keep outermost
            ns = [n for n in ns if not any(o is not n and o.lo <= n.lo and n.hi <= o.hi for o in ns)]
            sites.append((st, ns, ty))
    s = ctx.pick(sites)
    if s is None:
        return None
    st, ns, ty = s
    used = {t.text for t in ctx.toks}
    k = 0
    while "tmp%d" % k in used:
        k += 1
    nm = "tmp%d" % k
    toks = list(ctx.toks)
    for n in sorted(ns, key=lambda n: -n.lo):
        toks[n.lo:n.hi] = [S.Tok("id", nm, toks[n.lo].ws)]
    first = ns[0]
    decl = T(ty + " " + nm + " =") + ctx.sub(first.lo, first.hi) + T(";")
    decl[0].ws = ctx.toks[st.lo].ws
    toks[st.lo] = S.clone(toks[st.lo], " ")
    return toks[:st.lo] + decl + toks[st.lo:]


PASSES = [
    Pass("commute", p_commute, True, False, 2.0),
    Pass("flip_compare", p_flip_compare, True, False, 1.0),
    Pass("swap_if_else", p_swap_if_else, True, False, 1.0),
    Pass("cond_style", p_negate_cond_style, True, False, 1.0),
    Pass("reorder_decls", p_reorder_decls, True, False, 2.0),
    Pass("move_decl", p_move_decl, True, False, 2.0),
    Pass("split_merge_decl", p_split_decl_init, True, False, 1.5),
    Pass("incdec", p_incdec, True, False, 1.0),
    Pass("loop_form", p_loop_form, True, False, 1.0),
    Pass("and_chain", p_and_chain, True, False, 1.0),
    Pass("switch_order", p_switch_order, True, False, 1.0),
    Pass("compound_assign", p_compound_assign, True, False, 1.0),
    Pass("ternary", p_ternary, True, False, 1.0),
    Pass("inline_temp", p_inline_temp, True, False, 1.0),
    Pass("early_return", p_early_return, True, False, 1.0),
    Pass("index_form", p_index_form, True, False, 1.0),
    Pass("hoist_temp", p_hoist_temp, True, False, 1.5),
    Pass("local_type", p_local_type, False, False, 0.5),
    Pass("add_cast", p_add_cast, False, False, 0.5),
]


def enabled(allow_fp=False, allow_unsafe=False, only=None):
    out = []
    for p in PASSES:
        if only and p.name not in only:
            continue
        if not p.preserving and not allow_unsafe:
            continue
        if p.fp and not allow_fp:
            continue
        out.append(p)
    return out


from . import passes2  # noqa: E402,F401  (registers the perm2 passes)
from . import passes3  # noqa: E402,F401  (registers the perm3 passes)

from . import passes4  # noqa: E402,F401  (registers the perm5 numbering passes)
from . import passes6  # noqa: E402,F401  (registers the tools24 tie-break passes + the lastmile passes)
