#!/usr/bin/env python
"""namehash.py - c1xx's identifier hash: which LOCAL NAMES decide the order of a function's symbol records (hsh1).

VC6's front end (c1xx.dll) hands a function's locals to the back end in symbol-table WALK order, not declaration
order (rule FR-10). The walk is: bucket 0 -> 15 of a 16-bucket table, inside a bucket the LATER-declared symbol
first. The bucket is the low 4 bits of the interning hash cmp4 read for the unit-level table (c1xx 0x10401213,
notes/vc6_numbering.md section 7; there the mask is 0x3ff):

    h = 0;  for each byte c of the identifier:  h = c + (h >> 4) + 4 * h   (32 bit)
    bucket = ((h >> 16) ^ h) & 15

c2 numbers its symbols in record order, so the names of the locals decide every tie that keys on symbol records:
the frame packer's equal-density order (FR-10), alias-list order, user-symbol ids (X16 / X31 operand order, TP1).

  python tools/namehash.py hash NAME [NAME ...]              bucket of each name
  python tools/namehash.py check UNIT.cpp [...]              model against the saved IL of every function of the units
  python tools/namehash.py fn UNIT.cpp 0xADDR [--rename OLD=NEW ...]
        the function's local records (bucket, key, size) and the order the model predicts after the renames, with
        the pairs that change places (size >= 8 = aggregates = frame-packer candidates are marked *)
  python tools/namehash.py search UNIT.cpp 0xADDR [--rounds 2] [--only NAME,NAME] [--min-gain 0.01] [--out F.tsv]
        c2 alone (tools/c2replay.py, no front end): for every local and every other bucket, put the record where a
        rename into that bucket would put it, run c2, score against the original. Prints every move that changes the
        score, takes the best one and repeats (--rounds). A gain here is a NAME-decided tie: pick a name with
        `names` and confirm with fscore / cmp.sh.
  python tools/namehash.py scan UNIT.cpp [...] [--out F.tsv]
        which functions are name-sensitive at all: three c2 runs per unit with every function's locals in three
        other reachable orders; lists the functions whose score moves (unit, address, score now, the three scores).
        Appends to F.tsv and skips units already in it. Run `search` on the hits.
  python tools/namehash.py names --bucket B[,B..] [--like REGEX] [--top 40]
        identifiers already used in src/ (most frequent first) that fall into the bucket(s): natural candidates
  python tools/namehash.py rename UNIT.cpp 0xADDR OLD=NEW [...] [--out FILE]
        a copy of the unit with the locals renamed inside that function only (for `fscore.py --src FILE`)

Model status: hash + bucket walk + LIFO chain MEASURED (frx1's record order of 0x4ea690, his 30 name probes, and
`check` over whole units). Records with no name (compiler temporaries) are not in the table and keep their place.
"""
import argparse
import collections
import os
import re
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

NB = 16
PARAM = 3       # storage class of a parameter record: parameters come in REVERSE declaration order, `this` last


def ihash(name):
    h = 0
    for c in name.encode('latin-1'):
        h = (c + (h >> 4) + 4 * h) & 0xffffffff
    return h


def bucket(name, mask=NB - 1):
    h = ihash(name)
    return ((h >> 16) ^ h) & mask


# ---------------------------------------------------------------- record runs of one function
def runs(syms):
    """maximal runs of neighbouring variable records of one level -> [[rec, ...], ...]"""
    out, cur = [], []
    for r in syms:
        var = r.kind in (1, 2) and r.f['class'] != PARAM
        if var and (not cur or cur[-1].f['level'] == r.f['level']):
            cur.append(r)
        else:
            if cur:
                out.append(cur)
            cur = [r] if var else []
    if cur:
        out.append(cur)
    return out


def model_order(recs, names=None):
    """the order the model predicts for the named records of one run (unnamed ones keep their index).
    names: {record index in run: name} overrides (renames)."""
    names = names or {}
    named = [i for i, r in enumerate(recs) if (names.get(i) or r.f['name'])]
    srt = sorted(named, key=lambda i: (bucket(names.get(i) or recs[i].f['name']), -recs[i].f['key']))
    out = list(range(len(recs)))
    for slot, i in zip(named, srt):
        out[slot] = i
    return out


def load_unit(unit):
    import c2replay as C
    import c2replay_il as IL
    d = unit if os.path.isdir(unit) else C.ensure(unit)
    return C, IL, IL.Unit(d)


