"""Passes added by perm2: idioms taken from notes/match_cookbook.md.

  temps       hoist_multi (one temp for a member load repeated over several statements), unhoist
              (remove such a temp / a reference temp), ref_temp (`T& r = p->m;`)
  loops       elem_ptr (`T* e = &p[i]` local pointer to the element), ptr_walk (index loop gets a second,
              pointer induction variable)
  assignment  reassoc (integer (a+b)+c <-> a+(b+c) <-> (a+c)+b), compound-assign extensions are in
              passes.p_compound_assign
  types       fp_suffix, cast_variant, cmp_sign, fp_local_type, fp_cast        (all --unsafe)
  helpers     inline_helper (call -> body), fold_helper (body -> call)  for helpers/macros defined in
              the project headers the unit includes (helpers.py)
  regalloc    reorder_stmts (adjacent independent assignments), reuse_local, fresh_local

Every "preserving" pass checks its side conditions syntactically (purity, no intervening writes/calls
when memory is read, no jumps into the span); name-based type knowledge makes some of them
approximate, so `perm.sh verify` (full build + equiv.py) remains the final word.
"""
from . import source as S
from . import passes as P
from .passes import T, paren_if, BINP

ASSIGN = S.ASSIGN_OPS
MEMBER_FWD = (".", "->", "::")


# ------------------------------------------------------------------------------------------- analysis

def base_ident(e):
    while True:
        if e.kind in ("member", "index", "paren", "post"):
            e = e.kids[0]
        elif e.kind == "un" and e.op in ("*", "&"):
            e = e.kids[0]
        elif e.kind == "atom":
            return e
        else:
            return None


def tok_is_name(ctx, n, name=None):
    """atom node n is an identifier (optionally with this text)"""
    t = ctx.toks[n.lo]
    return n.kind == "atom" and t.kind == "id" and n.hi - n.lo == 1 and (name is None or t.text == name) \
        and not (n.lo > 0 and ctx.toks[n.lo - 1].text in MEMBER_FWD)


def owned(ctx, st):
    """[(root Expr, leaf stmt)] for every expression inside statement st (nested statements included)"""
    inside = {id(s) for s, _ in st.walk()}
    return [(r, s) for r, s in ctx.all_exprs() if id(s) in inside]


def escaped(ctx):
    if getattr(ctx, "_esc", None) is None:
        esc = set()
        for root, _ in ctx.all_exprs():
            for n, _p in root.walk():
                if n.kind == "un" and n.op == "&":
                    b = base_ident(n.kids[0])
                    if b is not None:
                        esc.add(ctx.toks[b.lo].text)
        for nm, k in ctx.locals.items():
            if k in ("obj", "arr", "unknown"):
                esc.add(nm)
        ctx._esc = esc
    return ctx._esc


class Eff:
    def __init__(self):
        self.assigned = set()   # plain identifiers written (=, op=, ++, --)
        self.stores = []        # other lvalues written (member / index / deref)
        self.calls = False


def effects(ctx, lo, hi):
    e = Eff()
    toks = ctx.toks
    for q in range(lo, hi):
        x = toks[q]
        if x.kind == "id" and x.text in ("new", "delete"):
            e.calls = True
        if x.text == "(" and q > lo and toks[q - 1].kind == "id" and toks[q - 1].text not in S.KEYWORDS:
            e.calls = True
    for root, _ in ctx.all_exprs():
        if root.lo < lo or root.hi > hi:
            continue
        for n, _p in root.walk():
            tgt = None
            if n.kind == "bin" and n.op in ASSIGN:
                tgt = n.kids[0]
            elif n.kind in ("un", "post") and n.op in ("++", "--"):
                tgt = n.kids[0]
            elif n.kind == "un" and n.op == "&":
                b = base_ident(n.kids[0])
                if b is not None:
                    e.assigned.add(toks[b.lo].text)
                continue
            if tgt is None:
                continue
            while tgt.kind == "paren":
                tgt = tgt.kids[0]
            if tgt.kind == "atom":
                e.assigned.add(toks[tgt.lo].text)
            else:
                e.stores.append(tgt)
    return e


def member_names(ctx, e):
    return {ctx.toks[n.hi - 1].text for n, _ in e.walk() if n.kind == "member"}


def reads_mem(ctx, e):
    for n, _ in e.walk():
        if n.kind in ("member", "index") or (n.kind == "un" and n.op == "*"):
            return True
        if n.kind == "atom" and ctx.toks[n.lo].kind == "id":
            nm = ctx.toks[n.hi - 1].text
            if nm not in ctx.locals and nm not in ctx.ti.enum_consts and nm not in ("NULL", "true", "false", "this") \
                    and not (n.lo > 0 and ctx.toks[n.lo - 1].text in MEMBER_FWD):
                return True
            if nm in escaped(ctx):
                return True
    return False


def stable(ctx, e, lo, hi):
    """The (pure) expression e has the same value anywhere in toks[lo:hi]."""
    if not ctx.pure(e):
        return False
    eff = effects(ctx, lo, hi)
    ids = {ctx.toks[n.lo].text for n, _ in e.walk() if tok_is_name(ctx, n)}
    if ids & eff.assigned:
        return False
    if reads_mem(ctx, e) or (ids & escaped(ctx)):
        if eff.calls:
            return False
        names = member_names(ctx, e)
        for lv in eff.stores:
            if lv.kind == "member" and ctx.toks[lv.hi - 1].text not in names:
                continue
            return False
        if ids & escaped(ctx) and eff.stores:
            return False
    return True


def has_jump(ctx, lo, hi):
    return any(lo <= st.lo < hi and st.kind in ("label", "case", "default", "goto") for st, _ in ctx.stmts())


def uncond(e):
    """ids of the nodes of e that are evaluated whenever e is (not under the right side of && || ?:)"""
    out = set()

    def rec(n, ok):
        if ok:
            out.add(id(n))
        for i, k in enumerate(n.kids):
            kid_ok = ok and not (n.kind == "bin" and n.op in ("&&", "||") and i == 1) and not (n.kind == "tern" and i >= 1)
            rec(k, kid_ok)
    rec(e, True)
    return out


def ws_after(decl):
    """whitespace for the statement that follows an inserted declaration: same line break + indent"""
    ws = decl[0].ws
    return ws if chr(10) in ws else " "


