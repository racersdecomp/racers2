#!/bin/bash
# One-command rename batch: apply + build (fixing call sites from compile errors) + score gate.
#   bash tools/ps2rename_batch.sh SELECTOR...      e.g.  --root cObject    or   --class cFoo   or   --unit foo.cpp
# Add --medium to include MEDIUM pairs. Run from the worktree root on a CLEAN tree (git status shows no src changes).
# Baseline: build/ps2rename_base.json (made on first use from the unchanged tree; delete it after you rebase).
# Result: last line `GATE PASS` or `GATE FAIL ...`. On FAIL read build/ps2rename_gate.txt, then decide per rules_rn.md.
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root" || exit 2
source tools/env.sh >/dev/null 2>&1
export LR2_PBUILD_KEEPGOING=1
base=build/ps2rename_base.json
if [ -n "$(git status --short src tools/stub_addresses.txt)" ]; then echo "GATE FAIL: src is not clean"; exit 2; fi
if [ ! -f $base ]; then
  tools/cmp.sh > build/ps2rename_cmp0.log 2>&1 || { echo "GATE FAIL: baseline build"; exit 2; }
  cp build/reccmp.json $base
fi
rm -f build/ps2rename_ledger.tsv
python tools/ps2rename.py "$@" --apply | tee build/ps2rename_apply.txt | tail -400 | grep -v "^RENAME\|^FAMILY" 
n=$(grep -c "^RENAME\|^FAMILY" build/ps2rename_apply.txt)
echo "renames applied: $n"
[ "$n" = 0 ] && { echo "GATE PASS (nothing to do)"; exit 0; }
for i in $(seq 1 60); do
  tools/cmp.sh > build/ps2rename_cmp.log 2>&1
  e=$(grep -c "error C" build/build.log)
  if [ "$e" = 0 ]; then break; fi
  r=$(python tools/ps2rename.py --fix-log build/build.log --apply | tail -1)
  if [ "$r" = "FIXED 0 call sites" ] && grep -q "Permission denied" build/build.log && [ "${retry:-0}" -lt 4 ]; then
    retry=$(( ${retry:-0} + 1 )); sleep 5; continue   # transient: the compiler could not write an object file
  fi
  if [ "$r" = "FIXED 0 call sites" ]; then
    echo "GATE FAIL: unresolved compile errors:"; grep "error C" build/build.log | head -5; exit 1
  fi
done
if [ "$e" != 0 ]; then echo "GATE FAIL: still compile errors after $i rounds"; exit 1; fi
python tools/scorediff.py $base build/reccmp.json > build/ps2rename_gate.txt
tail -1 build/ps2rename_gate.txt
if grep -q "SCOREDIFF changed=0" build/ps2rename_gate.txt; then echo "GATE PASS"; exit 0; fi
echo "GATE FAIL: score changes, see build/ps2rename_gate.txt"; head -8 build/ps2rename_gate.txt; exit 1
