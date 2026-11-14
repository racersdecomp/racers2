#!/bin/bash
# Rebuild and compare against the original. usage: tools/cmp.sh [0xADDRESS]
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$root/tools/env.sh"
cd "$root/build" || exit 1
cmake --build . 2>&1 | grep -E "error|warning|Error" 
if [ -n "$1" ]; then reccmp-reccmp --target LEGORACERS2 --verbose "$1" 2>&1 | sed 's/\x1b\[[0-9;]*m//g'
else reccmp-reccmp --target LEGORACERS2 2>&1 | sed 's/\x1b\[[0-9;]*m//g'; fi