def fresh_name(ctx, base):
    used = {t.text for t in ctx.toks}
    k = 0
    while "%s%d" % (base, k) in used:
        k += 1
    return "%s%d" % (base, k)


def is_store_target(par, n):
    return par is not None and ((par.kind == "bin" and par.op in ASSIGN and par.kids[0] is n) or
                                (par.kind in ("un", "post") and par.op in ("++", "--")) or
                                (par.kind == "un" and par.op == "&"))


def replace_nodes(ctx, nodes_toks, insert_at=None, insert=None, remove=None):
    """nodes_toks [(lo, hi, [new tokens])] non-overlapping; optional insertion / removal of a range."""
    toks = list(ctx.toks)
    ops = sorted(nodes_toks, key=lambda x: -x[0])
    for lo, hi, new in ops:
        new = list(new)
        if new:
            new[0] = S.clone(new[0], toks[lo].ws)
        toks[lo:hi] = new
    return toks


# --------------------------------------------------------------------------------------------- temps

def p_hoist_multi(ctx):
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        occ = {}
        for si, st in enumerate(body):
            if st.kind in ("decl",) and (len(st.names) != 1 or not st.names[0]["init"] or st.names[0]["init"][2] != "="):
                continue
            for root, s2 in owned(ctx, st):
                unc = uncond(root) if (s2 is st and st.kind in ("expr", "return", "decl", "if", "switch")) else set()
                for n, par in root.walk():
                    if n.kind == "member" and ctx.pure(n):
                        txt = S.text_of(ctx.toks, n.lo, n.hi)
                        occ.setdefault(txt, []).append((si, n, id(n) in unc, par))
        for txt, lst in occ.items():
            k0 = next((k for k, x in enumerate(lst) if x[2]), None)
            if k0 is None:
                continue
            lst = lst[k0:]
            if len(lst) < 2:
                continue
            n0 = lst[0][1]
            name = ctx.toks[n0.hi - 1].text
            ty = ctx.ti.type_text(name)
            if not ty or ctx.ti.kind_of(name) not in ("int", "ptr", "fp"):
                continue
            if any(is_store_target(p, n) or (p is not None and p.kind == "index" and p.kids[0] is n) for _, n, _, p in lst):
                continue
            si0, sj = lst[0][0], lst[-1][0]
            lo, hi = body[si0].lo, body[sj].hi
            if has_jump(ctx, lo, hi) or not stable(ctx, n0, lo, hi):
                continue
            sites.append((body[si0], [n for _, n, _, _ in lst], ty))
    s = ctx.pick(sites)
    if s is None:
        return None
    st, ns, ty = s
    nm = fresh_name(ctx, "tmp")
    decl = T(ty + " " + nm + " =") + ctx.sub(ns[0].lo, ns[0].hi) + T(";")
    decl[0].ws = ctx.toks[st.lo].ws
    ops = [(n.lo, n.hi, T(nm)) for n in ns]
    toks = replace_nodes(ctx, ops)
    shift = sum(len(t[2]) - (t[1] - t[0]) for t in ops if t[0] < st.lo)
    pos = st.lo + shift
    toks[pos] = S.clone(toks[pos], ws_after(decl))
    return toks[:pos] + decl + toks[pos:]


def p_unhoist(ctx):
    """Remove a temp: `T t = e;` (value) or `T& t = lvalue;` -> every use replaced by e."""
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        for i, d in enumerate(body):
            if d.kind != "decl" or len(d.names) != 1 or d.static:
                continue
            dd = d.names[0]
            if not dd["init"] or dd["init"][2] != "=" or dd["arr"]:
                continue
            nm = dd["name"]
            isref = ctx.toks[dd["name_i"] - 1].text == "&"
            lo, hi, _ = dd["init"]
            try:
                e = ctx.expr(lo, hi)
            except S.ParseError:
                continue
            if not ctx.pure(e):
                continue
            uses = []
            for si in range(i + 1, len(body)):
                for root, _s2 in owned(ctx, body[si]):
                    for n, par in root.walk():
                        if tok_is_name(ctx, n, nm):
                            uses.append((si, n, par))
            total = sum(1 for si in range(i + 1, len(body)) for q in range(body[si].lo, body[si].hi)
                        if ctx.toks[q].text == nm and ctx.toks[q - 1].text not in MEMBER_FWD)
            if not uses or total != len(uses):
                continue
            last = max(u[0] for u in uses)
            slo, shi = body[i + 1].lo, body[last].hi
            if has_jump(ctx, slo, shi):
                continue
            if isref:
                if e.kind not in ("member", "index") or any(par is not None and par.kind == "un" and par.op == "&" and False for _, _, par in uses):
                    continue
            else:
                if any(is_store_target(par, n) for _, n, par in uses):
                    continue
                dk = ctx.locals.get(nm)
                if dk != ctx.kind(e) or dk not in ("int", "ptr", "fp"):
                    continue
                if dk == "int" and d.tname not in ("int", "long", "DWORD", "BOOL", "unsigned", "UINT", "LONG", "ULONG"):
                    continue
            if not stable(ctx, e, slo, shi):
                continue
            sites.append((d, e, [n for _, n, _ in uses], isref))
    s = ctx.pick(sites)
    if s is None:
        return None
    d, e, ns, isref = s
    rep = ctx.sub(e.lo, e.hi) if isref else paren_if(ctx, e, 15)
    ops = [(n.lo, n.hi, rep) for n in ns] + [(d.lo, d.hi, [])]
    toks = list(ctx.toks)
    for lo, hi, new in sorted(ops, key=lambda x: -x[0]):
        new = [S.clone(t) for t in new]
        if new:
            new[0] = S.clone(new[0], toks[lo].ws)
        toks[lo:hi] = new
    return toks


