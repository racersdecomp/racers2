# Linux only; sourced by tools/env.sh with _root set. Puts tools/winebin (python, cmake, reccmp-reccmp, cygpath: the
# Windows programs run under Wine) on PATH and selects this checkout's Wine prefix (tools/winehost.py).
_prefix="$(python3 "$_root/tools/winehost.py" "$_root")" || return 1
export LR2_ROOT="$_root" WINEPREFIX="$_prefix" WINEDEBUG="${WINEDEBUG:--all}" WINEDLLOVERRIDES="mscoree,mshtml,winemenubuilder.exe=" DISPLAY=
# for scripts that must run under the Linux python (they start bash)
export LR2_HOSTPY=python3
# tools/slots.py (the machine-wide build slot pool) is Windows-only
export LR2_NOSLOT=1
# the older capstone of tools/requirements-wine.txt warns about pkg_resources on every import
export PYTHONWARNINGS="ignore::UserWarning:capstone"
case ":$PATH:" in *":$_root/tools/winebin:"*) ;; *) export PATH="$_root/tools/winebin:$PATH";; esac
unset _prefix
