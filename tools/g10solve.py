"""g10solve.py (fr3) - search symbol-number edits that give chosen ranges of a function chosen range ids (rule G10).

WHOLE TREE (gten1): `g10solve.py --system [--plan "h=+d,..."] [--diff [BASE]] [--score]` - tools/g10system.py: the
tie-sensitive functions as one constraint system over header symbol counts (unit -> allowed residues mod 64; which
functions a header change flips and the unit-local repair). Run --plan BEFORE submitting any header change.

WHY. c2 decides exact colouring ties by range id (equal priority, equal +0x40 key -> the range inserted later =
the higher id pops first; xr21). Ranges made after the constant free walk take their ids from the LIFO free list,
whose order is the walk order of the freed constants: sort(bucket ascending, id descending), bucket = key % 64,
key = the value for an immediate and the c1xx SYMBOL NUMBER for an address constant (string literal, static,
global; xr22, notes/vc6_g10.md). g10predict.py scans ONE lever: a uniform shift of every number (declarations added
before the function). This tool adds the second: symbol numbers are handed out in PARSE ORDER also INSIDE the
function body (fr3, notes/vc6_g10.md "FR3"): a string literal is numbered where it is first written, and a local
declaration, an `if`, a loop, a float->int cast ... between two literals moves the later literal (and everything
after it) against the earlier one. So the keys of a function's own address constants are not one rigid block:

    key(c) = num(c) + U + sum of d_g over the gaps g that lie before c      (mod 64)

U = symbols added before the function (headers / file scope; g10predict weights, G55/G57), d_g = symbols added
inside the body at gap g (between the g-th and the g+1-th function-local address constant in number order).
In-body weights [M] (build/scratch-fr3/numprobe.py; delta of the next literal's number):
    +1  local declaration (any type, any block, initialised or not, used or not; a class temporary too)
    +1  new string literal (0 when the same literal was written earlier in the unit)
    +1  `if` (+2 with `else`), +3 `while`, +4 `for`, +3 goto + label, +6 `switch` with two cases (labels)
    +1  float->int cast (each one), +2 function-local static, +10 a local struct type with one member
     0  `{ }` block, `?:`, `return`, calls (inline or not, member or free), an inline expansion's own locals

HOW. The allocator events of the function (tools/c2forcepop.py `ids` on a c2replay set: constant creation, free
walk, REUSE/NEW of every later range, later frees) are REPLAYED under the modified keys: the walk is re-sorted, every
later allocation pops the simulated free list, every later free pushes the simulated id. The replay is exact while the
event sequence itself does not change (it is checked against the log for the unmodified keys, and `--check` compares a
prediction with a real compile). Ids are then compared inside WINDOWS of the split-piece list.

  python tools/g10solve.py UNIT.cpp 0xADDR                       measure; list address constants, gaps, pieces (+pri)
  python tools/g10solve.py UNIT.cpp 0xADDR --first A:B:k,k ...   search U x one gap (x two with --gaps 2): pieces
        [--keep A:B] [--order i>j] [--gaps 2] [--top N]          A..B-1 (indices of the piece list), piece A+k first
        [--emit SPEC.py]                                         (highest id), then the next k ..; --keep: same id
                                                                 ORDER as now inside A..B-1; --order: piece i above j.
                                                                 --emit writes a tools/fscore.py --variant spec that
                                                                 realises the best N with PADS (extern ints after the
                                                                 last #include for U, unused locals at the gap).
  python tools/g10solve.py UNIT.cpp 0xADDR --apply U=5,g3=2      predicted piece ids for one edit
  python tools/g10solve.py UNIT.cpp 0xADDR --check SRC.cpp --apply U=..,g..=..   compile SRC.cpp (the edited unit),
                                                                 log it, compare the piece ids with the prediction
  python tools/g10solve.py UNIT.cpp 0xADDR --blind [--depth N] [--top N] --emit SPEC.py
        no target known: one pad variant per DISTINCT id order of the later allocations (first N with --depth)
        over U x one gap, cheapest first; fscore them all. "U-only classes" is what g10predict --scan covers.
  --stride A:B:D  adds D symbols at EVERY gap A..B-1 to all candidates (hypothesis test, e.g. "each literal's
        statement has one explicit cast fewer": --stride 0:99:-1); the listed solutions include the stride gaps.
  common: --src FILE (measure this copy of the unit), --work DIR, --refresh (drop the cached measurement)

A pad is a measuring device, not a result: the hit says "the original had d (mod 64) more symbols between these two
literals / before the function". Realise it with a natural form of that weight (table above; G55 for file scope),
then fscore the whole unit (`--others`) and `g10hdr.py` for header edits.
"""
import argparse
import hashlib
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
C_CONST, C_WALK, C_PIECE = '10728158', '1072f5e5', '10721465'


