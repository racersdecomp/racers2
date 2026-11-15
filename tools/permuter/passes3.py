"""Passes added by perm3: the codegen rules R1-R15 of notes/vc6_codegen_levers.md as search moves.

  ctor_init_split  R2/R9   member initialisation between a constructor's init list and its body
  stmt_move        R1/R7   move one simple statement 1..4 places (past neighbours or whole if/loops)
  float_temp       R5c     `float t = <fp operand>;` before the statement (optionally a few statements earlier)
  fp_commute_same  R5a/R14 swap the operands of a float + / * when both are the same kind (needs --fp)
  unwalk           R3      pointer-walk loop -> naturally indexed loop (one pointer, +-1 per iteration)
  temp_sink_move   R10     `T t = X; ..mid..; m = t;` -> `m = X; ..mid..;` (inline the temp AND move the user up)
  ternary_form     R6/R13  `x = a; if (c) x = b;` <-> `x = c ? b : a;` (and `x = c ? b : a;` -> if/else)

Pass tags (Pass.preserving): all of these are meaning-preserving for every input, GIVEN the syntactic side
conditions each one checks (no calls, no shared lvalues, pure operands). fp_commute_same is fp=True because
float operand order is semantics for this code base, but for ONE `+` or `*` of two operands the result is
bit-identical in IEEE-754 (and on the x87: both operands are converted to the same extended format, a+b == b+a
exactly, only a NaN payload choice could differ), so it is value-preserving exactly when a single commutative
operation is swapped and both operands are pure (no calls / side effects) - which is all the pass does. It is not
applied across `(a+b)+c` re-association, which would change rounding.

The return-*this-to-void rule (R4) is a HEADER edit scored on the whole unit; it is covered by the hdrsweep
experiments (notes/scratch_keep/sched1/hdrsweep.py), not by a body pass.
"""
from . import source as S
from . import passes as P
from . import passes2 as P2
from .passes import T, paren_if, BINP

ASSIGN = S.ASSIGN_OPS
FLOW_KINDS = ("return", "break", "continue", "goto", "label", "case", "default", "switch")


# ----------------------------------------------------------------------------------- statement summary

class Sm:
    def __init__(self):
        self.R = set()        # every name read (idents and member names)
        self.W = set()        # every name written
        self.wildread = False
        self.wildstore = False
        self.touchmem = False  # reads/writes a non-local name
        self.wnl = False      # writes a non-local name


def _local_scalar(ctx, nm):
    return nm in ctx.locals and nm not in P2.escaped(ctx) and ctx.locals[nm] in ("int", "ptr", "fp")


def summ(ctx, st):
    """Effect summary of statement st (any kind except flow statements), or None when it contains a call,
    a jump, a label, a class-typed declaration or anything the model does not understand."""
    for s, _ in st.walk():
        if s.kind in FLOW_KINDS:
            return None
        if s.kind == "decl":
            if s.static or len(s.names) != 1:
                return None
            d = s.names[0]
            if d["arr"] or (d["init"] and d["init"][2] != "="):
                return None
            if not P.scalar_decl(ctx, s):
                return None
        if s.kind not in ("expr", "decl", "if", "for", "while", "do", "block", "empty"):
            return None
    eff = P2.effects(ctx, st.lo, st.hi)
    if eff.calls:
        return None
    if any(ctx.toks[q].text in ("++", "--") for q in range(st.lo, st.hi)):
        return None                       # increments/decrements never move (coordinator rule)
    m = Sm()
    for s, _ in st.walk():
        if s.kind == "decl":
            m.W.add(s.names[0]["name"])
    for nm in eff.assigned:
        m.W.add(nm)
        if not _local_scalar(ctx, nm):
            m.wnl = True
            m.touchmem = True
    for lv in eff.stores:
        b = lv
        while b.kind == "paren":
            b = b.kids[0]
        if b.kind == "member":
            m.W.add(ctx.toks[b.hi - 1].text)
            m.wnl = True
            m.touchmem = True
            for n, _ in b.kids[0].walk():
                if n.kind == "atom" and P2.tok_is_name(ctx, n):
                    m.R.add(ctx.toks[n.lo].text)
        elif b.kind == "index":
            base = b.kids[0]
            while base.kind in ("paren", "index", "member") and base.kind != "member":
                base = base.kids[0]
            if base.kind == "atom" and P2.tok_is_name(ctx, base) and ctx.locals.get(ctx.toks[base.lo].text) in ("arr",):
                m.W.add(ctx.toks[base.lo].text)
            elif base.kind == "member":
                m.W.add(ctx.toks[base.hi - 1].text)
                m.wnl = True
                m.touchmem = True
            else:
                m.wildstore = True
                m.wnl = True
                m.touchmem = True
            for n, _ in b.kids[1].walk():
                if n.kind == "atom" and P2.tok_is_name(ctx, n):
                    m.R.add(ctx.toks[n.lo].text)
        else:
            m.wildstore = True
            m.wnl = True
            m.touchmem = True
    for root, _leaf in P2.owned(ctx, st):
        for n, par in root.walk():
            if n.kind == "atom" and P2.tok_is_name(ctx, n):
                nm = ctx.toks[n.lo].text
                m.R.add(nm)
                if nm in P2.escaped(ctx):
                    m.wildread = True
                if nm not in ctx.locals and nm not in ctx.ti.enum_consts and nm not in ("this", "NULL", "true", "false"):
                    m.touchmem = True
            elif n.kind == "member":
                m.R.add(ctx.toks[n.hi - 1].text)
                m.touchmem = True
            elif n.kind == "index":
                base = n.kids[0]
                if base.kind == "atom" and P2.tok_is_name(ctx, base) and ctx.locals.get(ctx.toks[base.lo].text) == "arr":
                    m.R.add(ctx.toks[base.lo].text)
                elif base.kind == "member":
                    m.R.add(ctx.toks[base.hi - 1].text)
                    m.touchmem = True
                else:
                    m.wildread = True
                    m.touchmem = True
            elif n.kind == "un" and n.op == "*":
                m.wildread = True
                m.touchmem = True
    return m


