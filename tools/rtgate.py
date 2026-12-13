#!/usr/bin/env python
"""Runtime regression gate (vis1; restructured by perfA): the original game with ALL our hooks, and our standalone exe,
must still behave as the original does.

  tools/rtgate.sh [--no-build] [--update] [--ship] [--refresh-ref] [--skip menu,race,builder,ours,ours-menu,ours-race]
                  [--race-div]   (only the hooked race and its divergence check: skips menu, builder, adventure, ours)
                  [--headless (default) | --real-display]

(nd1) Display: by default every launch runs HEADLESS (null Direct3D 8, hook/nulld3d8.cpp; env RT_HEADLESS): no display
needed; the menu checks then judge the draw-call trace only. --real-display (or RT_HEADLESS=0) uses the real device and
also compares screenshot pixels - that needs the display awake. Without $LR2_SHARED/build-hook/d3d8_capture.txt
(`tools/rt.sh d3dcapture`, display awake) the gate falls back to the real display.

1. tools/rt.sh build (hook DLL for this tree; skip: --no-build)
2. in parallel, every launch on the deterministic fixed-step clock (`--fixed-step 33333`: 30 game frames per second,
   the run ends at a FRAME COUNT, so a busy machine makes a run slower but never cuts it short; references are the
   zero-hook original, cached machine-wide - see notes/tooling.md "Launch cost"):
   (i)   menu:    `visual menu --close --json`  (all hooks) PASS + clean exit; differing pixels per shot <= baseline +
                  slack and the differing draw calls (category@reference draw) a subset of baseline menu_visual
   (ii)  race:    `statediff race --close --json` (all hooks): one traced launch is both the race scenario (PASS =
                  racing at the end, clean exit) and the behaviour check: the race-aligned first divergence from the
                  zero-hook reference must not be earlier than baseline race_first_frame (10**9 = none allowed)
   (iii) builder: `scenario builder --fresh` (adventure character builder; bld1) PASS + clean exit
   (iii') adventure saves: bossmars, bossarctic, bossdino, bosscc, bonus (bug3), same rule; --skip adventure
   the STANDALONE exe ($LR2_BUILD or build/, LEGORacers2.exe, `--exe ours`; sb2), unless --skip ours:
   (iv)  ours-menu: `visual menu --exe ours --close --json` vs baseline ours_menu_visual, rules as (i)
   (v)   ours-race: `statediff race --exe ours --close --json` vs baseline ours_race_first_frame, rules as (ii)
         (the standalone exe reads our own data: the 3-row AI tuning table bug of rt7 showed only here)
   The exe must be this tree's build (rep8: tools/exefresh.py compares build/srcsnap with src/; a stale exe is
   rebuilt with tools/cmp.sh first, or refused with --no-build = no verdict for these); the tap DLL is
   rebuilt here (`python tools/sb.py build`, a few seconds). No exe = no verdict for these.
3. --ship (tools/ship.py passes it) adds the paths a player uses, on the real clock:
   (vi)  `scenario race --fresh` (real time; a NOT-REACHED run is retried once with --timeout 150)
   and re-checks the cached race reference with one fresh zero-hook launch (statediff --verify-ref).
4. exit 0 PASS, 1 FAIL (regression), 2 harness trouble (no verdict after one retry)

The baseline is tools/rtgate_baseline.json (numbers and draw indices only, never images). --update rewrites it from
this run (do that only on a tree whose picture you have checked, and say so in the commit). Fixed-step runs are
deterministic, so a result over the baseline is not re-measured; only a run without a verdict (TOO-SLOW, harness
trouble) is retried once.
"""
import concurrent.futures
import json
import os
import re
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = os.path.join(ROOT, "tools", "rtgate_baseline.json")
RT = ["bash", os.path.join(ROOT, "tools", "rt.sh")]
FIXED = ["--fixed-step", "33333"]
OURS = ["--exe", "ours"]
NO_DIVERGENCE = 10 ** 9
# (bug3) adventure-save scenarios, fixed step, PASS + clean exit (3/3 stable 2026-11-22 with cBonusVortex::Render
# hooked; bonus is the only one that runs it). --skip adventure leaves them out.
ADVENTURE = ("bossmars", "bossarctic", "bossdino", "bosscc", "bonus")
# race window of the gate: frames 0..3600 = race seconds 0..80 (the race starts at frame ~1200). rt7's two race bugs
# diverged at frames 2565 (0x456a00 brake bit) and ~1202-1248 (standalone AI tuning table); `statediff race` alone
# compares to frame 6000.
RACE_FRAMES = 3600
# (nd1) the gate runs headless (null Direct3D 8: no display needed, ~3-4x less wall) unless --real-display /
# RT_HEADLESS=0. Validated 2026-11-17 (notes/workers/nd1.md): every check's state and draw traces byte/field-identical
# to the real device, known-bad brake bit and overlay colour still FAIL identically. Pixels need --real-display.
DEFAULT_HEADLESS = "1"


