"""passes4.py - symbol-numbering passes (perm5). VC6 breaks operand-order ties by symbol id; ids are handed out in order of
FIRST REFERENCE (rules X16 X17 X27, notes/vc6_numbering.md), so the levers are: the order of declarations, a local that is
only initialised (it still takes an id), a parameter versus a fresh local, and block-scoped struct locals (Q13).

| pass               | rewrite                                                                              | preserving |
| decl_perm          | permute a run of adjacent declarations (all permutations when <= 5, else adjacent swap) | yes  |
| decl_hoist         | declaration to the top of its block (function top for the outer block)                  | yes  |
| decl_sink          | declaration down to just before its first use                                           | yes  |
| drop_dead_local    | `T x = pure;` whose name is never mentioned again: removed (never the reverse)          | yes  |
| decl_perm_mem      | like decl_perm/hoist/sink but the moved initialiser may read memory a store changes      | NO (--unsafe) |
| param_swap         | lm_param_reuse: reassigned parameter -> fresh local, and dead parameter reused for a local | yes |
| scope_block        | lm_scope: wrap a declaration and its uses in `{ }` / remove a bare block                | yes  |
| struct_scope_split | Q13: one struct local used in several sibling blocks -> declared in each block (each block first writes it `v = e;`) | yes |
| struct_scope_any   | same, a block may first use it in any way (value carried between blocks goes unnoticed) | NO (--unsafe) |
| struct_scope_merge | reverse of the split: same-named block-scope struct locals -> one local before the first block | yes |
Eligible declarations: not static, no constructor-call initialiser, pure initialisers, type = builtin/pointer or a
struct/class that has no constructor/destructor/virtual (header scan, bases and members included). Q14 (accessor call ->
member path) is NOT done: it needs the inline function's body (not textual).
"""
import itertools
import re

from . import source as S
from . import passes as P
from . import passes2 as P2
from . import passes_lm as LM

T = P.T
FWD = P2.MEMBER_FWD


# ------------------------------------------------------------------------------------------------ type knowledge
def _htexts(ti):
    if getattr(ti, "_texts", None) is None:
        ti.class_members("__none__")
    return ti._texts or []


def _clsdef(ti, name):
    pat = re.compile(r"\b(?:class|struct)\s+%s\b([^;{]*)\{" % re.escape(name))
    for t in _htexts(ti):
        m = pat.search(t)
        if m:
            i, depth = m.end(), 1
            j = i
            while j < len(t) and depth:
                depth += (t[j] == "{") - (t[j] == "}")
                j += 1
            return m.group(1), t[i:j - 1]
    return None


def pod_name(ti, name, _seen=None):
    cache = ti.__dict__.setdefault("_pod_cache", {})
    if name in cache:
        return cache[name]
    _seen = _seen or set()
    if name in _seen:
        return False
    _seen.add(name)
    d = _clsdef(ti, name)
    ok = False
    if d is not None:
        head, body = d
        # strip nested bodies (method bodies) before looking for constructors
        flat, depth = [], 0
        for c in body:
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
            elif depth == 0:
                flat.append(c)
        flat = "".join(flat)
        ok = not re.search(r"\b%s\s*\(|~|\bvirtual\b" % re.escape(name), flat)
        if ok and ":" in head:
            for b in re.findall(r"[A-Za-z_]\w*", head.split(":", 1)[1]):
                if b not in ("public", "private", "protected", "virtual") and not pod_name(ti, b, _seen):
                    ok = False
        if ok:
            for ty in ti.class_members(name).values():
                w = [x for x in re.findall(r"[A-Za-z_]\w*", ty) if x not in ("const", "volatile", "unsigned", "signed", "struct")]
                if w and "*" not in ty and w[0] not in S.BUILTIN_TYPES and not pod_name(ti, w[0], _seen):
                    ok = False
    cache[name] = ok
    return ok


def _e(ctx, lo, hi):
    try:
        return ctx.expr(lo, hi)
    except (S.ParseError, KeyError, IndexError, RecursionError):
        return None


def eligible(ctx, d):
    """a declaration statement whose position may change without running different code"""
    if d.kind != "decl" or d.static:
        return False
    k = ctx.ti.kind_of_type(S.text_of(ctx.toks, d.type_lo, d.type_hi), "", ctx.ti.typedef_kind)
    ty = [t.text for t in ctx.toks[d.type_lo:d.type_hi] if t.kind == "id" and t.text not in S.BUILTIN_TYPES]
    for x in d.names:
        if x["init"] and x["init"][2] != "=":
            return False
        if x["init"]:
            e = _e(ctx, x["init"][0], x["init"][1])
            if e is None or not ctx.pure(e):
                return False
        if x["ptr"]:
            continue
        if k in ("int", "fp", "ptr"):
            continue
        if not ty or not pod_name(ctx.ti, ty[-1]):
            return False
    return True


