#!/usr/bin/env python
"""Compile a configured CMake/NMake build directory's objects in parallel, then let `cmake --build`
link. Object code is identical to the sequential build: each object is built by nmake from the
generated build.make with exactly the same cl command line (VC6 has no /MP; nmake has no -j).

usage (from the build directory): pbuild.py [-j N] [-l LOGFILE]
Exit 0 when every object is up to date / built; otherwise prints the compile errors and exits 1.
Incremental: nmake still decides per object whether it is out of date (depend.make, headers).
"""
import concurrent.futures
import glob
import os
import re
import subprocess
import sys
import threading


def main():
    jobs = os.cpu_count() or 4
    log = None
    count_only = False
    a = sys.argv[1:]
    while a:
        x = a.pop(0)
        if x == '-j':
            jobs = int(a.pop(0))
        elif x == '-l':
            log = open(a.pop(0), 'w')
        elif x == '--count':  # print the number of out-of-date objects and exit (callers size their slot)
            count_only = True
    bdir = os.getcwd()
    tmp0 = os.path.join(bdir, 'pbuild-tmp', 'depend')
    os.makedirs(tmp0, exist_ok=True)
    denv = dict(os.environ, TEMP=tmp0, TMP=tmp0)
    makes = glob.glob(os.path.join(bdir, 'CMakeFiles', '*.dir', 'build.make'))
    work = []  # (build.make rel path, obj target, source size)
    for mk in makes:
        rel = os.path.relpath(mk, bdir)
        td = os.path.dirname(rel)
        subprocess.run(['nmake', '/nologo', '/f', rel, td + '\\depend'], capture_output=True, env=denv)
        # One dry run of the whole target (~1 s) names the out-of-date objects; only those get an nmake each
        # (one nmake per object just to find it up to date cost ~45 s for 600 objects).
        dry = subprocess.run(['nmake', '/nologo', '/n', '/f', rel, td + '\\build'], capture_output=True, text=True,
                             errors='replace', env=denv)
        stale = None
        if dry.returncode == 0:
            stale = {s.replace('/', '\\') for s in re.findall(r'Building (?:CXX|C) object (\S+\.obj)', dry.stdout)}
        text = open(mk, errors='replace').read()
        for m in re.finditer(r'^(CMakeFiles\\[^\s:]+\.obj): (\S+\.(?:cpp|c))\s*$', text, re.M):
            if stale is not None and m.group(1) not in stale:
                continue
            try:
                size = os.path.getsize(m.group(2))
            except OSError:
                size = 0
            work.append((rel, m.group(1), size))
    if count_only:
        print(len(work))
        return 0
    work.sort(key=lambda w: -w[2])  # biggest first: best packing at the tail
    lock = threading.Lock()
    failed = []

    tmproot = os.path.join(bdir, 'pbuild-tmp')
    os.makedirs(tmproot, exist_ok=True)
    local = threading.local()

    def env():
        # nmake names its inline (@<<) files from the PID in %TEMP% and fails with U1054 when many run at
        # once in one directory: give every worker thread its own TEMP
        if not hasattr(local, 'env'):
            d = os.path.join(tmproot, str(threading.get_ident()))
            os.makedirs(d, exist_ok=True)
            local.env = dict(os.environ, TEMP=d, TMP=d)
        return local.env

    def build(w):
        for attempt in range(3):
            if failed:
                return
            p = subprocess.run(['nmake', '/nologo', '/f', w[0], w[1]], capture_output=True, text=True, errors='replace', env=env())
            out = (p.stdout + p.stderr)
            if p.returncode and 'U1054' in out and attempt < 2:
                continue
            break
        with lock:
            if log:
                log.write(out)
                log.flush()
            if p.returncode:
                failed.append(w[1])
                sys.stdout.write(out)

    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        list(ex.map(build, work))
    if failed:
        print('pbuild: %d object(s) failed: %s' % (len(failed), ' '.join(failed)))
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