def p_ref_temp(ctx):
    """`T& r = p->m;` introduced for a member of a local pointer used several times (also as store
    target); r denotes the same object as p->m as long as p is not reassigned."""
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        occ = {}
        for si, st in enumerate(body):
            if st.kind == "decl" and (len(st.names) != 1 or not st.names[0]["init"] or st.names[0]["init"][2] != "="):
                continue
            for root, _s2 in owned(ctx, st):
                for n, par in root.walk():
                    if n.kind == "member" and n.kids[0].kind == "atom" and tok_is_name(ctx, n.kids[0]) and ctx.pure(n):
                        nm0 = ctx.toks[n.kids[0].lo].text
                        if nm0 in ctx.locals or nm0 in ctx.ti.name_kinds and False:
                            occ.setdefault(S.text_of(ctx.toks, n.lo, n.hi), []).append((si, n, par, nm0))
        for txt, lst in occ.items():
            if len(lst) < 2:
                continue
            name = ctx.toks[lst[0][1].hi - 1].text
            ty = ctx.ti.type_text(name)
            if not ty:
                continue
            if any(p is not None and ((p.kind == "index" and p.kids[0] is n) or (p.kind == "un" and p.op == "&")) for _, n, p, _ in lst):
                continue
            base = lst[0][3]
            if ctx.locals.get(base) not in ("ptr", "obj"):
                continue
            si0, sj = lst[0][0], lst[-1][0]
            lo, hi = body[si0].lo, body[sj].hi
            if has_jump(ctx, lo, hi) or base in effects(ctx, lo, hi).assigned or base in escaped(ctx):
                continue
            sites.append((body[si0], [n for _, n, _, _ in lst], ty))
    s = ctx.pick(sites)
    if s is None:
        return None
    st, ns, ty = s
    nm = fresh_name(ctx, "ref")
    decl = T(ty + " & " + nm + " =") + ctx.sub(ns[0].lo, ns[0].hi) + T(";")
    decl[0].ws = ctx.toks[st.lo].ws
    ops = [(n.lo, n.hi, T(nm)) for n in ns]
    toks = replace_nodes(ctx, ops)
    shift = sum(len(t[2]) - (t[1] - t[0]) for t in ops if t[0] < st.lo)
    pos = st.lo + shift
    toks[pos] = S.clone(toks[pos], ws_after(decl))
    return toks[:pos] + decl + toks[pos:]


# ------------------------------------------------------------------------------------------- loops

def elem_type(ctx, pe):
    nm = None
    if pe.kind == "atom" and tok_is_name(ctx, pe):
        nm = ctx.toks[pe.lo].text
    elif pe.kind == "member":
        nm = ctx.toks[pe.hi - 1].text
    if not nm:
        return None
    ty = ctx.ti.type_text(nm)
    if not ty or not ty.rstrip().endswith("*"):
        return None
    el = ty.rstrip()[:-1].strip()
    if not el or el == "void" or "(" in el:
        return None
    return el


def elem_occurrences(ctx, st_list):
    """{(ptext, itext): [(node, parent)]} for index nodes p[i] with p a name/member chain and a simple index"""
    out = {}
    for st in st_list:
        for root, _ in owned(ctx, st):
            for n, par in root.walk():
                if n.kind == "index" and ctx.pure(n):
                    pe, ie = n.kids
                    if pe.kind in ("atom", "member") and (ie.kind == "atom" or (ie.kind == "bin" and ie.op in ("+", "-")
                                                                               and all(k.kind == "atom" for k in ie.kids))):
                        out.setdefault((S.text_of(ctx.toks, pe.lo, pe.hi), S.text_of(ctx.toks, ie.lo, ie.hi)), []).append((n, par))
    return out


def elem_repl(ctx, n, par, nm):
    """(lo, hi, tokens) replacing the element access n by the local pointer nm"""
    if par is not None and par.kind == "member" and par.op == "." and par.kids[0] is n:
        return (n.lo, par.opi + 1, T(nm + "->"))
    if par is not None and par.kind == "un" and par.op == "&" and par.kids[0] is n:
        return (par.lo, par.hi, T(nm))
    return (n.lo, n.hi, T("(*" + nm + ")"))


def p_elem_ptr(ctx):
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        for key, lst in elem_occurrences(ctx, body).items():
            first = min(lst, key=lambda x: x[0].lo)[0]
            pe, ie = first.kids
            el = elem_type(ctx, pe)
            if not el:
                continue
            si0 = max(i for i, s in enumerate(body) if s.lo <= first.lo)
            sj = max(i for i, s in enumerate(body) if any(s.lo <= x[0].lo < s.hi for x in lst))
            lo, hi = body[si0].lo, body[sj].hi
            if has_jump(ctx, lo, hi) or any(is_store_target(p, n) and p.kind == "un" and p.op in ("++", "--") for n, p in lst):
                continue
            if not (stable(ctx, pe, lo, hi) and stable(ctx, ie, lo, hi)):
                continue
            # an index used as the first thing evaluated before si0 is fine; but the declaration sits
            # before statement si0, which must not itself assign the index/pointer before the use
            sites.append((body[si0], lst, el))
    s = ctx.pick(sites)
    if s is None:
        return None
    st, lst, el = s
    nm = fresh_name(ctx, "elem")
    n0 = lst[0][0]
    decl = T(el + " * " + nm + " = &") + ctx.sub(n0.lo, n0.hi) + T(";")
    decl[0].ws = ctx.toks[st.lo].ws
    ops = [elem_repl(ctx, n, p, nm) for n, p in lst]
    toks = replace_nodes(ctx, ops)
    shift = sum(len(t[2]) - (t[1] - t[0]) for t in ops if t[0] < st.lo)
    pos = st.lo + shift
    toks[pos] = S.clone(toks[pos], ws_after(decl))
    return toks[:pos] + decl + toks[pos:]


