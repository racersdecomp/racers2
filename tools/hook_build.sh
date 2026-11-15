#!/bin/bash
# Build the runtime test harness (lr2hook.dll + lr2launch.exe) in build-hook/ and generate its
# patch table. Does not touch build/ or the reccmp exe build.
#   tools/hook_build.sh            build + generate build-hook/lr2hook.tbl + static self-check
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$root/tools/env.sh"
bdir="$root/${LR2_HOOK_BUILD:-build-hook}"
mkdir -p "$bdir" && cd "$bdir" || exit 1
cmake "$root/hook" -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=RelWithDebInfo "-DDX8SDK_DIR=$(cygpath -m "$LR2_SHARED/tools/dx8sdk")" > cmake_configure.log 2>&1 || { cat cmake_configure.log; exit 1; }
if ! cmake --build . > build.log 2>&1; then grep -E "error|Error|fatal" build.log; echo "BUILD FAILED (see $bdir/build.log)"; exit 1; fi
[ -f "$bdir/lr2hook.txt" ] || cp "$root/hook/lr2hook.txt" "$bdir/lr2hook.txt"
python "$root/tools/hook_gen.py" --dll "$bdir/lr2hook.dll" --pdb "$bdir/lr2hook.pdb" --map "$bdir/lr2hook.map" \
  --orig "$LR2_SHARED/iso/install/LEGO Racers 2.exe" --src "$root/src" \
  --functions "$LR2_SHARED/ghidra_out2/functions.csv" --library "$LR2_SHARED/notes/library_functions.csv" \
  --out "$bdir/lr2hook.tbl" --report "$bdir/hook_report.txt" "$@"
