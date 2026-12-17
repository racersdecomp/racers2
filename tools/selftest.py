#!/usr/bin/env python
"""selftest.py - one runner for the tools' selftests (plan_1214 2.4, tools lane sco36).

    python tools/selftest.py                 # run every selftest
    python tools/selftest.py slots queue     # run only these
    python tools/selftest.py --list          # names and the command each one runs
    options: --timeout S (per test, default 1800), -v (echo each test's output as it runs)

Each test keeps its own file / entry point (they are also runnable on their own); this only runs them in order and
summarises PASS / FAIL. Exit 0 = every selected test passed.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)

# name -> the command after the python executable (relative to tools/)
TESTS = [
    ('g10system', ['g10system.py', '--selftest']),
    ('dwarf1', ['ps2/dwarf1.py', '--selftest']),
    ('headless', ['headless_selftest.py']),
    ('iltools', ['iltools_selftest.py']),
    ('objlink', ['objlink_selftest.py']),
    ('queue', ['queue_selftest.py']),
    ('register', ['progress_data.py', '--register', '--selftest']),
    ('regression_gate', ['regression_gate_selftest.py']),
    ('slots', ['slots.py', 'selftest']),
]
NAMES = [n for n, _ in TESTS]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('tests', nargs='*', help='names to run (default: all)')
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--timeout', type=int, default=1800)
    ap.add_argument('-v', '--verbose', action='store_true')
    a = ap.parse_args(argv)
    table = dict(TESTS)
    if a.list:
        for n, cmd in TESTS:
            print('%-16s python tools/%s' % (n, ' '.join(cmd)))
        return 0
    sel = a.tests or NAMES
    bad = [n for n in sel if n not in table]
    if bad:
        sys.exit('selftest: unknown test(s): %s (known: %s)' % (' '.join(bad), ' '.join(NAMES)))
    results = []
    for n in sel:
        cmd = [sys.executable, os.path.join(HERE, table[n][0])] + table[n][1:]
        print('== %s: %s' % (n, ' '.join(table[n])), flush=True)
        try:
            p = subprocess.run(cmd, cwd=ROOT, stdout=None if a.verbose else subprocess.PIPE,
                               stderr=subprocess.STDOUT, text=True, errors='replace', timeout=a.timeout)
            ok = p.returncode == 0
            out = '' if a.verbose else (p.stdout or '')
        except subprocess.TimeoutExpired as e:
            ok = False
            out = 'timed out after %d s' % a.timeout
        results.append((n, ok))
        if not ok and not a.verbose:
            tail = [ln for ln in out.splitlines() if ln.strip()][-15:]
            print('\n'.join(tail))
        print('%-16s %s' % (n, 'PASS' if ok else 'FAIL'), flush=True)
    failed = [n for n, ok in results if not ok]
    print('selftest: %d/%d passed%s' % (len(results) - len(failed), len(results),
                                        '' if not failed else ' (failed: %s)' % ' '.join(failed)))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
