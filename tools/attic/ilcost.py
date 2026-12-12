#!/usr/bin/env python
"""ilcost.py - exact front-end IL size (the inliner's F.size, function record `size`) and code digest per function.

  python tools/ilcost.py TEST.cpp [TEST2.cpp ...] [--unit renderstate.cpp] [--grep SUBSTR]

Each TEST.cpp is captured through c2replay as if it were --unit (same flags as that unit), then one line per function
defined in it: IL size, code digest (bytes of the compiled function, relocations masked), decorated name.
Use for IL-cost tables: two variants of an idiom in two functions (or files); the size delta is the inliner-budget
cost (budget = 2 * size), the digest says whether the code is identical. (xr11, 2026-12-03)
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ilmeasure as M  # noqa: E402
import ildiff as D  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('files', nargs='+')
    ap.add_argument('--unit', default='renderstate.cpp')
    ap.add_argument('--grep', default='')
    a = ap.parse_args()
    for n, fp in enumerate(a.files):
        d, log = M.capture(a.unit, open(fp, encoding='latin-1').read(), 'ilcost%d_%d' % (os.getpid(), n))
        if d is None:
            print('%s: capture failed\n%s' % (fp, log))
            continue
        try:
            u = D.unit(d)
            obj = os.path.join(d, 'ref.obj')
            for f in u.funcs:
                nm = f.f['name']
                if a.grep not in nm:
                    continue
                try:
                    dg = M.fn_digest(obj, nm)
                except Exception as e:  # noqa: BLE001
                    dg = 'nodigest'
                sz = f.prims[f.f['sy_prim'] + 1][2]  # S after the symbol offset = IL size (sym+0x6d)
                print('%-24s IL %5d  code %s  %s' % (os.path.basename(fp)[:24], sz, str(dg)[:12], nm))
        finally:
            M.release(d)


if __name__ == '__main__':
    main()
