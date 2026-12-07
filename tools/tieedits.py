#!/usr/bin/env python
"""tieedits.py - which SOURCE EDITS flip an x87 / int operand-order tie, predicted without a build (x87t2, rule X17b).

  python tools/tieedits.py src/unit.cpp --fn 0xADDR --variant SPEC.py [NAME ...]
                           [--target NAME | --want "A>B" ...] [--score] [--jobs 4] [-v]

Every operand-order tie is c2's rank compare (X16, notes/vc6_numbering.md 9-11): the larger leaf hash is loaded first,
user symbol = id << 5, optimizer temp = id << 6. Which ids the operands get is a pure function of the source text:
  * own symbols: `this`, params last-to-first, then locals at their FIRST reference (not their declaration);
  * pieces of a split aggregate (each referenced field of a local struct): at their first reference; in the
    function's own text after the new locals of the same statement, inside an inline expansion in the EXPANSION phase
    (after every own symbol) in the helper body's reference order (X17b);
  * expansion symbols (`this`, params, locals of an inlined body): after all own symbols, recycled LIFO from the
    records freed by earlier expansions (tiepredict --ids shows every `free`); a by-value param bound to a plain
    symbol argument is replaced by that symbol (no record compare); bound to an expression it stays a symbol;
  * optimizer temps: value-numbering misses in block order (X17).
So a candidate edit can be judged by recompiling under tiepredict's logger (seconds, no link, no score) and checking
the compares. This tool runs tiepredict on every variant of a spec and ranks them against a TARGET verdict set:
  --target NAME   the compares of variant NAME (e.g. a banned device form that measured 100: its compares are what
                  the original needs; the tool then finds the NATURAL variants with the same verdicts)
  --want "A>B"    explicit: operand label A must go first against B (labels as printed, e.g. "v+4:flt4>p_s",
                  "[tmp+0x0]>i"); several allowed
Operand labels are id-free (`sym#13(v+0:flt4)` -> `v+0:flt4`, `[sym#5(p)+0x8]` -> `[p+0x8]`, `[tmp#1a0+0x0]` ->
`[tmp+0x0]`), so the same compare is recognised across variants whose ids differ. Compares between two expression
nodes (`expr(op ..)`) are listed only as a count (their hash is a sum of operand hashes).
--score fscores the variants that meet every target compare (or all with --score-all) through tools/fscore.py.

SPEC.py is the fscore / tryv format: VARIANTS = {name: [(old, new[, count]), ...]}, optional CHAIN (applied to every
variant). Header edits ('x.h', old, new) are not supported here (use fscore --variant). The unchanged unit is the
variant "base".
"""
import argparse
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
SCRATCH = os.path.join(ROOT, 'build', 'tieedits')

LINE_RE = re.compile(r'^\S+\s+(.+?) ([0-9a-f]{8}) vs (.+?) ([0-9a-f]{8})  -> (.+?) first\s+\[hash\]')


def label(op):
    op = op.strip()
    m = re.match(r'^\[sym#[0-9a-f]+\(([^)]*)\)\+(0x[0-9a-f]+)\]$', op)
    if m:
        return '[%s+%s]' % m.groups()
    m = re.match(r'^\[tmp#[0-9a-f]+\+(0x[0-9a-f]+)\]$', op)
    if m:
        return '[tmp+%s]' % m.group(1)
    m = re.match(r'^sym#[0-9a-f]+\(([^)]*)\)$', op)
    if m:
        return m.group(1)
    m = re.match(r'^tmp#[0-9a-f]+$', op)
    if m:
        return 'tmp'
    return op


def parse(text):
    """-> (list of (a, b, winner) with labels, number of expr-expr compares)"""
    out, nexpr = [], 0
    for ln in text.split('\n'):
        m = LINE_RE.match(ln)
        if not m:
            continue
        a, ka, b, kb, first = m.groups()
        if a.startswith('expr(') and b.startswith('expr('):
            nexpr += 1
            continue
        la, lb = label(a), label(b)
        if la == lb:
            continue                       # self compare (list order), never decides anything
        w = la if first.startswith(a) else lb if first.startswith(b) else ('=' if 'list order' in first else first)
        if 'list order' in first:
            w = la                          # tie: the list order keeps a first
        out.append((la, lb, w))
    return out, nexpr


def keyed(cmps):
    """compare list -> {(pairkey, k): winner}; k numbers repeated compares of the same two labels in order"""
    seen, d = {}, {}
    for a, b, w in cmps:
        pk = tuple(sorted((a, b)))
        k = seen.get(pk, 0)
        seen[pk] = k + 1
        d[(pk, k)] = w
    return d


def apply_reps(src, reps):
    for r in reps:
        if len(r) == 3 and isinstance(r[0], str) and r[0].endswith('.h'):
            raise ValueError('header edits are not supported by tieedits (use fscore --variant)')
        old, new = r[0], r[1]
        cnt = r[2] if len(r) > 2 else 1
        n = src.count(old)
        if n == 0:
            raise ValueError('text not found: %r' % old[:60])
        if cnt == 1 and n != 1:
            raise ValueError('text found %d times (give a count): %r' % (n, old[:60]))
        src = src.replace(old, new) if cnt in (0, -1) else src.replace(old, new, cnt)
    return src


