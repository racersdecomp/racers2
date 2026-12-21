#!/usr/bin/env python
"""Private copy of the VC6 linker (and compiler) that runs on a 2001-era MSVCRT (op286, track LINK-QSORT-MSVCRT).

LINK.EXE sorts code sections (/OPT:ICF survivors) and import slots with the `qsort` it imports from MSVCRT.dll. It is an
unstable sort: the order of equal keys depends on the algorithm. Windows 11's msvcrt uses median-of-three pivots, the
VC6-era one the plain middle element (VC98/CRT/SRC/QSORT.C), so today's host gives another order than the original's.
msvcrt.dll is a KnownDLL (a copy next to the exe is ignored), hence: the programs are copied, and the name in their
import directory is changed from MSVCRT.dll to LR2CRT.dll, a copy of the Visual Studio service pack's msvcrt.dll.
Nothing outside OUT_DIR is written; the copies are Microsoft binaries and stay in the git-ignored build directory.

  python tools/oldlink.py BIN_DIR OUT_DIR [--msvcrt DLL] [--compiler]

BIN_DIR holds LINK.EXE; DLL defaults to vs6sp6/cabs/os/system/msvcrt.dll in the toolchain directory above BIN_DIR
(tools/fetch_toolchain.py installs it). Without it prepare() exits with an error; LR2_OLDLINK=0 opts out (normal tools).
--compiler also copies CL, C1, C1XX and C2. Prints the directory to use: OUT_DIR (BIN_DIR only with LR2_OLDLINK=0, reason on stderr)
when a file or pefile is missing and LR2_OLDLINK=0 (the normal linker works, only the sort differs).
"""
import os
import shutil
import sys

LINKER = ['LINK.EXE', 'LIB.EXE', 'CVTRES.EXE', 'MSPDB60.DLL']
COMPILER = ['CL.EXE', 'C1.DLL', 'C1XX.DLL', 'C2.DLL']
NAME, PRIVATE = b'MSVCRT.dll', b'LR2CRT.dll'
DLL_PATH = os.path.join('vs6sp6', 'cabs', 'os', 'system', 'msvcrt.dll')


def retarget(data):
    """image bytes with the MSVCRT.dll import descriptor naming LR2CRT.dll (same length, nothing else changes)"""
    import pefile
    pe = pefile.PE(data=data, fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_IMPORT']])
    out, n = bytearray(data), 0
    for ent in pe.DIRECTORY_ENTRY_IMPORT:
        if ent.dll.lower() == NAME.lower():
            off = pe.get_offset_from_rva(ent.struct.Name)
            out[off:off + len(NAME)] = PRIVATE
            n += 1
    if n != 1:
        raise ValueError('%d MSVCRT import descriptors' % n)
    return bytes(out)


def find_msvcrt(bin_dir):
    d = os.path.abspath(bin_dir)
    while os.path.dirname(d) != d:
        d = os.path.dirname(d)
        if os.path.exists(os.path.join(d, DLL_PATH)):
            return os.path.join(d, DLL_PATH)
    return None


def prepare(bin_dir, out_dir, msvcrt=None, compiler=False):
    """-> directory of the programs to use (out_dir, or bin_dir when the private copy cannot be made)"""
    names = LINKER + (COMPILER if compiler else [])
    msvcrt = msvcrt or find_msvcrt(bin_dir)
    try:
        if not msvcrt:
            raise OSError('no ' + DLL_PATH)
        os.makedirs(out_dir, exist_ok=True)
        jobs = [(msvcrt, PRIVATE.decode(), False)] + [(os.path.join(bin_dir, n), n, True) for n in names]
        for src, name, patch in jobs:
            dst = os.path.join(out_dir, name)
            if os.path.exists(dst) and os.path.getmtime(dst) >= os.path.getmtime(src):
                continue
            tmp = '%s.%d.tmp' % (dst, os.getpid())
            if patch:
                with open(tmp, 'wb') as f:
                    f.write(retarget(open(src, 'rb').read()))
            else:
                shutil.copyfile(src, tmp)
            os.replace(tmp, dst)
        return out_dir
    except (OSError, ValueError, ImportError) as ex:
        if os.environ.get('LR2_OLDLINK') == '0':
            print('oldlink.py: LR2_OLDLINK=0, using the normal tools in %s (%s)' % (bin_dir, ex), file=sys.stderr)
            return bin_dir
        # a silent fallback gives wrong ICF survivors / import order with no error (op286): fail instead
        sys.exit('oldlink.py: FATAL: cannot make the private old-MSVCRT linker (%s).\n'
                 '  The link needs the 2001-era %s: run `python tools/fetch_toolchain.py` (installs it, sha256-checked).\n'
                 '  For experiments only, LR2_OLDLINK=0 uses the normal linker (its output will not match).' % (ex, DLL_PATH))


if __name__ == '__main__':
    a = sys.argv[1:]
    comp = '--compiler' in a
    a = [x for x in a if x != '--compiler']
    dll = None
    if '--msvcrt' in a:
        i = a.index('--msvcrt')
        dll = a[i + 1]
        del a[i:i + 2]
    if len(a) != 2:
        sys.exit(__doc__)
    print(prepare(a[0], a[1], dll, comp))
