# Source this from Git Bash to put the VC6 toolchain and the project venv on PATH.
# usage: source tools/env.sh
# Works from the main checkout or from any git worktree of it: the toolchain, venv, original exe,
# Ghidra exports and notes are local-only and live in the main checkout, exported as LR2_SHARED.
# LR2_MSVC selects the toolchain directory under tools/ (default: msvc600-sp5 if present, else msvc600).
_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
_common="$(git -C "$_root" rev-parse --path-format=absolute --git-common-dir 2>/dev/null)"
if [ -n "$_common" ] && [ -d "$_common/../tools/msvc600" ]; then
  LR2_SHARED="$(cd "$_common/.." && pwd)"
else
  LR2_SHARED="$_root"
fi
export LR2_SHARED
_wshared="$(cygpath -w "$LR2_SHARED")"
_vc="${LR2_MSVC:-msvc600-sp5}"
[ -d "$LR2_SHARED/tools/$_vc" ] || _vc=msvc600
export PATH="$LR2_SHARED/.venv/Scripts:$LR2_SHARED/tools/$_vc/VC98/Bin:$LR2_SHARED/tools/$_vc/VC/Common/MSDev98/Bin:$PATH"
export INCLUDE="$(cygpath -w "$LR2_SHARED/tools/$_vc/VC98/Include")"
export LIB="$(cygpath -w "$LR2_SHARED/tools/$_vc/VC98/Lib")"
unset _root _common _wshared _vc
export PYTHONIOENCODING=utf-8 PYTHONUTF8=1
