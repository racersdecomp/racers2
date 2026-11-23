"""selftest6.py - unit cases for the tools24 tie-break passes (passes6.py): each pass must produce the expected rewrite
and must leave the negative bodies alone; every positive variant must also pass valuecheck.guard (the search's value
filter), so a preserving pass that the guard would reject is reported.  usage: perm.sh selftest6"""
import random
import re

from . import passes as P
from . import source as S
from . import typeinfo as TI
from . import valuecheck as VC

PT = {"p_s": "float", "p_n": "int", "p_obj": "Grid*"}
# (pass, body, expected substring after whitespace collapse, param types)
POS = [
    ("fp_split_assign", "{ float x; float a; float b; x = a * b; g(x); }", "x = a; x *= b; g(x);", None),
    ("fp_split_assign", "{ float a; float b; float x = a - b; g(x); }", "float x = a; x -= b; g(x);", None),
    ("fp_split_assign", "{ float a; float x = p_s + a * a; g(x); }", "float x = p_s; x += a * a;", PT),
    ("fp_merge_assign", "{ float x; float a; float b; x = a; x *= b; g(x); }", "x = a * b; g(x);", None),
    ("fp_merge_assign", "{ float a; float b; float x = a; x -= b + 1; g(x); }", "float x = a - (b + 1); g(x);", None),
    ("fp_split_any", "{ float x; float a; float b; x = a * b + 1.0f; g(x); }", "x = a * b; x += 1.0f;", None),
    ("arm_dup", "{ int k; int r; k = r - 2; if (c) { g(k); } else { h(k); } }", "if (c) { k = r - 2; g(k); } else { k = r - 2; h(k); }", None),
    ("arm_dup", "{ int k; if (c) { g(1); } else h(2); k = k + 1; }", "if (c) { g(1); k = k + 1; } else { h(2); k = k + 1; }", None),
    ("arm_merge", "{ int k; int r; if (c) { k = r - 2; g(k); } else { k = r - 2; h(k); } }", "k = r - 2; if (c) { g(k); } else { h(k); }", None),
    ("arm_merge", "{ int k; if (c) { g(1); k = k + 1; } else { h(2); k = k + 1; } }", "else { h(2); } k = k + 1; }", None),
    ("loop_inv_local", "{ int i; int s; for (i = 0; i < 4; i++) { s += m_cols * i; } }", "int cols = m_cols; for (i = 0; i < 4; i++) { s += cols * i; }", None),
    ("loop_inv_local", "{ int i; int s; for (i = 0; i < p_obj->m_cols; i++) { s += i; } }", "int cols = p_obj->m_cols; for (i = 0; i < cols; i++)", PT),
    ("loop_inv_call", "{ int i; for (i = 0; i < 4; i++) { g(m_cols * i); } }", "int cols = m_cols; for", None),
    ("fp_name_call", "{ Vector v; v -= o; if (v.FUN_inline_LengthSq() < r * r) { g(); } }",
     "float lengthSq = v.FUN_inline_LengthSq(); if (lengthSq < r * r)", None),
    ("fp_name_call", "{ float d; float len; len = (float) sqrt(d) * 2.0f; g(len); }", "float len2 = (float) sqrt(d); len = len2 * 2.0f;", None),
    ("fp_name_call", "{ if (FUN_inline_Rand() - 1.0f > 0.995f) { g(); } }", "float r = FUN_inline_Rand(); if (r - 1.0f", None),
    ("fp_name_expr", "{ float x; float y; float r; if (x * x + y * y < r) { g(); } }", "float distSq = x * x + y * y; if (distSq < r)", None),
    ("fp_inline_call", "{ Vector v; float distSq = v.FUN_inline_LengthSq(); if (distSq < r * r) { g(); } }",
     "{ Vector v; if (v.FUN_inline_LengthSq() < r * r) { g(); } }", None),
]
NEG = [
    ("fp_split_assign", "{ float x; float b; x = x * b; g(x); }", "rhs reads x"),
    ("fp_split_assign", "{ int x; int a; int b; x = a * b; g(x); }", "not float"),
    ("fp_split_assign", "{ float x; double a; float b; x = a * b; g(x); }", "a is double, x float: x = a would round first"),
    ("fp_split_assign", "{ float x; float b; x = f() * b; g(x); }", "call"),
    ("fp_split_assign", "{ float x; float a; float b; g(&x); x = a * b; }", "x escapes"),
    ("fp_merge_assign", "{ float x; double a; float b; x = a; x *= b; g(x); }", "x = a rounds a"),
    ("fp_merge_assign", "{ float x; float a; x = a; x *= x; g(x); }", "second rhs reads x"),
    ("arm_dup", "{ int k; k = r - 2; if (k) { g(k); } else { h(k); } }", "condition reads k"),
    ("arm_dup", "{ int k; k = f(); if (c) { g(k); } else { h(k); } }", "call (head)"),
    ("arm_dup", "{ int k; if (c) { return; } else { h(2); } k = k + 1; }", "arm returns (tail)"),
    ("arm_dup", "{ int k; k = 1; if (c) { int k; g(k); } else { h(k); } }", "shadowed in an arm"),
    ("arm_merge", "{ int k; if (k) { k = 1; g(k); } else { k = 1; h(k); } }", "condition reads k"),
    ("arm_merge", "{ int k; if (c) { g(1); break; k = 1; } else { h(2); k = 1; } }", "arm jumps"),
    ("loop_inv_local", "{ int i; for (i = 0; i < 4; i++) { m_cols = i; g2 = m_cols; } }", "member stored in the loop"),
    ("loop_inv_local", "{ int i; int s; for (i = 0; i < 4; i++) { s += m_wheels[i] != 0; } }", "member is an array"),
    ("loop_inv_local", "{ while (m_listLock == 1) { } }", "volatile member (spin wait)"),
    ("fp_name_call", "{ if (v.FUN_inline_LengthSq() < r && w.FUN_inline_LengthSq() < r) { g(); } }", "two calls"),
    ("fp_name_call", "{ if (c && v.FUN_inline_LengthSq() < r) { g(); } }", "call only conditionally evaluated"),
    ("fp_name_call", "{ if (GetFoo() < r) { g(); } }", "unknown / non-length callee: unsafe pass only"),
    ("fp_name_expr", "{ float x; double y; float r; if (x * x + y * y < r) { g(); } }", "double operand"),
    ("fp_name_expr", "{ float x; float r; if (c && x * x < r) { g(); } }", "conditional operand"),
    ("fp_inline_call", "{ float d = v.FUN_inline_LengthSq(); if (d < r) { g(d); } }", "two uses"),
    ("fp_inline_call", "{ float d = v.FUN_inline_LengthSq(); x = 1; if (d < r) { g(); } }", "use not in the next statement"),
    ("fp_inline_call", "{ float d = (float) sqrt(e); if (d < r) { g(); } }", "init is a cast (rounding), not a bare call"),
    ("loop_inv_local", "{ int i; for (i = 0; i < 4; i++) { g(m_cols * i); } }", "loop has a call (unsafe pass only)"),
    ("loop_inv_local", "{ int i; for (i = 0; i < 4; i++) { s += i; if (c) s += p_obj->m_cols; } }",
     "pointer base read only conditionally (may be null)"),
    ("loop_inv_call", "{ int i; for (i = 0; i < 4; i++) { s += m_cols * i; } }", "quiet loop (preserving pass covers it)"),
]


