#!/bin/bash
# Build the c2 single-step tracer (tools/c2trace/c2trace.c) with the VC6 toolchain from tools/env.sh into
# build/c2trace/c2trace.exe (git-ignored; never commit the exe). tools/c2trace.py runs this on first use.
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
source "$root/tools/env.sh"
out="$root/build/c2trace"
mkdir -p "$out" && cd "$out" || exit 1
cl.exe -nologo -O2 -W3 -Fe"$(cygpath -w "$out/c2trace.exe")" -Fo"$(cygpath -w "$out/c2trace.obj")" \
    "$(cygpath -w "$root/tools/c2trace/c2trace.c")" > build.log 2>&1
rc=$?
if [ $rc != 0 ] || [ ! -f "$out/c2trace.exe" ]; then cat build.log; echo "c2trace build FAILED"; exit 1; fi
grep -i warning build.log
echo "built $out/c2trace.exe"