def conflict2(a, b):
    for x, y in ((a, b), (b, a)):
        if x.W & (y.R | y.W):
            return True
        if x.wildstore and (y.touchmem or y.wildread or y.wildstore):
            return True
        if x.wnl and (y.wildread or y.wildstore):
            return True
    return False


def _simple(st):
    return st.kind in ("expr", "decl")


def _regroup(ctx, blk_body, a, b, order):
    """tokens for statements blk_body[a:b] in the order `order` (indices relative to a); each position keeps
    the leading whitespace of the statement that was there"""
    ws = [ctx.toks[blk_body[a + i].lo].ws for i in range(b - a)]
    out = []
    for pos, i in enumerate(order):
        st = blk_body[a + i]
        sl = ctx.sub(st.lo, st.hi)
        sl[0].ws = ws[pos]
        out += sl
    return ctx.splice(blk_body[a].lo, blk_body[b - 1].hi, out)


# ------------------------------------------------------------------------------------------ stmt_move

def p_stmt_move(ctx, far=False):
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        if len(body) < 2:
            continue
        sm = {}

        def sum_of(i):
            if i not in sm:
                sm[i] = summ(ctx, body[i])
            return sm[i]
        for i, st in enumerate(body):
            if not _simple(st) or sum_of(i) is None:
                continue
            if st.kind == "expr":
                try:
                    e = ctx.expr(*st.expr)
                except S.ParseError:
                    continue
                if not (e.kind == "bin" and e.op in ASSIGN) and not (e.kind in ("un", "post") and e.op in ("++", "--")):
                    continue
            for direction in (-1, 1):
                for k in range(1, 5):
                    j = i + direction * k
                    if j < 0 or j >= len(body):
                        break
                    if sum_of(j) is None or body[j].kind in FLOW_KINDS:
                        break
                    if conflict2(sum_of(i), sum_of(j)):
                        break
                    if not far and (k != 1 or not _simple(body[j])):
                        break
                    if far and k == 1 and _simple(body[j]):
                        continue            # adjacent simple swaps belong to the preserving pass
                    sites.append(("move", blk, i, j))
            # decl split: keep `T x;` in place, move `x = e;` down
            if far and st.kind == "decl" and st.names[0]["init"] and st.names[0]["init"][2] == "=" and not st.names[0]["ptr"] and \
                    ctx.toks[st.names[0]["name_i"] - 1].text not in ("*", "&"):
                for k in range(1, 5):
                    j = i + k
                    if j >= len(body) or sum_of(j) is None or body[j].kind in FLOW_KINDS:
                        break
                    nm0 = st.names[0]["name"]
                    if nm0 in P2.escaped(ctx):
                        break
                    sub = Sm()
                    sub.W = {nm0}
                    sub.R = set(sum_of(i).R) - {nm0}
                    sub.wildread, sub.touchmem = sum_of(i).wildread, sum_of(i).touchmem
                    if conflict2(sub, sum_of(j)):
                        break
                    sites.append(("split", blk, i, j))
    s = ctx.pick(sites)
    if s is None:
        return None
    how, blk, i, j = s
    body = blk.body
    if how == "move":
        lo, hi = min(i, j), max(i, j) + 1
        idx = list(range(hi - lo))
        it = idx.pop(i - lo)
        idx.insert(j - lo, it)
        return _regroup(ctx, body, lo, hi, idx)
    # split
    d = body[i]
    nd = d.names[0]
    decl_only = ctx.sub(d.lo, nd["name_i"] + 1) + T(";")
    assign = T(nd["name"] + " =") + ctx.sub(nd["init"][0], nd["init"][1]) + T(";")
    ws_d = ctx.toks[d.lo].ws
    ws_j = ctx.toks[body[j].lo].ws
    decl_only[0].ws = ws_d
    assign[0].ws = ws_j
    toks = list(ctx.toks)
    # insert after body[j] first (higher index), then replace the declaration
    after = body[j].hi
    toks[after:after] = assign
    toks[d.lo:d.hi] = decl_only
    return toks


