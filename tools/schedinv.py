#!/usr/bin/env python
"""schedinv.py - INVERSE replay of c2's list scheduler (sch2, 2026-12-08).

schedsim.replay() runs the scheduler forward on our window (exact on our own order). invert() instead FORCES the
original's issue order through our window's nodes, edges and priorities, cycle by cycle, and records every decision
that our inputs forbid. Each conflict names the input the original must have had differently:

  TIE  T over P   both issuable, equal priority, P earlier in our pre-schedule order: the original's pre-schedule (IL)
                  order had T before P (statement / IL order).
  PRI  T over P   both issuable, P has the higher static priority (height << 13 + reads-memory << 16): the original's T
                  had a higher height (a longer dependent path below it) or P a lower one / no memory term.
  EDGE T          T issued while a predecessor of ours (edge kind / latency printed) had not issued: the original lacks
                  that dependence (alias / register reuse / x87 chain).
  LAT  T          T's predecessors had issued but its earliest cycle had not come while another node could issue: the
                  original's edge latency into T is shorter (or a node of ours is missing there).
  SLOT T          T ready and in time but its pairing / slot check fails at that position.

Conflicts are de-duplicated per pair. The fewest-conflict explanation is not searched for: this is a necessary-condition
list (every conflict must be resolved by SOME input difference), printed in issue order. Used by schedwhy --invert.
"""

import schedsim as ss


def _issuable(w, t, p, k, picked, slots, fmul, npred, n24, preds, done, rtime, cycle):
    """the replay's pick predicate for node p as the k-th node of this cycle -> (ok, reason, slot, u)."""
    nodes = w['nodes']
    n = nodes[p]
    cap, nslot = t['cap'], t['nslot']
    cls = n['f39'] & 7
    if n['op'] == 0x46 and fmul > 0:
        return False, 'fmul busy', None, 0
    if cls >= nslot:
        if not all(slots[i] < cap[i] for i in range(nslot)):
            return False, 'slots full', None, 0
        s = 0
    elif k == 0:
        if not (slots[cls] < cap[cls] and slots[cls + 1] < cap[cls + 1]):
            return False, 'slot %d full' % cls, None, 0
        s = cls
    else:
        if not ss._pairable(t, nodes[picked[0]], n):
            return False, 'not pairable with %s' % hex(picked[0]), None, 0
        s = cls + 1
    if npred[p] != 0 and any((e[3] & 0x1f) > 0xf and e[0] not in done and npred[e[0]] == n24[e[0]] and
                             rtime[e[0]] <= cycle + 1 for e in preds[p]):
        return False, 'breakable pred about to be ready', None, 0
    u = slots[s] if slots[s] >= 1 else 0
    if rtime[p] <= cycle + u:
        return True, '', s, u
    return False, 'latency (ready at cycle %d, now %d)' % (rtime[p], cycle + u), None, 0


