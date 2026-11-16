#!/usr/bin/env python
"""Runtime regression gate (vis1): the original game with ALL our hooks must still behave as it did.

  tools/rtgate.sh [--no-build] [--update] [--race-div] [--skip menu,visual,race]

1. tools/rt.sh build (hook DLL for this tree; object cache makes it ~1.5 min on a warm tree, skip: --no-build)
2. in parallel:
   (i)   `rt.sh scenario menu --fresh`  must PASS with a clean exit
   (ii)  `rt.sh visual menu --json`     differing pixels per shot <= baseline + slack and the set of differing
                                        draw calls (category@reference draw) a subset of the baseline's
   (iii) `rt.sh scenario race --fresh`  must PASS with a clean exit
   (iv)  with --race-div (or baseline race_first_frame set and --race-div): `rt.sh statediff race`, first
         divergence frame (race-aligned) not earlier than the baseline's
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


def scenario(name):
    """One retry: under load (other agents' games, the visual runs alongside) the real-time race scenario can miss
    its probe point (NOT-REACHED) although the same tree passes alone."""
    r = scenario_once(name)
    if not r["ok"]:
        r2 = scenario_once(name)
        r2["why"] += f" (retry; first: {r['why']})"
        r2["wall"] += r["wall"]
        r = r2 if r2["ok"] is not None or r["ok"] is None else r
    return r


def scenario_once(name):
    code, out, wall = sh(["scenario", name, "--fresh"])
    m = re.search(rf"scenario {name} \(.*?\): (\w+) (\S+); exit (\S+); coverage: (\d+)/(\d+)", out)
    if not m:
        return {"ok": None, "why": f"no scenario line (rt exit {code}): " + out.strip()[-300:], "wall": wall}
    verdict, outcome, ex, hit, tot = m.groups()
    ok = verdict == "PASS" and ex == "CLEAN"
    return {"ok": ok, "why": f"{verdict} {outcome}, exit {ex}, coverage {hit}/{tot}", "hit": int(hit), "wall": wall}


def visual_once():
    fd, path = tempfile.mkstemp(suffix=".json", prefix="rtgate-")
    os.close(fd)
    code, out, wall = sh(["visual", "menu", "--json", path])
    try:
        s = json.load(open(path))
    except (OSError, ValueError):
        s = None
    os.remove(path)
    return s, out, wall


def judge_visual(s, base):
    """-> (ok, reason). None ok = no usable verdict (harness)."""
    if s is None:
        return None, "visual menu wrote no summary"
    if s.get("verdict") != "pass":
        return False, f"test run {s.get('verdict')} {s.get('outcome')}"
    b = base.get("menu_visual", {})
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
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:
        fm = ex.submit(scenario, "menu") if "menu" not in skip else None
        fr = ex.submit(scenario, "race") if "race" not in skip else None
        fd = ex.submit(race_div) if "--race-div" in a else None
        vis = []
        if "visual" not in skip:
            for attempt in range(2):
                s, out, wall = visual_once()
                ok, why = judge_visual(s, base)
                vis.append((s, ok, why, wall))
                print(f"rtgate: visual menu #{attempt + 1}: {'ok' if ok else 'NO VERDICT' if ok is None else 'OVER BASELINE'}: "
                      f"{why} ({wall:.0f} s)", flush=True)
                if ok:
                    break
            if not any(v[1] for v in vis):
                if any(v[1] is False for v in vis):
                    fails.append("visual menu: " + next(v[2] for v in vis if v[1] is False)
                                 + (f"; run {vis[-1][0].get('run')}" if vis[-1][0] else ""))
                else:
                    harness.append("visual menu: " + vis[-1][2])
        for name, f in (("menu", fm), ("race", fr)):
            if f is None:
                continue
            r = f.result()
            print(f"rtgate: scenario {name}: {'ok' if r['ok'] else 'FAIL'}: {r['why']} ({r['wall']:.0f} s)", flush=True)
            if r["ok"] is None:
                harness.append(f"scenario {name}: {r['why']}")
            elif not r["ok"]:
                fails.append(f"scenario {name}: {r['why']}")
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
        good = next((v[0] for v in vis if v[1] is not None), None) if "visual" not in skip else None
        if good and not fails:
            draws = set()
            for v in good["draws"].values():
                draws |= set(v)
            base["menu_visual"] = {"max_pixels": max(good["pixels"].values()), "pixel_slack": 40, "draws": sorted(draws)}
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
