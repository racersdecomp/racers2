"""passes_lm.py - targeted passes for tools/lastmile.py (worker lm1).

Each pass is `fn(ctx) -> new token list | None` like the permuter passes (ctx = passes.Ctx over the function body);
they are NOT registered in passes.PASSES (perm.sh campaigns keep their pass set). lastmile.py sets three extra
attributes on the ctx: ret_type (text or None), param_types ({name: type text}), gtypes ({global: pointer type text}).
Rule ids are those of notes/matching_rules.md.

| pass | rule | rewrite |
| lm_step_perm     | LS4  | permute independent increments in a for-step list or a run of `x++;` statements |
| lm_double        | X17  | `x * 2` <-> `x + x` (one value more / fewer) |
| lm_global_local  | G5/G8| `g_x->..` in one statement -> `T* x = g_x; x->..` |
| lm_single_exit   | F11/F12 | tail `return` merged into / split out of / duplicated into the preceding `if`; result variable |
| lm_switch_break  | F12c | switch arm `return X;` -> `break;` when `return X;` follows the switch |
| lm_merge_locals  | F14/F15 | two same-type locals with disjoint lifetimes -> one function-scope variable |
| lm_scope         | F1   | wrap a declaration and its uses in `{ }` / remove a bare block |
| lm_hoist_decl    | F1   | declaration of a nested block -> function scope (`T x;` + assignment in place) |
| lm_param_reuse   | F8   | local <-> dead parameter of the same type (both directions) |
| lm_call_temp     | G5/G9| a member read feeding a call gets a named local (`T* mgr = m_manager; ..mgr->..`) |
| lm_store_perm    | S1   | run of constant stores into one object reversed / permuted |
| lm_dup_expr      | G7   | one use of a named copy reads the member again |
All of them are meant to be value-preserving; the side conditions are syntactic and name based, so lastmile runs
tools/equiv.py on every accepted variant anyway.
"""
import itertools
import os
import re
from collections import Counter

from . import source as S
from . import passes as P
from . import passes2 as P2

def T(text):
    out = P.T(text)
    for x in out:
        if x.text == "*" and len(out) > 2 and out[0].kind == "id" and x is not out[0] and out[out.index(x) - 1].kind == "id"                 and out.index(x) == 1:
            x.ws = ""
    return out


FWD = P2.MEMBER_FWD
LOOPS = ("for", "while", "do")


# ------------------------------------------------------------------------------------------------ helpers
def _occ(ctx, name, lo, hi):
    t = ctx.toks
    return [q for q in range(max(lo, 0), min(hi, len(t))) if t[q].kind == "id" and t[q].text == name
            and (q == 0 or t[q - 1].text not in FWD)]


def _texts(ctx, lo, hi):
    return [t.text for t in ctx.toks[lo:hi]]


def _used_names(ctx):
    return {t.text for t in ctx.toks if t.kind == "id"}


def _fresh(ctx, base):
    used = _used_names(ctx) | set(ctx.locals)
    if base and base not in used and base not in S.KEYWORDS and base not in ctx.types:
        return base
    for k in range(2, 20):
        if base + str(k) not in used:
            return base + str(k)
    return None


def _loops(ctx):
    return [st for st, _ in ctx.root.walk() if st.kind in LOOPS]


def _gotos(ctx):
    return any(st.kind in ("goto", "label") for st, _ in ctx.root.walk())


def _for_init_names(ctx):
    out = set()
    parser = S.Parser(ctx.toks, ctx.types)
    for st, _ in ctx.root.walk():
        if st.kind == "for" and st.init[1] > st.init[0]:
            try:
                d = parser.decl(st.init[0], st.init[1])
            except (S.ParseError, IndexError):
                d = None
            if d is not None:
                out.update(x["name"] for x in d.names)
    return out


def _single_decls(ctx):
    """[(stmt, parent block, declarator, type key)] for plain single-name declarations with a unique name"""
    cnt = Counter()
    for st, _ in ctx.root.walk():
        if st.kind == "decl":
            for d in st.names:
                cnt[d["name"]] += 1
    fin = _for_init_names(ctx)
    out = []
    for st, par in ctx.root.walk():
        if st.kind != "decl" or par is None or par.kind != "block" or st.static or len(st.names) != 1:
            continue
        d = st.names[0]
        if cnt[d["name"]] != 1 or d["name"] in fin or d["name"] in getattr(ctx, "param_types", {}):
            continue
        if d["init"] and (d["init"][2] != "=" or d["arr"]):
            continue
        pre = _texts(ctx, st.lo, d["name_i"])
        if any(x in pre for x in ("&", "const", "static", "register", "volatile")):
            continue
        suf_hi = (d["init"][0] - 1) if d["init"] else (st.hi - 1)
        key = " ".join(pre) + " | " + " ".join(_texts(ctx, d["name_i"] + 1, suf_hi))
        out.append((st, par, d, key))
    return out


def _active(ctx, st, par, d):
    """token range (first, last) over which the local holds a value that matters, or None when unused"""
    occ = _occ(ctx, d["name"], st.hi, par.hi)
    if d["init"]:
        return st.lo, (occ[-1] if occ else st.hi - 1)
    if not occ:
        return None
    return occ[0], occ[-1]