LOCAL_STATIC = re.compile(r'@\?(?:[0-9]|[A-P]+@)\?\?')     # `?x@?4??Fn@..` / `?x@?BC@??Fn@..`: function-local static


def is_local(sym):
    """numbered at the function: string literal, function-local static (any block scope; gtp1: scopes >= 2 were
    missed), `$E` / `$S` thunks and guards."""
    return sym.startswith('??_C@') or bool(LOCAL_STATIC.search(sym)) or sym.startswith('_$E') or \
        sym.startswith('$S') or sym.startswith('_$S')


def measure(unit, addr, src, work, refresh):
    """-> dict(consts=[{id,kind,num,sym,bucket}], events=[...])  cached by source hash."""
    import g10predict as g
    srcp = os.path.abspath(src) if src else g.src_path(unit)
    h = hashlib.md5(open(srcp, 'rb').read()).hexdigest()[:12]
    os.makedirs(work, exist_ok=True)
    cache = os.path.join(work, 'measure_%s.json' % h)
    if os.path.exists(cache) and not refresh:
        return json.load(open(cache))
    setd = os.path.join(work, 'set_%s' % h)
    cmd = [sys.executable, os.path.join(HERE, 'c2replay.py'), 'capture', os.path.basename(unit), '--out', setd]
    if src:
        cmd += ['--src', srcp]
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)
    if not os.path.isdir(setd):
        sys.exit('capture failed: %s %s' % (r.stdout[-600:], r.stderr[-600:]))
    r = subprocess.run([sys.executable, os.path.join(HERE, 'c2forcepop.py'), setd, addr, 'ids'],
                       capture_output=True, text=True, cwd=ROOT)
    open(os.path.join(work, 'ids_%s.txt' % h), 'w').write(r.stdout)
    events = parse_events(r.stdout)
    if not events:
        sys.exit('no allocator events: %s' % r.stderr[-600:])
    # symbol numbers: g10predict's logger on the same source (headers: own dir first, then src/)
    import shutil
    import tempfile
    if src:
        d = tempfile.mkdtemp(prefix='gs-', dir=work)
        cpp = os.path.join(d, os.path.basename(unit))
        shutil.copy(srcp, cpp)
    else:
        cpp = srcp
    fns, _ = g.measure(cpp)
    filt = g.tp.fn_filter(g.src_path(unit), addr)
    sel = [f for f in fns if g.tp.fn_match(filt, f.name)]
    if len(sel) != 1:
        sys.exit('function %s not found in the logged compile (%d hits)' % (addr, len(sel)))
    consts = [dict(id=c['rid'], kind=c['kind'], num=c['num'], sym=c['sym'], bucket=c['bucket'],
                   value=c['value']) for c in sel[0].consts]
    out = dict(consts=consts, events=events, fn=sel[0].name, src=srcp)
    json.dump(out, open(cache, 'w'))
    return out


def parse_events(text):
    ev = []
    for l in text.splitlines():
        t = l.split()
        if not t:
            continue
        if t[0] in ('DONE', 'FREE') and len(t) > 3 and t[1] == 'id':
            i = int(t[2], 16)
            m = re.search(r'caller (\w+)', l)
            lab = ' '.join(t[3:5]) if t[3] == 'const' else t[3]
            ev.append([t[0][0], i, lab, m.group(1) if m else ''])
        elif t[0] == 'ins' and len(t) > 4:
            ev.append(['I', int(t[2], 16), t[4], ''])
    return ev


