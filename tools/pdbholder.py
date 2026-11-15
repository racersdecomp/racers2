#!/usr/bin/env python
"""Who holds this file open?  python tools/pdbholder.py <file> [more files]

Used by tools/cmp.sh when the link fails because the PDB (build/LEGORacers2.pdb) is held by another
process (LNK1201 / LNK1212 / LNK1104): a running perm job, a reccmp loop, a debugger ...
Uses the Windows Restart Manager (the same API Explorer uses for "file in use") and prints
'pid name command line' lines; also lists the machine-wide slot holders whose cwd is the build tree.
Exit status 0 when at least one holder was found, 1 otherwise.
"""
import ctypes
import os
import subprocess
import sys
from ctypes import wintypes


class UNIQUE_PROCESS(ctypes.Structure):
    _fields_ = [('dwProcessId', wintypes.DWORD), ('ProcessStartTime', wintypes.FILETIME)]


class RM_PROCESS_INFO(ctypes.Structure):
    _fields_ = [('Process', UNIQUE_PROCESS), ('strAppName', ctypes.c_wchar * 256),
                ('strServiceShortName', ctypes.c_wchar * 64), ('ApplicationType', ctypes.c_int),
                ('AppStatus', ctypes.c_ulong), ('TSSessionId', wintypes.DWORD), ('bRestartable', wintypes.BOOL)]


def holders(paths):
    rm = ctypes.windll.rstrtmgr
    handle = wintypes.DWORD()
    key = ctypes.create_unicode_buffer(33)
    if rm.RmStartSession(ctypes.byref(handle), 0, key):
        return []
    try:
        arr = (ctypes.c_wchar_p * len(paths))(*[os.path.abspath(p) for p in paths])
        if rm.RmRegisterResources(handle, len(paths), arr, 0, None, 0, None):
            return []
        need, got, reasons = wintypes.UINT(0), wintypes.UINT(8), wintypes.DWORD()
        info = (RM_PROCESS_INFO * 8)()
        r = rm.RmGetList(handle, ctypes.byref(need), ctypes.byref(got), info, ctypes.byref(reasons))
        if r == 234:  # ERROR_MORE_DATA
            info = (RM_PROCESS_INFO * need.value)()
            got = wintypes.UINT(need.value)
            r = rm.RmGetList(handle, ctypes.byref(need), ctypes.byref(got), info, ctypes.byref(reasons))
        if r:
            return []
        return [(info[i].Process.dwProcessId, info[i].strAppName) for i in range(got.value)]
    finally:
        rm.RmEndSession(handle)


def cmdline(pid):
    try:
        p = subprocess.run(['powershell', '-NoProfile', '-Command',
                            '(Get-CimInstance Win32_Process -Filter "ProcessId=%d").CommandLine' % pid],
                           capture_output=True, text=True, timeout=20)
        return p.stdout.strip()[:300]
    except Exception:
        return ''


def main():
    paths = [p for p in sys.argv[1:] if os.path.exists(p)]
    if not paths:
        print('pdbholder: no existing file given')
        return 1
    hs = [h for h in holders(paths) if h[0] != os.getpid()]
    for pid, name in hs:
        print('  pid %d  %s  %s' % (pid, name, cmdline(pid)))
    return 0 if hs else 1


if __name__ == '__main__':
    sys.exit(main())