def sh(args, timeout=1800):
    t0 = time.time()
    p = subprocess.run(RT + args, cwd=ROOT, capture_output=True, text=True, errors="replace", timeout=timeout)
    return p.returncode, p.stdout + p.stderr, time.time() - t0


def _json_run(args, timeout=1800):
    fd, path = tempfile.mkstemp(suffix=".json", prefix="rtgate-")
    os.close(fd)
    code, out, wall = sh(args + ["--json", path], timeout)
    try:
        s = json.load(open(path))
    except (OSError, ValueError):
        s = None
    os.remove(path)
    return s, out, wall


def once_more(check):
    """Run check() -> (ok, why, wall, data); a result without a verdict (ok None) is retried once."""
    r = check()
    if r[0] is None:
        r2 = check()
        r = (r2[0], f"{r2[1]} (retry; first: {r[1]})", r[2] + r2[2], r2[3])
    return r


# ---------------------------------------------------------------- checks
def scenario_check(name, extra=()):
    code, out, wall = sh(["scenario", name, "--fresh"] + list(extra))
    m = re.search(rf"scenario {name} \(.*?\): (\w+) (\S+); exit (\S+); coverage: (\d+)/(\d+)", out)
    if not m:
        return None, f"no scenario line (rt exit {code}): " + out.strip()[-300:], wall, None
    verdict, outcome, ex, hit, tot = m.groups()
    if verdict == "ERROR":
        return None, f"{verdict} {outcome}", wall, None
    ok = verdict == "PASS" and ex == "CLEAN"
    return ok, f"{verdict} {outcome}, exit {ex}, coverage {hit}/{tot}", wall, None


def realtime_race():
    """(ship) the real-clock race; under load the key clock and loading can push the race start past the 70 s
    timeout (NOT-REACHED): retried once with --timeout 150 (rt7)."""
    r = scenario_check("race")
    if not r[0]:
        more = ["--timeout", "150"] if "NOT-REACHED" in r[1] else []
        r2 = scenario_check("race", more)
        r = (r2[0] if r2[0] is not None or r[0] is None else r[0], f"{r2[1]} (retry; first: {r[1]})", r[2] + r2[2], None)
    return r


def judge_visual(s, base, key):
    """-> (ok, reason). None ok = no usable verdict (harness)."""
    if s is None:
        return None, "visual menu wrote no summary"
    if s.get("verdict") == "error":
        return None, f"test run {s.get('verdict')} {s.get('outcome')}"
    if s.get("verdict") != "pass":
        return False, f"test run {s.get('verdict')} {s.get('outcome')}"
    if s.get("exit") not in (None, "-", "CLEAN"):
        return False, f"exit {s.get('exit')} (normal close at the end)"
    b = base.get(key, {})
    lim = b.get("max_pixels", 0) + b.get("pixel_slack", 40)
    px = max(s["pixels"].values()) if s["pixels"] else None
    if px is None and not headless():
        return None, "no screenshots compared"
    draws = set()
    for v in s["draws"].values():
        draws |= set(v)
    new = sorted(draws - set(b.get("draws", [])))
    if px is None and (not s["draws"] or (s.get("differs") and not draws)):
        # (nd1) headless has only the trace: no trace compared (or a time point without a test trace, which rtvisual
        # flags as different without listing a draw) is no verdict, never a pass
        return None, "headless: no draw-call trace compared (or a test trace missing)"
    if px is None:  # (nd1) headless: draw-call trace only
        why = f"headless (pixels not checked), {len(draws)} differing draws" + (f", NEW: {' '.join(new[:12])}" if new else "")
        return not new, why
    why = f"max {px} px differ (limit {lim}), {len(draws)} differing draws" + (f", NEW: {' '.join(new[:12])}" if new else "")
    return (px <= lim and not new), why


