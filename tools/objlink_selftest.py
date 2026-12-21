#!/usr/bin/env python
"""Self-test for hard-linked object-cache restores (tools/pbuild.py LR2_OBJLINK; notes/workers/lnk1.md).

  python tools/objlink_selftest.py [--quick] [--unit src/x.cpp]      from a worktree root, after `source tools/env.sh`

A restored object linked into the build directory IS the cache file, so any in-place write to it would corrupt the
cache for every worktree. Checks, each prints PASS/FAIL (exit 1 on any FAIL):
  guard    (temp cache) a linked restore is read-only; open for write and cl /Fo onto it are refused; unlink_obj
           removes it and leaves the cache file intact.
  c1083    a C1083 log's relative object path is unlinked from another cwd; autostub's build retries after it.
  mtime    links share one mtime: a source edited here while another worktree's restore touches the shared file must
           still count as out of date (pbuild --count).
  cmp      (skipped by --quick) hashes every cache file linked from build/, appends a unique #pragma message to --unit (default
           src/random.cpp) so cl recompiles it, runs tools/cmp.sh with LR2_OBJLINK=1, reverts and runs it again; every
           linked cache file must be unchanged, every linked object read-only, and summary and exe (link time stamps
           masked) identical to the first run.
"""
import hashlib
import lr2paths
import os
import shutil
import stat
import struct
import subprocess
import sys
import tempfile
import time

ROOT = os.getcwd()
sys.path.insert(0, os.path.join(ROOT, 'tools'))
os.environ['LR2_OBJLINK'] = '1'
import pbuild  # noqa: E402

BDIR = os.path.join(ROOT, 'build')
FAKE_OBJ = b'\x4c\x01 original object bytes'   # passes pbuild.valid_coff
fails = []


def report(name, ok, msg=''):
    print('%-6s %s %s' % (name, 'PASS' if ok else 'FAIL', msg))
    if not ok:
        fails.append(name)


def sha(p):
    return hashlib.sha1(open(p, 'rb').read()).hexdigest()


def writable(p):
    return bool(os.stat(p).st_mode & stat.S_IWRITE)


def test_guard():
    d = tempfile.mkdtemp(prefix='objlink-', dir=os.path.join(BDIR))
    try:
        c = pbuild.Cache(os.path.join(d, 'cache'), True)
        obj = os.path.join(d, 'x.obj')
        open(obj, 'wb').write(FAKE_OBJ)
        c.store('ab' * 20, obj, 1.0)
        cf = c.obj_path('ab' * 20)
        dst = os.path.join(d, 'b', 'x.obj')
        ok = c.restore('ab' * 20, dst) is not None
        ok = ok and os.path.samefile(cf, dst) and not writable(dst) and not writable(cf)
        refused = False
        try:
            open(dst, 'r+b').write(b'X')
        except PermissionError:
            refused = True
        cpp = os.path.join(d, 'x.cpp')
        open(cpp, 'w').write('int f() { return 1; }\n')
        p = subprocess.run(['cl', '/nologo', '/c', '/Fo' + dst, cpp], capture_output=True, text=True, cwd=d)
        cl_refused = p.returncode != 0
        pbuild.unlink_obj(dst)
        intact = not os.path.exists(dst) and open(cf, 'rb').read() == FAKE_OBJ
        again = c.restore('ab' * 20, dst) is not None and not writable(cf)   # restore re-arms a cleared attribute
        report('guard', ok and refused and cl_refused and intact and again,
               'linked+ro=%s write-refused=%s cl-refused=%s unlink-keeps-cache=%s re-armed=%s' % (ok, refused, cl_refused, intact, again))
    finally:
        shutil.rmtree(d, onerror=pbuild.rm_ro)


def test_c1083():
    """A C1083 log names objects relative to the build dir: unlinked from any cwd, and autostub's build retries."""
    import autostub
    d = tempfile.mkdtemp(prefix='objlink-', dir=BDIR)
    run = autostub.subprocess.run
    try:
        obj = os.path.join(d, 'CMakeFiles', 'x.obj')
        os.makedirs(os.path.dirname(obj))
        msg = "fatal error C1083: Cannot open compiler generated file: 'CMakeFiles\\x.obj': Permission denied\n"
        log = os.path.join(d, 'build.log')
        open(log, 'w').write(msg)

        def locked():
            open(obj, 'wb').close()
            pbuild.set_ro(obj)
        locked()
        cli = pbuild.unlink_c1083(log) == 0 and not os.path.exists(obj)
        locked()
        builds = []

        def fake(cmd, **kw):
            if cmd[0] != 'cmake':
                return subprocess.CompletedProcess(cmd, 0, '', '')
            builds.append(1)
            bad = os.path.exists(obj)
            return subprocess.CompletedProcess(cmd, 2 if bad else 0, msg if bad else '', '')
        autostub.subprocess.run = fake
        ok, _ = autostub.run_build(d)
        report('c1083', cli and ok and len(builds) == 2,
               'unlinked-from-other-cwd=%s autostub-retry=%s builds=%d' % (cli, ok, len(builds)))
    finally:
        autostub.subprocess.run = run
        shutil.rmtree(d, onerror=pbuild.rm_ro)


def linked_objs():
    out = []
    for dp, _, fns in os.walk(os.path.join(BDIR, 'CMakeFiles')):
        out += [os.path.join(dp, n) for n in fns if n.endswith('.obj') and os.stat(os.path.join(dp, n)).st_nlink > 1]
    return out


def obj_of(unit):
    return os.path.join(BDIR, 'CMakeFiles', 'lr2.dir', unit.replace(' ', '_').replace('/', os.sep) + '.obj')