def p_ptr_walk(ctx):
    """for (i = A; c; i++) body using p[i]  ->  { T* e = p + A; for (i = A; c; i++, e++) body with e }"""
    sites = []
    for st, _ in ctx.stmts(("for",)):
        if st.init[1] <= st.init[0] or st.step[1] <= st.step[0]:
            continue
        try:
            init = ctx.expr(*st.init)
            step = ctx.expr(*st.step)
        except S.ParseError:
            continue
        if not (init.kind == "bin" and init.op == "=" and tok_is_name(ctx, init.kids[0])):
            continue
        iv = ctx.toks[init.kids[0].lo].text
        if not ((step.kind in ("post", "un") and step.op == "++" and tok_is_name(ctx, step.kids[0], iv)) or
                (step.kind == "bin" and step.op == "+=" and tok_is_name(ctx, step.kids[0], iv)
                 and S.text_of(ctx.toks, step.kids[1].lo, step.kids[1].hi) == "1")):
            continue
        if not ctx.pure(init.kids[1]):
            continue
        for (pt, it), lst in elem_occurrences(ctx, [st.body]).items():
            if it != iv:
                continue
            pe = lst[0][0].kids[0]
            el = elem_type(ctx, pe)
            if not el:
                continue
            lo, hi = st.body.lo, st.body.hi
            eff = effects(ctx, lo, hi)
            if iv in eff.assigned or has_jump(ctx, lo, hi):
                continue
            if not stable(ctx, pe, lo, hi):
                continue
            # pointer must be unchanged by the condition/step as well
            if not stable(ctx, pe, st.cond[0], st.cond[1]):
                continue
            sites.append((st, init, lst, el, pe))
    s = ctx.pick(sites)
    if s is None:
        return None
    st, init, lst, el, pe = s
    nm = fresh_name(ctx, "walk")
    start = init.kids[1]
    zero = S.text_of(ctx.toks, start.lo, start.hi) == "0"
    pre = T("{") + T(el + " * " + nm + " =") + ctx.sub(pe.lo, pe.hi) + \
        ([] if zero else T("+") + paren_if(ctx, start, 12)) + T(";")
    ops = [elem_repl(ctx, n, p, nm) for n, p in lst]
    toks = replace_nodes(ctx, ops)
    shift_before = sum(len(t[2]) - (t[1] - t[0]) for t in ops if t[0] < st.step[1])
    pos = st.step[1] + shift_before
    toks = toks[:pos] + T(", " + nm + "++") + toks[pos:]
    shift_all = sum(len(t[2]) - (t[1] - t[0]) for t in ops if t[0] < st.lo)
    lo = st.lo + shift_all
    end = st.hi + sum(len(t[2]) - (t[1] - t[0]) for t in ops) + 3
    toks[lo] = S.clone(toks[lo], " ")
    return toks[:lo] + pre + toks[lo:end] + T("}") + toks[end:]


# ---------------------------------------------------------------------------------- reassociation

REASSOC_OPS = {"+", "*", "&", "|", "^"}


def p_reassoc(ctx):
    sites = []
    for root, _ in ctx.all_exprs():
        for n, _p in root.walk():
            if n.kind != "bin" or n.op not in REASSOC_OPS or not ctx.pure(n) or ctx.allow_fp is None:
                continue
            okk = ("int", "ptr") if n.op == "+" else ("int",)
            if not all(ctx.kind(k) in okk for k in n.kids) or not ctx.int_only(n):
                continue
            l, r = n.kids
            lu = l.kids[0] if l.kind == "paren" else l
            ru = r.kids[0] if r.kind == "paren" else r
            if lu.kind == "bin" and lu.op == n.op and ctx.int_only(lu):
                sites.append(("l_to_r", n, lu, r))
                sites.append(("l_swap", n, lu, r))
            if ru.kind == "bin" and ru.op == n.op and ctx.int_only(ru):
                sites.append(("r_to_l", n, l, ru))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, n, a, b = s
    op = n.op
    p = BINP(op)

    def sub(e, minp):
        return paren_if(ctx, e, minp)
    if how == "l_to_r":      # (x op y) op z -> x op (y op z)
        x, y = a.kids
        z = b
        new = sub(x, p) + T(op) + T("(") + sub(y, p) + T(op) + sub(z, p) + T(")")
    elif how == "l_swap":    # (x op y) op z -> (x op z) op y
        x, y = a.kids
        z = b
        new = T("(") + sub(x, p) + T(op) + sub(z, p) + T(")") + T(op) + sub(y, p)
    else:                    # x op (y op z) -> (x op y) op z
        x = a
        y, z = b.kids
        new = T("(") + sub(x, p) + T(op) + sub(y, p) + T(")") + T(op) + sub(z, p)
    return ctx.splice(n.lo, n.hi, new)


# ------------------------------------------------------------------------------------------- types

def p_fp_suffix(ctx):
    """`1.0f` <-> `1.0`"""
    sites = []
    for i, t in enumerate(ctx.toks):
        if t.kind == "num" and not t.text.lower().startswith("0x") and ("." in t.text or "e" in t.text.lower()):
            sites.append(i)
    i = ctx.pick(sites)
    if i is None:
        return None
    t = ctx.toks[i]
    if t.text[-1] in "fF":
        new = t.text[:-1]
    elif t.text[-1] in "lL":
        return None
    else:
        new = t.text + "f"
    toks = list(ctx.toks)
    toks[i] = S.Tok("num", new, t.ws)
    return toks


INT_CAST_WORDS = {"int", "unsigned", "short", "char", "long", "signed"}


def p_cast_variant(ctx):
    """remove an integer cast, or change its type"""
    sites = []
    for root, _ in ctx.all_exprs():
        for n, _p in root.walk():
            if n.kind == "cast":
                lo, hi = n.op
                words = [t.text for t in ctx.toks[lo + 1:hi - 1]]
                if words and all(w in INT_CAST_WORDS for w in words):
                    sites.append(n)
    n = ctx.pick(sites)
    if n is None:
        return None
    lo, hi = n.op
    opts = ["int", "unsigned int", "short", "unsigned short", "char", "unsigned char", "remove"]
    cur = " ".join(t.text for t in ctx.toks[lo + 1:hi - 1])
    ch = ctx.rng.choice([o for o in opts if o != cur])
    operand = n.kids[0]
    if ch == "remove":
        return ctx.splice(n.lo, n.hi, paren_if(ctx, operand, 15))
    return ctx.splice(lo, hi, T("(" + ch + ")"))


def p_cmp_sign(ctx):
    """signed <-> unsigned comparison: cast one operand (or both) of < > <= >="""
    sites = []
    for root, _ in ctx.all_exprs():
        for n, _p in root.walk():
            if n.kind == "bin" and n.op in ("<", ">", "<=", ">=") and all(ctx.kind(k) == "int" for k in n.kids):
                sites.append(n)
    n = ctx.pick(sites)
    if n is None:
        return None
    ty = ctx.rng.choice(["unsigned int", "int", "unsigned short", "unsigned char"])
    a, b = n.kids
    which = ctx.rng.choice(["a", "b", "ab"])
    p = BINP(n.op)
    ta = T("(" + ty + ")") + paren_if(ctx, a, 15) if "a" in which else paren_if(ctx, a, p - 1)
    tb = T("(" + ty + ")") + paren_if(ctx, b, 15) if "b" in which else paren_if(ctx, b, p)
    return ctx.splice(n.lo, n.hi, ta + T(n.op) + tb)


