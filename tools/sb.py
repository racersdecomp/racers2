"""Standalone build runtime: run OUR exe (build/LEGORacers2.exe from tools/cmp.sh) with the original nowhere in
the process. See notes/tooling.md "Standalone build".

  python tools/sb.py build                 build-sb/: lr2tap.dll (hook/hookmain.cpp with LR2_TAPONLY: taps only,
                                           no game code) + lr2launch.exe + lr2tap.syms (our addresses of the
                                           address-based taps, from build/reccmp.json / the .map)
  python tools/sb.py run [--timeout N] [--keys K] [--fast] [--fixed-step US] [--shots S] [--nodll] [--args "..."]
                                           one launch of our exe: cwd = the install dir (the game finds its data
                                           relative to cwd), lr2tap.dll injected at the entry point (crash logger,
                                           message boxes answered, scripted input, clock, screenshots)
  python tools/sb.py addr 0x...            owner of an address of our exe (function, unit, original address)
  python tools/sb.py inventory             static gaps of the standalone exe (stubs reachable, vtable slots,
                                           CRT initialiser tables, imports, header, resources)

The differential checks (statediff / visual against the zero-hook original) are `rt.sh ... --exe ours`
(tools/rt.py; this module provides OursSyms and the launch environment)."""

import argparse
import bisect as bs
import json
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SHARED = Path(os.environ.get("LR2_SHARED") or ROOT)
BUILD = ROOT / os.environ.get("LR2_BUILD", "build")
SBDIR = ROOT / "build-sb"
EXE = BUILD / "LEGORacers2.exe"
MAP = BUILD / "LEGORacers2.map"
INSTALL = Path(os.environ.get("LR2_INSTALL_DIR", r"C:\Program Files (x86)\LEGO Media\LEGO Racers 2"))
DX8 = SHARED / "tools" / "dx8sdk"

# original address -> tap key (hookmain.cpp ApplyTap)
TAP_ORIG = {0x4ab310: "debugwrite", 0x499500: "movieplay", 0x4b2b90: "tscpush", 0x4b2bc0: "tscpop",
            0x4b2c00: "tscread"}


def die(msg, code=2):
    print(f"sb: {msg}")
    sys.exit(code)


class OursSyms:
    """Address -> owner for OUR exe: .map publics + reccmp.json (our address -> original address, stub flag)."""

    def __init__(self, build=BUILD):
        mp = build / "LEGORacers2.map"
        if not mp.exists():
            die(f"no {mp}: run tools/cmp.sh first")
        self.map = []
        pat = re.compile(r"^\s*0001:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+f?\s*i?\s*(\S+)?")
        for line in mp.read_text(errors="replace").splitlines():
            m = pat.match(line)
            if m:
                self.map.append((int(m.group(2), 16), m.group(1), m.group(3) or ""))
        self.map.sort()
        self.starts = [m[0] for m in self.map]
        self.by_name = {}
        for a, n, o in self.map:
            self.by_name.setdefault(n, a)
        self.orig_of = {}  # our address -> (orig address, name, matching)
        self.ours_of = {}  # orig address -> our address
        rj = build / "reccmp.json"
        if rj.exists():
            for e in json.loads(rj.read_text())["data"]:
                if e.get("recomp") and e.get("type") == 1:
                    o, u = int(e["address"], 16), int(e["recomp"], 16)
                    self.orig_of[u] = (o, e["name"], e.get("matching"), bool(e.get("stub")))
                    self.ours_of[o] = u
        self.stamp = f"{EXE.stat().st_mtime:.0f}" if EXE.exists() else "?"
        self._img = None

    def owner(self, a, base=0):
        if base and base <= a < base + 0x100000:
            return f"{a:#x} (lr2tap.dll)"
        if not (0x401000 <= a < 0x548000):
            return f"{a:#x} (outside our exe)"
        i = bs.bisect_right(self.starts, a) - 1
        if i < 0:
            return f"{a:#x} (our exe, no symbol)"
        s, n, obj = self.map[i]
        o = self.orig_of.get(s)
        tail = f", orig {o[0]:#x}" + (" STUB" if o[3] else "") if o else ""
        return f"OURS {n} ({obj}{tail}) +{a - s:#x}"

    def code_bytes(self, a, base=0, n=8):
        if self._img is None:
            import pefile
            pe = pefile.PE(str(EXE), fast_load=True)
            self._img = bytes(pe.get_memory_mapped_image())
        off = a - 0x400000
        return self._img[off - n:off] if n <= off <= len(self._img) else b""

    def is_return(self, a, base=0):
        b = self.code_bytes(a, base)
        if len(b) < 8:
            return False
        if b[-5] == 0xE8:
            return True
        for k in (2, 3, 6, 7):
            if b[-k] == 0xFF and (b[-k + 1] & 0x38) == 0x10:
                return True
        return False


