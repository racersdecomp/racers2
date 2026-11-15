#!/bin/bash
# see tools/ship.py
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$root/tools/env.sh"
exec python "$root/tools/ship.py" "$@"