def p_fp_local_type(ctx):
    """float <-> double for a local / temp"""
    sites = [st for st, _ in ctx.decls if st.tname in ("float", "double") and not any(d["ptr"] or d["arr"] for d in st.names)
             and not st.static]
    st = ctx.pick(sites)
    if st is None:
        return None
    return ctx.splice(st.type_lo, st.type_hi, T("double" if st.tname == "float" else "float"))


def p_fp_cast(ctx):
    """(float) / (double) cast around a floating-point operand"""
    sites = []
    for root, _ in ctx.all_exprs():
        for n, par in root.walk():
            if n.kind in ("atom", "member", "index", "call") and ctx.kind(n) == "fp" and par is not None and par.kind in ("bin", "call") \
                    and not (par.kind == "bin" and par.op in ASSIGN and par.kids[0] is n) and not (par.kind == "call" and par.kids[0] is n):
                if n.kind == "atom" and ctx.toks[n.lo].kind == "num":
                    continue
                sites.append(n)
    n = ctx.pick(sites)
    if n is None:
        return None
    ty = ctx.rng.choice(["float", "double"])
    return ctx.splice(n.lo, n.hi, T("(" + ty + ")") + paren_if(ctx, n, 15))


# ------------------------------------------------------------------------------------ register allocation

def stmt_info(ctx, st):
    """for `L = R;` / `L op= R;` -> dict(w=key, r=idents, mem=member names read, wild=bool, wwild=bool)"""
    if st.kind != "expr":
        return None
    try:
        e = ctx.expr(*st.expr)
    except S.ParseError:
        return None
    if not (e.kind == "bin" and e.op in ASSIGN):
        return None
    lhs, rhs = e.kids
    if S.has_side_effects(ctx.toks, lhs) or S.has_side_effects(ctx.toks, rhs):
        return None
    esc = escaped(ctx)
    info = dict(w=None, ids=set(), mem=set(), wild=False, wwild=False, wmem=None, wlocal=None)
    reads = [rhs] + ([lhs] if e.op != "=" else [])
    while lhs.kind == "paren":
        lhs = lhs.kids[0]
    if lhs.kind == "atom" and tok_is_name(ctx, lhs):
        nm = ctx.toks[lhs.lo].text
        if nm in ctx.locals and nm not in esc:
            info["wlocal"] = nm
        else:
            info["wwild"] = True
    elif lhs.kind == "member":
        info["wmem"] = ctx.toks[lhs.hi - 1].text
        reads.append(lhs.kids[0])
    else:
        info["wwild"] = True
        reads.append(lhs)
    for r in reads:
        for n, _ in r.walk():
            if n.kind == "atom" and tok_is_name(ctx, n):
                nm = ctx.toks[n.lo].text
                info["ids"].add(nm)
                if nm in esc or (nm not in ctx.locals and nm not in ctx.ti.enum_consts and nm not in ("this", "NULL", "true", "false")):
                    info["wild"] = True
            elif n.kind == "member":
                info["mem"].add(ctx.toks[n.hi - 1].text)
            elif n.kind in ("index",) or (n.kind == "un" and n.op == "*"):
                info["wild"] = True
    if info["mem"]:
        pass
    return info


def conflict(a, b):
    for x, y in ((a, b), (b, a)):
        if x["wlocal"] and (x["wlocal"] in y["ids"] or x["wlocal"] == y["wlocal"]):
            return True
        if x["wmem"] and (y["wild"] or x["wmem"] in y["mem"] or x["wmem"] == y["wmem"] or y["wwild"]):
            return True
        if x["wwild"] and (y["wild"] or y["mem"] or y["wmem"] or y["wwild"]):
            return True
    return False


def p_reorder_stmts(ctx):
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        for i in range(len(blk.body) - 1):
            a, b = blk.body[i], blk.body[i + 1]
            ia, ib = stmt_info(ctx, a), stmt_info(ctx, b)
            if ia and ib and not conflict(ia, ib):
                sites.append((a, b))
    s = ctx.pick(sites)
    if s is None:
        return None
    a, b = s
    na = ctx.sub(a.lo, a.hi)
    na[0].ws = ctx.toks[b.lo].ws  # keep one statement per line
    return ctx.splice(a.lo, b.hi, ctx.sub(b.lo, b.hi) + na)


def decl_type_text(ctx, d):
    return S.text_of(ctx.toks, d.type_lo, d.type_hi)


def rename_uses(ctx, lo, hi, old, new, toks):
    """replace identifier `old` (not a member name) by `new` in toks[lo:hi]; returns count"""
    c = 0
    for q in range(lo, hi):
        if toks[q].kind == "id" and toks[q].text == old and toks[q - 1].text not in MEMBER_FWD:
            toks[q] = S.Tok("id", new, toks[q].ws)
            c += 1
    return c


def p_reuse_local(ctx):
    """two same-typed locals with disjoint lifetimes share one variable"""
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        ds = [(i, s) for i, s in enumerate(body) if s.kind == "decl" and len(s.names) == 1 and not s.static
              and not s.names[0]["arr"] and not s.names[0]["ptr"] and P.scalar_decl(ctx, s)]
        for x in range(len(ds)):
            for y in range(x + 1, len(ds)):
                (i, a), (j, b) = ds[x], ds[y]
                if decl_type_text(ctx, a) != decl_type_text(ctx, b):
                    continue
                an, bn = a.names[0]["name"], b.names[0]["name"]
                if ctx.toks[a.names[0]["name_i"] - 1].text == "&" or ctx.toks[b.names[0]["name_i"] - 1].text == "&":
                    continue
                # a not used at or after decl b (a's lifetime ended before)
                last_a = max([q for q in range(a.hi, blk.hi) if ctx.toks[q].text == an and ctx.toks[q - 1].text not in MEMBER_FWD] or [-1])
                if last_a == -1 or last_a >= b.lo:
                    continue
                if has_jump(ctx, a.lo, blk.hi):
                    continue
                # b must not be used before its decl (it cannot) and b's init must not need a
                sites.append((blk, a, b, an, bn))
    s = ctx.pick(sites)
    if s is None:
        return None
    blk, a, b, an, bn = s
    toks = list(ctx.toks)
    rename_uses(ctx, b.hi, blk.hi, bn, an, toks)
    dd = b.names[0]
    if dd["init"] and dd["init"][2] == "=":
        init = ctx.sub(dd["init"][0], dd["init"][1])
        new = T(an + " =") + init + T(";")
        new = [S.clone(t) for t in new]
        # re-read the initialiser from the renamed token list so renames inside it are kept
        init2 = [S.clone(t) for t in toks[dd["init"][0]:dd["init"][1]]]
        for t in init2:
            pass
        new = T(an + " =") + init2 + T(";")
        new[0] = S.clone(new[0], toks[b.lo].ws)
        toks[b.lo:b.hi] = new
    elif dd["init"]:
        return None
    else:
        toks[b.lo:b.hi] = []
    return toks