# ----------------------------------------------------------------------------------------- float_temp

FP_TYPES = ("float", "double")


def _fp_type_of(ctx, n):
    """declared float/double type of an operand node (member, atom, element), or None"""
    t = ctx.toks
    if n.kind == "member":
        nm = t[n.hi - 1].text
    elif n.kind == "atom" and t[n.lo].kind == "id":
        nm = t[n.lo].text
    elif n.kind == "index":
        b = n.kids[0]
        if b.kind == "member":
            nm = t[b.hi - 1].text
        elif b.kind == "atom" and t[b.lo].kind == "id":
            nm = t[b.lo].text
        else:
            return None
    else:
        return None
    if ctx.ti.kind_of(nm) != "fp":
        return None
    for lk in (nm,):
        ty = ctx.ti.type_text(lk)
        if ty:
            base = ty.replace("*", " ").replace("const", " ").split()
            if len(base) == 1 and base[0] in FP_TYPES:
                return base[0]
    return None


def p_float_temp(ctx):
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        for si, st in enumerate(body):
            if st.kind == "expr" or st.kind == "return":
                rng = st.expr
            elif st.kind == "decl" and len(st.names) == 1 and st.names[0]["init"] and st.names[0]["init"][2] == "=":
                rng = st.names[0]["init"][:2]
            elif st.kind == "if":
                rng = st.cond
            else:
                continue
            if rng[1] <= rng[0]:
                continue
            try:
                root = ctx.expr(*rng)
            except S.ParseError:
                continue
            eff = P2.effects(ctx, rng[0], rng[1])
            if eff.calls:
                continue
            top = root
            lhs = None
            if root.kind == "bin" and root.op in ASSIGN:
                lhs, top = root.kids
                if S.has_side_effects(ctx.toks, lhs):
                    continue
            nest = sum(1 for n, _ in root.walk() if n.kind == "bin" and n.op in ASSIGN or (n.kind in ("un", "post") and n.op in ("++", "--")))
            if nest > 1:
                continue
            unc = P2.uncond(root)
            cands = []
            for n, par in root.walk():
                if id(n) not in unc or not (n.kind in ("member", "atom", "index")):
                    continue
                if lhs is not None and (n.lo >= lhs.lo and n.hi <= lhs.hi):
                    continue
                if n.kind == "atom" and not P2.tok_is_name(ctx, n):
                    continue
                if par is not None and (par.kind in ("member", "index") and par.kids[0] is n):
                    continue
                if P2.is_store_target(par, n):
                    continue
                if par is not None and par.kind == "un" and par.op == "&":
                    continue
                if not ctx.pure(n):
                    continue
                ty = _fp_type_of(ctx, n)
                if ty:
                    cands.append((n, ty))
            for n, ty in cands:
                for back in range(0, 4):
                    q = si - back
                    if q < 0:
                        break
                    if back and (body[q].kind in FLOW_KINDS or body[q].kind in ("label",)):
                        break
                    if back and not P2.stable(ctx, n, body[q].lo, st.lo):
                        break
                    if P2.has_jump(ctx, body[q].lo, st.lo):
                        break
                    sites.append((st, n, ty, body[q]))
    s = ctx.pick(sites)
    if s is None:
        return None
    st, n, ty, at = s
    nm = P2.fresh_name(ctx, "f")
    decl = T(ty + " " + nm + " =") + ctx.sub(n.lo, n.hi) + T(";")
    decl[0].ws = ctx.toks[at.lo].ws
    toks = list(ctx.toks)
    toks[n.lo:n.hi] = [S.Tok("id", nm, toks[n.lo].ws)]
    # the statement start is before n (n is inside st), so inserting at `at.lo` (<= st.lo) is safe
    toks[at.lo] = S.clone(toks[at.lo], P2.ws_after(decl))
    return toks[:at.lo] + decl + toks[at.lo:]