def _apply(toks, edits):
    """edits [(lo, hi, new tokens)] on a copy, right to left"""
    out = list(toks)
    for lo, hi, new in sorted(edits, key=lambda e: -e[0]):
        new = list(new)
        if new and lo < len(toks):
            new[0] = S.clone(new[0], toks[lo].ws)
        elif not new and hi < len(out) and lo < len(toks):
            out[hi] = S.clone(out[hi], toks[lo].ws)
        out[lo:hi] = new
    return out


def _decl_only(ctx, st, d, name=None):
    """tokens of `T name[suffix];` for declarator d of st (initialiser dropped)"""
    suf_hi = (d["init"][0] - 1) if d["init"] else (st.hi - 1)
    out = ctx.sub(st.lo, d["name_i"]) + T(name or d["name"]) + ctx.sub(d["name_i"] + 1, suf_hi) + T(";")
    return out


def _last(st):
    if st is None:
        return None
    if st.kind == "block":
        return st.body[-1] if st.body else None
    return st


def _has_side(ctx, lo, hi):
    for q in range(lo, hi):
        x = ctx.toks[q].text
        if x in S.ASSIGN_OPS or x in ("++", "--"):
            return True
        if x == "(" and q > lo and ctx.toks[q - 1].kind == "id" and ctx.toks[q - 1].text not in S.KEYWORDS \
                and ctx.toks[q - 1].text not in ctx.types:
            return True
    return False


# ------------------------------------------------------------------------------------------------ LS4
def _inc_name(ctx, lo, hi):
    t = ctx.toks
    tx = _texts(ctx, lo, hi)
    if len(tx) == 2 and tx[1] in ("++", "--") and t[lo].kind == "id":
        nm = tx[0]
    elif len(tx) == 2 and tx[0] in ("++", "--") and t[lo + 1].kind == "id":
        nm = tx[1]
    elif len(tx) == 3 and tx[1] in ("+=", "-=") and t[lo].kind == "id" and t[lo + 2].kind == "num":
        nm = tx[0]
    else:
        return None
    return nm if nm in ctx.locals and ctx.locals[nm] in ("int", "ptr") else None


def p_step_perm(ctx):
    sites = []
    t = ctx.toks
    for st, _ in ctx.stmts(("for",)):
        lo, hi = st.step
        items, depth, a = [], 0, lo
        for q in range(lo, hi):
            x = t[q].text
            if x in ("(", "["):
                depth += 1
            elif x in (")", "]"):
                depth -= 1
            elif x == "," and depth == 0:
                items.append((a, q))
                a = q + 1
        if hi > lo:
            items.append((a, hi))
        names = [_inc_name(ctx, a, b) for a, b in items]
        if 2 <= len(items) <= 4 and all(names) and len(set(names)) == len(names):
            for perm in itertools.permutations(range(len(items))):
                if list(perm) != list(range(len(items))):
                    sites.append(("step", st, items, perm))
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        i = 0
        while i < len(body):
            j = i
            names = []
            while j < len(body) and body[j].kind == "expr":
                nm = _inc_name(ctx, body[j].expr[0], body[j].expr[1])
                if not nm or nm in names:
                    break
                names.append(nm)
                j += 1
            if 2 <= j - i <= 4:
                for perm in itertools.permutations(range(j - i)):
                    if list(perm) != list(range(j - i)):
                        sites.append(("run", blk, (i, j), perm))
            i = max(j, i + 1)
    s = ctx.pick(sites)
    if s is None:
        return None
    how, st, what, perm = s
    if how == "step":
        new = []
        for k, p in enumerate(perm):
            if k:
                new += T(",")
            new += ctx.sub(*what[p])
        return ctx.splice(st.step[0], st.step[1], new)
    from . import passes3 as P3
    return P3._regroup(ctx, st.body, what[0], what[1], list(perm))


# ------------------------------------------------------------------------------------------------ x*2 <-> x+x
def p_double(ctx):
    sites = []
    t = ctx.toks
    for root, _st in ctx.all_exprs():
        for n, par in root.walk():
            if n.kind != "bin":
                continue
            a, b = n.kids
            if n.op == "*":
                for x, lit in ((a, b), (b, a)):
                    if lit.kind == "atom" and lit.hi - lit.lo == 1 and t[lit.lo].kind == "num" and \
                            x.kind in ("atom", "member", "index", "paren") and ctx.pure(x):
                        lt = t[lit.lo].text.lower()
                        k = ctx.kind(x)
                        if (lt == "2" and k == "int") or (lt in ("2.0f", "2.0", "2.f") and k == "fp"):
                            sites.append(("add", n, x, par))
            elif n.op == "+" and a.kind in ("atom", "member", "index", "paren") and ctx.pure(a) and \
                    _texts(ctx, a.lo, a.hi) == _texts(ctx, b.lo, b.hi):
                k = ctx.kind(a)
                if k in ("int", "fp"):
                    sites.append(("mul", n, a, par))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, n, x, par = s
    if how == "add":
        new = ctx.sub(x.lo, x.hi) + T("+") + ctx.sub(x.lo, x.hi)
        if par is not None and par.kind != "paren" and not (par.kind == "bin" and par.op in S.ASSIGN_OPS):
            new = T("(") + new + T(")")
    else:
        new = ctx.sub(x.lo, x.hi) + T("* 2.0f" if ctx.kind(x) == "fp" else "* 2")
        if par is not None and par.kind == "bin" and par.op in ("*", "/", "%"):
            new = T("(") + new + T(")")
    return ctx.splice(n.lo, n.hi, new)


