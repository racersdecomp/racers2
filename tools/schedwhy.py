#!/usr/bin/env python
"""schedwhy.py 0xADDR [--all] [--verbose] | --list FILE | --batch RESIDUE.tsv [--out F] | --selftest
(worker cmp11, 2026-11-17; exact scorer, all-pairs dependence what-if, multi-move search, --batch: worker sw1, 2026-11-21)

Sub-classifies the SCHEDULING divergences that tools/firstdiff.py reports for one function, using GROUND TRUTH from the
compiler: tools/schedlog.py logs c2's scheduler for OUR build of the function (pre-schedule order, dependence edges,
priorities) and tools/schedsim.py replays it (exact on our builds: see --selftest). For every SCHEDULING cluster the
original's order is turned into a target order of our nodes and explained by the first hypothesis that the replay
confirms:

  CROSS-BARRIER   confirmed on the scheduler nodes: an instruction is on the other side of a barrier node (call, jump,
                  block end) than in the original, or the moved instructions sit in different scheduler windows
                  (`CROSS-BARRIER?` = only the listing shows a call / jump between them; the nodes could not be mapped).
                  The list scheduler never moves anything across those (barrier edges), so this is NOT the
                  scheduler: the IL order differs. Lever: statement order, a named local assigned in its own statement
                  before the call / branch, or the expression written at the use (rules S1-S4, C1, Q7).
  REGISTER        the moved instructions use other registers than the original's. The scheduler works on physical
                  registers, so the order follows the allocation (Q5): settle the registers first (tools/regprio.py).
  PRE-ORDER       replay with ONE instruction moved in the pre-schedule (= statement / expression) order gives the
                  original's order, no dependence changes. Lever: move that statement (source lines are printed) (S1, S2).
  ALIAS-OURS      the original's order breaks a MEMORY dependence edge of ours, and the replay without it gives the
                  original: our source accesses the two locations through two pointers (may alias), the original through
                  one (or through named objects). Lever: Q6 / Q1 (same base pointer, no reference / helper pointer).
  FALSE-DEP-OURS  same with a register anti / output dependence (register reuse): Q5.
  ALIAS-ORIG      adding a dependence between two of our independent instructions gives the original's order: the
                  original had a may-alias (or a register reuse) that we lack. Lever: Q6 the other way (second pointer,
                  reference, inline helper `this`), S18.
  KNOCK-ON        an earlier difference in the same window (other instructions, other registers) shifts cycles and
                  pairing for everything after it: fix that first.
                  The report names the store / load pair ("original has a dependence we lack: store X stays above load Y";
                  "we have a may-alias the original lacks") over ALL memory pairs of the window with up to three edges
                  (sv1's dependence what-if) and hints at the source forms (Q1 sub-object operator, Q2 loop, Q6
                  by-pointer inline helper). PRE-ORDER also covers a multi-move statement search (up to 3 moves).
  COPY-CHAIN-ORIG / COPY-CHAIN-OURS  (cx11) block-copy serialisation. c2 marks the moves of a struct copy whose
                  pointer is an unnamed temporary (`x = *call();`, `x = *f(a)->g();`) with the pointer register as a
                  second destination, which chains the moves at latency 2; a copy through a named pointer local /
                  parameter (`T* p = call(); x = *p;`) or member-wise assignments have no chain. -ORIG: adding the
                  chain to one line's moves through one base register gives the original (write the copy straight
                  from the call expression); -OURS: removing ours gives it (no proven source form yet). Q24, vc6_scheduling.md 8.
  WINDOW-SPLIT    the moved instructions straddle the cut of a full (81-entry) scheduler window of ours: the
                  original's cut falls elsewhere (an entry more / fewer earlier in the block). vc6_scheduling.md 8.
  X87-ORDER       the only dependences of ours that the original's order breaks are x87 stack edges: the x87
                  evaluation order differs upstream of the scheduler (operand order / fxch; notes/workers/cx10.md).
  EDGE-ORIG       (tie5) last resort: ONE added dependence between ANY two of our nodes (any kinds, latency 0..5; then
                  pairs) reproduces the original's order; every single edge that does is listed. It is a symptom, not
                  always a real edge: on 0x408bf0 / 0x500580 the cause was a missing fp-pseudo entry (a named float
                  local in the original), which delays the x87 chain the same way. vc6_scheduling.md 9.
  UNEXPLAINED     none of the single-step hypotheses reproduces the original's order (printed with the window).
  UNMAPPED        the tool could not map the cluster to scheduler nodes (peephole changes after scheduling, 81-node
                  window splits): read `python tools/schedlog.py UNIT --fn ADDR` by hand.

Needs a finished tools/cmp.sh (reccmp.json, exe, map, flags). ~5-8 s per function.
"""
import argparse
import difflib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import firstdiff as fd       # noqa: E402
import schedlog as sl        # noqa: E402
import schedsim as ss        # noqa: E402
import tiepredict as tp      # noqa: E402

PSEUDO = {0x162, 0x8, 0x1ae}
MN = {1: 'mov', 0xd: 'push', 0xba: 'push', 0xc: 'pop', 0xb9: 'pop', 0x12: 'lea', 0x2f: 'cmp', 0x33: 'test',
      0xe: 'call', 0xf: 'j', 0x10: 'j'}
PARENT = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx', 'dl': 'edx', 'dh': 'edx',
          'dx': 'edx', 'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp', 'sp': 'esp'}
GPR = ('eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi')
RX = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?si|e?di|e?bp|e?sp)\b')


def node_reg(r):
    if 1 <= r <= 8:
        return GPR[(1, 2, 3, 4, 5, 6, 7, 8).index(r)] if False else sl.REGN[r]
    if 9 <= r <= 16:
        return sl.REGN[r - 8]
    if 17 <= r <= 20:
        return sl.REGN[r - 16]
    if 21 <= r <= 24:
        return sl.REGN[r - 20]
    return None


def node_key(n):
    mn = MN.get(n['op'], '?')
    if mn in ('call', 'j'):
        return mn
    regs, nums = set(), []
    for o in n['srcs'] + n['dsts']:
        if o['mem'] and o['mem'][0] == 'ind':
            if o['mem'][1] == 5:
                continue
            if o['mem'][3]:
                nums.append(o['mem'][3] & 0xffffffff)
        if o['kind'] == 7:
            nums.append(o['imm'] & 0xffffffff)
        for r in o['regs']:
            nm = node_reg(r)
            if nm and nm != 'esp':
                regs.add(nm)
    return '%s %s %s' % (mn, ','.join(sorted(regs)), ','.join('%x' % x for x in sorted(nums)))


def ins_key(mn, ops, ebp_frame):
    m = mn if mn in ('mov', 'push', 'pop', 'lea', 'cmp', 'test') else ('call' if mn == 'call' else
                                                                         ('j' if mn.startswith('j') else '?'))
    if m in ('call', 'j'):
        return m
    regs, nums = set(), []

    def br(mo):
        inner = mo.group(1)
        rs = [PARENT.get(r, r) for r in RX.findall(inner)]
        if 'esp' in rs or (ebp_frame and 'ebp' in rs) or not rs:
            return ' '
        regs.update(rs)
        mm = re.search(r'([+-]) (0x[0-9a-f]+|\d+)$', inner)
        if mm:
            v = int(mm.group(2), 0)
            nums.append((-v if mm.group(1) == '-' else v) & 0xffffffff)
        return ' '
    rest = re.sub(r'\[([^\]]*)\]', br, ops)
    for r in RX.findall(rest):
        r = PARENT.get(r, r)
        if r != 'esp':
            regs.add(r)
    for x in re.findall(r'(?<![\w.])(0x[0-9a-f]+|\d+)\b', re.sub(r'st\(\d\)', '', rest)):
        nums.append(int(x, 0) & 0xffffffff)
    return '%s %s %s' % (m, ','.join(sorted(regs)), ','.join('%x' % x for x in sorted(nums)))


def load(addr):
    """-> (ent, fo, fr, clusters, unit) the way firstdiff.main does."""
    import json
    key = '0x%x' % addr
    data = json.load(open(os.path.join(fd.BUILD, 'reccmp.json')))['data']
    ent = next((e for e in data if e.get('type') == 1 and e['address'] == key), None)
    if ent is None or not ent.get('recomp'):
        return None
    osz = fd.load_sizes(addr)
    rstart = int(ent['recomp'], 16)
    pe_o, d_o = fd.load_pe(fd.ORIG_EXE)
    pe_r, d_r = fd.load_pe(os.path.join(fd.BUILD, 'LEGORacers2.exe'))
    fo = fd.analyse(pe_o, d_o, addr, addr + osz)
    fr = fd.analyse(pe_r, d_r, rstart, fd.our_end(rstart))
    groups = fd.groups_from_json(ent.get('diff') or [])
    fd.FRAME_DELTA[0] = fr.frame - fo.frame
    fd.FRAME_SIZES[0], fd.FRAME_SIZES[1] = fo.frame, fr.frame
    clusters = fd.make_clusters(groups, fo, fr) if groups else []
    if clusters:
        fd.mark_knockons(clusters, fo, fr)
    return ent, fo, fr, clusters, fd.find_unit(addr)


