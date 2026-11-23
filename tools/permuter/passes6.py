"""passes6.py - compiler tie-break passes (tools24): float assignment count (X45), branch-arm duplication of a shared
statement (tie1 derived index), loop-invariant member in a local (tie1 invariant product / b256), plus registration of
the lastmile passes that were written but never in the permuter's pass set.

| pass              | rewrite                                                                           | preserving |
| fp_split_assign   | `x = a op b;` -> `x = a; x op= b;` (x float local, a a leaf of x's declared type)  | yes  |
| fp_merge_assign   | reverse: `x = a; x op= b;` -> `x = a op b;`                                        | yes  |
| fp_split_any      | as fp_split_assign, `a` any pure float expression (adds a rounding point)          | NO (--unsafe) |
| arm_dup           | `S; if (c) A else B` -> `if (c) { S; A } else { S; B }`; `if .. else ..; S` -> S at the end of both arms | yes |
| arm_merge         | reverse: identical first (or last) statement of both arms -> before (after) the if | yes  |
| loop_inv_local    | member read `m_x` / `p->m_x` inside a loop that never stores it -> `T x = m_x;` before the loop | yes (no calls / no wild stores in the loop) |
| loop_inv_call     | same, the loop contains calls or stores through pointers (the value may change)   | NO (--unsafe) |
| lm_*              | passes_lm.py (lastmile) passes, see that file                                     | as tagged there |

X45 (notes/workers/tie6.md): VC6 keeps a float local on the x87 stack by a weight counted from ASSIGNMENTS (x 2^loop
depth); reads are free. fp_split/merge change the assignment count of a float local without changing the value:
`x = a; x op= b;` with `a` already of x's type stores `a` exactly, and `x op b` is the same single operation.
arm_dup gives a derived value two textual definition sites (tie1 q1r: `other_slot = row - 2` in two branches becomes an
induction variable); arm_merge is the reverse. loop_inv_local: tie1 q1p (an index product with a member becomes a
preheader cursor only once the member is in a local).
"""
from . import source as S
from . import passes as P
from . import passes2 as P2
from . import passes_lm as LM
from .passes import T, paren_if, BINP

ASSIGN = S.ASSIGN_OPS
FLOW = ("return", "break", "continue", "goto", "label", "case", "default")
FP_OPS = {"+": "+=", "-": "-=", "*": "*=", "/": "/="}
FP_OPS_R = {v: k for k, v in FP_OPS.items()}


def _e(ctx, lo, hi):
    try:
        return ctx.expr(lo, hi)
    except (S.ParseError, KeyError, IndexError, RecursionError):
        return None


def _strip(n):
    while n.kind == "paren":
        n = n.kids[0]
    return n


def local_type(ctx, name):
    """declared base type text of a local (or parameter) `name`, '' when unknown / pointer / array"""
    for st, _ in ctx.decls:
        for d in st.names:
            if d["name"] == name:
                if d["ptr"] or d["arr"]:
                    return ""
                ty = [t.text for t in ctx.toks[st.type_lo:st.type_hi] if t.text not in ("const", "register", "volatile")]
                return " ".join(ty)
    pt = getattr(ctx, "param_types", None) or {}
    ty = pt.get(name, "")
    return "" if ("*" in ty or "&" in ty) else ty.replace("const", "").strip()


def leaf_fp_type(ctx, n):
    """declared float/double type of a leaf operand (local, parameter, member, element), or None"""
    n = _strip(n)
    t = ctx.toks
    if n.kind == "atom" and P2.tok_is_name(ctx, n):
        nm = t[n.lo].text
        if nm in ctx.locals or nm in (getattr(ctx, "param_types", None) or {}):
            ty = local_type(ctx, nm)
            return ty if ty in ("float", "double") else None
    if n.kind in ("member", "index", "atom"):
        from . import passes3 as P3
        return P3._fp_type_of(ctx, n)
    return None