def headless():
    return os.environ.get("RT_HEADLESS", "0") == "1"


def visual_check(base, key, extra):
    def one():
        s, out, wall = _json_run(["visual", "menu", "--close"] + FIXED + list(extra))
        ok, why = judge_visual(s, base, key)
        if s is None:
            why += ": " + out.strip()[-300:]
        return ok, why + (f"; run {s.get('run')}" if s and not ok else ""), wall, s
    return once_more(one)


def race_check(base, key, extra, ship=False):
    def one():
        s, out, wall = _json_run(["statediff", "race", "--fresh", "--close", "--frames", str(RACE_FRAMES)] + FIXED + list(extra)
                                 + (["--verify-ref"] if ship else []))
        if s is None:
            return None, "statediff wrote no summary: " + out.strip()[-400:], wall, None
        want = base.get(key, NO_DIVERGENCE)  # a missing key must not switch the check off
        why = (f"{s.get('verdict', '?').upper()} {s.get('outcome')}, exit {s.get('exit')}, "
               + ("no divergence" if s.get("first_frame") == NO_DIVERGENCE else
                  f"first divergence frame {s.get('first_frame')} field {s.get('field')}")
               + f" over {s.get('samples')} race samples (baseline {want})")
        if s.get("ref_problem"):
            return None, "reference: " + s["ref_problem"], wall, s
        if s.get("verdict") == "error" or s.get("first_frame") is None:
            return None, why, wall, s
        ok = s.get("verdict") == "pass" and s.get("exit") == "CLEAN" and (want is None or s["first_frame"] >= want)
        return ok, why + (f"; trace {s.get('trace')}" if not ok else ""), wall, s
    return once_more(one)


def exe_for_tree(no_build):
    """(rep8) The standalone checks run <build>/LEGORacers2.exe; rep7 got two false FAILs because that was the exe of an
    earlier variant build, not of the tree under test. tools/exefresh.py compares the build's source snapshot with the
    live tree; a stale exe is rebuilt with tools/cmp.sh (--no-build: refused) -> None when fresh, else the reason."""
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import exefresh
    why = exefresh.stale()
    if not why:
        return None
    first = "; ".join(why[:3]) + (f" (+{len(why) - 3} more)" if len(why) > 3 else "")
    if no_build:
        return f"exe is not this tree's build ({first}); rerun tools/cmp.sh or drop --no-build"
    print(f"rtgate: exe is not this tree's build ({first}): rebuilding with tools/cmp.sh", flush=True)
    t0 = time.time()
    p = subprocess.run(["bash", os.path.join(ROOT, "tools", "cmp.sh")], cwd=ROOT, capture_output=True, text=True,
                       errors="replace", timeout=3600)
    print(f"rtgate: cmp.sh {time.time() - t0:.0f} s (exit {p.returncode})", flush=True)
    why = exefresh.stale()
    if p.returncode or why:
        return "rebuild did not produce this tree's exe: " + ("; ".join(why[:3]) or (p.stdout + p.stderr).strip()[-300:])
    return None


def ours_ready():
    """Standalone exe present and the tap DLL / symbols rebuilt for it -> None, else the reason."""
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import builddir  # $LR2_BUILD (a name under the worktree root) or build/, like cmp.sh and sb.py
    bn = builddir.name()
    if not os.path.exists(os.path.join(builddir.default(), "LEGORacers2.exe")):
        return "no %s/LEGORacers2.exe (run tools/cmp.sh)" % bn
    p = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "sb.py"), "build"], cwd=ROOT, capture_output=True,
                       text=True, errors="replace", timeout=600)
    return None if p.returncode == 0 else "sb.py build failed: " + (p.stdout + p.stderr).strip()[-300:]


def baseline_visual(s):
    if not s:
        return None
    draws = set()
    for v in s["draws"].values():
        draws |= set(v)
    return {"max_pixels": max(s["pixels"].values()), "pixel_slack": 40, "draws": sorted(draws)}