def map_nodes(wins, fr):
    """our exe instruction va -> (window index, node ptr), by sequence alignment of operand signatures."""
    A, ref = [], []
    nodes_of = {(wi, p): w['nodes'][p] for wi, w in enumerate(wins) for p in w['picks']}
    for wi, w in enumerate(wins):
        for p in w['picks']:
            n = w['nodes'][p]
            if n['op'] in PSEUDO:
                continue
            A.append(node_key(n))
            ref.append((wi, p))
    B = [ins_key(i.mn, i.ops, fr.ebp) for i in fr.ins]
    sm = difflib.SequenceMatcher(None, A, B, autojunk=False)
    out = {}
    pa = pb = 0
    for a, b, n in sm.get_matching_blocks():
        # a gap of the same length on both sides, inside one window: the same instructions in the same (final) order
        # whose signatures differ (block-copy moves with the base register as a second destination, push imm, ...)
        if a - pa == b - pb and 0 < a - pa <= 6 and len(set(ref[k][0] for k in range(pa, a))) == 1 and                 all(fr.ins[pb + k].mn == MN.get(nodes_of[ref[pa + k]]['op'], fr.ins[pb + k].mn) or
                    MN.get(nodes_of[ref[pa + k]]['op']) == 'j' for k in range(a - pa)):
            for k in range(a - pa):
                out[fr.ins[pb + k].va] = ref[pa + k]
        for k in range(n):
            out[fr.ins[b + k].va] = ref[a + k]
        pa, pb = a + n, b + n
    return out, len(A), len(B)


def regtokens(ops):
    return [PARENT.get(r, r) for r in RX.findall(ops)]


def shape(mn, ops):
    s = RX.sub('R', ops)
    s = re.sub(r'\[(R) [+-] (0x[0-9a-f]+|\d+)\]', lambda m: m.group(0), s)
    return mn + ' ' + s


def match_or(O, R):
    """orig instruction index -> ours instruction index (same instruction up to register / slot names); global greedy
    on a similarity score. Returns (list or None, True when a matched pair differs in registers)."""
    if len(O) != len(R):
        return None, False

    def norm(ops):
        return RX.sub('R', fd.STK_RE.sub('S', ops))
    cand = []
    for i, (ova, (omn, oops)) in enumerate(O):
        for j, (rva, (rmn, rops)) in enumerate(R):
            if rmn != omn:
                continue
            if rops == oops:
                sc = 3.0
            elif norm(oops) == norm(rops):
                sc = 1.0 + (1.0 if regtokens(oops) == regtokens(rops) else 0.0) + \
                    (0.5 if fd.STK_RE.findall(oops) == fd.STK_RE.findall(rops) else 0.0)
            else:
                continue
            cand.append((-sc, abs(i - j), i, j))
    out = [None] * len(O)
    used = set()
    regdiff = False
    for nsc, _, i, j in sorted(cand):
        if out[i] is None and j not in used:
            out[i] = j
            used.add(j)
            if regtokens(O[i][1][1]) != regtokens(R[j][1][1]):
                regdiff = True
    if any(x is None for x in out):
        return None, False
    return out, regdiff


def edge_desc(w, f, t):
    for (a, b, fl, lat, f16) in w['edges']:
        if a == f and b == t:
            return fl, lat, f16
    return None


def reach(w, a, b):
    succ = {}
    for (f, t, fl, lat, f16) in w['edges']:
        succ.setdefault(f, []).append(t)
    seen, st = set(), [a]
    while st:
        x = st.pop()
        for y in succ.get(x, ()):
            if y == b:
                return True
            if y not in seen:
                seen.add(y)
                st.append(y)
    return False


def ntext(n):
    return sl.node_text(n)


def reprio(w, drop=(), add=()):
    """Recompute heights / priorities after an edge change (priority = flags part + height << 13). Returns a patched
    copy of the window."""
    import copy
    w2 = dict(w)
    w2['nodes'] = copy.deepcopy(w['nodes'])
    drop = set(drop)
    edges = [e for e in w['edges'] if (e[0], e[1]) not in drop] + [(f, t, 0x1000000, lat, 0) for (f, t, lat) in add]
    w2['edges'] = edges
    succ = {}
    for (f, t, fl, lat, f16) in edges:
        succ.setdefault(f, []).append((t, lat))
    memo = {}

    def h(p):
        if p not in w2['nodes']:
            return 0
        if p in memo:
            return memo[p]
        memo[p] = 1
        v = 0
        for t, lat in succ.get(p, ()):
            v = max(v, h(t) + lat)
        memo[p] = v + 1
        return v + 1
    succ0 = {}
    for (f, t, fl, lat, f16) in w['edges']:
        succ0.setdefault(f, []).append((t, lat))
    after = {p: h(p) for p in w2['nodes']}
    succ = succ0
    memo.clear()
    before = {p: h(p) for p in w2['nodes']}
    for p, n in w2['nodes'].items():      # logged height + the change (logged latencies are read at release time and
        d = after[p] - before[p]          # can differ from those used for the height: only the delta is trusted)
        n['pri'] += d << 13
        n['height'] += d
    return w2


RW = {}          # what-if: node ptr -> (registers read, registers written) with the ORIGINAL's registers


def reg_rw(n):
    """(registers read, registers written) of a node; sub-registers count as their parent, flags / x87 by number."""
    if n['ptr'] in RW:
        return RW[n['ptr']]

    def nm(r):
        return node_reg(r) or ('r%d' % r)
    rd, wr = set(), set()
    for o in n['srcs']:
        rd.update(nm(r) for r in o['regs'])
    for o in n['dsts']:
        if o['kind'] == 1:
            wr.update(nm(r) for r in o['regs'])
        else:
            rd.update(nm(r) for r in o['regs'])
    return rd, wr


WRITE_ONLY = ('mov', 'lea', 'movzx', 'movsx', 'pop', 'fnstsw', 'fstsw')
READ_ONLY = ('push', 'cmp', 'test')


def text_rw(n, mn, ops):
    """the node's register sets with its general registers replaced by those of an x86 text (the original's)."""
    rd0, wr0 = reg_rw(n)
    keep = lambda x: x == 'esp' or x.startswith('r')      # noqa: E731  implicit / flags / x87 stay
    rd = set(x for x in rd0 if keep(x))
    wr = set(x for x in wr0 if keep(x))
    for inner in re.findall(r'\[([^\]]*)\]', ops):
        rd.update(PARENT.get(r, r) for r in RX.findall(inner))
    outer = re.sub(r'\[[^\]]*\]', 'M', ops).split(',')
    for k, part in enumerate(outer):
        for r in RX.findall(part):
            r = PARENT.get(r, r)
            if r == 'esp':
                continue
            if k == 0 and mn in WRITE_ONLY or mn.startswith('set'):
                wr.add(r)
            elif k == 0 and mn not in READ_ONLY and not mn.startswith('f'):
                rd.add(r)
                wr.add(r)
            else:
                rd.add(r)
    return rd, wr


def reaching(seq, nodes):
    """{(node, reg): defining node or None} for every register read, in the given order."""
    last = {}
    out = {}
    for p in seq:
        rd, wr = reg_rw(nodes[p])
        for r in rd:
            out[(p, r)] = last.get(r)
        for r in wr:
            last[r] = p
    return out


