#!/usr/bin/env python
"""reccmp_fresh.py <build dir> [<project root>] [--copy-to FILE]: exit 0 when <build>/reccmp.json (from a reccmp run that
started at <build>/reccmp.start) is newer than
everything reccmp reads (LEGORacers2.exe/.pdb, reccmp-build.yml, reccmp-project.yml, tools/orig_sizes.csv and every
file under the project's source roots src/, third_party/), i.e. re-running reccmp would give the same result;
exit 1 otherwise. --copy-to also copies the fresh JSON there (atomic). perfB: lets tools/cmp.sh, precheck.py and
ship.py skip a duplicate ~30-60 s reccmp run right after a build that already wrote the JSON.
LR2_RECCMP_ALWAYS=1 disables the shortcut (always "stale")."""
import os
import shutil
import sys

SRC_ROOTS = ('src', 'third_party')


def newest(paths):
    m = 0.0
    for p in paths:
        try:
            m = max(m, os.path.getmtime(p))
        except OSError:
            pass
    return m


def tree_newest(root):
    m = 0.0
    for d, dirs, files in os.walk(root):
        dirs[:] = [x for x in dirs if x not in ('.git', '__pycache__')]
        for f in files:
            try:
                m = max(m, os.path.getmtime(os.path.join(d, f)))
            except OSError:
                pass
        try:
            m = max(m, os.path.getmtime(d))     # a deleted file bumps its directory
        except OSError:
            pass
    return m


def fresh(bdir, proj):
    if os.environ.get('LR2_RECCMP_ALWAYS'):
        return False
    js = os.path.join(bdir, 'reccmp.json')
    try:
        # inputs are compared with the moment reccmp STARTED (tools/cmp.sh touches reccmp.start first), so an edit made
        # while it ran counts as newer; no stamp (JSON written by something else) = stale
        t = os.path.getmtime(os.path.join(bdir, 'reccmp.start'))
        if os.path.getsize(js) < 1000 or os.path.getmtime(js) < t:
            return False
    except OSError:
        return False
    inputs = [os.path.join(bdir, f) for f in ('LEGORacers2.exe', 'LEGORacers2.pdb', 'reccmp-build.yml')] + \
             [os.path.join(proj, 'reccmp-project.yml'), os.path.join(proj, 'tools', 'orig_sizes.csv'),
              os.path.join(proj, 'tools', 'immrelocs.py')]
    if any(not os.path.exists(p) for p in inputs[:2]):
        return False
    m = newest(inputs)
    for r in SRC_ROOTS:
        m = max(m, tree_newest(os.path.join(proj, r)))
    return m < t


def main():
    a = sys.argv[1:]
    dest = None
    if '--copy-to' in a:
        i = a.index('--copy-to')
        dest = a[i + 1]
        del a[i:i + 2]
    if not a:
        print(__doc__)
        return 2
    bdir = a[0]
    proj = a[1] if len(a) > 1 else os.path.dirname(os.path.abspath(bdir))
    if not fresh(bdir, proj):
        return 1
    if dest:
        shutil.copyfile(os.path.join(bdir, 'reccmp.json'), dest + '.tmp')
        os.replace(dest + '.tmp', dest)
    return 0


if __name__ == '__main__':
    sys.exit(main())
