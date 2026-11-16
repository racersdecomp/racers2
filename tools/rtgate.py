#!/usr/bin/env python
"""Runtime regression gate (vis1): the original game with ALL our hooks must still behave as it did.

  tools/rtgate.sh [--no-build] [--update] [--race-div] [--skip menu,visual,race]

1. tools/rt.sh build (hook DLL for this tree; object cache makes it ~1.5 min on a warm tree, skip: --no-build)
2. in parallel:
   (i)   `rt.sh scenario menu --fresh`  must PASS with a clean exit
   (ii)  `rt.sh visual menu --json`     differing pixels per shot <= baseline + slack and the set of differing
                                        draw calls (category@reference draw) a subset of the baseline's
   (iii) `rt.sh scenario race --fresh`  must PASS with a clean exit
   (iii-b) `rt.sh scenario builder --fresh` (adventure character builder; bld1: crashed unnoticed once) PASS + clean
         exit, alongside the race (--skip builder)
   (iv)  with --race-div (or baseline race_first_frame set and --race-div): `rt.sh statediff race`, first
         divergence frame (race-aligned) not earlier than the baseline's
   the STANDALONE exe (build/LEGORacers2.exe, our code only, `--exe ours`; sb2), unless --skip ours:
   (v)   `rt.sh scenario menu --exe ours --fresh`   PASS + clean exit       (--skip ours-menu)
   (vi)  `rt.sh visual menu --exe ours --json`      vs baseline ours_menu_visual, same rules as (ii) (--skip ours-visual)
   (vii) `rt.sh scenario race --exe ours --fresh`   PASS + clean exit       (--skip ours-race)
   The exe is whatever tools/cmp.sh last built in this tree (ship.py builds it before the gate); the tap DLL is
   rebuilt here (`python tools/sb.py build`, a few seconds). No exe = no verdict for these three.
3. exit 0 PASS, 1 FAIL (regression), 2 harness trouble (no verdict after the retries)

The baseline is tools/rtgate_baseline.json (numbers and draw indices only, never images). --update rewrites it from
this run (do that only on a tree whose picture you have checked, and say so in the commit).
Black-start noise: the visual check relaunches a run whose scene never came up (rtvisual, 2x); on top of that a
visual result over the baseline is re-measured once (bounded: at most 2 visual runs) and only fails if BOTH exceed.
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


def sh(args, timeout=900):
    t0 = time.time()
    p = subprocess.run(RT + args, cwd=ROOT, capture_output=True, text=True, errors="replace", timeout=timeout)
    return p.returncode, p.stdout + p.stderr, time.time() - t0


def scenario(name, extra=()):
    """One retry: under load (other agents' games, the visual runs alongside) the real-time race scenario can miss
    its probe point (NOT-REACHED) although the same tree passes alone."""
    r = scenario_once(name, extra)
    if not r["ok"]:
        # (rt7) the retry of a NOT-REACHED race gets a longer timeout: under load the key clock (frames <= 50 ms) and
        # slow loading push the race start (~42 s game time) past the scenario's 70 s wall timeout (the ship of
        # c28f2b2 failed twice so; the same tree passed alone). The race state stays 2 long after (the scripted
        # player never finishes), so the probe still means "racing".
        more = ["--timeout", "150"] if "NOT-REACHED" in r["why"] and name == "race" else []
        r2 = scenario_once(name, list(extra) + more)
        r2["why"] += f" (retry; first: {r['why']})"
        r2["wall"] += r["wall"]
        r = r2 if r2["ok"] is not None or r["ok"] is None else r
    return r


def scenario_once(name, extra=()):
    code, out, wall = sh(["scenario", name, "--fresh"] + list(extra))
    m = re.search(rf"scenario {name} \(.*?\): (\w+) (\S+); exit (\S+); coverage: (\d+)/(\d+)", out)
    if not m:
        return {"ok": None, "why": f"no scenario line (rt exit {code}): " + out.strip()[-300:], "wall": wall}
    verdict, outcome, ex, hit, tot = m.groups()
    ok = verdict == "PASS" and ex == "CLEAN"
    return {"ok": ok, "why": f"{verdict} {outcome}, exit {ex}, coverage {hit}/{tot}", "hit": int(hit), "wall": wall}


def visual_once(extra=()):
    fd, path = tempfile.mkstemp(suffix=".json", prefix="rtgate-")
    os.close(fd)
    code, out, wall = sh(["visual", "menu", "--json", path] + list(extra))
    try:
        s = json.load(open(path))
    except (OSError, ValueError):
        s = None
    os.remove(path)
    return s, out, wall


def judge_visual(s, base, key="menu_visual"):
    """-> (ok, reason). None ok = no usable verdict (harness)."""
    if s is None:
        return None, "visual menu wrote no summary"
    if s.get("verdict") != "pass":
        return False, f"test run {s.get('verdict')} {s.get('outcome')}"
    b = base.get(key, {})
    lim = b.get("max_pixels", 0) + b.get("pixel_slack", 40)
    px = max(s["pixels"].values()) if s["pixels"] else None
    if px is None:
        return None, "no screenshots compared"
    draws = set()
    for v in s["draws"].values():
        draws |= set(v)
    new = sorted(draws - set(b.get("draws", [])))
    why = f"max {px} px differ (limit {lim}), {len(draws)} differing draws" + (f", NEW: {' '.join(new[:12])}" if new else "")
    return (px <= lim and not new), why


def race_div():
    code, out, wall = sh(["statediff", "race"], timeout=1200)
    m = re.search(r"FIRST DIVERGENCE \(race-aligned\): sample \d+ \(frame (\d+) / \d+\) field (\S+)", out)
    if m:
        return int(m.group(1)), m.group(2), wall
    if "SAME as zero hooks" in out:
        return 10 ** 9, "-", wall
    return None, out.strip()[-300:], wall


def visual_check(base, key, extra, label):
    """Up to two visual runs (re-measured once when over the baseline) -> (runs, fail reason, harness reason)."""
    vis = []
    for attempt in range(2):
        s, out, wall = visual_once(extra)
        ok, why = judge_visual(s, base, key)
        vis.append((s, ok, why, wall))
        print(f"rtgate: {label} #{attempt + 1}: {'ok' if ok else 'NO VERDICT' if ok is None else 'OVER BASELINE'}: "
              f"{why} ({wall:.0f} s)", flush=True)
        if ok:
            break
    fail = harness = None
    if not any(v[1] for v in vis):
        if any(v[1] is False for v in vis):
            fail = f"{label}: " + next(v[2] for v in vis if v[1] is False) + (
                f"; run {vis[-1][0].get('run')}" if vis[-1][0] else "")
        else:
            harness = f"{label}: " + vis[-1][2]
    return vis, fail, harness


def baseline_visual(vis):
    good = next((v[0] for v in vis if v[1] is not None), None)
    if not good:
        return None
    draws = set()
    for v in good["draws"].values():
        draws |= set(v)
    return {"max_pixels": max(good["pixels"].values()), "pixel_slack": 40, "draws": sorted(draws)}


OURS = ["--exe", "ours"]


def ours_ready():
    """Standalone exe present and the tap DLL / symbols rebuilt for it -> None, else the reason."""
    if not os.path.exists(os.path.join(ROOT, "build", "LEGORacers2.exe")):
        return "no build/LEGORacers2.exe (run tools/cmp.sh)"
    p = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "sb.py"), "build"], cwd=ROOT, capture_output=True,
                       text=True, errors="replace", timeout=600)
    return None if p.returncode == 0 else "sb.py build failed: " + (p.stdout + p.stderr).strip()[-300:]


def main():
    a = sys.argv[1:]
    skip = set()
    for i, x in enumerate(a):
        if x == "--skip" and i + 1 < len(a):
            skip |= set(a[i + 1].split(","))
    t0 = time.time()
    base = json.load(open(BASE)) if os.path.exists(BASE) else {}
    if "--no-build" not in a:
        code, out, wall = sh(["build"], timeout=1800)
        print(f"rtgate: hook build {wall:.0f} s", flush=True)
        if code:
            print("rtgate FAIL: hook build failed\n" + out[-1500:])
            return 1
    fails, harness = [], []
    if "ours" not in skip:
        why = ours_ready()
        if why:
            harness.append("standalone: " + why)
            skip |= {"ours", "ours-menu", "ours-visual", "ours-race"}
    with concurrent.futures.ThreadPoolExecutor(max_workers=6) as ex:
        fm = ex.submit(scenario, "menu") if "menu" not in skip else None
        fr = ex.submit(scenario, "race") if "race" not in skip else None
        fb = ex.submit(scenario, "builder") if "builder" not in skip else None  # (bld1) ~70 s: runs alongside race
        fd = ex.submit(race_div) if "--race-div" in a else None
        vis = []
        if "visual" not in skip:
            vis, fail, harm = visual_check(base, "menu_visual", (), "visual menu")
            fails += [fail] if fail else []
            harness += [harm] if harm else []

        def collect(pairs):
            for name, f in pairs:
                if f is None:
                    continue
                r = f.result()
                print(f"rtgate: scenario {name}: {'ok' if r['ok'] else 'FAIL'}: {r['why']} ({r['wall']:.0f} s)", flush=True)
                if r["ok"] is None:
                    harness.append(f"scenario {name}: {r['why']}")
                elif not r["ok"]:
                    fails.append(f"scenario {name}: {r['why']}")

        collect((("menu", fm), ("race", fr), ("builder", fb)))
        # Phase 2, the standalone exe, after the hooked runs: run alongside them, the extra launches pushed the
        # real-time hooked race past its probe point (NOT-REACHED under load; measured, sb2).
        fom = ex.submit(scenario, "menu", OURS) if not skip & {"ours", "ours-menu"} else None
        fore = ex.submit(scenario, "race", OURS) if not skip & {"ours", "ours-race"} else None
        ovis = []
        if not skip & {"ours", "ours-visual"}:
            ovis, fail, harm = visual_check(base, "ours_menu_visual", OURS, "standalone visual menu")
            fails += [fail] if fail else []
            harness += [harm] if harm else []
        collect((("menu --exe ours", fom), ("race --exe ours", fore)))
        div = None
        if fd is not None:
            div = fd.result()
            want = base.get("race_first_frame")
            print(f"rtgate: statediff race: first divergence frame {div[0]} field {div[1]} (baseline {want}; {div[2]:.0f} s)",
                  flush=True)
            if div[0] is None:
                harness.append("statediff race: no verdict")
            elif want and div[0] < want:
                fails.append(f"statediff race: first divergence frame {div[0]} < baseline {want}")
    if "--update" in a and not harness:
        # explicit: takes this run's numbers even when they exceed the old baseline (a scenario must still pass)
        fails = [f for f in fails if f.startswith("scenario")]
        for key, v in (("menu_visual", vis), ("ours_menu_visual", ovis)):
            b = baseline_visual(v) if v and not fails else None
            if b:
                base[key] = b
        if div and div[0]:
            base["race_first_frame"] = div[0]
        base["updated"] = time.strftime("%Y-%m-%d %H:%M")
        json.dump(base, open(BASE, "w"), indent=1, sort_keys=True)
        open(BASE, "a").write("\n")
        print(f"rtgate: baseline updated: {BASE}")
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