def reorder(w, seq):
    """What-if: the pre-schedule order is `seq`. Returns a window with the register edges rebuilt for that order
    (memory / barrier edges kept), or None when `seq` changes a value flow or breaks a memory / barrier edge."""
    nodes = w['nodes']
    pre = sorted(w['picks'], key=lambda p: nodes[p]['order'])
    saved = dict(RW)
    RW.clear()
    before = reaching(pre, nodes)
    RW.update(saved)
    after = reaching(seq, nodes)
    if saved:           # compare the defining NODE of every read, register names aside
        def strip(d, ren):
            out = {}
            for (p_, r), v in d.items():
                out.setdefault(p_, []).append(v)
            return {k: sorted(v, key=lambda x: (x is None, x or 0)) for k, v in out.items()}
        if strip(before, None) != strip(after, None):
            return None
    elif before != after:
        return None
    pos = {p: k for k, p in enumerate(seq)}
    old = {}
    keep = []
    for e in w['edges']:
        f, to, fl, lat, f16 = e
        if f not in nodes or to not in nodes:
            keep.append(e)
            continue
        old[(f, to)] = e
        if fl & ~7:                      # barrier part: must still point forwards; a memory (may-alias) part
            m = fl & ~7                  # follows the new order (store-load 0x20 <-> load-store 0x40)
            if pos[to] < pos[f]:
                if m & 0x80000:
                    return None
                m = (m & ~0x60) | (0x40 if m & 0x20 else 0) | (0x20 if m & 0x40 else 0)
                keep.append((to, f, m, lat if not (fl & 1) else 0, 0))
            else:
                keep.append((f, to, m, lat if not (fl & 1) else 0, 0))
    new = {}

    def add(f, to, bit, lat):
        if f == to:
            return
        o = old.get((f, to))
        fl, l0, f16 = new.get((f, to), (0, 0, 0))
        if o is not None and (o[2] & bit):
            lat, f16 = o[3], o[4]
        new[(f, to)] = (fl | bit, max(l0, lat), f16)
    lastdef, uses = {}, {}
    for p in seq:
        rd, wr = reg_rw(nodes[p])
        for r in rd:
            if r in lastdef:
                add(lastdef[r], p, 1, 1)
            uses.setdefault(r, []).append(p)
        for r in wr:
            for u in uses.get(r, ()):
                add(u, p, 2, 0)
            if r in lastdef:
                add(lastdef[r], p, 4, 0)
            lastdef[r] = p
            uses[r] = []
    edges = keep + [(f, to, fl, lat, f16) for (f, to), (fl, lat, f16) in new.items()]
    # barrier edges as FUN_1073a59a makes them: from every node without another successor to the next barrier
    end = next((e[1] for e in w['edges'] if e[1] not in nodes), 0)
    has_succ = set(e[0] for e in edges if e[2] != 0x80000 and e[1] in nodes)
    edges = [e for e in edges if not (e[2] == 0x80000 and e[0] in has_succ and e[1] in nodes and
                                      not (nodes[e[0]]['f3a'] & 8))]
    srcs = set(e[0] for e in edges)
    for k, p_ in enumerate(seq):
        if p_ in srcs:
            continue
        nxt = next((q for q in seq[k + 1:] if nodes[q]['f3a'] & 8), end)
        edges.append((p_, nxt, 0x80000, 0, 0))
    w2 = dict(w)
    w2['edges'] = edges
    return w2


def with_heights(w, w2):
    """copy of w2 whose priorities carry the height change between w's edges and w2's (see reprio)."""
    import copy
    w3 = dict(w2)
    w3['nodes'] = copy.deepcopy(w['nodes'])

    def heights(edges):
        succ = {}
        for (f, t_, fl, lat, f16) in edges:
            succ.setdefault(f, []).append((t_, lat))
        memo = {}

        def h(p):
            if p not in w3['nodes']:
                return 0
            if p not in memo:
                memo[p] = 1
                memo[p] = max([h(x) + lat for x, lat in succ.get(p, ())] + [0]) + 1
            return memo[p]
        return {p: h(p) for p in w3['nodes']}
    before, after = heights(w['edges']), heights(w2['edges'])
    for p, n in w3['nodes'].items():
        d = after[p] - before[p]
        n['pri'] += d << 13
        n['height'] += d
    return w3


def inverts_none(w, seq):
    """True when `seq` keeps every logged dependence edge of the window pointing forwards."""
    pos = {p: k for k, p in enumerate(seq)}
    return all(pos[e[0]] < pos[e[1]] for e in w['edges'] if e[0] in pos and e[1] in pos)


def try_order(w, seq, t):
    """Issue order the scheduler would give for the pre-schedule order `seq`. Exact scorer (worker sv1 finding, folded
    in by sw1): a move that inverts no logged edge keeps every dependence and priority, so the plain replay is exact
    (sv1: 0 mismatches in 58 windows; the rebuilt-edges path below mismatched our own build on 29 of 62). The
    rebuilt-edge what-if (approximate) only runs when an edge is inverted or a register what-if (RW) is active."""
    if not RW and inverts_none(w, seq):
        return ss.replay(w, t, order={p: k for k, p in enumerate(seq)})
    w2 = reorder(w, seq)
    if w2 is None:
        return None
    w3 = with_heights(w, w2)
    return ss.replay(w3, t, order={p: k for k, p in enumerate(seq)})


def statement_moves(w, target, cl_nodes, t):
    """Move the nodes of ONE source line (a contiguous run in the pre-schedule order) before / after another line's run."""
    nodes = w['nodes']
    pre = sorted(w['picks'], key=lambda p: nodes[p]['order'])
    runs = []
    for p in pre:
        ln = nodes[p]['line']
        if runs and runs[-1][0] == ln and ln:
            runs[-1][1].append(p)
        else:
            runs.append((ln, [p]))
    touched = set(nodes[p]['line'] for p in cl_nodes)
    for i, (ln, run) in enumerate(runs):
        if ln not in touched or not ln:
            continue
        for j in range(len(runs) + 1):
            if j in (i, i + 1):
                continue
            rest = runs[:i] + runs[i + 1:]
            jj = j if j < i else j - 1
            seq = [p for _, r in rest[:jj] for p in r] + run + [p for _, r in rest[jj:] for p in r]
            if try_order(w, seq, t) == target:
                if j < i:
                    return 'the statement of source line %d BEFORE line %d' % (ln, runs[j][0])
                return 'the statement of source line %d AFTER line %d' % (ln, runs[j - 1][0])
    return None


def mem_role(n):
    """'store' / 'load' / 'load+store' by the memory operands of the node."""
    ld = any(o['mem'] for o in n['srcs'])
    st = any(o['mem'] for o in n['dsts'])
    return 'load+store' if ld and st else ('store' if st else 'load')


def base_of(n):
    for o in n['srcs'] + n['dsts']:
        if o['mem']:
            return o['mem'][1] if o['mem'][0] == 'ind' else o['mem'][0]
    return None


def dep_search(w, target, final, t, maxadd=3, budget=25.0):
    """All-pairs multi-edge dependence what-if (worker sv1, folded in by sw1). Drop our violated MEMORY edges and / or
    add up to `maxadd` dependences between ANY two memory instructions of the window that the original keeps in
    pre-schedule order and ours swaps (not only the cluster's own moved instructions); replay. Fewest edges first.
    -> (drops, adds) with adds = [(from, to, latency)], or None."""
    import itertools
    import time
    nodes = w['nodes']
    idx = {p: nodes[p]['order'] for p in final}
    tpos = {p: k for k, p in enumerate(target)}
    fpos = {p: k for k, p in enumerate(final)}
    viol = [e for e in w['edges'] if e[0] in tpos and e[1] in tpos and tpos[e[1]] < tpos[e[0]]]
    if any((e[2] & 0x80000) or (e[2] & 1) for e in viol):
        return None                                   # barrier / true register dependence: not an alias question
    drops = [(e[0], e[1]) for e in viol]
    cands = []
    for y in final:
        for x in final:
            if x == y or not (tpos[y] < tpos[x] and fpos[x] < fpos[y] and idx[y] < idx[x]):
                continue
            if not ((nodes[x]['f3a'] & 3) and (nodes[y]['f3a'] & 3)):
                continue
            cands.append((y, x))
    t0 = time.time()
    for k in range(0, maxadd + 1):
        if k == 0 and not drops:
            continue
        for combo in itertools.combinations(cands, k):
            for lat in (0, 1, 2):
                adds = [(y, x, lat) for (y, x) in combo]
                w2 = reprio(w, drop=drops, add=adds)
                if ss.replay(w2, t) == target:
                    return drops, adds
                if k == 0:
                    break
            if time.time() - t0 > budget:
                return None
        if len(cands) > 40:
            break
    return None


def dep_search_any(w, target, final, t, budget=60.0):
    """Edge what-if with NO restriction on the node kinds (worker tie5): after dropping our violated non-register
    edges, add ONE dependence y -> x between any two nodes of the window that the original issues in that order and
    that are in that order before scheduling (so the edge is legal), then TWO such edges among the pairs ours swaps.
    A pair ours already issues in that order still counts: the edge raises the height of y and so moves it (and what
    hangs on it) earlier. The first (fewest, then shortest pre-schedule distance) hit wins.
    -> (drops, adds) with adds = [(from, to, latency)], or None."""
    import itertools
    import time
    nodes = w['nodes']
    idx = {p: nodes[p]['order'] for p in final}
    tpos = {p: k for k, p in enumerate(target)}
    fpos = {p: k for k, p in enumerate(final)}
    viol = [e for e in w['edges'] if e[0] in tpos and e[1] in tpos and tpos[e[1]] < tpos[e[0]]]
    if any((e[2] & 0x80000) or (e[2] & 1) for e in viol):
        return None
    drops = [(e[0], e[1]) for e in viol]
    have = set((e[0], e[1]) for e in w['edges'])
    pairs = [(y, x) for y in final for x in final
             if x != y and idx[y] < idx[x] and tpos[y] < tpos[x] and (y, x) not in have]
    pairs.sort(key=lambda p: (not fpos[p[1]] < fpos[p[0]], idx[p[1]] - idx[p[0]]))
    swapped = [p for p in pairs if fpos[p[1]] < fpos[p[0]]]
    t0 = time.time()
    ALTS.clear()
    first = None
    for (y, x) in pairs:                               # every single edge: all the hits are kept (ALTS) so the reader
        for lat in (0, 1, 2, 3, 4, 5):                 # can pick the one with a physical meaning
            if ss.replay(reprio(w, drop=drops, add=[(y, x, lat)]), t) == target:
                ALTS.append((y, x, lat))
                first = first or (drops, [(y, x, lat)])
                break
        if time.time() - t0 > budget:
            break
    if first:
        return first
    for combo in itertools.combinations(swapped[:60], 2):
        for lat in (0, 1, 2):
            adds = [(y, x, lat) for (y, x) in combo]
            if ss.replay(reprio(w, drop=drops, add=adds), t) == target:
                return drops, adds
        if time.time() - t0 > 2 * budget:
            return None
    return None


