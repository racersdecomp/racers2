#!/bin/bash
# Print the Ghidra pseudo-C of one original function.
#   tools/ghidra_fn.sh 0x4a1230 [--old]     --old: ghidra_out2 (raw, untyped) instead of ghidra_out3 (our names/types)
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$root/tools/env.sh"
dir=ghidra_out3; a=""
for x in "$@"; do case "$x" in --old) dir=ghidra_out2;; *) a="$x";; esac; done
[ -n "$a" ] || { echo "usage: tools/ghidra_fn.sh 0xADDR [--old]"; exit 2; }
a=${a#0x}; a=$(printf '%08x' "0x$a")
f="$LR2_SHARED/$dir/decomp.c"
[ -f "$f" ] || { echo "missing $f (run tools/ghidra_sync.sh)"; exit 1; }
awk -v a="$a" 'BEGIN{IGNORECASE=1} /^\/\/ ===== FUNCTION /{p=($4==a)} p' "$f"