def movable(ctx, d, blk, i, j, mem=False):
    """P.decl_movable with the POD/scalar test of `eligible`; mem=True ignores memory-read conflicts (unsafe)"""
    if not eligible(ctx, d):
        return False
    names = {x["name"] for x in d.names}
    between = [blk.body[k] for k in range(min(i, j), max(i, j) + 1) if blk.body[k] is not d]
    for s in between:
        if names & P.names_in(ctx, s):
            return False
        if s.kind in ("case", "default", "label"):
            return False
    for x in d.names:
        if x["init"]:
            e = _e(ctx, x["init"][0], x["init"][1])
            if e is None:
                return False
            ids = set(S.idents(ctx.toks, e))
            for s in between:
                if ids & P.names_in(ctx, s) and P.stmt_writes(ctx, s):
                    return False
                if not mem and s.kind != "decl" and P.stmt_writes(ctx, s) and P.reads_memory(ctx, e):
                    return False
    return True


def _blocks(ctx):
    out = []
    for blk, par in ctx.stmts(("block",)):
        out.append((blk, par))
    return out


def _move(ctx, blk, i, p):
    """move body[i] to just before body[p] (p < i: up; p > i: down)"""
    d = blk.body[i]
    piece = ctx.sub(d.lo, d.hi)
    toks = list(ctx.toks)
    pos = blk.body[p].lo
    piece[0].ws = toks[pos].ws
    if p < i:
        del toks[d.lo:d.hi]
        toks[pos:pos] = piece
    else:
        toks[pos:pos] = piece
        del toks[d.lo:d.hi]
    return toks


# ------------------------------------------------------------------------------------------------ (a) declaration order
def _perm(ctx, mem):
    sites = []
    for blk, par in _blocks(ctx):
        body = blk.body
        run = []
        for k, s in enumerate(body + [None]):
            if s is not None and eligible(ctx, s):
                run.append(k)
                continue
            if len(run) >= 2:
                sites.append((blk, list(run)))
            run = []
    s = ctx.pick(sites)
    if s is None:
        return None
    blk, run = s
    ds = [blk.body[k] for k in run]
    names = [{x["name"] for x in d.names} for d in ds]
    for a in range(len(ds)):
        for b in range(len(ds)):
            if a != b and names[a] & P.names_in(ctx, ds[b]):
                return None
    n = len(ds)
    if n <= 5:
        perms = [p for p in itertools.permutations(range(n)) if list(p) != list(range(n))]
        order = ctx.rng.choice(perms)
    else:
        i = ctx.rng.randrange(n - 1)
        order = list(range(n))
        order[i], order[i + 1] = order[i + 1], order[i]
    lo, hi = ds[0].lo, ds[-1].hi
    ws = [ctx.toks[d.lo].ws for d in ds]
    new = []
    for slot, src in enumerate(order):
        piece = ctx.sub(ds[src].lo, ds[src].hi)
        piece[0].ws = ws[slot]
        new += piece
    return ctx.splice(lo, hi, new)


def p_decl_perm(ctx):
    return _perm(ctx, False)


def _hoist(ctx, mem):
    sites = []
    for blk, par in _blocks(ctx):
        if par is not None and par.kind == "switch":
            continue
        for i, d in enumerate(blk.body):
            if i > 0 and d.kind == "decl" and movable(ctx, d, blk, 0, i, mem):
                sites.append((blk, i))
    s = ctx.pick(sites)
    if s is None:
        return None
    return _move(ctx, s[0], s[1], 0)


def _sink(ctx, mem):
    sites = []
    for blk, par in _blocks(ctx):
        body = blk.body
        for i, d in enumerate(body):
            if d.kind != "decl":
                continue
            nm = {x["name"] for x in d.names}
            first = next((j for j in range(i + 1, len(body)) if nm & P.names_in(ctx, body[j])), None)
            if first is None or first <= i + 1 or body[first].kind in ("case", "default", "label"):
                continue
            if movable(ctx, d, blk, i, first - 1, mem):
                sites.append((blk, i, first))
    s = ctx.pick(sites)
    if s is None:
        return None
    return _move(ctx, s[0], s[1], s[2])


def p_decl_hoist(ctx):
    return _hoist(ctx, False)


def p_decl_sink(ctx):
    return _sink(ctx, False)


def p_decl_perm_mem(ctx):
    f = ctx.rng.choice((_perm, _hoist, _sink))
    return f(ctx, True)


