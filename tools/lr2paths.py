"""Machine-independent locations of the shared (non-git) material.

SHARED  : main checkout holding ghidra_out2/, notes/, iso/, extracted/ (env LR2_SHARED, else derived
          from this file's git checkout: for a worktree, the main checkout that owns it)
WT_ROOT : directory of worktrees (env LR2_WT_ROOT, else <SHARED>-wt)
EXTRACT : PS2 extraction dir (env LR2_PS2_EXTRACT, else <SHARED>-ps2-extract)
EXE     : original game executable under SHARED

Source tree (op319, 2026-12-21): the units live in src/Game Code/<folder>/ and src/Engine/<folder>/, file names have
spaces, and base names are unique over the whole tree, so a UNIT is still named by its base name ("Load World.cpp").
Never build a source path with os.path.join(ROOT, 'src', unit) or glob src/*.cpp; use
  srcfile(name)      absolute path of a unit or header; takes a base name, a path, an include spelling
                     ("Engine/Core/Memory.h"), an object name or a pre-rename name ("app.cpp"; tools/filenames.tsv)
  srcrel(name)       the same, relative to the repo root with '/' (git paths)
  unit_name(name)    its base name
  src_files('.cpp', '.h')   absolute paths of all sources (not src/xiphgap/); src_names(...): their base names
  objfile(bdir, unit)       the unit's object file in a build directory (CMake turns spaces into '_')
  unit_of_obj('Load_World.cpp.obj')   'Load World.cpp'
All take srcdir= for a mirror of src/ (build/srcsnap/src, a scratch copy).
  python tools/lr2paths.py rel NAME ...     print srcrel of each name (shell scripts)
  python tools/lr2paths.py list [.cpp ...]  every source file, relative to the repo root
"""
import os

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def _derive():
    g = os.path.join(REPO, ".git")
    if os.path.isfile(g):
        try:
            line = open(g).read().strip()
            if line.startswith("gitdir:"):
                gd = os.path.normpath(os.path.join(REPO, line[7:].strip()))
                return os.path.dirname(os.path.dirname(os.path.dirname(gd)))
        except OSError:
            pass
    return REPO


SHARED = os.environ.get("LR2_SHARED") or _derive()
WT_ROOT = os.environ.get("LR2_WT_ROOT") or SHARED + "-wt"
EXTRACT = os.environ.get("LR2_PS2_EXTRACT") or SHARED + "-ps2-extract"
EXE = os.path.join(SHARED, "iso", "install", "LEGO Racers 2.exe")

SRC = os.path.join(REPO, "src")
SRC_ROOTS = ("Game Code", "Engine")
_index = {}
_old = None


def src_files(*exts, srcdir=None):
    """absolute paths of the game sources under srcdir (default src/), sorted; exts default .cpp, .h, .c"""
    top = srcdir or SRC
    exts = tuple(exts) or (".cpp", ".h", ".c")
    out = []
    try:
        out = [os.path.join(top, n) for n in os.listdir(top)
               if n.lower().endswith(exts) and os.path.isfile(os.path.join(top, n))]
    except OSError:
        pass
    for r in SRC_ROOTS:
        for dp, _, fns in os.walk(os.path.join(top, r)):
            out += [os.path.join(dp, n) for n in fns if n.lower().endswith(exts)]
    return sorted(out, key=lambda p: os.path.basename(p).lower())


def src_names(*exts, srcdir=None):
    return [os.path.basename(p) for p in src_files(*exts, srcdir=srcdir)]


def old_names():
    """{old base name: new base name} of the 2026-12-21 rename and later rows (tools/filenames.tsv)"""
    global _old
    if _old is None:
        _old = {}
        try:
            with open(os.path.join(REPO, "tools", "filenames.tsv"), encoding="utf-8") as f:
                for ln in f:
                    c = ln.rstrip("\r\n").split("\t")
                    if len(c) >= 2 and not ln.startswith("#"):
                        a, b = os.path.basename(c[0]).lower(), os.path.basename(c[1])
                        for k, v in list(_old.items()):
                            if v.lower() == a:
                                _old[k] = b
                        _old[a] = b
        except OSError:
            pass
    return _old


def _lookup(top, base):
    key = os.path.normcase(os.path.abspath(top))
    idx = _index.get(key)
    if idx is None or (base in idx and not os.path.exists(idx[base])):   # a miss does not rescan (maps name many objects)
        idx = _index[key] = {os.path.basename(p).lower(): p for p in src_files(".cpp", ".h", ".c", ".inl", srcdir=top)}
    if base not in idx and os.path.isfile(os.path.join(top, base)):   # written after the scan (scratch mirrors)
        idx[base] = os.path.join(top, base)
    return idx.get(base)


def srcfile(name, srcdir=None):
    """absolute path of a source file; an existing file outside src/ is returned as it is; an unknown name gives the
    (nonexistent) path src/<name>, so callers report the missing file as before"""
    top = srcdir or SRC
    n = str(name)
    if os.path.isabs(n) and os.path.isfile(n):
        return os.path.normpath(n)
    base = os.path.basename(n.replace("\\", "/"))
    if base.lower().endswith(".obj"):
        base = base[:-4]
    b = base.lower()
    p = _lookup(top, b) or (_lookup(top, b.replace("_", " ")) if "_" in b else None)
    if not p and b in old_names():
        p = _lookup(top, old_names()[b].lower())
    if p:
        return p
    if os.path.isfile(n):
        return os.path.abspath(n)
    return os.path.join(top, n[4:] if n.replace("\\", "/").startswith("src/") else n)


def srcrel(name, srcdir=None):
    top = os.path.dirname(os.path.abspath(srcdir or SRC))
    return os.path.relpath(srcfile(name, srcdir), top).replace("\\", "/")


def include_name(path, srcdir=None):
    """the spelling of a header in an #include line: its path below src/"""
    return srcrel(path, srcdir).split("/", 1)[1]


def unit_name(name):
    return os.path.basename(srcfile(name))


def src_rev(rev, name):
    """'REV:path' for git show: the file's path at that revision (old name and place before the rename)"""
    import subprocess
    rel = srcrel(name)
    base = os.path.basename(rel).lower()
    for cand in [rel] + ["src/" + k for k, v in old_names().items() if v.lower() == base]:
        s = "%s:%s" % (rev, cand)
        if subprocess.run(["git", "cat-file", "-e", s], cwd=REPO, capture_output=True).returncode == 0:
            return s
    return "%s:%s" % (rev, rel)


def objfile(bdir, unit):
    return os.path.join(bdir, "CMakeFiles", "lr2.dir", *srcrel(unit).replace(" ", "_").split("/")) + ".obj"


def unit_of_obj(obj):
    """source base name of an object (path, or the name in LINK's map with or without a 'lib:' prefix)"""
    b = os.path.basename(str(obj).replace("\\", "/")).split(":")[-1]
    if b.lower().endswith(".obj"):
        b = b[:-4]
    p = _lookup(SRC, b.lower()) or _lookup(SRC, b.lower().replace("_", " "))
    return os.path.basename(p) if p else b


if __name__ == "__main__":
    import sys
    if sys.argv[1:2] == ["rel"]:
        for a in sys.argv[2:]:
            print(srcrel(a))
    elif sys.argv[1:2] == ["list"]:
        for p in src_files(*sys.argv[2:]):
            print(os.path.relpath(p, REPO).replace("\\", "/"))
    else:
        sys.exit(__doc__)
