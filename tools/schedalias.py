#!/usr/bin/env python
"""schedalias.py 0xADDR [--cluster N] [--no-pairs] [--check] [-v] | --list FILE | --selftest   (deep5-a, 2026-11-23)

ALIAS-RELATION what-if on c2's scheduler log (tools/schedlog.py) and replay (tools/schedsim.py).

c2 builds a memory edge between two instructions of a window when one of them stores and a memory operand of each
"may alias" (notes/vc6_scheduling.md 2, 7, 9): store-store 0x80, store-load 0x20, load-store 0x40, latency 0, one edge
from EVERY earlier may-alias access of the same barrier segment (a call / jump clears the lists; no killing by later
stores). [M] this reproduces the logged memory edges exactly in 19 / 19 windows of the deep5 alias rows. Which operands may alias is decided per operand by its ALIAS CLASS:
  ('#', n)         an indirect operand ([reg+disp], kind 6) with alias index n (1 unknown, 3 entry memory, 4 catch-all,
                   larger: per symbol / per pointer / field triples);
  ('sym', id)      a named symbol operand (kind 2): a global / static / local. Against an indirect operand it is in
                   the generic lists (or not: the logged edges say); two NAMED operands are tracked by location like
                   registers (last definition only; two temporaries sharing a stack slot overlap), so named-vs-named
                   edges are kept as logged and never flipped. Kind 5 is an address expression (lea), not memory.
Equality with the original's order ignores the fp-pseudo entries (no code: their original position is unknown).
This tool
  1. reads OUR may-alias RELATION between classes off the logged edges (an edge = alias, an earlier store/load pair
     with no edge = independent);
  2. rebuilds the memory edges from a relation exactly as above (register / barrier parts of edges kept; barrier edges
     of nodes that lose / gain their last successor rebuilt as FUN_1073a59a does; heights re-derived) and checks that
     the rebuild from OUR relation reproduces our logged edges and order (--check prints mismatches);
  3. for a SCHEDULING cluster of a function (the original's order of the window comes from schedwhy.analyse, by
     import) FLIPS the relation of one class pair (alias <-> independent), then of two pairs, and reports every flip
     set that makes the replay give the ORIGINAL's order; then tries RECLASSING one operand (its class replaced by
     another class of the window, by 'unknown' #1 = aliases every memory operand, or by 'private' = aliases nothing).
Output per row: the minimal flip sets with the operands (pre-schedule index, text, source line) of each class.

--selftest compiles tools/schedalias_probe.cpp (pairs pN_a / pN_b: one source change that moves an alias edge,
vc6_scheduling 7.2 rows) and checks (a) the rebuild from each build's own relation reproduces its logged order and
(b) _b's relation mapped onto _a's operands, rebuilt on _a's log, PREDICTS _b's real issue order; (c) the flip search
on _a finds a flip set reproducing _b's order whenever the two orders differ.
"""
import argparse
import copy
import itertools
import os
import re
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import schedlog as sl        # noqa: E402
import schedsim as ss        # noqa: E402
import schedwhy as sw        # noqa: E402
import tiepredict as tp      # noqa: E402

MEM = 0x20 | 0x40 | 0x80
BAR = 0x80000


# ------------------------------------------------------------------------------------------------ classes
def opclass(o):
    if o['kind'] == 6:
        return ('#', o['alias'])
    if o['kind'] == 2:
        return ('sym', o['sym'])
    return None             # kind 5 = an address expression (lea source), not a memory access


def cname(c):
    if c is None:
        return '?'
    if c[0] == '#':
        return '#%x' % c[1]
    if c[0] == 'sym':
        return 'sym%d' % c[1]
    if c[0] == 'k5':
        return 'k5[%s%+d]' % (sl.regname(c[1]), c[2])
    return str(c)


def memops(n):
    """[(role 'L'|'S', operand slot key, class)] for the node's explicit memory operands."""
    out = []
    for k, o in enumerate(n['srcs']):
        if o['mem'] and opclass(o):
            out.append(('L', ('s', k), opclass(o)))
    for k, o in enumerate(n['dsts']):
        if o['mem'] and opclass(o):
            out.append(('S', ('d', k), opclass(o)))
    return out


