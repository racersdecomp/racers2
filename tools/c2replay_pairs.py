#!/usr/bin/env python
"""c2replay_pairs.py - forced PAIRS of allocator decisions, from the single-decision table of c2replay_rows.py (cx22).

  python tools/c2replay_pairs.py SINGLES_DIR OUTDIR [--jobs N] [--top T] [--deep D] [--cap C] 0xADDR ...

SINGLES_DIR holds <unit>.tsv written by c2replay_rows.py (fn site k old new rc changed score). For each function
that no single decision brings to 100:
  1. the T best single decisions (one per distinct score, only those that changed the code) are combined two at a
     time (different decision points);
  2. each of the D best is also combined with every other single decision that changed the code (at most C of
     them, best score first).
The saved set of the unit (build/c2replay/<unit>) must be the one the singles were measured on. One process per unit
(two runs of one set must not overlap), N units at a time. Writes OUTDIR/<unit>.tsv
(fn site1 k1 v1 site2 k2 v2 rc score) and prints per function: baseline, best single, pairs tried, best pair.
A forced decision is not checked by c2 (see c2replay_force.py): a 100 says the original's bytes are reachable with
those two choices, nothing more.
"""
import argparse
import concurrent.futures
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
RNAME = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 6: 'ebp', 7: 'esi', 8: 'edi'}


def dname(site, k, v):
    return '%s %d %s' % (site, k, v if site == 'cursor' else RNAME.get(v, v))


def read_singles(path, fn):
    rows = []
    for line in open(path, errors='replace'):
        f = line.rstrip('\n').split('\t')
        if len(f) < 8 or f[0].lower() != fn.lower() or not f[7]:
            continue
        rows.append((f[1], int(f[2]), int(f[4]), f[6] == 'True', float(f[7])))
    return rows


def one_unit(unit, fns, sdir, outdir, top, deep, cap):
    import c2replay as C
    import c2replay_force as FO
    import c2replay_il as IL
    import c2replay_mut as M
    d = C.set_dir(unit)
    if not C.fresh(d, unit):    # the singles table was measured on this set: do not silently replace it
        sys.exit('c2replay_pairs: saved set of %s is missing or stale: run c2replay_rows.py again' % unit)
    C.ensure(unit, pin=True)
    sc = C.Score()
    u = IL.Unit(d)
    st = FO.sites(C, d)
    out = open(os.path.join(outdir, unit + '.tsv'), 'a')
    for fn in fns:
        addr = int(fn, 16)
        name = FO.fn_name(u, fn)
        rows = read_singles(os.path.join(sdir, unit + '.tsv'), fn)
        base = sc.score(addr, u.meta['unit'], os.path.join(u.dir, 'ref.obj'))
        if not rows:
            print('%s %s baseline %s | no single data' % (fn, unit, base), flush=True)
            continue
        best1 = max(r[4] for r in rows)
        if best1 >= 99.995:
            b = max(rows, key=lambda r: r[4])
            print('%s %s baseline %.2f | single 100.00 (%s) | pairs not needed' % (fn, unit, base, dname(*b[:3])), flush=True)
            continue
        chg = sorted([r for r in rows if r[3]], key=lambda r: -r[4])
        seen, tops = set(), []
        for r in chg:
            if r[4] in seen:
                continue
            seen.add(r[4])
            tops.append(r)
            if len(tops) >= top:
                break
        pairs = []
        for i in range(len(tops)):
            for j in range(i + 1, len(tops)):
                pairs.append((tops[i], tops[j]))
        for a in tops[:deep]:
            for b in chg[:cap]:
                pairs.append((a, b))
        done = set()
        best, bestp, n = -1.0, None, 0
        for a, b in pairs:
            if (a[0], a[1]) == (b[0], b[1]):
                continue
            key = tuple(sorted([a[:3], b[:3]]))
            if key in done:
                continue
            done.add(key)
            rc, obj, _wr, w = FO.force(C, d, name, [a[:3], b[:3]], st=st)
            score = None
            if rc == 0 and obj:
                _changed, _others, score = FO.judge(C, M, u, name, obj, addr, sc)
            shutil.rmtree(w, ignore_errors=True)
            n += 1
            out.write('%s\t%s\t%d\t%d\t%s\t%d\t%d\t%s\t%s\n' % (fn, a[0], a[1], a[2], b[0], b[1], b[2], rc,
                                                              '' if score is None else '%.2f' % score))
            out.flush()
            if score is not None and score > best:
                best, bestp = score, (a, b)
            if best >= 99.995:
                break
        print('%s %s baseline %.2f | single best %.2f | %d pairs, best %s' % (
            fn, unit, base, best1, n,
            '-' if bestp is None else '%.2f (%s + %s)' % (best, dname(*bestp[0][:3]), dname(*bestp[1][:3]))), flush=True)
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('sdir')
    ap.add_argument('outdir')
    ap.add_argument('fns', nargs='*')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--top', type=int, default=10)
    ap.add_argument('--deep', type=int, default=3)
    ap.add_argument('--cap', type=int, default=60)
    ap.add_argument('--unit')
    a = ap.parse_args()
    os.makedirs(a.outdir, exist_ok=True)
    if a.unit:
        return one_unit(a.unit, a.fns, a.sdir, a.outdir, a.top, a.deep, a.cap)
    import c2replay_rows as R
    groups = {}
    for fn in a.fns:
        fn = fn.split('=')[0]
        u = R.unit_of(int(fn, 16))
        if u and os.path.exists(os.path.join(a.sdir, u + '.tsv')):
            groups.setdefault(u, []).append(fn)
        else:
            print('%s: no unit or no single table' % fn, flush=True)

    def work(item):
        u, fns = item
        p = subprocess.run([sys.executable, os.path.abspath(__file__), a.sdir, a.outdir, '--unit', u, '--top', str(a.top),
                            '--deep', str(a.deep), '--cap', str(a.cap)] + fns, capture_output=True, text=True)
        lines = [l for l in p.stdout.splitlines() if l.startswith('0x')]
        if p.returncode or not lines:
            lines.append('%s: worker rc %s %s' % (u, p.returncode, p.stderr[-300:].replace(chr(10), ' | ')))
        return lines
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        for lines in ex.map(work, list(groups.items())):
            for l in lines:
                print(l, flush=True)
    return 0


if __name__ == '__main__':
    sys.exit(main())
