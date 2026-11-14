# Source this from Git Bash to put the portable VC6 toolchain and the project venv on PATH.
# usage: source tools/env.sh
_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
_wroot="$(cygpath -w "$_root")"
export PATH="$_root/.venv/Scripts:$_root/tools/msvc600/VC98/Bin:$_root/tools/msvc600/VC/Common/MSDev98/Bin:$PATH"
export INCLUDE="$_wroot\tools\msvc600\VC98\Include"
export LIB="$_wroot\tools\msvc600\VC98\Lib"
unset _root _wroot
export PYTHONIOENCODING=utf-8 PYTHONUTF8=1
