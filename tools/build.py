#!/usr/bin/env python3
"""One command from your game disc to the byte-identical exe. Runs from cmd, PowerShell or Git Bash.

  python tools/build.py <disc image .iso | disc drive or folder | LEGO Racers 2.exe>

Checks the prerequisites, copies the original exe to iso/install/, installs the toolchain (tools/fetch_toolchain.py)
and .venv (requirements.txt), builds (tools/cmp.sh), links without /debug (tools/liblink.py --nodebug) and compares
the SHA-256 with the original. Finished steps are skipped, so it can be run again after any failure; the argument may
be left out once iso/install/ has the exe. Exit code 0 only for an identical exe.
"""
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile

# must parse on old Pythons, so that the version check below can speak: no f-strings
MIN_PYTHON = (3, 11)  # reccmp's requirement
# pbuild.py's TEMP length (115) is right for a checkout path of this many characters. The compiler orders thunks by
# the two lengths together (pbuild.py), so another path length is made up for in TEMP.
REF_ROOT_LEN, REF_TEMP_LEN = 36, 115
EXE_NAME = 'LEGO Racers 2.exe'
EXE_SIZE = 1400832
EXE_SHA256 = '074899f5e94ecae323f4928b9bfed6d67d7c9414cd625ff506fe3bf4a748f168'
TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLS)
# settings of a developer's shell that would change what is built or where
BUILD_VARS = ('LR2_ONLY', 'LR2_BUILD', 'LR2_LINK_BASE', 'LR2_AUTOSTUB', 'LR2_PREWARM', 'LR2_OLDLINK', 'LR2_GAME_EXE',
              'LR2_MSVC')

# run by the venv's python: exit 1 unless every pinned package is installed
VENV_CHECK = """
import sys
from importlib.metadata import version
for line in open(sys.argv[1]):
    line = line.split('#')[0].strip()
    if line:
        name, want = line.split('==')
        if version(name) != want:
            sys.exit(1)
"""


def fail(msg):
    sys.stdout.flush()
    sys.exit('build.py: FAILED: ' + msg)


def step(msg):
    print('== ' + msg, flush=True)


def run(args, what, env=None):
    sys.stdout.flush()
    if subprocess.call(args, cwd=ROOT, env=env) != 0:
        fail(what + ' (see the messages above)')


def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def find_bash():
    """Git Bash; not the bash.exe in System32, which starts WSL"""
    roots = []
    git = shutil.which('git')
    if git:
        d = os.path.dirname(os.path.abspath(git))
        roots += [os.path.dirname(d), os.path.dirname(os.path.dirname(d))]  # Git\cmd or Git\mingw64\bin
    for var, sub in (('ProgramFiles', 'Git'), ('ProgramFiles(x86)', 'Git'), ('LOCALAPPDATA', r'Programs\Git')):
        if os.environ.get(var):
            roots.append(os.path.join(os.environ[var], sub))
    for r in roots:
        bash = os.path.join(r, 'bin', 'bash.exe')
        if os.path.isfile(bash) and os.path.isfile(os.path.join(r, 'usr', 'bin', 'cygpath.exe')):
            return bash
    fail('Git Bash not found. Install Git for Windows (https://git-scm.com/download/win), then open a new terminal.')


def check_prerequisites():
    step('prerequisites')
    if os.name != 'nt':
        fail('this build runs on Windows only, with a Windows Python (not WSL or an MSYS python)')
    if sys.version_info < MIN_PYTHON:
        fail('Python %d.%d or newer is needed, this is %s (https://www.python.org/downloads/)'
             % (MIN_PYTHON + (sys.version.split()[0],)))
    if ' ' in ROOT:
        fail('the checkout path has a space in it, which the build does not handle: move it from "%s"' % ROOT)
    bash = find_bash()
    sys.path.insert(0, TOOLS)
    import fetch_toolchain
    try:
        sevenzip = fetch_toolchain.find_7z()
    except SystemExit:
        fail('7-Zip not found. Install it from https://www.7-zip.org/ (or put 7z on PATH).')
    print('Python %s, %s, %s' % (sys.version.split()[0], bash, sevenzip))
    return bash, sevenzip