class DataMap:
    """Original data address -> our address: GLOBAL annotations (src/) paired by variable name with the .map's
    data publics; an address inside a global maps to the same offset in ours (game manager members, statics)."""

    ANN = re.compile(r"//\s*GLOBAL:\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)")
    NAME = re.compile(r"(?:^|[\s\*&])(\w+)\s*(?:\[[^\]]*\]\s*)*(?:=|;|\()")

    def __init__(self, build=BUILD):
        pub = {}
        pat = re.compile(r"^\s*000[23]:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})")
        for line in (build / "LEGORacers2.map").read_text(errors="replace").splitlines():
            m = pat.match(line)
            if m:
                s = m.group(1)
                n = s[1:].split("@", 1)[0] if s.startswith("?") else s.lstrip("_")
                pub.setdefault(n, int(m.group(2), 16))
        self.pairs = []
        for f in sorted(list((ROOT / "src").rglob("*.cpp")) + list((ROOT / "src").rglob("*.h"))):
            lines = f.read_text(errors="replace").splitlines()
            for i, l in enumerate(lines):
                m = self.ANN.search(l)
                if not m:
                    continue
                for nxt in lines[i + 1:i + 4]:
                    t = nxt.strip()
                    if not t or t.startswith("//"):
                        continue
                    nm = self.NAME.search(t.split("//")[0])
                    if nm and nm.group(1) in pub:
                        self.pairs.append((int(m.group(1), 16), pub[nm.group(1)], nm.group(1)))
                    break
        # Function-local statics have no GLOBAL annotation (rule D8): take reccmp's static pairs (tools/staticpairs.py
        # writes them next to reccmp.json), e.g. GetRandomWrapper's pRandomWrap at 0x679e94 (op294).
        known = {p[0] for p in self.pairs}
        sp = build / "staticpairs.txt"
        if sp.exists():
            for line in sp.read_text(errors="replace").splitlines():
                p = line.split()
                if len(p) == 3 and p[2] == "static" and int(p[0], 16) not in known:
                    self.pairs.append((int(p[0], 16), int(p[1], 16), "s_" + p[0]))
        self.pairs.sort()
        self.starts = [p[0] for p in self.pairs]
        self.ourstarts = sorted(p[1] for p in self.pairs)

    def ours(self, a, maxoff=0x40000):
        i = bs.bisect_right(self.starts, a) - 1
        if i < 0 or a - self.pairs[i][0] > maxoff:
            return None
        o, u, n = self.pairs[i]
        return u + (a - o)

    def translate_expr(self, expr):
        """Probe / trace expression "A>OFF>OFF" (or "A;B"): the head addresses become ours."""
        out = []
        for part in expr.split(";"):
            head, *rest = part.split(">")
            u = self.ours(int(head, 16))
            if u is None:
                raise ValueError(f"no counterpart for {head} in our exe")
            out.append(">".join([f"{u:#x}"] + rest))
        return ";".join(out)


def _map_addr(syms, name):
    """Linker address of a reccmp name ("cTimer::VTable0x00" -> map symbol "?VTable0x00@cTimer@@..."), else None."""
    prefix = "?" + "@".join(reversed(name.split("::"))) + "@@"
    hits = {a for n, a in syms.by_name.items() if n.startswith(prefix)}
    return hits.pop() if len(hits) == 1 else None


