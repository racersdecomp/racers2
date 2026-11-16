#!/usr/bin/env python
"""tools/inlprobe.py unit.cpp [--mode budget|share] [--src DIR]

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
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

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


def compile_asm(text, unit, work):
    shared = os.environ.get("LR2_SHARED") or os.path.join(os.path.dirname(os.path.dirname(ROOT)), "lr2")
    vc = os.path.join(shared, "tools", "msvc600-sp5", "VC98")
    env = dict(os.environ)
    env["INCLUDE"] = os.path.join(vc, "Include")
    env["PATH"] = os.path.join(vc, "Bin") + ";" + os.path.join(shared, "tools", "msvc600-sp5", "Common", "MSDev98", "Bin") + ";" + env.get("PATH", "")
    c = os.path.join(work, unit)
    open(c, "w").write(text)
    asm = os.path.join(work, "p.asm")
    cmd = [os.path.join(vc, "Bin", "CL.EXE"), "/nologo", "/TP", "-I" + os.path.join(ROOT, "src"),
           "-I" + os.path.join(shared, "tools", "dx8sdk", "include"), "/W3", "/DWIN32", "/D_WINDOWS", "/Ox", "/Gf",
           "/DNDEBUG", "-MT", "/FAs", "/Fa" + asm, "/Fo" + os.path.join(work, "p.obj"), "-c", c]
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, cwd=work)
    if r.returncode:
        sys.exit("compile failed:\n" + "\n".join(r.stdout.splitlines()[-15:]))
    return open(asm, errors="replace").read()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("unit")
    ap.add_argument("--mode", choices=("budget", "share"), default="budget")
    ap.add_argument("--src", default=os.path.join(ROOT, "src"))
    ap.add_argument("--callee", type=int, default=0)
    a = ap.parse_args()
    text = open(os.path.join(a.src, a.unit)).read()
    if text.count("INLPROBE;") != 1:
        sys.exit("put exactly one `INLPROBE;` statement in the function")
    call = "InlProbeB(0);" if a.mode == "budget" else "InlProbeW(0);"
    work = tempfile.mkdtemp(prefix="inlprobe_")

    def inlined(k):
        src = ballast(k) + text.replace("INLPROBE;", call)
        asm = compile_asm(src, a.unit, work)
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
