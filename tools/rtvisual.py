"""Screenshots, visual diff and visual bisect for the runtime harness (tools/rt.py; worker rt3).

lr2hook.dll taps IDirect3DDevice8::Present and writes the back buffer to <run dir>/shot-<ms>-<k>.bmp at the
requested time points (env LR2HOOK_SHOT_DIR / LR2HOOK_SHOTS / LR2HOOK_SHOT_EVERY / LR2HOOK_SHOT_BURST, see
hook/hookmain.cpp). This module converts them to PNG and compares runs (pure Python: no PIL/numpy here).

  rt.sh run --shots 20,30,45 [--shot-every N] [--burst 3:150]      screenshots of one launch
  rt.sh visual <scenario> [--shots ...] [--allow X] [--deny X] [--zero]
                                                 zero hooks (two reference runs) vs the hook set; exit 0 same, 1 diff
  rt.sh bisect --visual <scenario> [--shots ...] [--repeat K]       bisect with "image differs" as the failure

Screenshots are copyrighted game imagery: they live under build-hook/ (git-ignored) and are never committed.
"""

import concurrent.futures
import hashlib
import json
import os
import shutil
import time
import struct
import zlib
from pathlib import Path

rt = None  # tools/rt.py's module (set by rt.py: the running __main__)

TOL = 40          # per-channel difference that counts as a differing pixel
CELL = 8          # grid cell (pixels) for masks and regions
MIN_PIXELS = 40   # differing pixels (outside the unstable mask) for a shot to count as DIFFERENT
DEFAULT_BURST = "8:125"  # ~1 s of frames per time point: covers the menu highlight pulse
# time points (s) per scenario; the default is a few points before the scenario's timeout
VISUAL_SHOTS = {"boot": [6, 12, 20], "menu": [3, 6, 9], "intro": [5, 9, 13, 17]}
# Visual scenarios (args, keys, timeout, description[, options]) override/extend the rt.py ones. `menu` runs with
# LR2HOOK_FASTSTART=1 (rt2's tap: lr2hook makes the movie player 0x499500 return at once, in every run alike) and no input:
# the intro movies were the non-deterministic part (start-up load decides when ESC can skip them; with keys a
# zero-hook reference was still in intro 3 at 40 s, another stalled on a black frame after a skip). Loading still
# takes 6-20 s depending on machine load, so capture times count from the first frame with >= 50 draw calls
# (LR2HOOK_SCENE_DRAWS; the menu draws ~110, loading screens a few).
VISUAL_SCENARIOS = {
    "menu": ("/windowed", "", 32, "main menu, movies off, no input; times count from the menu's first frame",
             {"nomovies": True, "scene_draws": 50}),
    "intro": ("/windowed", "", 20, "intro movies, no input"),
}


# ---------------------------------------------------------------- images
class Img:
    """RGB image, rows top-down, 3 bytes per pixel."""

    def __init__(self, w, h, rows):
        self.w, self.h, self.rows = w, h, rows

    def px(self, x, y):
        r = self.rows[y]
        return r[x * 3], r[x * 3 + 1], r[x * 3 + 2]


def read_bmp(path):
    d = Path(path).read_bytes()
    off = struct.unpack_from("<I", d, 10)[0]
    w, h = struct.unpack_from("<ii", d, 18)
    bpp = struct.unpack_from("<H", d, 28)[0]
    if bpp != 24:
        raise ValueError(f"{path}: {bpp} bpp")
    stride = (w * 3 + 3) & ~3
    rows = []
    for y in range(abs(h)):
        sy = (abs(h) - 1 - y) if h > 0 else y
        src = d[off + sy * stride: off + sy * stride + w * 3]
        row = bytearray(w * 3)
        row[0::3], row[1::3], row[2::3] = src[2::3], src[1::3], src[0::3]
        rows.append(bytes(row))
    return Img(w, abs(h), rows)


