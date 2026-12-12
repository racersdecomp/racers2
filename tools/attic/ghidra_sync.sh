#!/bin/bash
# Import our names/types/signatures (from the recompiled build's PDB, via reccmp's own Ghidra importer) into a
# COPY of the original-exe Ghidra project, then re-decompile everything into $LR2_SHARED/ghidra_out3/.
#   tools/ghidra_sync.sh [--nobuild] [--noexport] [--cpu N]
# Inputs: $LR2_SHARED/ghidra_proj (never modified), build/LEGORacers2.{exe,pdb} (tools/cmp.sh is run first unless
# --nobuild). Output: $LR2_SHARED/ghidra_proj3 (synced project), $LR2_SHARED/ghidra_out3/{decomp.c,functions.csv},
# logs in ghidra_out3/import.log, export.log and a count summary on stdout.
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$root/tools/env.sh"
build=1; export_=1; cpu=6
while [ $# -gt 0 ]; do case "$1" in
  --nobuild) build=0;; --noexport) export_=0;; --cpu) cpu="$2"; shift;; *) echo "unknown arg $1"; exit 2;; esac; shift; done
export GHIDRA_INSTALL_DIR="$(cygpath -w "$LR2_SHARED/tools/ghidra_12.2_PUBLIC")"
export JAVA_HOME="$(cygpath -w "$LR2_SHARED/tools/jdk-25.0.5+8")"
export PATH="$LR2_SHARED/tools/jdk-25.0.5+8/bin:$PATH"
proj="$LR2_SHARED/ghidra_proj3"; out="$LR2_SHARED/ghidra_out3"; mkdir -p "$out"
t0=$(date +%s)
if [ $build = 1 ]; then LR2_BUILD=${LR2_BUILD:-build} "$root/tools/cmp.sh" > "$out/build.log" 2>&1 || { echo "build failed, see $out/build.log"; exit 1; }; fi
[ -f "$root/${LR2_BUILD:-build}/LEGORacers2.pdb" ] || { echo "no PDB: build first"; exit 1; }
rm -rf "$proj"; mkdir -p "$proj"; cp -r "$LR2_SHARED/ghidra_proj/lr2.gpr" "$LR2_SHARED/ghidra_proj/lr2.rep" "$proj/"
cd "$root/${LR2_BUILD:-build}"
LR2_CPU_CLASS=build "$root/tools/slots.sh" run - 20 --cpu "$cpu" --class build --quiet -- \
  env MSYS_NO_PATHCONV=1 "$LR2_SHARED/.venv/Scripts/python.exe" -m reccmp.ghidra.ghidra_import --target LEGORACERS2 --local-project-name lr2 \
    --local-project-dir "$(cygpath -w "$proj")" --file "LEGO Racers 2.exe" > "$out/import.log" 2>&1
rc=$?
t1=$(date +%s)
echo "import rc=$rc, $((t1-t0)) s"
grep -E "Successes|Failures|Functions changed" "$out/import.log"
echo "ERROR lines in import.log: $(grep -c "ERROR" "$out/import.log")"
[ $export_ = 1 ] || exit $rc
LR2_CPU_CLASS=build "$root/tools/slots.sh" run - 20 --cpu "$cpu" --class build --quiet -- \
  "$LR2_SHARED/tools/ghidra_12.2_PUBLIC/support/analyzeHeadless.bat" "$(cygpath -w "$proj")" lr2 \
    -process "LEGO Racers 2.exe" -noanalysis -scriptPath "$(cygpath -w "$root/tools/ghidra_scripts")" \
    -postScript ExportAll.java "$(cygpath -w "$out")" > "$out/export.log" 2>&1
echo "export rc=$? total $(( $(date +%s)-t0 )) s; functions: $(($(wc -l < "$out/functions.csv")-1)); named: $(grep -vc ',::FUN_|,FUN_|,thunk_FUN_\|,thunk_FUN_' "$out/functions.csv")"