def p_fresh_local(ctx):
    """`x = e;` (later reassignment of a block-local) -> `T x2 = e;` and later uses renamed"""
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        for k, st in enumerate(body):
            if st.kind != "expr":
                continue
            try:
                e = ctx.expr(*st.expr)
            except S.ParseError:
                continue
            if not (e.kind == "bin" and e.op == "=" and tok_is_name(ctx, e.kids[0])):
                continue
            nm = ctx.toks[e.kids[0].lo].text
            decl = None
            for j in range(k):
                d = body[j]
                if d.kind == "decl" and len(d.names) == 1 and d.names[0]["name"] == nm and not d.static \
                        and not d.names[0]["arr"] and not d.names[0]["ptr"] and P.scalar_decl(ctx, d) \
                        and ctx.toks[d.names[0]["name_i"] - 1].text != "&":
                    decl = d
            if decl is None or nm in escaped(ctx):
                continue
            used_between = any(ctx.toks[q].text == nm for j in range(body.index(decl) + 1, k) for q in range(body[j].lo, body[j].hi))
            used_after = any(ctx.toks[q].text == nm and ctx.toks[q - 1].text not in MEMBER_FWD
                             for j in range(k + 1, len(body)) for q in range(body[j].lo, body[j].hi))
            if not used_after or not used_between or has_jump(ctx, decl.lo, blk.hi):
                continue
            sites.append((blk, st, e, decl, nm, k))
    s = ctx.pick(sites)
    if s is None:
        return None
    blk, st, e, decl, nm, k = s
    new = fresh_name(ctx, nm + "_")
    toks = list(ctx.toks)
    for j in range(k + 1, len(blk.body)):
        rename_uses(ctx, blk.body[j].lo, blk.body[j].hi, nm, new, toks)
    rhs = [S.clone(t) for t in toks[e.kids[1].lo:e.kids[1].hi]]
    ty = [S.clone(t) for t in ctx.toks[decl.type_lo:decl.type_hi]]
    nt = ty + T(new + " =") + rhs + T(";")
    nt[0] = S.clone(nt[0], toks[st.lo].ws)
    toks[st.lo:st.hi] = nt
    return toks


# ---------------------------------------------------------------------------------------------- helpers

def kind_of_ptype(ctx, ptoks):
    ts = [t for t in ptoks if t not in ("const", "&", "volatile")]
    if not ts:
        return None
    star = "*" in ptoks
    return ctx.ti.kind_of_type(" ".join(t for t in ts if t != "*"), "*" if star else "", ctx.ti.typedef_kind)


NARROW = {"char", "short", "bool", "BYTE", "WORD", "UCHAR", "USHORT", "float", "double", "FLOAT", "__int64", "u8", "u16",
          "s8", "s16"}


def arg_ok(ctx, h, args):
    for ptoks, a in zip(h.ptypes, args):
        if not ptoks:
            continue  # macro: no conversion
        pk = kind_of_ptype(ctx, ptoks)
        ak = ctx.kind(a)
        narrow = any(t in NARROW for t in ptoks) and "*" not in ptoks
        if pk in ("int", "fp") and "&" not in ptoks:
            if ak != pk or narrow:
                return False
        elif pk == "ptr":
            if ak not in ("ptr", "unknown", "int") and a.kind != "atom":
                return False
        elif "&" in ptoks:
            if a.kind not in ("atom", "member", "index", "un"):
                return False
    return True


def ret_ok(h):
    return not any(t in NARROW for t in h.ret) or h.is_macro


def subst_body(ctx, h, args, obj, objop):
    """tokens of the helper body with params replaced by the argument tokens; member names get the
    object prefix (obj None = bare call inside the class)."""
    out = []
    body = h.body
    pi = {p: k for k, p in enumerate(h.params)}
    whole_param = len(body) == 1
    for q, t in enumerate(body):
        prev = body[q - 1].text if q else ""
        nxt = body[q + 1].text if q + 1 < len(body) else ""
        if t.kind == "id" and t.text in pi and prev not in MEMBER_FWD:
            a = args[pi[t.text]]
            at = ctx.sub(a.lo, a.hi)
            need = not whole_param and a.prec() < 16
            out.extend(T("(") + at + T(")") if need else at)
        elif t.kind == "id" and t.text == "this" and obj is not None:
            out.extend(ctx.sub(obj.lo, obj.hi) if obj.prec() >= 16 else T("(") + ctx.sub(obj.lo, obj.hi) + T(")"))
        elif t.kind == "id" and obj is not None and h.cls and prev not in MEMBER_FWD and \
                (t.text.startswith("m_") or (nxt == "(" and (t.text.startswith("FUN_") or t.text.startswith("VTable")))):
            out.extend((ctx.sub(obj.lo, obj.hi) if obj.prec() >= 16 else T("(") + ctx.sub(obj.lo, obj.hi) + T(")")) + T(objop))
            out.append(S.clone(t, " "))
        else:
            out.append(S.clone(t, " "))
    return out


def obj_class(ctx, obj):
    """class name of the object expression of a member call, when it can be told from names/casts"""
    while obj.kind == "paren":
        obj = obj.kids[0]
    if obj.kind == "atom" and ctx.toks[obj.lo].text == "this":
        return getattr(ctx.ti, "cur_class", None)
    if obj.kind == "cast":
        lo, hi = obj.op
        ws = [t.text for t in ctx.toks[lo + 1:hi - 1] if t.text not in ("*", "&", "const", "struct", "class")]
        return ws[-1] if ws else None
    nm = None
    if obj.kind == "atom" and tok_is_name(ctx, obj):
        nm = ctx.toks[obj.lo].text
    elif obj.kind == "member":
        nm = ctx.toks[obj.hi - 1].text
    if nm:
        ty = ctx.ti.type_text(nm)
        if ty:
            ws = [w for w in ty.replace("*", " ").replace("&", " ").split() if w not in ("const", "struct", "class")]
            return ws[-1] if ws else None
    return None