def rebuildable(n):
    """memory edges of this node are rebuilt from operands: explicit memory operands and not a barrier (calls keep
    their logged memory edges: they have implicit memory effects)."""
    return bool(memops(n)) and not (n['f3a'] & 8)


def prelist(w):
    return sorted(w['picks'], key=lambda p: w['nodes'][p]['order'])


def bits_for(ma, mb):
    """memory edge bits from an earlier access (role ra) to a later one (rb)."""
    ra, rb = ma[0], mb[0]
    if ra == 'S' and rb == 'S':
        return 0x80
    if ra == 'S' and rb == 'L':
        return 0x20
    if ra == 'L' and rb == 'S':
        return 0x40
    return 0


def generic(c1, c2):
    """a pair decided by the generic may-alias lists (all earlier accesses, no killing): at least one side indirect.
    Two NAMED operands are tracked by location like registers (last definition only, stack slots shared by two
    temporaries overlap): those edges are kept as logged, never rebuilt."""
    return c1[0] != 'sym' or c2[0] != 'sym'        # 'UNK' / 'PRIV' reclass targets count as generic


def opportunities(w, named=False, recls=None):
    """every (earlier node i, later node j, op of i, op of j, bit) among rebuildable nodes (named=True: the
    named-vs-named pairs instead). recls: {(node, slot): class} applied before the generic / named split."""
    nodes = w['nodes']
    recls = recls or {}
    seg, segs = [], []                  # a barrier node (call, jump) clears c2's def / use lists: no edge crosses it
    for p in prelist(w):
        if nodes[p]['f3a'] & 8:
            segs.append(seg)
            seg = []
        elif rebuildable(nodes[p]):
            seg.append(p)
    segs.append(seg)
    mo = {p: memops(nodes[p]) for s in segs for p in s}
    out = []
    for i, j in ((s[a], j) for s in segs for a in range(len(s)) for j in s[a + 1:]):
        for oi in mo[i]:
            for oj in mo[j]:
                b = bits_for(oi, oj)
                if b and generic(recls.get((i, oi[1]), oi[2]), recls.get((j, oj[1]), oj[2])) != named:
                    out.append((i, j, oi, oj, b))
    return out


def same_order(a, b, nodes):
    """issue orders equal up to the fp-pseudo entries (they emit no code: the original's position is unknown)."""
    f = lambda s: [p for p in s if nodes[p]['op'] not in sw.PSEUDO]      # noqa: E731
    return f(a) == f(b)


def ukey(a, b):
    return (a, b) if repr(a) <= repr(b) else (b, a)


def observed(w):
    """-> (rel {class pair: True/False}, conflicts [pair]) from the logged edges."""
    emem = {}
    for (f, t, fl, lat, f16) in w['edges']:
        if fl & MEM:
            emem[(f, t)] = emem.get((f, t), 0) | (fl & MEM)
    yes, no, amb = set(), set(), set()
    groups = {}
    for (i, j, oi, oj, b) in opportunities(w):
        groups.setdefault((i, j, b), []).append(ukey(oi[2], oj[2]))
    for (i, j, b), prs in groups.items():
        has = emem.get((i, j), 0) & b
        prs = set(prs)
        if not has:
            no.update(prs)
        elif len(prs) == 1:
            yes.update(prs)
        else:
            amb.update(prs)
    rel = {}
    for p in no:
        rel[p] = False
    for p in amb:
        if p not in no:
            rel[p] = True
    for p in yes:
        rel[p] = True
    conflicts = sorted(yes & no, key=repr)
    return rel, conflicts