def run_tp(unit, fn, path, extra):
    cmd = [sys.executable, os.path.join(HERE, 'tiepredict.py'), path, '--fn', fn, '--ids', '--quiet'] + extra
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, cwd=ROOT, timeout=900)
    t = p.stdout.decode('latin-1')
    if p.returncode != 0 and 'vs' not in t:
        return None, t[-600:]
    return t, None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('--fn', required=True)
    ap.add_argument('--variant', required=True)
    ap.add_argument('names', nargs='*')
    ap.add_argument('--target')
    ap.add_argument('--want', action='append', default=[])
    ap.add_argument('--alias', action='append', default=[], help='A=B: read operand label A as B (same role, other name)')
    ap.add_argument('--score', action='store_true')
    ap.add_argument('--score-all', action='store_true')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--tp-arg', action='append', default=[],
                    help='extra tiepredict argument, e.g. --tp-arg=--temps (raw output saved as <variant>/tp.txt)')
    a = ap.parse_args()

    unit = os.path.abspath(a.unit if os.path.exists(a.unit) else os.path.join(ROOT, a.unit))
    base_src = open(unit, encoding='latin-1').read()
    g = {}
    exec(open(a.variant, encoding='utf-8').read(), g)
    V = g.get('VARIANTS', {})
    chain = [r for c in g.get('CHAIN', []) for r in V[c]]
    names = [n for n in V if (not a.names or n in a.names) and n not in g.get('CHAIN', [])]
    todo = [('base', [])] + [(n, V[n]) for n in names]
    os.makedirs(SCRATCH, exist_ok=True)
    tmpd = tempfile.mkdtemp(prefix='te-', dir=SCRATCH)

    def one(item):
        n, reps = item
        try:
            s = apply_reps(base_src, chain + list(reps))
        except ValueError as e:
            return n, None, str(e)
        d = os.path.join(tmpd, re.sub(r'\W', '_', n))
        os.makedirs(d, exist_ok=True)
        path = os.path.join(d, os.path.basename(unit))
        open(path, 'w', encoding='latin-1', newline='').write(s)
        t, err = run_tp(unit, a.fn, path, a.tp_arg)
        if t is not None:
            open(os.path.join(d, 'tp.txt'), 'w', encoding='latin-1').write(t)   # raw tiepredict output (ids/temps)
        return n, t, err

    with ThreadPoolExecutor(max(1, a.jobs)) as ex:
        res = list(ex.map(one, todo))
    parsed = {}
    for n, t, err in res:
        if t is None:
            print('%-24s ERROR %s' % (n, (err or '').strip().split('\n')[-1][:150]))
            continue
        cmps, nexpr = parse(t)
        al = dict(x.split('=', 1) for x in a.alias)
        cmps = [(al.get(x, x), al.get(y, y), al.get(w, w)) for x, y, w in cmps]
        parsed[n] = (keyed(cmps), nexpr)

    # target set
    if a.target:
        if a.target not in parsed:
            sys.exit('target variant %s did not compile' % a.target)
        target = parsed[a.target][0]
    else:
        target = {}
    wants = []
    for w in a.want:
        x, y = w.split('>', 1)
        wants.append((x.strip(), y.strip()))
    if target and wants:                    # a want overrides the target's verdict for that pair
        wp = set(tuple(sorted(w)) for w in wants)
        target = dict((k, v) for k, v in target.items() if k[0] not in wp)
    if not target and not wants:
        target = parsed.get('base', ({}, 0))[0]
        print('(no --target / --want: showing each variant against base)')

    rows = []
    for n, (d, nexpr) in parsed.items():
        ok, bad, miss = 0, [], []
        for k, w in target.items():
            if k not in d:
                miss.append(k)
            elif d[k] == w:
                ok += 1
            else:
                bad.append((k, w, d[k]))
        for x, y in wants:
            pk = tuple(sorted((x, y)))
            hits = [(k, v) for k, v in d.items() if k[0] == pk]
            if not hits:
                miss.append((pk, 0))
            for k, v in hits:
                if v == x:
                    ok += 1
                else:
                    bad.append((k, x, v))
        extra = [k for k in d if k not in target] if target else []
        rows.append((len(bad), len(miss), n, ok, bad, miss, extra, nexpr))
    rows.sort(key=lambda r: (r[0], r[1], r[2] != 'base'))
    print('%-24s %5s %5s %5s %5s %5s  %s' % ('variant', 'ok', 'flip', 'miss', 'extra', 'expr',
                                            'compares that differ from the target'))
    for nb, nm, n, ok, bad, miss, extra, nexpr in rows:
        desc = '; '.join('%s: %s (want %s)' % ('/'.join(k[0]), got, w) for k, w, got in bad[:4])
        if len(bad) > 4:
            desc += '; +%d' % (len(bad) - 4)
        print('%-24s %5d %5d %5d %5d %5d  %s' % (n, ok, nb, nm, len(extra), nexpr, desc))
        if a.v:
            for k in miss:
                print('%28s missing %s' % ('', '/'.join(k[0])))
            for k in extra:
                print('%28s extra   %s -> %s' % ('', '/'.join(k[0]), parsed[n][0][k]))
    if a.score or a.score_all:
        sel = [r[2] for r in rows if r[2] != 'base' and (a.score_all or (r[0] == 0 and r[1] == 0))]
        if not sel:
            print('nothing to score (no variant meets every target compare; --score-all scores all)')
            return
        addr = a.fn
        cmd = [sys.executable, os.path.join(HERE, 'fscore.py'), addr, '--unit', os.path.basename(unit),
               '--variant', a.variant, '--names'] + sel
        print('\nfscore:', ' '.join(sel))
        subprocess.run(cmd, cwd=ROOT)


if __name__ == '__main__':
    main()
