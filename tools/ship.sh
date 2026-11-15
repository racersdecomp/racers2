#!/bin/bash
# The coordinator's verify step as one command; see tools/ship.py. Serialised through slot pool "verify".
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$root/tools/env.sh"
export LR2_CPU_CLASS=verify   # its clean build draws from the CPU budget as the top class
exec python "$root/tools/slots.py" run verify 1 -- python "$root/tools/ship.py" "$@"