# ------------------------------------------------------------------------------------------------ G5 / G8
_GT = {}
_GDEF = re.compile(r"^[ \t]*#define\s+(g_\w+)\s+\(\(\s*([A-Za-z_]\w*\s*\*+)\s*\)\s*\w+\s*\)\s*$", re.M)
_GRE = re.compile(r"^[ \t]*extern\s+((?:const\s+)?[A-Za-z_]\w*(?:\s*\*)+)\s*(g_\w+)\s*;", re.M)


def global_types(dirs):
    key = tuple(dirs)
    if key not in _GT:
        out = {}
        for d in dirs:
            if not os.path.isdir(d):
                continue
            for fn in sorted(os.listdir(d)):
                if fn.endswith((".h", ".cpp")):
                    try:
                        text = open(os.path.join(d, fn), encoding="latin-1").read()
                    except OSError:
                        continue
                    for m in _GRE.finditer(text):
                        out.setdefault(m.group(2), re.sub(r"\s+", "", m.group(1)).replace("const", "const "))
                    for m in _GDEF.finditer(text):
                        out.setdefault(m.group(1), re.sub(r"\s+", "", m.group(2)))
        _GT[key] = out
    return _GT[key]


def _read_first_ok(ctx, lo, hi, q0, q1):
    """The value at tokens [q0, q1) of the statement expression [lo, hi) may be read before the statement: every call
    of the statement either encloses it or is applied to it (`x->a.F(..)`), the statement has at most one assignment
    (the top-level one) and no ++/--. (Arguments are evaluated before the call; callees cannot run before the read.)"""
    t = ctx.toks
    nass = 0
    for q in range(lo, hi):
        x = t[q].text
        if x in ("++", "--"):
            return False
        if x in S.ASSIGN_OPS:
            nass += 1
    if nass > 1:
        return False
    # end of the postfix chain that starts at the value
    depth, q = 0, q1
    chain_end = hi
    while q < hi:
        x = t[q].text
        if x in ("(", "["):
            depth += 1
        elif x in (")", "]"):
            if depth == 0:
                chain_end = q
                break
            depth -= 1
        elif depth == 0 and x not in ("->", ".") and t[q].kind != "id":
            chain_end = q
            break
        q += 1
    for q in range(lo + 1, hi):
        if t[q].text == "(" and t[q - 1].kind == "id" and t[q - 1].text not in S.KEYWORDS and t[q - 1].text not in ctx.types:
            try:
                e = S.match_brace(t, q)
            except S.ParseError:
                return False
            if q < q0 and e >= q1:
                continue                 # encloses the value
            if q1 <= q < chain_end:
                # applied to the value; a call nested in its arguments would run before the original read (C1)
                if sum(1 for z in range(q1, q) if t[z].text in ("(", "[")) - sum(1 for z in range(q1, q) if t[z].text in (")", "]")) == 0:
                    continue
            return False
    return True


def p_call_temp(ctx):
    """G5/G9: name a member read that feeds a call: `F(a, p->m)` -> `T v = p->m; F(a, v)`; `m_mgr->x.G()` ->
    `T* mgr = m_mgr; mgr->x.G()` (one occurrence, one statement)."""
    t = ctx.toks
    sites = []
    for st, par in ctx.root.walk():
        if par is None or par.kind != "block":
            continue
        if st.kind in ("expr", "return"):
            lo, hi = st.expr
        elif st.kind == "decl" and len(st.names) == 1 and st.names[0]["init"] and st.names[0]["init"][2] == "=":
            lo, hi = st.names[0]["init"][:2]
        else:
            continue
        if hi <= lo or not any(t[q].text == "(" for q in range(lo, hi)):
            continue
        try:
            e = ctx.expr(lo, hi)
        except S.ParseError:
            continue
        top = e.kids[1] if e.kind == "bin" and e.op == "=" else e
        seen = set()
        for n, npar in top.walk():
            if n.kind == "member" and ctx.pure(n) and not any(t[q].text in ("(", "[") for q in range(n.lo, n.hi)):
                nm = t[n.hi - 1].text
            elif n.kind == "atom" and P2.tok_is_name(ctx, n) and t[n.lo].text.startswith("m_") and t[n.lo].text not in ctx.locals:
                nm = t[n.lo].text
            else:
                continue
            if npar is not None and npar.kind == "member" and npar.kids and npar.kids[0] is n and n.kind == "member" and \
                    t[n.hi].text == ".":
                continue                 # a sub-object path, not a value
            if npar is not None and npar.kind == "un" and npar.op == "&":
                continue
            if npar is not None and npar.kind == "call" and npar.kids and npar.kids[0] is n:
                continue                 # the callee name itself
            if n.hi < len(t) and t[n.hi].text == "(":
                continue
            ty = ctx.ti.type_text(nm)
            if not ty or ctx.ti.kind_of(nm) not in ("int", "ptr", "fp") or "[" in ty:
                continue
            txt = S.text_of(t, n.lo, n.hi)
            if txt in seen or sum(1 for q in range(lo, hi) if S.text_of(t, q, q + n.hi - n.lo) == txt) != 1:
                continue
            seen.add(txt)
            if _read_first_ok(ctx, lo, hi, n.lo, n.hi):
                sites.append((st, n, ty, nm))
    s = ctx.pick(sites)
    if s is None:
        return None
    st, n, ty, nm = s
    base = nm[2:] if nm.startswith("m_") else nm
    base = re.sub(r"^unk0x", "v", base)
    loc = _fresh(ctx, base[:1].lower() + base[1:])
    if loc is None:
        return None
    decl = T("%s %s =" % (ty, loc)) + ctx.sub(n.lo, n.hi) + T(";")
    decl[0].ws = t[st.lo].ws
    toks = list(t)
    toks[n.lo:n.hi] = [S.Tok("id", loc, t[n.lo].ws)]
    toks[st.lo:st.lo] = decl
    return toks