def invert(w, t, target, max_cycles=3000):
    """-> list of conflicts (kind, T, P or None, detail) for forcing `target` (all code nodes of w in the original's
    order; pseudo entries may be missing and are issued where our model would issue them)."""
    nodes = w['nodes']
    edges = [(f, to, lat, f16) for (f, to, fl, lat, f16) in w['edges'] if f in nodes and to in nodes]
    preds = {p: [] for p in nodes}
    succs = {p: [] for p in nodes}
    for e in edges:
        succs[e[0]].append(e)
        preds[e[1]].append(e)
    npred = {p: len(preds[p]) for p in nodes}
    n24 = {p: sum(1 for e in preds[p] if e[3] & 0x1f) for p in nodes}
    rtime = {p: 0 for p in nodes}
    done = set()
    key = lambda p: (-nodes[p]['pri'], nodes[p]['order'])     # noqa: E731
    tset = set(target)
    queue = list(target)
    slots = [0] * 12
    fmul = 0
    cycle = 0
    out, seen = [], set()

    def note(kind, T, P, detail):
        k = (kind, T, P)
        if k not in seen:
            seen.add(k)
            out.append((kind, T, P, detail))

    def issue(p, s, u):
        done.add(p)
        nodes[p]['_islot'] = s
        for e in succs[p]:
            to = e[1]
            tt = e[2] + u + cycle
            if rtime[to] < tt:
                rtime[to] = tt
            if e[3] & 0x1f:
                n24[to] -= 1
            npred[to] -= 1

    guard = 0
    while len(done) < len(nodes) and guard < max_cycles:
        guard += 1
        picked = []
        k = 0
        while k < t['width']:
            # nodes not in the original's list (pseudo entries): issue them whenever our model would, before T
            T = next((p for p in queue if p not in done), None)
            ready = sorted((p for p in nodes if p not in done and npred[p] == n24[p]), key=key)
            cand = []
            for p in ready:
                ok, why, s, u = _issuable(w, t, p, k, picked, slots, fmul, npred, n24, preds, done, rtime, cycle)
                if ok:
                    cand.append((p, s, u))
            free = [c for c in cand if c[0] not in tset]
            if free and (T is None or key(free[0][0]) < key(T)):
                p, s, u = free[0]
                issue(p, s, u)
                picked.append(p)
                k += 1
                continue
            if T is None:
                break
            unmet = [e for e in preds[T] if e[0] not in done]
            if unmet:
                # forced: the original issues T before a predecessor of ours
                for e in unmet:
                    note('EDGE', T, e[0], 'lat %d kind 0x%x' % (e[2], e[3]))
                npred[T] = n24[T] = 0
                for e in unmet:
                    preds[T].remove(e)
                    succs[e[0]].remove(e)
                continue
            ok, why, s, u = _issuable(w, t, T, k, picked, slots, fmul, npred, n24, preds, done, rtime, cycle)
            if ok:
                for (p, _, _) in cand:
                    if p == T:
                        break
                    if p in tset and key(p) < key(T):
                        if nodes[p]['pri'] != nodes[T]['pri']:
                            note('PRI', T, p, 'pri %s vs %s' % (_pri(nodes[T]), _pri(nodes[p])))
                        else:
                            note('TIE', T, p, 'pre %d vs %d' % (nodes[T]['order'], nodes[p]['order']))
                issue(T, s, u)
                picked.append(T)
                k += 1
                continue
            # T cannot issue here; the original issued nothing of ours in between
            others = [c[0] for c in cand if c[0] in tset]
            if others:
                note('LAT' if why.startswith('latency') else 'SLOT', T, others[0], why)
            break
        for p in picked:
            s = nodes[p]['_islot']
            if slots[s] < 0:
                slots[s] = 0
            op = nodes[p]['op']
            slots[s] += t['ops'][op][1] if op < 0x144 else 0
            if op == 0x46:
                fmul = 2
        cycle += 1
        for i in range(t['nslot']):
            slots[i] -= 1
        fmul -= 1
    return out


def _pri(n):
    return '%sh%d' % ('L ' if n['f3a'] & 1 else '', n['height'])


def _heights(nodes, edges, force=None):
    """formula heights (1 + max(succ + latency)); force = {node: formula height} pins a node (its successors ignored)."""
    succ = {}
    for e in edges:
        if e[0] in nodes and e[1] in nodes:
            succ.setdefault(e[0], []).append((e[1], e[3]))
    memo = dict(force or {})

    def h(p):
        if p not in memo:
            memo[p] = 1
            memo[p] = max([h(x) + lat for x, lat in succ.get(p, ())] + [0]) + 1
        return memo[p]
    return {p: h(p) for p in nodes}


def patched(w, hfix, ofix):
    """copy of w with node heights changed (hfix {node: delta}, propagated to every ancestor through the formula; only
    the delta is applied to the logged height / priority) and pre-schedule order changed (ofix {node: new order key})."""
    nodes = {p: dict(n) for p, n in w['nodes'].items()}
    if hfix:
        base = _heights(w['nodes'], w['edges'])
        after = _heights(w['nodes'], w['edges'], {p: base[p] + d for p, d in hfix.items()})
        for p, n in nodes.items():
            d = after[p] - base[p]
            n['pri'] += d << 13
            n['height'] += d
    for p, o in ofix.items():
        nodes[p]['order'] = o
    return dict(w, nodes=nodes)