# ------------------------------------------------------------------------------------- fp_commute_same

def _opclass(ctx, n):
    while n.kind == "paren":
        n = n.kids[0]
    if n.kind == "atom" and P2.tok_is_name(ctx, n):
        return "local" if ctx.toks[n.lo].text in ctx.locals else "global"
    if n.kind == "member":
        return "member"
    if n.kind == "index":
        return "elem"
    if n.kind == "atom" and ctx.toks[n.lo].kind == "num":
        return "lit"
    return None


def p_fp_commute_same(ctx):
    sites = []
    for root, _ in ctx.all_exprs():
        for n, _p in root.walk():
            if n.kind == "bin" and n.op in ("+", "*") and ctx.pure(n):
                a, b = n.kids
                ca, cb = _opclass(ctx, a), _opclass(ctx, b)
                if ca and ca == cb and ca != "lit" and ctx.kind(a) == "fp" and ctx.kind(b) == "fp":
                    sites.append(n)
    n = ctx.pick(sites)
    if n is None:
        return None
    a, b = n.kids
    p = BINP(n.op)
    new = paren_if(ctx, b, p) + T(n.op) + paren_if(ctx, a, p)
    return ctx.splice(n.lo, n.hi, new)


# ------------------------------------------------------------------------------------------- unwalk

def _lit(ctx, lo, hi):
    toks = ctx.toks[lo:hi]
    if len(toks) == 1 and toks[0].kind == "num":
        try:
            return int(toks[0].text, 0)
        except ValueError:
            return None
    return None


def _txt(ctx, lo, hi):
    return " ".join(t.text for t in ctx.toks[lo:hi])


def _flat_commas(e, out):
    if e.kind == "bin" and e.op == ",":
        _flat_commas(e.kids[0], out)
        _flat_commas(e.kids[1], out)
    else:
        out.append(e)


