#!/usr/bin/env python
"""tools/inlinecheck.py 0xADDR [--ruler]

Explain an inline-vs-call difference in a game function, using the MSVC6 (c2 12.00.8966) inliner
budget model. The model was reproduced on OUR compiler with synthetic tests (see
tools/c2log/backend_model.py and notes/tooling.md "Looking inside the back end"); the constants were
first documented by the Black & White decomp project (docs/msvc6_inliner.md), credited there.

Model (per translation unit, processed in source/IL order, depth first):
  - free threshold: a callee whose body is <= ~40 IL nodes ALWAYS inlines and is NOT charged.
  - per-caller budget = clamp(2 * caller_IL, 1000, 35000) (c2.dll 0x107180fd; 2*IL > 35000 is CAPPED,
    not "inline nothing"). Separately a running total (caller IL + every inlined body, free ones too)
    above 35000 stops ALL further inlining, so a caller of > 35000 IL inlines nothing.
  - a charged (larger) callee inlines only if it still fits the remaining budget, then is subtracted.
  - greedy: a rejected big callee does not block a later smaller one; __forceinline skips the size test.
  - nested sites get remaining / n, n = candidate sites of the parent level not yet processed (this one
    included; empty inline calls and locals with an empty inline ctor count), so call sites LATER in
    the caller starve the helpers nested in an earlier inline call.
  Full algorithm, addresses and probes: notes/vc6_inlining.md. Measure the real numbers at one point
  of a function with tools/inlprobe.py (remaining budget / nested share).

Consequence for matching: when the original inlines a call that OURS keeps (or the reverse) and the
callee body is identical, the cause is the caller's IL size relative to the cut, i.e. ONE call
site or a few statements earlier in the function. See the SetRenderState case (0x4adba0).

With --ruler the tool recompiles the function's unit and reports how our build actually decided
(which callees are inlined vs left as calls), so you can see the cut directly.
"""
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from permuter import project as PJ  # noqa: E402

FREE_IL = 40
BUDGET_FLOOR = 1000
BUDGET_CAP = 35000


