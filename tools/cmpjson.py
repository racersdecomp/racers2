#!/usr/bin/env python
"""Compare two reccmp JSON files entry by entry (address, name, matching, stub, effective match).
usage: cmpjson.py A.json B.json   -> prints differing entries, exit 1 if any."""
import json
import sys


def load(p):
    return {(e.get('type'), e['address']): e for e in json.load(open(p))['data']}


def main():
    a, b = load(sys.argv[1]), load(sys.argv[2])
    diffs = []
    for k in sorted(set(a) | set(b), key=str):
        x, y = a.get(k), b.get(k)
        keyf = lambda e: None if e is None else (e.get('name'), e.get('matching'), e.get('stub'), e.get('recomp'), e.get('size'), e.get('effective'))
        if keyf(x) != keyf(y):
            diffs.append((k, keyf(x), keyf(y)))
    for d in diffs[:50]:
        print('DIFF', d)
    full = lambda m: sum(1 for e in m.values() if e.get('type') == 1 and not e.get('stub') and e.get('matching', 0) >= 1.0)
    print('entries %d / %d, differing %d, at 100%%: %d / %d' % (len(a), len(b), len(diffs), full(a), full(b)))
    return 1 if diffs else 0


if __name__ == '__main__':
    sys.exit(main())