# ------------------------------------------------------------------------------------------------ rebuild
def rebuild(w, alias):
    """window with the memory edges among rebuildable nodes rebuilt; alias(i, oi, j, oj) -> bool.
    Heights / priorities carry the change (schedwhy.with_heights)."""
    nodes = w['nodes']
    rb = set(p for p in nodes if rebuildable(nodes[p]))
    new = {}
    gen_bits = {}
    recls = getattr(alias, 'recls', None)
    for (i, j, oi, oj, b) in opportunities(w, recls=recls):
        gen_bits[(i, j)] = gen_bits.get((i, j), 0) | b
        if alias(i, oi, j, oj):
            new[(i, j)] = new.get((i, j), 0) | b
    logged = memedges(w)
    for (i, j, oi, oj, b) in opportunities(w, named=True, recls=recls):      # named-vs-named bits stay as logged
        keep = logged.get((i, j), 0) & b & ~gen_bits.get((i, j), 0)
        if keep:
            new[(i, j)] = new.get((i, j), 0) | keep
    edges = []
    seen = set()
    for (f, t, fl, lat, f16) in w['edges']:
        if f in rb and t in rb and (fl & MEM):
            fl2 = (fl & ~MEM) | new.get((f, t), 0)
            seen.add((f, t))
            if fl2 & ~MEM:
                edges.append((f, t, fl2, lat, f16))
            elif fl2:
                edges.append((f, t, fl2, 0, 0))
            continue
        if f in rb and t in rb and (f, t) in new:
            fl |= new[(f, t)]
            seen.add((f, t))
        edges.append((f, t, fl, lat, f16))
    for (f, t), b in new.items():
        if (f, t) not in seen:
            edges.append((f, t, b, 0, 0))
    # barrier edges (FUN_1073a59a): a node with no other successor before the next barrier gets one
    pre = prelist(w)
    end = next((e[1] for e in w['edges'] if e[1] not in nodes), 0)
    has_succ = set(e[0] for e in edges if not (e[2] == BAR) and e[1] in nodes)
    edges = [e for e in edges if not (e[2] == BAR and e[0] in has_succ and not (nodes[e[0]]['f3a'] & 8))]
    srcs = set(e[0] for e in edges)
    for k, p in enumerate(pre):
        if p in srcs or nodes[p]['f3a'] & 8:
            continue
        nxt = next((q for q in pre[k + 1:] if nodes[q]['f3a'] & 8), end)
        edges.append((p, nxt, BAR, 0, 0))
    w2 = dict(w)
    w2['edges'] = edges
    return sw.with_heights(w, w2)


def rel_alias(rel, flips=(), recls=None):
    """alias function from a class relation with some class pairs flipped and operand reclassings
    recls = {(node, slot): new class | 'UNK' | 'PRIV'}."""
    fl = set(flips)
    recls = recls or {}

    def cls(p, o):
        return recls.get((p, o[1]), o[2])

    def f(i, oi, j, oj):
        a, b = cls(i, oi), cls(j, oj)
        if a == 'UNK' or b == 'UNK':
            return True
        if a == 'PRIV' or b == 'PRIV':
            return False
        k = ukey(a, b)
        v = rel.get(k)
        if v is None:
            v = a == b or (a[0] == '#' and a[1] == 1) or (b[0] == '#' and b[1] == 1)
        return (not v) if k in fl else v
    f.recls = recls
    return f


def memedges(w):
    out = {}
    for (f, t, fl, lat, f16) in w['edges']:
        if fl & MEM and f in w['nodes'] and t in w['nodes']:
            out[(f, t)] = fl & MEM
    return out


def check(w, t, verbose=False):
    """rebuild from our own relation == logged? -> (edges equal, replay equal, text)."""
    rel, conf = observed(w)
    w2 = rebuild(w, rel_alias(rel))
    rbn = set(p for p in w['nodes'] if rebuildable(w['nodes'][p]))
    a = {k: v for k, v in memedges(w).items() if k[0] in rbn and k[1] in rbn}
    b = {k: v for k, v in memedges(w2).items() if k[0] in rbn and k[1] in rbn}
    same = a == b
    rep = ss.replay(w2, t) == w['picks']
    txt = ''
    if not same and verbose:
        idx = {p: k for k, p in enumerate(prelist(w))}
        miss = sorted((idx[f], idx[t_], v) for (f, t_), v in a.items() if b.get((f, t_)) != v)
        extra = sorted((idx[f], idx[t_], v) for (f, t_), v in b.items() if a.get((f, t_)) != v)
        txt = 'logged-not-rebuilt %s; rebuilt-not-logged %s' % (miss[:12], extra[:12])
    if conf:
        txt += ' conflicts: ' + ', '.join('%s/%s' % (cname(x), cname(y)) for x, y in conf[:6])
    return same, rep, txt


