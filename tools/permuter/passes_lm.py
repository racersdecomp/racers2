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
        _GT[key] = out
    return _GT[key]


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
        ncall = sum(1 for q in range(lo + 1, hi) if t[q].text == "(" and t[q - 1].kind == "id"
                    and t[q - 1].text not in S.KEYWORDS and t[q - 1].text not in ctx.types)
        if ncall > 1:
            continue
        seen = set()
        for q in range(lo, hi - 1):
            nm = t[q].text
            if t[q].kind == "id" and nm in gt and nm not in seen and t[q + 1].text == "->" and (q == 0 or t[q - 1].text not in FWD):
                seen.add(nm)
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
            if rb is None or not ra[1] < rb[0]:
                continue
            oa = [a.lo] + _occ(ctx, da["name"], a.hi, pa.hi)
            ob = [b.lo] + _occ(ctx, db["name"], b.hi, pb.hi)
            if any(q > rb[0] for q in oa):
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
                if any(q >= blk.hi for q in po):
                    continue
                if any(L.lo <= st.lo < L.hi and any(L.lo <= q < st.lo for q in po) for L in loops):
                    continue
                sites.append(("fresh", st, blk, None, p))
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
    P2.rename_uses(ctx, st.hi, par.hi, p, name, toks)
    new = T("%s %s =" % (pt[p], name)) + [S.clone(x) for x in toks[st.expr[0] + 2:st.expr[1]]] + T(";")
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
]