# ---------------------------------------------------------------- check
def cmd_check(a):
    tot = ok = fns = fok = 0
    for unit in a.units:
        tot0 = tot
        C, IL, u = load_unit(unit)
        bad = []
        seen = set()
        for f in u.funcs:
            if f.f['sy'] in seen:
                continue
            seen.add(f.f['sy'])
            _, syms = u.body(f)
            good = True
            for run in runs(syms):
                n = sum(1 for r in run if r.f['name'])
                if n < 2:
                    continue
                tot += 1
                if model_order(run) == list(range(len(run))):
                    ok += 1
                else:
                    good = False
                    bad.append((f.f['name'], [(r.f['name'], bucket(r.f['name']) if r.f['name'] else -1, r.f['key'])
                                              for r in run]))
            fns += 1
            fok += good
        print('%s: %d functions, %d record runs with 2+ named locals, model wrong in %d' % (
            os.path.basename(unit), len(seen), tot - tot0, len(bad)))
        for name, run in bad[:a.show]:
            print('   %s: %s' % (name[:60], ' '.join('%s:%d:%d' % x for x in run)))
    print('TOTAL: %d/%d runs in model order; %d/%d functions' % (ok, tot, fok, fns))


# ---------------------------------------------------------------- fn
def describe(run, order=None, names=None):
    names = names or {}
    out = []
    for i in (order or range(len(run))):
        r = run[i]
        nm = names.get(i) or r.f['name']
        out.append('%s%s(b%s,%d)' % ('*' if r.f['size'] >= 8 else '', nm or '(temp)',
                                     bucket(nm) if nm else '-', r.f['size']))
    return ' '.join(out)


def parse_renames(items):
    m = {}
    for it in items or ():
        o, n = it.split('=')
        m[o] = n
    return m


def cmd_fn(a):
    C, IL, u = load_unit(a.unit)
    f = u.find(a.addr)
    _, syms = u.body(f)
    ren = parse_renames(a.rename)
    for k, run in enumerate(runs(syms)):
        if not any(r.f['name'] for r in run):
            continue
        print('run %d (level %d, %d records): %s' % (k, run[0].f['level'], len(run), describe(run)))
        if model_order(run) != list(range(len(run))):
            print('   MODEL DISAGREES with the saved order: predicted %s' % describe(run, model_order(run)))
        names = {i: ren[r.f['name']] for i, r in enumerate(run) if r.f['name'] in ren}
        if names:
            new = model_order(run, names)
            print('   after renames: %s' % describe(run, new, names))
            pos = {i: p for p, i in enumerate(new)}
            flips = []
            for x in range(len(run)):
                for y in range(x + 1, len(run)):
                    if pos[x] > pos[y]:
                        big = run[x].f['size'] >= 8 and run[y].f['size'] >= 8
                        flips.append('%s%s<>%s' % ('*' if big else '', names.get(x) or run[x].f['name'] or '(temp)',
                                                   names.get(y) or run[y].f['name'] or '(temp)'))
            print('   pairs that change places (%d; * = both aggregates): %s' % (len(flips), ' '.join(flips)))


# ---------------------------------------------------------------- search (c2 alone)
def permuted_files(M, IL, d, addr, orders):
    """saved set with the function's record runs reordered, orders = {run index: order} -> (Full, files)"""
    F = M.Full(d)
    u = F.u
    f = u.find(addr)
    syms, _ = F.syms[f.f['sy']]
    sy = u.data['sy']
    for k, order in orders.items():
        run = runs(syms)[k]
        if list(order) != list(range(len(run))):
            F.edits.append(('sy', run[0].off, run[-1].end, b''.join(run[i].raw(sy) for i in order), False))
    return F, f, F.files()