# ------------------------------------------------------------------------------------------------ search
def class_users(w):
    """class -> [(pre index, role, node text, line)]"""
    nodes = w['nodes']
    out = {}
    for k, p in enumerate(prelist(w)):
        for (r, slot, c) in memops(nodes[p]):
            out.setdefault(c, []).append((k, r, sl.node_text(nodes[p]), nodes[p]['line']))
    return out


def flip_candidates(w, target):
    """class pairs with at least one store/load opportunity in the window; discordant ones (the two nodes of an
    opportunity in another relative order in ours than in the original) first."""
    fpos = {p: k for k, p in enumerate(w['picks'])}
    tpos = {p: k for k, p in enumerate(target)}
    cand = {}
    for (i, j, oi, oj, b) in opportunities(w):
        k = ukey(oi[2], oj[2])
        disc = (fpos[i] < fpos[j]) != (tpos[i] < tpos[j])
        cand[k] = cand.get(k, False) or disc
    return sorted(cand, key=lambda k: (not cand[k], repr(k))), set(k for k, v in cand.items() if v)


def search(w, target, t, pairs=True, budget=240.0, moved=None, maxfocus=4):
    """single flips over every candidate pair; pairs where one is discordant; then sets of 3..maxfocus flips among
    the FOCUS pairs (a class of a moved instruction on one side). Only minimal sets are kept."""
    rel, _ = observed(w)
    nodes = w['nodes']
    cands, disc = flip_candidates(w, target)
    res = {'single': [], 'pair': [], 'multi': [], 'recls': [], 'ncand': len(cands), 'ndisc': len(disc)}
    t0 = time.time()
    hits = []

    def ok(fl):
        return same_order(ss.replay(rebuild(w, rel_alias(rel, fl)), t), target, nodes)

    def minimal(s):
        return not any(set(h) <= set(s) for h in hits)
    for k in cands:
        if ok([k]):
            res['single'].append(k)
            hits.append((k,))
    if pairs:
        for a, b in itertools.combinations(cands, 2):
            if not minimal((a, b)) or (a not in disc and b not in disc):
                continue
            if ok([a, b]):
                res['pair'].append((a, b))
                hits.append((a, b))
            if time.time() - t0 > budget:
                res['timeout'] = True
                break
        mcls = set(c for p in (moved or []) for (_, _, c) in memops(nodes[p]))
        focus = [k for k in cands if k[0] in mcls or k[1] in mcls][:24]
        res['nfocus'] = len(focus)
        for size in range(3, maxfocus + 1):
            if res.get('timeout'):
                break
            for s in itertools.combinations(focus, size):
                if not minimal(s) or not any(k in disc for k in s):
                    continue
                if ok(list(s)):
                    res['multi'].append(s)
                    hits.append(s)
                if time.time() - t0 > 2 * budget:
                    res['timeout'] = True
                    break
    # reclass one operand
    nodes = w['nodes']
    classes = sorted(set(c for p in nodes for (_, _, c) in memops(nodes[p]) if rebuildable(nodes[p])), key=repr)
    for p in prelist(w):
        if not rebuildable(nodes[p]):
            continue
        for (r, slot, c) in memops(nodes[p]):
            for nc in classes + ['UNK', 'PRIV']:
                if nc == c:
                    continue
                if same_order(ss.replay(rebuild(w, rel_alias(rel, recls={(p, slot): nc})), t), target, nodes):
                    res['recls'].append((p, slot, c, nc))
    return res


def found(res):
    return bool(res['single'] or res['pair'] or res['multi'] or res['recls'])