ALTS = []        # dep_search_any: every single added edge (from, to, latency) that reproduces the original's order


def dep_any_text(w, res):
    """The report for a dep_search_any result: the edge, the kinds of its two ends, and what kind of dependence could
    carry it (the source reading stays with the reader: notes/vc6_scheduling.md, tie5 section)."""
    nodes = w['nodes']
    drops, adds = res
    fpos = {p: k for k, p in enumerate(w['picks'])}
    out = []
    for f, to, lat in adds:
        kf = 'memory ' + mem_role(nodes[f]) if nodes[f]['f3a'] & 3 else 'register-only'
        kt = 'memory ' + mem_role(nodes[to]) if nodes[to]['f3a'] & 3 else 'register-only'
        rf, wf = reg_rw(nodes[f])
        rt, wt = reg_rw(nodes[to])
        how = []
        if set(wf) & set(rt):
            how.append('true register dependence on %s (the original\'s later node reads what the earlier writes: '
                       'another register / addressing form in the original)' % ','.join(sorted(set(wf) & set(rt))))
        if set(wf) & set(wt) or set(rf) & set(wt):
            how.append('register anti / output dependence on %s' % ','.join(sorted((set(wf) | set(rf)) & set(wt))))
        if (nodes[f]['f3a'] & 3) and (nodes[to]['f3a'] & 3):
            how.append('memory may-alias')
        if not how:
            how.append('no register or memory operand in common in OUR code: in the original the two must share a '
                       'register or a memory object (different allocation / addressing)')
        out.append('`%s` (line %d, %s) -> `%s` (line %d, %s), latency %d%s: %s' % (
            ntext(nodes[f]), nodes[f]['line'], kf, ntext(nodes[to]), nodes[to]['line'], kt, lat,
            '' if fpos[to] < fpos[f] else ' [ours already issues them in this order: the edge only raises the height '
            'of the first]', '; '.join(how)))
    s = 'adding the dependence ' + ' AND '.join(out) + ' reproduces the original\'s order'
    if len(adds) == 1 and len(ALTS) > 1:
        idx = {p: k for k, p in enumerate(sorted(w['picks'], key=lambda q: nodes[q]['order']))}
        s += ' [%d single edges do (pre-schedule index from->to/latency, M = both memory): %s]' % (len(ALTS), ', '.join(
            '%d->%d/%d%s' % (idx[f], idx[to], lat, 'M' if (nodes[f]['f3a'] & 3) and (nodes[to]['f3a'] & 3) else '')
            for f, to, lat in ALTS[:40]))
    if drops:
        s += ' (after dropping %d violated dependence(s) of ours)' % len(drops)
    return s


def dep_text(w, res):
    """The report for a dep_search result: which store / load pair, and the source forms that create it."""
    nodes = w['nodes']
    drops, adds = res
    out, hints = [], []

    def desc(p):
        return '%s `%s` (line %d)' % (mem_role(nodes[p]), ntext(nodes[p]), nodes[p]['line'])
    if adds:
        out.append('the original has a dependence we lack: ' + '; '.join(
            '%s stays above %s' % (desc(f), desc(to)) for f, to, lat in adds))
        same = all(base_of(nodes[f]) == base_of(nodes[to]) for f, to, lat in adds)
        roles = set((mem_role(nodes[f]), mem_role(nodes[to])) for f, to, lat in adds)
        hints.append('ours reaches both through %s, so the scheduler treats them as independent; in the original they '
                     'may alias: one side goes through a second pointer / reference / an inline helper taking the object '
                     'by pointer (e.g. `FUN_inline_ClearFlag(&m_flags, n)` for a flag test-and-clear, a by-pointer time / '
                     'vector helper) (Q6, S18)' % ('one base pointer' if same else 'different bases'))
        if all(r == ('load', 'load') for r in roles):
            hints.append('both are loads: no store is involved, so this is not an alias question (probably an address / '
                         'register / constant-pool knock-on: read the window with `schedlog.py UNIT --fn ADDR`)')
        if any(r[0] != 'load' and r[1] != 'load' for r in roles):
            hints.append('store pairs: the first store made through a sub-object operator / inline constructor (`m_v *= s`, '
                         '`m_v = sVec3(..)`, Q1) or an array zeroed in a `for` loop so no second zero register is shared '
                         '(Q2)')
        if any(r[0] != 'load' and r[1] == 'load' for r in roles):
            hints.append('store then load: let the load go through the helper / sub-object that holds the store\'s pointer '
                         'so it cannot hoist above the store (Q1, Q6)')
    if drops:
        out.append('we have a may-alias the original lacks: ' + '; '.join(
            '%s above %s' % (desc(f), desc(to)) for f, to in drops[:3]) +
            (' (and %d more)' % (len(drops) - 3) if len(drops) > 3 else ''))
        hints.append('ours accesses these through two pointers (reference, helper `this`, pointer reloaded from memory, '
                     'cast sub-object): use one base pointer / the real member type (Q6, Q10, Q1)')
    return ' | '.join(out) + ' [hint: ' + ' ; '.join(hints) + ']'


def dist(a, b):
    """number of discordant pairs between two orders of the same nodes"""
    pos = {p: k for k, p in enumerate(b)}
    x = [pos[p] for p in a]
    return sum(1 for i in range(len(x)) for j in range(i + 1, len(x)) if x[j] < x[i])


def statement_search(w, target, t, depth=3, beam=4, budget=6000):
    """Multi-move statement search (worker sv1): beam search over moves of whole source-line runs of the pre-schedule
    order, each candidate scored by the exact replay (try_order). -> list of moves (line, 'BEFORE'|'AFTER', line2) or
    None. One move is statement_moves' territory; this finds two or three."""
    nodes = w['nodes']
    pre = sorted(w['picks'], key=lambda p: nodes[p]['order'])
    runs = []
    for p in pre:
        ln = nodes[p]['line']
        if runs and runs[-1][0] == ln and ln:
            runs[-1][1].append(p)
        else:
            runs.append((ln, [p]))
    units = [tuple(r) for _, r in runs]
    lines = {u: ln for (ln, _), u in zip(runs, units)}
    flat = lambda us: [p for u in us for p in u]     # noqa: E731
    evals = [0]

    def ev(us):
        evals[0] += 1
        r = try_order(w, flat(us), t)
        return None if r is None else dist(r, target)
    d0 = ev(units)
    if d0 is None or d0 == 0:
        return None
    frontier = [(d0, [], units)]
    seen = {tuple(units)}
    for dep in range(depth):
        cand = []
        for (d, moves, us) in frontier:
            R = len(us)
            for i in range(R):
                for j in range(R + 1):
                    if j in (i, i + 1) or (R > 50 and abs(j - i) > 20):
                        continue
                    jj = j if j < i else j - 1
                    new = us[:i] + us[i + 1:]
                    new = new[:jj] + [us[i]] + new[jj:]
                    if tuple(new) in seen:
                        continue
                    seen.add(tuple(new))
                    if evals[0] > budget:
                        return None
                    dd = ev(new)
                    if dd is None:
                        continue
                    mv = (lines[us[i]], 'BEFORE', lines[us[j]]) if j < i else (lines[us[i]], 'AFTER', lines[us[j - 1]])
                    if dd == 0:
                        return moves + [mv]
                    cand.append((dd, moves + [mv], new))
        if not cand:
            return None
        cand.sort(key=lambda c: (c[0], len(c[1])))
        frontier = cand[:beam]
    return None


def chain_base(n):
    """(base register, marked): base of the node's register-indirect memory operand; marked = the node also lists
    that register as a destination next to its real one (c2's block-copy mark)."""
    for o in n['srcs'] + n['dsts']:
        if o['mem'] and o['mem'][0] == 'ind':
            b = o['mem'][1]
            marked = len(n['dsts']) > 1 and any(d['kind'] == 1 and not d['mem'] and d['regs'] == [b] for d in n['dsts'])
            return b, marked
    return None, False


