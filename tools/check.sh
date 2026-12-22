#!/bin/bash
# The check to run before pushing: build, compare the exe's SHA-256 with the original's (tools/build.py) and check the
# README's reccmp claim on that build (tools/claimcheck.py). Exit status 0 only when all of it passes.
#   tools/check.sh          (Linux with Wine, or Git Bash on Windows)
cd "$(dirname "${BASH_SOURCE[0]}")/.." || exit 1
py=python
[ "$(uname -s)" != Linux ] || py=python3
rm -f build-exe/reccmp.json   # never judge the report of an earlier build
"$py" tools/build.py && "$py" tools/claimcheck.py