def p_store_perm(ctx):
    """S1 for constant stores: a run of `base.m_a = K; base.m_b = K2;` (same base, distinct members, literal values)
    reversed / permuted."""
    t = ctx.toks
    sites = []

    def store(st):
        if st.kind != "expr":
            return None
        x = _texts(ctx, st.expr[0], st.expr[1])
        if "=" not in x:
            return None
        k = x.index("=")
        lhs, rhs = x[:k], x[k + 1:]
        if not lhs or not rhs or any(v in S.ASSIGN_OPS or v in ("++", "--", "(", "[", "*", "&") for v in lhs + rhs[1:]):
            return None
        if len(rhs) > 2 or t[st.expr[1] - 1].kind != "num" or (len(rhs) == 2 and rhs[0] != "-"):
            return None
        if any(t[st.expr[0] + i].kind != "id" and v not in (".", "->") for i, v in enumerate(lhs)):
            return None
        return (" ".join(lhs[:-1]), lhs[-1])

    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        i = 0
        while i < len(body):
            j = i
            base, mem = None, []
            while j < len(body):
                r = store(body[j])
                if r is None or (base is not None and r[0] != base) or r[1] in mem:
                    break
                base = r[0]
                mem.append(r[1])
                j += 1
            n = j - i
            if n >= 2:
                if n <= 4:
                    perms = [list(p) for p in itertools.permutations(range(n))]
                else:
                    perms = [list(range(n))[::-1]]
                    for k in range(n - 1):
                        q = list(range(n))
                        q[k], q[k + 1] = q[k + 1], q[k]
                        perms.append(q)
                    for k in range(1, n):
                        perms.append(list(range(k, n)) + list(range(k)))
                perms.sort(key=lambda p: p != list(range(n))[::-1])
                for pm in perms:
                    if pm != list(range(n)):
                        sites.append((blk, i, j, pm))
            i = max(j, i + 1)
    s = ctx.pick(sites)
    if s is None:
        return None
    blk, i, j, pm = s
    from . import passes3 as P3
    return P3._regroup(ctx, blk.body, i, j, pm)


def p_dup_expr(ctx):
    """G7: `T x = this->m; S(x)` -> `T x = m; S(m)`: one use of a named copy in the NEXT statement reads the member
    again (the copy stays for its other uses)."""
    t = ctx.toks
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        for i in range(len(body) - 1):
            st, nx = body[i], body[i + 1]
            if st.kind != "decl" or len(st.names) != 1 or st.static:
                continue
            d = st.names[0]
            if not d["init"] or d["init"][2] != "=" or d["arr"]:
                continue
            init = _texts(ctx, d["init"][0], d["init"][1])
            if _has_side(ctx, d["init"][0], d["init"][1]) or any(x in ("(", "[", "*", "&") for x in init) or len(init) > 5:
                continue
            if not any(x.startswith("m_") or x.startswith("g_") for x in init):
                continue
            if nx.kind not in ("expr", "decl", "return") or any(t[q].text in ("++", "--", "(") for q in range(nx.lo, nx.hi)):
                continue
            if sum(1 for q in range(nx.lo, nx.hi) if t[q].text in S.ASSIGN_OPS) > 1:
                continue
            for q in _occ(ctx, d["name"], nx.lo, nx.hi):
                if t[q + 1].text in S.ASSIGN_OPS:
                    continue
                sites.append((d, q))
    s = ctx.pick(sites)
    if s is None:
        return None
    d, q = s
    new = ctx.sub(d["init"][0], d["init"][1])
    if len(new) > 1 and t[q - 1].text in ("*", "/", "-", "%"):
        new = T("(") + new + T(")")
    return ctx.splice(q, q + 1, new)