def write_png(img, path):
    raw = b"".join(b"\0" + r for r in img.rows)

    def chunk(t, b):
        return struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b) & 0xFFFFFFFF)
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", img.w, img.h, 8, 2, 0, 0, 0))
                           + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def read_png(path):
    """8-bit RGB / RGBA PNG, any filter."""
    d = Path(path).read_bytes()
    pos, idat, w = 8, b"", 0
    while pos < len(d):
        n, t = struct.unpack_from(">I4s", d, pos)
        body = d[pos + 8: pos + 8 + n]
        if t == b"IHDR":
            w, h, depth, ctype = struct.unpack_from(">IIBB", body)
            if depth != 8 or ctype not in (2, 6):
                raise ValueError(f"{path}: unsupported PNG")
            bpp = 3 if ctype == 2 else 4
        elif t == b"IDAT":
            idat += body
        pos += 12 + n
    raw = zlib.decompress(idat)
    stride = w * bpp
    rows, prev = [], bytearray(stride)
    for y in range(h):
        f = raw[y * (stride + 1)]
        line = bytearray(raw[y * (stride + 1) + 1: (y + 1) * (stride + 1)])
        if f == 1:
            for i in range(bpp, stride):
                line[i] = (line[i] + line[i - bpp]) & 255
        elif f == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 255
        elif f == 3:
            for i in range(stride):
                line[i] = (line[i] + ((line[i - bpp] if i >= bpp else 0) + prev[i]) // 2) & 255
        elif f == 4:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                b, c = prev[i], prev[i - bpp] if i >= bpp else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prev = line
        if bpp == 4:
            rgb = bytearray(w * 3)
            rgb[0::3], rgb[1::3], rgb[2::3] = line[0::4], line[1::4], line[2::4]
            rows.append(bytes(rgb))
        else:
            rows.append(bytes(line))
    return Img(w, h, rows)


def collect_shots(rd):
    """BMPs written by the DLL in run dir rd -> full-size PNGs (BMPs deleted). Returns the PNG paths."""
    out = []
    for b in sorted(Path(rd).glob("shot-*.bmp")):
        p = b.with_suffix(".png")
        try:
            write_png(read_bmp(b), p)
            b.unlink()
            out.append(str(p))
        except (OSError, ValueError, struct.error):
            out.append(str(b))
    return out


def shot_env(spec, rd):
    """Environment for the DLL's screenshot and draw-trace taps. spec: {"times": [s...], "every": s,
    "burst": "n:ms", "trace_at": [s...], "trace_frames": [n...], "trace_n": n}."""
    env = {}
    if spec.get("times") or spec.get("every"):
        env = {"LR2HOOK_SHOT_DIR": str(rd), "LR2HOOK_SHOTS": ",".join(f"{t:g}" for t in spec.get("times", ())),
               "LR2HOOK_SHOT_BURST": spec.get("burst") or "1:100"}
        if spec.get("every"):
            env["LR2HOOK_SHOT_EVERY"] = f"{spec['every']:g}"
    if spec.get("nomovies"):
        env["LR2HOOK_FASTSTART"] = "1"  # rt2: the movie player 0x499500 (orig + ours) returns at once
    if spec.get("scene_draws"):  # capture times count from the first frame with >= this many draw calls
        env["LR2HOOK_SCENE_DRAWS"] = str(spec["scene_draws"])
    if spec.get("trace_at") or spec.get("trace_frames"):
        env["LR2HOOK_TRACE_DIR"] = str(rd)
        env["LR2HOOK_TRACE_AT"] = ",".join(f"{t:g}" for t in spec.get("trace_at", ()))
        env["LR2HOOK_TRACE_FRAMES"] = ",".join(str(int(t)) for t in spec.get("trace_frames", ()))
        env["LR2HOOK_TRACE_N"] = str(spec.get("trace_n", 1))
    return env


def group_shots(paths):
    """[paths] -> {ms: [paths in burst order]} from shot-<ms>-<k>.png names."""
    g = {}
    for p in paths:
        stem = Path(p).stem.split("-")
        if len(stem) == 3 and p.endswith(".png"):
            g.setdefault(int(stem[1]), []).append((int(stem[2]), p))
    return {ms: [p for _, p in sorted(v)] for ms, v in g.items()}


# ---------------------------------------------------------------- diff
def diffset(a, b, tol=TOL):
    """Indices y*w+x of pixels whose channels differ by more than tol (all pixels if the sizes differ)."""
    if (a.w, a.h) != (b.w, b.h):
        return set(range(max(a.w * a.h, b.w * b.h)))
    out = set()
    w = a.w
    for y in range(a.h):
        ra, rb = a.rows[y], b.rows[y]
        if ra == rb:
            continue
        base = y * w
        for x0 in range(0, w, 8):  # skip equal 8-pixel chunks (bytes compare in C)
            i0 = x0 * 3
            if ra[i0:i0 + 24] == rb[i0:i0 + 24]:
                continue
            for x in range(x0, min(x0 + 8, w)):
                i = x * 3
                if (abs(ra[i] - rb[i]) > tol or abs(ra[i + 1] - rb[i + 1]) > tol
                        or abs(ra[i + 2] - rb[i + 2]) > tol):
                    out.add(base + x)
    return out


def against_refs(t, refs):
    """Pixels of t that differ from EVERY reference frame (animation-tolerant)."""
    d = None
    for r in refs:
        s = diffset(t, r)
        d = s if d is None else d & s
        if not d:
            return set()
    return d or set()


def cells_of(pixels, w):
    return {((p % w) // CELL, (p // w) // CELL) for p in pixels}


def dilate(cells, n=1):
    return {(x + dx, y + dy) for x, y in cells for dx in range(-n, n + 1) for dy in range(-n, n + 1)}


def regions(pixels, w, unstable):
    """Bounding boxes (x0, y0, x1, y1, npixels) of connected groups of differing cells."""
    count = {}
    for p in pixels:
        c = ((p % w) // CELL, (p // w) // CELL)
        if c not in unstable:
            count[c] = count.get(c, 0) + 1
    left, boxes = set(count), []
    while left:
        stack = [left.pop()]
        comp = []
        while stack:
            c = stack.pop()
            comp.append(c)
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    n = (c[0] + dx, c[1] + dy)
                    if n in left:
                        left.remove(n)
                        stack.append(n)
        xs, ys = [c[0] for c in comp], [c[1] for c in comp]
        boxes.append((min(xs) * CELL, min(ys) * CELL, (max(xs) + 1) * CELL - 1, (max(ys) + 1) * CELL - 1,
                      sum(count[c] for c in comp)))
    return sorted(boxes, key=lambda b: -b[4])


def unstable_cells(refs_a, refs_b, w):
    """Cells where two zero-hook runs differ beyond what burst matching explains (dilated by one cell)."""
    cells = set()
    for t in refs_b:
        cells |= cells_of(against_refs(t, refs_a), w)
    for t in refs_a:
        cells |= cells_of(against_refs(t, refs_b), w)
    return dilate(cells) if cells else cells


def compare_shot(tests, refs, unstable):
    """tests/refs: Img lists of one time point. -> dict(best test frame, differing pixels, regions)."""
    best = None
    for k, t in enumerate(tests):
        d = against_refs(t, refs)
        w = t.w
        d = {p for p in d if ((p % w) // CELL, (p // w) // CELL) not in unstable}
        if best is None or len(d) < len(best[1]):
            best = (k, d)
        if not d:
            break
    k, d = best
    w, h = tests[k].w, tests[k].h
    return {"frame": k, "pixels": len(d), "frac": len(d) / float(w * h), "regions": regions(d, w, unstable),
            "diff": d, "w": w, "h": h}


def side_by_side(ref, test, diff, unstable, path):
    """[reference | test | diff] PNG: the diff panel is the test frame dimmed, differing pixels red, cells
    masked as unstable (they differ between two zero-hook runs) tinted blue."""
    w, h = test.w, test.h
    rows = []
    for y in range(h):
        d = bytearray(test.rows[y])
        for i in range(len(d)):
            d[i] //= 3
        for x in range(w):
            if (x // CELL, y // CELL) in unstable:
                d[x * 3 + 2] = min(255, d[x * 3 + 2] + 90)
            if y * w + x in diff:
                d[x * 3], d[x * 3 + 1], d[x * 3 + 2] = 255, 0, 0
        gap = b"\xff\xff\xff" * 4
        rr = ref.rows[y] if y < ref.h and ref.w == w else b"\0" * (w * 3)
        rows.append(rr + gap + test.rows[y] + gap + bytes(d))
    write_png(Img(w * 3 + 8, h, rows), path)


# ---------------------------------------------------------------- draw-call traces
class Draw:
    __slots__ = ("i", "line", "sig", "bbox", "pos", "col", "uv", "verts", "state", "fields")


def read_trace(path):
    """trace-*.txt -> (header, [Draw]); each draw carries the full accumulated state at that point."""
    state = {}
    draws, header = [], ""
    for line in Path(path).read_text(errors="replace").splitlines():
        t = line.split()
        if not t:
            continue
        k = t[0]
        if k == "frame":
            header = line
        elif k == "rs":
            state[("rs", int(t[1]))] = t[2]
        elif k == "ts":
            state[("ts", int(t[1]), int(t[2]))] = t[3]
        elif k == "tex":
            state[("tex", int(t[1]))] = t[2]
        elif k == "xf":
            state[("xf", int(t[1]))] = " ".join(t[2:])
        elif k == "vp":
            state[("vp",)] = " ".join(t[1:])
        elif k == "clear":
            d = Draw()
            d.i, d.line, d.sig = len(draws), line, ("clear",) + tuple(t[1:])
            d.bbox, d.pos, d.col, d.uv, d.verts, d.state, d.fields = None, "", "", "", "", {}, {}
            draws.append(d)
        elif k == "draw":
            f = {}
            j = 1
            f["kind"] = t[1]
            j = 2
            while j < len(t) and t[j] != "v":
                if t[j] == "bbox":
                    f["bbox"] = tuple(float(x) if x not in ("big", "-big", "nan") else 1e9 for x in t[j + 1:j + 5])
                    j += 5
                elif j + 1 < len(t):
                    f[t[j]] = t[j + 1]
                    j += 2
                else:
                    j += 1
            d = Draw()
            d.i, d.line, d.fields = len(draws), line, f
            d.state = dict(state)
            d.sig = ("draw", f["kind"], f.get("prim"), f.get("n"), f.get("fvf"), state.get(("tex", 0), "-"))
            d.bbox, d.pos, d.col, d.uv = f.get("bbox"), f.get("pos", ""), f.get("col", ""), f.get("uv", "")
            d.verts = " ".join(t[j + 1:]) if j < len(t) else ""
            draws.append(d)
    return header, draws


def _bbox_close(a, b, tol=0.6):
    return a is None or b is None or all(abs(x - y) <= tol for x, y in zip(a, b))


def trace_diff(ref, test):
    """Aligns two frames' draw lists -> [(category, ref Draw or None, test Draw or None, detail)].
    Categories, most visible first: missing (draw only in the reference), extra, pos, col, uv, tex, state."""
    import difflib
    sm = difflib.SequenceMatcher(None, [d.sig for d in ref], [d.sig for d in test], autojunk=False)
    out = []
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op == "equal":
            pairs = list(zip(range(i1, i2), range(j1, j2)))
        else:
            n = min(i2 - i1, j2 - j1)
            # a replaced block: pair draws of the same primitive kind position-wise, the rest is missing/extra
            pairs = [(i1 + k, j1 + k) for k in range(n) if ref[i1 + k].sig[:3] == test[j1 + k].sig[:3]]
            pr = {p[0] for p in pairs}
            pt = {p[1] for p in pairs}
            for i in range(i1, i2):
                if i not in pr:
                    out.append(("missing", ref[i], None, ""))
            for j in range(j1, j2):
                if j not in pt:
                    out.append(("extra", None, test[j], ""))
        for i, j in pairs:
            a, b = ref[i], test[j]
            if a.sig != b.sig and a.sig[:5] == b.sig[:5]:
                out.append(("tex", a, b, f"texture {a.sig[5]} -> {b.sig[5]}"))
            elif a.sig != b.sig:
                out.append(("draw", a, b, "primitive/count/fvf"))
            if not _bbox_close(a.bbox, b.bbox) or (a.pos != b.pos and not _bbox_close(a.bbox, b.bbox, 0.01)):
                out.append(("pos", a, b, f"bbox {a.bbox} -> {b.bbox}"))
            elif a.pos != b.pos:
                out.append(("pos", a, b, "vertex positions differ inside the same bbox"))
            if a.col != b.col:
                out.append(("col", a, b, "vertex colours"))
            if a.uv != b.uv:
                out.append(("uv", a, b, "texture coordinates"))
            sd = [(k, a.state.get(k), b.state.get(k)) for k in sorted(set(a.state) | set(b.state), key=str)
                  if a.state.get(k) != b.state.get(k) and k[0] != "tex"]
            td = [(k, a.state.get(k), b.state.get(k)) for k in sorted(set(a.state) | set(b.state), key=str)
                  if a.state.get(k) != b.state.get(k) and k[0] == "tex" and k[1] != 0]
            if td:
                out.append(("tex", a, b, "; ".join(f"{k}: {x} -> {y}" for k, x, y in td[:4])))
            if sd:
                out.append(("state", a, b, "; ".join(f"{'/'.join(map(str, k))}: {x} -> {y}" for k, x, y in sd[:6])
                            + (f" (+{len(sd) - 6})" if len(sd) > 6 else "")))
    order = ["missing", "extra", "draw", "pos", "col", "uv", "tex", "state"]
    out.sort(key=lambda e: (order.index(e[0]), (e[1] or e[2]).i))
    return out


VISIBLE = ("missing", "extra", "draw", "pos", "col", "uv", "tex")


def _dkey(e):
    """Identity of one difference relative to the reference frame (for the unstable mask)."""
    return (e[0], e[1].i if e[1] else ("x", e[2].sig))


def trace_compare(tests, refs_a, refs_b, only=None):
    """Best (fewest differences) pairing of test frames with reference frames; differences that also occur
    between the two zero-hook runs at the same reference draw are dropped as unstable (animation). only: a set of
    categories (missing extra draw pos col uv tex state) to keep; None = all."""
    def count(diffs):
        return len(diffs)
    best = None
    for side, refs, others in (("A", refs_a, refs_b), ("B", refs_b, refs_a)):
        for ri, r in enumerate(refs):
            noise = None
            for o in others:
                dk = {_dkey(e) for e in trace_diff(r[1], o[1])}
                noise = dk if noise is None or len(dk) < len(noise) else noise
            noise = noise or set()
            for ti, t in enumerate(tests):
                d = [e for e in trace_diff(r[1], t[1]) if _dkey(e) not in noise]
                if only:
                    d = [e for e in d if e[0] in only]
                if best is None or count(d) < count(best[0]):
                    best = (d, f"{side}{ri}", ti, len(noise), len(r[1]), len(t[1]))
    return best


def _short(d):
    if d is None:
        return "-"
    s = d.line if len(d.line) < 230 else d.line[:230] + "..."
    return f"#{d.i} {s}"


def trace_report(diffs, limit=8):
    L = []
    for cat, a, b, detail in diffs[:limit]:
        L.append(f"    {cat.upper():7} {detail}")
        if a is not None:
            L.append(f"      ref  {_short(a)}")
        if b is not None:
            L.append(f"      test {_short(b)}")
    if len(diffs) > limit:
        cats = {}
        for e in diffs:
            cats[e[0]] = cats.get(e[0], 0) + 1
        L.append("    ... " + ", ".join(f"{n} {c}" for c, n in cats.items()))
    return L


# ---------------------------------------------------------------- references and verdicts
def scenario_conf(a):
    known = dict(rt.SCENARIOS, **VISUAL_SCENARIOS)
    if a.scenario not in known:
        rt.die(f"unknown scenario {a.scenario}; known: {', '.join(known)}")
    args, keys, timeout, what = known[a.scenario][:4]
    opts = known[a.scenario][4] if len(known[a.scenario]) > 4 else {}
    if not isinstance(opts, dict):  # (rt6) rt.SCENARIOS' 5th field is the fast-start flag
        opts = {"nomovies": True} if opts else {}
    timeout = getattr(a, "timeout", 0) or timeout
    if getattr(a, "shots", None):
        times = [float(x) for x in a.shots.split(",")]
    else:
        times = [t for t in VISUAL_SHOTS.get(a.scenario, [timeout - 10, timeout - 5, timeout - 2]) if t < timeout]
    oracle = getattr(a, "oracle", None) or "both"
    if os.environ.get("LR2HOOK_HEADLESS") == "1" and oracle != "trace":
        # (nd1) the null device renders nothing: screenshots would be black on both sides and compare equal
        if oracle == "pixels":
            rt.die("--oracle pixels needs the real display: add --real-display (or RT_HEADLESS=0)")
        print("rt: headless: pixel oracle skipped (black screenshots); draw-call trace only", flush=True)
        oracle = "trace"
    spec = {"times": times if oracle != "trace" else [], "burst": getattr(a, "burst", None) or DEFAULT_BURST,
            "trace_at": times if oracle != "pixels" else [], "trace_n": TRACE_N}
    if opts.get("nomovies"):
        spec["nomovies"] = True
    if opts.get("scene_draws"):
        spec["scene_draws"] = opts["scene_draws"]
    return {"name": a.scenario, "args": args.split(), "keys": keys, "timeout": timeout, "spec": spec,
            "oracle": oracle, "only": _only(a)}


def _only(a):
    """--only pos,col / --ignore-states -> the trace categories that count (None = all)."""
    cats = ["missing", "extra", "draw", "pos", "col", "uv", "tex", "state"]
    if getattr(a, "only", None):
        want = set(a.only.split(","))
        bad = want - set(cats)
        if bad:
            rt.die(f"--only: unknown categories {sorted(bad)}; known: {', '.join(cats)}")
        return sorted(want)
    if getattr(a, "ignore_states", False):
        return [c for c in cats if c != "state"]
    return None


TRACE_N = 3  # consecutive frames traced per time point


def vdir():
    d = rt.RTDIR / "visual"
    d.mkdir(parents=True, exist_ok=True)
    return d


BLACK_RETRIES = 2


def _launch(syms, conf, text, tag, exe="orig", ref=False):
    """One capture launch. With a scene clock (LR2HOOK_SCENE_DRAWS) a run that passes but never shows the scene
    (no capture at all: the intermittent black start, zero hooks included, see notes/workers/rt3.md) is relaunched
    up to BLACK_RETRIES times instead of counting as a visual difference."""
    for attempt in range(BLACK_RETRIES + 1):
        r = rt.launch(syms, text + ("" if not attempt else f"# black-start retry {attempt}\n"), conf["timeout"],
                      tag=tag, use_cache=False, args_game=conf["args"], keys=conf["keys"] or "", shots=conf["spec"],
                      exe=exe, close=None if ref else conf.get("close"))
        if not conf["spec"].get("scene_draws") or r["verdict"] != "pass" or r.get("shots") or r.get("traces"):
            return r
        print(f"rt: {tag}: the scene never came up (black start, {r['paths']['result']}); relaunching", flush=True)
    return r


def group_traces(paths):
    """[paths] -> {ms: [paths in frame order]} from trace-t<ms>-<k>.txt names."""
    g = {}
    for p in paths:
        stem = Path(p).stem.split("-")
        if len(stem) == 3 and stem[1].startswith("t"):
            g.setdefault(int(stem[1][1:]), []).append((int(stem[2]), p))
    return {ms: [p for _, p in sorted(v)] for ms, v in g.items()}


def reference(syms, conf, fresh=False):
    """Two zero-hook runs of the scenario, copied to build-hook/rt/visual/ref-*/A and B (pruning cannot drop
    them) -> dict(ident, dir, frames {ms: (A Imgs, B Imgs)}, unstable {ms: cells}, traces {ms: (A, B)})."""
    # (perfA) fixed-step references are deterministic: kept machine-wide (rt.REF_DIR/visual), keyed on the harness as
    # built + the game's inputs + every launch input (rt.ref_key), shared by all worktrees. Real-time references
    # stay per hook build in this tree. --fresh / --refresh-ref redo them.
    shared = rt.frame_stop(conf["timeout"])[0] and rt.harness_hash()
    if shared:
        ident = rt.ref_key("default deny\n", conf["timeout"], conf["args"],
                           json.dumps([conf["name"], conf["keys"], conf["spec"], rt.frame_stop(conf["timeout"])[0]],
                                      sort_keys=True))[4:16]
        root = rt.REF_DIR / "visual"
    else:
        ident = hashlib.sha1(json.dumps([syms.stamp, conf["name"], conf["args"], conf["keys"], conf["timeout"],
                                         conf["spec"]], sort_keys=True).encode()).hexdigest()[:12]
        root = vdir()
    d = root / f"ref-{conf['name']}-{ident}"
    import contextlib
    with (rt.ref_lock("visual-" + d.name) if shared else contextlib.nullcontext()):
        if (fresh or rt.REFRESH_REF) and d.exists():
            shutil.rmtree(d, ignore_errors=True)
        _make_reference(syms, conf, d, root, ident, shared)
    return _load_reference(d, ident)


def _make_reference(syms, conf, d, root, ident, shared):
    if not (d / "ok").exists():
        text = rt.list_text("deny")
        with concurrent.futures.ThreadPoolExecutor(max_workers=2) as ex:
            rs = list(ex.map(lambda i: _launch(syms, conf, text + f"# visual ref {i}\n", f"vref{i}", ref=True), range(2)))
        want = (len(conf["spec"]["times"]) * int(conf["spec"]["burst"].split(":")[0])
                + len(conf["spec"]["trace_at"]) * TRACE_N)
        tmp = root / f"tmp-{conf['name']}-{ident}-{os.getpid()}"
        shutil.rmtree(tmp, ignore_errors=True)
        for i, r in enumerate(rs):
            got = len(r.get("shots", [])) + len(r.get("traces", []))
            if r["verdict"] != "pass" or got < want:  # one retry: a slow start-up or a stalled frame loop
                rs[i] = r = _launch(syms, conf, text + f"# visual ref {i} retry\n", f"vref{i}r", ref=True)
            if r["verdict"] != "pass" or not (r.get("shots") or r.get("traces")):
                rt.die(f"zero-hook reference run {i} did not pass with captures ({r['verdict']} {r['outcome']}, "
                       f"{len(r.get('shots', []))} shots, {len(r.get('traces', []))} traces): harness problem. "
                       f"{r['paths'].get('result')}")
            sub = tmp / "AB"[i]
            sub.mkdir(parents=True, exist_ok=True)
            for p in r.get("shots", []) + r.get("traces", []):
                shutil.copy2(p, sub / Path(p).name)
        (tmp / "ok").write_text("ok\n")
        shutil.rmtree(d, ignore_errors=True)
        try:
            os.replace(tmp, d)  # atomic: a concurrent gate sees no reference or a whole one
        except OSError:
            shutil.rmtree(tmp, ignore_errors=True)
        for old in sorted(root.glob("ref-*"), key=lambda x: x.stat().st_mtime)[:-(24 if shared else 8)]:
            shutil.rmtree(old, ignore_errors=True)  # keep the newest 8 (shared: 24)


def _load_reference(d, ident):
    ref = {"ident": ident, "dir": d, "frames": {}, "unstable": {}, "traces": {}}
    ga = group_shots([str(p) for p in sorted((d / "A").glob("shot-*.png"))])
    gb = group_shots([str(p) for p in sorted((d / "B").glob("shot-*.png"))])
    for ms in sorted(set(ga) & set(gb)):
        fa = [read_png(p) for p in ga[ms]]
        fb = [read_png(p) for p in gb[ms]]
        ref["frames"][ms] = (fa, fb)
        cache = d / f"unstable-{ms:06d}.json"  # computed once per reference (the slow part)
        try:
            ref["unstable"][ms] = {tuple(c) for c in json.loads(cache.read_text())}
        except (OSError, ValueError):
            ref["unstable"][ms] = unstable_cells(fa, fb, fa[0].w)
            cache.write_text(json.dumps(sorted(ref["unstable"][ms])))
    ta = group_traces([str(p) for p in sorted((d / "A").glob("trace-*.txt"))])
    tb = group_traces([str(p) for p in sorted((d / "B").glob("trace-*.txt"))])
    for ms in sorted(set(ta) & set(tb)):
        ref["traces"][ms] = ([read_trace(p) for p in ta[ms]], [read_trace(p) for p in tb[ms]])
    # the two zero-hook runs must agree, or every verdict is noise (typically one run still in a movie)
    bad = [f"t={ms / 1000:g}s pixels {100.0 * len(u) * CELL * CELL / (ref['frames'][ms][0][0].w * ref['frames'][ms][0][0].h):.0f}% unstable"
           for ms, u in ref["unstable"].items()
           if len(u) * CELL * CELL > 0.25 * ref["frames"][ms][0][0].w * ref["frames"][ms][0][0].h]
    for ms, (ta_, tb_) in ref["traces"].items():
        if abs(len(ta_[0][1]) - len(tb_[0][1])) > 5 or len(ta_[0][1]) < 3:
            bad.append(f"t={ms / 1000:g}s trace {len(ta_[0][1])} vs {len(tb_[0][1])} calls")
    if bad:
        print(f"rt: WARNING: the zero-hook reference runs disagree or show no scene ({'; '.join(bad)}): verdicts are "
              f"unreliable; check the shots in {d} and rerun with --fresh")
    return ref


def judge(conf, ref, r, out_dir=None, detail=8, summary=None):
    """Verdict of one launch against the reference -> (differs, [result lines]). Pixels and/or draw trace per
    conf["oracle"]; a run that does not pass counts as different. summary (a dict) receives the numbers for
    `visual --json` / tools/rtgate.sh: pixels {ms: n}, draws {ms: ["cat@refdraw", ...]}."""
    lines, differs = [], False
    if summary is not None:
        summary.update(verdict=r["verdict"], outcome=r["outcome"], pixels={}, draws={})
    if r["verdict"] != "pass":
        return True, [f"run {r['verdict'].upper()} ({r['outcome']}): counts as different"]
    got = group_shots(r.get("shots", []))
    for ms in sorted(ref["frames"]):
        fa, fb = ref["frames"][ms]
        unstable = ref["unstable"][ms]
        if ms not in got:
            differs = True
            lines.append(f"pixels t={ms / 1000:g}s: NO SHOT in the test run (no frame presented?)")
            continue
        tests = [read_png(p) for p in got[ms]]
        res = compare_shot(tests, fa + fb, unstable)
        if summary is not None:
            summary["pixels"][str(ms)] = res["pixels"]
        n_unst = len(unstable) * CELL * CELL
        masked = f", {min(100.0, 100.0 * n_unst / (res['w'] * res['h'])):.1f}% masked as unstable" if unstable else ""
        if res["pixels"] >= MIN_PIXELS:
            differs = differs or not conf.get("only")  # with --only the trace decides; pixels are shown
            boxes = " ".join(f"({x0},{y0})-({x1},{y1}):{n}" for x0, y0, x1, y1, n in res["regions"][:6])
            lines.append(f"pixels t={ms / 1000:g}s: DIFFERENT {res['pixels']} px ({100 * res['frac']:.2f}%) in "
                         f"{len(res['regions'])} regions{masked}: {boxes}")
        else:
            lines.append(f"pixels t={ms / 1000:g}s: same ({res['pixels']} px differ{masked})")
        if out_dir:
            p = Path(out_dir) / f"visual-{ms:06d}.png"
            side_by_side(fa[0], tests[res["frame"]], res["diff"], unstable, p)
            lines.append(f"    side-by-side (reference | test | diff): {p}")
    gt = group_traces(r.get("traces", []))
    for ms in sorted(ref["traces"]):
        ra, rb = ref["traces"][ms]
        if ms not in gt:
            differs = True
            lines.append(f"trace t={ms / 1000:g}s: NO TRACE in the test run")
            continue
        tests = [read_trace(p) for p in gt[ms]]
        diffs, which, ti, noise, nref, ntest = trace_compare(tests, ra, rb, set(conf["only"]) if conf.get("only") else None)
        vis = [e for e in diffs if e[0] in VISIBLE]
        if summary is not None:  # identity of a difference: category + the reference draw index (extra: signature)
            summary["draws"][str(ms)] = sorted({f"{e[0]}@{e[1].i}" if e[1] else f"{e[0]}@x{hashlib.sha1(str(e[2].sig).encode()).hexdigest()[:8]}"
                                                for e in diffs})
        if diffs:
            differs = True
            cats = {}
            for e in diffs:
                cats[e[0]] = cats.get(e[0], 0) + 1
            lines.append(f"trace t={ms / 1000:g}s: DIFFERENT ({', '.join(f'{n} {c}' for c, n in cats.items())}; "
                         f"ref {which} {nref} calls vs test frame {ti} {ntest}; {noise} unstable masked)")
            lines += trace_report(diffs, detail)
        else:
            lines.append(f"trace t={ms / 1000:g}s: same (ref {which} {nref} calls vs test frame {ti}; {noise} unstable "
                         "differences masked)")
        if out_dir and diffs:
            p = Path(out_dir) / f"tracediff-{ms:06d}.txt"
            p.write_text("\n".join(trace_report(diffs, 10 ** 6)) + "\n")
            lines.append(f"    all trace differences: {p}")
        del vis
    return differs, lines


# ---------------------------------------------------------------- commands
def cmd_visual(a):
    syms = rt.Syms()
    conf = scenario_conf(a)
    if a.zero:
        text = rt.list_text("deny") + "# visual zero check\n"
    else:
        allow = sum((x.split(",") for x in a.allow), [])
        deny = sum((x.split(",") for x in a.deny), [])
        text = rt.list_text("deny" if allow and not a.all else "allow", allow, deny, not a.no_known_bad,
                            except_items=allow)
    # (vis1) the test launch runs in parallel with the two reference launches: one round of wall time instead of
    # two (the reference is keyed on the hook build, so every new tree needs it again)
    if getattr(a, "close", False):  # (perfA) the test run also ends with a normal close (scenario's clean-exit check)
        conf["close"] = rt.CLOSE_WAIT
    t0 = time.time()
    tref = [0.0]

    def timed_ref():
        ref = reference(syms, conf, fresh=a.fresh)
        tref[0] = time.time() - t0
        return ref
    with concurrent.futures.ThreadPoolExecutor(max_workers=1) as ex:
        fut = ex.submit(_launch, syms, conf, text, f"vis-{conf['name']}", exe=a.exe)
        ref = timed_ref()
        r = fut.result()
    t1 = time.time()
    times = conf['spec']['times'] or conf['spec']['trace_at']
    print(f"reference: 2 zero-hook runs of `{conf['name']}`, oracle {conf['oracle']}, at {', '.join(f'{t:g}' for t in times)} s "
          f"(burst {conf['spec']['burst']}, {TRACE_N} traced frames): {ref['dir']}")
    out_dir = Path(r["paths"]["result"]).parent
    summary = {}
    differs, lines = judge(conf, ref, r, out_dir, summary=summary)
    exit_state = r.get("close", {}).get("state", "-")
    if conf.get("close") and exit_state != "CLEAN":
        differs = True
        lines.append(f"exit (WM_CLOSE at the end): {exit_state}")
    print(f"timing: reference {tref[0]:.0f} s (incl. loading), launches {t1 - t0:.0f} s, judge {time.time() - t1:.0f} s",
          flush=True)
    if getattr(a, "json", None):
        summary.update(scenario=conf["name"], differs=differs, run=str(out_dir), hooks=r.get("hooks", 0),
                       exit=exit_state)
        Path(a.json).write_text(json.dumps(summary, indent=1, sort_keys=True) + "\n")
    print(f"test run: {r['verdict'].upper()} {r['outcome']}, hooks {r.get('hooks', 0)}, hit {len(r['hits'])}, "
          f"exit {exit_state}: {out_dir}")
    print("\n".join(lines))
    print(f"visual {conf['name']}: {'DIFFERENT' if differs else 'SAME'}")
    return 1 if differs else 0


class VisualBisector:
    """Mixin over rt.Bisector: a configuration FAILS when its screenshots differ from the zero-hook reference
    (or it crashes). With --repeat K it fails only if all K launches differ (rejects flaky frames).
    Verdicts are cached in build-hook/rt/visual/cache/ (per reference, list text and repeat)."""

    def setup_visual(self, conf, ref):
        self.conf, self.ref = conf, ref
        self.vcache = vdir() / "cache"
        self.vcache.mkdir(parents=True, exist_ok=True)

    def _vkey(self, text):
        return hashlib.sha1(f"{self.ref['ident']}|{self.conf['oracle']}|{self.conf['only']}|{text}".encode()).hexdigest()[:16]

    def test_many(self, configs):
        jobs = []
        for ci, (items, base) in enumerate(configs):
            for t in self._texts(items, base):
                jobs.append((ci, t))
        todo = [(ci, t) for ci, t in jobs if not (self.vcache / f"{self._vkey(t)}.json").exists()]
        if self.launches + len(todo) > self.max:
            raise StopIteration
        self.launches += len(todo)

        def one(t):
            r = _launch(self.syms, self.conf, t, "vbisect")
            differs, lines = judge(self.conf, self.ref, r)
            res = {"differs": differs, "lines": lines, "run": r["paths"]["result"]}
            (self.vcache / f"{self._vkey(t)}.json").write_text(json.dumps(res))
            return res
        with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, rt.SLOTS)) as ex:
            futs = {t: ex.submit(one, t) for ci, t in todo}
            results = {}
            for ci, t in jobs:
                if t in futs:
                    results[t] = futs[t].result()
                else:
                    results[t] = json.loads((self.vcache / f"{self._vkey(t)}.json").read_text())
        fails = []
        for ci, (items, base) in enumerate(configs):
            rs = [results[t] for c, t in jobs if c == ci]
            fl = all(x["differs"] for x in rs)
            fails.append(fl)
            self.last = rs[0]
            self.log.append(f"{'DIFF' if fl else 'same'} {len(items)}+{len(base)} items "
                            f"({sum(x['differs'] for x in rs)}/{len(rs)} differ): {rs[0]['lines'][:1]}")
        return fails


def cmd_bisect_visual(a):
    syms = rt.Syms()
    if a.timeout == rt.DEFAULT_TIMEOUT:  # bisect's crash-test default; the scenario's own timeout applies
        a.timeout = 0
    a.scenario = a.visual
    conf = scenario_conf(a)
    ref = reference(syms, conf)
    cls = type("VB", (VisualBisector, rt.Bisector), {})
    b = cls(syms, conf["timeout"], a.max, True, a.repeat)
    b.setup_visual(conf, ref)
    state = vdir() / f"bisect-{conf['name']}.state.txt"
    items = rt.resolve_set(syms, a.frm)
    try:
        full, none = b.test_many([(items, []), ([], [])])
        if none:
            print("rt: a third zero-hook run already differs from the reference: the visual oracle is unreliable "
                  "for these time points (pick other --shots or a larger --burst)")
            print("\n".join(b.log))
            return 2
        if not full:
            print(f"rt: the full set ({len(items)} units) looks the same as the reference; nothing to bisect")
            return 0
        units = b.minimal(items)
        print(f"culprit units: {', '.join(units)}", flush=True)
        fns = []
        for u in units:
            others = [x for x in units if x != u]
            fn = [f"{o:#x}" for o in syms.units()[u]]
            fns += b.minimal(fn, others + fns) if len(fn) > 1 else fn
    except StopIteration:
        state.write_text("\n".join(b.log) + "\n")
        print(f"rt: launch budget ({a.max}) used up; rerun the same command to continue (verdicts are cached)")
        print(f"log: {state}")
        return 2
    print(f"culprit functions ({len(fns)}): " + ", ".join(
        f"{c} {syms.fn[int(c, 16)][5]} ({syms.fn[int(c, 16)][4]})" for c in fns))
    b.test([], fns)
    print("with only the culprits: " + "; ".join(b.last["lines"][:3]) + f" ({b.last['run']})")
    print(f"launches {b.launches} (+ cached), {rt.SLOTS} in parallel; log: {state}")
    state.write_text("\n".join(b.log) + "\nculprits " + " ".join(fns) + "\n")
    return 1


def add_args(sub):
    p = sub.add_parser("visual")
    p.add_argument("scenario")
    p.add_argument("--shots", default=None, help="time points in s (default per scenario)")
    p.add_argument("--burst", default=None, help=f"frames per time point:ms apart (default {DEFAULT_BURST})")
    p.add_argument("--timeout", type=int, default=0)
    p.add_argument("--all", action="store_true", help="default allow even with --allow")
    p.add_argument("--allow", action="append", default=[], help="only these (units/0xaddr) on top of zero hooks")
    p.add_argument("--deny", action="append", default=[])
    p.add_argument("--no-known-bad", action="store_true", help="do not deny hook/lr2hook_known_bad.txt")
    p.add_argument("--zero", action="store_true", help="test run with zero hooks too (oracle self-check)")
    p.add_argument("--fresh", action="store_true", help="redo the reference runs")
    p.add_argument("--exe", default="orig", choices=["orig", "ours"], help="ours: the test run is OUR standalone exe "
                   "(tools/sb.py); the reference stays the zero-hook original")
    p.add_argument("--json", default=None, help="write the numbers (pixels per shot, differing draws) to this file")
    p.add_argument("--fixed-step", dest="fixed_step", default=None, help="deterministic clock (us per frame); the run "
                   "ends at a frame count, the reference is cached machine-wide (perfA)")
    p.add_argument("--frames", type=int, default=None, help="with --fixed-step: frame budget (default timeout s)")
    p.add_argument("--close", action="store_true", help="the test run ends with a normal close; not CLEAN = different")
    p.add_argument("--headless", dest="headless", action="store_true", default=None,
                   help="(nd1) null Direct3D 8: draw-call trace only (pixels need --real-display); default env RT_HEADLESS")
    p.add_argument("--real-display", dest="headless", action="store_false")
    p.add_argument("--oracle", default="both", choices=["trace", "pixels", "both"])
    p.add_argument("--trace", dest="oracle", action="store_const", const="trace", help="= --oracle trace")
    p.add_argument("--ignore-states", action="store_true", help="trace: render/texture-stage state differences "
                   "alone do not count")
    p.add_argument("--only", default=None, help="trace: only these categories count (missing,extra,draw,pos,col,"
                   "uv,tex,state), e.g. to bisect one symptom at a time")
