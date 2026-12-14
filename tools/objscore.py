"""objscore.py - folded into `fscore.py --obj` (plan_1214 2.4, tools lane sco36, 2026-12-14).

The implementation is now fscore.obj_score; this file keeps the old name / import for one week:

  python tools/objscore.py OBJ UNIT.cpp 0xADDR [0xADDR ...] [--diff]
  == python tools/fscore.py --obj OBJ --unit UNIT.cpp 0xADDR [...] [--diff]
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fscore as fs  # noqa: E402


def score(obj, unit, addrs, diff=False):
    """-> [(addr, ratio or None, build ratio or None, diff text)]"""
    return fs.obj_score(obj, unit, addrs, diff)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('obj')
    ap.add_argument('unit')
    ap.add_argument('addr', nargs='+')
    ap.add_argument('--diff', action='store_true')
    a = ap.parse_args()
    argv = ['fscore.py', '--obj', a.obj, '--unit', a.unit] + (['--diff'] if a.diff else []) + a.addr
    old = sys.argv
    sys.argv = argv
    try:
        return fs.main()
    finally:
        sys.argv = old


if __name__ == '__main__':
    sys.exit(main())