def tap_syms(syms):
    # The taps WRITE a jmp at these addresses, so a wrong one corrupts our code: tm1 (2026-11-17) traced b150's
    # "standalone exe crashes in cTimer::VTable0x00 at frame 4" to lr2tap.syms 0x10 below the exe's real cTimer
    # functions (reccmp.json from another build than the exe). The pop jmp then landed inside the push and turned
    # its last store into a write through ebp*8. Take the address from the .map (written by the same link as the
    # exe); a reccmp.json address that disagrees is reported and not used.
    lines = []
    sys.path.insert(0, str(ROOT / "tools"))
    import stalecheck
    stalecheck.warn("sb", str(BUILD))  # tap addresses come from the .map either way; the rest of reccmp.json is suspect
    for o, k in TAP_ORIG.items():
        u = syms.ours_of.get(o)
        name = syms.orig_of.get(u, (None, None))[1] if u else None
        m = _map_addr(syms, name) if name else None
        if u and m and m != u:
            print(f"sb: WARNING {k}: reccmp.json says {u:#x}, the .map says {m:#x} for {name}; using the .map")
            u = m
        elif u and name and m is None and not any(a == u for a, _, _ in syms.map):
            print(f"sb: WARNING {k}: {u:#x} ({name}) is not a function start in the .map; tap left off")
            u = None
        if u:
            lines.append(f"{k} {u:08x}")
    a = syms.by_name.get("__amsg_exit")
    if a:
        lines.append(f"amsgexit {a:08x}")
    return "\n".join(lines) + "\n"


def cl_env():
    env = dict(os.environ)
    vc = SHARED / "tools" / ("msvc600-sp5" if (SHARED / "tools" / "msvc600-sp5").exists() else "msvc600")
    env["PATH"] = str(vc / "VC98" / "Bin") + os.pathsep + str(vc / "VC" / "Common" / "MSDev98" / "Bin") + os.pathsep + env["PATH"]
    env["INCLUDE"] = str(vc / "VC98" / "Include")
    env["LIB"] = str(vc / "VC98" / "Lib")
    return env


def cmd_build(a):
    (SBDIR / "obj").mkdir(parents=True, exist_ok=True)
    env = cl_env()
    steps = [
        ["cl", "/nologo", "/O2", "/Z7", "/W3", "/MT", "/DWIN32", "/D_WINDOWS", "/DLR2_TAPONLY", f"/I{DX8 / 'include'}",
         r"/Foobj\\", "/LD", str(ROOT / "hook" / "hookmain.cpp"), "/link", "/DEBUG", "/ENTRY:HookEntry@12", "/MAP",
         "/BASE:0x10000000", "/OUT:lr2tap.dll", "kernel32.lib", "user32.lib", "gdi32.lib", "advapi32.lib"],
        ["cl", "/nologo", "/O2", "/W3", "/MT", r"/Foobj\\", str(ROOT / "hook" / "launcher.cpp"), "/link",
         "/OUT:lr2launch.exe", "kernel32.lib", "user32.lib", "gdi32.lib"],
    ]
    for c in steps:
        p = subprocess.run(c, cwd=SBDIR, env=env, capture_output=True, text=True)
        if p.returncode != 0:
            print(p.stdout[-3000:], p.stderr[-2000:])
            die("build failed")
    syms = OursSyms()
    (SBDIR / "lr2tap.syms").write_text(tap_syms(syms))
    print(f"sb: build OK ({SBDIR}); taps:\n" + (SBDIR / "lr2tap.syms").read_text().rstrip())
    return 0


def launch_env(rd, keys=None, fast=False, fixed_step=None, shots=None, speed=None, extra=None):
    env = dict(os.environ, LR2HOOK_LOG=str(rd / "lr2tap.log"), LR2TAP_SYMS=str(SBDIR / "lr2tap.syms"))
    if keys:
        env["LR2HOOK_KEYS"] = keys
    if fast:
        env["LR2HOOK_FASTSTART"] = "1"
    if fixed_step:
        env["LR2HOOK_FIXEDSTEP"] = str(fixed_step)
    if speed:
        env["LR2HOOK_SPEED"] = str(speed)
    if shots:
        env["LR2HOOK_SHOTS"] = shots
        env["LR2HOOK_SHOTDIR"] = str(rd)
    env.update(extra or {})
    return env


def exc_from_log(log, crashed):
    out = []
    if not log.exists():
        return out
    for line in log.read_text(errors="replace").splitlines():
        t = line.split()
        if not t:
            continue
        if t[0] == "EXC":
            out.append({"code": int(t[1], 16), "eip": int(t[4], 16), "info0": int(t[6], 16), "info1": int(t[7], 16),
                        "unhandled": False, "stack": []})
        elif t[0] == "EXCREG" and out:
            for kv in t[1:]:
                k, v = kv.split("=")
                out[-1][k] = int(v, 16)
        elif t[0] == "EXCSTK" and out:
            out[-1]["stack"] = [int(x, 16) for x in t[1:]]
        elif t[0] == "CRASH" and out:
            out[-1]["unhandled"] = True
    if crashed and out and not any(e["unhandled"] for e in out):
        out[-1]["unhandled"] = True
    return out


