#!/usr/bin/env python3
"""One command from your game disc to the byte-identical exe. Runs from cmd, PowerShell or Git Bash.

  python tools/build.py <disc image .iso | disc drive or folder | LEGO Racers 2.exe>

On Linux (python3) the Windows programs run under Wine, and X: is a drive of the checkout's own Wine prefix instead of
a subst drive (tools/winehost.py).

Checks the prerequisites, copies the original exe to iso/install/, installs the toolchain (tools/fetch_toolchain.py)
and .venv (requirements.txt), builds (tools/cmp.sh, in build-exe/, through a temporary subst drive), links without /debug (tools/liblink.py --nodebug) and compares
the SHA-256 with the original. Finished steps are skipped, so it can be run again after any failure; the argument may
be left out once iso/install/ has the exe. Exit code 0 only for an identical exe.
"""
import contextlib
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile

# must parse on old Pythons, so that the version check below can speak: no f-strings
MIN_PYTHON = (3, 11)  # reccmp's requirement
BUILD_DIR = 'build-exe'  # its own directory: it is configured for a subst drive, which cmp.sh's build/ is not
WINE_ROOT = 'X:/'  # the checkout's path under Wine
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


def run(args, what, env=None, cwd=ROOT):
    sys.stdout.flush()
    if subprocess.call(args, cwd=cwd, env=env) != 0:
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
    if os.name != 'nt' and not sys.platform.startswith('linux'):
        fail('this build runs on Windows (with a Windows Python, not WSL or an MSYS python) or on Linux with Wine')
    if sys.version_info < MIN_PYTHON:
        fail('Python %d.%d or newer is needed, this is %s (https://www.python.org/downloads/)'
             % (MIN_PYTHON + (sys.version.split()[0],)))
    sys.path.insert(0, TOOLS)
    if os.name == 'nt':
        bash = find_bash()
    else:
        import winehost
        bash = shutil.which('bash')
        os.environ['PATH'] = winehost.setup(ROOT)[1] + os.pathsep + os.environ['PATH']  # 7-Zip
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
    if os.name != 'nt':
        return ROOT  # tools/winehost.py links the main checkout's toolchain into a worktree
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
                r = subprocess.run([sevenzip, 'e', '-y', '-o' + tmp, os.path.abspath(source), os.path.join('install', EXE_NAME)],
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
    python = installed = os.path.join(shared, '.venv', 'Scripts', 'python.exe')
    if os.name != 'nt':
        python = os.path.join(TOOLS, 'winebin', 'python')  # .venv's python under Wine once there is one
    requirements = os.path.join(ROOT, 'requirements.txt')
    pip_args = ['install']
    if os.name != 'nt':
        requirements = os.path.join(TOOLS, 'requirements-wine.txt')
        pip_args = ['install', '--no-deps']
    check = [python, '-c', VENV_CHECK, requirements]
    if os.path.isfile(installed) and subprocess.run(check, cwd=ROOT, stderr=subprocess.DEVNULL).returncode == 0:
        print('already installed')
        return python
    if not os.path.isfile(installed):
        run([sys.executable if os.name == 'nt' else python, '-m', 'venv', os.path.join(shared, '.venv')], 'could not create .venv')
    run([python, '-m', 'pip'] + pip_args + ['-r', requirements], 'pip could not install ' + os.path.basename(requirements))
    run(check, '.venv does not have the versions of requirements.txt (delete .venv and run again)')
    return python


def substituted():
    """{drive letter: folder} of the current subst drives"""
    r = subprocess.run(['subst'], stdout=subprocess.PIPE, encoding='oem', errors='replace')
    return dict((line[0].upper(), line.split(' => ', 1)[1]) for line in r.stdout.splitlines() if ' => ' in line)


@contextlib.contextmanager
def fixed_path():
    """The checkout under a subst drive, as X:\\, removed afterwards. The compiler orders some functions by the lengths
    of its source and include paths (tools/pbuild.py), so the exe is identical only if those do not depend on where the
    checkout is."""
    if os.name != 'nt':
        print('building %s as %s' % (ROOT, WINE_ROOT))
        yield ROOT  # X: is part of the Wine prefix
        return
    letter = None
    for used, folder in substituted().items():  # left behind by a run that was killed
        if os.path.normcase(folder) == os.path.normcase(ROOT):
            letter = used
    if not letter:
        for free in 'XYZWVUTSRQPONMLKJIHG':
            if not os.path.exists(free + ':\\') and subprocess.call(['subst', free + ':', ROOT],
                                                                  stdout=subprocess.DEVNULL) == 0:
                letter = free
                break
    if not letter:
        fail('no free drive letter for the temporary "subst" drive the build runs on')
    try:
        print('building %s as %s:\\' % (ROOT, letter))
        yield letter + ':\\'
    finally:
        subprocess.call(['subst', letter + ':', '/d'])


def configured_for(bdir):
    cache = os.path.join(bdir, 'CMakeCache.txt')
    if os.path.isfile(cache):
        with open(cache, errors='replace') as f:
            for line in f:
                if line.startswith('CMAKE_HOME_DIRECTORY'):
                    return line.split('=', 1)[1].strip()
    return None


def build_in(bash, root):
    env = {k: v for k, v in os.environ.items() if k.upper() not in BUILD_VARS}
    env.update(LR2_BUILD=BUILD_DIR, LR2_NOCACHE='1')
    bdir = os.path.join(root, BUILD_DIR)
    home = configured_for(bdir)
    here = root if os.name == 'nt' else WINE_ROOT
    if home and os.path.normcase(os.path.normpath(home)) != os.path.normcase(os.path.normpath(here)):
        shutil.rmtree(bdir)  # this script's own directory, configured under another drive letter
    step('build (tools/cmp.sh)')
    run([bash, root.replace('\\', '/').rstrip('/') + '/tools/cmp.sh'], 'tools/cmp.sh failed', env, root)
    # cmp.sh exits 0 in cases that cannot give the identical exe, so look at what it left
    for name, why in (('LEGORacers2.exe', 'no exe was built'),
                      ('lr2rsrc.res', 'the resources were not copied from the original exe (tools/mkres.py)')):
        if not os.path.isfile(os.path.join(bdir, name)):
            fail('tools/cmp.sh reported success but %s: %s/%s is missing' % (why, BUILD_DIR, name))
    step('link without /debug (tools/liblink.py --nodebug)')
    run([bash, '-c', 'source tools/env.sh && python tools/liblink.py --nodebug ' + BUILD_DIR],
        'the link without /debug failed', env, root)


def build(bash, shared, original):
    # reccmp-user.yml outlives the subst drive: write it now, with the real path
    python = sys.executable if os.name == 'nt' else os.path.join(TOOLS, 'winebin', 'python')
    run([python, os.path.join(TOOLS, 'make_reccmp_user.py'), original], 'could not write reccmp-user.yml',
        dict(os.environ, LR2_SHARED=shared))
    if os.path.normcase(shared) != os.path.normcase(ROOT):
        # a git worktree: the toolchain is in the main checkout, and the worktree is built where it is, as cmp.sh does
        build_in(bash, ROOT)
        return
    with fixed_path() as root:
        build_in(bash, root)


def compare(original):
    step('compare with the original')
    out = os.path.join(ROOT, BUILD_DIR, 'nodebug', 'LEGORacers2.exe')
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
    print('to rebuild from scratch, delete the %s folder and run this again' % BUILD_DIR)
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
    original = os.path.join(shared, 'iso', 'install', EXE_NAME)
    build(bash, shared, original)
    return compare(original)


if __name__ == '__main__':
    try:
        sys.exit(main())
    except OSError as e:
        fail(str(e))
    except KeyboardInterrupt:
        fail('interrupted; run it again to continue')
