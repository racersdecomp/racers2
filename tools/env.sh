# Source this from Git Bash to put the portable VC6 toolchain and the project venv on PATH.
# usage: source tools/env.sh
# LR2_MSVC selects the toolchain directory under tools/ (default: msvc600-sp5 if present, else msvc600).
_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
_wroot="$(cygpath -w "$_root")"
_vc="${LR2_MSVC:-msvc600-sp5}"
[ -d "$_root/tools/$_vc" ] || _vc=msvc600
export PATH="$_root/.venv/Scripts:$_root/tools/$_vc/VC98/Bin:$_root/tools/$_vc/VC/Common/MSDev98/Bin:$PATH"
export INCLUDE="${_wroot}\\tools\\${_vc}\\VC98\\Include"
export LIB="${_wroot}\\tools\\${_vc}\\VC98\\Lib"
unset _root _wroot _vc
export PYTHONIOENCODING=utf-8 PYTHONUTF8=1
