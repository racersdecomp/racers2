"""The build directory every tool should read: $LR2_BUILD (a name under the worktree root, as in cmp.sh) or build/.

    import builddir
    bdir = builddir.default()          # absolute path
    builddir.say(bdir)                 # prints "build dir: ..." to stderr (so a stale/wrong build is visible)
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def name():
    return os.environ.get('LR2_BUILD') or 'build'


def default():
    return os.path.join(ROOT, name())


def say(bdir):
    sys.stderr.write('build dir: %s\n' % os.path.abspath(str(bdir)))
