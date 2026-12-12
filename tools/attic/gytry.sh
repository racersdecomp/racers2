#!/bin/bash
# gytry: build one /Gy variant in a private build directory and print what moves against the main build.
#   tools/gytry.sh "<list>" [base-cmp-output]
#     <list>   ;-separated source names compiled WITHOUT /Gy (replaces LR2_NOGY_SOURCES for this build), or "none"
#     base     a saved tools/cmp.sh output to diff the 100% list against (default: build/scratch-gy/base.txt, made
#              from the main build directory on first use)
# Prints: exact count, functions lost / gained at 100%, the layoutscore code lines (order / extent steps, displaced),
# and the ICF survivor count in the original's unit (icfwhatif units). Build dir: build-gy/ (LR2_GYBUILD to change).
# Run tools/gyscan.py first: it lists the units with positive /Gy evidence and every kept-apart identical pair.
set -u
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root" || exit 1
list="${1:?usage: tools/gytry.sh \"a.cpp;b.cpp\"|none [base cmp output]}"
bd="${LR2_GYBUILD:-build-gy}"
mkdir -p build/scratch-gy
base="${2:-build/scratch-gy/base.txt}"
if [ ! -f "$base" ]; then
  echo "gytry: no base output, running tools/cmp.sh on the main build first"
  tools/cmp.sh > "$base" 2>&1
fi
tag="$(echo "$list" | tr -c 'A-Za-z0-9\n' '_' | cut -c1-80)"
out="build/scratch-gy/$tag.txt"
LR2_NOGY="$list" LR2_BUILD="$bd" tools/cmp.sh > "$out" 2>&1
tail -3 "$out" | head -2
python tools/gytry_diff.py "$base" "$out"
python tools/layoutscore.py --build "$bd" 2>/dev/null | grep -E "original distance|in original order|steps by cause|units with no step"
LR2_BUILD="$bd" python tools/icfwhatif.py base | head -1
LR2_BUILD="$bd" python tools/icfwhatif.py units | tail -1