class Model:
    def __init__(self, m):
        self.consts = m['consts']
        self.events = m['events']
        self.byid = {c['id']: c for c in self.consts}
        self.walk_ids = [e[1] for e in self.events if e[0] == 'F' and e[3] == C_WALK]
        self.freed = set(self.walk_ids)
        # function-local address constants in number order -> gaps
        loc = sorted({c['num'] for c in self.consts if c['kind'] != 7 and c['num'] is not None and is_local(c['sym'])})
        self.locnums = loc
        self.fixed = [c for c in self.consts if c['kind'] != 7 and c['id'] in self.freed
                      and (c['num'] is None or not is_local(c['sym']))]
        # post-walk event list
        k = max(i for i, e in enumerate(self.events) if e[0] == 'F' and e[3] == C_WALK)
        self.post = self.events[k + 1:]
        self.maxconst = max(c['id'] for c in self.consts)

    def bucket(self, c, U, gaps):
        if c['kind'] == 7 or c['num'] is None or not is_local(c['sym']):
            return c['bucket']
        n = c['num'] + U
        for g, d in gaps:
            if c['num'] > self.locnums[g]:
                n += d
        return n % 64

    def walk(self, U=0, gaps=()):
        fr = [self.byid[i] for i in self.walk_ids]
        return [c['id'] for c in sorted(fr, key=lambda c: (self.bucket(c, U, gaps), -c['id']))]

    def replay(self, U=0, gaps=()):
        """-> (list of (old id, new id, label, caller) per post-walk allocation, pri by allocation index)."""
        stack = list(self.walk(U, gaps))
        nxt = self.maxconst + 1
        cur = {}                      # old id -> (new id, alloc index) of the live instance
        for c in self.consts:
            cur[c['id']] = (c['id'], None)
        out = []
        pri = {}
        for e in self.post:
            if e[0] == 'D':
                if stack:
                    n = stack.pop()
                else:
                    n = nxt
                    nxt += 1
                cur[e[1]] = (n, len(out))
                out.append((e[1], n, e[2], e[3]))
            elif e[0] == 'F':
                n, _ = cur.get(e[1], (e[1], None))
                stack.append(n)
            elif e[0] == 'I':
                n, ix = cur.get(e[1], (e[1], None))
                if ix is not None and ix not in pri:
                    pri[ix] = e[2]
        return out, pri

    def pieces(self, U=0, gaps=()):
        out, pri = self.replay(U, gaps)
        return [(o, n, lab, pri.get(ix, '?')) for ix, (o, n, lab, cal) in enumerate(out) if cal == C_PIECE]


def rank(ids):
    s = sorted(ids, reverse=True)
    return tuple(s.index(i) for i in ids)


def parse_apply(spec):
    U, gaps = 0, []
    for part in spec.split(','):
        k, _, v = part.partition('=')
        if k == 'U':
            U = int(v) % 64
        elif k.startswith('g'):
            gaps.append((int(k[1:]), int(v) % 64))
    return U, tuple(gaps)


def unmangle(sym):
    m = re.match(r'\?\?_C@_\w+@\w+@(.*)', sym)
    s = m.group(1) if m else sym
    s = s.replace('?$AA@', '')
    for a, b in (('?5', ' '), ('?2', '\\'), ('?4', '.'), ('?9', '-'), ('?0', ','), ('?3', ':'), ('?1', '/')):
        s = s.replace(a, b)
    return s


def fn_body_span(text, addr):
    m = re.search(r'//\s*FUNCTION:\s*LEGORACERS2\s+%s\b' % addr, text, re.I)
    if not m:
        return None
    n = re.search(r'//\s*(FUNCTION|STUB):\s*LEGORACERS2', text[m.end():])
    return m.start(), (m.end() + n.start()) if n else len(text)