def solve(w, t, target, rounds=6):
    """greedy repair: resolve conflicts with the fewest node changes (a node in most PRI conflicts gets its height moved;
    TIE conflicts move T's pre-schedule key just before P's; EDGE conflicts drop the edge) until the forward replay gives
    the original's order. -> (verified, [change texts], conflicts left)."""
    nodes0 = w['nodes']
    hfix, ofix, drop = {}, {}, set()
    changes = []
    code = [p for p in target if nodes0[p]['op'] not in (0x162, 0x8, 0x1ae)]

    def cur():
        w2 = patched(w, hfix, ofix)
        if drop:
            w2 = dict(w2, edges=[e for e in w2['edges'] if (e[0], e[1]) not in drop])
        return w2
    for _ in range(rounds):
        w2 = cur()
        got = [p for p in ss.replay(w2, t) if nodes0[p]['op'] not in (0x162, 0x8, 0x1ae)]
        if got == code:
            return True, changes, []
        conf = invert(w2, t, target)
        if not conf:
            return False, changes, []
        n2 = w2['nodes']
        edges = [c for c in conf if c[0] == 'EDGE']
        if edges:
            for k, T, P, d in edges:
                drop.add((P, T))
                changes.append('drop edge `%s` -> `%s` (%s)' % (_t(nodes0[P]), _t(nodes0[T]), d))
            continue
        pri = [c for c in conf if c[0] == 'PRI']
        if pri:
            from collections import Counter
            cnt = Counter()
            for k, T, P, d in pri:
                cnt[T] += 1
                cnt[P] += 1
            x = cnt.most_common(1)[0][0]
            ups = [P for k, T, P, d in pri if T == x]
            dns = [T for k, T, P, d in pri if P == x]
            if len(ups) >= len(dns):
                need = max(n2[P]['height'] + (0 if n2[x]['order'] < n2[P]['order'] else 1) - n2[x]['height'] for P in ups)
            else:
                need = min(n2[T]['height'] - (0 if n2[T]['order'] < n2[x]['order'] else 1) - n2[x]['height'] for T in dns)
            if need == 0:
                need = 1 if len(ups) >= len(dns) else -1
            hfix[x] = hfix.get(x, 0) + need
            changes.append('height %+d on `%s` (l%d)' % (need, _t(nodes0[x]), nodes0[x]['line'] or 0))
            continue
        tie = [c for c in conf if c[0] == 'TIE']
        if tie:
            k, T, P, d = tie[0]
            ofix[T] = n2[P]['order'] - 0.5
            changes.append('IL order: `%s` (l%d) before `%s` (l%d)' % (_t(nodes0[T]), nodes0[T]['line'] or 0,
                                                                     _t(nodes0[P]), nodes0[P]['line'] or 0))
            continue
        k, T, P, d = conf[0]
        changes.append('%s on `%s`: %s (not repairable here)' % (k, _t(nodes0[T]), d))
        return False, changes, conf
    w2 = cur()
    got = [p for p in ss.replay(w2, t) if nodes0[p]['op'] not in (0x162, 0x8, 0x1ae)]
    return got == code, changes, invert(w2, t, target)


_NT = [None]


def _t(n):
    return _NT[0](n) if _NT[0] else str(n.get('op'))


def summary(w, conflicts, ntext, maxn=8, t=None, target=None):
    """one line: counts per kind + the first conflicts with source lines (+ the greedy repair when t / target given)."""
    _NT[0] = ntext
    nodes = w['nodes']
    rep = ''
    if t is not None and conflicts:
        ok, ch, left = solve(w, t, target)
        rep = ' REPAIR %s (%d change(s)): %s' % ('VERIFIED' if ok else 'PARTIAL', len(ch), '; '.join(ch[:8]))
    if not conflicts:
        return 'INVERSE: no conflict (the original order is reachable with our inputs: pairing / cycle artefact)'
    from collections import Counter
    c = Counter(k for k, _, _, _ in conflicts)
    parts = []
    for kind, T, P, d in conflicts[:maxn]:
        tn = nodes[T]
        s = '%s `%s` (l%d)' % (kind, ntext(tn), tn['line'] or 0)
        if P is not None:
            pn = nodes[P]
            s += ' over `%s` (l%d)' % (ntext(pn), pn['line'] or 0)
        parts.append(s + ' [' + d + ']')
    return 'INVERSE %s: %s.%s' % (' '.join('%s=%d' % kv for kv in sorted(c.items())), '; '.join(parts), rep)


