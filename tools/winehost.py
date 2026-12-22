#!/usr/bin/env python3
"""Linux host: what the build needs to run the Windows toolchain under Wine. Never used on Windows.

  python3 tools/winehost.py [CHECKOUT]     set up CHECKOUT (default: this one) and print its Wine prefix

tools/env.sh and tools/build.py call it, so there is normally no need to run it by hand; finished steps are skipped.
Needs wine with 32-bit support, git, network access on the first run, and python3 3.11 or newer.

Everything it makes is in tools/winehost/ of the main checkout (git-ignored):
  python/          Windows Python, 32-bit so that wine32 alone is enough (NuGet, sha256-checked), C:\\py in every prefix
  7zip/            Linux 7-Zip (7-zip.org release, sha256-checked), for tools/fetch_toolchain.py
  prefix/<name>/   one Wine prefix per checkout, with drive X: mapped to that checkout
Every checkout therefore builds as X:\\ (the exe depends on the lengths of the build's paths, see tools/build.py),
and several can build at once: each prefix has its own wineserver and drive table. A git worktree gets links to the
main checkout's toolchain, .venv and original exe, so that they are below its X: too.
"""
import contextlib
import fcntl
import hashlib
import os
import shutil
import subprocess
import sys
import tarfile
import urllib.request
import zipfile
import zlib

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLS)
DRIVE = 'x'
DOWNLOADS = {
    'python': ('https://www.nuget.org/api/v2/package/pythonx86/3.13.14',
               'af1dae297e9dbdd66c4557cb281753d6ef08f3e15bf1463e5387b20462b0e6d5'),
    '7zip': ('https://github.com/ip7z/7zip/releases/download/24.09/7z2409-linux-x64.tar.xz',
             '914c7e20ad5ef8e4d3cf08620ff8894b28fe11b7eb99809d6930870fbe48a281'),
}
# shared with a git worktree by links (only those the main checkout has)
SHARED_ITEMS = ('tools/msvc600', 'tools/msvc600-sp5', 'tools/dx8sdk', 'tools/vs6sp6', 'tools/extlibs', '.venv', 'iso')


def git_common(root):
    r = subprocess.run(['git', '-C', root, 'rev-parse', '--path-format=absolute', '--git-common-dir'],
                       capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 else None


def main_checkout(root):
    common = git_common(root)
    return os.path.dirname(common) if common else root


def host_dir(root):
    return os.path.join(main_checkout(root), 'tools', 'winehost')


def prefix_dir(root):
    name = '%s-%08x' % (os.path.basename(root), zlib.crc32(os.fsencode(root)))
    return os.path.join(host_dir(root), 'prefix', name)


def wine_env(prefix):
    return dict(os.environ, WINEPREFIX=prefix, WINEDEBUG='-all', WINEDLLOVERRIDES='mscoree,mshtml,winemenubuilder.exe=', DISPLAY='')


@contextlib.contextmanager
def locked(path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w') as f:
        fcntl.flock(f, fcntl.LOCK_EX)
        yield


def download(host, name, unpack):
    """host/<name>/, unpacked from its pinned download; appears only when complete"""
    final = os.path.join(host, name)
    if os.path.isdir(final):
        return final
    url, want = DOWNLOADS[name]
    print('winehost: downloading %s' % url, file=sys.stderr, flush=True)
    archive = os.path.join(host, name + '.download')
    req = urllib.request.Request(url, headers={'User-Agent': 'racers2-winehost'})
    with urllib.request.urlopen(req, timeout=120) as r, open(archive, 'wb') as out:
        shutil.copyfileobj(r, out)
    with open(archive, 'rb') as f:
        got = hashlib.file_digest(f, 'sha256').hexdigest()
    if got != want:
        sys.exit('winehost: %s has SHA-256 %s, expected %s (not unpacked)' % (url, got, want))
    tmp = final + '.tmp'
    shutil.rmtree(tmp, ignore_errors=True)
    unpack(archive, tmp)
    os.replace(tmp, final)
    os.remove(archive)
    return final


def unzip(archive, to):
    with zipfile.ZipFile(archive) as z:
        z.extractall(to)


def untar(archive, to):
    with tarfile.open(archive) as t:
        t.extractall(to, filter='data')


def exclude(main, lines):
    """keep the links out of git status (.gitignore's directory patterns do not match a link)"""
    path = os.path.join(git_common(main), 'info', 'exclude')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    have = open(path).read().splitlines() if os.path.exists(path) else []
    missing = [x for x in lines if x not in have]
    if missing:
        with open(path, 'a') as f:
            f.write('\n'.join([''] + missing) + '\n')


def link_shared(root):
    main = main_checkout(root)
    if os.path.samefile(main, root):
        return
    exclude(main, ['/' + i for i in SHARED_ITEMS])
    for item in SHARED_ITEMS:
        src, dst = os.path.join(main, item), os.path.join(root, item)
        if os.path.exists(src) and not os.path.lexists(dst):
            os.symlink(src, dst)


def make_prefix(root, python):
    prefix = prefix_dir(root)
    done = os.path.join(prefix, '.lr2-ready')
    with locked(prefix + '.lock'):
        if os.path.exists(done):
            return prefix
        print('winehost: creating the Wine prefix %s' % prefix, file=sys.stderr, flush=True)
        env = wine_env(prefix)
        # to /dev/null: Wine's service processes keep whatever they inherit open
        quiet = dict(stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=env)
        if os.path.isdir(prefix):   # left half made or half deleted: wineboot can hang on it
            subprocess.call(['wineserver', '-k'], **quiet)   # this prefix's server only
            shutil.rmtree(prefix)
        if subprocess.call(['wineboot', '--init'], **quiet) != 0:
            subprocess.call(['wineserver', '-k'], **quiet)
            sys.exit('winehost: wineboot failed for ' + prefix)
        subprocess.call(['wineserver', '--wait'], **quiet)
        for link, target in ((os.path.join(prefix, 'dosdevices', DRIVE + ':'), root),
                             (os.path.join(prefix, 'drive_c', 'py'), os.path.join(python, 'tools'))):
            if os.path.lexists(link):
                os.remove(link)
            os.symlink(target, link)
        open(done, 'w').close()
    return prefix


def setup(root=ROOT):
    """make everything for the checkout at root -> (wine prefix, 7-Zip directory)"""
    if not shutil.which('wine') or not shutil.which('wineserver'):
        sys.exit('winehost: wine is not installed (with 32-bit support: the VC6 tools are 32-bit)')
    root = os.path.abspath(root)
    host = host_dir(root)
    os.makedirs(host, exist_ok=True)
    with locked(os.path.join(host, 'download.lock')):
        python = download(host, 'python', unzip)
        sevenzip = download(host, '7zip', untar)
    link_shared(root)
    return make_prefix(root, python), sevenzip


if __name__ == '__main__':
    print(setup(sys.argv[1] if len(sys.argv) > 1 else ROOT)[0])
