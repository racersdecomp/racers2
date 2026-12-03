#!/bin/bash
# bash tools/ps2rename_try.sh LABEL SELECTOR...   -> runs ps2rename_batch.sh; PASS: commit "ps2rename: LABEL"; FAIL: revert src.
# Last output line: `TRY LABEL PASS <n renames>` or `TRY LABEL FAIL <reason>` (also appended to build/ps2rename_try.log).
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root" || exit 2
label="$1"; shift
out=$(bash tools/ps2rename_batch.sh "$@" 2>&1)
last=$(echo "$out" | tail -1)
n=$(echo "$out" | grep "^renames applied" | sed 's/.*: //')
if echo "$last" | grep -q "^GATE PASS"; then
  if [ "$n" != 0 ]; then
    git add -A src tools/stub_addresses.txt
    git commit -q -m "ps2rename: $label ($n renames)"
  fi
  r="TRY $label PASS $n"
else
  git checkout -- src tools/stub_addresses.txt
  r="TRY $label FAIL $(echo "$out" | grep -E "^GATE FAIL|^CHANGED" | head -3 | tr '\n' ' ' | cut -c1-300)"
fi
echo "$r" | tee -a build/ps2rename_try.log
