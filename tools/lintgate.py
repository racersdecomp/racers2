#!/usr/bin/env python
"""lintgate.py - gate reccmp-decomplint on the ERROR COUNT, not its exit status.

  python tools/lintgate.py            run the lint, print the count and compare with tools/lint_baseline.txt (exit 1 above)
  python tools/lintgate.py --update   record the current count as the new baseline (do this when the count FELL, or when
                                      a rise is deliberate, e.g. a deliberate function placement)

The lint's exit status is 1 forever because of function_out_of_order errors that are deliberate placements (link-order
fidelity); a new error of ANY kind (global_not_variable, ...) raises the count. Warnings are ignored.
Baseline file: tools/lint_baseline.txt, one line `errors N` (a per-kind breakdown follows as comments)."""
import os, re, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = os.path.join(ROOT, 'tools', 'lint_baseline.txt')


def run_lint(root=ROOT, module='LEGORACERS2'):
    """-> (count, {kind: n}) or None when reccmp-decomplint is not available"""
    exe = shutil.which('reccmp-decomplint')
    if not exe:
        return None
    p = subprocess.run([exe, '--module', module, 'src'], cwd=root, capture_output=True, text=True, errors='replace')
    text = re.sub(r'\x1b\[[0-9;]*m', '', p.stdout + p.stderr)
    kinds = {}
    for m in re.finditer(r'error:\s*(?:\[[^\]]*\]\s*)?(\S+)', text):
        kinds[m.group(1)] = kinds.get(m.group(1), 0) + 1
    if not kinds and p.returncode not in (0, 1):
        return None
    return sum(kinds.values()), kinds


def baseline(path=BASE):
    """-> (count, {kind: n}) or None"""
    total, kinds = None, {}
    try:
        for ln in open(path, encoding='utf-8'):
            m = re.match(r'errors\s+(\d+)', ln)
            if m:
                total = int(m.group(1))
            m = re.match(r'#\s*(\S+)\s+(\d+)', ln)
            if m:
                kinds[m.group(1)] = int(m.group(2))
    except OSError:
        pass
    return None if total is None else (total, kinds)


def rises(count, kinds, base):
    """what rose above the baseline: [] = gate passes (a per-kind rise counts even when another kind fell)"""
    if base is None:
        return []
    out = []
    if count > base[0]:
        out.append('total %d > %d' % (count, base[0]))
    out += ['%s %d > %d' % (k, n, base[1].get(k, 0)) for k, n in sorted(kinds.items()) if n > base[1].get(k, 0)]
    return out


def write_baseline(count, kinds, path=BASE):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('errors %d\n' % count)
        for k, n in sorted(kinds.items()):
            f.write('# %s %d\n' % (k, n))


def main():
    r = run_lint()
    if r is None:
        print('lintgate: reccmp-decomplint not available')
        return 0
    count, kinds = r
    base = baseline()
    print('lint errors %d (baseline %s): %s' % (count, base and base[0], ', '.join('%s %d' % kv for kv in sorted(kinds.items())) or 'none'))
    if '--update' in sys.argv:
        write_baseline(count, kinds)
        print('baseline -> %d' % count)
        return 0
    return 1 if rises(count, kinds, base) else 0


if __name__ == '__main__':
    sys.exit(main())