def class_ok(ctx, h, obj):
    """a member helper of class h.cls may be expanded/folded for this object (None = bare call)"""
    if not h.cls:
        return True
    cur = getattr(ctx.ti, "cur_class", None)
    if obj is None:
        return cur == h.cls
    return obj_class(ctx, obj) == h.cls


def p_inline_helper(ctx):
    db = getattr(ctx.ti, "helpers", None)
    if db is None:
        return None
    sites = []
    for root, st in ctx.all_exprs():
        for n, par in root.walk():
            if n.kind != "call":
                continue
            callee = n.kids[0]
            args = n.kids[1:]
            obj = None
            if callee.kind == "atom" and tok_is_name(ctx, callee):
                name = ctx.toks[callee.lo].text
            elif callee.kind == "member":
                name = ctx.toks[callee.hi - 1].text
                obj = callee.kids[0]
            else:
                continue
            hs = [h for h in db.helpers.get(name, ()) if len(h.params) == len(args)]
            if len(hs) != 1:
                continue
            h = hs[0]
            if h.is_macro and obj is not None:
                continue
            if h.cls is None and obj is not None:
                continue
            if not class_ok(ctx, h, obj):
                continue
            if not arg_ok(ctx, h, args) or not ret_ok(h):
                continue
            uses = {p: sum(1 for b in h.body if b.text == p) for p in h.params}
            if any(uses[p] != 1 and not ctx.pure(a) for p, a in zip(h.params, args)):
                continue
            if h.kind == "stmts" and not (st.kind == "expr" and root is n):
                continue
            if h.kind == "expr" and any(b.text in ("this",) for b in h.body) and obj is None:
                pass
            sites.append((n, par, st, root, h, obj, callee))
    s = ctx.pick(sites)
    if s is None:
        return None
    n, par, st, root, h, obj, callee = s
    objop = callee.op if obj is not None else ""
    body = subst_body(ctx, h, n.kids[1:], obj, objop)
    if h.kind == "stmts":
        new = T("{") + body + T("}")
        return ctx.splice(st.lo, st.hi, new)
    if root is n and st.kind == "expr" or len(body) == 1:
        return ctx.splice(n.lo, n.hi, body)
    return ctx.splice(n.lo, n.hi, T("(") + body + T(")"))


def tmatch(ctx, h, tn, tt, cn, ct, bind):
    while tn.kind == "paren":
        tn = tn.kids[0]
    while cn.kind == "paren":
        cn = cn.kids[0]
    if tn.kind == "atom":
        tk = tt[tn.lo]
        if tk.kind == "id" and tk.text in h.params and tn.hi - tn.lo == 1:
            seg = S.text_of(ct, cn.lo, cn.hi)
            if tk.text in bind:
                return bind[tk.text][0] == seg
            bind[tk.text] = (seg, cn)
            return True
        if h.cls and tk.kind == "id" and tk.text.startswith("m_"):
            if cn.kind == "atom" and ct[cn.lo].text == tk.text:
                this = ("", "")
            elif cn.kind == "member" and ct[cn.hi - 1].text == tk.text and cn.kids[0].prec() >= 16:
                this = (S.text_of(ct, cn.kids[0].lo, cn.kids[0].hi), cn.op)
                bind["@thisnode"] = cn.kids[0]
            else:
                return False
            if "@this" in bind and bind["@this"] != this:
                return False
            bind["@this"] = this
            return True
        return cn.kind == "atom" and cn.hi - cn.lo == tn.hi - tn.lo and \
            S.text_of(ct, cn.lo, cn.hi) == S.text_of(tt, tn.lo, tn.hi)
    if tn.kind != cn.kind:
        return False
    if tn.kind == "bin":
        return tn.op == cn.op and tmatch(ctx, h, tn.kids[0], tt, cn.kids[0], ct, bind) and \
            tmatch(ctx, h, tn.kids[1], tt, cn.kids[1], ct, bind)
    if tn.kind in ("un", "post"):
        return tn.op == cn.op and tmatch(ctx, h, tn.kids[0], tt, cn.kids[0], ct, bind)
    if tn.kind == "member":
        return tn.op == cn.op and tt[tn.hi - 1].text == ct[cn.hi - 1].text and \
            tmatch(ctx, h, tn.kids[0], tt, cn.kids[0], ct, bind)
    if tn.kind == "cast":
        return S.text_of(tt, tn.op[0], tn.op[1]) == S.text_of(ct, cn.op[0], cn.op[1]) and \
            tmatch(ctx, h, tn.kids[0], tt, cn.kids[0], ct, bind)
    if tn.kind == "sizeof":
        return S.text_of(tt, tn.lo, tn.hi) == S.text_of(ct, cn.lo, cn.hi)
    if len(tn.kids) != len(cn.kids):
        return False
    return all(tmatch(ctx, h, a, tt, b, ct, bind) for a, b in zip(tn.kids, cn.kids))


def helper_template(ctx, h):
    if h.expr is None and h.stmts is None:
        try:
            if h.kind == "expr":
                h.expr = S.parse_expr(h.body, 0, len(h.body), ctx.types)
            else:
                out, cur = [], []
                for t in h.body:
                    if t.text == ";":
                        out.append(S.parse_expr(cur, 0, len(cur), ctx.types))
                        cur = []
                    else:
                        cur.append(t)
                h.stmts = out
        except (S.ParseError, IndexError, KeyError, RecursionError):
            h.expr, h.stmts = False, False
    return h.expr if h.kind == "expr" else h.stmts


def fold_candidates(ctx, db):
    out = []
    names = [h for hs in db.helpers.values() for h in hs]
    return names