def shared_root(bash):
    """the directory tools/env.sh takes the toolchain, .venv and original exe from: this checkout, or the main
    checkout of a git worktree"""
    r = subprocess.run([bash, '-c', 'source tools/env.sh && cygpath -m "$LR2_SHARED"'], cwd=ROOT,
                       stdout=subprocess.PIPE, encoding='utf-8', errors='replace')
    lines = r.stdout.strip().splitlines()
    if r.returncode or not lines:
        fail('tools/env.sh did not run under ' + bash)
    return os.path.normpath(lines[-1])


def check_original(path, what):
    size = os.path.getsize(path)
    if size != EXE_SIZE:
        fail('%s is %d bytes, the retail exe is %d. It is another release, patched or damaged: %s'
             % (what, size, EXE_SIZE, path))
    got = sha256(path)
    if got != EXE_SHA256:
        fail('%s has SHA-256 %s, the retail exe has %s. It is another release, patched or damaged: %s'
             % (what, got, EXE_SHA256, path))


def get_original(source, shared, sevenzip):
    step('original exe')
    target = os.path.join(shared, 'iso', 'install', EXE_NAME)
    if os.path.exists(target):
        check_original(target, 'the exe already in iso/install (move it away to have it copied again)')
        print('already there: ' + target)
        return
    if not source:
        fail('give the disc image, disc drive or exe: python tools/build.py <path>')
    if len(source) == 2 and source[1] == ':':
        source += '\\'  # "D:" alone means the current directory of drive D
    if not os.path.exists(source):
        fail('no such file or drive: ' + source)
    os.makedirs(os.path.dirname(target), exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='lr2_disc_') as tmp:
        if os.path.isdir(source):
            found = [p for p in (os.path.join(source, 'install', EXE_NAME), os.path.join(source, EXE_NAME))
                     if os.path.isfile(p)]
            if not found:
                fail('no install\\%s in %s (is it the game disc?)' % (EXE_NAME, source))
            found = found[0]
        else:
            with open(source, 'rb') as f:
                is_exe = f.read(2) == b'MZ'
            if is_exe:
                found = source
            else:
                r = subprocess.run([sevenzip, 'e', '-y', '-o' + tmp, os.path.abspath(source), 'install\\' + EXE_NAME],
                                   stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
                found = os.path.join(tmp, EXE_NAME)
                if r.returncode or not os.path.isfile(found):
                    fail('7-Zip found no install\\%s in %s (is it an image of the game disc?)\n%s'
                         % (EXE_NAME, source, r.stdout.decode('utf-8', 'replace')[-600:]))
        check_original(found, 'the exe from ' + source)
        shutil.copyfile(found, target + '.part')  # no half-written target after an interrupted run
        os.replace(target + '.part', target)
    print('copied to ' + target)


def toolchain(shared):
    step('toolchain')
    args = [sys.executable, os.path.join(TOOLS, 'fetch_toolchain.py'), '--dest', os.path.join(shared, 'tools')]
    if subprocess.run(args + ['--check'], cwd=ROOT, stdout=subprocess.DEVNULL).returncode == 0:
        print('already installed and verified')
        return
    print('downloading from the original public sources; this takes a while', flush=True)
    cache = os.path.join(shared, 'tools', 'extlibs', 'downloads')  # kept until the install has succeeded
    run(args + ['--cache', cache], 'tools/fetch_toolchain.py did not install the toolchain; finished downloads are '
        'kept in %s (delete it if the same failure repeats)' % cache)
    shutil.rmtree(cache, ignore_errors=True)


def venv(shared):
    step('Python environment')
    python = os.path.join(shared, '.venv', 'Scripts', 'python.exe')
    requirements = os.path.join(ROOT, 'requirements.txt')
    check = [python, '-c', VENV_CHECK, requirements]
    if os.path.isfile(python) and subprocess.run(check, cwd=ROOT, stderr=subprocess.DEVNULL).returncode == 0:
        print('already installed')
        return python
    if not os.path.isfile(python):
        run([sys.executable, '-m', 'venv', os.path.join(shared, '.venv')], 'could not create .venv')
    run([python, '-m', 'pip', 'install', '-r', requirements], 'pip could not install requirements.txt')
    run(check, '.venv does not have the versions of requirements.txt (delete .venv and run again)')
    return python


def temp_length():
    n = REF_TEMP_LEN + REF_ROOT_LEN - len(ROOT)
    while n < 75:  # room for the user's own %TEMP% prefix; the order repeats about every 80 characters
        n += 80
    return n


def drop_stale_objects(length):
    """objects compiled with another TEMP length keep their order, and nmake would not rebuild them"""
    bdir = os.path.join(ROOT, 'build')
    stamp = os.path.join(bdir, 'build_py_temp_len.txt')
    if os.path.isfile(stamp):
        with open(stamp) as f:
            if f.read() == str(length):
                return
    for d, _, names in os.walk(os.path.join(bdir, 'CMakeFiles')):
        for n in names:
            if n.endswith('.obj'):
                os.remove(os.path.join(d, n))
    os.makedirs(bdir, exist_ok=True)
    with open(stamp, 'w') as f:
        f.write(str(length))


def build(bash):
    env = {k: v for k, v in os.environ.items() if k.upper() not in BUILD_VARS}
    length = temp_length()
    env.update(LR2_NOCACHE='1', LR2_TEMP_LEN=str(length))
    drop_stale_objects(length)
    step('build (tools/cmp.sh)')
    root = ROOT.replace('\\', '/')
    run([bash, root + '/tools/cmp.sh'], 'tools/cmp.sh failed', env)
    # cmp.sh exits 0 in cases that cannot give the identical exe, so look at what it left
    for name, why in (('LEGORacers2.exe', 'no exe was built'),
                      ('lr2rsrc.res', 'the resources were not copied from the original exe (tools/mkres.py)')):
        if not os.path.isfile(os.path.join(ROOT, 'build', name)):
            fail('tools/cmp.sh reported success but %s: build/%s is missing' % (why, name))
    step('link without /debug (tools/liblink.py --nodebug)')
    run([bash, '-c', 'source tools/env.sh && python tools/liblink.py --nodebug build'],
        'the link without /debug failed', env)


def compare(original):
    step('compare with the original')
    out = os.path.join(ROOT, 'build', 'nodebug', 'LEGORacers2.exe')
    if not os.path.isfile(out):
        fail('no output: ' + out)
    got = sha256(out)
    print(out)
    print('SHA-256 ' + got)
    if got == EXE_SHA256:
        print('IDENTICAL to the original')
        return 0
    with open(out, 'rb') as f:
        ours = f.read()
    with open(original, 'rb') as f:
        orig = f.read()
    diff = [i for i, (a, b) in enumerate(zip(ours, orig)) if a != b]
    print('DIFFERENT from the original (SHA-256 %s)' % EXE_SHA256)
    print('size %d, original %d; %d differing bytes in the common length%s'
          % (len(ours), len(orig), len(diff), ', the first at file offset 0x%x' % diff[0] if diff else ''))
    print('to rebuild from scratch, delete the build folder and run this again')
    return 1


def main():
    args = sys.argv[1:]
    if len(args) > 1 or (args and args[0].startswith('-')):
        print(__doc__)
        return 0 if args[0] in ('-h', '--help') else 2
    bash, sevenzip = check_prerequisites()
    shared = shared_root(bash)
    get_original(args[0] if args else None, shared, sevenzip)
    toolchain(shared)
    venv(shared)
    build(bash)
    return compare(os.path.join(shared, 'iso', 'install', EXE_NAME))


if __name__ == '__main__':
    try:
        sys.exit(main())
    except OSError as e:
        fail(str(e))
    except KeyboardInterrupt:
        fail('interrupted; run it again to continue')