def copy_chain(w, target, t):
    """Block-copy chain what-if (cx11). -> (verdict, text) or None."""
    nodes = w['nodes']
    pre = sorted(w['picks'], key=lambda p: nodes[p]['order'])
    # ours has a chain the original lacks: relax the edges out of marked moves to the next access through that base
    ours = {}
    for (f, to, fl, lat, f16) in w['edges']:
        if f not in nodes or to not in nodes or fl & 0x80000:
            continue
        b, marked = chain_base(nodes[f])
        if marked and chain_base(nodes[to])[0] == b and nodes[f]['line'] == nodes[to]['line']:
            ours.setdefault(nodes[f]['line'], []).append((f, to))
    for line, es in sorted(ours.items()):
        for how, add in (('removed', []), ('at latency 0', [(f, to, 0) for f, to in es]),
                         ('at latency 1', [(f, to, 1) for f, to in es])):
            if ss.replay(reprio(w, drop=es, add=add), t) == target:
                return 'COPY-CHAIN-OURS', ('source line %d is a block copy through an unnamed pointer (`%s` ...): its moves are '
                                           'chained at latency 2 in ours; with the chain %s the replay gives the original\'s '
                                           'order. The original copied through a NAMED pointer / reference or member by '
                                           'member (Q24)' % (line, ntext(nodes[es[0][0]]), how))
    # the original has a chain we lack: consecutive unmarked moves of one line through one base register
    groups = {}
    for p in pre:
        n = nodes[p]
        if n['op'] != 1:
            continue
        b, marked = chain_base(n)
        if b is not None:
            groups.setdefault((n['line'], b, mem_role(n)), []).append((p, marked))
    cands = []
    for key, g in sorted(groups.items(), key=lambda kv: kv[0][0]):
        es = [(g[k][0], g[k + 1][0]) for k in range(len(g) - 1) if not g[k][1]]
        if es:
            cands.append((key, es))
    tries = ([cands] + [[c] for c in cands]) if len(cands) > 1 else [cands]
    for tr in tries:
        es = [e for _, e_ in tr for e in e_]
        if not es:
            continue
        if ss.replay(reprio(w, drop=es, add=[(f, to, 2) for f, to in es]), t) == target:
            ls = sorted(set(k[0] for k, _ in tr))
            return 'COPY-CHAIN-ORIG', ('source line(s) %s: with the %d moves through one pointer chained at latency 2 (c2\'s '
                                       'block-copy mark) the replay gives the original\'s order. Ours copies through a named '
                                       'pointer local / member by member; write ONE struct copy straight from the call '
                                       'expression, `x = *call();` (Q24)' % (', '.join(map(str, ls)), len(es) + len(tr)))
    return None


def is_x87(n):
    return any(o['kind'] == 1 and not o['mem'] and any(r in (31, 32) for r in o['regs']) for o in n['srcs'] + n['dsts'])


def explain(w, target, cl_nodes, t, verbose=False):
    """explain_steps, then the block-copy chain and the x87 label for what it leaves UNEXPLAINED."""
    verdict, text = explain_steps(w, target, cl_nodes, t, verbose)
    if verdict != 'UNEXPLAINED' or text.startswith('replay does not'):
        return verdict, text
    r = copy_chain(w, target, t)
    if r:
        return r
    nodes = w['nodes']
    tpos = {p: k for k, p in enumerate(target)}
    viol = [e for e in w['edges'] if e[0] in tpos and e[1] in tpos and tpos[e[1]] < tpos[e[0]]]
    if viol and all(is_x87(nodes[e[0]]) and is_x87(nodes[e[1]]) and e[2] & 1 for e in viol):
        return 'X87-ORDER', ('the original\'s order breaks only x87 stack dependences of ours (%d, first `%s` (line %d) -> `%s` '
                             '(line %d)): the x87 evaluation order differs before the scheduler' % (
                                 len(viol), ntext(nodes[viol[0][0]]), nodes[viol[0][0]]['line'],
                                 ntext(nodes[viol[0][1]]), nodes[viol[0][1]]['line']))
    return verdict, text


def explain_steps(w, target, cl_nodes, t, verbose=False):
    """-> (verdict, text). target = full list of node ptrs in the original's order."""
    nodes = w['nodes']
    final = w['picks']
    if ss.replay(w, t) != final:
        return 'UNEXPLAINED', 'replay does not reproduce our own order (model gap in this window)'
    pre = sorted(final, key=lambda p: nodes[p]['order'])
    idx = {p: k for k, p in enumerate(pre)}
    tpos = {p: k for k, p in enumerate(target)}
    # violated edges of ours
    viol = [(f, to, fl, lat, f16) for (f, to, fl, lat, f16) in w['edges']
            if f in tpos and to in tpos and tpos[to] < tpos[f]]
    if not viol:
        # 1. PRE-ORDER: move one cluster node in the pre-schedule order (inside its dependence slack)
        preds, succs = {}, {}
        for (f, to, fl, lat, f16) in w['edges']:
            if f in idx and to in idx:
                succs.setdefault(f, []).append(to)
                preds.setdefault(to, []).append(f)
        for x in sorted(cl_nodes, key=lambda p: idx[p]):
            lo = max([idx[p] for p in preds.get(x, [])] + [-1]) + 1
            hi = min([idx[p] for p in succs.get(x, [])] + [len(pre)]) - 1
            for newpos in range(lo, hi + 1):
                if newpos == idx[x]:
                    continue
                seq = [p for p in pre if p != x]
                seq.insert(newpos if newpos < idx[x] else newpos, x)
                order = {p: k for k, p in enumerate(seq)}
                if ss.replay(w, t, order=order) == target:
                    other = seq[newpos + 1] if newpos < idx[x] else seq[newpos - 1]
                    return 'PRE-ORDER', ('move `%s` (source line %d) %s `%s` (line %d) in statement / expression order: '
                                         'replay then gives the original\'s order' % (
                                             ntext(nodes[x]), nodes[x]['line'], 'BEFORE' if newpos < idx[x] else 'AFTER',
                                             ntext(nodes[other]), nodes[other]['line']))
        # 1b. the original's order as the pre-order
        order = {p: k for k, p in enumerate(target)}
        if ss.replay(w, t, order=order) == target:
            return 'PRE-ORDER', 'several statements in another order: replay with the original\'s order as pre-schedule order is stable'
        # 2. ALIAS-ORIG: an added dependence
        for x in cl_nodes:
            for y in cl_nodes:
                if x == y or not (tpos[y] < tpos[x] and final.index(x) < final.index(y)):
                    continue
                if idx[y] > idx[x]:
                    continue              # an edge y -> x needs y first in the pre-order
                for lat in (0, 1, 2):
                    w2 = reprio(w, add=[(y, x, lat)])
                    if ss.replay(w2, t) == target:
                        ky = 'memory' if (nodes[x]['f3a'] | nodes[y]['f3a']) & 3 else 'register'
                        return 'ALIAS-ORIG', ('the original keeps `%s` (line %d) AFTER `%s` (line %d): adding a dependence '
                                              '(latency %d) reproduces its order; ours treats them as independent (%s operands)' % (
                                                  ntext(nodes[x]), nodes[x]['line'], ntext(nodes[y]), nodes[y]['line'], lat, ky))
        r = statement_moves(w, target, cl_nodes, t)
        if r:
            return 'PRE-ORDER', 'move ' + r + ': replay then gives the original\'s order'
        r = dep_search(w, target, final, t)
        if r:
            return 'ALIAS-ORIG', dep_text(w, r)
        r = statement_search(w, target, t)
        if r:
            return 'PRE-ORDER', 'several statement moves (multi-move search): ' + '; '.join(
                'line %d %s line %d' % m for m in r) + ': replay then gives the original\'s order'
        r = dep_search_any(w, target, final, t)
        if r:
            return 'EDGE-ORIG', dep_any_text(w, r)
        return 'UNEXPLAINED', 'no dependence of ours is violated, but no single move / added edge reproduces the original'
    # violated edges: try dropping them
    mem = [e for e in viol if (e[2] & 0x70) or (not (e[2] & 7) and not (e[2] & 0x80000))]
    bar = [e for e in viol if e[2] & 0x80000]
    if bar:
        return 'CROSS-BARRIER', 'the original\'s order crosses a barrier node of ours (call / volatile / block end)'
    true_dep = [e for e in viol if e[2] & 1]
    names = []
    for (f, to, fl, lat, f16) in viol:
        names.append('`%s` (line %d) -> `%s` (line %d) [%s]' % (ntext(nodes[f]), nodes[f]['line'], ntext(nodes[to]),
                                                              nodes[to]['line'], sl.edge_kind(fl)))
    # a statement in another place first: may-alias (memory) and register anti / output dependences follow the
    # statement order, so the same two instructions the other way round is ordinary source order, not an alias question
    r = statement_moves(w, target, cl_nodes, t)
    if r:
        also = ''
        if mem and not true_dep:
            w2 = reprio(w, drop=[(e[0], e[1]) for e in viol])
            if ss.replay(w2, t) == target:
                also = (' ALSO ALIAS-OURS: without that memory dependence the replay gives the same order - if these are '
                        'member stores through one element expression, an inline setter is the other candidate (Q10); '
                        'the statement move can shift an induction anchor')
        return 'PRE-ORDER', ('move ' + r + ': replay then gives the original\'s order (the dependence %s follows the '
                             'statement order).' % '; '.join(names[:1]) + also)
    for order in (None, {p: k for k, p in enumerate(target)}):
        w2 = reprio(w, drop=[(e[0], e[1]) for e in viol])
        if ss.replay(w2, t, order=order) == target:
            if true_dep and not mem:
                return 'REGISTER', 'the original\'s order breaks a true register dependence of ours: ' + '; '.join(names[:3])
            if mem:
                return 'ALIAS-OURS', 'without our memory dependence the replay gives the original\'s order: ' + '; '.join(names[:3])
            return 'FALSE-DEP-OURS', 'without our register anti/output dependence the replay gives the original\'s order: ' + '; '.join(names[:3])
    # whole statements in another order (register anti / output dependences are rebuilt for the new order)
    if not mem:
        r = statement_moves(w, target, cl_nodes, t)
        if r:
            return 'PRE-ORDER', 'move ' + r + ': replay then gives the original\'s order'
        if try_order(w, target, t) == target:
            ls = sorted(set(nodes[p]['line'] for p in cl_nodes))
            return 'PRE-ORDER', ('several statements in another order (source lines %s): the original\'s order is a valid '
                                 'statement order and the replay keeps it' % ', '.join(map(str, ls)))
    if not true_dep:
        r = dep_search(w, target, final, t)
        if r:
            return ('ALIAS-ORIG' if r[1] else 'ALIAS-OURS'), dep_text(w, r)
        r = statement_search(w, target, t)
        if r:
            return 'PRE-ORDER', 'several statement moves (multi-move search): ' + '; '.join(
                'line %d %s line %d' % m for m in r) + ': replay then gives the original\'s order'
    if not true_dep:
        r = dep_search_any(w, target, final, t)
        if r:
            return 'EDGE-ORIG', dep_any_text(w, r)
    kind = 'REGISTER' if true_dep and not mem else ('ALIAS-OURS?' if mem else 'FALSE-DEP-OURS?')
    return 'UNEXPLAINED', 'the original\'s order violates %d dependence(s) of ours (%s) but dropping them does not reproduce it: %s' % (
        len(viol), kind, '; '.join(names[:3]))