def p_global_local(ctx):
    gt = getattr(ctx, "gtypes", None) or {}
    t = ctx.toks
    sites = []
    for st, par in ctx.root.walk():
        if par is None or par.kind != "block":
            continue
        if st.kind in ("expr", "return"):
            lo, hi = st.expr
        elif st.kind in ("if", "switch"):
            lo, hi = st.cond
        elif st.kind == "decl" and len(st.names) == 1 and st.names[0]["init"] and st.names[0]["init"][2] == "=":
            lo, hi = st.names[0]["init"][:2]
        else:
            continue
        seen = set()
        for q in range(lo, hi - 1):
            nm = t[q].text
            if t[q].kind == "id" and nm in gt and nm not in seen and t[q + 1].text == "->" and (q == 0 or t[q - 1].text not in FWD):
                seen.add(nm)
                occ = _occ(ctx, nm, lo, hi)
                if st.kind in ("if", "switch") or all(_read_first_ok(ctx, lo, hi, o, o + 1) for o in occ):
                    if st.kind not in ("if", "switch") or sum(1 for z in range(lo + 1, hi) if t[z].text == "(" and t[z - 1].kind == "id") <= 1:
                        sites.append((st, lo, hi, nm))
    s = ctx.pick(sites)
    if s is None:
        return None
    st, lo, hi, nm = s
    base = nm[2:]
    base = re.sub(r"^unk0x", "p", base)
    base = base[:1].lower() + base[1:]
    loc = _fresh(ctx, base)
    if loc is None:
        return None
    toks = list(t)
    for q in _occ(ctx, nm, lo, hi):
        toks[q] = S.Tok("id", loc, toks[q].ws)
    decl = T("%s %s = %s;" % (gt[nm], loc, nm))
    decl[0] = S.clone(decl[0], t[st.lo].ws)
    toks[st.lo:st.lo] = decl
    return toks


# ------------------------------------------------------------------------------------------------ F11 / F12
def p_single_exit(ctx):
    t = ctx.toks
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        if len(body) < 2 or body[-1].kind != "return":
            continue
        ret = body[-1]
        s = body[-2]
        rx = _texts(ctx, ret.expr[0], ret.expr[1])
        pure_ret = not _has_side(ctx, ret.expr[0], ret.expr[1])
        if s.kind != "if" or s.els is not None:
            continue
        last = _last(s.then)
        var = rx[0] if len(rx) == 1 and t[ret.expr[0]].kind == "id" and ctx.locals.get(rx[0]) in ("int", "ptr", "fp") else None
        # (a) F12b: `if (c) {..; return K;} return v;` -> `if (c) {..; v = K;} return v;`
        if last is not None and last.kind == "return" and var and last.expr[1] > last.expr[0] and \
                _texts(ctx, last.expr[0], last.expr[1]) != rx:
            sites.append(("merge", s, last, ret, var))
        # (f) inverse: `if (c) {..; v = K;} return v;` -> `if (c) {..; return K;} return v;`
        if last is not None and last.kind == "expr" and var:
            x = _texts(ctx, last.expr[0], last.expr[1])
            if len(x) >= 3 and x[0] == var and x[1] == "=" and var not in x[2:]:
                sites.append(("split", s, last, ret, var))
        # (c) F11: duplicate the tail return into the (innermost) preceding if
        if pure_ret:
            cur = s
            while cur is not None and cur.kind == "if" and cur.els is None:
                la = _last(cur.then)
                if la is None:
                    break
                if la.kind == "return":
                    if _texts(ctx, la.lo, la.hi) == _texts(ctx, ret.lo, ret.hi):
                        sites.append(("undup", cur, la, ret, None))       # (d)
                    break
                if la.kind not in ("break", "continue", "goto"):
                    sites.append(("dup", cur, la, ret, None))
                cur = la if cur.then.kind == "block" else None
        # (e) F12a: result variable + if/else when the function ends `if (c) {..; return A;} rest; return B;`
    rt = getattr(ctx, "ret_type", None)
    root = ctx.root
    if rt and rt != "void" and "&" not in rt and len(root.body) >= 3 and root.body[-1].kind == "return":
        for i, s in enumerate(root.body[:-1]):
            if s.kind != "if" or s.els is not None:
                continue
            la = _last(s.then)
            if la is None or la.kind != "return" or la.expr[1] <= la.expr[0]:
                continue
            rest = root.body[i + 1:]
            if any(x.kind in ("case", "default", "label") for x in rest):
                continue
            nret = sum(1 for q in range(rest[0].lo, rest[-1].hi) if t[q].text == "return")
            nthen = sum(1 for q in range(s.lo, s.hi) if t[q].text == "return")
            if nret == 1 and nthen == 1:
                sites.append(("result", s, la, root.body[-1], i))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, st, last, ret, extra = s
    if how == "merge":
        new = T(extra + " =") + ctx.sub(last.expr[0], last.expr[1]) + T(";")
        return ctx.splice(last.lo, last.hi, new)
    if how == "split":
        new = T("return") + ctx.sub(last.expr[0] + 2, last.expr[1]) + T(";")
        return ctx.splice(last.lo, last.hi, new)
    if how == "undup":
        return _apply(t, [(last.lo, last.hi, [])])
    if how == "dup":
        r = ctx.sub(ret.lo, ret.hi)
        if st.then.kind == "block":
            r[0].ws = t[last.lo].ws
            pos = st.then.hi - 1
            return t[:pos] + r + t[pos:]
        new = T("{") + ctx.sub(st.then.lo, st.then.hi) + r + T("}")
        return ctx.splice(st.then.lo, st.then.hi, new)
    # result variable
    name = _fresh(ctx, "result")
    if name is None:
        return None
    rest = ctx.root.body[extra + 1:-1]
    rx = _texts(ctx, ret.expr[0], ret.expr[1])
    own = [x for x in rest if x.kind == "decl" and len(x.names) == 1 and len(rx) == 1 and x.names[0]["name"] == rx[0]
           and not x.names[0]["arr"] and (not x.names[0]["init"] or x.names[0]["init"][2] == "=")]
    if own and ctx.rng.random() < 0.5:
        dcl = own[0]
        dd = dcl.names[0]
        name = dd["name"]
        e1 = T(name + " =") + ctx.sub(last.expr[0], last.expr[1]) + T(";")
        e1[0].ws = t[last.lo].ws
        head = _decl_only(ctx, dcl, dd)
        head[0].ws = t[st.lo].ws
        out = list(t)
        out[ret.lo:ret.lo] = T("}")
        if dd["init"]:
            asg = T(name + " =") + ctx.sub(dd["init"][0], dd["init"][1]) + T(";")
            asg[0].ws = t[dcl.lo].ws
        else:
            asg = []
        out[dcl.lo:dcl.hi] = asg
        out[st.hi:st.hi] = T("else {")
        out[last.lo:last.hi] = e1
        out[st.lo:st.lo] = head
        return out
    e1 = T(name + " =") + ctx.sub(last.expr[0], last.expr[1]) + T(";")
    e1[0].ws = t[last.lo].ws
    e2 = T(name + " =") + ctx.sub(ret.expr[0], ret.expr[1]) + T(";")
    e2[0].ws = t[ret.lo].ws
    mid = [S.clone(x) for x in t[rest[0].lo:rest[-1].hi]] if rest else []
    tail = T("else {") + mid + e2 + T("}") + T("return " + name + ";")
    tail[-3].ws = t[ret.lo].ws
    head = T("%s %s;" % (ctx.ret_type, name))
    head[0].ws = t[st.lo].ws
    out = list(t)
    out[st.hi:ret.hi] = tail
    out[last.lo:last.hi] = e1
    out[st.lo:st.lo] = head
    return out