def fp_local(ctx, nm):
    """float/double local (not escaped): its type text, else None"""
    if nm not in ctx.locals or ctx.locals[nm] != "fp" or nm in P2.escaped(ctx):
        return None
    ty = local_type(ctx, nm)
    return ty if ty in ("float", "double") else None


def _mentions(ctx, e, nm):
    return any(n.kind == "atom" and P2.tok_is_name(ctx, n, nm) for n, _ in e.walk())


# ------------------------------------------------------------------------------------------------ X45: fp split / merge
def _split_sites(ctx, any_a):
    sites = []
    for blk, par in ctx.stmts(("block",)):
        for st in blk.body:
            if st.kind == "expr":
                e = _e(ctx, *st.expr)
                if e is None or e.kind != "bin" or e.op != "=":
                    continue
                x = _strip(e.kids[0])
                if x.kind != "atom" or not P2.tok_is_name(ctx, x):
                    continue
                nm, rhs = ctx.toks[x.lo].text, _strip(e.kids[1])
                decl = None
            elif st.kind == "decl" and len(st.names) == 1 and st.names[0]["init"] and st.names[0]["init"][2] == "=" \
                    and not st.static:
                d = st.names[0]
                nm = d["name"]
                rhs = _e(ctx, d["init"][0], d["init"][1])
                if rhs is None:
                    continue
                rhs = _strip(rhs)
                decl = d
            else:
                continue
            ty = fp_local(ctx, nm)
            if ty is None or rhs.kind != "bin" or rhs.op not in FP_OPS or not ctx.pure(rhs):
                continue
            a, b = rhs.kids
            if _mentions(ctx, rhs, nm):
                continue
            if any_a:
                if leaf_fp_type(ctx, a) == ty:
                    continue                        # the preserving pass covers it
                if ctx.kind(a) != "fp":
                    continue
            elif leaf_fp_type(ctx, a) != ty:
                continue
            sites.append((st, nm, rhs, a, b, decl))
    return sites


def _split(ctx, any_a):
    s = ctx.pick(_split_sites(ctx, any_a))
    if s is None:
        return None
    st, nm, rhs, a, b, decl = s
    head = T(nm + " =") if decl is None else ctx.sub(st.lo, decl["init"][0])     # `x =` / `float x =`
    first = head + ctx.sub(a.lo, a.hi) + T(";")
    second = T(nm + " " + FP_OPS[rhs.op]) + ctx.sub(b.lo, b.hi) + T(";")
    second[0].ws = ctx.toks[st.lo].ws if chr(10) in ctx.toks[st.lo].ws else " "
    return LM._apply(ctx.toks, [(st.lo, st.hi, first + second)])


def p_fp_split_assign(ctx):
    return _split(ctx, False)


def p_fp_split_any(ctx):
    return _split(ctx, True)


def p_fp_merge_assign(ctx):
    sites = []
    for blk, par in ctx.stmts(("block",)):
        body = blk.body
        for i in range(len(body) - 1):
            s1, s2 = body[i], body[i + 1]
            if s2.kind != "expr":
                continue
            if s1.kind == "expr":
                e1 = _e(ctx, *s1.expr)
                if e1 is None or e1.kind != "bin" or e1.op != "=":
                    continue
                x = _strip(e1.kids[0])
                if x.kind != "atom" or not P2.tok_is_name(ctx, x):
                    continue
                nm, a = ctx.toks[x.lo].text, e1.kids[1]
                head = None
            elif s1.kind == "decl" and len(s1.names) == 1 and s1.names[0]["init"] and s1.names[0]["init"][2] == "=" \
                    and not s1.static:
                d = s1.names[0]
                nm = d["name"]
                a = _e(ctx, d["init"][0], d["init"][1])
                if a is None:
                    continue
                head = d
            else:
                continue
            ty = fp_local(ctx, nm)
            if ty is None or leaf_fp_type(ctx, a) != ty or _mentions(ctx, a, nm) or not ctx.pure(a):
                continue
            e2 = _e(ctx, *s2.expr)
            if e2 is None or e2.kind != "bin" or e2.op not in FP_OPS_R:
                continue
            x2 = _strip(e2.kids[0])
            if x2.kind != "atom" or not P2.tok_is_name(ctx, x2, nm):
                continue
            b = e2.kids[1]
            if _mentions(ctx, b, nm) or not ctx.pure(b):
                continue
            sites.append((s1, s2, nm, a, b, e2.op, head))
    s = ctx.pick(sites)
    if s is None:
        return None
    s1, s2, nm, a, b, op, head = s
    o = FP_OPS_R[op]
    rhs = paren_if(ctx, _strip(a) if _strip(a).kind != "bin" else a, BINP(o) - 1) + T(o) + paren_if(ctx, b, BINP(o))
    if head is None:
        new = T(nm + " =") + rhs + T(";")
    else:
        new = ctx.sub(s1.lo, head["init"][0]) + rhs + T(";")
    return LM._apply(ctx.toks, [(s1.lo, s2.hi, new)])


