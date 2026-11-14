#!/bin/bash
# Rebuild and compare against the original.
#   tools/cmp.sh [0xADDRESS]
# Environment:
#   LR2_BUILD  build directory name (default: build). Use a private one for parallel work.
#   LR2_ONLY   semicolon-separated source subset for a new build dir, e.g. "src/main.cpp;src/foo.cpp"
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$root/tools/env.sh"
bdir="$root/${LR2_BUILD:-build}"
if [ ! -f "$bdir/Makefile" ]; then
  mkdir -p "$bdir" && cd "$bdir" || exit 1
  cmake "$root" -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=RelWithDebInfo "-DLR2_ONLY=${LR2_ONLY}" > cmake_configure.log 2>&1 || { cat cmake_configure.log; exit 1; }
fi
cd "$bdir" || exit 1
w="$(cygpath -w "$bdir")"
printf 'project: %s\ntargets:\n  LEGORACERS2:\n    path: %s\LEGORacers2.exe\n    pdb: %s\LEGORacers2.pdb\n' "$(cygpath -w "$root")" "$w" "$w" > reccmp-build.yml
if ! cmake --build . > build.log 2>&1; then grep -E "error|Error|fatal" build.log; echo "BUILD FAILED (see $bdir/build.log)"; exit 1; fi
grep -E "warning" build.log
if [ -n "$1" ]; then reccmp-reccmp --target LEGORACERS2 --verbose "$1" 2>&1 | sed 's/\x1b\[[0-9;]*m//g'
else reccmp-reccmp --target LEGORACERS2 2>&1 | sed 's/\x1b\[[0-9;]*m//g'; fi
