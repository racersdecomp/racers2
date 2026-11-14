#!/bin/bash
# Rebuild and compare against the original.
#   tools/cmp.sh [0xADDRESS]
# Environment:
#   LR2_BUILD  build directory name (default: build). Use a private one for parallel work.
#   LR2_ONLY   semicolon-separated source subset, e.g. "src/main.cpp;src/foo.cpp". When set, the
#              listed files and all headers are mirrored into <build>/view/src and compiled from
#              there, and reccmp only scans that mirror, so annotations in other people's files
#              (including other private stub copies) cannot interfere. Keep editing files in src/.
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$root/tools/env.sh"
bdir="$root/${LR2_BUILD:-build}"
mkdir -p "$bdir" && cd "$bdir" || exit 1
proj="$root"
srcdir="$root/src"
if [ -n "$LR2_ONLY" ]; then
  proj="$bdir/view"; srcdir="$proj/src"
  mkdir -p "$srcdir"
  keep=" "
  for h in "$root"/src/*.h; do cp -pu "$h" "$srcdir/"; keep="$keep$(basename "$h") "; done
  IFS=';' read -ra only <<< "$LR2_ONLY"
  for f in "${only[@]}"; do
    [ -f "$root/$f" ] || { echo "LR2_ONLY names a missing file: $f"; exit 1; }
    cp -pu "$root/$f" "$srcdir/"; keep="$keep$(basename "$f") "
  done
  for f in "$srcdir"/*; do case "$keep" in *" $(basename "$f") "*) ;; *) rm -f "$f";; esac; done
  cp -p "$root/reccmp-project.yml" "$proj/"
fi
# reccmp-user.yml (location of the original exe) is local-only; take it from the main checkout.
[ -f "$proj/reccmp-user.yml" ] || cp -p "$LR2_SHARED/reccmp-user.yml" "$proj/" || exit 1
cmake "$root" -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=RelWithDebInfo "-DDX8SDK_DIR=$(cygpath -m "$LR2_SHARED/tools/dx8sdk")" "-DLR2_ONLY=${LR2_ONLY}" "-DLR2_SRC_DIR=$(cygpath -m "$srcdir")" > cmake_configure.log 2>&1 || { cat cmake_configure.log; exit 1; }
w="$(cygpath -w "$bdir")"
printf 'project: %s\ntargets:\n  LEGORACERS2:\n    path: %s\LEGORacers2.exe\n    pdb: %s\LEGORacers2.pdb\n' "$(cygpath -w "$proj")" "$w" "$w" > reccmp-build.yml
if ! cmake --build . > build.log 2>&1; then grep -E "error|Error|fatal" build.log; echo "BUILD FAILED (see $bdir/build.log)"; exit 1; fi
grep -E "warning" build.log
if [ -n "$1" ]; then reccmp-reccmp --target LEGORACERS2 --verbose "$1" 2>&1 | sed 's/\x1b\[[0-9;]*m//g'
else reccmp-reccmp --target LEGORACERS2 2>&1 | sed 's/\x1b\[[0-9;]*m//g'; fi