def p_switch_break(ctx):
    t = ctx.toks
    sites = []

    def rets(st, out):
        if st.kind == "return":
            out.append(st)
        elif st.kind == "block":
            for c in st.body:
                rets(c, out)
        elif st.kind == "if":
            rets(st.then, out)
            if st.els is not None:
                rets(st.els, out)

    for blk, _ in ctx.stmts(("block",)):
        for i, s in enumerate(blk.body[:-1]):
            nx = blk.body[i + 1]
            if s.kind != "switch" or nx.kind != "return" or s.body.kind != "block":
                continue
            if _has_side(ctx, nx.expr[0], nx.expr[1]):
                continue
            want = _texts(ctx, nx.lo, nx.hi)
            found = []
            rets(s.body, found)
            found = [r for r in found if _texts(ctx, r.lo, r.hi) == want]
            for r in found:
                sites.append([r])
            if len(found) > 1:
                sites.append(found)
    s = ctx.pick(sites)
    if s is None:
        return None
    return _apply(t, [(r.lo, r.hi, T("break;")) for r in s])


# ------------------------------------------------------------------------------------------------ F14 / F15
def p_merge_locals(ctx):
    ds = _single_decls(ctx)
    loops = _loops(ctx)
    t = ctx.toks
    sites = []
    for a, pa, da, ka in ds:
        ra = _active(ctx, a, pa, da)
        if ra is None:
            continue
        for b, pb, db, kb in ds:
            if a is b or ka != kb:
                continue
            rb = _active(ctx, b, pb, db)
            if rb is None:
                continue
            oa = [a.lo] + _occ(ctx, da["name"], a.hi, pa.hi)
            ob = [b.lo] + _occ(ctx, db["name"], b.hi, pb.hi)
            if not ra[1] < rb[0]:
                # `b = f(a);` as b's first definition, a dead afterwards
                if db["init"]:
                    dlo, dhi = b.lo, b.hi
                else:
                    f = rb[0]
                    dst = [x for x, _p in ctx.root.walk() if x.kind == "expr" and x.lo == f]
                    if not dst or t[f + 1].text != "=":
                        continue
                    dlo, dhi = dst[0].lo, dst[0].hi
                if not (ra[0] < dlo and dlo <= ra[1] < dhi) or len(_occ(ctx, db["name"], dlo, dhi)) != (0 if db["init"] else 1):
                    continue
                if any(t[q].text in ("++", "--") for q in range(dlo, dhi)) or sum(1 for q in range(dlo, dhi) if t[q].text in S.ASSIGN_OPS) != 1:
                    continue
            ok = True
            for L in loops:
                if any(L.lo <= q < L.hi for q in oa) and any(L.lo <= q < L.hi for q in ob):
                    if not (L.lo <= a.lo < L.hi and L.lo <= b.lo < L.hi):
                        ok = False
                        break
            if ok and not _gotos(ctx):
                sites.append((a, pa, da, b, pb, db))
    s = ctx.pick(sites)
    if s is None:
        return None
    a, pa, da, b, pb, db = s
    an, bn = da["name"], db["name"]
    toks = list(t)
    P2.rename_uses(ctx, a.lo, pa.hi, an, bn, toks)
    edits = []
    for st, d in ((a, da), (b, db)):
        if d["init"]:
            edits.append((st.lo, st.hi, T(bn + " =") + [S.clone(x) for x in toks[d["init"][0]:d["init"][1]]] + T(";")))
        else:
            edits.append((st.lo, st.hi, []))
    top = _decl_only(ctx, b, db)
    top[0].ws = "\n\t"
    out = _apply(toks, edits)
    out[1:1] = top
    return out