def gap_lines(model, text, addr):
    """line text (unique) in front of which a pad lands in gap g: the line of the first occurrence of the g+1-th
    function-local string. -> {g: line} for the gaps whose next constant is a string found in the body."""
    span = fn_body_span(text, addr)
    if not span:
        return {}
    body = text[span[0]:span[1]]
    before = text[:span[0]]
    lits = []
    for m in re.finditer(r'"((?:[^"\\\n]|\\.)*)"', body):
        s = m.group(1)
        if s not in [x[0] for x in lits] and ('"%s"' % s) not in before:
            lits.append((s, m.start()))
    strs = [c for c in sorted((c for c in model.consts if c['kind'] != 7 and c['num'] is not None and
                               c['sym'].startswith('??_C@')), key=lambda c: c['num'])]
    seen = set()
    strs = [c for c in strs if not (c['num'] in seen or seen.add(c['num']))]
    if len(strs) != len(lits):
        # keep only the constants at or above the first literal that matches the body's first literal
        return {'_err': 'string count mismatch: %d constants vs %d new literals in the body' % (len(strs), len(lits))}
    out = {}
    for c, (s, pos) in zip(strs, lits):
        want = re.sub(r'[^A-Za-z0-9]', '', unmangle(c['sym']))[:12]
        have = re.sub(r'[^A-Za-z0-9]', '', s.replace('\\\\', '\\'))[:12]
        if want and have and not have.startswith(want[:min(len(want), len(have))]):
            return {'_err': 'literal order mismatch at %r vs %r' % (unmangle(c['sym']), s)}
        gi = model.locnums.index(c['num']) - 1        # the gap in front of this constant
        ls = body.rfind('\n', 0, pos) + 1
        le = body.find('\n', pos)
        line = body[ls:le]
        if gi >= 0 and text.count(line + '\n') == 1:
            out[gi] = line
    return out


def emit(model, sols, text, addr, path):
    gl = gap_lines(model, text, addr)
    if '_err' in gl:
        print('emit: %s -> place the gap pads by hand' % gl['_err'])
        gl = {}
    incs = re.findall(r'^#include[^\n]*\n', text, re.M)
    last = incs[-1] if incs else None
    var = {}
    for U, gaps, _ in sols:
        name = 'U%d' % U + ''.join('_g%dp%d' % (g, d) for g, d in gaps)
        reps = []
        if U:
            if not last or text.count(last) != 1:
                print('emit: no unique last #include; skip', name)
                continue
            reps.append((last, last + ''.join('extern int lr2_g10_pad_%d;\n' % i for i in range(U)), 1))
        ok = True
        for g, d in gaps:
            if g not in gl:
                print('emit: gap %d has no unique source line; skip %s' % (g, name))
                ok = False
                break
            line = gl[g]
            ind = re.match(r'\s*', line).group(0)
            reps.append((line + '\n', ind + 'int ' + ', '.join('lr2_g10_gap%d_%d' % (g, i) for i in range(d)) +
                         ';\n' + line + '\n', 1))
        if ok:
            var[name] = reps
    open(path, 'w').write('# g10solve.py --emit (pads = measuring devices, not results)\nVARIANTS = %r\n' % var)
    print('wrote %s: %d variants  ->  python tools/fscore.py %s --variant %s --others' % (path, len(var), addr, path))


