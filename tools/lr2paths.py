"""Machine-independent locations of the shared (non-git) material.

SHARED  : main checkout holding ghidra_out2/, notes/, iso/, extracted/ (env LR2_SHARED, else derived
          from this file's git checkout: for a worktree, the main checkout that owns it)
WT_ROOT : directory of worktrees (env LR2_WT_ROOT, else <SHARED>-wt)
EXTRACT : PS2 extraction dir (env LR2_PS2_EXTRACT, else <SHARED>-ps2-extract)
EXE     : original game executable under SHARED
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