def brace_line(path, addr):
    """1-based line of the opening brace of the function annotated `// FUNCTION: LEGORACERS2 0xADDR` (0 if not found)."""
    src = open(path, encoding='latin-1').read().split('\n')
    for i, l in enumerate(src):
        if re.search(r'//\s*FUNCTION:\s*LEGORACERS2\s+0x%x\b' % addr, l, re.I):
            for k in range(i + 1, min(i + 12, len(src))):
                if '{' in src[k]:
                    return k + 1
    return 0


def pair_streams(ent, fo, fr):
    """orig va -> ours va for every instruction reccmp aligned (its `both` lines + the unchanged runs between hunks)."""
    o_ins = [i.va for i in fo.ins]
    r_ins = [i.va for i in fr.ins]
    oi = {va: k for k, va in enumerate(o_ins)}
    ri = {va: k for k, va in enumerate(r_ins)}
    o2r = {}
    io = ir = 0

    def catch_up(o_to, r_to):
        nonlocal io, ir
        no, nr = o_to - io, r_to - ir
        n = min(no, nr)
        for k in range(1, n + 1):          # pair backwards from the anchor
            o2r[o_ins[o_to - k]] = r_ins[r_to - k]
        io, ir = o_to, r_to
    for hunk in ent.get('diff') or []:
        for ch in hunk[1]:
            if 'both' in ch:
                for o_va, text, r_va in ch['both']:
                    if not o_va or not r_va:
                        continue
                    o, r = int(o_va, 16), int(r_va, 16)
                    if o in oi and r in ri and oi[o] >= io and ri[r] >= ir:
                        catch_up(oi[o], ri[r])
                        o2r[o] = r
                        io, ir = oi[o] + 1, ri[r] + 1
            else:
                O = [int(x[0], 16) for x in ch.get('orig', [])]
                R = [int(x[0], 16) for x in ch.get('recomp', [])]
                o_to = oi.get(O[0], io) if O else io
                r_to = ri.get(R[0], ir) if R else ir
                if O and R and o_to >= io and r_to >= ir:
                    catch_up(o_to, r_to)
                if O and O[-1] in oi:
                    io = max(io, oi[O[-1]] + 1)
                if R and R[-1] in ri:
                    ir = max(ir, ri[R[-1]] + 1)
    catch_up(len(o_ins), len(r_ins)) if len(o_ins) - io == len(r_ins) - ir else None
    return o2r


