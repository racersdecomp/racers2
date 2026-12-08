"""Refuse branches whose HISTORY carries build artifacts or binary blobs (tool8, 2026-12-08).

The public repository gets every commit of a landed branch, not just its final tree: w/sva24 swept 281 build .obj files
in with `git add -A` and deleted them one commit later, which would still have published them. So every commit in
base..tip is examined, merge commits against each parent:
  - added file with a build-artifact extension (ARTIFACT_EXT), or under build/ or ghidra_proj*/
  - added or changed file larger than MAX_BYTES
Content that a merge takes unchanged from a parent already contained in base is not the branch's doing and is skipped.
Used by tools/mergequeue.py (submit) and tools/land.py (every land, also hand-run ones).
"""
import re
import subprocess

ARTIFACT_EXT = ('.obj', '.o', '.lib', '.exe', '.dll', '.pdb', '.ilk', '.idb', '.pch', '.exp', '.res')
MAX_BYTES = 1024 * 1024
SHOW_FILES = 15


def _git(cwd, *a, **kw):
    p = subprocess.run(['git'] + list(a), cwd=cwd, capture_output=True, input=kw.get('input'))
    return p.returncode, p.stdout.decode('utf-8', 'replace'), p.stderr.decode('utf-8', 'replace').strip()


def _need(cwd, *a, **kw):
    rc, out, err = _git(cwd, *a, **kw)
    if rc:
        raise RuntimeError('git %s: %s' % (a[0], err[:200]))
    return out


def artifact_path(path):
    p = path.lower()
    return p.endswith(ARTIFACT_EXT) or bool(re.match(r'(build|ghidra_proj[^/]*)/', p))


def find(cwd, base, tip):
    """-> [(commit, path, why)] for base..tip, oldest commit first. Raises RuntimeError if git cannot answer."""
    changes = []   # (commit, parents, path, status, blob)
    for line in _need(cwd, 'rev-list', '--reverse', '--topo-order', '--parents', '%s..%s' % (base, tip), '--').splitlines():
        commit, parents = line.split()[0], line.split()[1:]
        for parent in parents or [None]:
            pair = [parent, commit] if parent else ['--root', commit]
            raw = _need(cwd, 'diff-tree', '-r', '-z', '--no-renames', '--no-commit-id', '--diff-filter=AMT', *pair).split('\0')
            for meta, path in zip(raw[0::2], raw[1::2]):
                f = meta.split()   # :oldmode newmode oldblob newblob status
                if f[1] != '160000':
                    changes.append((commit, parents, path, f[4], f[3]))
    if not changes:
        return []
    blobs = sorted({c[4] for c in changes})
    out = _need(cwd, 'cat-file', '--batch-check=%(objectname) %(objectsize)', input=('\n'.join(blobs) + '\n').encode())
    size = {l.split()[0]: int(l.split()[1]) for l in out.splitlines() if l.split()[1].isdigit()}
    public = {}   # parent -> is it contained in base?
    hits, seen = [], set()
    for commit, parents, path, status, blob in changes:
        why = []
        if status == 'A' and artifact_path(path):
            why.append('build artifact')
        if size.get(blob, 0) > MAX_BYTES:
            why.append('%.1f MB' % (size[blob] / 1048576.0))
        if not why or (commit, path) in seen:
            continue
        inherited = False
        for p in parents:
            if p not in public:
                public[p] = _git(cwd, 'merge-base', '--is-ancestor', p, base)[0] == 0
            if public[p] and _git(cwd, 'rev-parse', '--verify', '-q', '%s:%s' % (p, path))[1].strip() == blob:
                inherited = True
                break
        if not inherited:
            seen.add((commit, path))
            hits.append((commit, path, ', '.join(why)))
    return hits


def summary(hits):
    """one line for a LAND-RESULT / ledger entry"""
    commits = sorted({h[0] for h in hits}, key=[h[0] for h in hits].index)
    return '%d file(s) in commit(s) %s, e.g. %s; rewrite the branch without them' % (
        len(hits), ' '.join(c[:7] for c in commits[:4]), hits[0][1])


def message(hits, branch):
    lines = ['REFUSED: %s adds build artifacts / large files in its history (they would be pushed to the public repo):' % branch]
    by_commit = {}
    for commit, path, why in hits:
        by_commit.setdefault(commit, []).append('%s (%s)' % (path, why))
    for commit, files in by_commit.items():
        lines.append('  commit %s: %d file(s)' % (commit[:10], len(files)))
        lines += ['    ' + f for f in files[:SHOW_FILES]]
        if len(files) > SHOW_FILES:
            lines.append('    ... and %d more' % (len(files) - SHOW_FILES))
    lines += ['Deleting them in a later commit does NOT help: rewrite the branch without them. In your worktree, with a clean tree:',
              '  git merge integration',
              '  git reset --soft "$(git merge-base integration HEAD)"   # one staged change set = your net work',
              '  git restore --staged <any listed file still staged>',
              '  git commit        # then check git show --stat HEAD and submit again',
              'Never git add -A / git commit -a: add files by name.']
    return '\n'.join(lines)
