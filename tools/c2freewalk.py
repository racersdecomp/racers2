#!/usr/bin/env python
"""c2freewalk.py - model of c2's constant free walk FUN_1072f55d (xr22; notes/vc6_register_allocation.md "xr22 additions").

  python tools/c2freewalk.py LOG [LOG ...]                      validate the model on `c2forcepop ids` logs
  python tools/c2freewalk.py LOG --win A:B [--shift D] [--want K,K]   what-if: S window under a symbol-number shift

The rule [R + M]. Constants live in a 64-bucket hash (DAT_1079d750, FUN_10727f41). The key is the value for an
immediate (operand kind 7), the symbol number of the base symbol for an address constant (kind 3 and others), and
the bucket is key % 64. A new constant symbol is PREPENDED to its bucket chain, so a chain is newest-first, which is
highest range id first because the range is allocated right after the insert (0x10728153). After the function's
ranges are built, FUN_1072f55d walks buckets 0..63, each chain head-to-tail, and frees the range of every constant
that is not worth a register ([[sym+0x30]+0x14] < 1): FUN_10724a85 called from 0x1072f5e5, which pushes the record
on the LIFO free list DAT_107ae038. So

    walk order = sort by (bucket ascending, id descending)
    S (later REUSE pop order, top of stack first) = reverse(walk order) = (bucket descending, id ascending)

`c2forcepop ids` logs carry `bkt N opk K` on walk FREEs (caller 1072f5e5). Validation checks the logged walk order
against the sort and the following REUSE pops against S (ignoring REUSEs whose record is freed again first, i.e.
the user variables that borrow ids and hand them back in reverse).

What-if: --shift D adds D to the key of every non-immediate (opk != 7) entry, which is what declaring D more global
symbols before them does (they are numbered in declaration order). --win A:B prints S[A:B] (the window that a later
block's pieces take in first-use order); --want K,K names the window offsets that should hold the highest ids.
"""
import sys


def parse(p):
    walk, rest = [], []
    for l in open(p):
        t = l.split()
        if not t:
            continue
        if t[0] == 'FREE' and 'bkt' in t:
            i = t.index('bkt')
            walk.append((int(t[2], 16), int(t[i + 1]), int(t[i + 3], 16), t[4]))
        elif walk:
            rest.append(t)
    return walk, rest


def order(walk, shift=0):
    w = [(i, (b + shift) % 64 if k != 7 else b, k, v) for i, b, k, v in walk]
    return sorted(w, key=lambda e: (e[1], -e[0]))


def validate(p):
    walk, rest = parse(p)
    pred = order(walk)
    ok = [e[0] for e in pred] == [e[0] for e in walk]
    S = [e[0] for e in reversed(walk)]
    # simulate the stack from the walk on: S pops are the REUSEs that take a walk record off the top
    st, popped, bad = list(reversed(S)), [], 0
    for t in rest:
        if t[0] == 'FREE':
            st.append(int(t[2], 16))
        elif t[0] == 'REUSE':
            i = int(t[2], 16)
            if st and st[-1] == i:
                st.pop()
                popped.append(i)
            else:
                bad += 1
    sp = [i for i in popped if i in S]
    first = []
    for i in sp:
        if i not in first:
            first.append(i)
    sok = first == S[:len(first)]
    print('%s: %d walk frees; walk == sort(bucket asc, id desc): %s; first-time S pops %d match S prefix: %s; lifo misses %d'
          % (p, len(walk), ok, len(first), sok, bad))
    if not ok:
        for a, b in zip(walk, pred):
            if a[0] != b[0]:
                print('  first mismatch: logged id %x bkt %d, predicted id %x bkt %d' % (a[0], a[1], b[0], b[1]))
                break
    return ok and sok


def main():
    a = sys.argv[1:]
    if '--win' not in a:
        r = all([validate(p) for p in a if not p.startswith('--')])
        sys.exit(0 if r else 1)
    p = a[0]
    lo, hi = map(int, a[a.index('--win') + 1].split(':'))
    want = [int(x) for x in a[a.index('--want') + 1].split(',')] if '--want' in a else []
    shifts = [int(a[a.index('--shift') + 1])] if '--shift' in a else range(64)
    walk, _ = parse(p)
    for d in shifts:
        S = [e[0] for e in reversed(order(walk, d))]
        w = S[lo:hi]
        top = sorted(range(len(w)), key=lambda k: -w[k])[:len(want)]
        hit = sorted(top) == sorted(want) if want else None
        print('shift %2d  S[%d:%d] = %s%s' % (d, lo, hi, ' '.join('%x' % x for x in w),
                                            ('  top offsets %s%s' % (sorted(top), '  WANT' if hit else '')) if want else ''))


if __name__ == '__main__':
    main()