def cmd_search(a):
    import c2replay as C
    import c2replay_il as IL
    import c2replay_mut as M
    d = a.unit if os.path.isdir(a.unit) else C.ensure(a.unit)
    u = IL.Unit(d)
    f = u.find(a.addr)
    _, syms = u.body(f)
    addr = int(a.addr, 16)
    score = C.Score()
    base = score.score(addr, u.meta['unit'], os.path.join(u.dir, 'ref.obj'))
    print('%s %s: base %.2f' % (os.path.basename(a.unit), a.addr, base))
    only = set(a.only.split(',')) if a.only else None
    rows = []
    cache = {}
    taken = {}                  # run index -> order already accepted (kept while later runs are searched)

    def run_order(k, order, tag):
        allo = dict(taken)
        allo[k] = list(order)
        key = tuple(sorted((kk, tuple(o)) for kk, o in allo.items()))
        if key in cache:
            return cache[key]
        F, ff, files = permuted_files(M, IL, d, a.addr, allo)
        rc, obj, log, w = C.run(u.dir, files=files, tag='nh-%s' % tag)
        s = None
        if rc == 0 and obj:
            s = score.score(addr, u.meta['unit'], obj)
        shutil.rmtree(w, ignore_errors=True)
        cache[key] = s
        return s

    for k, run in enumerate(runs(syms)):
        named = [i for i, r in enumerate(run) if r.f['name']]
        if len(named) < 2:
            continue
        names = {}
        cur = base
        if a.verbose:
            print('run %d: %s' % (k, describe(run)))
        for rnd in range(a.rounds):
            best = None
            for i in named:
                nm0 = names.get(i) or run[i].f['name']
                if only and run[i].f['name'] not in only:
                    continue
                for b in range(NB):
                    if b == bucket(nm0):
                        continue
                    trial = dict(names)
                    trial[i] = '\x00%d' % b          # placeholder: a name of bucket b
                    order = order_with_buckets(run, trial)
                    s = run_order(k, order, '%d-%d-%d' % (k, i, b))
                    if s is None:
                        continue
                    if abs(s - cur) > 1e-9:
                        rows.append((rnd, run[i].f['name'], b, cur, s))
                    if abs(s - cur) > 1e-9 and (a.verbose or s > cur):
                        print('   round %d: %s -> bucket %d: %.2f -> %.2f' % (rnd, run[i].f['name'], b, cur, s))
                    if s > cur + a.min_gain and (best is None or s > best[0]):
                        best = (s, i, b)
            if not best:
                break
            s, i, b = best
            names[i] = '\x00%d' % b
            cur = s
            taken[k] = order_with_buckets(run, names)
            print('   round %d TAKEN: %s -> bucket %d (%.2f)' % (rnd, run[i].f['name'], b, s))
        if names:
            print('   RESULT run %d: %.2f -> %.2f with %s' % (k, base, cur, ', '.join(
                '%s in bucket %s' % (run[i].f['name'], n[1:]) for i, n in names.items())))
            base = cur
    print('%s %s: moves that change the score: %d (%d up, %d down); final %.2f' % (
        os.path.basename(a.unit), a.addr, len(rows), sum(1 for r in rows if r[4] > r[3]),
        sum(1 for r in rows if r[4] < r[3]), base))
    if a.out:
        with open(a.out, 'w') as fh:
            fh.write('round\tname\tbucket\tbefore\tafter\n')
            for r in rows:
                fh.write('%d\t%s\t%d\t%.2f\t%.2f\n' % r)


def order_with_buckets(run, names):
    def bk(i):
        n = names.get(i)
        if n and n[0] == '\x00':
            return int(n[1:])
        return bucket(n or run[i].f['name'])
    named = [i for i, r in enumerate(run) if r.f['name']]
    srt = sorted(named, key=lambda i: (bk(i), -run[i].f['key']))
    out = list(range(len(run)))
    for slot, i in zip(named, srt):
        out[slot] = i
    return out


# ---------------------------------------------------------------- scan (which functions are name-sensitive at all)
def scan_orders(run, extra=0):
    """three orders a set of names can produce: every name in one bucket (latest declared first), each name in its
    own bucket in declaration order (first 16; the rest keep their place), and the present order reversed"""
    named = [i for i, r in enumerate(run) if r.f['name']]
    bykey = sorted(named, key=lambda i: run[i].f['key'])
    outs = []
    for srt in (bykey[::-1], bykey, named[::-1]):
        o = list(range(len(run)))
        for slot, i in zip(named, srt):
            o[slot] = i
        outs.append(o)
    import random
    for v in range(extra):          # further variants: every name in a random bucket (seeded: repeatable)
        rnd = random.Random(1000 + v)
        outs.append(order_with_buckets(run, {i: chr(0) + str(rnd.randrange(NB)) for i in named}))
    return outs


def cmd_scan(a):
    import c2replay as C
    import c2replay_il as IL
    import c2replay_mut as M
    score = C.Score()
    done = set()
    if a.out and os.path.exists(a.out):
        done = set(l.split('\t')[0] for l in open(a.out))
    for unit in a.units:
        unit = os.path.basename(unit)
        if unit in done:
            continue
        lines = []
        try:
            d = C.ensure(unit)
            u = IL.Unit(d)
            addrs = C.unit_addrs(u.meta)
            ref = score.unit_scores(u.meta['unit'], os.path.join(u.dir, 'ref.obj'), addrs)
            hits = {}
            for v in range(a.variants):
                F = M.Full(d)
                sy = F.u.data['sy']
                for off, (syms, _) in F.syms.items():
                    for run in runs(syms):
                        if sum(1 for r in run if r.f['name']) < 2:
                            continue
                        o = scan_orders(run, a.variants - 3)[v]
                        if o != list(range(len(run))):
                            F.edits.append(('sy', run[0].off, run[-1].end, b''.join(run[i].raw(sy) for i in o), False))
                rc, obj, log, w = C.run(u.dir, files=F.files(), tag='nhscan%d' % v)
                if rc == 0 and obj:
                    new = score.unit_scores(u.meta['unit'], obj, addrs)
                    for ad, s in new.items():
                        if ad in ref and abs(s - ref[ad]) > 1e-9:
                            hits.setdefault(ad, {})[v] = s
                else:
                    lines.append('%s\tERROR\tc2 rc %s variant %d' % (unit, rc, v))
                shutil.rmtree(w, ignore_errors=True)
            for ad in sorted(hits):
                lines.append('%s\t0x%x\t%.2f\t%s' % (unit, ad, ref[ad], '\t'.join(
                    '%.2f' % hits[ad][v] if v in hits[ad] else '=' for v in range(a.variants))))
            if not lines:
                lines.append('%s\t-\tno function changes score (%d functions)' % (unit, len(ref)))
        except Exception as e:      # noqa: BLE001 - a scan must go on to the next unit
            lines.append('%s\tERROR\t%s' % (unit, str(e).replace('\n', ' ')[:200]))
        for l in lines:
            if '\t-\t' not in l:
                print(l, flush=True)
        if a.out:
            with open(a.out, 'a') as fh:
                fh.write('\n'.join(lines) + '\n')


