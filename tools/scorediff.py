#!/usr/bin/env python
"""scorediff.py BASE.json NEW.json - compare reccmp scores by address only (names may differ: renames).
Prints every entry whose match percentage changed (or that appeared/vanished) and `SCOREDIFF changed=N`; exit 1 if N>0.
Entry fields: address, matching (0..1), name."""
import json
import sys


def load(p):
    d = {}
    for e in json.load(open(p))['data']:
        m = e.get('matching')
        if m is None:
            continue
        d[(e.get('type'), e['address'])] = (m, e.get('name'))
    return d


def main():
    a = load(sys.argv[1])
    b = load(sys.argv[2])
    n = 0
    for k in sorted(set(a) | set(b), key=str):
        va, vb = a.get(k), b.get(k)
        if va is None or vb is None or abs(va[0] - vb[0]) > 1e-9:
            n += 1
            print('CHANGED', k[1], va, vb)
    print('SCOREDIFF changed=%d' % n)
    return 1 if n else 0


if __name__ == '__main__':
    sys.exit(main())