# ------------------------------------------------------------------------------------------------ F1
def p_scope(ctx):
    t = ctx.toks
    sites = []
    for blk, par in ctx.stmts(("block",)):
        body = blk.body
        if par is not None and par.kind == "switch":
            continue
        for i, st in enumerate(body):
            if st.kind == "decl" and len(st.names) == 1 and not st.static:
                nm = st.names[0]["name"]
                j = i
                for k in range(i + 1, len(body)):
                    if _occ(ctx, nm, body[k].lo, body[k].hi):
                        j = k
                if j == i or j >= len(body) - 1:
                    continue
                if any(x.kind in ("case", "default", "label") for x in body[i:j + 1]):
                    continue
                bad = False
                for x in body[i + 1:j + 1]:
                    if x.kind == "decl" and any(_occ(ctx, d["name"], body[j].hi, blk.hi) for d in x.names):
                        bad = True
                if not bad:
                    sites.append(("wrap", blk, i, j))
            if st.kind == "block" and blk.kind == "block":
                inner = set()
                for x in st.body:
                    if x.kind == "decl":
                        inner.update(d["name"] for d in x.names)
                outside = {t[q].text for q in list(range(0, st.lo)) + list(range(st.hi, len(t))) if t[q].kind == "id"}
                if not (inner & outside) and not any(x.kind in ("case", "default", "label") for x in st.body):
                    sites.append(("unwrap", blk, i, i))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, blk, i, j = s
    body = blk.body
    if how == "wrap":
        lo, hi = body[i].lo, body[j].hi
        op = T("{")
        op[0].ws = t[lo].ws
        cl = T("}")
        cl[0].ws = t[lo].ws if "\n" in t[lo].ws else " "
        return t[:lo] + op + t[lo:hi] + cl + t[hi:]
    st = body[i]
    out = list(t)
    del out[st.hi - 1]
    del out[st.lo]
    return out


def p_hoist_decl(ctx):
    t = ctx.toks
    sites = [(st, par, d) for st, par, d, _ in _single_decls(ctx) if par is not ctx.root]
    s = ctx.pick(sites)
    if s is None:
        return None
    st, par, d = s
    top = _decl_only(ctx, st, d)
    top[0].ws = "\n\t"
    if d["init"]:
        ed = [(st.lo, st.hi, T(d["name"] + " =") + ctx.sub(d["init"][0], d["init"][1]) + T(";"))]
    else:
        ed = [(st.lo, st.hi, [])]
    out = _apply(t, ed)
    out[1:1] = top
    return out


# ------------------------------------------------------------------------------------------------ F8
def p_param_reuse(ctx):
    pt = getattr(ctx, "param_types", None) or {}
    t = ctx.toks
    loops = _loops(ctx)
    sites = []
    if pt and not _gotos(ctx):
        esc = P2.escaped(ctx)
        # (a) a local whose life starts after the parameter's last use -> the parameter itself
        for st, par, d, _key in _single_decls(ctx):
            if d["arr"] or not (d["ptr"] or P.scalar_decl(ctx, st)):
                continue
            ty = "".join(_texts(ctx, st.lo, d["name_i"]))
            for p, pty in pt.items():
                if pty.replace(" ", "") != ty or p in esc:
                    continue
                po = _occ(ctx, p, 0, len(t))
                if any(q >= st.hi for q in po):
                    continue
                if any(L.lo <= st.lo < L.hi and any(L.lo <= q < L.hi for q in po) for L in loops):
                    continue
                sites.append(("use", st, par, d, p))
        # (b) `p = e;` -> `T c = e;` with the later uses renamed
        for blk, _ in ctx.stmts(("block",)):
            for st in blk.body:
                if st.kind != "expr":
                    continue
                x = _texts(ctx, st.expr[0], st.expr[1])
                if len(x) < 3 or x[1] != "=" or x[0] not in pt or x[0] in esc or "&" in pt[x[0]]:
                    continue
                p = x[0]
                po = _occ(ctx, p, 0, len(t))
                k = blk.body.index(st)
                end = k + 1
                while end < len(blk.body) and blk.body[end].kind not in ("case", "default", "label"):
                    end += 1
                cased = end < len(blk.body) or any(z.kind in ("case", "default") for z in blk.body[:k])
                rhi = blk.body[end - 1].hi
                if cased and blk.body[end - 1].kind != "return":
                    continue
                if any(q >= (rhi if cased else blk.hi) for q in po) and not cased:
                    continue
                if any(L.lo <= st.lo < L.hi and any(L.lo <= q < st.lo for q in po) for L in loops):
                    continue
                sites.append(("fresh", st, blk, (rhi, cased), p))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, st, par, d, p = s
    toks = list(t)
    if how == "use":
        P2.rename_uses(ctx, st.hi, par.hi, d["name"], p, toks)
        if d["init"]:
            new = T(p + " =") + [S.clone(x) for x in toks[d["init"][0]:d["init"][1]]] + T(";")
        else:
            new = []
        return _apply(toks, [(st.lo, st.hi, new)])
    base = p[2:] if p.startswith("p_") and len(p) > 2 else p + "Local"
    name = _fresh(ctx, base)
    if name is None:
        return None
    rhi, cased = d
    P2.rename_uses(ctx, st.hi, rhi, p, name, toks)
    new = T("%s %s =" % (pt[p], name)) + [S.clone(x) for x in toks[st.expr[0] + 2:st.expr[1]]] + T(";")
    if cased:
        cl = T("}")
        cl[0].ws = t[st.lo].ws
        toks[rhi:rhi] = cl
        new = T("{") + new
    return _apply(toks, [(st.lo, st.hi, new)])


