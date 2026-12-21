"""(copied from notes/scratch_keep/sched1/sx.py for tools/tieflip.py; ROOT = repo root)
Micro-benchmark harness on top of the permuter's scratch compile + exact scorer.
  Harness(root).compile(src, text=None, add=(), remove=()) -> obj path (or None + log)
  Harness.score_unit(src, obj) -> {addr: (ratio, effective)}
  Harness.diff(addr, obj) -> text
"""
import os
import re
import subprocess
import sys
import threading

LOCK = threading.Lock()

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import lr2paths  # noqa: E402
from permuter import project as PJ  # noqa: E402
from permuter import source as S  # noqa: E402
from permuter import coff  # noqa: E402
from permuter.score import Scorer, diff_text  # noqa: E402
from permuter import score as _SC  # noqa: E402

# why1 guard (2026-11-15): reccmp reads the ORIGINAL function with OUR byte size (the original has no
# size), so a candidate that makes our function shorter also truncates the original and the deleted
# tail drops out of BOTH sides of the ratio ("return moved above code" scored up to 100%). Default:
# score every candidate of a function against one FIXED original window
#   min(orig_max, max(ghidra size, full-build size of our function));
# a candidate still counts as perfect only if reccmp's own (truncating) ratio is 1.0.
# SX_WINDOW=trunc restores the old objective.
WINDOW_MODE = os.environ.get("SX_WINDOW", "fixed")
_WIN = {}
_GSIZE = {}
try:
    import csv as _csv
    _gs = os.path.join(os.environ.get("LR2_SHARED", ROOT), "ghidra_out2", "functions.csv")
    for _r in _csv.DictReader(open(_gs)):
        _GSIZE[int(_r["address"], 16)] = int(_r["size"])
except (OSError, ValueError, KeyError):
    pass


class _FixedMatch(_SC.FakeMatch):
    def size(self, image_id):
        from reccmp.types import ImageId
        w = _WIN.get(self.orig_addr)
        if image_id == ImageId.ORIG and w:
            return w
        return super().size(image_id)


if WINDOW_MODE == "fixed":
    _SC.FakeMatch = _FixedMatch

ANN = re.compile(r"//\s*FUNCTION:\s*LEGORACERS2\s+0x([0-9a-fA-F]+)")


class Harness:
    def __init__(self, root=ROOT, scorer=True, work=None):
        self.root = root
        self.bdir = os.path.join(root, "build")
        self.prj = PJ.Project(root, self.bdir)
        self.scorer = Scorer(self.bdir) if scorer else None
        self.work = work or os.path.join(self.bdir, "scratch-sched1", "w%d" % os.getpid())
        os.makedirs(self.work, exist_ok=True)
        self.n = 0
        self._tg = {}

    def src(self, name):
        return lr2paths.srcfile(name, os.path.join(self.root, "src"))

    def funcs(self, src_path, text=None):
        text = text if text is not None else open(src_path, errors="replace").read()
        return [int(m.group(1), 16) for m in ANN.finditer(text)]

    def cmd(self, src_path, scratch, obj, add=(), remove=()):
        argv = self.prj.compile_cmd(src_path, scratch, obj)
        argv = [a for a in argv if a not in remove]
        # extra flags go before /Fo
        i = next(k for k, a in enumerate(argv) if a.startswith("/Fo"))
        return argv[:i] + list(add) + argv[i:]

    def compile(self, src_path, text=None, add=(), remove=(), tag=None, headers=None):
        self.n += 1
        d = os.path.join(self.work, tag or ("c%d" % self.n))
        os.makedirs(d, exist_ok=True)
        base = os.path.basename(src_path)
        if text is None:
            scratch = src_path
        else:
            scratch = os.path.join(d, base)
            open(scratch, "w", newline="").write(text)
        for hn, ht in (headers or {}).items():
            q = os.path.join(d, lr2paths.include_name(hn, os.path.join(self.root, "src")))
            os.makedirs(os.path.dirname(q), exist_ok=True)
            open(q, "w", newline="").write(ht)
        obj = os.path.join(d, base + ".obj")
        if os.path.exists(obj):
            try:
                os.remove(obj)
            except OSError:
                obj = os.path.join(d, '%s.%d.obj' % (base, self.n))
        argv = self.cmd(src_path, scratch, obj, add, remove)
        p = subprocess.run(argv, cwd=d, capture_output=True, text=True, errors="replace",
                           creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0), timeout=300)
        self.last_log = p.stdout + p.stderr
        if p.returncode != 0 or not os.path.exists(obj):
            return None
        return obj

    def target(self, addr, src_path):
        t = self._tg.get(addr)
        if t is None:
            try:
                t = self.scorer.target_for(addr, self.prj.obj_of(src_path))
            except LookupError:
                t = False
            self._tg[addr] = t
        return t

    def score_unit(self, src_path, objpath, addrs=None, keep=False):
        obj = coff.Obj(objpath)
        out = {}
        for a in (addrs or self.funcs(src_path)):
            with LOCK:
                t = self.target(a, src_path)
            if not t:
                continue
            try:
                with LOCK:
                    _WIN.pop(a, None)
                    r = self.scorer.score_obj(t, obj=obj)  # reccmp's own (truncating) score
                    if r is not None and WINDOW_MODE == "fixed" and r["ratio"] < 1.0:
                        from reccmp.types import ImageId
                        omax = t.match.max_size(ImageId.ORIG)
                        w = max(_GSIZE.get(a, 0), t.match.size(ImageId.RECOMP) or 0)
                        _WIN[a] = min(w, omax) if omax else w
                        try:
                            r2 = self.scorer.score_obj(t, obj=obj)
                        finally:
                            _WIN.pop(a, None)
                        r["trunc_ratio"] = r["ratio"]
                        r["ratio"], r["effective"], r["result"] = r2["ratio"], r2["effective"], r2["result"]
            except Exception as e:  # pylint: disable=broad-except
                out[a] = (-1.0, False, None) if keep else (-1.0, False)
                continue
            if r is None:
                continue
            out[a] = (r["ratio"], r["effective"], r["result"]) if keep else (r["ratio"], r["effective"])
        return out

    def diff(self, addr, src_path, objpath):
        r = self.score_unit(src_path, objpath, [addr], keep=True).get(addr)
        if not r or r[2] is None:
            return "(missing)"
        return "%.4f%s\n%s" % (r[0], " eff" if r[1] else "", diff_text(r[2]))