# ------------------------------------------------------------------------------------------------ (b) dead local
def p_drop_dead_local(ctx):
    cnt = {}
    for t in ctx.toks:
        if t.kind == "id":
            cnt[t.text] = cnt.get(t.text, 0) + 1
    sites = []
    for blk, par in _blocks(ctx):
        for d in blk.body:
            if d.kind == "decl" and len(d.names) == 1 and d.names[0]["init"] and eligible(ctx, d) \
                    and cnt.get(d.names[0]["name"], 0) == 1:
                sites.append((d, blk))
    s = ctx.pick(sites)
    if s is None:
        return None
    d = s[0]
    out = list(ctx.toks)
    nxt = d.hi
    if nxt < len(out):
        out[nxt] = S.clone(out[nxt], ctx.toks[d.lo].ws)
    del out[d.lo:d.hi]
    return out


# ------------------------------------------------------------------------------------------------ (d) struct scope
def _occ(ctx, name, lo, hi):
    return LM._occ(ctx, name, lo, hi)


def _split(ctx, safe):
    t = ctx.toks
    esc_free = LM._for_init_names(ctx)
    sites = []
    for blk, par in _blocks(ctx):
        if par is not None and par.kind == "switch":
            continue
        body = blk.body
        for i, d in enumerate(body):
            if d.kind != "decl" or len(d.names) != 1 or not eligible(ctx, d) or d.names[0]["name"] in esc_free:
                continue
            x = d.names[0]
            if safe and x["init"]:
                continue
            nm = x["name"]
            if sum(1 for q in range(len(t)) if t[q].kind == "id" and t[q].text == nm) != len(_occ(ctx, nm, d.hi, blk.hi)) + 1:
                continue
            uses = [k for k in range(i + 1, len(body)) if _occ(ctx, nm, body[k].lo, body[k].hi)]
            if len(uses) < 2 or any(body[k].kind in ("case", "default", "label") for k in range(i, len(body))):
                continue
            regs = []
            for k in uses:
                b = _region(body[k])
                if b is None or len(_occ(ctx, nm, body[k].lo, body[k].hi)) != len(_occ(ctx, nm, b.lo, b.hi)):
                    regs = None
                    break
                regs.append(b)
            if not regs:
                continue
            if safe and not all(_first_write(ctx, nm, b) for b in regs):
                continue
            sites.append((blk, i, d, regs))
    s = ctx.pick(sites)
    if s is None:
        return None
    blk, i, d, regs = s
    nm = d.names[0]["name"]
    edits = [(d.lo, d.hi, [])]
    for b in regs:
        first = _first_write(ctx, nm, b) if safe else None
        if first is not None:
            st, rhs = first
            edits.append((st.lo, st.hi, ctx.sub(d.type_lo, d.type_hi) + T(nm + " =") + ctx.sub(*rhs) + T(";")))
        else:
            decl = ctx.sub(d.lo, d.hi - 1) + T(";")
            decl[0].ws = "\n\t"
            edits.append((b.lo + 1, b.lo + 1, decl))
    return LM._apply(t, edits)


def _region(st):
    """block that may take a declaration for everything inside statement st, or None"""
    if st.kind == "block":
        return st
    if st.kind in ("for", "while", "do") and st.body is not None and st.body.kind == "block":
        return st.body
    if st.kind == "if" and st.then is not None and st.then.kind == "block" and st.els is None:
        return st.then
    return None


def _first_write(ctx, nm, b):
    """(stmt, rhs range) when the first statement of block b that mentions nm is `nm = rhs;` (rhs without nm and pure)"""
    for st in b.body:
        if not _occ(ctx, nm, st.lo, st.hi):
            continue
        if st.kind != "expr":
            return None
        x = [q for q in range(st.expr[0], st.expr[1])]
        t = ctx.toks
        if len(x) >= 3 and t[x[0]].text == nm and t[x[1]].text == "=":
            rhs = (st.expr[0] + 2, st.expr[1])
            er = _e(ctx, *rhs)
            if not _occ(ctx, nm, *rhs) and er is not None and ctx.pure(er):
                return st, rhs
        return None
    return None


def p_struct_scope_split(ctx):
    return _split(ctx, True)


def p_struct_scope_any(ctx):
    return _split(ctx, False)


