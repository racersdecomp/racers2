#!/usr/bin/env python
"""Remove finished worktrees under ../lr2-wt (dry run by default).

  python tools/wtclean.py            # dry run: prints REMOVE / KEPT with reasons
  python tools/wtclean.py --apply    # copy scratch text files, remove worktrees, prune

KEPT: protected tags, dirty worktrees, branches/HEAD with commits not in `integration`.
Before removal, small text and SOURCE files from build/scratch-*/ (EXT below, < 1 MB) are copied to
<main>/notes/scratch_keep/<tag>/; the dry run lists what would be lost: binaries (.exe/.dll) with no kept source of
the same stem (tr1: cmp5's st.exe/drv.exe tracer was lost that way), and source files over the size limit.
Branch refs are never deleted.
"""
import os, subprocess, sys, shutil
from concurrent.futures import ThreadPoolExecutor

PROTECT = {"integrator", "verify", "eqrun", "wtc1", "kb1", "b107", "b108"}
EXT = (".py", ".txt", ".md", ".csv", ".patch", ".c", ".cpp", ".h", ".asm", ".bat", ".sh", ".ps1", ".json", ".tsv")
SRC = (".c", ".cpp", ".asm", ".h")       # what a scratch .exe/.dll could have been built from
BIN = (".exe", ".dll")
MAXSZ = 1024 * 1024


def git(path, *a):
    return subprocess.run(["git", "-C", path] + list(a), capture_output=True, text=True)


def main():
    apply = "--apply" in sys.argv
    here = os.path.dirname(os.path.abspath(__file__))
    common = git(here, "rev-parse", "--path-format=absolute", "--git-common-dir").stdout.strip()
    main_co = os.path.dirname(os.path.normpath(common))
    wtroot = os.path.normcase(os.path.normpath(os.path.join(os.path.dirname(main_co), "lr2-wt")))
    out = git(main_co, "worktree", "list", "--porcelain").stdout
    cands = []
    for blk in out.split("\n\n"):
        p = [l for l in blk.splitlines() if l.startswith("worktree ")]
        if not p:
            continue
        path = os.path.normpath(p[0][9:])
        if os.path.normcase(os.path.dirname(path)) == wtroot:
            cands.append(path)

    def classify(path):
        tag = os.path.basename(path)
        if tag in PROTECT:
            return path, "KEPT", "protected"
        if not os.path.isdir(path):
            return path, "REMOVE", "missing dir (prune)"
        st = git(path, "status", "--porcelain")
        if st.returncode != 0:
            return path, "KEPT", "git status failed"
        if st.stdout.strip():
            return path, "KEPT", "uncommitted changes"
        anc = git(path, "merge-base", "--is-ancestor", "HEAD", "integration")
        if anc.returncode == 1:
            return path, "KEPT", "unlanded commits"
        if anc.returncode != 0:
            return path, "KEPT", "ancestor check failed"
        return path, "REMOVE", "landed"

    with ThreadPoolExecutor(8) as ex:
        res = list(ex.map(classify, cands))
    rem = [r for r in res if r[1] == "REMOVE"]
    kept = [r for r in res if r[1] == "KEPT"]
    for path, _, why in kept:
        print("KEPT   %-14s %s" % (os.path.basename(path), why))
    print("candidates %d  remove %d  kept %d" % (len(res), len(rem), len(kept)))
    if not apply:
        print("dry run; first removals:", ", ".join(os.path.basename(r[0]) for r in rem[:15]))
    keep_root = os.path.join(main_co, "notes", "scratch_keep")

    def scan(path):
        """(files to keep [(src, rel)], warnings) for one worktree's build/scratch-*/."""
        keep, warn, bins, stems = [], [], [], set()
        b = os.path.join(path, "build")
        if not os.path.isdir(b):
            return keep, warn
        for d in os.listdir(b):
            if not d.startswith("scratch-"):
                continue
            for root, _, files in os.walk(os.path.join(b, d)):
                for f in files:
                    fp = os.path.join(root, f)
                    low = f.lower()
                    stem = os.path.join(root, os.path.splitext(low)[0])
                    try:
                        sz = os.path.getsize(fp)
                    except OSError as e:
                        warn.append("cannot stat %s: %s" % (fp, e))
                        continue
                    if low.endswith(EXT):
                        if sz < MAXSZ:
                            keep.append((fp, os.path.relpath(fp, b)))
                            if low.endswith(SRC):
                                stems.add(stem)
                        elif low.endswith(SRC):
                            warn.append("source over %d KB NOT kept: %s" % (MAXSZ // 1024, fp))
                    elif low.endswith(BIN):
                        bins.append((fp, stem))
        for fp, stem in bins:
            if stem not in stems:
                warn.append("binary without kept source (lost on removal): %s" % fp)
        return keep, warn

    for path, _, _ in rem:
        for w in scan(path)[1]:
            print("WARN   %-14s %s" % (os.path.basename(path), w))
    if not apply:
        return
    done = 0
    for path, _, _ in rem:
        tag = os.path.basename(path)
        for fp, rel in scan(path)[0]:
            dst = os.path.join(keep_root, tag, rel)
            try:
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                shutil.copy2(fp, dst)
            except OSError as e:
                print("COPY FAILED %s: %s" % (fp, e))
        r = git(main_co, "worktree", "remove", "--force", "--force", path)
        if r.returncode != 0 and os.path.isdir(path):
            shutil.rmtree(path, ignore_errors=True)
        done += 1
        if done % 25 == 0:
            print("removed %d/%d" % (done, len(rem)), flush=True)
    git(main_co, "worktree", "prune")
    print("removed %d, pruned" % done)


main()