# ---------------------------------------------------------------- perf summary
def perf_summary(path):
    """(perfA) launches of this gate (rt.py writes one line each to $LR2_RT_PERFLOG): count, cache hits, CPU-budget /
    slot waits, run wall, game CPU, frames - per launch tag."""
    try:
        rows = [json.loads(l) for l in open(path) if l.strip()]
    except OSError:
        return
    if not rows:
        return
    g = {}
    for r in rows:
        k = f"{r['tag']}{' ours' if r.get('exe') == 'ours' else ''}"
        e = g.setdefault(k, {"n": 0, "cached": 0, "wait": 0.0, "slot": 0.0, "run": 0.0, "cpu": 0.0, "lcpu": 0.0,
                             "frames": 0})
        if r.get("cached"):
            e["cached"] += 1
            continue
        e["n"] += 1
        e["wait"] += r.get("wait_s") or 0
        e["slot"] += (r.get("slotwait_ms") or 0) / 1000
        e["run"] += r.get("run_s") or 0
        e["cpu"] += (r.get("cpu_ms") or 0) / 1000
        e["lcpu"] += (r.get("launcher_cpu_ms") or 0) / 1000
        e["frames"] += r.get("frames") or 0
    print("rtgate: launches (tag: launched / cache hits; cpu-budget wait, slot wait, launcher wall, game CPU-s, "
          "launcher CPU-s, frames):")
    tot = {"n": 0, "cached": 0, "wait": 0.0, "run": 0.0, "cpu": 0.0, "lcpu": 0.0}
    for k, e in sorted(g.items()):
        print(f"  {k:18} {e['n']} / {e['cached']}; wait {e['wait']:.0f} s, slot {e['slot']:.0f} s, run {e['run']:.0f} s, "
              f"cpu {e['cpu']:.0f} s, launcher {e['lcpu']:.1f} s, frames {e['frames']}")
        for t in tot:
            tot[t] += e[t]
    print(f"  {'TOTAL':18} {tot['n']} / {tot['cached']}; wait {tot['wait']:.0f} s, run {tot['run']:.0f} s, "
          f"game CPU {tot['cpu']:.0f} s, launcher CPU {tot['lcpu']:.1f} s", flush=True)


def main():
    a = sys.argv[1:]
    if not os.environ.get("LR2_RT_PERFLOG"):
        fd, plog = tempfile.mkstemp(suffix=".jsonl", prefix="rtgate-perf-")
        os.close(fd)
        os.environ["LR2_RT_PERFLOG"] = plog
    if "--refresh-ref" in a:
        os.environ["RT_REFRESH_REF"] = "1"
    # (nd1) display mode for every launch of the gate (rt.py reads RT_HEADLESS): --headless = null Direct3D 8 (no display
    # needed; draw traces + state traces, no pixels), --real-display = the real device (pixels checked too)
    if "--headless" in a:
        os.environ["RT_HEADLESS"] = "1"
    elif "--real-display" in a:
        os.environ["RT_HEADLESS"] = "0"
    else:
        os.environ.setdefault("RT_HEADLESS", DEFAULT_HEADLESS)
        cap = os.path.join(os.environ.get("LR2_SHARED") or ROOT, "build-hook", "d3d8_capture.txt")
        if headless() and not os.path.exists(cap):
            print(f"rtgate: no {cap} (tools/rt.sh d3dcapture, display awake): falling back to the real display",
                  flush=True)
            os.environ["RT_HEADLESS"] = "0"
    print(f"rtgate: display mode {'headless (null Direct3D 8; pixels not checked)' if headless() else 'real display'}",
          flush=True)
    try:
        return gate(a)
    except BaseException:
        perf_summary(os.environ["LR2_RT_PERFLOG"])
        raise


