"""objscore.py - score functions of an EXISTING object file exactly as fscore would (fr1, 2026-12-05).

  python tools/objscore.py OBJ UNIT.cpp 0xADDR [0xADDR ...] [--diff]

For objects that no source produced: the forced compiles of `regsplit.py --force / --nofree` (build/regprio/rp-*/u.obj),
c2replay force / mutate outputs. Uses fscore's snapshot and reccmp scorer, so the number is the one tools/cmp.sh would
print for that code. Prints `0xaddr score% (build y%)`. `score(obj, unit, addrs)` is the importable form.
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fscore as fs   # noqa: E402


def score(obj, unit, addrs, diff=False):
    """-> [(addr, ratio or None, build ratio or None, diff text)]"""
    bdir = os.path.abspath(os.path.join(fs.ROOT, os.environ.get('LR2_BUILD', 'build')))
    fs.ensure_pairing_hook()
    sc = fs.Scoring(fs.snapshot(bdir))
    out = []
    for ad in addrs:
        r = sc.score(ad, os.path.basename(unit), obj)
        b = sc.build.get(ad)
        txt = ''
        if diff and r and r.get('result') is not None:
            from permuter.score import diff_text
            txt = diff_text(r['result'])
        out.append((ad, None if not r or r['ratio'] < 0 else r['ratio'], b['matching'] if b else None, txt))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('obj')
    ap.add_argument('unit')
    ap.add_argument('addr', nargs='+')
    ap.add_argument('--diff', action='store_true')
    a = ap.parse_args()
    for ad, r, b, txt in score(a.obj, a.unit, [int(x, 16) for x in a.addr], a.diff):
        print('0x%x %s (build %s)' % (ad, 'n/a' if r is None else '%.2f%%' % (100 * r),
                                      'n/a' if b is None else '%.2f%%' % (100 * b)))
        if txt:
            print(txt)


if __name__ == '__main__':
    main()
