"""ilmerge_live.py - liveness-checked local merge for tools/ilsolve.py (res5, 2026-11-29): kind `lmerge` (E29).

E1 `merge` only offers a pair when EVERY occurrence of one local precedes every occurrence of the other and no loop
holds both. The original often shares one variable across interleaved or loop-carried uses that are still disjoint
(a loop counter reused after the loop, a temp redefined in each iteration next to another temp, b296 0x499d30).
This kind offers every pair of plain class-1 locals of one record type and size whose LIVE RANGES do not overlap,
decided by a backward liveness dataflow over the function's IL control flow graph:

  - blocks split at labels and after every jump / conditional jump; a token carrying label keys branches to those
    labels (switch tables included), falls through unless it is the unconditional jump 0x3a;
  - a read is `sym K; load`; a KILL is a whole definition `sym K; RHS; [conv]; assign` at a statement start
    (ilsolve.whole_def); every other occurrence (op-assign, embedded / chained assignment, member or partial
    store) is treated as a read and a write that does not kill (conservative: it can only add interference);
  - A and B interfere when, at any token, both are live, or one is written (killed or not) while the other is live
    after the write; a local live at function entry (read before any definition) interferes with every local it
    is live together with, as above.
Disjoint live ranges -> renaming B to A preserves the meaning (one variable declared, reused: the source edit).

The check is exposed as `interference(fn)` (set of interfering key pairs) and `live_disjoint(fn, a, b)`.
"""
S = None            # the ilsolve module, bound by tools/ilsolve.py (a __main__ run must share its classes)


def bind(mod):
    global S
    S = mod


def _blocks(fn):
    toks = fn.toks
    n = len(toks)
    starts = {0}
    for i, t in enumerate(toks):
        if t.op == S.LABEL:
            starts.add(i)
        elif _targets(fn, t):
            if i + 1 < n:
                starts.add(i + 1)
    starts = sorted(s for s in starts if s < n)
    blocks = []
    for j, s in enumerate(starts):
        e = starts[j + 1] if j + 1 < len(starts) else n
        blocks.append((s, e))
    return blocks


def _targets(fn, t):
    if t.op == S.LABEL:
        return []
    return [p[2] for p in t.keys() if p[2] in fn.labels]


def _events(fn, keys):
    """token index -> list of (key, 'r' | 'k' | 'w'): r read, k killing whole definition, w non-killing write"""
    ev = {}
    toks = fn.toks
    for k in keys:
        for i in fn.occ.get(k, []):
            if fn.is_read(i):
                ev.setdefault(i, []).append((k, 'r'))
                continue
            s = fn.seg_of(i)
            if s is not None and fn.body_start(*s) == i and toks[s[1] - 1].op == S.ASSIGN and \
                    S.whole_def(fn, i, s[1] - 1, k):
                ev.setdefault(s[1] - 1, []).append((k, 'k'))
            else:
                # unknown use at i: read here, written by the end of its statement (treated as non-killing)
                ev.setdefault(i, []).append((k, 'r'))
                end = (s[1] - 1) if s is not None else i
                ev.setdefault(end, []).append((k, 'w'))
    return ev


def interference(fn, keys=None):
    if keys is None:
        keys = [k for k in fn.occ if fn.plain_local(k)]
    keys = list(keys)
    ev = _events(fn, keys)
    blocks = _blocks(fn)
    bstart = {s: j for j, (s, e) in enumerate(blocks)}
    lab_block = {}
    for key, i in fn.label_at.items():
        if i in bstart:
            lab_block[key] = bstart[i]
    succ = []
    for j, (s, e) in enumerate(blocks):
        t = fn.toks[e - 1]
        tg = _targets(fn, t)
        out = [lab_block[k] for k in tg if k in lab_block]
        if tg and len(out) != len(tg):
            out = list(range(len(blocks)))      # unknown target: everything (conservative)
        if not (t.op == 0x3a and tg) and j + 1 < len(blocks):
            out.append(j + 1)
        succ.append(out)
    # gen / kill per block
    gen, kill = [], []
    for s, e in blocks:
        g, kl = set(), set()
        for i in range(e - 1, s - 1, -1):
            for k, w in ev.get(i, ()):
                if w == 'k':
                    kl.add(k)
                    g.discard(k)
            for k, w in ev.get(i, ()):
                if w == 'r':
                    g.add(k)
        gen.append(g)
        kill.append(kl)
    live_in = [set() for _ in blocks]
    live_out = [set() for _ in blocks]
    changed = True
    while changed:
        changed = False
        for j in range(len(blocks) - 1, -1, -1):
            lo = set()
            for q in succ[j]:
                lo |= live_in[q]
            li = gen[j] | (lo - kill[j])
            if lo != live_out[j] or li != live_in[j]:
                live_out[j], live_in[j] = lo, li
                changed = True
    bad = set()

    def clash(live, k):
        for o in live:
            if o != k:
                bad.add((min(o, k), max(o, k)))

    for j, (s, e) in enumerate(blocks):
        live = set(live_out[j])
        for i in range(e - 1, s - 1, -1):
            evs = ev.get(i, ())
            for k, w in evs:
                if w in ('k', 'w'):
                    clash(live, k)          # written while another is live after this point
            for k, w in evs:
                if w == 'k':
                    live.discard(k)
            for k, w in evs:
                if w == 'r':
                    live.add(k)
            if len(live) > 1:
                ls = sorted(live)
                for x in range(len(ls)):
                    for y in range(x + 1, len(ls)):
                        bad.add((ls[x], ls[y]))
    return bad


def live_disjoint(fn, a, b):
    return (min(a, b), max(a, b)) not in interference(fn, [a, b])


def e29_lmerge(ctx):
    fn = ctx.fn
    loc = [k for k in fn.occ if fn.plain_local(k)]
    if len(loc) < 2:
        return []
    bad = interference(fn, loc)
    out = []
    for x in range(len(loc)):
        for y in range(len(loc)):
            a, b = loc[x], loc[y]
            if a == b:
                continue
            ra, rb = fn.rec[a], fn.rec[b]
            if (ra.f['type'], ra.f['size']) != (rb.f['type'], rb.f['size']):
                continue
            oa, ob = fn.occ[a], fn.occ[b]
            if not oa or not ob or oa[0] > ob[0]:
                continue            # keep the one that appears first (its record / scope)
            if (min(a, b), max(a, b)) in bad:
                continue
            # E1 already offers the fully ordered, loop-free pairs: only the new ones here
            if max(oa) < min(ob) and S.first_is_def(fn, b) and not any(S.loop_holds(fn, i, j) for i in oa
                                                                       for j in ob):
                continue
            na, nb = ra.f['name'], rb.f['name']
            ex, sy = S.merge_keys(fn, [(a, b)])
            out.append(S.Edit('lmerge', {'keep': a, 'drop': b, 'names': [na, nb]},
                              'local %s (key %d, line %d) and local %s (key %d, line %d) merged into one symbol: '
                              'live ranges disjoint (liveness-checked; interleaved or loop uses)' % (
                                  na, a, fn.line(oa[0]), nb, b, fn.line(ob[0])), 'legal', ex, sy))
    return out