# ------------------------------------------------------------------------------------------------ branch arms
def _jumps(st):
    return any(s.kind in FLOW for s, _ in st.walk())


def _declared_in(st):
    out = set()
    for s, _ in st.walk():
        if s.kind == "decl":
            out.update(d["name"] for d in s.names)
    return out


def _shadow(ctx, mv, st):
    """moving statement mv into / out of the arms of st would change what one of its names refers to"""
    return bool(P.names_in(ctx, mv) & _declared_in(st))


def _arm_body(ctx, arm):
    """(statements, is_block)"""
    if arm.kind == "block":
        return list(arm.body), True
    return [arm], False


def _wrap(ctx, arm, pre=None, post=None):
    """edits that put token lists pre/post at the start/end of arm (adding braces to a single statement)"""
    if arm.kind == "block":
        ed = []
        if pre:
            ed.append((arm.lo + 1, arm.lo + 1, pre))
        if post:
            ed.append((arm.hi - 1, arm.hi - 1, post))
        return ed
    body = ctx.sub(arm.lo, arm.hi)
    return [(arm.lo, arm.hi, T("{") + (pre or []) + body + (post or []) + T("}"))]


def _simple_assign(ctx, st):
    """st is `x = e;` / `x op= e;` / `x++;` on a non-escaped scalar local x, without calls: (x, expr) else None"""
    if st.kind != "expr":
        return None
    e = _e(ctx, *st.expr)
    if e is None:
        return None
    eff = P2.effects(ctx, st.lo, st.hi)
    if eff.calls or eff.stores or len(eff.assigned) != 1:
        return None
    nm = next(iter(eff.assigned))
    if nm not in ctx.locals or nm in P2.escaped(ctx) or ctx.locals[nm] not in ("int", "ptr", "fp"):
        return None
    return nm, e


def p_arm_dup(ctx):
    sites = []
    for blk, par in ctx.stmts(("block",)):
        body = blk.body
        for i, st in enumerate(body):
            if st.kind != "if" or st.els is None or st.els.kind == "if":
                continue
            c = _e(ctx, *st.cond)
            if c is None:
                continue
            # head: the statement before the if goes to the start of both arms
            if i > 0:
                sa = _simple_assign(ctx, body[i - 1])
                if sa is not None and ctx.pure(c) and sa[0] not in LM._texts(ctx, st.cond[0], st.cond[1]) \
                        and not _shadow(ctx, body[i - 1], st):
                    sites.append(("head", body[i - 1], st))
            # tail: the statement after the if goes to the end of both arms (no jumps out of the arms)
            if i + 1 < len(body) and body[i + 1].kind == "expr" and not _jumps(st) and not _shadow(ctx, body[i + 1], st):
                sites.append(("tail", body[i + 1], st))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, mv, st = s
    piece = ctx.sub(mv.lo, mv.hi)
    piece2 = ctx.sub(mv.lo, mv.hi)
    if how == "head":
        ed = _wrap(ctx, st.then, pre=piece) + _wrap(ctx, st.els, pre=piece2) + [(mv.lo, mv.hi, [])]
    else:
        ed = _wrap(ctx, st.then, post=piece) + _wrap(ctx, st.els, post=piece2) + [(mv.lo, mv.hi, [])]
    return LM._apply(ctx.toks, ed)