def report(w, target, res, out=print):
    nodes = w['nodes']
    idx = {p: k for k, p in enumerate(prelist(w))}
    users = class_users(w)
    rel, _ = observed(w)

    def cdesc(c):
        us = users.get(c, [])
        return '%s {%s}' % (cname(c), '; '.join('%d %s `%s` l%d' % u for u in us[:4]) + (' ...+%d' % (len(us) - 4)
                                                                                         if len(us) > 4 else ''))

    def fdesc(k):
        now = rel.get(k)
        return '%s ~ %s: %s -> %s' % (cdesc(k[0]), cdesc(k[1]) if k[1] != k[0] else '(itself)',
                                      'alias' if now else 'independent', 'independent' if now else 'alias')
    out('  candidates: %d class pairs (%d discordant)%s' % (res['ncand'], res['ndisc'], ' [pair search timed out]'
                                                           if res.get('timeout') else ''))
    for k in res['single']:
        out('  FLIP1 ' + fdesc(k))
    for a, b in res['pair'][:30]:
        out('  FLIP2 ' + fdesc(a) + '  AND  ' + fdesc(b))
    if len(res['pair']) > 30:
        out('  ... %d more pairs' % (len(res['pair']) - 30))
    for s in res['multi'][:20]:
        out('  FLIP%d ' % len(s) + '  AND  '.join(fdesc(k) for k in s))
    if len(res['multi']) > 20:
        out('  ... %d more sets' % (len(res['multi']) - 20))
    byop = {}
    for (p, slot, c, nc) in res['recls']:
        byop.setdefault((p, slot, c), []).append(nc if isinstance(nc, str) else cname(nc))
    for (p, slot, c), ncs in sorted(byop.items(), key=lambda kv: idx[kv[0][0]]):
        ncs = [x for x in ncs if x in ('PRIV', 'UNK')] + [x for x in ncs if x not in ('PRIV', 'UNK')]
        out('  RECLASS %d `%s` l%d operand %s: %s -> %s%s' % (
            idx[p], sl.node_text(nodes[p]), nodes[p]['line'], slot, cname(c), ', '.join(ncs[:8]),
            ' (+%d more classes)' % (len(ncs) - 8) if len(ncs) > 8 else ''))
    if not found(res):
        out('  no flip set (1, 2 any / up to %s among %s focus pairs) and no single reclass reproduces the original\'s '
            'order' % (4, res.get('nfocus', '?')))


# ------------------------------------------------------------------------------------------------ rows
def capture(addr):
    """-> [(cluster number, window, target)] via schedwhy.analyse with its explain step intercepted."""
    got = []
    orig = sw.explain

    def cap(w, target, moved, t, verbose=False):
        got.append((w, target, moved))
        return 'CAPTURED', ''
    sw.explain = cap
    try:
        res = sw.analyse(addr)
    finally:
        sw.explain = orig
    out = []
    caps = iter(got)          # explain() is reached in cluster order; its verdict 'CAPTURED' is never relabelled
    for num, v, text in res or []:
        if v == 'CAPTURED':
            w, target, moved = next(caps)
            out.append((num, w, target, moved))
        else:
            out.append((num, None, None, v + ': ' + text[:160]))
    return out


def run_row(addr, cluster=None, pairs=True, verbose=False, do_check=False):
    t = ss.tables(tp.BIN)
    caps = capture(addr)
    if not caps:
        print('0x%x: no SCHEDULING cluster' % addr)
        return
    for num, w, target, v in caps:
        if cluster and num != cluster:
            continue
        if w is None:
            print('0x%x #%d not captured (%s)' % (addr, num, v))
            continue
        moved = v
        same, rep, txt = check(w, t, verbose=True)
        print('0x%x #%d: window of %d nodes; rebuild of our relation: edges %s, replay %s %s' % (
            addr, num, len(w['picks']), 'EXACT' if same else 'DIFFER', 'EXACT' if rep else 'DIFFERS', txt if
            (do_check or not same) else ''))
        if not rep:
            print('  (rebuilt replay does not give our order: results below are unreliable)')
        if verbose:
            tpos = {p: k for k, p in enumerate(target)}
            fpos = {p: k for k, p in enumerate(w['picks'])}
            for k, p in enumerate(prelist(w)):
                n = w['nodes'][p]
                print('   %2d fin %2d orig %2d h%-2d l%-4d %s' % (k, fpos[p], tpos[p], n['height'], n['line'],
                                                               sl.node_text(n)))
        res = search(w, target, t, pairs=pairs, moved=moved)
        report(w, target, res)
        sys.stdout.flush()


# ------------------------------------------------------------------------------------------------ selftest
def norm_text(n):
    s = re.sub(r'\b(eax|ecx|edx|ebx|esi|edi|ebp)\b', 'R', sl.node_text(n))
    return re.sub(r'sym\d+', 'sym', re.sub(r'#[0-9a-f]+', '', s))


