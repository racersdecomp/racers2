"""lr2common.py - the helpers every tool used to copy (plan_1214 2.4, tools lane sco36).

Import it instead of defining your own:

    import lr2common
    lr2common.SHARED              # main checkout (read-only reference material)
    lr2common.git('rev-parse', 'HEAD')             # stdout str, raises on failure
    lr2common.git('status', '--short', check=False)
    rc, out, err = lr2common.git_rc('merge-base', 'integration', 'HEAD')
    lr2common.shared_root()       # LR2_SHARED or the main checkout owning this worktree
    lr2common.build_dir()         # $LR2_BUILD under the worktree root, or build/
    lr2common.vc_env()            # env with the VC6 toolchain on PATH/INCLUDE
    lr2common.pe_sections(exe)    # [(name, va, vsize, raw_size, raw_ptr)] with absolute VAs

Nothing here writes outside the worktree; SHARED comes from tools/lr2paths.py.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)

sys.path.insert(0, HERE)
import lr2paths  # noqa: E402

SHARED = lr2paths.SHARED


def shared_root():
    """The main checkout: $LR2_SHARED, else the checkout that owns this worktree, else the repo root."""
    if os.environ.get('LR2_SHARED'):
        return os.environ['LR2_SHARED']
    try:
        out = subprocess.run(['git', '-C', HERE, 'rev-parse', '--path-format=absolute', '--git-common-dir'],
                             capture_output=True, text=True, check=True).stdout.strip()
        if out:
            return os.path.dirname(out)
    except Exception:
        pass
    return ROOT


def git(*a, **kw):
    """git ... -> stdout (stripped). cwd=..., check=True (raise on a nonzero exit), binary=True -> bytes."""
    cwd = kw.pop('cwd', None)
    check = kw.pop('check', True)
    binary = kw.pop('binary', False)
    if kw:
        raise TypeError('git() got unexpected %s' % ', '.join(sorted(kw)))
    p = subprocess.run(['git'] + [str(x) for x in a], cwd=cwd, capture_output=True,
                       text=not binary, errors=None if binary else 'replace')
    if check and p.returncode:
        err = p.stderr if binary else (p.stderr or '')
        if isinstance(err, bytes):
            err = err.decode(errors='replace')
        raise RuntimeError('git %s: %s' % (' '.join(str(x) for x in a), err.strip()))
    return p.stdout if binary else p.stdout.strip()


def git_rc(*a, **kw):
    """git ... -> (returncode, stdout, stderr), stripped strings; cwd=..."""
    cwd = kw.pop('cwd', None)
    if kw:
        raise TypeError('git_rc() got unexpected %s' % ', '.join(sorted(kw)))
    p = subprocess.run(['git'] + [str(x) for x in a], cwd=cwd, capture_output=True, text=True, errors='replace')
    return p.returncode, p.stdout.strip(), p.stderr.strip()


def build_dir(name=None):
    """Absolute build directory: name, else $LR2_BUILD, else build/ under the worktree root."""
    return os.path.join(ROOT, name or os.environ.get('LR2_BUILD') or 'build')


def vc_env(env=None, extra_path=()):
    """A copy of env with the VC6 SP5 toolchain on PATH and its INCLUDE set (the compile tools' setup)."""
    vc = os.path.join(SHARED, 'tools', 'msvc600-sp5', 'VC98')
    e = dict(os.environ if env is None else env)
    e['INCLUDE'] = os.path.join(vc, 'Include')
    parts = [x for x in list(extra_path) + [os.path.join(vc, 'Bin'), e.get('PATH', '')] if x]
    e['PATH'] = os.pathsep.join(parts)
    return e


def pe_sections(path):
    """PE sections as (name, va, vsize, raw_size, raw_ptr); va is absolute (ImageBase added)."""
    import pefile
    pe = pefile.PE(str(path), fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    return [(s.Name.rstrip(b'\0').decode(errors='replace'), base + s.VirtualAddress, s.Misc_VirtualSize,
             s.SizeOfRawData, s.PointerToRawData) for s in pe.sections]