def p_unwalk(ctx):
    """`T* p = &a[k]; for (i = A; ...; i--, p--) use(*p / p->f)` -> `for (i = A; ...; i--) use(a[i + (k-A)])`.
    Only one pointer stepped by the same +-1 as the index; i and p not written in the body, p unused after
    the loop and not in the condition. A pointer defined outside (parameter, outer local) is indexed directly:
    `p[i - A]`."""
    t = ctx.toks
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        for fi, f in enumerate(body):
            if f.kind != "for" or f.step[1] <= f.step[0] or f.init[1] <= f.init[0]:
                continue
            try:
                parts = []
                _flat_commas(ctx.expr(*f.step), parts)
            except S.ParseError:
                continue
            inc = {}
            for e in parts:
                if e.kind in ("post", "un") and e.op in ("++", "--") and e.kids[0].kind == "atom":
                    inc[t[e.kids[0].lo].text] = (1 if e.op == "++" else -1, e)
            if len(inc) != 2 or len(parts) != 2:
                continue
            eq, depth, comma = None, 0, False
            for q in range(f.init[0], f.init[1]):
                tx = t[q].text
                if t[q].kind == "p":
                    if tx in "([{":
                        depth += 1
                    elif tx in ")]}":
                        depth -= 1
                    elif tx == "," and depth == 0:
                        comma = True
                    elif tx == "=" and depth == 0 and eq is None:
                        eq = q
            if comma or eq is None or eq - 1 < f.init[0] or t[eq - 1].kind != "id":
                continue
            try:
                A = ctx.expr(eq + 1, f.init[1])
            except S.ParseError:
                continue
            iv = t[eq - 1].text
            if iv not in inc:
                continue
            pv = [v for v in inc if v != iv][0]
            if inc[pv][0] != inc[iv][0] or ctx.locals.get(pv) != "ptr":
                continue
            if any(t[q].text == pv for q in range(len(t)) if f.hi <= q):
                continue                           # p's final value is used later
            eff = P2.effects(ctx, f.body.lo, f.body.hi)
            if iv in eff.assigned or pv in eff.assigned or P2.effects(ctx, f.cond[0], f.cond[1]).assigned:
                continue
            if any(t[q].text == pv for q in range(f.cond[0], f.cond[1])):
                continue
            if any(t[q].text == pv for q in range(f.init[0], f.init[1])):
                continue
            # definition of p earlier in the block
            defn = None
            for di in range(fi - 1, -1, -1):
                s = body[di]
                if s.kind == "decl" and len(s.names) == 1 and s.names[0]["name"] == pv and s.names[0]["init"] and s.names[0]["init"][2] == "=":
                    defn = (s, ctx.expr(*s.names[0]["init"][:2]))
                    break
                if s.kind == "expr":
                    try:
                        e = ctx.expr(*s.expr)
                    except S.ParseError:
                        continue
                    if e.kind == "bin" and e.op == "=" and e.kids[0].kind == "atom" and t[e.kids[0].lo].text == pv:
                        defn = (s, e.kids[1])
                        break
                if any(t[q].text == pv for q in range(s.lo, s.hi)):
                    break
            al = _lit(ctx, A.lo, A.hi)
            atxt = _txt(ctx, A.lo, A.hi)
            if defn is not None:
                dst, init = defn
                while init.kind == "paren":
                    init = init.kids[0]
                base = kexp = None
                if init.kind == "un" and init.op == "&" and init.kids[0].kind == "index":
                    base, kexp = init.kids[0].kids
                elif init.kind == "bin" and init.op == "+":
                    base, kexp = init.kids
                elif init.kind in ("atom", "member"):
                    base = init
                if base is None or not ctx.pure(base):
                    continue
                if base.kind == "atom" and t[base.lo].text in P2.effects(ctx, body[0].lo, f.hi).assigned and \
                        t[base.lo].text != pv:
                    continue
                btxt = _txt(ctx, base.lo, base.hi)
                ktxt = _txt(ctx, kexp.lo, kexp.hi) if kexp is not None else "0"
                if ktxt == atxt:
                    idx = iv
                else:
                    kl = _lit(ctx, kexp.lo, kexp.hi) if kexp is not None else 0
                    if kl is None or al is None:
                        continue
                    d = kl - al
                    idx = iv if d == 0 else ("%s + %d" % (iv, d) if d > 0 else "%s - %d" % (iv, -d))
            else:
                dst, btxt = None, pv
                if al is not None:
                    idx = iv if al == 0 else ("%s - %d" % (iv, al) if al > 0 else "%s + %d" % (iv, -al))
                else:
                    idx = "%s - (%s)" % (iv, atxt)
            ok = True
            n_use = 0
            for root, leaf in P2.owned(ctx, f.body):
                for n, par in root.walk():
                    if n.kind == "atom" and P2.tok_is_name(ctx, n) and t[n.lo].text == pv:
                        n_use += 1
                        if par is not None and par.kind == "index" and par.kids[0] is n:
                            ok = False
            if not ok or not n_use:
                continue
            sites.append((f, inc, iv, pv, dst, btxt, idx))
    s = ctx.pick(sites)
    if s is None:
        return None
    f, inc, iv, pv, dst, bt, idx = s
    toks = list(t)
    edits = []
    for root, leaf in P2.owned(ctx, f.body):
        for n, par in root.walk():
            if n.kind == "atom" and P2.tok_is_name(ctx, n) and t[n.lo].text == pv:
                if par is not None and par.kind == "un" and par.op == "*" and par.kids[0] is n:
                    edits.append((par.lo, par.hi, T("%s[%s]" % (bt, idx))))
                elif par is not None and par.kind == "member" and par.kids[0] is n and t[n.hi].text == "->":
                    edits.append((n.lo, n.hi + 1, T("%s[%s]." % (bt, idx))))
                else:
                    edits.append((n.lo, n.hi, T("(&%s[%s])" % (bt, idx))))
    keep = inc[iv][1]
    edits.append((f.step[0], f.step[1], ctx.sub(keep.lo, keep.hi)))
    if dst is not None:
        edits.append((dst.lo, dst.hi, []))
    for lo, hi, new in sorted(edits, key=lambda x: -x[0]):
        new = list(new)
        if new:
            new[0] = S.clone(new[0], toks[lo].ws)
        toks[lo:hi] = new
    return toks


# -------------------------------------------------------------------------------------- temp_sink_move