def launch(timeout=20, keys=None, fast=False, fixed_step=None, shots=None, nodll=False, args=None, tag="sb",
           close=None, probe=None, speed=None, extra_env=None):
    sys.path.insert(0, str(ROOT / "tools"))
    import rt
    import datetime
    if not (SBDIR / "lr2launch.exe").exists():
        cmd_build(None)
    rd = SBDIR / "runs" / f"{datetime.datetime.now():%H%M%S}-{tag}-{os.getpid()}"
    rd.mkdir(parents=True, exist_ok=True)
    env = launch_env(rd, keys, fast, fixed_step, shots, speed, extra_env)
    res = rd / "result.txt"
    cmd = [str(SBDIR / "lr2launch.exe"), "--timeout", str(timeout), "--result", str(res), "--lockwait",
           str(rt.SLOT_WAIT), "--slots", str(rt.SLOTS), "--cwd", str(INSTALL), "--dll", str(SBDIR / "lr2tap.dll")]
    if probe:
        cmd += ["--probe", probe]
    if close is not None:
        cmd += ["--close", str(close)]
    if nodll:
        cmd.append("--nodll")
    cmd.append(str(EXE))
    cmd += args if args is not None else rt.GAME_ARGS
    with rt._cpu_hold():
        p = subprocess.run(cmd, env=env, capture_output=True, text=True, timeout=timeout + rt.SLOT_WAIT + 150)
    (rd / "launcher.txt").write_text(p.stdout)
    if p.returncode != 0:
        die(f"launcher failed (rc {p.returncode}): {p.stdout.strip()[-400:]}")
    r = rt.parse_result(res)
    if not r["exc"]:  # died before the launcher mapped the shared memory: the tap log has the records
        r["exc"] = exc_from_log(rd / "lr2tap.log", r["outcome"] == "CRASH")
        r["exceptions"] = len(r["exc"])
    r["verdict"] = rt.verdict(r)
    r["paths"] = {"run": str(rd), "log": str(rd / "lr2tap.log")}
    shots_found = []
    for b in sorted(rd.glob("shot-*.bmp")):
        png = b.with_suffix(".png")
        try:
            rt.bmp_to_png(b, png, scale=1)
            b.unlink()
            shots_found.append(str(png))
        except Exception:
            shots_found.append(str(b))
    if shots_found:
        r["paths"]["shots"] = shots_found
    return r


def cmd_run(a):
    sys.path.insert(0, str(ROOT / "tools"))
    import rt
    syms = OursSyms()
    r = launch(a.timeout, a.keys, a.fast, a.fixed_step, a.shots, a.nodll, a.args.split() if a.args else None,
               close=a.close)
    L = rt.describe(syms, r, top=0)
    L = [l for l in L if not l.startswith("hooks enabled")]
    log = Path(r["paths"]["log"])
    if log.exists():
        t = log.read_text(errors="replace").splitlines()
        tail = [l for l in t if l.startswith(("FATAL", "DBG", "MSGBOX", "CRTERR", "FILE", "CRASH", "EXC"))]
        L.append(f"log: {len(t)} lines; last tap lines:")
        L += ["  " + l for l in tail[-12:]]
    print("\n".join(L))
    (Path(r["paths"]["run"]) / "summary.txt").write_text("\n".join(L) + "\n")
    return 0 if r["verdict"] == "pass" else 1


def cmd_addr(a):
    syms = OursSyms()
    for x in a.addr:
        print(syms.owner(int(x, 16)))
    return 0


def main():
    p = argparse.ArgumentParser()
    sp = p.add_subparsers(dest="cmd", required=True)
    sp.add_parser("build")
    r = sp.add_parser("run")
    r.add_argument("--timeout", type=int, default=20)
    r.add_argument("--keys")
    r.add_argument("--fast", action="store_true")
    r.add_argument("--fixed-step", type=int)
    r.add_argument("--shots")
    r.add_argument("--nodll", action="store_true")
    r.add_argument("--args")
    r.add_argument("--close", type=int)
    ad = sp.add_parser("addr")
    ad.add_argument("addr", nargs="+")
    sp.add_parser("inventory")
    a = p.parse_args()
    if a.cmd == "inventory":
        import sbinv
        return sbinv.main()
    return {"build": cmd_build, "run": cmd_run, "addr": cmd_addr}[a.cmd](a)


if __name__ == "__main__":
    sys.exit(main())
