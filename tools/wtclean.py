#!/usr/bin/env python
"""Remove finished worktrees under ../lr2-wt (dry run by default).

  python tools/wtclean.py            # dry run: prints REMOVE / KEPT with reasons
  python tools/wtclean.py --apply    # copy scratch text files, remove worktrees, prune
  python tools/wtclean.py --orphans  # report dirs under ../lr2-wt that are not registered worktrees (never removes)
  ... --keep PATH                   # also keep this worktree (the merge-queue runner passes its own)

KEPT: protected tags, tags with a live worker (notes/headless/<tag>.json, pid alive - the check
`headless.py status` uses), tags with a PENDING/RUNNING merge-queue entry (notes/landq/e/*.json),
worktrees modified in the last 2 hours, dirty worktrees, branches/HEAD with commits not in `integration`.
LR2_HEADLESS_DIR / LR2_LANDQ override where those records are read (self-tests).
Before removal, small text and SOURCE files from build/scratch-*/ (EXT below, < 1 MB) are copied to
<main>/notes/scratch_keep/<tag>/; the dry run lists what would be lost: binaries (.exe/.dll) with no kept source of
the same stem (tr1: cmp5's st.exe/drv.exe tracer was lost that way), and source files over the size limit.
Branch refs are never deleted.
"""
import glob, json, os, re, subprocess, sys, shutil, time
from concurrent.futures import ThreadPoolExecutor

PROTECT = {"integrator", "verify", "eqrun", "wtc1", "kb1", "b107", "b108"}
EXT = (".py", ".txt", ".md", ".csv", ".patch", ".c", ".cpp", ".h", ".asm", ".bat", ".sh", ".ps1", ".json", ".tsv")
SRC = (".c", ".cpp", ".asm", ".h")       # what a scratch .exe/.dll could have been built from
BIN = (".exe", ".dll")
MAXSZ = 1024 * 1024
RECENT_S = 2 * 3600                     # a worktree with files touched this recently is still in use


import lr2common  # the shared helpers (sco36)


def git(path, *a):
    rc, out, err = lr2common.git_rc(*a, cwd=path)
    return subprocess.CompletedProcess(['git'] + list(a), rc, out, err)
def live_pids():
    """Every pid in tasklist, in one call (like qrunning.py; 1100 json files rule out one call per pid).
    None when tasklist is unavailable (then pid_alive falls back to os.kill)."""
    if os.name != "nt":
        return None
    try:
        out = subprocess.run(["tasklist", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    except OSError:
        return None
    pids = set()
    for line in out.splitlines():
        f = [x.strip('"') for x in line.split('","')]
        if len(f) > 1:
            pids.add(f[1])
    return pids


def pid_alive(pid, pids=None):
    """Same liveness check as headless.py alive(): the pid exists in tasklist. Deliberately conservative:
    a reused pid only keeps a tree longer, it never removes a live one."""
    try:
        pid = int(pid)
    except (TypeError, ValueError):
        return False
    if pid <= 0:
        return False
    if pids is not None:
        return str(pid) in pids
    if os.name != "nt":
        try:
            os.kill(pid, 0)
            return True
        except OSError:
            return False
    out = subprocess.run(["tasklist", "/FI", "PID eq %d" % pid, "/NH"], capture_output=True, text=True).stdout
    return str(pid) in out


def live_worker_tags(headless_dir, pids):
    """tags whose notes/headless/<tag>.json records a live pid"""
    tags = set()
    for p in glob.glob(os.path.join(headless_dir, "*.json")):
        try:
            st = json.load(open(p, encoding="utf-8"))
        except (OSError, ValueError):
            continue
        if pid_alive(st.get("pid"), pids):
            tags.add(os.path.splitext(os.path.basename(p))[0])
    return tags


def queued_tags(landq_dir):
    """tags with a PENDING or RUNNING merge-queue entry"""
    tags = set()
    for p in glob.glob(os.path.join(landq_dir, "e", "*.json")):
        try:
            e = json.load(open(p, encoding="utf-8"))
        except (OSError, ValueError):
            continue
        if e.get("status") in ("PENDING", "RUNNING"):
            t = re.sub(r"^(refs/heads/)?(w/)?", "", e.get("branch") or "")
            if t:
                tags.add(t)
    return tags


def modified_within(path, seconds):
    """True if a file under path was touched in the last `seconds` (streams; stops at the first hit).
    Files with more than one hard link are skipped: build objects are hardlinked to the machine-wide object
    cache, so their inode mtime moves whenever ANYONE builds - counting them would mark every worktree as
    modified. A real edit or a fresh (uncached) build writes a single-linked file."""
    cutoff = time.time() - seconds
    for root, _, files in os.walk(path):
        for f in files:
            try:
                st = os.stat(os.path.join(root, f))
            except OSError:
                continue
            if st.st_mtime >= cutoff and st.st_nlink <= 1:
                return True
    return False


def tree_size_newest(path):
    total, newest = 0, 0.0
    for root, _, files in os.walk(path):
        for f in files:
            try:
                st = os.stat(os.path.join(root, f))
            except OSError:
                continue
            total += st.st_size
            newest = max(newest, st.st_mtime)
    return total, newest


def main():
    args = sys.argv[1:]
    apply = "--apply" in args
    orphans = "--orphans" in args
    keep_extra = set()
    for i, a in enumerate(args):
        if a == "--keep" and i + 1 < len(args):
            keep_extra.add(os.path.normcase(os.path.normpath(os.path.abspath(args[i + 1]))))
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

    if orphans:
        reg = {os.path.normcase(os.path.normpath(p)) for p in cands}
        rows = []
        for name in sorted(os.listdir(wtroot)):
            p = os.path.join(os.path.dirname(main_co), "lr2-wt", name)
            if not os.path.isdir(p) or os.path.normcase(os.path.normpath(p)) in reg:
                continue
            sz, mt = tree_size_newest(p)
            rows.append((name, sz, mt))
        total = sum(r[1] for r in rows)
        newest = max(rows, key=lambda r: r[2]) if rows else None
        print("orphans %d  total %.2f GB  newest %s (%s)" % (
            len(rows), total / 1e9, newest[0] if newest else "-",
            time.strftime("%Y-%m-%d %H:%M", time.localtime(newest[2])) if newest else "-"))
        for name, sz, mt in rows:
            print("  %-20s %10.1f MB  %s" % (name, sz / 1e6, time.strftime("%Y-%m-%d %H:%M", time.localtime(mt))))
        return

    headless_dir = os.environ.get("LR2_HEADLESS_DIR") or os.path.join(main_co, "notes", "headless")
    landq_dir = os.environ.get("LR2_LANDQ") or os.path.join(main_co, "notes", "landq")
    pids = live_pids()
    live = live_worker_tags(headless_dir, pids)
    queued = queued_tags(landq_dir)

    def classify(path):
        tag = os.path.basename(path)
        if tag in PROTECT or os.path.normcase(os.path.normpath(path)) in keep_extra:
            return path, "KEPT", "protected"
        if not os.path.isdir(path):
            return path, "REMOVE", "missing dir (prune)"
        if tag in live:
            return path, "KEPT", "live worker"
        if tag in queued:
            return path, "KEPT", "merge-queue entry"
        st = git(path, "status", "--porcelain")
        if st.returncode != 0:
            return path, "KEPT", "git status failed"
        if st.stdout.strip():
            return path, "KEPT", "uncommitted changes"
        if modified_within(path, RECENT_S):
            return path, "KEPT", "modified <2h"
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