def p_temp_sink_move(ctx):
    """`T t = X; M1; M2; U(t)` -> `U(X); M1; M2;`: the temp is inlined AND its single user moves up to where
    the declaration was (R10: `T s = X; m_b = 0; m_a = s;` -> `m_a = X; m_b = 0;`)."""
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        for i, d in enumerate(body):
            if d.kind != "decl" or len(d.names) != 1 or d.static or not d.names[0]["init"] or d.names[0]["init"][2] != "=":
                continue
            nd = d.names[0]
            if nd["arr"] or ctx.toks[nd["name_i"] - 1].text == "&" or not P.scalar_decl(ctx, d):
                continue
            nm = nd["name"]
            try:
                X = ctx.expr(*nd["init"][:2])
            except S.ParseError:
                continue
            if not ctx.pure(X):
                continue
            uses = [j for j in range(i + 1, len(body)) if any(ctx.toks[q].text == nm for q in range(body[j].lo, body[j].hi))]
            if len(uses) != 1:
                continue
            u = uses[0]
            us = body[u]
            if us.kind != "expr":
                continue
            try:
                ue = ctx.expr(*us.expr)
            except S.ParseError:
                continue
            if not (ue.kind == "bin" and ue.op in ASSIGN):
                continue
            occ = [n for n, _ in ue.walk() if n.kind == "atom" and P2.tok_is_name(ctx, n) and ctx.toks[n.lo].text == nm]
            if len(occ) != 1 or any(n.lo >= ue.kids[0].lo and n.hi <= ue.kids[0].hi for n in occ):
                continue
            # X's inputs must be unchanged on the way (moving U up above M-statements, or inlining down)
            dsum = Sm()
            xs = P2.effects(ctx, d.lo, d.hi)
            if xs.calls:
                continue
            xr = set()
            xmem = False
            for n, _ in X.walk():
                if n.kind == "atom" and P2.tok_is_name(ctx, n):
                    xr.add(ctx.toks[n.lo].text)
                    if ctx.toks[n.lo].text not in ctx.locals:
                        xmem = True
                elif n.kind in ("member", "index") or (n.kind == "un" and n.op == "*"):
                    xmem = True
                    if n.kind == "member":
                        xr.add(ctx.toks[n.hi - 1].text)
            mids = list(range(i + 1, u))
            ok = True
            usum = summ(ctx, us)
            if usum is None:
                continue
            usum.R |= xr
            usum.touchmem = usum.touchmem or xmem
            if xmem:
                usum.wildread = usum.wildread or any(n.kind == "index" or (n.kind == "un" and n.op == "*") for n, _ in X.walk())
            for j in mids:
                ms = summ(ctx, body[j])
                if ms is None or conflict2(ms, usum):
                    ok = False
                    break
            if not ok:
                continue
            sites.append((blk, i, u, d, us, occ[0], X, nm))
    s = ctx.pick(sites)
    if s is None:
        return None
    blk, i, u, d, us, occ, X, nm = s
    xt = ctx.sub(X.lo, X.hi)
    xt = paren_if_tok(ctx, X, xt)
    toks = list(ctx.toks)
    # build the new user statement
    new_user = [S.clone(t) for t in toks[us.lo:occ.lo]] + xt + [S.clone(t) for t in toks[occ.hi:us.hi]]
    new_user[0].ws = toks[d.lo].ws
    toks[us.lo:us.hi] = []          # remove user (later position first)
    # fix the whitespace of what followed the removed statement: keep as is
    toks[d.lo:d.hi] = new_user
    return toks


def paren_if_tok(ctx, e, toks):
    if e.kind in ("bin", "tern", "cast", "un"):
        return T("(") + toks + T(")")
    return toks


# ------------------------------------------------------------------------------------------ ternary_form

