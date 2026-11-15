#!/usr/bin/env python
"""Integrator helper: land a worker branch on `integration` when it merges cleanly and does not regress.

  tools/land.sh <branch> [--wt DIR] [--no-build]

Works in the integrator worktree (default ../lr2-wt/integrator, branch integration; --wt or LR2_INTEGRATOR
selects another worktree, e.g. a scratch worktree for testing). Steps:
  1. refuse if the worktree has tracked modifications; remember ORIG = HEAD; run `precheck --static` (baseline)
  2. git merge <branch>: fast-forward or clean merge only. Any conflict -> `git merge --abort`, list the
     conflicted files and hunk counts, exit 2 ("needs the Opus integrator"); the tree is left untouched
  3. `precheck.sh --base ORIG`: static checks a-d,g, clean-incremental build (tools/cmp.sh regenerates
     src/stubs_auto.cpp through autostub.py), reccmp delta vs ORIG (check e: every function at 100% in ORIG
     must still be), new FAILs in a-d,g compared with the baseline
  4. all good -> commit the regenerated stubs (amended into the merge commit, or a new commit after a
     fast-forward), print the delta, exit 0. Anything bad -> `git reset --hard ORIG`, print a short report, exit 1.
Nothing is ever pushed.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHARED = os.environ.get('LR2_SHARED', ROOT)


def sh(cmd, cwd, check=False):
    return subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, errors='replace')


def git(wt, *a):
    return sh(['git'] + list(a), wt).stdout.strip()


def precheck(wt, *args):
    # the target worktree's own precheck (precheck.sh builds in the tree its script lives in)
    script = os.path.join(wt, 'tools', 'precheck.sh')
    if not os.path.exists(script):
        script = os.path.join(ROOT, 'tools', 'precheck.sh')
    p = sh(['bash', script] + list(args), wt)
    return p.stdout + p.stderr


def parse(out):
    """-> {letter: (status, set of detail lines without line numbers)}"""
    res, cur = {}, None
    for line in out.splitlines():
        m = re.match(r'\[(PASS|FAIL|INFO)\]\s+(\w)\s', line)
        if m:
            cur = m.group(2)
            res[cur] = [m.group(1), set()]
        elif cur and line.startswith('       '):
            res[cur][1].add(re.sub(r':\d+', ':N', line.strip()))
    return res


def main():
    a = sys.argv[1:]
    wt = os.environ.get('LR2_INTEGRATOR') or os.path.join(os.path.dirname(SHARED), 'lr2-wt', 'integrator')
    nobuild = '--no-build' in a
    if '--wt' in a:
        wt = a[a.index('--wt') + 1]
    args = [x for i, x in enumerate(a) if not x.startswith('--') and (i == 0 or a[i - 1] != '--wt')]
    if len(args) != 1:
        print(__doc__)
        return 2
    branch = args[0]
    if sh(['git', 'rev-parse', '--verify', '-q', branch + '^{commit}'], wt).returncode:
        print('land: unknown branch %s' % branch)
        return 2
    if git(wt, 'status', '--porcelain', '--untracked-files=no'):
        print('land: %s has tracked modifications; commit or discard them first' % wt)
        return 2
    orig = git(wt, 'rev-parse', 'HEAD')
    head_name = git(wt, 'rev-parse', '--abbrev-ref', 'HEAD')
    if sh(['git', 'merge-base', '--is-ancestor', branch, 'HEAD'], wt).returncode == 0:
        print('land: %s is already contained in %s (%s)' % (branch, head_name, orig[:7]))
        return 0
    print('land %s into %s @ %s (%s)' % (branch, head_name, orig[:7], wt), flush=True)
    before = parse(precheck(wt, '--static'))

    m = sh(['git', 'merge', '--no-edit', '-m', "Merge branch '%s'" % branch, branch], wt)
    if m.returncode:
        files = git(wt, 'diff', '--name-only', '--diff-filter=U').splitlines()
        report = []
        for f in files:
            try:
                n = open(os.path.join(wt, f), errors='replace').read().count('<<<<<<<')
            except OSError:
                n = 0
            report.append('  %s (%d hunk%s)' % (f, n, '' if n == 1 else 's'))
        sh(['git', 'merge', '--abort'], wt)
        if git(wt, 'rev-parse', 'HEAD') != orig:
            sh(['git', 'reset', '--hard', orig], wt)
        print('land CONFLICT: %d file(s); tree restored to %s; needs the Opus integrator:' % (len(files), orig[:7]))
        print('\n'.join(report) if report else m.stdout[-600:] + m.stderr[-600:])
        return 2
    new = git(wt, 'rev-parse', 'HEAD')
    ff = len(git(wt, 'rev-list', '--parents', '-n', '1', 'HEAD').split()) == 2
    print('  merged cleanly (%s), running precheck + build ...' % ('fast-forward' if ff else 'merge commit'), flush=True)

    problems = []
    delta = ''
    if not nobuild:
        out = precheck(wt, '--base', orig)
        after = parse(out)
        for k, (st, det) in after.items():
            if k in ('e', 'f') or st != 'FAIL':
                continue
            b = before.get(k, ('PASS', set()))
            newdet = det - b[1]
            if b[0] != 'FAIL' or newdet:
                problems.append('precheck %s FAIL: %s' % (k, '; '.join(sorted(newdet))[:400] or '(new)'))
        e = after.get('e')
        if e is None:
            problems.append('precheck produced no build check:\n' + out[-800:])
        elif e[0] == 'FAIL':
            problems.append('build/regression: ' + '; '.join(sorted(e[1]))[:1500] if e[1] else 'build/regression check failed:\n' + out[-800:])
        for line in out.splitlines():
            if line.startswith('[PASS] e') or line.startswith('[FAIL] e'):
                delta = line[9:].strip()
    else:
        before = {}
    if problems:
        sh(['git', 'reset', '--hard', orig], wt)
        print('land FAILED, tree reset to %s (nothing kept):' % orig[:7])
        for p in problems:
            print('  - ' + p)
        return 1
    # regenerated stubs
    dirty = git(wt, 'status', '--porcelain', '--untracked-files=no').splitlines()
    if dirty:
        rest = [l for l in dirty if not l.endswith('src/stubs_auto.cpp')]
        sh(['git', 'add', 'src/stubs_auto.cpp'], wt)
        if ff:
            sh(['git', 'commit', '-q', '-m', 'Regenerate stubs after merging %s' % branch], wt)
        else:
            sh(['git', 'commit', '-q', '--amend', '--no-edit'], wt)
        if rest:
            print('  note: other tracked files changed during the build and were left uncommitted:\n' + '\n'.join(rest))
    print('land OK: %s -> %s  %s' % (orig[:7], git(wt, 'rev-parse', '--short', 'HEAD'), delta))
    return 0


if __name__ == '__main__':
    sys.exit(main())
