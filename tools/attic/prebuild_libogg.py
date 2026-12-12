#!/usr/bin/env python3
r"""Rebuild the prebuilt libogg objects in third_party/xiph/ogg/prebuilt/ (pp2).

The original links libogg (framing.c, bitwise.c) compiled with the Processor Pack 8943 back end (Rich row (48, 8943)
x 2). Those two objects are committed, so a normal build needs no Processor Pack; this script is how they were made.

  source tools/env.sh; python tools/prebuild_libogg.py [--out DIR] [--c2 PATH]

The /Z7 S_OBJNAME record holds the ABSOLUTE object path, so the script maps the repository root to a free drive letter
with `subst` for the duration of the build (removed afterwards) and compiles from <drive>:\third_party\xiph\ogg with
relative paths: the objects then name no machine path. Flags = the game's C flags for RelWithDebInfo
(CMakeLists.txt) + the libogg per-source options (cmake/lr2_libs.cmake): include order and directories that do not
supply a header these files include are left out (no effect on the object). Prints the command line and SHA-256s.
"""
import argparse
import hashlib
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
OGG = os.path.join(ROOT, 'third_party', 'xiph', 'ogg')
FILES = ['framing', 'bitwise']
FLAGS = ['/nologo', '/W3', '/DWIN32', '/D_WINDOWS', '/O2', '/Z7', '/DNDEBUG', '-MT', '/Iinclude', '/Ob2']


def sha(p):
    return hashlib.sha256(open(p, 'rb').read()).hexdigest()


def main():
    shared = os.environ.get('LR2_SHARED') or ROOT
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default='prebuilt', help='output dir, relative to third_party/xiph/ogg (default prebuilt)')
    ap.add_argument('--c2', default=os.path.join(shared, 'tools', 'extlibs', 'pp8943', 'c2.dll'))
    a = ap.parse_args()
    cl = shutil.which('cl')
    if not cl or not os.path.exists(a.c2):
        sys.exit('need cl on PATH (source tools/env.sh) and the PP 8943 c2.dll (%s)' % a.c2)
    os.makedirs(os.path.join(OGG, a.out), exist_ok=True)
    used = subprocess.run(['subst'], capture_output=True, text=True).stdout
    drive = next(d + ':' for d in 'ZYXWVUTSRQPONMLK' if not os.path.exists(d + ':\\') and (d + ':\\:') not in used)
    subprocess.run(['subst', drive, ROOT], check=True)
    try:
        build(a, cl, drive + '\\third_party\\xiph\\ogg')
    finally:
        subprocess.run(['subst', drive, '/d'])


def build(a, cl, cwd):
    print('cl       %s  sha256 %s' % (cl, sha(cl)))
    c1 = os.path.join(os.path.dirname(cl), 'c1.dll')
    if os.path.exists(c1):
        print('c1.dll   sha256 %s' % sha(c1))
    print('c2.dll   %s  sha256 %s' % (a.c2, sha(a.c2)))
    for f in FILES:
        obj = os.path.join(a.out, f + '.obj')
        cmd = [cl] + FLAGS + ['/B2' + a.c2, '/Fo' + obj, '-c', os.path.join('src', f + '.c')]
        print('cwd third_party/xiph/ogg: cl ' + ' '.join(c if c != a.c2 and not c.startswith('/B2') else '/B2<c2.dll>' for c in cmd[1:]))
        p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
        if p.returncode:
            sys.exit(p.stdout + p.stderr)
        print('  src/%s.c sha256 %s' % (f, sha(os.path.join(OGG, 'src', f + '.c'))))
        print('  %s sha256 %s' % (obj.replace(os.sep, '/'), sha(os.path.join(OGG, obj))))


if __name__ == '__main__':
    main()
