"""Is <build>/LEGORacers2.exe built from the sources now in this tree? (rep8)

rep7 (2026-12-10) got two false standalone FAILs from tools/rtgate.sh: the standalone checks run whatever exe the last
tools/cmp.sh linked, and that was a variant build, not the tree under test. A full tools/cmp.sh copies every source it
compiles into <build>/srcsnap/ (fs2) and moves it into place only after a successful link, so the snapshot IS the source
of the exe. This compares it, byte for byte, with the live tree (src/**/*.cpp|.c|.h; src/stubs_auto.cpp is skipped: the
build regenerates it).

  from exefresh import stale     # stale(build=None) -> list of reasons, empty = the exe matches the tree
  python tools/exefresh.py [--build DIR]           exit 0 fresh, 1 stale (reasons printed)
"""
import filecmp
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXTS = (".cpp", ".c", ".h")
SKIP = {os.path.join("src", "stubs_auto.cpp")}


def _sources(top):
    out = set()
    base = os.path.join(top, "src")
    for d, _, files in os.walk(base):
        for f in files:
            if f.endswith(EXTS):
                rel = os.path.relpath(os.path.join(d, f), top)
                if rel not in SKIP:
                    out.add(rel)
    return out


def stale(build=None):
    build = build or os.path.join(ROOT, os.environ.get("LR2_BUILD", "build"))
    exe = os.path.join(build, "LEGORacers2.exe")
    snap = os.path.join(build, "srcsnap")
    if not os.path.exists(exe):
        return ["no %s" % exe]
    if not os.path.isdir(snap):
        return ["no %s (not a full tools/cmp.sh build)" % snap]
    live, built = _sources(ROOT), _sources(snap)
    why = ["%s: not in the build" % f for f in sorted(live - built)]
    why += ["%s: deleted since the build" % f for f in sorted(built - live)]
    why += ["%s: changed since the build" % f for f in sorted(live & built)
            if not filecmp.cmp(os.path.join(ROOT, f), os.path.join(snap, f), shallow=False)]
    return why


if __name__ == "__main__":
    b = None
    if "--build" in sys.argv:
        b = sys.argv[sys.argv.index("--build") + 1]
    w = stale(b)
    for x in w[:20]:
        print("stale: " + x)
    if len(w) > 20:
        print("stale: ... %d more" % (len(w) - 20))
    print("exefresh: " + ("STALE" if w else "exe matches the tree"))
    sys.exit(1 if w else 0)
