#!/bin/bash
# Build the runtime test harness (lr2hook.dll + lr2launch.exe) in build-hook/ and generate its
# patch table. Does not touch build/ or the reccmp exe build.
#   tools/hook_build.sh            build + generate build-hook/lr2hook.tbl + static self-check
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$root/tools/env.sh"
bdir="$root/${LR2_HOOK_BUILD:-build-hook}"
mkdir -p "$bdir" && cd "$bdir" || exit 1
t0=$(date +%s)
cmake "$root/hook" -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=RelWithDebInfo "-DDX8SDK_DIR=$(cygpath -m "$LR2_SHARED/tools/dx8sdk")" > cmake_configure.log 2>&1 || { cat cmake_configure.log; exit 1; }
# Like tools/cmp.sh: compile under the machine-wide "build" slot pool (tools/slots.py), LR2_PJOBS objects at a
# time with tools/pbuild.py (same cl command lines as nmake), then link with cmake --build. A rebuild after a
# header change (most of src/) takes minutes instead of tens of minutes. LR2_NOSLOT=1 skips the pool.
pj="${LR2_PJOBS:-4}"; units="${LR2_BUILD_UNITS:-8}"
# Object cache (tools/pbuild.py, notes/tooling.md "Object cache"): restore cached objects BEFORE queueing for a slot; only
# what is left is compiled inside it. The hook DLL has its own command lines (separate keys, same mechanism).
# An incremental rebuild of a few objects (or one served entirely from the cache) takes one unit of the pool.
mkdir -p "$bdir/tmp"; export TEMP="$(cygpath -w "$bdir/tmp")" TMP="$(cygpath -w "$bdir/tmp")"
rm -f "$bdir/objcache.stat" "$bdir/pbuild.log" "$bdir/pbuild.out"
left=$(python "$root/tools/pbuild.py" --restore-only -j 8 -l "$bdir/pbuild.log" --stats "$bdir/objcache.stat" 2>>"$bdir/pbuild.log" | sed -n 's/^remaining //p')
[ -n "$left" ] || left=99
[ -z "$LR2_PJOBS" ] && [ "$left" -le 2 ] && pj=1
build_cmd() { mkdir -p "$bdir/tmp"; export TEMP="$(cygpath -w "$bdir/tmp")" TMP="$(cygpath -w "$bdir/tmp")"; python "$root/tools/pbuild.py" -j "$pj" -l "$bdir/pbuild.log" --stats "$bdir/objcache.stat" > "$bdir/pbuild.out" 2>&1; cmake --build . > build.log 2>&1; }
export -f build_cmd; export pj bdir root
if [ -n "$LR2_NOSLOT" ] || [ ! -f "$root/tools/slots.py" ]; then build_cmd; else python "$root/tools/slots.py" run build "$units" --weight "$pj" --cpu "$((pj > 1 ? pj : 2))" --class "${LR2_CPU_CLASS:-build}" -- bash -c build_cmd; fi
rc=$?; [ -s "$bdir/pbuild.out" ] && grep -E "^(objcache:|pbuild:)" "$bdir/pbuild.out"
if [ $rc != 0 ]; then grep -E "error|Error|fatal" build.log; echo "BUILD FAILED (see $bdir/build.log)"; exit 1; fi
t1=$(date +%s); echo "timing: compile+link $((t1 - t0)) s"
[ -f "$bdir/lr2hook.txt" ] || cp "$root/hook/lr2hook.txt" "$bdir/lr2hook.txt"
# hook_gen's reccmp project needs reccmp-user.yml (original exe path; local-only, as in cmp.sh).
[ -f "$root/reccmp-user.yml" ] || cp -p "$LR2_SHARED/reccmp-user.yml" "$root/" || exit 1
python "$root/tools/hook_gen.py" --dll "$bdir/lr2hook.dll" --pdb "$bdir/lr2hook.pdb" --map "$bdir/lr2hook.map" \
  --orig "$LR2_SHARED/iso/install/LEGO Racers 2.exe" --src "$root/src" \
  --functions "$LR2_SHARED/ghidra_out2/functions.csv" --library "$LR2_SHARED/notes/library_functions.csv" \
  --out "$bdir/lr2hook.tbl" --report "$bdir/hook_report.txt" "$@"
rc=$?; echo "timing: total $(( $(date +%s) - t0 )) s"; exit $rc