def _store_mem(n):
    """(base register, offset) of an indirect store node, else None."""
    for o in n['dsts']:
        m = o['mem']
        if m and m[0] == 'ind':
            return m[1], m[3] if len(m) > 3 else 0
    return None


def _mismatch(w, t, target):
    nodes = w['nodes']
    code = [p for p in target if nodes[p]['op'] not in (0x162, 0x8, 0x1ae)]
    got = [p for p in ss.replay(w, t) if nodes[p]['op'] not in (0x162, 0x8, 0x1ae)]
    return sum(1 for a, b in zip(code, got) if a != b)


def span_edges(w, base, span, later, earlier, mode):
    edges = []
    if mode in ('out', 'both'):
        edges += [(a, b, 0) for a in span for b in later]
    if mode in ('in', 'both'):
        edges += [(a, b, 0) for a in earlier for b in span]
    have = set((e[0], e[1]) for e in w['edges'])
    return [e for e in edges if (e[0], e[1]) not in have]


def span_search(w, t, target, maxlen=8, budget=20.0):
    """(sch2) SUB-OBJECT SPAN what-if (rule Q1 / CTOR-ALIAS generalised): a contiguous run (in pre-schedule order) of
    stores through one base register that the original wrote through ANOTHER pointer (an inlined sub-object / member
    struct constructor or a by-pointer helper) may-alias the outer stores on that base: edges from the run to every LATER
    store on the base ('out'), from every EARLIER store to the run ('in'), or both; heights recomputed. Single spans, then
    pairs of the best spans. -> (mismatch before, best mismatch, [(base, offsets, mode)]) or None."""
    import time
    import schedwhy as sw
    t0 = time.time()
    nodes = w['nodes']
    pre = sorted(nodes, key=lambda p: nodes[p]['order'])
    bybase = {}
    for p in pre:
        sm = _store_mem(nodes[p])
        if sm:
            bybase.setdefault(sm[0], []).append(p)
    m0 = _mismatch(w, t, target)
    if m0 == 0:
        return None
    singles = []
    for base, S in bybase.items():
        if len(S) < 2:
            continue
        for i in range(len(S)):
            for j in range(i + 1, min(len(S), i + maxlen) + 1):
                span, later, earlier = S[i:j], S[j:], S[:i]
                for mode in ('out', 'in', 'both'):
                    if (mode != 'in' and not later) or (mode != 'out' and not earlier):
                        continue
                    add = span_edges(w, base, span, later, earlier, mode)
                    if not add:
                        continue
                    mm = _mismatch(sw.reprio(w, add=add), t, target)
                    if mm < m0:
                        singles.append((mm, base, i, j, mode, add))
                if time.time() - t0 > budget:
                    break
    if not singles:
        return m0, m0, []
    singles.sort(key=lambda x: (x[0], x[3] - x[2]))
    best = (singles[0][0], [singles[0]])
    if best[0] > 0:
        top = singles[:10]
        for a in range(len(top)):
            for b in range(a + 1, len(top)):
                A, B = top[a], top[b]
                if A[1] == B[1] and not (A[3] <= B[2] or B[3] <= A[2]):
                    continue
                mm = _mismatch(sw.reprio(w, add=A[5] + B[5]), t, target)
                if mm < best[0]:
                    best = (mm, [A, B])
                if time.time() - t0 > budget * 1.5:
                    break

    def desc(s):
        S = bybase[s[1]]
        offs = [_store_mem(nodes[p])[1] for p in S[s[2]:s[3]]]
        return '[%s+%s] %s (line %s)' % (S and nodes[S[0]]['dsts'][0]['text'].split('+')[0].strip('['), 
                                          '/'.join('0x%x' % o for o in offs), s[4],
                                          nodes[S[s[2]]]['line'])
    return m0, best[0], [desc(s) for s in best[1]]