def p_arm_merge(ctx):
    sites = []
    for st, par in ctx.stmts(("if",)):
        if par is None or par.kind != "block" or st.els is None or st.then.kind != "block" or st.els.kind != "block":
            continue
        a, b = st.then.body, st.els.body
        if not a or not b:
            continue
        tx = lambda s: S.text_of(ctx.toks, s.lo, s.hi)   # noqa: E731
        c = _e(ctx, *st.cond)
        if c is None:
            continue
        if a[0].kind == "expr" and tx(a[0]) == tx(b[0]) and len(a) + len(b) > 2:
            sa = _simple_assign(ctx, a[0])
            if sa is not None and ctx.pure(c) and sa[0] not in LM._texts(ctx, st.cond[0], st.cond[1]):
                sites.append(("head", st, a[0], b[0]))
        if a[-1].kind == "expr" and tx(a[-1]) == tx(b[-1]) and len(a) + len(b) > 2 and not _jumps(st) \
                and not _shadow(ctx, a[-1], st):
            sites.append(("tail", st, a[-1], b[-1]))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, st, x, y = s
    piece = ctx.sub(x.lo, x.hi)
    piece[0].ws = ctx.toks[st.lo].ws if how == "head" else (ctx.toks[st.lo].ws if chr(10) in ctx.toks[st.lo].ws else " ")
    if how == "head":
        out = LM._apply(ctx.toks, [(x.lo, x.hi, []), (y.lo, y.hi, [])])
        return out[:st.lo] + piece + [S.clone(out[st.lo], piece[0].ws if chr(10) in piece[0].ws else " ")] + out[st.lo + 1:]
    out = LM._apply(ctx.toks, [(x.lo, x.hi, []), (y.lo, y.hi, [])])
    # st.hi shrank by the two removed statements
    shift = (x.hi - x.lo) + (y.hi - y.lo)
    end = st.hi - shift
    return out[:end] + piece + out[end:]


# ------------------------------------------------------------------------------------------------ loop-invariant member
def _member_base_ok(ctx, n, loop):
    """member node n = `m_x` (implicit this) / `this->m_x` / `p->m_x` / `v.m_x` with p/v a local or parameter not
    assigned in the loop. -> base text or None"""
    t = ctx.toks
    if n.kind == "atom" and P2.tok_is_name(ctx, n):
        nm = t[n.lo].text
        if nm in ctx.locals or nm in (getattr(ctx, "param_types", None) or {}):
            return None
        mem = getattr(ctx.ti, "cur_members", None)
        if nm.startswith("m_"):
            return "this"
        return None
    if n.kind != "member":
        return None
    b = _strip(n.kids[0])
    if b.kind == "atom" and t[b.lo].text == "this":
        return "this"
    if b.kind == "atom" and P2.tok_is_name(ctx, b):
        nm = t[b.lo].text
        if nm in ctx.locals or nm in (getattr(ctx, "param_types", None) or {}):
            if nm in P2.effects(ctx, loop.lo, loop.hi).assigned or nm in _declared_in(loop):
                return None
            for q in range(loop.lo, loop.hi):          # `for (T* p = ..;` declares it in the loop head
                if t[q].text == nm and q > 0 and ((t[q - 1].kind == "id" and t[q - 1].text not in S.KEYWORDS)
                                                  or t[q - 1].text in ("*", "&")):
                    return None
            return nm
    return None


