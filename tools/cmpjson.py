#!/usr/bin/env python
"""Compare two reccmp JSON files.

  cmpjson.py A.json B.json            entry by entry (address, name, matching, stub, effective match)
                                     -> prints differing entries, exit 1 if any.
  cmpjson.py --strict A.json B.json  compares EVERY field of EVERY entry (and the top-level keys except the
                                     timestamp), after replacing each file's worktree path (the build directory's
                                     parent) by <WT>: the proof that a cached build equals an uncached one.
  cmpjson.py --summary A.json B.json [--top N]
                                     counts and the largest drops / gains (was tools/rcdiff.py).
  cmpjson.py --by-address A.json B.json
                                     scores by address only (names may differ: renames); prints every entry whose
                                     match percentage changed or that appeared/vanished and
                                     `SCOREDIFF changed=N`; exit 1 if N>0 (was tools/scorediff.py).

A mode that another script used to implement lives here once; the old script is a thin wrapper.
"""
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


def summary(pa, pb, top=15):
    """was tools/rcdiff.py: counts and largest drops / gains."""
    def load_addr(p):
        return {e['address']: e for e in json.load(open(p))['data']}
    a, b = load_addr(pa), load_addr(pb)
    ch = []
    for k, e in b.items():
        o = a.get(k)
        if not o:
            continue
        d = e.get('matching', 0) - o.get('matching', 0)
        if abs(d) > 1e-9:
            ch.append((d, k, e.get('name', ''), o.get('matching', 0), e.get('matching', 0)))
    up = [c for c in ch if c[0] > 0]
    dn = [c for c in ch if c[0] < 0]
    full_gain = [c for c in up if c[4] >= 1.0]
    full_loss = [c for c in dn if c[3] >= 1.0]
    print('changed %d: up %d (to 100%%: %d)  down %d (from 100%%: %d)  net sum %+.2f pts' % (
        len(ch), len(up), len(full_gain), len(dn), len(full_loss), 100 * sum(c[0] for c in ch)))
    print('missing in new: %d' % len([k for k in a if k not in b]))
    for title, lst in (('GAINS', sorted(up, reverse=True)), ('DROPS', sorted(dn))):
        print(title)
        for d, k, n, x, y in lst[:top]:
            print('  %s %-48s %6.2f -> %6.2f' % (k, n[:48], 100 * x, 100 * y))
    return 0


def by_address(pa, pb):
    """was tools/scorediff.py: scores by address only (renames allowed)."""
    def load_score(p):
        d = {}
        for e in json.load(open(p))['data']:
            m = e.get('matching')
            if m is None:
                continue
            d[(e.get('type'), e['address'])] = (m, e.get('name'))
        return d
    a, b = load_score(pa), load_score(pb)
    n = 0
    for k in sorted(set(a) | set(b), key=str):
        va, vb = a.get(k), b.get(k)
        if va is None or vb is None or abs(va[0] - vb[0]) > 1e-9:
            n += 1
            print('CHANGED', k[1], va, vb)
    print('SCOREDIFF changed=%d' % n)
    return 1 if n else 0


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    if argv and argv[0] == '--strict':
        return strict(argv[1], argv[2])
    if argv and argv[0] == '--summary':
        rest = list(argv[1:])
        top = 15
        if '--top' in rest:
            i = rest.index('--top')
            top = int(rest[i + 1])
            del rest[i:i + 2]
        return summary(rest[0], rest[1], top)
    if argv and argv[0] == '--by-address':
        return by_address(argv[1], argv[2])
    a, b = load(argv[0]), load(argv[1])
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
