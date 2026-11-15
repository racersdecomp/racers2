#!/bin/bash
# The coordinator's verify step as one command; see tools/ship.py. Serialised through slot pool "verify".
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$root/tools/env.sh"
exec python "$root/tools/slots.py" run verify 1 -- python "$root/tools/ship.py" "$@"