def _loop_inv(ctx, unsafe):
    t = ctx.toks
    sites = []
    for loop, par in ctx.stmts(("for", "while", "do")):
        if par is None or par.kind != "block":
            continue
        eff = P2.effects(ctx, loop.lo, loop.hi)
        wild = eff.calls or any(_strip(s).kind != "member" for s in eff.stores)
        if wild != unsafe:
            continue                                # preserving pass: quiet loops only; unsafe pass: the others
        stored = {t[_strip(s).hi - 1].text for s in eff.stores if _strip(s).kind == "member"} | eff.assigned
        cond_rng = loop.cond if loop.kind in ("for", "while") else (0, 0)
        groups = {}
        for root, leaf in P2.owned(ctx, loop):
            unc = P2.uncond(root)
            for n, pn in root.walk():
                if n.kind not in ("member", "atom"):
                    continue
                if pn is not None and pn.kind == "member" and pn.kids[0] is n:
                    continue
                if P2.is_store_target(pn, n) or (pn is not None and pn.kind == "call" and pn.kids[0] is n):
                    continue
                if n.kind == "atom" and t[n.lo].kind != "id":
                    continue
                base = _member_base_ok(ctx, n, loop)
                if base is None:
                    continue
                mname = t[n.hi - 1].text
                if mname in stored:
                    continue
                k = ctx.ti.kind_of(mname)
                if k not in ("int", "fp", "ptr"):
                    continue
                ty = ctx.ti.type_text(mname)
                if not ty or "[" in ty or "(" in ty:
                    continue
                in_cond = cond_rng[0] <= n.lo < cond_rng[1] and id(n) in unc
                key = S.text_of(t, n.lo, n.hi)
                g = groups.setdefault(key, dict(nodes=[], ty=ty, base=base, safe_read=False, mname=mname))
                g["nodes"].append(n)
                g["safe_read"] |= in_cond or base == "this"
        for key, g in groups.items():
            if g["safe_read"]:
                sites.append((loop, g))
    s = ctx.pick(sites)
    if s is None:
        return None
    loop, g = s
    base = g["mname"][2:] if g["mname"].startswith("m_") else g["mname"]
    nm = LM._fresh(ctx, base[:1].lower() + base[1:] if base else "v")
    if nm is None:
        return None
    ty = " ".join(g["ty"].split())
    decl = T("%s %s =" % (ty, nm)) + ctx.sub(g["nodes"][0].lo, g["nodes"][0].hi) + T(";")
    ed = [(n.lo, n.hi, [S.Tok("id", nm, t[n.lo].ws)]) for n in g["nodes"]]
    out = LM._apply(t, ed)
    decl[0].ws = t[loop.lo].ws
    nxt = S.clone(out[loop.lo], t[loop.lo].ws if chr(10) in t[loop.lo].ws else " ")
    return out[:loop.lo] + decl + [nxt] + out[loop.lo + 1:]


def p_loop_inv_local(ctx):
    return _loop_inv(ctx, False)


def p_loop_inv_call(ctx):
    return _loop_inv(ctx, True)


# ------------------------------------------------------------------------------------------------ registry
NEW = [
    P.Pass("fp_split_assign", p_fp_split_assign, True, False, 2.0),
    P.Pass("fp_merge_assign", p_fp_merge_assign, True, False, 2.0),
    P.Pass("fp_split_any", p_fp_split_any, False, False, 1.0),
    P.Pass("arm_dup", p_arm_dup, True, False, 2.0),
    P.Pass("arm_merge", p_arm_merge, True, False, 1.5),
    P.Pass("loop_inv_local", p_loop_inv_local, True, False, 2.0),
    P.Pass("loop_inv_call", p_loop_inv_call, False, False, 1.5),
]
_have = {p.name for p in P.PASSES}
LM_REG = [p for p in LM.LM_PASSES if p.name not in ("lm_scope", "lm_param_reuse") and p.name not in _have]
P.PASSES.extend(NEW)
P.PASSES.extend(LM_REG)
NEW_NAMES = [p.name for p in NEW] + [p.name for p in LM_REG]