def p_fold_helper(ctx):
    db = getattr(ctx.ti, "helpers", None)
    if db is None:
        return None
    sites = []
    exprs = ctx.all_exprs()
    for h in [h for hs in db.helpers.values() for h in hs]:
        tpl = helper_template(ctx, h)
        if not tpl or len(h.body) < 3 and h.kind == "expr":
            continue
        if h.kind == "expr":
            if tpl.kind == "atom" or (tpl.kind == "paren" and tpl.kids[0].kind == "atom"):
                continue
            for root, st in exprs:
                for n, par in root.walk():
                    if n.kind != tpl.kind and not (tpl.kind == "paren"):
                        continue
                    if par is not None and par.kind == "call" and par.kids[0] is n:
                        continue
                    bind = {}
                    if tmatch(ctx, h, tpl, h.body, n, ctx.toks, bind) and all(p in bind for p in h.params):
                        sites.append((h, n, bind, None))
        else:
            if len(tpl) < 1 or any(t.kind == "atom" for t in tpl):
                continue
            for blk, _ in ctx.stmts(("block",)):
                body = blk.body
                for i in range(len(body) - len(tpl) + 1):
                    bind = {}
                    ok = True
                    es = []
                    for k, tn in enumerate(tpl):
                        st = body[i + k]
                        if st.kind != "expr":
                            ok = False
                            break
                        try:
                            ce = ctx.expr(*st.expr)
                        except S.ParseError:
                            ok = False
                            break
                        if not tmatch(ctx, h, tn, h.body, ce, ctx.toks, bind):
                            ok = False
                            break
                    if ok and all(p in bind for p in h.params):
                        sites.append((h, (body[i], body[i + len(tpl) - 1]), bind, None))
    # keep only sites whose arguments pass the conversion checks
    good = []
    for h, node, bind, _ in sites:
        args = [bind[p][1] for p in h.params]
        if arg_ok(ctx, h, args) and ret_ok(h) and all(ctx.pure(a) for a in args):
            good.append((h, node, bind))
    s = ctx.pick(good)
    if s is None:
        return None
    h, node, bind = s
    this = bind.get("@this")
    if h.cls and this is None:
        return None
    if h.cls and not class_ok(ctx, h, bind.get("@thisnode") if this and this[0] else None):
        return None
    pre = "" if not h.cls or this[0] == "" else this[0] + this[1]
    if h.cls and this and this[0] == "" and h.kind == "expr" and False:
        pass
    args = []
    for p in h.params:
        a = bind[p][1]
        args += ctx.sub(a.lo, a.hi) + T(",")
    args = args[:-1]
    call = T(pre + h.name + "(") + args + T(")")
    if h.kind == "expr":
        return ctx.splice(node.lo, node.hi, call)
    first, last = node
    return ctx.splice(first.lo, last.hi, call + T(";"))


# ---------------------------------------------------------------------------------------------- registry

def p_commute_any(ctx):
    """swap the operands of + * & | ^ == != without the integer/pointer type checks (pure operands
    only). Exact for integers, pointers and IEEE floats; wrong only for a class with an asymmetric
    operator, so it is --unsafe and verify (equiv.py) decides."""
    sites = []
    for root, _ in ctx.all_exprs():
        for n, _p in root.walk():
            if n.kind == "bin" and n.op in P.COMMUTATIVE and ctx.pure(n) and not any(k.kind == "atom" and ctx.toks[k.lo].kind == "str" for k in n.kids):
                sites.append(n)
    n = ctx.pick(sites)
    if n is None:
        return None
    a, b = n.kids
    p = BINP(n.op)
    new = paren_if(ctx, b, p - 1 if b.kind == "bin" and b.op == n.op and n.op in ("+", "*") else p) + T(n.op) + paren_if(ctx, a, p)
    return ctx.splice(n.lo, n.hi, new)


def p_sink_decl(ctx):
    """move an initialised scalar declaration (pure initialiser) later, up to its first use, or earlier"""
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        for i, d in enumerate(body):
            if d.kind != "decl" or len(d.names) != 1 or d.static or not d.names[0]["init"] or d.names[0]["init"][2] != "=":
                continue
            if not P.scalar_decl(ctx, d) or ctx.toks[d.names[0]["name_i"] - 1].text == "&":
                continue
            nm = d.names[0]["name"]
            first = None
            for j in range(i + 1, len(body)):
                if any(ctx.toks[q].text == nm for q in range(body[j].lo, body[j].hi)):
                    first = j
                    break
            if first is None:
                continue
            for p in range(i + 2, first + 1):       # new position: before body[p]
                if body[p].kind in ("case", "default", "label"):
                    continue
                if P.decl_movable(ctx, d, blk, i, p - 1):
                    sites.append(("down", blk, i, p))
            for q in range(0, i):                    # earlier: before body[q]
                if body[q].kind in ("case", "default", "label"):
                    continue
                names = {nm}
                if any(names & P.names_in(ctx, body[k]) for k in range(q, i)):
                    continue
                if P.decl_movable(ctx, d, blk, q, i):
                    sites.append(("up", blk, i, q))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, blk, i, p = s
    d = blk.body[i]
    decl = ctx.sub(d.lo, d.hi)
    toks = list(ctx.toks)
    if how == "down":
        pos = blk.body[p].lo
        ws = toks[pos].ws
        decl[0].ws = ws
        toks[pos] = S.clone(toks[pos], ws)
        toks = toks[:pos] + decl + toks[pos:]
        del toks[d.lo:d.hi]
    else:
        pos = blk.body[p].lo
        ws = toks[pos].ws
        decl[0].ws = ws
        del toks[d.lo:d.hi]
        toks = toks[:pos] + decl + toks[pos:]
    return toks


P.PASSES.extend([
    P.Pass("commute_any", p_commute_any, False, False, 1.0),
    P.Pass("sink_decl", p_sink_decl, True, False, 2.0),
    P.Pass("hoist_multi", p_hoist_multi, True, False, 1.5),
    P.Pass("unhoist", p_unhoist, True, False, 1.5),
    P.Pass("ref_temp", p_ref_temp, True, False, 1.0),
    P.Pass("elem_ptr", p_elem_ptr, True, False, 1.0),
    P.Pass("ptr_walk", p_ptr_walk, True, False, 1.0),
    P.Pass("reassoc", p_reassoc, True, False, 1.0),
    P.Pass("reorder_stmts", p_reorder_stmts, True, False, 2.0),
    P.Pass("reuse_local", p_reuse_local, True, False, 1.0),
    P.Pass("fresh_local", p_fresh_local, True, False, 1.0),
    P.Pass("inline_helper", p_inline_helper, True, False, 1.5),
    P.Pass("fold_helper", p_fold_helper, True, False, 1.5),
    P.Pass("fp_suffix", p_fp_suffix, False, False, 0.7),
    P.Pass("cast_variant", p_cast_variant, False, False, 0.7),
    P.Pass("cmp_sign", p_cmp_sign, False, False, 0.7),
    P.Pass("fp_local_type", p_fp_local_type, False, False, 0.5),
    P.Pass("fp_cast", p_fp_cast, False, False, 0.5),
])
