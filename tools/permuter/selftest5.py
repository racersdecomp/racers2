"""selftest5.py - unit cases for the perm5 symbol-numbering passes (passes4.py): each pass must produce an expected rewrite
(from a known fix) and must leave the negative bodies alone.  usage: perm.sh selftest5   (the end-to-end re-derivations of
b185's 0x445990 and 0x4de2e0 are in notes/tooling.md: revert the fix, `perm.sh run ADDR --passes drop_dead_local|param_fresh`)."""
import random
import re

from . import passes as P
from . import source as S
from . import typeinfo as TI

PT = {"p_far": "float", "p_n": "int"}
# (pass, body, expected substring after whitespace collapse or None, param types)
POS = [
    ("decl_perm", "{ int a; int b; int c; x = 1; }", "int b; int a;", None),
    ("decl_perm", "{ int a; int b; int c; x = 1; }", "int c; int b; int a;", None),
    ("decl_hoist", "{ x = 1; int a; a = 2; }", "{ int a; x = 1;", None),
    ("decl_sink", "{ int a; x = 1; y = 2; a = 3; }", "y = 2; int a; a = 3;", None),
    ("drop_dead_local", "{ float* c = (float*) contact; x = 1; }", "{ x = 1; }", None),
    ("param_fresh", "{ if (c) { p_far = p_far / 2; g(p_far); } else { h(p_far); } }", "float farNew = p_far / 2; g(farNew);", PT),
    ("param_swap", "{ int a = p_n + 1; g(a); }", "p_n = p_n + 1; g(p_n);", PT),
    ("struct_scope_split", "{ int v; for (i = 0; i < n; i++) { v = i; g(v); } if (c) { v = 3; h(v); } }",
     "int v = i; g(v);", None),
    ("struct_scope_any", "{ int v; for (i = 0; i < n; i++) { g(v); v = i; } if (c) { v = 3; h(v); } }", "{ int v; g(v);", None),
    ("struct_scope_merge", "{ for (i = 0; i < n; i++) { int v = i; g(v); } if (c) { int v = 3; h(v); } }", "int v; for", None),
    ("scope_block", "{ int a = f(); g(a); h(); k(); }", "{ int a = f(); g(a); }", None),
]
NEG = [
    ("drop_dead_local", "{ float* c = f(); x = 1; }", "impure initialiser"),
    ("drop_dead_local", "{ int c = 1; g(c); }", "still used"),
    ("param_fresh", "{ if (c) { p_far = 1; } h(p_far); }", "read after the block"),
    ("param_fresh", "{ for (i = 0; i < 3; i++) { g(p_far); p_far = 2; } }", "carried round a loop"),
    ("struct_scope_split", "{ int v; for (i = 0; i < n; i++) { g(v); v = i; } if (c) { v = 3; h(v); } }", "first mention is a read"),
    ("struct_scope_split", "{ int v = 1; for (i = 0; i < n; i++) { v = i; g(v); } if (c) { v = 3; h(v); } }", "initialised original"),
    ("struct_scope_merge", "{ for (i = 0; i < n; i++) { int v = i; g(v); } g(v); }", "name reused outside"),
    ("decl_hoist", "{ x = f(); int a = x; g(a); }", "initialiser reads a value written before"),
    ("decl_perm", "{ int a = 1; int b = a; }", "second initialiser reads the first"),
]


def norm(s):
    return re.sub(r"\s+", " ", s)


def run(prj_src, n=400):
    ti = TI.TypeInfo([prj_src])
    by = {p.name: p for p in P.PASSES}
    bad = 0
    for name, body, want, pt in POS:
        toks = S.tokenize(body)[0]
        rng = random.Random(5)
        hit, seen = False, 0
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
                    break
        print("%-4s %-18s %s" % ("ok" if hit else "MISS", name, want))
        bad += 0 if hit else 1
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
        print("%-4s %-18s NEG %s" % ("ok" if produced is None else "FAIL", name, why + ("" if produced is None else " -> " + produced)))
        bad += 0 if produced is None else 1
    unsafe = [p.name for p in P.PASSES if not p.preserving and p.name in ("decl_perm_mem", "struct_scope_any")]
    print("unsafe (need --unsafe):", ", ".join(unsafe))
    print("selftest5: %d failures" % bad)
    return 1 if bad else 0
