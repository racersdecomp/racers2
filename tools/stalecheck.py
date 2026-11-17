"""Staleness check for the pair build/reccmp.json + build/LEGORacers2.exe (+ .map).

Why: reccmp.json is written by the summary reccmp AFTER the link. A build that finishes while a gate runs (or an exe
relinked after the json was written) leaves a json that describes another link than the exe; tools that pair them
then use wrong addresses (tm1, 2026-11-17: the standalone tap DLL patched code 0x10 off and crashed the game).

Cheap checks (a few ms to ~1 s): (1) reccmp.json older than the exe (more than 1 s), or missing; (2) a handful of
spot-checked entries (evenly spread, default 16): the json's recomp address must be a symbol start in the .map and
that symbol must carry the entry's own name (e.g. cTimer::VTable0x00 -> ?VTable0x00@cTimer@@...). Any disagreement
means the json belongs to another link.

  from stalecheck import check, warn, require       # all take an optional build dir (default: $LR2_BUILD or build)
    problems = check()          -> list of strings, empty = consistent
    warn(tool)                  -> prints a loud warning when stale, returns the list
    require(tool)               -> prints 'stale reccmp.json: rerun tools/cmp.sh' + the reasons and exits 2 when stale
  python tools/stalecheck.py [--build DIR]           exit 0 consistent, 1 stale, 2 nothing to check
"""

import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_PAT = re.compile(r"^\s*0001:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+f?\s*i?\s*(\S+)?")


def _default_build():
    return os.path.join(ROOT, os.environ.get("LR2_BUILD", "build"))


def _map_names(path):
    names = {}
    with open(path, errors="replace") as f:
        for line in f:
            m = _PAT.match(line)
            if m:
                names.setdefault(int(m.group(2), 16), m.group(1))
    return names


def _name_ok(rname, mname):
    """Does the .map symbol belong to the reccmp name? Only judged when the reccmp name looks like Class::Member or
    FUN_xxxxxxxx; anything else (CRT initialisers, library entries, templates) is judged by address alone."""
    last = rname.split("::")[-1]
    if re.fullmatch(r"[A-Za-z_]\w*", last):
        return last in mname
    return True


def check(build=None, sample=16, rj=None):
    build = build or _default_build()
    exe = os.path.join(build, "LEGORacers2.exe")
    rj = rj or os.path.join(build, "reccmp.json")
    mp = os.path.join(build, "LEGORacers2.map")
    if not os.path.exists(exe):
        return []  # nothing to pair
    if not os.path.exists(rj):
        return ["%s is missing (the last link has no reccmp run)" % rj]
    problems = []
    if os.path.getmtime(rj) < os.path.getmtime(exe) - 1:
        problems.append("reccmp.json (%s) is older than LEGORacers2.exe (%s): a build finished after the last reccmp run"
                        % (_t(rj), _t(exe)))
    if os.path.exists(mp):
        try:
            names = _map_names(mp)
            data = [e for e in json.load(open(rj))["data"] if e.get("recomp") and e.get("type") == 1]
        except Exception as ex:  # truncated / half-written json
            return problems + ["reccmp.json unreadable (%s)" % ex]
        if data and names:
            step = max(1, len(data) // sample)
            bad, nm = [], 0
            for e in data[step // 2::step][:sample]:
                a = int(e["recomp"], 16)
                m = names.get(a)
                if m is None:
                    bad.append("%s: json says %#x, not a symbol start in the .map" % (e["name"], a))
                elif not _name_ok(e["name"], m):
                    # identical functions are folded by the linker (the .map shows one alias): ~0.4% of entries
                    # legitimately disagree by name, so names only count when a quarter of the sample does
                    nm += 1
                    bad.append("%s: json says %#x, the .map has %s there" % (e["name"], a, m))
            if bad and (nm * 4 >= sample or any("not a symbol start" in b for b in bad)):
                problems.append("reccmp.json disagrees with the .map for %d of the spot-checked symbols (%s)"
                                % (len(bad), "; ".join(bad[:3])))
    return problems


def _t(p):
    import time
    return time.strftime("%H:%M:%S", time.localtime(os.path.getmtime(p)))


def warn(tool="tool", build=None, rj=None):
    p = check(build, rj=rj)
    if p:
        print("%s: WARNING stale reccmp.json (verdicts may describe another build): rerun tools/cmp.sh" % tool,
              file=sys.stderr)
        for x in p:
            print("%s:   - %s" % (tool, x), file=sys.stderr)
    return p


def require(tool="tool", build=None, rj=None):
    p = check(build, rj=rj)
    if p:
        print("%s: stale reccmp.json: rerun tools/cmp.sh (no verdict produced)" % tool)
        for x in p:
            print("%s:   - %s" % (tool, x))
        sys.exit(2)


if __name__ == "__main__":
    b = sys.argv[sys.argv.index("--build") + 1] if "--build" in sys.argv else None
    if not os.path.exists(os.path.join(b or _default_build(), "LEGORacers2.exe")):
        print("stalecheck: no exe to check")
        sys.exit(2)
    pr = check(b)
    if pr:
        print("stalecheck: STALE reccmp.json: rerun tools/cmp.sh")
        for x in pr:
            print("  - " + x)
        sys.exit(1)
    print("stalecheck: reccmp.json, .map and exe agree")