def one_sided_calls(rec):
    """From a reccmp.json function record, the callee names that appear only on one side of the diff."""
    orig, ours = {}, {}

    def scan(txt, bag):
        m = re.search(r"\bcall\s+(?:dword ptr \[)?([A-Za-z_?][\w:`'<> @?]+)", txt or "")
        if m:
            name = m.group(1).split("\t")[0].strip()
            if name in ("eax", "ecx", "edx", "ebx", "esi", "edi", "ebp", "esp"):
                return  # indirect virtual/function-pointer call, not an inline decision
            bag[name] = bag.get(name, 0) + 1

    # rec['diff'] = list of [header_str, [ {both:[[a,txt,a]..], orig:[[a,txt]..], recomp:[[a,txt]..]} .. ]]
    for block in rec.get("diff", []) or []:
        slots = block[1] if isinstance(block, (list, tuple)) and len(block) > 1 else []
        for slot in slots:
            if not isinstance(slot, dict):
                continue
            for line in slot.get("orig", []) or []:
                scan(line[1] if len(line) > 1 else "", orig)
            for line in slot.get("recomp", []) or []:
                scan(line[1] if len(line) > 1 else "", ours)
    orig_only = {k: orig[k] - ours.get(k, 0) for k in orig if orig[k] > ours.get(k, 0)}
    ours_only = {k: ours[k] - orig.get(k, 0) for k in ours if ours[k] > orig.get(k, 0)}
    return orig_only, ours_only


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    addr = int(argv[0], 16)
    ruler = "--ruler" in argv
    root = PJ.shared_root(os.getcwd())
    prj = PJ.Project(os.getcwd(), os.path.join(os.getcwd(), "build"))
    data = prj.reccmp_json()
    rec = next((r for r in data if int(r.get("address", "0x0"), 16) == addr), None)
    if rec is None:
        print("0x%08x: not in reccmp.json (library or unmatched)" % addr)
        return 1
    print("0x%08x  %s  score=%.4f" % (addr, rec.get("name", "?"), rec.get("matching") or 0.0))
    orig_only, ours_only = one_sided_calls(rec)
    print("\nInliner budget model: free<=%d IL, budget=max(%d, 2*caller_IL), cap %d, greedy source order."
          % (FREE_IL, BUDGET_FLOOR, BUDGET_CAP))
    if not orig_only and not ours_only:
        print("No one-sided call difference in the diff: this is not an inline-vs-call case.")
        return 0
    if orig_only:
        print("\nCALLS ONLY IN THE ORIGINAL (the original kept a call where OURS inlined / expanded):")
        for k, n in sorted(orig_only.items(), key=lambda x: -x[1]):
            print("  %-48s x%d  -> our build inlined/expanded it; the original's budget was exhausted"
                  " at this point OR the callee is an out-of-line COMDAT the original did not inline." % (k, n))
        print("  To flip: make OUR caller reach this site with LESS budget (the original inlined fewer"
              " earlier sites) -- usually a statement/call earlier in the function costs different IL.")
        print("  If the call is NESTED in an inline helper / ctor (element ctor, ??_H iterator, a helper's"
              " helper): its budget is remaining / (candidate sites from the helper call to the end), so"
              " the original had MORE inline call sites after it (helpers, empty-ctor locals) or a"
              " bigger callee. Measure with tools/inlprobe.py --mode share.")
    if ours_only:
        print("\nCALLS ONLY IN OURS (we kept a call where the ORIGINAL inlined it):")
        for k, n in sorted(ours_only.items(), key=lambda x: -x[1]):
            print("  %-48s x%d  -> the original inlined this; ours did not." % (k, n))
        print("  Causes, in order of likelihood:")
        print("   1. The callee is defined out-of-line in our tree but inline in a header in the original")
        print("      (e.g. sModelMesh::sModelMesh, FUN_0050a890). Give it an inline/file-local definition.")
        print("   2. The callee body is just over the free threshold in ours (extra statement/temp): shrink it.")
        print("   3. Our caller's budget was exhausted earlier: remove an earlier inline or shrink the caller.")
    if ruler:
        print("\n--ruler: recompiling the unit to show the actual cut...")
        try:
            src = prj_source_of(prj, addr)
            print("  unit:", src)
            asm = compile_listing(prj, src)
            print("  (listing written; inspect call sites of the helper around this function)")
            print("  " + asm)
        except Exception as e:  # pylint: disable=broad-except
            print("  ruler unavailable:", e)
    return 0


def prj_source_of(prj, addr):
    for r in prj.reccmp_json():
        if int(r.get("address", "0x0"), 16) != addr:
            continue
        for block in r.get("diff", []) or []:
            slots = block[1] if isinstance(block, (list, tuple)) and len(block) > 1 else []
            for slot in slots:
                for key in ("both", "recomp"):
                    for line in slot.get(key, []) or []:
                        txt = line[1] if len(line) > 1 else ""
                        m = re.search(r"\(([\w.]+\.(?:cpp|c|h)):\d+\)", txt)
                        if m and m.group(1).endswith((".cpp", ".c")):
                            return os.path.join(prj.src, m.group(1))
    raise LookupError("no source annotation in diff")


def compile_listing(prj, src):
    work = os.path.join(prj.bdir, "scratch-inlinecheck")
    os.makedirs(work, exist_ok=True)
    obj = os.path.join(work, os.path.basename(src) + ".obj")
    argv = prj.compile_cmd(src, src, obj)
    i = next(k for k, a in enumerate(argv) if a.startswith("/Fo"))
    argv = argv[:i] + ["/FAs", "/Fa" + os.path.join(work, os.path.basename(src) + ".asm")] + argv[i:]
    subprocess.run(argv, cwd=work, capture_output=True, text=True)
    return os.path.join(work, os.path.basename(src) + ".asm")


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