def analyse(addr, verbose=False, quiet=False):
    """-> list of (cluster number, verdict, text)."""
    L = load(addr)
    if L is None:
        return None
    ent, fo, fr, clusters, unit = L
    sch = [c for c in clusters if c['cls'] == 'SCHEDULING']
    res = []
    if not sch:
        return res
    if not unit:
        return [(c['n'] + 1, 'UNMAPPED', 'unit file not found') for c in sch]
    upath = os.path.join(fd.ROOT, 'src', unit) if not os.path.isabs(unit) else unit
    m = sl.measure(upath, '0x%x' % addr)
    wins = m['wins']
    base = brace_line(upath, addr)       # c2's line numbers count from the function's opening brace (= 1)
    if base:
        for w in wins:
            for n in w['nodes'].values():
                if n['line']:
                    n['line'] += base - 1
    vmap, na, nb = map_nodes(wins, fr)
    t = ss.tables(tp.BIN)
    o2r = pair_streams(ent, fo, fr)
    r2o = {r: o for o, r in o2r.items()}
    regdiffs = {}
    for c in sch:                       # the cluster's own pairs (moved instructions)
        mo, regdiff = match_or(c['O'], c['R'])
        regdiffs[c['n']] = (mo, regdiff)
        if mo is not None:
            for k, j in enumerate(mo):
                r2o[c['R'][j][0]] = c['O'][k][0]
    node_va = {}
    for va, ref in vmap.items():
        node_va[ref] = va
    o_leaders = set(fo.leaders)
    o_pos = {i.va: k for k, i in enumerate(fo.ins)}
    for c in sch:
        O, R = c['O'], c['R']
        num = c['n'] + 1
        hint = any(p[0] == 'call' or p[0].startswith('j') or p[0].startswith('ret') for _, p in O + R)
        mo, regdiff = regdiffs[c['n']]
        if mo is None:
            res.append((num, 'CROSS-BARRIER?' if hint else 'UNMAPPED',
                        'orig / ours instructions do not pair one to one' +
                        (' (a call / jump is among the moved instructions: text heuristic only)' if hint else '')))
            continue
        # a barrier between the original's positions of the moved instructions?
        ks = sorted(o_pos[va] for va, _ in O if va in o_pos)
        if ks:
            span = fo.ins[ks[0]:ks[-1] + 1]
            if any(i.mn == 'call' or i.mn.startswith('j') or i.mn.startswith('ret') for i in span[:-1]) or \
                    any(i.va in o_leaders for i in span[1:]):
                hint = True
        refs = [vmap.get(va) for va, _ in R]
        if any(r is None for r in refs):
            res.append((num, 'CROSS-BARRIER?' if hint else 'UNMAPPED',
                        '%d of %d instruction(s) not found among the scheduler nodes' % (
                            sum(1 for r in refs if r is None), len(refs)) +
                        (' (a call / jump / label lies between the moved instructions in the listing: text heuristic only)'
                         if hint else '')))
            continue
        wset = sorted(set(r[0] for r in refs))
        if len(wset) == 2 and wset[1] == wset[0] + 1 and len(wins[wset[0]]['picks']) >= 81 and \
                wins[wset[0]]['fn'] == wins[wset[1]]['fn'] and \
                not wins[wset[0]]['nodes'][wins[wset[0]]['picks'][-1]]['f3a'] & 8:
            res.append((num, 'WINDOW-SPLIT', 'the moved instructions straddle the cut after the 81st entry of our window %d '
                                             '(no label / jump there): the original\'s cut falls elsewhere, so the block has an '
                                             'entry more or fewer before it' % wset[0]))
            continue
        if len(set(r[0] for r in refs)) > 1:
            res.append((num, 'CROSS-BARRIER', 'the moved instructions sit in different scheduler windows of ours (label / jump between)'))
            continue
        wi = refs[0][0]
        w = wins[wi]
        cl_nodes = [r[1] for r in refs]
        final = w['picks']
        # complete the pairing inside the window by instruction text (same multiset: reccmp's aligner leaves moved
        # instructions unpaired outside the cluster's own lines)
        r_ins = {i.va: i for i in fr.ins}
        wva = [node_va.get((wi, p)) for p in final]
        part = [r2o[v] for v in wva if v is not None and v in r2o and r2o[v] in o_pos]
        if part:
            lo, hi = o_pos[min(part)], o_pos[max(part)]
            used = set(r2o.values())
            free = [i for i in fo.ins[max(0, lo - 8):hi + 9] if i.va not in used]
            for v in wva:
                if v is None or v in r2o or v not in r_ins:
                    continue
                me = r_ins[v]
                for i in free:
                    if i.mn == me.mn and i.ops == me.ops:
                        r2o[v] = i.va
                        free.remove(i)
                        break
        # the original's order of our window: sort our nodes by their partner's address in the original
        keyed, dirty = [], 0
        last = -1
        for p in final:
            va = node_va.get((wi, p))
            o = r2o.get(va) if va is not None else None
            if o is None:
                if w['nodes'][p]['op'] not in PSEUDO:
                    dirty += 1
                    if verbose:
                        me = r_ins.get(va)
                        print('   unpartnered: `%s` = %s' % (ntext(w['nodes'][p]), 'not in our listing' if me is None else
                                                             '0x%x %s %s' % (va, me.mn, me.ops)))
                keyed.append((last, 1, len(keyed), p))        # stays right behind its predecessor
            else:
                last = o
                keyed.append((o, 0, len(keyed), p))
        # unpartnered nodes follow the node they followed in ours
        order_o = []
        anchored = {}
        prev = None
        for (o, un, k, p) in keyed:
            if un:
                anchored.setdefault(prev, []).append(p)
            else:
                prev = p
        for (o, un, k, p) in sorted([x for x in keyed if not x[1]]):
            order_o.append(p)
            order_o += anchored.get(p, [])
        target = anchored.get(None, []) + order_o
        # position check: does any instruction change side of a barrier node (call, jump, block end)?
        def sides(seq):
            out, nb = {}, 0
            for p in seq:
                if w['nodes'][p]['f3a'] & 8:
                    nb += 1
                else:
                    out[p] = nb
            return out
        sf, st = sides(final), sides(target)
        crossed = [p for p in final if p in sf and sf[p] != st.get(p)]
        if crossed:
            n0 = w['nodes'][crossed[0]]
            res.append((num, 'CROSS-BARRIER', 'window %d: %d instruction(s) are on the other side of a call / jump than in the '
                                              'original, first `%s` (source line %d): IL order, the scheduler never crosses it' % (
                                                  wi, len(crossed), ntext(n0), n0['line'])))
            continue
        if target == final:
            if hint:
                res.append((num, 'CROSS-BARRIER?', 'window %d: our order inside the window equals the original\'s; a call / jump / '
                                                   'label lies between the moved instructions in the listing (text heuristic only)' % wi))
                continue
            res.append((num, 'ARTEFACT', 'window %d: the original has our order inside the scheduler window (the moved '
                                         'instructions only moved relative to another window, or an aligner artefact)' % wi))
            continue
        if regdiff:
            # what-if: the ORIGINAL's registers on our nodes (every paired instruction of this window whose text differs)
            RW.clear()
            tmp = {}
            for c2 in clusters:
                prs = []
                if c2['cls'] == 'SCHEDULING':
                    mo2, _ = regdiffs.get(c2['n'], (None, False))
                    if mo2 is not None:
                        prs = [(c2['O'][k], c2['R'][j]) for k, j in enumerate(mo2)]
                elif c2['cls'] == 'REGISTER' and len(c2['O']) == len(c2['R']):
                    prs = [(o, r) for o, r in zip(c2['O'], c2['R']) if o[1][0] == r[1][0]]
                for (ova, (omn, oops)), (rva, (rmn, rops)) in prs:
                    ref = vmap.get(rva)
                    if ref and ref[0] == wi and oops != rops:
                        tmp[ref[1]] = text_rw(w['nodes'][ref[1]], omn, oops)
            RW.update(tmp)
            pre = sorted(final, key=lambda p: w['nodes'][p]['order'])
            moved = [p for p in final if p in cl_nodes]
            if try_order(w, pre, t) == target:
                verdict, text = 'REGISTER', ('with the original\'s registers on our instructions the replay gives the original\'s '
                                             'order: a pure allocation knock-on (settle the registers, tools/regprio.py)')
            else:
                r = statement_moves(w, target, moved, t)
                if r:
                    verdict, text = 'REGISTER+PRE-ORDER', ('with the original\'s registers AND ' + r +
                                                           ' the replay gives the original\'s order')
                elif try_order(w, target, t) == target:
                    verdict, text = 'REGISTER+PRE-ORDER', ('with the original\'s registers the original\'s order is a stable '
                                                           'statement order (several statements differ)')
                else:
                    verdict, text = 'REGISTER', ('the moved instructions use other registers than the original\'s; replay with '
                                                 'the original\'s registers does not settle it (allocation first)')
            RW.clear()
            res.append((num, verdict, 'window %d: ' % wi + text))
            continue
        moved = [p for p in final if p in cl_nodes]
        verdict, text = explain(w, target, moved, t, verbose)
        if verdict == 'UNEXPLAINED' and wi > 0 and len(wins[wi - 1]['picks']) >= 81 and wins[wi - 1]['fn'] == w['fn'] and                 not wins[wi - 1]['nodes'][wins[wi - 1]['picks'][-1]]['f3a'] & 8:
            pre_ = sorted(final, key=lambda p: w['nodes'][p]['order'])
            if any(p in moved for p in pre_[:3]):
                verdict, text = 'WINDOW-SPLIT', ('this window continues our full 81-entry window %d and the first entries after '
                                                 'the cut are among the moved instructions (`%s`, line %d): the cut of the original '
                                                 'falls elsewhere' % (wi - 1, ntext(w['nodes'][pre_[0]]), w['nodes'][pre_[0]]['line']))
        if verdict == 'UNEXPLAINED' and dirty:
            verdict, text = 'KNOCK-ON', '%d instruction(s) of this window have no partner in the original (another difference in the same window); ' % dirty + text
        res.append((num, verdict, 'window %d: ' % wi + text))
        if verbose:
            pre = sorted(final, key=lambda p: w['nodes'][p]['order'])
            tp_ = {p: k for k, p in enumerate(target)}
            print('   #%d window %d (pre-schedule order; fin = ours, orig = original\'s position):' % (num, wi))
            for k, p in enumerate(pre):
                n = w['nodes'][p]
                print('     %2d fin %2d orig %2d  h%-2d %s line %-4d %s%s' % (
                    k, final.index(p), tp_[p], n['height'], 'L' if n['f3a'] & 1 else ' ', n['line'], ntext(n),
                    '   <<' if p in cl_nodes else ''))
    return res


def selftest():
    """1. the replay is exact on whole units (schedlog.selftest). 2. PREDICTION: for every probe pair in
    tools/schedprobe.cpp the what-if `statements in the order of _b` applied to the log of _a must give _b's real
    issue order (pairs whose two builds use other registers are reported as not comparable)."""
    rc = sl.selftest()
    t = ss.tables(tp.BIN)
    wins = sl.measure(os.path.join(HERE, 'schedprobe.cpp'), None)['wins']
    byfn = {}
    for w in wins:
        m = re.search(r'\?(x\d+_[ab])@', w['fn'])
        if m:
            byfn.setdefault(m.group(1), []).append(w)
    ok = n = skipped = 0
    for name in sorted(byfn):
        if not name.endswith('_a') or name[:-1] + 'b' not in byfn:
            continue
        wa, wb = byfn[name][0], byfn[name[:-1] + 'b'][0]

        def texts(w):
            return {p: re.sub(r'\b(eax|ecx|edx|ebx|esi|edi|ebp)\b', 'R', sl.node_text(w['nodes'][p])) for p in w['picks']}
        ta, tb = texts(wa), texts(wb)
        if sorted(ta.values()) != sorted(tb.values()):
            skipped += 1
            print('selftest %s: not comparable (the two builds differ in instructions)' % name[:-2])
            continue
        pool = {}
        for p in sorted(wa['picks'], key=lambda q: wa['nodes'][q]['order']):
            pool.setdefault(ta[p], []).append(p)
        b2a = {}
        for p in sorted(wb['picks'], key=lambda q: wb['nodes'][q]['order']):
            b2a[p] = pool[tb[p]].pop(0)
        RW.clear()
        tmp = {pa: reg_rw(wb['nodes'][pb]) for pb, pa in b2a.items()}       # _b's registers on _a's nodes
        RW.update(tmp)
        seq = [b2a[p] for p in sorted(wb['picks'], key=lambda q: wb['nodes'][q]['order'])]
        real = [b2a[p] for p in wb['picks']]
        pred = try_order(wa, seq, t)
        RW.clear()
        n += 1
        good = pred == real
        ok += good
        same = real == wa['picks']
        print('selftest %s: %s%s' % (name[:-2], 'predicted' if good else 'MISSED',
                                     ' (order unchanged by the move)' if same else ''))
    print('selftest: what-if statement order predicted the other build in %d/%d probe pairs (%d not comparable)' % (ok, n, skipped))
    # 3. dep_search_any RECOVERY: drop one real register-anti / memory edge f -> to of a probe window whose removal
    # changes the replayed order; from that edge-less window the any-node search must find an edge that restores it.
    rec = tried = 0
    for name in sorted(byfn):
        w = byfn[name][0]
        if ss.replay(w, t) != w['picks']:
            continue
        for e in w['edges']:
            if (e[2] & 0x80001) or e[0] not in w['nodes'] or e[1] not in w['nodes']:
                continue
            w2 = reprio(w, drop=[(e[0], e[1])])
            got = ss.replay(w2, t)
            if got == w['picks'] or sorted(got) != sorted(w['picks']):
                continue
            w2['picks'] = got
            tried += 1
            r = dep_search_any(w2, w['picks'], got, t, budget=20.0)
            fine = bool(r) and ss.replay(reprio(w2, drop=r[0], add=r[1]), t) == w['picks']
            rec += fine
            if not fine:
                print('selftest edge recovery %s: MISSED %s -> %s' % (name, ntext(w['nodes'][e[0]]), ntext(w['nodes'][e[1]])))
            break                                   # one edge per probe function
        if tried >= 12:
            break
    print('selftest: dep_search_any recovered a dropped dependence in %d/%d probe windows' % (rec, tried))
    good = rc == 0 and n > 0 and ok == n and tried > 0 and rec == tried
    print('schedwhy selftest: %s' % ('PASS' if good else 'FAIL'))
    return 0 if good else 1


