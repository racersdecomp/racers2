#!/usr/bin/env python
"""Compare two reccmp JSON files entry by entry (address, name, matching, stub, effective match).
usage: cmpjson.py A.json B.json   -> prints differing entries, exit 1 if any.
       cmpjson.py --strict A.json B.json   -> compares EVERY field of EVERY entry (and the top-level keys except the
       timestamp), after replacing each file's worktree path (the build directory's parent) by <WT>: the proof that a
       cached build equals an uncached one."""
import json
import sys


def load(p):
    return {(e.get('type'), e['address']): e for e in json.load(open(p))['data']}


def strict(pa, pb):
    import os
    docs = []
    for p in (pa, pb):
        raw = open(p, encoding='utf-8', errors='replace').read()
        wt = os.path.dirname(os.path.dirname(os.path.abspath(p)))  # <wt>/<build>/reccmp.json
        for v in {wt, wt.replace(chr(92), '/'), wt.replace(chr(92), chr(92) * 2)}:
            raw = raw.replace(v, '<WT>')
        docs.append(json.loads(raw))
    a, b = docs
    bad = 0
    for k in sorted(set(a) | set(b)):
        if k not in ('data', 'timestamp') and a.get(k) != b.get(k):
            print('DIFF top-level key', k)
            bad += 1
    ea = {(e.get('type'), e['address']): e for e in a['data']}
    eb = {(e.get('type'), e['address']): e for e in b['data']}
    for k in sorted(set(ea) | set(eb), key=str):
        if ea.get(k) != eb.get(k):
            bad += 1
            if bad <= 20:
                x, y = ea.get(k) or {}, eb.get(k) or {}
                print('DIFF', k, {f: (x.get(f), y.get(f)) for f in set(x) | set(y) if x.get(f) != y.get(f)})
    print('strict: %d / %d entries, %d differing' % (len(ea), len(eb), bad))
    return 1 if bad else 0


def main():
    if sys.argv[1] == '--strict':
        return strict(sys.argv[2], sys.argv[3])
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