# ---------------------------------------------------------------- names
IDENT = re.compile(r'\b[a-z][A-Za-z0-9_]{0,23}\b')
SKIP = set('if else for while do return int float char short long unsigned void const static inline class struct '
           'public private protected virtual new delete this sizeof switch case default break continue typedef union '
           'enum extern goto signed double bool true false namespace template operator friend'.split())


def cmd_names(a):
    want = set(int(x) for x in a.bucket.split(','))
    cnt = collections.Counter()
    src = os.path.join(ROOT, 'src')
    for fn in os.listdir(src):
        if fn.endswith(('.cpp', '.h')):
            with open(os.path.join(src, fn), encoding='latin-1') as fh:
                for m in IDENT.finditer(fh.read()):
                    w = m.group(0)
                    if w not in SKIP and not w.startswith(('m_', 'p_', 'g_', 's_', 'c_')) and 'unk' not in w.lower():
                        cnt[w] += 1
    like = re.compile(a.like, re.I) if a.like else None
    hits = [(w, n) for w, n in cnt.most_common() if bucket(w) in want and (not like or like.search(w))]
    for w, n in hits[:a.top]:
        print('%-24s bucket %2d  used %d' % (w, bucket(w), n))


# ---------------------------------------------------------------- rename (source)
def rename_in_function(text, addr, ren):
    m = re.search(r'//\s*(FUNCTION|STUB):\s*LEGORACERS2\s+0x0*%x\b' % int(addr, 16), text, re.I)
    if not m:
        raise SystemExit('no FUNCTION marker for %s' % addr)
    n = re.compile(r'//\s*(FUNCTION|STUB|GLOBAL|VTABLE):').search(text, m.end())
    end = n.start() if n else len(text)
    body = text[m.end():end]
    total = 0
    for old, new in ren.items():
        body, c = re.subn(r'(?<![\w.>])%s\b' % re.escape(old), new, body)
        total += c
    return text[:m.end()] + body + text[end:], total


def cmd_rename(a):
    path = a.unit if os.path.exists(a.unit) else os.path.join(ROOT, 'src', a.unit)
    with open(path, encoding='latin-1', newline='') as fh:
        text = fh.read()
    new, n = rename_in_function(text, a.addr, parse_renames(a.renames))
    out = a.out or path
    with open(out, 'w', encoding='latin-1', newline='') as fh:
        fh.write(new)
    print('%d replacements -> %s' % (n, out))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('hash'); p.add_argument('names', nargs='+')
    p = sub.add_parser('check'); p.add_argument('units', nargs='+'); p.add_argument('--show', type=int, default=3)
    p = sub.add_parser('fn'); p.add_argument('unit'); p.add_argument('addr'); p.add_argument('--rename', nargs='*')
    p = sub.add_parser('search'); p.add_argument('unit'); p.add_argument('addr')
    p.add_argument('--rounds', type=int, default=2); p.add_argument('--only'); p.add_argument('--out')
    p.add_argument('--min-gain', type=float, default=0.01); p.add_argument('--verbose', action='store_true')
    p = sub.add_parser('scan'); p.add_argument('units', nargs='+'); p.add_argument('--out')
    p.add_argument('--variants', type=int, default=3)
    p = sub.add_parser('names'); p.add_argument('--bucket', required=True); p.add_argument('--like')
    p.add_argument('--top', type=int, default=40)
    p = sub.add_parser('rename'); p.add_argument('unit'); p.add_argument('addr'); p.add_argument('renames', nargs='+')
    p.add_argument('--out')
    a = ap.parse_args()
    if a.cmd == 'hash':
        for n in a.names:
            print('%-24s hash %08x  bucket %2d  (unit-level table: %#05x)' % (n, ihash(n), bucket(n), bucket(n, 0x3ff)))
    else:
        globals()['cmd_' + a.cmd](a)


if __name__ == '__main__':
    main()