LEVER = {
    'CROSS-BARRIER': 'not the scheduler: IL order. Statement order / named local before the call or branch (S1-S4, C1, Q7)',
    'CROSS-BARRIER?': 'probably IL order across a call / branch (Q7), not confirmed on the scheduler nodes',
    'REGISTER': 'allocation knock-on (Q5, Q8): tools/regprio.py first',
    'REGISTER+PRE-ORDER': 'statement order (S1, S2, Q9) AND the allocation',
    'PRE-ORDER': 'statement / expression order (S1, S2, Q9)',
    'ALIAS-OURS': 'we have a may-alias the original lacks: one base pointer, no reference / helper pointer (Q6, Q10)',
    'FALSE-DEP-OURS': 'register reuse in ours (Q5)',
    'ALIAS-ORIG': 'the original has a dependence we lack: second pointer / reference / inline helper `this` (Q6, S18, Q10)',
    'EDGE-ORIG': 'the original has ONE dependence between two nodes that ours lacks (any node kinds; the edge is named): '
                 'when the later end is an x87 instruction of a float expression, NAME the sub-expression before it as a '
                 'float local (`float s = a * 0.7f; f(s + b)`): the extra fp-pseudo entry is a non-load node that delays '
                 'the rest of the chain (0x408bf0, 0x500580 -> 100); else find what the two ends share (vc6_scheduling.md 9)',
    'KNOCK-ON': 'fix the earlier difference in the window first',
    'COPY-CHAIN-ORIG': 'struct copy straight from the call expression, `x = *call();`, not through a pointer local (Q24)',
    'COPY-CHAIN-OURS': 'ours chains a struct copy the original does not (Q24 reversed); naming the pointer is NOT proven',
    'WINDOW-SPLIT': 'the 81-entry window cut falls elsewhere (vc6_scheduling.md 8); no source lever found (UNVERIFIED)',
    'X87-ORDER': 'x87 evaluation order, upstream of the scheduler (operand order rules; notes/workers/cx10.md)',
    'UNEXPLAINED': 'no single-step hypothesis; read the window (tools/schedlog.py)',
    'UNMAPPED': 'read the window by hand (tools/schedlog.py)',
    'ARTEFACT': 'not a scheduling difference',
}


ACTIONABLE = ('COPY-CHAIN-ORIG', 'COPY-CHAIN-OURS', 'PRE-ORDER', 'ALIAS-ORIG', 'ALIAS-OURS', 'EDGE-ORIG', 'REGISTER+PRE-ORDER', 'FALSE-DEP-OURS', 'REGISTER',
              'CROSS-BARRIER', 'CROSS-BARRIER?', 'X87-ORDER', 'WINDOW-SPLIT', 'KNOCK-ON', 'UNEXPLAINED', 'UNMAPPED', 'ARTEFACT')


def batch(path, out=None):
    """Hint table for the whole scheduling class: one row per function (first SCHEDULING cluster, plus the others'
    verdicts), most actionable verdicts first. Needs a finished build of the tree the residue list describes."""
    import subprocess
    import time
    rows = []
    hdr = None
    for ln in open(path, encoding='utf-8', errors='replace'):
        f = ln.rstrip('\n').split('\t')
        if f and f[0] == 'address':
            hdr = f
            continue
        if hdr is None or len(f) < len(hdr) - 2:
            continue
        r = dict(zip(hdr, f))
        if 'scheduling' in r.get('sole_class', ''):
            rows.append(r)
    t0 = time.time()
    done = []
    for r in rows:
        addr = int(r['address'], 16)
        try:
            res = analyse(addr)
        except BaseException as e:      # keep the batch going (SystemExit from a failed compile too)
            res = [(0, 'FAILED', repr(e))]
        print('0x%x %s: %s' % (addr, r.get('name', ''), 'no entry' if res is None else
                              ', '.join(v for _, v, _ in res) or 'no SCHEDULING cluster'))
        sys.stdout.flush()
        done.append((r, res))
    rank = {v: k for k, v in enumerate(ACTIONABLE)}
    done.sort(key=lambda d: (rank.get(d[1][0][1], 99) if d[1] else 100, d[0]['address']))
    if out is None:
        shared = os.environ.get('LR2_SHARED') or os.path.dirname(HERE)
        out = os.path.join(shared, 'notes', 'schedhints.md')
    try:
        head = subprocess.run(['git', 'rev-parse', '--short', 'HEAD'], capture_output=True, text=True, cwd=HERE).stdout.strip()
    except Exception:
        head = '?'
    import collections
    tally = collections.Counter(d[1][0][1] for d in done if d[1])
    lines = ['# Scheduling-class hint table (tools/schedwhy.py --batch)', '',
             'Generated %s at %s from %s: %d functions, %.0f s. Regenerate: `python tools/schedwhy.py --batch '
             '<residue.tsv>` after a finished `tools/cmp.sh` of the tree the list describes.' % (
                 time.strftime('%Y-%m-%d'), head, os.path.basename(path), len(done), time.time() - t0),
             '', 'First scheduling cluster per function: ' + ', '.join('%s %d' % kv for kv in tally.most_common()),
             '', 'Read: the verdict is a MODEL hint (replay of c2\'s scheduler on our build). PRE-ORDER = a statement order '
             'change; ALIAS-ORIG = the original has a store/load dependence we lack (source form: by-pointer inline helper, '
             'sub-object operator, loop; Q1 Q2 Q6); ALIAS-OURS = we have a may-alias the original lacks. Confirm every hint '
             'with a compile; a model solution compiled to 100% in about 1 of 2 (sv1: order 2 of 4, ADD 7 of 8, DROP 0 of 2). '
             '`python tools/rule.py <ID>` for the rules. Rows with no cluster are skipped from the table.', '',
             '| address | function | score | verdict | hint |', '|---|---|---|---|---|']
    for r, res in done:
        if not res:
            continue
        num, v, text = res[0]
        text = re.sub(r'\s+', ' ', text).replace('|', '/')
        more = '' if len(res) == 1 else ' (+%d more cluster(s): %s)' % (len(res) - 1, ', '.join(x[1] for x in res[1:]))
        lines.append('| %s | %s | %s | %s | %s%s |' % (r['address'], r.get('name', '').replace('|', '/'),
                                                     r.get('score', ''), v, text[:600], more))
    open(out, 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
    print('# wrote %s (%d rows)' % (out, len(done)))
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--verbose', '-v', action='store_true', help='print the window of every explained cluster')
    ap.add_argument('--list', help='file with one address per line (first column): tally over all')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--batch', help='residue TSV (notes/scratch_keep/pr1/residue_now.tsv format: address, size, score, '
                                    'classes, sole_class, name, ...): analyse every row whose sole_class is instruction '
                                    'scheduling and write a hint table')
    ap.add_argument('--out', help='--batch output file (default notes/schedhints.md of the shared checkout)')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if a.batch:
        return batch(a.batch, a.out)
    if a.list:
        import collections
        tally = collections.Counter()
        first = collections.Counter()
        for ln in open(a.list):
            if not ln.strip():
                continue
            addr = int(ln.split()[0], 16)
            try:
                res = analyse(addr)
            except SystemExit as e:
                print('0x%x: failed (%s)' % (addr, e))
                continue
            except Exception as e:      # keep the batch going
                print('0x%x: failed (%r)' % (addr, e))
                continue
            if res is None:
                continue
            for k, (num, v, text) in enumerate(res):
                tally[v] += 1
                if k == 0:
                    first[v] += 1
                print('0x%x #%d %s: %s' % (addr, num, v, text[:300]))
            sys.stdout.flush()
        print('\nTALLY clusters: ' + ', '.join('%s %d' % kv for kv in tally.most_common()))
        print('TALLY first scheduling cluster per function: ' + ', '.join('%s %d' % kv for kv in first.most_common()))
        return 0
    if not a.addr:
        ap.error('address required')
    addr = int(a.addr, 0)
    res = analyse(addr, a.verbose)
    if res is None:
        print('0x%x: no function entry / not built' % addr)
        return 2
    if not res:
        print('0x%x: firstdiff reports no SCHEDULING cluster' % addr)
        return 0
    for num, v, text in res:
        print('#%d %s: %s' % (num, v, text))
        print('    lever: ' + LEVER.get(v, ''))
    return 0


if __name__ == '__main__':
    import rule
    rule.run_main(main, old_ids=False)