def test_mtime(unit):
    o, s = obj_of(unit), os.path.join(ROOT, unit)
    if not (os.path.exists(o) and os.stat(o).st_nlink > 1):
        report('mtime', False, '%s is not a linked object: run tools/cmp.sh with LR2_OBJLINK=1 first' % o)
        return
    text = open(s, 'rb').read()
    st = os.stat(s)
    try:
        open(s, 'ab').write(b'\n// objlink_selftest\n')
        future = time.time() + 120
        os.utime(o, (future, future))   # what another worktree's restore of the same cache file does
        n = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'pbuild.py'), '--count'], cwd=BDIR,
                           capture_output=True, text=True).stdout.strip()
        report('mtime', n.isdigit() and int(n) >= 1, '%s objects out of date after edit + shared touch (want >= 1)' % n)
    finally:
        open(s, 'wb').write(text)
        os.utime(s, (st.st_atime, st.st_mtime))
        now = time.time()
        os.utime(o, (now, now))


def exe_norm(p):
    """Exe bytes with the link stamps masked: PE TimeDateStamp, debug directory stamps, CodeView signature/age."""
    b = bytearray(open(p, 'rb').read())
    pe = struct.unpack_from('<I', b, 0x3c)[0]
    b[pe + 8:pe + 12] = b'\0' * 4
    nsec, optsz = struct.unpack_from('<H', b, pe + 6)[0], struct.unpack_from('<H', b, pe + 20)[0]
    opt = pe + 24
    rva, size = struct.unpack_from('<II', b, opt + 96 + 6 * 8)
    secs = [struct.unpack_from('<IIII', b, opt + optsz + 40 * i + 8) for i in range(nsec)]
    off = next((rva - va + raw for vs, va, rs, raw in secs if va <= rva < va + max(vs, rs)), None)
    for i in range(size // 28 if off is not None else 0):
        e = off + 28 * i
        b[e + 4:e + 8] = b'\0' * 4
        raw = struct.unpack_from('<I', b, e + 24)[0]
        if b[raw:raw + 4] in (b'NB10', b'RSDS'):
            b[raw + 4:raw + 24] = b'\0' * 20
    return hashlib.sha1(bytes(b)).hexdigest()


def cmp_run(tag):
    env = dict(os.environ, LR2_OBJLINK='1')
    p = subprocess.run(['bash', os.path.join(ROOT, 'tools', 'cmp.sh')], cwd=ROOT, env=env, capture_output=True, text=True,
                       errors='replace')
    out = p.stdout + p.stderr
    open(os.path.join(BDIR, 'objlink_selftest.%s.txt' % tag), 'w').write(out)
    summ = [ln for ln in out.splitlines() if not ln.startswith(('cmp.sh timing', 'objcache:', 'slots:'))]
    return p.returncode, summ, exe_norm(os.path.join(BDIR, 'LEGORacers2.exe'))


def test_cmp(unit):
    croot = pbuild.cache_dir()
    links = linked_objs()
    if not links:
        report('cmp', False, 'no linked objects in build/: run tools/cmp.sh with LR2_OBJLINK=1 first')
        return
    print('cmp    indexing the cache (one stat per cache file) ...')
    ino = {}
    for dp, _, fns in os.walk(os.path.join(croot, 'o')):
        for n in fns:
            if n.endswith('.obj'):
                p = os.path.join(dp, n)
                st = os.stat(p)
                if st.st_nlink > 1:
                    ino[(st.st_dev, st.st_ino)] = p
    before = {}
    for o in links:
        st = os.stat(o)
        cf = ino.get((st.st_dev, st.st_ino))
        if cf:
            before[cf] = sha(cf)
    print('cmp    %d linked objects, %d cache files hashed; run 1 (unit edited: %s) ...' % (len(links), len(before), unit))
    s = os.path.join(ROOT, unit)
    text = open(s, 'rb').read()
    st = os.stat(s)
    try:
        # a unique #pragma message survives /E (a new cache key: cl must run over the linked object) and emits no code
        open(s, 'ab').write(('\n#pragma message("objlink_selftest %d")\n' % time.time_ns()).encode())
        rc1, summ1, exe1 = cmp_run('edit')
    finally:
        open(s, 'wb').write(text)
        os.utime(s, None)
    edited_private = os.stat(obj_of(unit)).st_nlink == 1
    print('cmp    run 2 (reverted) ...')
    rc2, summ2, exe2 = cmp_run('revert')
    rc0, summ0, exe0 = rc2, summ2, exe2
    changed = [p for p, h in before.items() if not os.path.exists(p) or sha(p) != h]
    links2 = linked_objs()
    rw = [o for o in links2 if writable(o)]
    report('cmp', rc1 == 0 and rc2 == 0 and not changed and not rw and edited_private and summ1 == summ0 and exe1 == exe0,
           'rc %d/%d; %d of %d linked cache files changed; %d linked objects writable; recompiled object private=%s; '
           'summary same=%s; exe same (stamps masked)=%s; %d linked after' % (
               rc1, rc2, len(changed), len(before), len(rw), edited_private, summ1 == summ0, exe1 == exe0, len(links2)))
    for p in changed[:10]:
        print('       CHANGED', p)


def main():
    a = sys.argv[1:]
    unit = a[a.index('--unit') + 1] if '--unit' in a else lr2paths.srcrel('random.cpp')
    if not pbuild.cache_dir():
        sys.exit('LR2_SHARED not set: source tools/env.sh')
    test_guard()
    test_c1083()
    test_mtime(unit)
    if '--quick' not in a:
        test_cmp(unit)
    print('objlink_selftest: %s' % ('FAIL: ' + ' '.join(fails) if fails else 'all PASS'))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
