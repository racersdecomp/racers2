#!/usr/bin/env python
"""tools/inlprobe.py unit.cpp [--mode budget|share] [--src DIR] [--header x.h ...] [--calls SYM [--mark SUB]]

Measure the MSVC6 inliner's state at one point of a real function (black box, unmodified compiler).
Put the marker `INLPROBE;` on its own statement inside the function in the unit (a scratch copy via
--src, or src/ itself and revert). The tool replaces it with a call to a ballast inline function of
size ~12 + 9*k IL nodes and binary-searches the largest k that is still inlined:
  --mode budget (default): ballast called directly -> REMAINING BUDGET of the caller at that point.
  --mode share: ballast called inside a free (<= 40 IL) inline wrapper -> the NESTED BUDGET an inline
                callee placed there would get = remaining / (candidate sites from here to the end).
remaining / share = number of inlinable call sites from the marker to the end of the function
(the marker's own site included). Model and evidence: notes/vc6_inlining.md.
Prints the IL range (ballast sizes are calibrated to +-5 nodes) and a verdict for a callee of size S
if --callee S is given. Each compile is ~1-3 s; ~12 compiles per run. Uses the shared CPU budget.
--header x.h (repeatable): paste x.h (from --src DIR if it has one, else src/) in place of its #include line, so
                the marker can sit inside an inline function or constructor defined in that header.
--calls SYM:    no probe: compile once and print the calls made by the function whose decorated name contains SYM,
                in order; with --mark SUB also one summary line: C = call of SUB, i = indirect call through the
                slot given by --inl-slot (default `+200]`, the device's SetRenderState = an inlined SetRenderState),
                . = anything else. Compare with the original's call list to see where an inline cut falls (cmp8).
--sim SPEC.json: no compile. Simulate the inliner (notes/vc6_inlining.md: free <= 40 IL, charged sites subtract,
                nested share = remaining // sites left) on a site tree and print which calls stay calls. SPEC is a list
                of sites in source order: [name, IL size, [inner sites] (optional), repeat (optional)]. Sizes come from
                tools/attic/ilcost.py or this probe. Budget: --budget R, or --caller-il N (R = clamp(2N, 1000, 35000)), or
                --want "A B C" (the original's calls in order) to print the R ranges that give it (--range LO HI STEP).
                Not modelled: the 35000 running total, inline_depth, refusals other than size.
Exact nested budget: the share mode measures remaining / n with a FREE wrapper; the budget a CHARGED helper of size
H really gets is (remaining - H) / n. To read it directly put the marker as the helper's first statement (budget
mode) - b24's 0x4dd460 numbers (101..112 at the site, 92..103 inside, H ~222, n = 16) are exactly this (cmp8).
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import lr2paths

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
try:
    import slots  # noqa: E402
except Exception:  # pragma: no cover
    slots = None

PRE = ("extern int g_inlprobe[200];\n"
       "inline void InlProbeB(int x) {%s}\n"
       "inline void InlProbeW(int x) { InlProbeB(x); }\n")


def ballast(k):
    return PRE % "".join("g_inlprobe[%d] = x + %d;" % (i % 200, i) for i in range(k))


def compile_asm(text, unit, work, hdr=None):
    if hdr and os.path.abspath(hdr) != os.path.abspath(os.path.join(ROOT, "src")):
        for root, _, files in os.walk(hdr):
            for f in files:
                if f.lower().endswith((".h", ".inc")):
                    t = os.path.join(work, os.path.relpath(os.path.join(root, f), hdr))
                    os.makedirs(os.path.dirname(t), exist_ok=True)
                    shutil.copyfile(os.path.join(root, f), t)
    shared = os.environ.get("LR2_SHARED") or os.path.join(os.path.dirname(os.path.dirname(ROOT)), "lr2")
    vc = os.path.join(shared, "tools", "msvc600-sp5", "VC98")
    env = dict(os.environ)
    env["INCLUDE"] = os.path.join(vc, "Include")
    env["PATH"] = os.path.join(vc, "Bin") + ";" + os.path.join(shared, "tools", "msvc600-sp5", "Common", "MSDev98", "Bin") + ";" + env.get("PATH", "")
    c = os.path.join(work, unit)
    open(c, "w").write(text)
    asm = os.path.join(work, "p.asm")
    cmd = [os.path.join(vc, "Bin", "CL.EXE"), "/nologo", "/TP", "-I" + os.path.join(ROOT, "src"),
           "-I" + os.path.join(shared, "tools", "dx8sdk", "include"), "/W3", "/DWIN32", "/D_WINDOWS", "/O2",
           "/DNDEBUG", "-MT", "/FAs", "/Fa" + asm, "/Fo" + os.path.join(work, "p.obj"), "-c", c]
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, cwd=work)
    if r.returncode:
        sys.exit("compile failed:\n" + "\n".join(r.stdout.splitlines()[-15:]))
    return open(asm, errors="replace").read()


def simulate(sites, budget):
    """[(name, size, inner)] -> (calls in order, budget used). The charged-site rule of notes/vc6_inlining.md."""
    start, n, calls = budget, len(sites), []
    for name, size, inner in sites:
        if size > 40 and size > budget:
            calls.append(name)
        else:
            if size > 40:
                budget -= size
            sub, used = simulate(inner, budget // n)
            budget -= used
            calls += sub
        n -= 1
    return calls, start - budget


def load_sites(spec):
    out = []
    for item in spec:
        name, size = item[0], item[1]
        inner = load_sites(item[2]) if len(item) > 2 else []
        out += [(name, size, inner)] * (item[3] if len(item) > 3 else 1)
    return out


def run_sim(a):
    with open(a.sim) as f:
        sites = load_sites(json.load(f))
    if a.want is not None:
        want = a.want.split()
        lo, hi, step = a.range
        hits = [r for r in range(lo, hi + 1, step) if simulate(sites, r)[0] == want]
        ranges = []
        for r in hits:
            if ranges and r - ranges[-1][1] == step:
                ranges[-1][1] = r
            else:
                ranges.append([r, r])
        print("R giving the wanted calls: " + (", ".join("%d..%d" % tuple(x) for x in ranges) or "none in range"))
    budget = a.budget or (min(max(2 * a.caller_il, 1000), 35000) if a.caller_il else 0)
    if budget:
        calls, used = simulate(sites, budget)
        print("R %d: used %d, calls: %s" % (budget, used, " ".join(calls) or "(none)"))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("unit", nargs="?")
    ap.add_argument("--sim")
    ap.add_argument("--budget", type=int, default=0)
    ap.add_argument("--caller-il", type=int, default=0)
    ap.add_argument("--want")
    ap.add_argument("--range", type=int, nargs=3, default=[1000, 6000, 1], metavar=("LO", "HI", "STEP"))
    ap.add_argument("--mode", choices=("budget", "share"), default="budget")
    ap.add_argument("--src", default=os.path.join(ROOT, "src"))
    ap.add_argument("--callee", type=int, default=0)
    ap.add_argument("--header", action="append", default=[])
    ap.add_argument("--calls")
    ap.add_argument("--mark")
    ap.add_argument("--inl-slot", default="+200]")
    a = ap.parse_args()
    if a.sim:
        return run_sim(a)
    if not a.unit:
        ap.error("unit.cpp is required without --sim")
    text = open(os.path.join(a.src, a.unit)).read()
    for h in a.header:
        hp = os.path.join(a.src, h)
        if not os.path.exists(hp):
            hp = lr2paths.srcfile(h)
        inc = '#include "%s"' % h
        if inc not in text:
            sys.exit("no %s in the unit" % inc)
        text = text.replace(inc, open(hp).read(), 1)
    if a.calls:
        work = tempfile.mkdtemp(prefix="inlprobe_")
        try:
            asm = compile_asm(text, a.unit, work, a.src)
        finally:
            shutil.rmtree(work, ignore_errors=True)
        body, on = [], False
        for line in asm.splitlines():
            if not on and re.match(r"^\S+\s+PROC NEAR", line) and a.calls in line:
                on = True
            elif on and re.match(r"^\S+\s+ENDP", line):
                break
            elif on:
                body.append(line)
        if not on:
            sys.exit("function %s not found in the listing" % a.calls)
        calls = [c.split(";")[0].strip() for c in re.findall(r"\bcall\s+(.*)", "\n".join(body))]
        for c in calls:
            print("  " + c[:100])
        if a.mark:
            print("".join("C" if a.mark in c else ("i" if a.inl_slot in c else ".") for c in calls))
        return
    if text.count("INLPROBE;") != 1:
        sys.exit("put exactly one `INLPROBE;` statement in the function")
    call = "InlProbeB(0);" if a.mode == "budget" else "InlProbeW(0);"
    work = tempfile.mkdtemp(prefix="inlprobe_")

    def inlined(k):
        src = ballast(k) + text.replace("INLPROBE;", call)
        asm = compile_asm(src, a.unit, work, a.src)
        return not re.search(r"\bcall\s+\?InlProbeB@@", asm)

    def run():
        if not inlined(4):  # k <= 3 is free (<= 40 IL) and always inlines
            return None, 4
        lo, hi = 4, 3600
        if inlined(hi):
            return hi, None
        while hi - lo > 1:
            m = (lo + hi) // 2
            if inlined(m):
                lo = m
            else:
                hi = m
        return lo, hi

    try:
        if slots is not None and hasattr(slots, "hold"):
            with slots.hold(cpu=1, cls="equiv"):
                lo, hi = run()
        else:
            lo, hi = run()
    finally:
        shutil.rmtree(work, ignore_errors=True)
    what = "remaining budget" if a.mode == "budget" else "nested share"
    if lo is None:
        print("%s: < ~48 IL (smallest charged ballast not inlined)" % what)
        return
    if hi is None:
        print("%s: >= %d IL" % (what, 12 + 9 * lo))
        return
    lo_il, hi_il = 11 + 9 * lo, 14 + 9 * hi - 1
    print("%s: %d..%d IL (ballast k=%d inlined, k=%d not)" % (what, lo_il, hi_il, lo, hi))
    if a.callee:
        v = "INLINED" if a.callee <= 40 or a.callee <= lo_il else ("CALL" if a.callee > hi_il else "edge")
        print("callee of %d IL placed here: %s" % (a.callee, v))


if __name__ == "__main__":
    main()