LM_PASSES = [
    P.Pass("lm_step_perm", p_step_perm, True, False, 1.0),
    P.Pass("lm_double", p_double, True, False, 1.0),
    P.Pass("lm_global_local", p_global_local, True, False, 1.0),
    P.Pass("lm_single_exit", p_single_exit, True, False, 1.0),
    P.Pass("lm_switch_break", p_switch_break, True, False, 1.0),
    P.Pass("lm_merge_locals", p_merge_locals, True, False, 1.0),
    P.Pass("lm_scope", p_scope, True, False, 1.0),
    P.Pass("lm_hoist_decl", p_hoist_decl, True, False, 1.0),
    P.Pass("lm_param_reuse", p_param_reuse, True, False, 1.0),
    P.Pass("lm_call_temp", p_call_temp, True, False, 1.0),
    P.Pass("lm_store_perm", p_store_perm, True, False, 1.0),
    P.Pass("lm_dup_expr", p_dup_expr, True, False, 1.0),
]

# negative cases: (pass name, body, why) - the pass must not produce any variant
NEG = [
    ("lm_step_perm", "{ for (i = 0; i < n; i++, i += 2) { a[i] = 0; } }", "same counter twice"),
    ("lm_merge_locals", "{ int a = f(); int b = g(); h(a, b); }", "overlapping lifetimes"),
    ("lm_merge_locals", "{ int b; for (i = 0; i < n; i++) { { int a = f(i); h(a); } if (i) h(b); b = g(i); } }", "value carried round a loop"),
    ("lm_switch_break", "{ switch (x) { case 1: while (y) { return 1; } break; } return 1; }", "return inside a nested loop"),
    ("lm_switch_break", "{ switch (x) { case 1: return 1; } y = 2; return 1; }", "statement between switch and return"),
    ("lm_single_exit", "{ if (x) { y = 1; } return f(); }", "tail return with a call is not duplicated"),
    ("lm_param_reuse", "{ int a = p_x + 1; h(a); return p_x; }", "parameter still used later"),
    ("lm_param_reuse", "{ if (c) { p_x = 3; } return p_x; }", "assigned parameter read outside the block"),
    ("lm_hoist_decl", "{ int a = 1; h(a); }", "already at function scope"),
    ("lm_global_local", "{ g_lmtest->F(G(1), H(2)); }", "more than one call in the statement"),
    ("lm_double", "{ x = f() + f(); }", "impure operand"),
    ("lm_call_temp", "{ F(G(1), p->m_lmptr); }", "another call could run before the read"),
    ("lm_call_temp", "{ F(i++, p->m_lmptr); }", "side effect in the statement"),
    ("lm_store_perm", "{ r.m_a = 0; r.m_a = 1; }", "same member twice"),
    ("lm_store_perm", "{ r.m_a = 0; q.m_b = 1; }", "different bases"),
    ("lm_dup_expr", "{ int old = m_sel; m_sel = f(); int s = old + 1; }", "member written in between"),
    ("lm_dup_expr", "{ int old = m_sel; g(old); }", "next statement has a call"),
    ("lm_param_reuse", "{ switch (c) { case 1: p_x = 3; h(p_x); break; case 2: h(p_x); } return p_x; }", "case arm without return"),
]


# lm3: value-equivalence regression inputs. Every variant of every preserving pass over these bodies must be
# value-equal (numeric evaluation in lastmile selftest + permuter.valuecheck). The first two are the b30 inputs
# (0x457ab0 carai, 0x4310a0 hud) for which the old ExprParser mis-read `a*b + c*d` as `(a*b + c)*d`.
VAL_CASES = [
    "{ x = (z*z + y*y) + x*x; }",
    "{ x = (side.m_y*side.m_y + side.m_z*side.m_z) + side.m_x*side.m_x; }",
    "{ x = (forward.m_x*forward.m_x + forward.m_z*forward.m_z) + forward.m_y*forward.m_y; }",
    "{ x = a*b + c*d - e*f; }",
    "{ x = -a*b + c; }",
    "{ x = -(a + b)*c - -d*e; }",
    "{ x = a - b*c - d; }",
    "{ x = a * (b + c) * d + e; }",
    "{ x = (float)a*b + c*d; }",
    "{ x = p->m_a*q.m_b + f(a, b)*c; }",
    "{ x = g(a*b + c) * d + h(e); }",
    "{ x = m_pos.m_x * m_k0 + m_k1; }",
    "{ x = a*b*c + d*e*f + g*h; }",
    "{ x = (a + b) * (c + d) + e*f; }",
    "{ x = a[i]*b[j] + c[k]; }",
    "{ x = p->m_v[n][1] * q + r; }",
    "{ y = m_boxes[0]->F() + a*b + c*d; }",
]