def norm(s):
    return re.sub(r"\s+", " ", s).strip()


def run(prj_src, n=400):
    ti = TI.TypeInfo([prj_src])
    by = {p.name: p for p in P.PASSES}
    bad = 0
    for name, body, want, pt in POS:
        toks = S.tokenize(body)[0]
        rng = random.Random(5)
        hit, seen, gfail = False, 0, False
        for _ in range(n):
            ctx = P.Ctx(toks, ti, rng, {}, False, True)
            ctx.param_types = pt or {}
            try:
                out = by[name].fn(ctx)
            except Exception as ex:  # pylint: disable=broad-except
                print("ERROR %s on %s: %r" % (name, body, ex))
                bad += 1
                break
            if out is not None:
                seen += 1
                if want in norm(S.render(out)):
                    hit = True
                    gfail = by[name].preserving and not VC.guard(name, toks, out)
                    break
        print("%-4s %-16s %s%s" % ("ok" if hit and not gfail else "MISS", name, want,
                                   "  (valuecheck rejects it)" if gfail else ""))
        bad += 0 if hit and not gfail else 1
    for name, body, why in NEG:
        toks = S.tokenize(body)[0]
        rng = random.Random(6)
        produced = None
        for _ in range(n // 4):
            ctx = P.Ctx(toks, ti, rng, {}, False, True)
            ctx.param_types = PT
            out = by[name].fn(ctx)
            if out is not None:
                produced = norm(S.render(out))
                break
        print("%-4s %-16s NEG %s" % ("ok" if produced is None else "FAIL", name, why + ("" if produced is None else " -> " + produced)))
        bad += 0 if produced is None else 1
    unsafe = [p.name for p in P.PASSES if not p.preserving and p.name in ("fp_split_any", "loop_inv_call", "fp_name_call_any")]
    print("unsafe (need --unsafe):", ", ".join(unsafe))
    print("selftest6: %d failures" % bad)
    return 1 if bad else 0
