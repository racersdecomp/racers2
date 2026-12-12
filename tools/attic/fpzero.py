"""Sign-of-zero audit (fpw3): where the original computes `0.0f - x` (fld 0; fsub), `x + 0.0f` or `0.0f * x` and our
build uses fchs / drops the term (or the reverse). The results differ only in the sign of a zero (-0.0 vs +0.0), but
that sign can change a later compare / copysign / division.

usage: python tools/fpzero.py [--build DIR] [0xADDR ...]     (default: every function below 100% in build/reccmp.json)
Counts, per function and per side, the nodes   Z0-x  = -(c(0),x)    Z-neg = neg(x)    Z+0 = +(c(0),x)   Z*0 = *(c(0),x)
over all float events (fporder's symbolic interpreter) and lists the functions whose counts differ."""
import os, sys, json, re, argparse
import builddir
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fporder as F


def count(events):
    c = {'0-x': 0, 'neg': 0, '+0': 0, '*0': 0, 'x-0': 0}

    def walk(n):
        if isinstance(n, str):
            return
        op, kids = n
        if op == '-' and len(kids) == 2:
            if kids[0] == 'c(0)':
                c['0-x'] += 1
            if kids[1] == 'c(0)':
                c['x-0'] += 1
        elif op == 'neg':
            c['neg'] += 1
        elif op == '+' and 'c(0)' in kids:
            c['+0'] += 1
        elif op == '*' and 'c(0)' in kids:
            c['*0'] += 1
        for k in kids:
            walk(k)
    for k, v, a in events:
        try:
            walk(F._parse(v)[0])
        except Exception:
            pass
    return c


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addr', nargs='*')
    ap.add_argument('--build', default=builddir.default())
    a = ap.parse_args()
    shared = os.environ.get('LR2_SHARED') or F.ROOT
    if not os.path.exists(os.path.join(shared, 'iso')):
        shared = os.path.join(os.path.dirname(os.path.dirname(F.ROOT)), 'lr2')
    orig = F.Image(os.path.join(shared, 'iso', 'install', 'LEGO Racers 2.exe'))
    ours = F.Image(os.path.join(a.build, 'LEGORacers2.exe'))
    data = json.load(open(os.path.join(a.build, 'reccmp.json')))['data']
    want = [int(x, 16) for x in a.addr]
    ents = [e for e in data if (int(e['address'], 16) in want if want else
                                (e.get('matching', 1) < 1.0 and not e.get('library')))]
    F.SHAPE = False
    for e in sorted(ents, key=lambda e: int(e['address'], 16)):
        r = F.analyse(orig, ours, e)
        if r is None:
            continue
        co, cr = count(r['events_orig']), count(r['events_ours'])
        if co != cr:
            print('%s %s (%.1f%%)  orig %s  ours %s' % (e['address'], e.get('name'), 100 * (e.get('matching') or 0),
                  {k: v for k, v in co.items() if v}, {k: v for k, v in cr.items() if v}))


if __name__ == '__main__':
    main()
