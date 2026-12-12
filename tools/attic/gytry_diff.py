#!/usr/bin/env python
"""Diff the 100% lists of two saved tools/cmp.sh outputs: python tools/gytry_diff.py BASE.txt NEW.txt"""
import re
import sys


def load(f):
    d = {}
    for ln in open(f, encoding='utf-8', errors='replace'):
        m = re.match(r'\s+(.*) \((0x[0-9a-f]+)\) is ([0-9.]+)% similar', ln)
        if m:
            d[m.group(2)] = (float(m.group(3)), m.group(1))
    return d


def main():
    a, b = load(sys.argv[1]), load(sys.argv[2])
    ea = {k for k, v in a.items() if v[0] == 100}
    eb = {k for k, v in b.items() if v[0] == 100}
    print('exact: %d of %d -> %d of %d' % (len(ea), len(a), len(eb), len(b)))
    for k in sorted(ea - eb):
        print('  LOST  %s %s -> %s' % (k, a[k][1][:60], b[k][0] if k in b else 'not compared'))
    for k in sorted(eb - ea):
        print('  GAIN  %s %s <- %s' % (k, b[k][1][:60], a[k][0] if k in a else 'not compared'))
    return 0


if __name__ == '__main__':
    sys.exit(main())