def p_struct_scope_merge(ctx):
    t = ctx.toks
    groups = {}
    for blk, par in _blocks(ctx):
        for d in blk.body:
            if d.kind == "decl" and len(d.names) == 1 and eligible(ctx, d) and not d.names[0]["arr"]:
                key = (d.names[0]["name"], S.text_of(t, d.type_lo, d.type_hi), d.names[0]["ptr"])
                groups.setdefault(key, []).append((d, blk))
    sites = []
    for key, lst in groups.items():
        if len(lst) < 2:
            continue
        nm = key[0]
        if sum(1 for q in range(len(t)) if t[q].kind == "id" and t[q].text == nm) != \
                sum(1 + len(_occ(ctx, nm, d.hi, b.hi)) for d, b in lst):
            continue
        blks = [b for _, b in lst]
        if len({id(b) for b in blks}) != len(blks) or any(a.lo < b.lo < a.hi for a in blks for b in blks if a is not b):
            continue
        anc = None                                  # lowest block containing all declaring blocks
        for blk, par in _blocks(ctx):
            if all(blk.lo <= b.lo and b.hi <= blk.hi and blk is not b for b in blks):
                if anc is None or blk.hi - blk.lo < anc.hi - anc.lo:
                    anc = blk
        if anc is None or any(s.kind in ("case", "default", "label") for s in anc.body):
            continue
        first = min(blks, key=lambda b: b.lo)
        c0 = next((s for s in anc.body if s.lo <= first.lo < s.hi), None)
        if c0 is None:
            continue
        sites.append((lst, c0, key))
    s = ctx.pick(sites)
    if s is None:
        return None
    lst, c0, key = s
    edits = []
    for d, b in lst:
        x = d.names[0]
        if x["init"]:
            edits.append((d.lo, d.hi, T(x["name"] + " =") + ctx.sub(x["init"][0], x["init"][1]) + T(";")))
        else:
            edits.append((d.lo, d.hi, []))
    d0 = lst[0][0]
    top = ctx.sub(d0.lo, d0.hi - 1 if not d0.names[0]["init"] else d0.names[0]["init"][0] - 1) + T(";")
    top[0].ws = t[c0.lo].ws
    edits.append((c0.lo, c0.lo, top))
    out = LM._apply(t, edits)
    return out


# ------------------------------------------------------------------------------------------------ registry
P.PASSES.extend([
    P.Pass("decl_perm", p_decl_perm, True, False, 2.5),
    P.Pass("decl_hoist", p_decl_hoist, True, False, 1.5),
    P.Pass("decl_sink", p_decl_sink, True, False, 1.5),
    P.Pass("drop_dead_local", p_drop_dead_local, True, False, 1.5),
    P.Pass("decl_perm_mem", p_decl_perm_mem, False, False, 1.0),
    P.Pass("param_swap", LM.p_param_reuse, True, False, 1.5),
    P.Pass("scope_block", LM.p_scope, True, False, 1.0),
    P.Pass("struct_scope_split", p_struct_scope_split, True, False, 1.5),
    P.Pass("struct_scope_any", p_struct_scope_any, False, False, 1.0),
    P.Pass("struct_scope_merge", p_struct_scope_merge, True, False, 1.5),
])


# ------------------------------------------------------------------------------------------------ (c) parameter -> fresh local
def p_param_fresh(ctx):
    """`p = e;` on a parameter inside a block -> `T p2 = e;` with the later uses in that block renamed. Unlike
    lm_param_reuse, uses of p in the ELSE arm of the if that owns the block are unreachable from here and allowed."""
    pt = getattr(ctx, "param_types", None) or {}
    t = ctx.toks
    if not pt or LM._gotos(ctx):
        return None
    esc = P2.escaped(ctx)
    loops = LM._loops(ctx)
    sites = []
    for blk, par in _blocks(ctx):
        if par is not None and par.kind == "switch":
            continue
        for k, st in enumerate(blk.body):
            if st.kind != "expr":
                continue
            x = [t[q].text for q in range(st.expr[0], st.expr[1])]
            if len(x) < 3 or x[1] != "=" or x[0] not in pt or x[0] in esc or "&" in pt[x[0]]:
                continue
            p = x[0]
            po = [q for q in LM._occ(ctx, p, 0, len(t))]
            if any(q >= st.expr[0] + 2 and q < st.expr[1] for q in po):
                pass                                   # p read in its own right-hand side is fine (evaluated first)
            if any(s.kind in ("case", "default", "label") for s in blk.body):
                continue
            end = blk.hi
            skip = (0, 0)
            if par is not None and par.kind == "if" and par.then is blk and par.els is not None:
                skip = (blk.hi, par.hi)               # the else arm cannot see this assignment
            elif par is not None and par.kind == "if" and par.els is blk:
                pass
            after = [q for q in po if q >= end and not (skip[0] <= q < skip[1])]
            if after:
                continue
            if any(L.lo <= st.lo < L.hi and any(L.lo <= q < st.lo for q in po) for L in loops):
                continue
            sites.append((blk, st, p))
    s = ctx.pick(sites)
    if s is None:
        return None
    blk, st, p = s
    name = LM._fresh(ctx, (p[2:] if p.startswith("p_") and len(p) > 2 else p) + "New")
    if name is None:
        return None
    toks = list(t)
    P2.rename_uses(ctx, st.hi, blk.hi, p, name, toks)
    new = T("%s %s =" % (pt[p], name)) + [S.clone(x) for x in toks[st.expr[0] + 2:st.expr[1]]] + T(";")
    return LM._apply(toks, [(st.lo, st.hi, new)])


P.PASSES.append(P.Pass("param_fresh", p_param_fresh, True, False, 2.0))
