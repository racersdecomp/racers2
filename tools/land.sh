#!/bin/bash
# see tools/land.py
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$root/tools/env.sh"
exec python "$root/tools/land.py" "$@"