def map_ab(wa, wb):
    ta = {p: norm_text(wa['nodes'][p]) for p in wa['picks']}
    tb = {p: norm_text(wb['nodes'][p]) for p in wb['picks']}
    if sorted(ta.values()) != sorted(tb.values()):
        return None
    pool = {}
    for p in prelist(wa):
        pool.setdefault(ta[p], []).append(p)
    b2a = {}
    for p in prelist(wb):
        b2a[p] = pool[tb[p]].pop(0)
    return b2a


def selftest():
    os.environ.pop('SCHEDLOG_ALIAS', None)
    t = ss.tables(tp.BIN)
    wins = sl.measure(os.path.join(HERE, 'schedalias_probe.cpp'), None)['wins']
    byfn = {}
    for w in wins:
        m = re.search(r'\?(p\d+_[ab])@', w['fn'])
        if m and len(w['picks']) >= 2:
            byfn.setdefault(m.group(1), []).append(w)
    nchk = okchk = npred = okpred = nsearch = oksearch = changed = 0
    for name in sorted(byfn):
        for w in byfn[name]:
            nchk += 1
            same, rep, txt = check(w, t, verbose=True)
            okchk += same and rep
            if not (same and rep):
                print('selftest %s: own rebuild %s/%s %s' % (name, same, rep, txt))
    for name in sorted(byfn):
        if not name.endswith('_a') or name[:-1] + 'b' not in byfn:
            continue
        wa, wb = byfn[name][-1], byfn[name[:-1] + 'b'][-1]
        b2a = map_ab(wa, wb)
        if b2a is None:
            print('selftest %s: not comparable (instructions differ)' % name[:-2])
            continue
        a2b = {v: k for k, v in b2a.items()}
        if [b2a[p] for p in prelist(wb)] != prelist(wa):
            print('selftest %s: not comparable (pre-schedule order differs)' % name[:-2])
            continue
        relb, _ = observed(wb)
        opsb = {p: {o[1]: o for o in memops(wb['nodes'][p])} for p in wb['picks']}

        def alias_b(i, oi, j, oj):
            bi, bj = a2b[i], a2b[j]
            x, y = opsb[bi].get(oi[1]), opsb[bj].get(oj[1])
            if x is None or y is None:
                return True
            return rel_alias(relb)(bi, x, bj, y)
        real = [b2a[p] for p in wb['picks']]
        pred = ss.replay(rebuild(wa, alias_b), t)
        npred += 1
        okpred += pred == real
        diff = real != wa['picks']
        changed += diff
        print('selftest %s: b relation on a %s%s' % (name[:-2], 'PREDICTS b' if pred == real else 'MISSES b',
                                                      '' if diff else ' (orders equal)'))
        if diff:
            nsearch += 1
            res = search(wa, real, t, pairs=True, budget=60.0)
            hit = found(res)
            oksearch += hit
            print('selftest %s: flip search %s (%d single, %d pair, %d reclass)' % (
                name[:-2], 'FOUND' if hit else 'MISSED', len(res['single']), len(res['pair']), len(res['recls'])))
            report(wa, real, res, out=lambda s: print('   ' + s))
    print('selftest: own-relation rebuild exact in %d/%d windows; b-relation predicted %d/%d pairs (%d with another '
          'order); flip search found %d/%d' % (okchk, nchk, okpred, npred, changed, oksearch, nsearch))
    good = nchk and okchk == nchk and npred and okpred == npred and changed >= 2 and oksearch == nsearch
    print('schedalias selftest: %s' % ('PASS' if good else 'FAIL'))
    return 0 if good else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--cluster', type=int)
    ap.add_argument('--no-pairs', action='store_true')
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--list')
    ap.add_argument('--verbose', '-v', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    addrs = []
    if a.list:
        for l in open(a.list):          # `0xADDR [cluster]`
            f = l.split()
            if f and not f[0].startswith('#'):
                addrs.append((int(f[0], 16), int(f[1].lstrip('#')) if len(f) > 1 and f[1].lstrip('#').isdigit()
                              else a.cluster))
    elif a.addr:
        addrs = [(int(a.addr, 0), a.cluster)]
    else:
        ap.error('address, --list or --selftest')
    for ad, cl in addrs:
        try:
            run_row(ad, cl, not a.no_pairs, a.verbose, a.check)
        except SystemExit as e:
            print('0x%x: failed (%s)' % (ad, e))
    return 0


if __name__ == '__main__':
    sys.exit(main())