def p_ternary_form(ctx):
    sites = []
    for blk, _ in ctx.stmts(("block",)):
        body = blk.body
        for i in range(len(body) - 1):
            a, b = body[i], body[i + 1]
            if a.kind != "expr" or b.kind != "if" or b.els is not None:
                continue
            th = b.then
            if th.kind == "block" and len(th.body) == 1:
                th = th.body[0]
            if th.kind != "expr":
                continue
            try:
                ea, eb = ctx.expr(*a.expr), ctx.expr(*th.expr)
                c = ctx.expr(*b.cond)
            except S.ParseError:
                continue
            if not (ea.kind == "bin" and ea.op == "=" and eb.kind == "bin" and eb.op == "="):
                continue
            lt = _txt(ctx, ea.kids[0].lo, ea.kids[0].hi)
            if lt != _txt(ctx, eb.kids[0].lo, eb.kids[0].hi):
                continue
            if not (ctx.pure(ea.kids[0]) and ctx.pure(ea.kids[1]) and ctx.pure(eb.kids[1]) and ctx.pure(c)):
                continue
            if P2.effects(ctx, a.lo, b.hi).calls:
                continue
            ids = {ctx.toks[n.lo].text for n, _ in c.walk() if n.kind == "atom"} | {ctx.toks[n.hi - 1].text for n, _ in c.walk() if n.kind == "member"}
            lids = {ctx.toks[n.lo].text for n, _ in ea.kids[0].walk() if n.kind == "atom"} | {ctx.toks[n.hi - 1].text for n, _ in ea.kids[0].walk() if n.kind == "member"}
            if ids & lids or any(n.kind in ("index", "un") and (n.kind == "index" or n.op == "*") for n, _ in c.walk()):
                continue
            if ctx.kind(ea.kids[1]) != ctx.kind(eb.kids[1]) or ctx.kind(ea.kids[1]) not in ("int", "ptr", "fp"):
                continue
            sites.append(("fold", a, b, ea, eb, c))
    for st, _ in ctx.stmts(("expr",)):
        try:
            e = ctx.expr(*st.expr)
        except S.ParseError:
            continue
        if e.kind == "bin" and e.op == "=" and e.kids[1].kind == "tern":
            c, x, y = e.kids[1].kids
            if S.has_side_effects(ctx.toks, c) or S.has_side_effects(ctx.toks, x) or S.has_side_effects(ctx.toks, y) \
                    or S.has_side_effects(ctx.toks, e.kids[0]):
                continue
            lids = {ctx.toks[n.lo].text for n, _ in e.kids[0].walk() if n.kind == "atom"} | {ctx.toks[n.hi - 1].text for n, _ in e.kids[0].walk() if n.kind == "member"}
            ids = {ctx.toks[n.lo].text for n, _ in c.walk() if n.kind == "atom"} | {ctx.toks[n.hi - 1].text for n, _ in c.walk() if n.kind == "member"}
            if ids & lids or any(n.kind == "index" or (n.kind == "un" and n.op == "*") for n, _ in c.walk()):
                continue
            if P2.effects(ctx, st.lo, st.hi).calls:
                continue
            sites.append(("unfold", st, e, c, x, y))
    s = ctx.pick(sites)
    if s is None:
        return None
    if s[0] == "fold":
        _, a, b, ea, eb, c = s
        new = ctx.sub(ea.kids[0].lo, ea.kids[0].hi) + T("=") + T("(") + ctx.sub(c.lo, c.hi) + T(") ?") + \
            paren_if(ctx, eb.kids[1], 3) + T(":") + paren_if(ctx, ea.kids[1], 3) + T(";")
        return ctx.splice(a.lo, b.hi, new)
    _, st, e, c, x, y = s
    lhs = ctx.sub(e.kids[0].lo, e.kids[0].hi)
    new = lhs + T("=") + ctx.sub(y.lo, y.hi) + T("; if (") + ctx.sub(c.lo, c.hi) + T(")") + \
        [S.clone(t) for t in lhs] + T("=") + ctx.sub(x.lo, x.hi) + T(";")
    return ctx.splice(st.lo, st.hi, new)


# ----------------------------------------------------------------------------------------- ctor_init_split

def _init_items(toks, e_init):
    """[(lo, hi)] of the items inside the pseudo-call __init__( ... ) at toks[2] .. toks[e_init]"""
    items = []
    lo = 3
    depth = 0
    for q in range(3, e_init):
        x = toks[q].text
        if toks[q].kind == "p":
            if x in "([{":
                depth += 1
            elif x in ")]}":
                depth -= 1
            elif x == "," and depth == 0:
                items.append((lo, q))
                lo = q + 1
    if e_init > 3:
        items.append((lo, e_init))
    return items


def _scalar_member(ctx, nm):
    mem = getattr(ctx.ti, "cur_members", None) or {}
    ty = mem.get(nm)
    if not ty or "[" in ty or "&" in ty:
        return False
    ptr = "*" if "*" in ty else ""
    base = ty.replace("*", " ").strip()
    return ctx.ti.kind_of_type(base, ptr, ctx.ti.typedef_kind) in ("int", "fp", "ptr")


def p_stmt_move_far(ctx):
    return p_stmt_move(ctx, far=True)