def gate(a):
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import stalecheck
    skip = set()
    for i, x in enumerate(a):
        if x == "--skip" and i + 1 < len(a):
            skip |= set(a[i + 1].split(","))
    if "--race-div" in a:   # (sco13) the physics / collision check of an accept-drops change
        skip |= {"menu", "builder", "adventure", "ours"}
    stale_exe = None
    if "ours" not in skip and not skip >= {"ours-menu", "ours-race"}:
        stale_exe = exe_for_tree("--no-build" in a)  # (rep8) the standalone exe must be THIS tree's build
        if stale_exe:
            print("rtgate: standalone checks skipped: " + stale_exe, flush=True)
            skip |= {"ours", "ours-menu", "ours-race"}
    stalecheck.require("rtgate")  # exit 2 (no verdict): reccmp.json from another link than the exe
    if "visual" in skip:  # old name of the hooked menu check
        skip.add("menu")
    ship = "--ship" in a
    t0 = time.time()
    base = json.load(open(BASE)) if os.path.exists(BASE) else {}
    if "--no-build" not in a:
        code, out, wall = sh(["build"], timeout=1800)
        print(f"rtgate: hook build {wall:.0f} s", flush=True)
        if code:
            print("rtgate FAIL: hook build failed\n" + out[-1500:])
            return 1
    fails, harness = [], []
    if stale_exe:
        harness.append("standalone: " + stale_exe)
    if "ours" not in skip:
        why = ours_ready()
        if why:
            harness.append("standalone: " + why)
            skip |= {"ours", "ours-menu", "ours-race"}
    checks = []  # (label, kind, baseline key, future)
    with concurrent.futures.ThreadPoolExecutor(max_workers=6) as ex:
        if "menu" not in skip:
            checks.append(("visual menu", "visual", "menu_visual", ex.submit(visual_check, base, "menu_visual", ())))
        if "race" not in skip:
            checks.append(("race", "race", "race_first_frame",
                           ex.submit(race_check, base, "race_first_frame", (), ship)))
        if "builder" not in skip:
            checks.append(("builder", "scenario", None, ex.submit(once_more, lambda: scenario_check("builder", FIXED))))
        if "adventure" not in skip:
            for sc in ADVENTURE:
                checks.append((sc, "scenario", None, ex.submit(once_more, lambda sc=sc: scenario_check(sc, FIXED))))
        if not skip & {"ours", "ours-menu"}:
            checks.append(("standalone visual menu", "visual", "ours_menu_visual",
                           ex.submit(visual_check, base, "ours_menu_visual", OURS)))
        if not skip & {"ours", "ours-race"}:
            checks.append(("standalone race", "race", "ours_race_first_frame",
                           ex.submit(race_check, base, "ours_race_first_frame", OURS)))
        if ship and "race" not in skip:
            checks.append(("race (real time)", "scenario", None, ex.submit(realtime_race)))
        results = {}
        for label, kind, key, f in checks:
            ok, why, wall, data = f.result()
            results[label] = (kind, key, ok, data)
            print(f"rtgate: {label}: {'ok' if ok else 'NO VERDICT' if ok is None else 'FAIL'}: {why} ({wall:.0f} s)",
                  flush=True)
            if ok is None:
                harness.append(f"{label}: {why}")
            elif not ok:
                fails.append(f"{label}: {why}")
    if "--update" in a and not harness:
        # explicit: takes this run's numbers even when they exceed the old baseline (runs must still pass + exit clean)
        for label, (kind, key, ok, data) in results.items():
            if not key or not data:
                continue
            if data.get("exit") not in (None, "-", "CLEAN"):
                continue
            if kind == "visual" and headless():  # (nd1) no pixel numbers headless: keep the real-display baseline
                print(f"rtgate: {label}: baseline kept (headless run has no pixel numbers; update with --real-display)")
                continue
            if kind == "visual" and data.get("verdict") == "pass":
                base[key] = baseline_visual(data)
                fails = [f for f in fails if not f.startswith(label + ":")]
            elif kind == "race" and data.get("verdict") == "pass" and data.get("first_frame") is not None:
                base[key] = data["first_frame"]
                fails = [f for f in fails if not f.startswith(label + ":")]
        base["updated"] = time.strftime("%Y-%m-%d %H:%M") + " (fixed-step 33333 gate)"
        json.dump(base, open(BASE, "w"), indent=1, sort_keys=True)
        open(BASE, "a").write("\n")
        print(f"rtgate: baseline updated: {BASE}")
    perf_summary(os.environ["LR2_RT_PERFLOG"])  # before the verdict: ship.py shows the last 8 lines
    wall = time.time() - t0
    if fails:
        print(f"rtgate FAIL ({wall:.0f} s):\n" + "\n".join("  - " + f for f in fails + harness))
        return 1
    if harness:
        print(f"rtgate NO VERDICT ({wall:.0f} s):\n" + "\n".join("  - " + f for f in harness))
        return 2
    print(f"rtgate PASS ({wall:.0f} s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