def main():
    if '--system' in sys.argv[1:]:      # the whole-tree header system (gten1): tools/g10system.py
        import g10system
        return g10system.main(sys.argv[1:])
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('addr')
    ap.add_argument('--src')
    ap.add_argument('--work')
    ap.add_argument('--refresh', action='store_true')
    ap.add_argument('--first', action='append', default=[])
    ap.add_argument('--keep', action='append', default=[])
    ap.add_argument('--order', action='append', default=[])
    ap.add_argument('--gaps', type=int, default=1)
    ap.add_argument('--stride', action='append', default=[], metavar='A:B:D')
    ap.add_argument('--blind', action='store_true')
    ap.add_argument('--allocs', action='store_true', help='list every allocation after the walk (variables too)')
    ap.add_argument('--depth', type=int, default=9999)
    ap.add_argument('--top', type=int, default=12)
    ap.add_argument('--emit')
    ap.add_argument('--apply')
    ap.add_argument('--check')
    a = ap.parse_args()
    work = a.work or os.path.join(ROOT, 'build', 'g10solve', '%s_%s' % (os.path.splitext(a.unit)[0], a.addr))
    md = measure(a.unit, a.addr, a.src, work, a.refresh)
    if not any(e[0] == 'F' and e[3] == C_WALK for e in md['events']):
        print('%s: the free walk frees NO constant: every later range takes a fresh id in creation order. Not '
              'sensitive to symbol numbers (G10 does not apply); ids follow the order the ranges are made.' % md['fn'])
        return
    M = Model(md)
    base, bpri = M.replay()
    bad = [(o, n) for o, n, lab, cal in base if o != n]
    print('%s: %d constants, %d freed by the walk, %d later allocations; replay of the log: %s' % (
        md['fn'], len(M.consts), len(M.walk_ids), len(base), 'exact' if not bad else '%d MISMATCH %s' % (len(bad), bad[:4])))
    if M.walk() != M.walk_ids:
        print('  WARNING: model walk != logged walk')
    P0 = M.pieces()

    def show(U=0, gaps=(), ref=None):
        P = M.pieces(U, gaps)
        for i, (o, n, lab, pr) in enumerate(P):
            print('  P%-3d id %3x%s  pri %-4s %s' % (i, n, '' if n == o else ' (was %x)' % o, pr, lab))

    if a.apply:
        U, gaps = parse_apply(a.apply)
        print('predicted pieces for U=%d gaps=%s' % (U, list(gaps)))
        if a.check:
            m2 = measure(a.unit, a.addr, a.check, work, a.refresh)
            got = Model(m2).pieces()
            pred = M.pieces(U, gaps)
            same = [p[1] for p in pred] == [q[1] for q in got]
            print('CHECK vs compiled %s: %s' % (a.check, 'piece ids EQUAL (%d pieces)' % len(got) if same else 'DIFFER'))
            if not same:
                for i, (p, q) in enumerate(zip(pred, got)):
                    if p[1] != q[1]:
                        print('  P%d predicted %x compiled %x %s' % (i, p[1], q[1], p[2]))
                print('  (%d predicted, %d compiled pieces)' % (len(pred), len(got)))
        else:
            show(U, gaps)
        return
    if a.allocs:
        print('free walk (id:bucket), last freed = first re-used: %s' % ' '.join(
            '%x:%d' % (i, M.bucket(M.byid[i], 0, ())) for i in M.walk()))
        for ix, (o, n, lab, cal) in enumerate(base):
            print('  A%-3d id %3x pri %-4s %-16s %s' % (ix, n, bpri.get(ix, '?'), lab,
                                                     {C_PIECE: 'piece', '1072f60a': 'variable'}.get(cal, cal)))
        return
    if a.blind:
        # no target known: one representative per distinct id assignment over U x one gap, cheapest edit first
        ng = len(M.locnums) - 1
        cands = [(U, ()) for U in range(64)] + [(U, ((g, d),)) for U in range(64) for g in range(ng) for d in range(1, 64)]
        seen, wc = {}, {}
        for U, gaps in cands:
            w = tuple(M.walk(U, gaps))
            if w not in wc:
                out, _ = M.replay(U, gaps)
                # only the ORDER of ids matters (ties, bit-set walks): rank signature of all later allocations
                wc[w] = rank([n for o, n, lab, cal in out][:a.depth])
            sig = wc[w]
            cost = min(U, 64 - U) + sum(min(d, 64 - d) for g, d in gaps) + 2 * len(gaps)
            if sig not in seen or cost < seen[sig][0]:
                seen[sig] = (cost, U, gaps)
        best = sorted(seen.items(), key=lambda kv: kv[1])[:a.top]
        print('blind: %d candidates, %d distinct walks, %d distinct id orders of the first %d allocations; U-only classes: %d' % (
            len(cands), len(wc), len(seen), a.depth, len({wc[tuple(M.walk(U))] for U in range(64)})))
        for sig, (cost, U, gaps) in best[:40]:
            print('  cost %2d  U=%d %s' % (cost, U, ' '.join('g%d=+%d' % gd for gd in gaps) or '-'))
        if a.emit:
            emit(M, [(U, gaps, sig) for sig, (cost, U, gaps) in best], open(md['src'], encoding='latin-1').read(), a.addr, a.emit)
        return
    if not (a.first or a.keep or a.order):
        print('function-local address constants in number order (gap g = between row g and row g+1):')
        byn = {}
        for c in M.consts:
            if c['kind'] != 7 and c['num'] is not None and is_local(c['sym']):
                byn.setdefault(c['num'], []).append(c)
        for g, n in enumerate(M.locnums):
            cs = byn[n]
            print('  g%-3d num %d (+%d) bucket %2d ids %s %s %s' % (
                g, n, n - M.locnums[g - 1] if g else 0, n % 64, ','.join('%x' % c['id'] for c in cs),
                'FREED' if any(c['id'] in M.freed for c in cs) else '     ', unmangle(cs[0]['sym'])[:44]))
        if M.fixed:
            print('freed address constants that do NOT move with U / gaps (header or file-scope symbols):')
            for c in M.fixed:
                print('  id %x bucket %d %s num=%s' % (c['id'], c['bucket'], c['sym'][:50], c['num']))
        print('split pieces (allocation order; equal pri -> higher id pops first):')
        show()
        return
    # ---- constraints
    cons = []
    for s in a.first:
        A, B, ks = s.split(':')
        A, B = int(A), int(B)
        ks = [int(x) for x in ks.split(',')]
        cons.append(('first', A, B, ks))
    for s in a.keep:
        A, B = [int(x) for x in s.split(':')]
        cons.append(('keep', A, B, rank([p[1] for p in P0[A:B]])))
    for s in a.order:
        i, j = [int(x.strip().lstrip('P')) for x in s.split('>')]
        cons.append(('order', i, j, None))

    def ok(P):
        for kind, A, B, x in cons:
            if kind == 'first':
                ids = [p[1] for p in P[A:B]]
                top = sorted(ids, reverse=True)[:len(x)]
                if [ids[k] for k in x] != top:
                    return False
            elif kind == 'keep':
                if rank([p[1] for p in P[A:B]]) != x:
                    return False
            elif kind == 'order':
                if not P[A][1] > P[B][1]:
                    return False
        return True

    ng = len(M.locnums) - 1
    stride = ()
    for s in a.stride:
        A, B, D = [int(x) for x in s.split(':')]
        stride += tuple((g, D % 64) for g in range(max(A, 0), min(B, ng)))
    cands = [(U, stride) for U in range(64)]
    cands += [(U, stride + ((g, d),)) for U in range(64) for g in range(ng) for d in range(1, 64)]
    if a.gaps >= 2:
        cands += [(0, ((g, d), (h, e))) for g in range(ng) for h in range(g + 1, ng)
                  for d in range(1, 64) for e in range(1, 64)]
    sols = {}
    cache = {}
    for U, gaps in cands:
        w = tuple(M.walk(U, gaps))
        if w not in cache:
            P = M.pieces(U, gaps)
            cache[w] = (ok(P), tuple(p[1] for p in P))
        good, sig = cache[w]
        if good:
            own = gaps[len(stride):]
            cost = min(U, 64 - U) + sum(min(d, 64 - d) for g, d in own) + 2 * len(own)
            if sig not in sols or cost < sols[sig][0]:
                sols[sig] = (cost, U, gaps)
    print('%d candidates, %d distinct walks, %d solutions (%d distinct piece-id sets)' % (
        len(cands), len(cache), sum(1 for v in cache.values() if v[0]), len(sols)))
    best = sorted(sols.items(), key=lambda kv: kv[1])[:a.top]
    for sig, (cost, U, gaps) in best:
        print('  cost %2d  U=%d %s%s   pieces: %s' % (cost, U, 'stride+ ' if stride else '',
                                                   ' '.join('g%d=+%d' % gd for gd in gaps[len(stride):]) or '-',
                                                   ' '.join('%x' % i for i in sig[:40])))
    if a.emit and best:
        emit(M, [(U, gaps, sig) for sig, (cost, U, gaps) in best], open(md['src'], encoding='latin-1').read(), a.addr, a.emit)


if __name__ == '__main__':
    main()