def p_ctor_init_split(ctx):
    t = ctx.toks
    if len(t) < 5 or t[1].text != "__init__" or t[2].text != "(":
        return None
    mem = getattr(ctx.ti, "cur_members", None)
    if not mem:
        return None
    try:
        e_init = S.match_brace(t, 2)
    except S.ParseError:
        return None
    items = _init_items(t, e_init)
    body = ctx.root.body            # [pseudo-stmt, stmts...]
    if not body or body[0].lo != 1:
        return None
    sites = []
    # (b) init item -> body top: `m_x(e)` of a scalar member, e pure
    for lo, hi in items:
        if hi - lo >= 4 and t[lo].kind == "id" and t[lo + 1].text == "(" and t[hi - 1].text == ")" and _scalar_member(ctx, t[lo].text):
            try:
                if S.match_brace(t, lo + 1) != hi - 1:
                    continue
                e = ctx.expr(lo + 2, hi - 1)
            except (S.ParseError, IndexError):
                continue
            if ctx.pure(e):
                sites.append(("out", lo, hi))
    # (a) leading body assignments `m_x = e;` -> init list (earlier statements must be such assignments too)
    seen = set()
    bodylocals = set()
    for bi in range(1, len(body)):
        st = body[bi]
        if st.kind == "decl" and len(st.names) == 1 and not st.names[0]["arr"] and P.scalar_decl(ctx, st)                 and ctx.pure(ctx.expr(*st.names[0]["init"][:2])) if (st.kind == "decl" and len(st.names) == 1 and st.names[0]["init"] and st.names[0]["init"][2] == "=") else False:
            bodylocals.add(st.names[0]["name"])
            continue
        if st.kind != "expr":
            break
        try:
            e = ctx.expr(*st.expr)
        except S.ParseError:
            break
        if not (e.kind == "bin" and e.op == "="):
            break
        l = e.kids[0]
        if l.kind == "member" and t[l.lo].text == "this":
            nm = t[l.hi - 1].text
        elif l.kind == "atom" and t[l.lo].kind == "id":
            nm = t[l.lo].text
        else:
            break
        if not _scalar_member(ctx, nm) or nm in seen or nm in ctx.locals:
            break
        seen.add(nm)
        rhs = e.kids[1]
        if not ctx.pure(rhs):
            break
        ok = True
        for n, _ in rhs.walk():
            if n.kind == "atom" and t[n.lo].kind == "id" and P2.tok_is_name(ctx, n):
                x = t[n.lo].text
                if x in bodylocals:
                    ok = False
                if x in mem or (x not in ctx.locals and x not in ctx.ti.enum_consts and x not in ("NULL", "true", "false")
                                and ctx.ti.kind_of(x) == "unknown"):
                    ok = False
            if n.kind in ("member", "index") or (n.kind == "un" and n.op == "*"):
                r = P2.base_ident(n)
                if r is None or t[r.lo].text not in ctx.locals or t[r.lo].text in mem or t[r.lo].text == "this":
                    ok = False
        if ok:
            sites.append(("in", bi, nm, rhs))
        # statements after a non-qualifying one cannot move (they would pass it): handled by break above
    s = ctx.pick(sites)
    if s is None:
        return None
    toks = list(t)
    if s[0] == "out":
        _, lo, hi = s
        nm = t[lo].text
        e = ctx.sub(lo + 2, hi - 1)
        stmt = T(nm + " =") + e + T(";")
        stmt[0].ws = toks[body[1].lo].ws if len(body) > 1 else "\n\t"
        # remove item (with one adjacent comma)
        if lo > 3:
            del_lo, del_hi = lo - 1, hi
        elif hi < e_init:
            del_lo, del_hi = lo, hi + 1
            toks[hi + 1] = S.clone(toks[hi + 1], " ")
        else:
            del_lo, del_hi = lo, hi
        # insert at the top of the body first (position e_init + 2), then delete
        pos = e_init + 2
        if pos < len(toks):
            toks[pos] = S.clone(toks[pos], toks[pos].ws)
        toks[pos:pos] = stmt
        if toks[pos + len(stmt)].ws == " ":
            pass
        del toks[del_lo:del_hi]
        return toks
    _, bi, nm, rhs = s
    st = body[bi]
    item = T(nm + "(") + ctx.sub(rhs.lo, rhs.hi) + T(")")
    item[0].ws = " "
    if items:
        item = [S.Tok("p", ",", "")] + item
    # delete the statement first (higher index), then insert before the pseudo-call's closing paren
    del toks[st.lo:st.hi]
    toks[e_init:e_init] = item
    return toks


# ---------------------------------------------------------------------------------------------- registry

P.PASSES.extend([
    P.Pass("ctor_init_split", p_ctor_init_split, True, False, 3.0),
    P.Pass("stmt_move", p_stmt_move, True, False, 3.0),
    P.Pass("stmt_move_far", p_stmt_move_far, False, False, 2.0),
    P.Pass("float_temp", p_float_temp, True, False, 2.5),
    P.Pass("fp_commute_same", p_fp_commute_same, True, True, 2.0),
    P.Pass("unwalk", p_unwalk, True, False, 2.0),
    P.Pass("temp_sink_move", p_temp_sink_move, False, False, 2.0),
    P.Pass("ternary_form", p_ternary_form, True, False, 1.5),
])
