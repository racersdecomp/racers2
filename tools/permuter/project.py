"""Project facts for the permuter: exact compile command per source file (from CMake's NMake
makefiles in the build dir), source location of an annotated function, reccmp JSON, equiv JSON."""
import glob
import json
import os
import re
import subprocess


def shared_root(root):
    try:
        c = subprocess.run(["git", "-C", root, "rev-parse", "--path-format=absolute", "--git-common-dir"],
                           capture_output=True, text=True, check=False).stdout.strip()
        if c and os.path.isdir(os.path.join(os.path.dirname(c), "tools", "msvc600")):
            return os.path.dirname(c)
    except OSError:
        pass
    return root


class Project:
    def __init__(self, root, bdir):
        self.root = os.path.abspath(root)
        self.bdir = os.path.abspath(bdir)
        self.shared = shared_root(self.root)
        self.src = os.path.join(self.root, "src")
        self._flags = None
        self._rules = None

    # ---- compile command
    def _load(self):
        fm = open(os.path.join(self.bdir, "CMakeFiles", "lr2.dir", "flags.make")).read()
        flags = {}
        for k in ("CXX_DEFINES", "CXX_INCLUDES", "CXX_FLAGS", "C_DEFINES", "C_INCLUDES", "C_FLAGS"):
            m = re.search(r"^%s = ?(.*)$" % k, fm, re.M)
            flags[k] = m.group(1).strip() if m else ""
        self._flags = flags
        bm = open(os.path.join(self.bdir, "CMakeFiles", "lr2.dir", "build.make")).read()
        rules = {}
        for m in re.finditer(r"^ (/nologo .*?) /Fo(\S+) /Fd(\S+) -c (.+)$", bm, re.M):
            cmd, src = m.group(1), m.group(4).strip().strip(chr(34))   # quoted: paths with blanks
            rules[os.path.normcase(os.path.abspath(src))] = (cmd, m.group(2))
        self._rules = rules
        exe = re.search(r"^# compile CXX with (.*)$", fm, re.M)
        self.cl = exe.group(1).strip() if exe else "cl"

    def compile_cmd(self, src_path, scratch_src, obj_out):
        """argv to compile scratch_src exactly like src_path is compiled in the project build."""
        if self._rules is None:
            self._load()
        key = os.path.normcase(os.path.abspath(src_path))
        if key not in self._rules:
            raise LookupError("no compile rule for %s in %s" % (src_path, self.bdir))
        cmd, _ = self._rules[key]
        for k, v in self._flags.items():
            cmd = cmd.replace("$(%s)" % k, v)
        if "$(" in cmd:
            raise ValueError("unexpanded make variable in: " + cmd)
        return [self.cl] + split_cmd(cmd) + ["/Fo" + obj_out, "-c", scratch_src]

    def obj_of(self, src_path):
        if self._rules is None:
            self._load()
        _, obj = self._rules[os.path.normcase(os.path.abspath(src_path))]
        return os.path.join(self.bdir, obj)

    # ---- data
    def reccmp_json(self, refresh=False):
        p = os.path.join(self.bdir, "reccmp.json")
        exe = os.path.join(self.bdir, "LEGORacers2.exe")
        if refresh or not os.path.exists(p) or os.path.getmtime(p) < os.path.getmtime(exe):
            subprocess.run(["reccmp-reccmp", "--target", "LEGORACERS2", "--json", p, "--silent"], cwd=self.bdir,
                           capture_output=True, check=False)
        return json.load(open(p))["data"]

    def equiv_json(self):
        cands = sorted(glob.glob(os.path.join(self.shared, "notes", "equiv_full*.json")) +
                       glob.glob(os.path.join(self.root, "notes", "equiv_full*.json")),
                       key=lambda p: (int(re.search(r"(\d*)\.json$", p).group(1) or 0), os.path.getmtime(p)))
        if not cands:
            return None, {}
        p = cands[-1]
        d = json.load(open(p))
        return p, {int(r["address"], 16): r for r in d.get("results", [])}

    def functions_csv(self):
        import csv
        out = {}
        p = os.path.join(self.shared, "ghidra_out2", "functions.csv")
        if os.path.exists(p):
            with open(p, newline="") as fh:
                for row in csv.DictReader(fh):
                    try:
                        out[int(row["address"], 16)] = int(row["size"])
                    except (KeyError, ValueError):
                        pass
        return out


def split_cmd(s):
    out, cur, q = [], "", False
    for ch in s:
        if ch == '"':
            q = not q
        elif ch.isspace() and not q:
            if cur:
                out.append(cur)
            cur = ""
        else:
            cur += ch
    if cur:
        out.append(cur)
    return out
