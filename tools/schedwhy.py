#!/usr/bin/env python
"""schedwhy.py 0xADDR [--all] [--verbose] | --list FILE | --batch RESIDUE.tsv [--out F] | --selftest
(worker cmp11, 2026-11-17; exact scorer, all-pairs dependence what-if, multi-move search, --batch: worker sw1, 2026-11-21)

--windows (sch1, 2026-11-30): per function, every scheduling window that ends on c2's 81-entry count (not on a barrier)
is checked against the original: WINDOW-CUT lines give the discordant pairs at our cut, the cut shifts the original's
order allows, and the cut-shift replay (CUT-OK = our cut already reproduces both windows; CUT-SHIFT = shift k reproduces
them; |k| > 1 is optimistic: real added entries also change heights). WINDOW-CHAIN lines join consecutive full windows of
one block and turn the shifts into per-window `ADD n` / `REMOVE n` no-code entries (vc6_scheduling 8.4 / 8.5).
Works with --list. Sweep of the 160 sched-order rows: lr2-wt/_ilout/sch1/windows/.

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
  ALIAS-ORIG      adding a dependence between two of our independent instructions gives the original's order and BOTH
                  ends are memory operands: the original had a may-alias that we lack. Lever: Q6 the other way (second
                  pointer, reference, inline helper `this`), S18.
  REG-DEP-ORIG    (sva4) the same added dependence reproduces the order but the two ends are NOT both memory: a
                  register / stack-pointer ordering (IV update, esp/ebp adjustment, frame), not a may-alias. Lever:
                  STACK-SLOT / the frame or induction-variable order, never the alias levers.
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
  PSEUDO-ORIG / PSEUDO-OURS  (deep5-b) one fp-pseudo entry (0x162: no code, own issue cycle, no reads-memory term)
                  more between an x87 producer and its consumer (or two more), / one fewer, reproduces the original:
                  name / un-name that float value (`float a = m + c; m = a;` 0x470190 -> 100). Tried before EDGE-ORIG's
                  verdict too (the edge is often this symptom).
  CUT-SHIFT       (deep5-b) re-cutting two consecutive windows of one block -8..+8 entries (and -1 / +1 with a pseudo
                  entry added / removed in the first) reproduces both; WINDOW-SPLIT then prints the nearest cut.
  OPERAND-ORDER   (deep5-b) a run of 1..6 entries of one source line moved inside that line, or two adjacent equal-height
                  entries swapped. Note: commutative operand order is canonicalised by the front end (probes), so the
                  run is usually inline-helper statements / temporaries sharing the call's line.
                  UNEXPLAINED also gets a height / latency +-1 hint per node. --also runs these on PRE-ORDER rows.
  (deep6-b)       before any verdict the original's order is repaired for frame slots: [esp+N] partners paired by text
                  across an argument push are given back in pre-order (0x482de0: 6 phantom violated edges were this);
                  the edge searches compare CODE order only (no-code entries' places in the original are guesses).
  CTOR-ALIAS-ORIG (un1) an EDGE-ORIG whose edge is store -> store (latency 0) inside one inlined constructor line:
                  the original's member stores share alias index 3; lever = first member in a base with its own
                  constructor taking the value (sCorkQuadHead form; 0x473b80 -> 100). Check SCHEDLOG_ALIAS=1 shows #3.
  PARTS           (un1) UNEXPLAINED windows whose mismatched runs are each reproduced by a different single height /
                  latency what-if (0x4a2e20: two latency-0 edges into the call and the jcc).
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
import lr2paths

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
    # (scb1) epilogues (add esp / mov esp,ebp right before a ret, and the ret; the pops ARE nodes) are emitted after scheduling and
    # are never nodes; with several returns they broke the alignment of the blocks between them (0x457dd0)
    ins = list(fr.ins)
    epi = set()
    for k, i in enumerate(ins):
        if i.mn.startswith('ret'):
            epi.add(k)
            j = k - 1
            while j >= 0 and ((ins[j].mn == 'add' and ins[j].ops.startswith('esp,')) or
                              (ins[j].mn == 'mov' and ins[j].ops.replace(' ', '') == 'esp,ebp')):
                epi.add(j)
                j -= 1

    class _FR(object):
        pass
    fr2 = _FR()
    fr2.ins = [i for k, i in enumerate(ins) if k not in epi]
    fr2.ebp = fr.ebp
    fr = fr2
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


_SYMRE = re.compile(r'\[sym\d+\]')


def repair_slots(w, target):
    """deep6-b: the original's order of a window comes from pairing listings by TEXT; frame slots addressed through esp
    shift by 4 per push, so after an argument push the original's `fstp [esp+0x20]` pairs with OUR `fstp [esp+0x20]`
    although it is our `[esp+0x1c]` (0x482de0: three Vector-copy stores re-paired, six phantom violated edges). Nodes
    whose text differs only in the frame symbol are interchangeable partners: when one of them is in a violated
    register edge, give the group's target positions back in our pre-schedule order. Accepted only when the number of
    violated non-pseudo edges drops. -> (target, number of groups repaired)."""
    nodes = w['nodes']

    def nviol(tg):
        tp = {p: k for k, p in enumerate(tg)}
        return [e for e in w['edges'] if e[0] in tp and e[1] in tp and tp[e[1]] < tp[e[0]] and
                nodes[e[0]]['op'] not in PSEUDO and nodes[e[1]]['op'] not in PSEUDO]
    v0 = nviol(target)
    if not v0:
        return target, 0
    bad = set()
    for e in v0:
        if e[2] & 7:
            bad.update((e[0], e[1]))
    groups = {}
    for p in target:
        n = nodes[p]
        if n['op'] in PSEUDO:
            continue
        txt = ntext(n)
        if _SYMRE.search(txt):
            groups.setdefault(_SYMRE.sub('[sym]', txt), []).append(p)
    tg = list(target)
    fixed = 0
    for key, ps in groups.items():
        if len(ps) < 2 or not any(p in bad for p in ps):
            continue
        pos = sorted(tg.index(p) for p in ps)
        for k, p in zip(pos, sorted(ps, key=lambda q: nodes[q]['order'])):
            tg[k] = p
        fixed += 1
    if not (fixed and len(nviol(tg)) < len(v0)):
        return target, 0
    # no-code entries (fp-pseudo) have no partner: put each one right behind its last predecessor again
    preds = {}
    for e in w['edges']:
        preds.setdefault(e[1], []).append(e[0])
    for p in sorted([q for q in tg if nodes[q]['op'] in PSEUDO], key=lambda q: nodes[q]['order']):
        pr = [q for q in preds.get(p, []) if q in tg and q != p]
        if not pr:
            continue
        tg.remove(p)
        tg.insert(max(tg.index(q) for q in pr) + 1, p)
    return tg, fixed


DEADLINE = [None]   # (scb1) --deadline: wall-clock end of every time-budgeted search (default 110 s after start)
CUT = [0]           # searches the deadline cut short
DEADLINE_S = [110.0]  # (sr1) the --deadline value; analyse() restarts the clock per FUNCTION. It used to be set once
                      # in main(), so in --list / --batch every function after the first 110 s had ALL its searches cut
                      # at once (UNEXPLAINED artefacts), and a 25 s outer timeout per row (fb2) killed rows that need
                      # 30-100 s: that was the "hang" (sr1, 2026-12-06).


def _over(t0, budget):
    import time
    now = time.time()
    if DEADLINE[0] is not None and now > DEADLINE[0]:
        CUT[0] += 1
        return True
    return now - t0 > budget


def ncopy(nodes):
    """(scb1) per-node shallow copy: every what-if only rebinds a node's scalar fields (pri / height / order / _slot),
    never mutates a nested list, so copy.deepcopy (65% of the run time, 0x42d270 202 s) is not needed."""
    return {p: dict(n) for p, n in nodes.items()}


def reprio(w, drop=(), add=()):
    """Recompute heights / priorities after an edge change (priority = flags part + height << 13). Returns a patched
    copy of the window."""
    import copy
    w2 = dict(w)
    w2['nodes'] = ncopy(w['nodes'])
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
    after = {p: h(p) for p in w2['nodes']}
    ck = w.setdefault('_h0', {})         # (scb1) base heights depend only on w's edge list: computed once per window
    hit = ck.get(id(w['edges']))
    if hit is not None and hit[0] is w['edges']:
        before = hit[1]
    else:
        succ0 = {}
        for (f, t, fl, lat, f16) in w['edges']:
            succ0.setdefault(f, []).append((t, lat))
        succ = succ0
        memo.clear()
        before = {p: h(p) for p in w2['nodes']}
        ck[id(w['edges'])] = (w['edges'], before)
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


LOOSE_X87 = [False]
FLIPMEM = [True, False]   # [0]: moves may reverse may-alias memory pairs (c2 builds the reverse edge; default since
                          # oa1, --noflipmem turns it off); [1]: set when a try did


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
    if LOOSE_X87[0]:     # operand-order what-if: x87 stack values are renamed by the evaluation order, not changed
        before = {k: v for k, v in before.items() if k[1] not in ('r31', 'r32')}
        after = {k: v for k, v in after.items() if k[1] not in ('r31', 'r32')}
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
                add(lastdef[r], p, 1, nodes[lastdef[r]]['lat'] if LOOSE_X87[0] and r in ('r31', 'r32') else 1)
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
    w3['nodes'] = ncopy(w['nodes'])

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


def flip_mem(w, seq):
    """deep13 / oa1: c2 builds memory edges in PRE-SCHEDULE order, so a may-alias pair whose two ends change places
    simply gets the REVERSE edge (kind from the two ends' roles: store -> load 0x20, load -> store 0x40, store -> store
    0x80; latency 0), heights recomputed. Measured on IL-edit pairs (tools/ilsched.py): the replay is c2's order.
    Returns w itself when no pure memory edge is inverted. Sets FLIPMEM[1] when it flipped one (the source move is
    then legal only when the two accesses never overlap: verdict PRE-ORDER-ALIAS)."""
    pos = {p: k for k, p in enumerate(seq)}
    nodes = w['nodes']
    out = []
    flipped = 0
    for (f, to, fl, lat, f16) in w['edges']:
        if fl & 0xe0 and not fl & ~0xe0 & 0xffffff and f in pos and to in pos and pos[f] > pos[to]:
            wf, wt = nodes[to]['f3a'] & 2, nodes[f]['f3a'] & 2
            k = 0x80 if wf and wt else 0x20 if wf else 0x40
            out.append((to, f, k, 0, f16))
            flipped += 1
        else:
            out.append((f, to, fl, lat, f16))
    if not flipped:
        return w
    import copy
    w2 = dict(w)
    r = rebuilt(w['nodes'], w['edges'], ncopy(nodes), out, list(seq))
    w2.update(nodes=r['nodes'], edges=r['edges'])
    FLIPMEM[1] = True
    return w2


def try_order(w, seq, t):
    """Issue order the scheduler would give for the pre-schedule order `seq`. Exact scorer (worker sv1 finding, folded
    in by sw1): a move that inverts no logged edge keeps every dependence and priority, so the plain replay is exact
    (sv1: 0 mismatches in 58 windows; the rebuilt-edges path below mismatched our own build on 29 of 62). The
    rebuilt-edge what-if (approximate) only runs when an edge is inverted or a register what-if (RW) is active."""
    if FLIPMEM[0] and not RW and set(w['picks']) == set(seq):
        w = flip_mem(w, seq)              # may-alias pair swapped: c2 builds the reverse edge (oa1, deep13's model)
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
                if same_code(ss.replay(w2, t), target, w['nodes']):
                    return drops, adds
                if k == 0:
                    break
            if _over(t0, budget):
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
            if same_code(ss.replay(reprio(w, drop=drops, add=[(y, x, lat)]), t), target, nodes):
                ALTS.append((y, x, lat))
                first = first or (drops, [(y, x, lat)])
                break
        if _over(t0, budget):
            break
    if first:
        return first
    for combo in itertools.combinations(swapped[:60], 2):
        for lat in (0, 1, 2):
            adds = [(y, x, lat) for (y, x) in combo]
            if same_code(ss.replay(reprio(w, drop=drops, add=adds), t), target, nodes):
                return drops, adds
        if _over(t0, 2 * budget):
            return None
    return None


def ctor_alias(w):
    """(un1) EDGE-ORIG refinement: one of the single added edges (ALTS) is a latency-0 store -> store edge between two
    stores of the SAME source line (an inlined constructor's init list: c2 gives the whole expansion the line of the
    constructor). The original's two member stores share an alias index (index 3, the default class); ours are field
    triples on one base (`SCHEDLOG_ALIAS=1 schedlog.py`: `[edi]#21` / `[esi-8]#20`). -> text or None."""
    nodes = w['nodes']
    for f, to, lat in ALTS:
        a, b = nodes[f], nodes[to]
        if lat == 0 and a['line'] and a['line'] == b['line'] and mem_role(a) == 'store' and mem_role(b) == 'store':
            return ('the original has a may-alias edge between two stores of one inlined constructor (line %d): `%s` -> '
                    '`%s`; ours are independent field accesses. The original wrote the first through a second `this`: '
                    'put that member in a base with its own constructor taking the value (`sHead(int t) : m_a(t) {}`, '
                    '`sQuad() : sHead(2), m_b(0) {}`; 0x473b80 -> 100, corkscrew.h sCorkQuadHead). Check with '
                    '`SCHEDLOG_ALIAS=1 schedlog.py`: both stores must show #3. Does NOT work everywhere (0x4b30c0 sprite '
                    'material: base / parameterised base / member class all keep the field triples #42/#41)' % (
                        a['line'], ntext(a), ntext(b)))
    return None


def parts_search(w, target, t):
    """(un1) UNEXPLAINED refinement: split the mismatched positions into runs and explain each run by its own single
    what-if (height +-1..3 on one node, latency +-1 on one edge). Several independent causes in one window (0x4a2e20:
    `mov ecx,edi -> call` and `cmp -> jcc` each want latency 0) defeat every single-step search. -> text or None."""
    nodes = w['nodes']
    real = lambda seq: [p for p in seq if nodes[p]['op'] not in PSEUDO]
    tg = real(target)
    ours = real(ss.replay(w, t))
    if len(tg) != len(ours):
        return None
    bad = [k for k in range(len(tg)) if tg[k] != ours[k]]
    if not bad:
        return None
    runs, cur = [], [bad[0]]
    for k in bad[1:]:
        if k - cur[-1] <= 2:
            cur.append(k)
        else:
            runs.append(cur)
            cur = [k]
    runs.append(cur)
    if len(runs) < 2:
        return None
    pre = sorted(w['picks'], key=lambda p: nodes[p]['order'])
    cands = []
    for p in pre:
        if nodes[p]['op'] in PSEUDO:
            continue
        for d in (1, -1, 2, -2, 3, -3):
            w2 = dict(w)
            w2['nodes'] = ncopy(nodes)
            w2['nodes'][p]['pri'] += d << 13
            cands.append(('height %+d on `%s`' % (d, ntext(nodes[p])), w2))
    for e in w['edges']:
        if e[0] in nodes and e[1] in nodes:
            for d in (-1, 1):
                if e[3] + d >= 0:
                    edges = [(x[0], x[1], x[2], x[3] + d, x[4]) if x is e else x for x in w['edges']]
                    cands.append(('latency %+d on `%s` -> `%s`' % (d, ntext(nodes[e[0]]), ntext(nodes[e[1]])),
                                  rebuilt(nodes, w['edges'], ncopy(nodes), edges, pre)))
    outs = [(name, real(ss.replay(w2, t))) for name, w2 in cands]
    found, exact = [], True
    for run in runs:
        best = (0, None)
        for name, o in outs:
            if len(o) != len(tg) or any(o[k] != tg[k] for k in range(len(tg)) if k not in bad):
                continue
            n = sum(o[k] == tg[k] for k in run)
            if n > best[0]:
                best = (n, name)
        if not best[1]:
            return None
        exact = exact and best[0] == len(run)
        found.append('positions %d-%d: %s (fixes %d of %d)' % (run[0], run[-1], best[1], best[0], len(run)))
    if not exact:
        return 'HINT', 'per-run best single what-ifs: ' + '; '.join(found)
    return ('%d independent differences in one window, each reproduced by its own single what-if (apply together; '
            'latency changes into a call / jcc mean the producer in the original is another opcode or reaches the consumer '
            'differently): ' % len(runs)) + '; '.join(found)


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
    # (sx1) a 12-byte copy may carry the mark on its first load only (0x401cb0: x -> y chained, z free; 0x470190 first
    # two): also try each group's chain PREFIXES (first k edges) alone
    tries += [[(key, es[:k])] for key, es in cands for k in range(1, len(es))]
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


# ------------------------------------------------------------------------------------------------------------------
# deep5-b what-ifs (2026-11-23): an fp-pseudo entry more / fewer, the window cut elsewhere, operand order inside one
# statement, and a height / latency hint. All compare the CODE order only (no-code entries 0x162 / 0x8 / 0x1ae are
# left out on both sides: their place in the target is a guess, see analyse()).

SPAN_VERDICTS = ('UNEXPLAINED', 'KNOCK-ON', 'PARTS', 'EDGE-ORIG', 'ALIAS-ORIG', 'CTOR-ALIAS-ORIG', 'X87-ORDER')
INVERT = [False]  # (sch2) --invert: append schedinv's inverse-replay conflict list to every in-window verdict
ALSO = [False]   # --also: on PRE-ORDER verdicts, also report the pseudo / operand-order / height what-ifs
FIRST = [False]  # --first: only the first SCHEDULING cluster of a function
WINREP = [False]  # --windows: per full-window cut report (sch1)
MIXED = [False]   # --mixed (scc1): also analyse SPILL / REGISTER / STACK-SLOT clusters that are mostly a reorder


MIXED_CLS = ('SPILL/EXTRA-INSTR', 'REGISTER', 'STACK-SLOT', 'unclassified', 'CONSTANT/NAMING', 'SCHEDULING')


def mixed_share(O, R):
    import collections
    O = [fd.relax(p) for _, p in O]
    R = [fd.relax(p) for _, p in R]
    if len(O) < 2 or len(R) < 2:
        return 0.0
    common = sum((collections.Counter(O) & collections.Counter(R)).values())
    return common / float(max(len(O), len(R))) if common >= 2 else 0.0


def mixed_clusters(clusters):
    """scc1 --mixed: runs of neighbouring clusters (same block or the next one, all of the classes in MIXED_CLS, at
    least one not SCHEDULING) whose orig / ours instructions are >= 70% one multiset (up to register / stack-slot
    names): an order residue that a register / slot difference, or reccmp pairing a moved line with the wrong partner,
    split into SPILL / REGISTER / CONSTANT clusters that firstdiff does not call SCHEDULING. Returns the SCHEDULING
    clusters plus one merged cluster per such run (cls 'SCHEDULING', detail 'mixed')."""
    out, i = [], 0
    while i < len(clusters):
        c = clusters[i]
        best = None
        if c['cls'] in MIXED_CLS:
            for k in range(i, min(i + 10, len(clusters))):
                w = clusters[i:k + 1]
                if not (0 <= w[-1]['blk'] - c['blk'] <= 1) or w[-1]['cls'] not in MIXED_CLS or \
                        any(p[0] == 'call' or p[0].startswith('j') or p[0].startswith('ret')
                            for _, p in w[-1]['O'] + w[-1]['R']):
                    break
                if all(x['cls'] == 'SCHEDULING' for x in w):
                    continue
                O = [x for y in w for x in y['O']]
                R = [x for y in w for x in y['R']]
                if mixed_share(O, R) >= 0.7:
                    best = (k, O, R)
        if best:
            k, O, R = best
            # keep only the shared instructions (relaxed text), in each side's order: the unshared ones are the
            # register / spill difference itself; match_or then pairs the rest one to one
            import collections
            co = collections.Counter(fd.relax(p) for _, p in O) & collections.Counter(fd.relax(p) for _, p in R)

            def trim(L):
                left, out = dict(co), []
                for a, p in L:
                    x = fd.relax(p)
                    if left.get(x, 0) > 0:
                        left[x] -= 1
                        out.append((a, p))
                return out
            O, R = trim(O), trim(R)
            m = dict(c)
            m.update(O=O, R=R, cls='SCHEDULING', pairs=[pr for y in clusters[i:k + 1] for pr in y.get('pairs', [])],
                     groups=[g for y in clusters[i:k + 1] for g in y.get('groups', [])],
                     detail='mixed (scc1): clusters %s merged' % '+'.join(str(y['n'] + 1) for y in clusters[i:k + 1]))
            out.append(m)
            i = k + 1
            continue
        if c['cls'] == 'SCHEDULING':
            out.append(c)
        i += 1
    return out


def same_code(out, target, nodes):
    """True when the two orders agree on every node that emits code."""
    def f(s):
        return [p for p in s if p in nodes and nodes[p]['op'] not in PSEUDO]
    return out is not None and f(out) == f(target)


def _formula_heights(nodes, edges):
    succ = {}
    for e in edges:
        if e[0] in nodes and e[1] in nodes:
            succ.setdefault(e[0], []).append((e[1], e[3]))
    memo = {}

    def h(p):
        if p not in memo:
            memo[p] = 1
            memo[p] = max([h(x) + lat for x, lat in succ.get(p, ())] + [0]) + 1
        return memo[p]
    return {p: h(p) for p in nodes}


def rebuilt(old_nodes, old_edges, nodes, edges, order, before=None):
    """A window from patched nodes / edges: logged heights + (formula height after - before), priorities likewise; new
    nodes (absent from old_nodes) get the formula height on top of their successors' patched heights."""
    if before is None:
        before = _formula_heights(old_nodes, old_edges)
    after = _formula_heights(nodes, edges)
    for p, n in nodes.items():
        if p in old_nodes:
            d = after[p] - before[p]
            n['height'] = old_nodes[p]['height'] + d
            n['pri'] = old_nodes[p]['pri'] + (d << 13)
    succ = {}
    for e in edges:
        if e[0] in nodes and e[1] in nodes:
            succ.setdefault(e[0], []).append((e[1], e[3]))
    for p in sorted((p for p in nodes if p not in old_nodes), key=lambda q: -order.index(q)):
        n = nodes[p]
        n['height'] = max([nodes[x]['height'] + lat for x, lat in succ.get(p, ())] + [0]) + 1
        n['pri'] = (n['height'] << 13) + ((n['f3a'] & 1) << 16) + (((n['f3a'] >> 1) & 1 and n['fp']) << 16)
    for k, p in enumerate(order):
        nodes[p]['order'] = k
    return dict(nodes=nodes, edges=edges, picks=list(order), fn=None)


def _r31(o):
    return dict(kind=1, regs=[31], mem=None, alias=None, sym=None, imm=None, text='r31')


def x87_links(w):
    """(x, y, latency): y reads the x87 stack top that x writes (def-use edge), neither a pseudo entry."""
    nodes = w['nodes']
    out = []
    for (f, to, fl, lat, f16) in w['edges']:
        if not (fl & 1) or f not in nodes or to not in nodes:
            continue
        if nodes[f]['op'] in PSEUDO or nodes[to]['op'] in PSEUDO:
            continue
        if 'r31' in reg_rw(nodes[f])[1] and 'r31' in reg_rw(nodes[to])[0]:
            out.append((f, to, lat))
    return out


def insert_pseudo(w, x, y, after=None):
    """What-if: an fp-pseudo entry (opcode 0x162: no code, no reads-memory term, one issue cycle of its own) between x87
    producer x and its consumer y, placed right after `after` (default x) in the pre-schedule order. c2's own pseudo
    entries look exactly so (probe: x -> P at x's latency, P -> y at 0, x -> y keeps the use-def part)."""
    import copy
    nodes = ncopy(w['nodes'])
    P = max(nodes) + 1
    lat = w['nodes'][x]['lat']             # probe g4: x -> P carries x's own latency (an fstp consumer adds 1, P does not)
    edges = []
    for e in w['edges']:
        if e[0] == x and e[1] == y:
            if e[2] & ~1:
                edges.append((x, y, e[2] & ~1, 0, e[4]))
        else:
            edges.append(e)
    edges += [(x, P, 7, lat, 0), (P, y, 7, 0, 0)]
    nodes[P] = dict(ptr=P, instr=0, npred=0, outdeg=0, pri=0, cur=0, ready=0, height=0, order=0, lat=0, f39=0x40, f3a=0,
                    op=0x162, kind=nodes[y]['kind'], fp=True, line=nodes[y]['line'], cycle=0,
                    srcs=[_r31(0)], dsts=[_r31(0)])
    pre = sorted(w['picks'], key=lambda p: w['nodes'][p]['order'])
    pre.insert(pre.index(after if after is not None else x) + 1, P)
    w2 = rebuilt(w['nodes'], w['edges'], nodes, edges, pre)
    w2['fn'] = w.get('fn')
    return w2, P


def remove_pseudo(w, P):
    """What-if: the fp-pseudo entry P is not there (its x87 producer feeds the consumer directly)."""
    import copy
    nodes = ncopy(w['nodes'])
    ins = [e for e in w['edges'] if e[1] == P and e[2] & 1 and e[0] in nodes]
    outs = [e for e in w['edges'] if e[0] == P and e[2] & 1 and e[1] in nodes]
    edges = [e for e in w['edges'] if P not in (e[0], e[1])]
    have = {(e[0], e[1]): k for k, e in enumerate(edges)}
    for a in ins:
        for b in outs:
            # an x87 store consuming a real producer waits one cycle more (probe y1: fadd -> fstp 4, fadd -> P 3)
            lat = max(a[3] + b[3], nodes[a[0]]['lat'] + (1 if nodes[b[1]]['op'] in (0x62, 0x63) else 0))
            k = have.get((a[0], b[1]))
            if k is None:
                edges.append((a[0], b[1], 7, lat, 0))
            else:
                e = edges[k]
                edges[k] = (e[0], e[1], e[2] | 7, max(e[3], lat), e[4])
    del nodes[P]
    pre = [p for p in sorted(w['picks'], key=lambda q: w['nodes'][q]['order']) if p != P]
    old = {p: n for p, n in w['nodes'].items()}
    w2 = rebuilt(old, w['edges'], nodes, edges, pre)
    w2['fn'] = w.get('fn')
    return w2


def pseudo_search(w, target, t, budget=40.0):
    """-> (verdict, text) when one pseudo entry more (PSEUDO-ORIG) / fewer (PSEUDO-OURS), or two more, reproduces the
    original's code order."""
    import time
    nodes = w['nodes']
    t0 = time.time()
    links = x87_links(w)
    pre = sorted(w['picks'], key=lambda p: nodes[p]['order'])
    hits = []
    for (x, y, lat) in links:
        spots = [x] + ([pre[pre.index(y) - 1]] if pre.index(y) - 1 != pre.index(x) else [])
        for sp in spots:
            w2, P = insert_pseudo(w, x, y, sp)
            if same_code(ss.replay(w2, t), target, w2['nodes']):
                hits.append((x, y, sp))
                break
    if hits:
        x, y, sp = hits[0]
        return 'PSEUDO-ORIG', ('one fp-pseudo entry more between `%s` (line %d) and its x87 consumer `%s` (line %d)%s '
                               'reproduces the original\'s order: the original names the value `%s` produces (a float '
                               'local / inline accessor returning it, vc6_scheduling 8.4, 9) [%d insert position(s) do: %s]' % (
                                   ntext(nodes[x]), nodes[x]['line'], ntext(nodes[y]), nodes[y]['line'],
                                   '' if sp == x else ' (placed right before the consumer)', ntext(nodes[x]), len(hits),
                                   ', '.join('%d->%d' % (pre.index(a), pre.index(b)) for a, b, _ in hits[:12])))
    gone = []
    for P in [p for p in pre if nodes[p]['op'] == 0x162]:
        w2 = remove_pseudo(w, P)
        if same_code(ss.replay(w2, t), target, w2['nodes']):
            gone.append(P)
    if gone:
        P = gone[0]
        prv = [e[0] for e in w['edges'] if e[1] == P and e[2] & 1 and e[0] in nodes]
        return 'PSEUDO-OURS', ('without our fp-pseudo entry at pre-schedule index %d (after `%s`, line %d) the replay gives '
                               'the original\'s order: ours names a float value the original computes in place (remove '
                               'the float local / inline accessor) [%d entries do]' % (
                                   pre.index(P), ntext(nodes[prv[0]]) if prv else '?', nodes[P]['line'], len(gone)))
    if len(links) <= 40:
        import itertools
        for (a, b) in itertools.combinations(links, 2):
            w2, P = insert_pseudo(w, a[0], a[1])
            # the second link's ends are unchanged ptrs; its x -> y edge is still there
            w3, P2 = insert_pseudo(w2, b[0], b[1])
            if same_code(ss.replay(w3, t), target, w3['nodes']):
                return 'PSEUDO-ORIG', ('two fp-pseudo entries more, after `%s` (line %d) and after `%s` (line %d), reproduce '
                                       'the original\'s order (name both values as float locals)' % (
                                           ntext(nodes[a[0]]), nodes[a[0]]['line'], ntext(nodes[b[0]]), nodes[b[0]]['line']))
            if _over(t0, budget):
                break
    return None


def swap_search(w, target, t, budget=40.0):
    LOOSE_X87[0] = True
    try:
        return _swap_search(w, target, t, budget)
    finally:
        LOOSE_X87[0] = False


def _swap_search(w, target, t, budget=40.0):
    """Operand order inside one statement: move a run of 1..6 consecutive pre-schedule entries of ONE source line to
    another place inside that line's entries, and swap two adjacent entries of equal height (any lines). Exact replay
    when no edge is inverted, else the rebuilt-register-edge what-if (try_order). -> (verdict, text) or None."""
    import time
    nodes = w['nodes']
    pre = sorted(w['picks'], key=lambda p: nodes[p]['order'])
    t0 = time.time()
    spans = []
    k = 0
    while k < len(pre):
        j = k
        while j + 1 < len(pre) and nodes[pre[j + 1]]['line'] == nodes[pre[k]]['line']:
            j += 1
        if j > k and nodes[pre[k]]['line']:
            spans.append((k, j))
        k = j + 1
    for (a, b) in spans:
        for L in range(1, 7):
            for i in range(a, b + 2 - L):
                seg = pre[i:i + L]
                rest = pre[:i] + pre[i + L:]
                for ins in range(a, b + 2 - L):
                    if ins == i:
                        continue
                    seq = rest[:ins] + seg + rest[ins:]
                    if same_code(try_order(w, seq, t), target, nodes):
                        return 'OPERAND-ORDER', (
                            'inside source line %d: %s `%s`%s %s `%s` in the pre-schedule order reproduces the original\'s '
                            'order: the operands / sub-expressions of that statement are evaluated in another order in '
                            'the original' % (nodes[seg[0]]['line'], 'moving' if L == 1 else 'moving the %d entries from' % L,
                                              ntext(nodes[seg[0]]), '' if L == 1 else ' on', 'BEFORE' if ins < i else 'AFTER',
                                              ntext(nodes[rest[ins]]) if ins < i else ntext(nodes[rest[ins - 1]])))
                if _over(t0, budget):
                    return None
    for k in range(len(pre) - 1):
        a, b = pre[k], pre[k + 1]
        if nodes[a]['height'] != nodes[b]['height'] or nodes[a]['line'] == nodes[b]['line']:
            continue
        seq = pre[:k] + [b, a] + pre[k + 2:]
        if same_code(try_order(w, seq, t), target, nodes):
            return 'OPERAND-ORDER', ('swapping the adjacent equal-height entries `%s` (line %d) and `%s` (line %d) in the '
                                     'pre-schedule order reproduces the original\'s order (a tie broken by pre-schedule '
                                     'index; the two come from different statements: statement / evaluation order)' % (
                                         ntext(nodes[a]), nodes[a]['line'], ntext(nodes[b]), nodes[b]['line']))
    return None


def height_hints(w, target, t):
    """(d) hint only: which single node with height +-1 (priority), or with all its outgoing latencies +-1, gives the
    original's order. -> list of strings."""
    import copy
    nodes = w['nodes']
    pre = sorted(w['picks'], key=lambda p: nodes[p]['order'])
    out = []
    for p in pre:
        if nodes[p]['op'] in PSEUDO:
            continue
        for d in (1, -1):
            w2 = dict(w)
            w2['nodes'] = ncopy(nodes)
            w2['nodes'][p]['pri'] += d << 13
            if same_code(ss.replay(w2, t), target, nodes):
                out.append('height %+d on `%s` (pre %d, line %d)' % (d, ntext(nodes[p]), pre.index(p), nodes[p]['line']))
        for d in (1, -1):
            edges = [(e[0], e[1], e[2], max(0, e[3] + d), e[4]) if e[0] == p and e[1] in nodes else e for e in w['edges']]
            if edges == w['edges']:
                continue
            w2 = rebuilt(nodes, w['edges'], ncopy(nodes), edges, pre)
            if same_code(ss.replay(w2, t), target, nodes):
                out.append('latency %+d on the edges out of `%s` (pre %d, line %d)' % (
                    d, ntext(nodes[p]), pre.index(p), nodes[p]['line']))
    return out


def more_whatifs(w, target, t):
    """deep5-b what-ifs in order: fp-pseudo entry, operand order. -> (verdict, text) or None."""
    if same_code(w['picks'], target, w['nodes']):
        return 'ARTEFACT', ('the original\'s code order equals ours in this window; only the guessed place of a no-code '
                            'entry (fp-pseudo / flags-kill) differs')
    return pseudo_search(w, target, t) or swap_search(w, target, t)


# ---------------------------------------------------------------- window cut what-if (two consecutive windows)

def mem_sig(o):
    m = o['mem']
    if m[0] == 'ind':
        return ('i', o['alias'])
    return ('s', m[1])


def mem_table(wins, fn):
    """class pairs (signature of the earlier access, of the later, earlier writes?, later writes?) that c2 gave a memory
    edge in the logged windows of the function (no barrier between). Used for edges the cut what-if must invent."""
    pos = set()
    for w in wins:
        if w.get('fn') != fn:
            continue
        nodes = w['nodes']
        for (f, to, fl, lat, f16) in w['edges']:
            if f in nodes and to in nodes and fl & 0xe0:
                for a in nodes[f]['srcs'] + nodes[f]['dsts']:
                    for b in nodes[to]['srcs'] + nodes[to]['dsts']:
                        if a['mem'] and b['mem']:
                            pos.add((mem_sig(a), mem_sig(b)))
    return pos


def may_alias(a, b, table):
    sa, sb = mem_sig(a), mem_sig(b)
    if (sa, sb) in table or (sb, sa) in table:
        return True
    if sa[0] == 's' and sb[0] == 's':
        return sa[1] == sb[1]
    if sa[0] == 'i' and sb[0] == 'i':
        return sa[1] == sb[1] or 1 in (sa[1], sb[1])
    return True                                   # named symbol vs indirect: assume may alias


def uses_in_address(n, r):
    return any(o['mem'] and r in [node_reg(x) or 'r%d' % x for x in o['regs']] for o in n['srcs'] + n['dsts'])


def cross_edges(nodes, seq, group, table):
    """Register / memory / barrier edges between nodes of `seq` (one new window, in pre-schedule order) that came from
    different logged windows (group[p] = old window). Built the way FUN_107396f6 does (vc6_scheduling 2, 6, 9)."""
    out = {}

    def add(f, to, bit, lat):
        if group[f] == group[to] or f == to:
            return
        fl, l0 = out.get((f, to), (0, 0))
        out[(f, to)] = (fl | bit, max(l0, lat))
    lastdef, uses = {}, {}
    loads, stores = [], []
    for p in seq:
        n = nodes[p]
        rd, wr = reg_rw(n)
        for r in rd:
            if r in lastdef:
                d = lastdef[r]
                add(d, p, 1, nodes[d]['lat'] + (1 if uses_in_address(n, r) else 0))
            uses.setdefault(r, []).append(p)
        for r in wr:
            # an x87 store before the next x87 push: latency 1 (probe f1: fstp -> fld use-def+def-def at 1)
            x1 = lambda q: 1 if r == 'r31' and nodes[q]['op'] in (0x62, 0x63) else 0     # noqa: E731
            for u in uses.get(r, ()):
                add(u, p, 2, x1(u))
            if r in lastdef:
                add(lastdef[r], p, 4, x1(lastdef[r]))
            lastdef[r] = p
            uses[r] = []
        mr = [o for o in n['srcs'] if o['mem']]
        mw = [o for o in n['dsts'] if o['mem']]
        for o in mr:
            for (q, qo) in stores:
                if may_alias(qo, o, table):
                    add(q, p, 0x20, 0)
        for o in mw:
            for (q, qo) in stores:
                if may_alias(qo, o, table):
                    add(q, p, 0x80, 0)
            for (q, qo) in loads:
                if may_alias(qo, o, table):
                    add(q, p, 0x40, 0)
        loads += [(p, o) for o in mr]
        stores += [(p, o) for o in mw]
        if n['f3a'] & 8:
            lastdef, uses, loads, stores = {}, {}, [], []
    return [(f, to, fl, lat, 0) for (f, to), (fl, lat) in out.items()]


def cut_windows(wA, wB, k, table):
    """What-if: the cut between consecutive windows A and B of one block falls k entries later (k > 0: B's first k
    entries join A) or earlier (k < 0: A's last -k entries join B). -> (A', B')."""
    import copy
    preA = sorted(wA['picks'], key=lambda p: wA['nodes'][p]['order'])
    preB = sorted(wB['picks'], key=lambda p: wB['nodes'][p]['order'])
    S = preA + preB
    cut = len(preA) + k
    old = dict(wA['nodes'])
    old.update(wB['nodes'])
    group = {p: 0 for p in preA}
    group.update({p: 1 for p in preB})
    olde = wA['edges'] + wB['edges']
    before = _formula_heights(wA['nodes'], wA['edges'])
    before.update(_formula_heights(wB['nodes'], wB['edges']))
    res = []
    for seq in (S[:cut], S[cut:]):
        nodes = {p: dict(old[p]) for p in seq}
        edges = [e for e in olde if e[0] in nodes and e[1] in nodes]
        edges += cross_edges(nodes, seq, group, table)
        # barrier edges: every node without a successor before a barrier node of this window
        bars = [p for p in seq if nodes[p]['f3a'] & 8]
        has = set(e[0] for e in edges)
        for i, p in enumerate(seq):
            nb = next((q for q in seq[i + 1:] if q in bars), None)
            if nb is not None and p not in has and group[p] != group[nb]:
                edges.append((p, nb, 0x80000, 0, 0))
        oldn = {p: old[p] for p in seq}
        w2 = rebuilt(oldn, None, nodes, edges, seq, before=before)
        w2['fn'] = wA.get('fn')
        res.append(w2)
    return res


CUT_NEAR = [None]    # cut_search: (discordant pairs, cut shift) of the nearest replay, 0 = our own cut


def cut_search(wins, wa, joint, t):
    """Shift the cut between windows wa and wa+1 by -8..+8 (and by -1 / +1 with an fp-pseudo entry inserted / removed in
    the first window). joint = the original's order of the nodes of both windows. -> (verdict, text) or None."""
    wA, wB = wins[wa], wins[wa + 1]
    table = mem_table(wins, wA.get('fn'))
    allnodes = dict(wA['nodes'])
    allnodes.update(wB['nodes'])
    code = lambda s: [p for p in s if p in allnodes and allnodes[p]['op'] not in PSEUDO]     # noqa: E731
    J = code(joint)
    d0 = dist(code(wA['picks'] + wB['picks']), J)
    CUT_NEAR[0] = (d0, 0, d0)
    if WINREP[0] and same_code(ss.replay(wA, t) + ss.replay(wB, t), joint, allnodes):
        return 'CUT-OK', 'our own cut already gives the original order of both windows'
    for k in sorted([k for k in range(-8, 9) if k], key=abs):
        if not (0 < len(wA['picks']) + k and k < len(wB['picks'])):
            continue
        A2, B2 = cut_windows(wA, wB, k, table)
        out = ss.replay(A2, t) + ss.replay(B2, t)
        CUT_NEAR[0] = min(CUT_NEAR[0], (dist(code(out), J), k, d0))
        if same_code(out, joint, allnodes):
            return 'CUT-SHIFT', ('with the cut after window %d %d entr%s %s (%s) the replay of both windows gives the '
                                 'original\'s order: the original\'s block has %d %s entr%s before that point (a float '
                                 'local / accessor more or fewer: vc6_scheduling 8.4)' % (
                                     wa, abs(k), 'y' if abs(k) == 1 else 'ies', 'EARLIER' if k < 0 else 'LATER',
                                     'cut %+d' % k, abs(k), 'more' if k < 0 else 'fewer', 'y' if abs(k) == 1 else 'ies'))
    # one pseudo entry more in A (the cut moves one earlier), at each x87 link of A
    A1, B1 = cut_windows(wA, wB, -1, table)
    for (x, y, lat) in x87_links(A1):
        A3, P = insert_pseudo(A1, x, y)
        out = ss.replay(A3, t) + ss.replay(B1, t)
        if same_code(out, joint, allnodes):
            return 'CUT-SHIFT', ('one fp-pseudo entry more in window %d, between `%s` (line %d) and `%s` (line %d), with the '
                                 'cut one entry earlier, reproduces the original\'s order of both windows: name that value '
                                 'as a float local (vc6_scheduling 8.4)' % (
                                     wa, ntext(allnodes[x]), allnodes[x]['line'], ntext(allnodes[y]), allnodes[y]['line']))
    A1, B1 = cut_windows(wA, wB, 1, table)
    for P in [p for p in A1['picks'] if A1['nodes'][p]['op'] == 0x162]:
        A3 = remove_pseudo(A1, P)
        out = ss.replay(A3, t) + ss.replay(B1, t)
        if same_code(out, joint, allnodes):
            return 'CUT-SHIFT', ('one fp-pseudo entry FEWER in window %d (line %d) with the cut one entry later reproduces '
                                 'the original\'s order: remove that float local / accessor' % (wa, allnodes[P]['line']))
    return None


def explain(w, target, cl_nodes, t, verbose=False):
    """explain_steps, then the block-copy chain and the x87 label for what it leaves UNEXPLAINED."""
    flip = FLIPMEM[0]
    FLIPMEM[0] = False
    try:
        verdict, text = explain_steps(w, target, cl_nodes, t, verbose)
        if flip and verdict not in ('PRE-ORDER', 'CROSS-BARRIER', 'REGISTER', 'ARTEFACT'):
            FLIPMEM[0] = True
            v2, t2 = explain_steps(w, target, cl_nodes, t, verbose)
            if v2 == 'PRE-ORDER':
                verdict, text = 'PRE-ORDER-ALIAS', t2 + (' [deep13 --flipmem: the move reverses a may-alias memory '
                                                         'pair; legal only when the two accesses never overlap; was %s]' % verdict)
    finally:
        FLIPMEM[0] = flip
    if ALSO[0] and verdict == 'PRE-ORDER':        # --also: the other inputs that give the same order
        r = more_whatifs(w, target, t)
        hh = height_hints(w, target, t)
        return verdict, text + (' [ALSO %s: %s]' % r if r else ' [ALSO: no pseudo / operand-order what-if]') + \
            (' [height hint: %s]' % '; '.join(hh[:6]) if hh else '')
    if verdict == 'EDGE-ORIG':
        r = copy_chain(w, target, t)        # (sx1) a load -> load latency-2 edge in one copy = Q24 (0x401cb0)
        if r:
            return r[0], r[1] + ' [EDGE-ORIG symptom: ' + text + ']'
        r = more_whatifs(w, target, t)
        if r and r[0] != 'ARTEFACT':
            return r[0], r[1] + ' [EDGE-ORIG symptom: ' + text + ']'
        return verdict, text
    if verdict == 'ALIAS-ORIG':
        r = pseudo_search(w, target, t)     # (ng38) direct-vs-direct ALIAS-ORIG can mask a missing fp-pseudo (0x453a60/0x459ed0)
        if r:
            return r[0], r[1] + ' [ALIAS-ORIG symptom: ' + text + ']'
        return verdict, text
    if verdict != 'UNEXPLAINED' or text.startswith('replay does not'):
        return verdict, text
    r = copy_chain(w, target, t)
    if r:
        return r
    r = more_whatifs(w, target, t)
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
    hh = height_hints(w, target, t)
    if hh:
        text += ' [height hint (no source meaning by itself; an extra dependent instruction below the node raises it): ' + \
            '; '.join(hh[:6]) + ']'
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
        # 2. ALIAS-ORIG: an added dependence between two MEMORY instructions (a may-alias edge needs both ends memory);
        #    the same hit between non-memory instructions = a register / stack-pointer ordering, not an alias (sva4)
        reg_dep = None
        for x in cl_nodes:
            for y in cl_nodes:
                if x == y or not (tpos[y] < tpos[x] and final.index(x) < final.index(y)):
                    continue
                if idx[y] > idx[x]:
                    continue              # an edge y -> x needs y first in the pre-order
                for lat in (0, 1, 2):
                    w2 = reprio(w, add=[(y, x, lat)])
                    if ss.replay(w2, t) == target:
                        if (nodes[x]['f3a'] & 3) and (nodes[y]['f3a'] & 3):
                            return 'ALIAS-ORIG', ('the original keeps `%s` (line %d) AFTER `%s` (line %d): adding a dependence '
                                                  '(latency %d) reproduces its order; ours treats them as independent (both '
                                                  'memory operands)' % (
                                                      ntext(nodes[x]), nodes[x]['line'], ntext(nodes[y]), nodes[y]['line'], lat))
                        if reg_dep is None:
                            reg_dep = (x, y, lat)
        if reg_dep:
            x, y, lat = reg_dep
            return 'REG-DEP-ORIG', ('the original keeps `%s` (line %d) AFTER `%s` (line %d): adding a dependence (latency %d) '
                                    'reproduces its order, but the two are NOT both memory operands: a register / '
                                    'stack-pointer ordering (IV update, esp/ebp adjustment, frame), not a may-alias - check '
                                    'STACK-SLOT / the induction-variable order, not the alias levers' % (
                                        ntext(nodes[x]), nodes[x]['line'], ntext(nodes[y]), nodes[y]['line'], lat))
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
    import time as _t
    DEADLINE[0] = _t.time() + DEADLINE_S[0] if DEADLINE_S[0] > 0 else None     # (sr1) per function
    CUT[0] = 0
    L = load(addr)
    if L is None:
        return None
    ent, fo, fr, clusters, unit = L
    sch = [c for c in clusters if c['cls'] == 'SCHEDULING']
    if MIXED[0] and not sch:            # fallback only: rows whose order residue firstdiff filed under other classes
        sch = mixed_clusters(clusters)
    if FIRST[0]:
        sch = sch[:1]
    res = []
    if not sch and not WINREP[0]:
        return res
    if not unit:
        return [(c['n'] + 1, 'UNMAPPED', 'unit file not found') for c in sch]
    upath = lr2paths.srcfile(unit) if not os.path.isabs(unit) else unit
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
    r_ins = {i.va: i for i in fr.ins}

    def win_order(wis):
        """the original's order of the nodes of our windows `wis` (list of (window, node)) and the number of nodes
        without a partner in the original."""
        for wi in wis:
            # complete the pairing inside the window by instruction text (same multiset: reccmp's aligner leaves moved
            # instructions unpaired outside the cluster's own lines)
            wva = [node_va.get((wi, p)) for p in wins[wi]['picks']]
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
        for wi in wis:
            for p in wins[wi]['picks']:
                va = node_va.get((wi, p))
                o = r2o.get(va) if va is not None else None
                if o is None:
                    if wins[wi]['nodes'][p]['op'] not in PSEUDO:
                        dirty += 1
                        if verbose:
                            me = r_ins.get(va)
                            print('   unpartnered: `%s` = %s' % (ntext(wins[wi]['nodes'][p]), 'not in our listing' if me is None
                                                                 else '0x%x %s %s' % (va, me.mn, me.ops)))
                    keyed.append((last, 1, len(keyed), (wi, p)))        # stays right behind its predecessor
                else:
                    last = o
                    keyed.append((o, 0, len(keyed), (wi, p)))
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
        return anchored.get(None, []) + order_o, dirty

    def try_cut(wa, num):
        """CUT-SHIFT what-if on windows wa, wa + 1 (B's node pointers renamed: c2 reuses node memory per window)."""
        if wa < 0 or wa + 1 >= len(wins) or wins[wa]['fn'] != wins[wa + 1]['fn'] or len(wins[wa]['picks']) < 81 or \
                wins[wa]['nodes'][wins[wa]['picks'][-1]]['f3a'] & 8:
            return None
        joint, _ = win_order([wa, wa + 1])
        B = wins[wa + 1]
        R = 1 << 40
        wB = dict(B, nodes={p + R: dict(n, ptr=p + R) for p, n in B['nodes'].items()}, picks=[p + R for p in B['picks']],
                  edges=[(e[0] + R, e[1] + R) + tuple(e[2:]) for e in B['edges']])
        jt = [p if wi == wa else p + R for wi, p in joint]
        ws = list(wins)
        ws[wa + 1] = wB
        return cut_search(ws, wa, jt, t)
    if WINREP[0]:
        return window_report(wins, win_order, try_cut)
    all_keys = set()
    for c in sch:
        O, R = c['O'], c['R']
        num = c['n'] + 1
        hint = any(p[0] == 'call' or p[0].startswith('j') or p[0].startswith('ret') for _, p in O + R)
        mo, regdiff = regdiffs[c['n']]
        if mo is None:
            import collections as _co
            om = _co.Counter('%s %s' % (p[0], RX.sub('R', fd.STK_RE.sub('S', p[1]))) for _, p in O)
            rm = _co.Counter('%s %s' % (p[0], RX.sub('R', fd.STK_RE.sub('S', p[1]))) for _, p in R)
            if om != rm and not hint:   # (scb1) different mnemonics on the two sides: an instruction-set difference
                res.append((num, 'INSTR-DIFF', 'orig / ours do not hold the same instructions (orig only: %s; ours only: '
                            '%s): the order bytes go with that difference, not with the scheduler' % (
                                '; '.join(sorted((om - rm).elements()))[:120] or '-', '; '.join(sorted((rm - om).elements()))[:120] or '-')))
                continue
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
        if any(r is None for r in refs) and not hint:
            # (scb1) 0x457dd0: no window holds a node with this instruction's signature at all = emitted outside the
            # scheduler (tail duplication / cross-jump / epilogue copy after scheduling): block layout, not order
            if not all_keys:
                all_keys.update(node_key(n) for w_ in wins for p_, n in w_['nodes'].items() if n['op'] not in PSEUDO)
            miss = [R[k][1] for k, r in enumerate(refs) if r is None]
            if all(ins_key(mn, ops, fr.ebp) not in all_keys for mn, ops in miss):
                res.append((num, 'POST-SCHED', '%d of %d instruction(s) have no scheduler node in any window (%s): emitted '
                            'after scheduling (tail duplication / cross-jump / epilogue copy), i.e. block layout' % (
                                len(miss), len(refs), '; '.join('`%s %s`' % x for x in miss)[:200])))
                continue
        if any(r is None for r in refs):
            res.append((num, 'CROSS-BARRIER?' if hint else 'UNMAPPED',
                        '%d of %d instruction(s) not found among the scheduler nodes (%s)' % (
                            sum(1 for r in refs if r is None), len(refs),
                            '; '.join('`%s %s`' % R[k][1] for k, r in enumerate(refs) if r is None)[:200]) +
                        (' (a call / jump / label lies between the moved instructions in the listing: text heuristic only)'
                         if hint else '')))
            continue
        wset = sorted(set(r[0] for r in refs))
        if len(wset) == 2 and wset[1] == wset[0] + 1 and len(wins[wset[0]]['picks']) >= 81 and \
                wins[wset[0]]['fn'] == wins[wset[1]]['fn'] and \
                not wins[wset[0]]['nodes'][wins[wset[0]]['picks'][-1]]['f3a'] & 8:
            r = try_cut(wset[0], num)
            if r:
                res.append((num, r[0], r[1]))
                continue
            res.append((num, 'WINDOW-SPLIT', 'the moved instructions straddle the cut after the 81st entry of our window %d '
                                             '(no label / jump there): the original\'s cut falls elsewhere, so the block has an '
                                             'entry more or fewer before it; no cut shift of -8..+8 (or +-1 with an fp-pseudo '
                                             'entry) reproduces it%s' % (wset[0], '' if not CUT_NEAR[0] else
                                             ' (nearest: cut %+d, %d discordant pair(s) left, ours %d)' % (
                                                 CUT_NEAR[0][1], CUT_NEAR[0][0], CUT_NEAR[0][2]))))
            continue
        if len(set(r[0] for r in refs)) > 1:
            # scc1: windows joined ONLY by 81-entry cuts (no label / jump / barrier node between) are one block cut by
            # c2's entry count: that is a window-chain residue, not a barrier crossing
            chain = all(len(wins[a]['picks']) >= 81 and wins[a]['fn'] == wins[a + 1]['fn'] and
                        not wins[a]['nodes'][wins[a]['picks'][-1]]['f3a'] & 8 for a in range(wset[0], wset[-1]))
            if chain:
                res.append((num, 'WINDOW-CHAIN', 'the moved instructions span our windows %d..%d of one block, joined only '
                            'by 81-entry cuts (no label / jump / barrier node between): the original cuts this block '
                            'elsewhere (entries added / removed upstream); run --windows for the per-window ADD / REMOVE '
                            'counts (sch1, vc6_scheduling 8.4 / 8.5)' % (wset[0], wset[-1])))
                continue
            res.append((num, 'CROSS-BARRIER', 'the moved instructions sit in different scheduler windows of ours (label / jump between)'))
            continue
        wi = refs[0][0]
        w = wins[wi]
        cl_nodes = [r[1] for r in refs]
        final = w['picks']
        target, dirty = win_order([wi])
        target = [p for _, p in target]
        target, nrep = repair_slots(w, target)
        if nrep and verbose:
            print('   (frame-slot partners re-paired in %d group(s): esp offsets shifted by pushes)' % nrep)
        # position check: does any instruction change side of a barrier node (call, jump, block end)?
        def sides(seq):
            out, nb = {}, 0
            for p in seq:
                if w['nodes'][p]['f3a'] & 8:
                    nb += 1
                else:
                    out[p] = nb
            return out
        # The window's closing barrier (block-end / jump) always issues last: nothing can be scheduled after it,
        # so a target order that places a node past it (an original instruction the window mapping put after
        # the end, e.g. a loop-counter store the original's window kept) is not a crossing. Pin it last.
        # (xr24: 0x4bda20 window 21 `mov [sym480] <- 4` was a false CROSS-BARRIER; the real cause was alias.)
        if final and w['nodes'][final[-1]]['f3a'] & 8 and final[-1] in target:
            target = [p for p in target if p != final[-1]] + [final[-1]]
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
            if c.get('detail', '').startswith('mixed') and not regdiff:   # (scb1) 0x436e10: merged STACK-SLOT runs
                res.append((num, 'STACK-SLOT', 'window %d: the original has our order inside the scheduler window; the '
                                               'merged (--mixed) clusters differ only in stack-slot offsets: frame layout, '
                                               'not order (tools/slotorder.py)' % wi))
                continue
            if regdiff:     # (scb1) 0x4b77b0 / --mixed merges: the same order, only register / slot names differ
                res.append((num, 'REGISTER', 'window %d: the original has our order inside the scheduler window; the '
                                             'cluster differs only in register / stack-slot names (firstdiff paired a '
                                             'renamed line as moved): allocation, not order' % wi))
                continue
            if sorted(p for _, p in O) == sorted(p for _, p in R):   # (scb1) 0x4310a0: x * x pairs, identical text
                res.append((num, 'ARTEFACT', 'window %d: the original has our order inside the scheduler window and the '
                            'cluster instructions are textually identical on both sides (firstdiff paired copies of a '
                            'repeated instruction): no order difference here; the bytes belong to a neighbouring cluster' % wi))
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
        if verdict in ('UNEXPLAINED', 'EDGE-ORIG'):
            r = try_cut(wi - 1, num) or try_cut(wi, num)
            if r:
                verdict, text = r[0], r[1] + ('' if verdict == 'UNEXPLAINED' else ' [EDGE-ORIG symptom: ' + text + ']')
        if verdict == 'EDGE-ORIG':
            r = ctor_alias(w)
            if r:
                verdict, text = 'CTOR-ALIAS-ORIG', r + ' [EDGE-ORIG: ' + text + ']'
        if verdict == 'UNEXPLAINED':
            r = parts_search(w, target, t)
            if isinstance(r, tuple):
                text = text + ' [' + r[1] + ']'
            elif r:
                verdict, text = 'PARTS', r + ' [' + text + ']'
        if verdict == 'UNEXPLAINED' and wi > 0 and len(wins[wi - 1]['picks']) >= 81 and wins[wi - 1]['fn'] == w['fn'] and                 not wins[wi - 1]['nodes'][wins[wi - 1]['picks'][-1]]['f3a'] & 8:
            pre_ = sorted(final, key=lambda p: w['nodes'][p]['order'])
            if any(p in moved for p in pre_[:3]):
                verdict, text = 'WINDOW-SPLIT', ('this window continues our full 81-entry window %d and the first entries after '
                                                 'the cut are among the moved instructions (`%s`, line %d): the cut of the original '
                                                 'falls elsewhere' % (wi - 1, ntext(w['nodes'][pre_[0]]), w['nodes'][pre_[0]]['line']))
        if verdict == 'UNEXPLAINED' and dirty:
            verdict, text = 'KNOCK-ON', '%d instruction(s) of this window have no partner in the original (another difference in the same window); ' % dirty + text
        if INVERT[0]:
            import schedinv as si
            if si.invert(w, t, list(final)):
                text += ' [INVERSE: MODEL-GAP, our own order conflicts]'
            else:
                text += ' [' + si.summary(w, si.invert(w, t, target), ntext, t=t, target=target) + ']'
                sp = si.span_search(w, t, target, budget=6.0) if verdict in SPAN_VERDICTS else None
                if sp and sp[2]:
                    text += ' [SUBOBJ-SPAN %s: mismatch %d -> %d with %s]' % ('EXACT' if sp[1] == 0 else 'partial', sp[0], sp[1], '; '.join(sp[2]))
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


FP_NOVALUE = {0x60, 0x5f, 0x62, 0x63, 0x162}     # fld [mem] (a leaf), fxch, fst, fstp, the pseudo itself


def paren_sites(nodes):
    """(pe1) which pre-schedule nodes of a window can take an extra KEPT fp-pseudo entry (one per paren layer, rule
    PAREN-KEEP in state_of_the_art.md): an x87 instruction that leaves a COMPUTED value in st0 (arithmetic, intrinsic
    fsin/fcos/fsqrt, a call returning float, fild). Paren layers around a memory leaf (variable read, constant: folded
    into `fop [mem]`), around a CSE'd common subexpression, or on the operand of a float->int conversion make NO entry.
    Returns 'line L: n (k kept)' per source line plus the total, or ''."""
    per = {}
    for i, n in enumerate(nodes):
        if not n.get('fp') or n['op'] in FP_NOVALUE:
            continue
        if not any(o.get('text') == 'r31' for o in n['dsts']):
            continue
        nxt = nodes[i + 1] if i + 1 < len(nodes) else None
        k = per.setdefault(n['line'], [0, 0])
        k[0] += 1
        k[1] += bool(nxt and nxt['op'] == 0x162)
    if not per:
        return ''
    tot = sum(v[0] for v in per.values())
    return '%s; %d value site(s) (each paren layer around one = +1 entry before the cut; ADD k from WINDOW-CHAIN is ' \
        'optimistic, try k..k+2; leaves / CSE values / ftol operands add none)' % (
            ', '.join('line %d: %d (%d with pseudo)' % (ln, v[0], v[1]) for ln, v in sorted(per.items())), tot)


def window_report(wins, win_order, try_cut):
    """--windows (sch1): for every window that ends on the 81-entry count (not on a barrier) and is followed by a
    window of the same function, find where the ORIGINAL's order allows the cut to fall. A cut after pre-schedule
    entry c is CONSISTENT when every code node before it precedes, in the original, every code node after it (windows
    never interleave). Prints our cut, the consistent shifts k (entries; + = later, - = earlier), the discordant-pair
    count per shift, and the CUT-SHIFT replay verdict. Shift k = the original's block has k entries FEWER (k > 0)
    or -k MORE (k < 0) before the cut than ours: remove / add that many no-code entries (fp-pseudo) before it."""
    out = []
    chain = []          # (wa, {shift: discordant pairs}, pseudo entries in window wa)
    for wa in range(len(wins) - 1):
        A, B = wins[wa], wins[wa + 1]
        if A['fn'] != B['fn'] or len(A['picks']) < 81 or A['nodes'][A['picks'][-1]]['f3a'] & 8:
            continue
        joint, dirty = win_order([wa, wa + 1])
        jpos = {q: k for k, q in enumerate(joint)}
        S = [(wa, p) for p in sorted(A['picks'], key=lambda p: A['nodes'][p]['order'])] +             [(wa + 1, p) for p in sorted(B['picks'], key=lambda p: B['nodes'][p]['order'])]
        node = lambda q: wins[q[0]]['nodes'][q[1]]          # noqa: E731
        code = [node(q)['op'] not in PSEUDO for q in S]
        c0 = len(A['picks'])
        rows = []
        for k in range(-min(40, c0 - 1), min(40, len(B['picks']))):
            c = c0 + k
            pre = [jpos[q] for q, isc in zip(S[:c], code[:c]) if isc]
            post = [jpos[q] for q, isc in zip(S[c:], code[c:]) if isc]
            # discordant pairs across the cut
            post_s = sorted(post)
            import bisect
            disc = sum(bisect.bisect_left(post_s, x) for x in pre)
            rows.append((k, disc))
        d0 = dict(rows)[0]
        ok = [k for k, d in rows if d == 0]
        npseudo = sum(1 for q, isc in zip(S[:c0], code[:c0]) if not isc)
        best = min(rows, key=lambda r: (r[1], abs(r[0])))
        chain.append((wa, dict(rows), npseudo - sum(1 for q, isc in zip(S[:c0], code[:c0]) if not isc and q[0] != wa)))
        r = try_cut(wa, 0)
        n = node(S[c0 - 1])
        out.append((wa, 'WINDOW-CUT', 'window %d|%d: our cut after entry 81 (`%s`, line %d; %d pseudo entries before it, '
                    '%d unpartnered): discordant pairs at our cut %d; consistent shifts %s; best %+d (%d)%s' % (
                        wa, wa + 1, ntext(n), n['line'], npseudo, dirty, d0,
                        _ranges(ok) if ok else 'none in -40..+40', best[0], best[1],
                        ('; replay: ' + r[0] + ' ' + r[1]) if r else '; replay: no shift of -8..+8 reproduces both windows')))
        sites = paren_sites([node(q) for q in S[:c0] if q[0] == wa])
        if sites:
            out.append((wa, 'PAREN-SITES', 'window %d before the cut: %s' % (wa, sites)))
    # chains of consecutive full windows of one block: pick one shift per cut (fewest discordant pairs first, then the
    # smallest total entry change) and turn it into per-window entry deltas
    runs, cur = [], []
    for c in chain:
        if cur and c[0] != cur[-1][0] + 1:
            runs.append(cur)
            cur = []
        cur.append(c)
    if cur:
        runs.append(cur)
    for run in runs:
        # DP over cuts: state = shift k; cost = (sum of discordant pairs, sum |k_i - k_{i-1}|)
        prev = {0: ((0, 0), [])}
        for wa, rows, _ in run:
            nxt = {}
            for k, d in rows.items():
                cand = min(((pc[0] + d, pc[1] + abs(k - pk)), path + [k]) for pk, (pc, path) in prev.items())
                nxt[k] = cand
            prev = nxt
        (disc, moves), path = min(prev.values())
        parts = []
        last = 0
        for (wa, rows, ps), k in zip(run, path):
            dlt = k - last          # the original's window covers 81 + dlt of our entries
            if dlt:
                parts.append('w%d %s %d (ours has %d pseudo)' % (wa, 'REMOVE' if dlt > 0 else 'ADD', abs(dlt), ps))
            last = k
        out.append((run[0][0], 'WINDOW-CHAIN', 'windows %d..%d: shifts %s (discordant pairs left %d, entry moves %d): %s' % (
            run[0][0], run[-1][0] + 1, ' '.join('%+d' % k for k in path), disc, moves,
            '; '.join(parts) if parts else 'our cuts are consistent')))
    return out


def _ranges(ks):
    """[-3,-2,-1,4,5] -> '-3..-1, +4..+5'"""
    out, st = [], None
    for i, k in enumerate(ks):
        if st is None:
            st = k
        if i + 1 == len(ks) or ks[i + 1] != k + 1:
            out.append('%+d' % st if st == k else '%+d..%+d' % (st, k))
            st = None
    return ', '.join(out)


def selftest_flipmem(t):
    """oa1: one of deep13's measured IL-edit pairs (ilsched, t4 fail019): a statement move whose two ends are a
    may-alias memory pair. c2's order for the moved pre-order is the replay with the REVERSE memory edge; the old
    path (register edges rebuilt, memory edge kept with its latency) missed it."""
    import json
    fx = json.load(open(os.path.join(HERE, 'schedwhy_flipmem.json')))
    def ints(d):
        return {int(k): v for k, v in d.items()}
    w = dict(nodes=ints(fx['win']['nodes']), edges=[tuple(e) for e in fx['win']['edges']], picks=fx['win']['picks'])
    seq, want = fx['seq'], fx['want']
    saved = FLIPMEM[0]
    try:
        FLIPMEM[0] = False
        old = try_order(w, seq, t)
        FLIPMEM[0] = True
        new = try_order(w, seq, t)
    finally:
        FLIPMEM[0] = saved
    good = new == want and old != want
    print('selftest reverse memory edge on a statement move (oa1, deep13 pair %s): %s' % (
        fx['src'], 'PASS' if good else 'FAIL (flip %s, noflip %s)' % (new == want, old == want)))
    return good


def selftest_alias_kind(t):
    """sva4: an added dependence is labelled ALIAS-ORIG only when BOTH ends are memory operands (a may-alias edge needs
    two memory accesses); the same hit between non-memory instructions is REG-DEP-ORIG (register / stack-pointer
    ordering: IV update, esp/ebp adjustment, frame), never an alias. Two independent nodes, the low-priority one first
    in the original: priority dominates the pre-order, so only an added edge y -> x reproduces the original's order."""
    def node(p, pri, order, f3a, line):
        return dict(ptr=p, instr=0, npred=0, outdeg=0, pri=pri, cur=0, ready=0, height=0, order=order, lat=0,
                    f39=7, f3a=f3a, op=0x1000 + p, fp=False, line=line,
                    dsts=[dict(text='r%d' % p, kind=1, regs=[p], mem=None)],
                    srcs=[dict(text='r%d' % (p + 8), kind=0, regs=[p + 8], mem=None)])
    w = dict(nodes={1: node(1, 10, 0, 1, 10), 2: node(2, 20, 1, 2, 11)}, edges=[], picks=[2, 1])
    ok = True
    for fx, fy, want in ((1, 2, 'ALIAS-ORIG'), (0, 2, 'REG-DEP-ORIG'), (1, 0, 'REG-DEP-ORIG')):
        w['nodes'][1]['f3a'], w['nodes'][2]['f3a'] = fx, fy
        v, txt = explain_steps(w, [1, 2], [1, 2], t)
        good = v == want
        ok = ok and good
        print('selftest dependence kind (f3a %d/%d): %s' % (
            fx, fy, 'PASS (%s)' % v if good else 'FAIL: got %s, want %s' % (v, want)))
    return ok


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
    good4 = selftest_deep5b(wins, byfn, t)
    # deep6-b: frame-slot partners mispaired by text (esp offsets shifted by a push) are given back in pre-order
    def _n(op, order, d, s):
        return {'op': op, 'order': order, 'dsts': [{'text': x} for x in d], 'srcs': [{'text': x} for x in s]}
    sn = {1: _n(0x1001, 0, ['r31'], ['[edi+8]']), 2: _n(0x1002, 1, ['[sym5]'], ['r31']),
          3: _n(0x1001, 2, ['r31'], ['[edi+12]']), 4: _n(0x1002, 3, ['[sym6]'], ['r31'])}
    sw_ = {'nodes': sn, 'picks': [1, 2, 3, 4], 'edges': [(1, 2, 1, 1, 0), (2, 3, 2, 0, 0), (3, 4, 1, 1, 0)]}
    rt, nr = repair_slots(sw_, [1, 4, 3, 2])
    good5 = rt == [1, 2, 3, 4] and nr == 1 and repair_slots(sw_, [1, 2, 3, 4]) == ([1, 2, 3, 4], 0)
    print('selftest frame-slot re-pairing (deep6-b): %s' % ('PASS' if good5 else 'FAIL %r' % (rt,)))
    good6 = selftest_flipmem(t)
    good7 = selftest_alias_kind(t)
    good = rc == 0 and n > 0 and ok == n and tried > 0 and rec == tried and good4 and good5 and good6 and good7
    print('schedwhy selftest: %s' % ('PASS' if good else 'FAIL'))
    return 0 if good else 1


def _ptxt(n):
    return re.sub(r'\b(eax|ecx|edx|ebx|esi|edi|ebp)\b', 'R', sl.node_text(n))


def _code_pre(ws):
    return [(w, p) for w in ws for p in sorted(w['picks'], key=lambda q: w['nodes'][q]['order'])
            if w['nodes'][p]['op'] not in PSEUDO]


def _code_issue(ws):
    return [(w, p) for w in ws for p in w['picks'] if w['nodes'][p]['op'] not in PSEUDO]


def _b2a(A, B):
    """code node of B -> code node of A with the same register-blind text (k-th to k-th in pre-schedule order)."""
    ca, cb = _code_pre(A), _code_pre(B)
    if sorted(_ptxt(w['nodes'][p]) for w, p in ca) != sorted(_ptxt(w['nodes'][p]) for w, p in cb):
        return None
    pool = {}
    for w, p in ca:
        pool.setdefault(_ptxt(w['nodes'][p]), []).append(p)
    return {p: pool[_ptxt(w['nodes'][p])].pop(0) for w, p in cb}


def _renamed(ws):
    out = []
    for i, w in enumerate(ws):
        d = i << 40
        out.append(dict(w, nodes={p + d: dict(n, ptr=p + d) for p, n in w['nodes'].items()},
                        picks=[p + d for p in w['picks']], edges=[(e[0] + d, e[1] + d) + tuple(e[2:]) for e in w['edges']]))
    return out


def selftest_deep5b(wins, byfn0, t):
    """Part 4 (deep5-b): the new what-ifs PREDICT real builds of probe pairs in tools/schedprobe.cpp."""
    byfn = {}
    for w in wins:
        m = re.search(r'\?([xyz]\d+_[ab])@', w['fn'])
        if m:
            byfn.setdefault(m.group(1), []).append(w)
    fails = 0
    # 4a fp-pseudo entry: insert (a -> b) and remove (b -> a)
    np_ = 0
    for name in sorted(k for k in byfn if k.startswith('y') and k.endswith('_a')):
        A, B = byfn[name][:1], byfn[name[:-1] + 'b'][:1]
        m = _b2a(A, B)
        if m is None:
            print('selftest pseudo %s: not comparable' % name[:-2])
            fails += 1
            continue
        real_b = [m[p] for w, p in _code_issue(B)]
        if real_b == [p for w, p in _code_issue(A)]:
            print('selftest pseudo %s: order unchanged by the named float (no test)' % name[:-2])
            continue
        inv = {v: k for k, v in m.items()}
        real_a = [inv[p] for w, p in _code_issue(A)]
        r1 = pseudo_search(A[0], real_b, t)
        r2 = pseudo_search(B[0], real_a, t)
        ok1 = bool(r1) and r1[0] == 'PSEUDO-ORIG'
        ok2 = bool(r2) and r2[0] == 'PSEUDO-OURS'
        np_ += 1
        fails += (not ok1) + (not ok2)
        print('selftest pseudo %s: insert %s, remove %s' % (name[:-2], 'predicted' if ok1 else 'MISSED (%s)' % (r1,),
                                                           'predicted' if ok2 else 'MISSED (%s)' % (r2,)))
    if np_ == 0:
        fails += 1
    # 4b window cut: _a's two windows re-cut one entry earlier (+ the pseudo entry in the first) = _b's two windows:
    # same nodes in each window, same heights, same issue order
    for name in sorted(k for k in byfn if k.startswith('z') and k.endswith('_a')):
        A, B = _renamed(byfn[name]), _renamed(byfn[name[:-1] + 'b'])
        if len(A) != 2 or len(B) != 2 or len(A[0]['picks']) < 81:
            print('selftest cut %s: windows %s / %s, not the probe shape' % (
                name[:-2], [len(w['picks']) for w in A], [len(w['picks']) for w in B]))
            fails += 1
            continue
        A1, B1 = cut_windows(A[0], A[1], -1, mem_table(A, A[0]['fn']))
        hit = None
        for (x, y, lat) in x87_links(A1):
            A2, P = insert_pseudo(A1, x, y)
            got = [_ptxt(A2['nodes'][p]) + ' h%d' % A2['nodes'][p]['height'] for p in ss.replay(A2, t)
                   if A2['nodes'][p]['op'] not in PSEUDO]
            want = [_ptxt(B[0]['nodes'][p]) + ' h%d' % B[0]['nodes'][p]['height'] for p in B[0]['picks']
                    if B[0]['nodes'][p]['op'] not in PSEUDO]
            if got == want:
                hit = x
                break
        got1 = [_ptxt(B1['nodes'][p]) + ' h%d' % B1['nodes'][p]['height'] for p in ss.replay(B1, t)
                if B1['nodes'][p]['op'] not in PSEUDO]
        want1 = [_ptxt(B[1]['nodes'][p]) + ' h%d' % B[1]['nodes'][p]['height'] for p in B[1]['picks']
                 if B[1]['nodes'][p]['op'] not in PSEUDO]
        ok = hit is not None and got1 == want1
        fails += not ok
        print('selftest cut %s: first window (cut -1 + pseudo) %s, second window (moved entry + rebuilt edges) %s' % (
            name[:-2], 'rebuilt exactly' if hit is not None else 'MISSED', 'rebuilt exactly' if got1 == want1 else
            'MISSED: %s' % [(a, b) for a, b in zip(got1, want1) if a != b][:3]))
    # 4c operand order (a run of entries of one source line moved): the x-pairs are one-line functions
    hits = tried = 0
    for name in sorted(k for k in byfn if k.startswith('x') and k.endswith('_a')):
        A, B = byfn[name][:1], byfn[name[:-1] + 'b'][:1]
        m = _b2a(A, B)
        if m is None:
            continue
        real_b = [m[p] for w, p in _code_issue(B)]
        if real_b == [p for w, p in _code_issue(A)]:
            continue
        tried += 1
        r = swap_search(A[0], real_b, t)
        hits += bool(r) and r[0] == 'OPERAND-ORDER'
    print('selftest: OPERAND-ORDER (run of one line moved) predicted %d/%d probe pairs whose order differs' % (hits, tried))
    fails += tried == 0 or hits == 0
    # 4d height hint: a +1 height on one node changes the replay; the hint search must name that node
    hh = ht = 0
    import copy
    for name in sorted(k for k in byfn if k.startswith('x')):
        w = byfn[name][0]
        base = ss.replay(w, t)
        pre = sorted(w['picks'], key=lambda q: w['nodes'][q]['order'])
        for k, p in enumerate(pre):
            w2 = dict(w, nodes=ncopy(w['nodes']))
            w2['nodes'][p]['pri'] += 1 << 13
            got = ss.replay(w2, t)
            if not same_code(base, got, w['nodes']):
                ht += 1
                hh += any(h.startswith('height +1 on `%s` (pre %d,' % (ntext(w['nodes'][p]), k))
                          for h in height_hints(w, got, t))
                break
    print('selftest: height hint named the bumped node in %d/%d probe windows' % (hh, ht))
    fails += ht == 0 or hh != ht
    print('selftest part 4 (deep5-b what-ifs): %s' % ('PASS' if not fails else 'FAIL (%d)' % fails))
    return not fails


LEVER = {
    'WINDOW-CHAIN': 'entry count: add / remove no-code entries (fp-pseudo: named float / inline accessor on one operand) upstream of the cut (sch1, pk1)',
    'PAREN-SITES': 'PAREN-KEEP (pe1): add paren layers (macro-shaped: SIN(x) ((float) sin(x)), fully bracketed products) on the listed value sites; tag // match-only DOUBLE-PAREN',
    'CROSS-BARRIER': 'not the scheduler: IL order. Statement order / named local before the call or branch (S1-S4, C1, Q7)',
    'CROSS-BARRIER?': 'probably IL order across a call / branch (Q7), not confirmed on the scheduler nodes',
    'REGISTER': 'allocation knock-on (Q5, Q8): tools/regprio.py first',
    'REGISTER+PRE-ORDER': 'statement order (S1, S2, Q9) AND the allocation',
    'PRE-ORDER': 'statement / expression order (S1, S2, Q9)',
    'PRE-ORDER-ALIAS': 'statement move across a may-alias store (deep13 --flipmem; check the accesses never overlap)',
    'ALIAS-OURS': 'we have a may-alias the original lacks: one base pointer, no reference / helper pointer (Q6, Q10)',
    'FALSE-DEP-OURS': 'register reuse in ours (Q5)',
    'ALIAS-ORIG': 'the original has a dependence we lack: second pointer / reference / inline helper `this` (Q6, S18, Q10)',
    'REG-DEP-ORIG': 'the original orders two NON-memory instructions that ours treats as independent: a register / '
                    'stack-pointer chain (IV update, esp/ebp adjustment, frame), not a may-alias - check STACK-SLOT / '
                    'the frame or the induction-variable order (never the Q6 alias levers)',
    'CTOR-ALIAS-ORIG': 'two member stores of one inlined constructor alias in the original: first member in a base with its own constructor taking the value (sCorkQuadHead form; check #3 with SCHEDLOG_ALIAS=1)',
    'PARTS': 'several independent single-step causes in one window: fix them one at a time (each part named)',
    'EDGE-ORIG': 'the original has ONE dependence between two nodes that ours lacks (any node kinds; the edge is named): '
                 'when the later end is an x87 instruction of a float expression, NAME the sub-expression before it as a '
                 'float local (`float s = a * 0.7f; f(s + b)`): the extra fp-pseudo entry is a non-load node that delays '
                 'the rest of the chain (0x408bf0, 0x500580 -> 100); else find what the two ends share (vc6_scheduling.md 9)',
    'KNOCK-ON': 'fix the earlier difference in the window first',
    'COPY-CHAIN-ORIG': 'struct copy straight from the call expression, `x = *call();`, not through a pointer local (Q24)',
    'COPY-CHAIN-OURS': 'ours chains a struct copy the original does not (Q24 reversed); naming the pointer is NOT proven',
    'WINDOW-SPLIT': 'the 81-entry window cut falls elsewhere (vc6_scheduling.md 8); no source lever found (UNVERIFIED)',
    'X87-ORDER': 'x87 evaluation order, upstream of the scheduler (operand order rules; notes/workers/cx10.md)',
    'PSEUDO-ORIG': 'the original has one fp-pseudo entry more in an x87 chain: name the value the reported instruction '
                   'produces as a float local / inline accessor; try each sub-expression with fscore (vc6_scheduling 8.4, 9)',
    'PSEUDO-OURS': 'ours has an fp-pseudo entry the original lacks: write the named float value in place',
    'CUT-SHIFT': 'the 81-entry window cut falls k entries elsewhere: add (cut earlier) / remove (cut later) float locals '
                 'or accessors BEFORE the cut (vc6_scheduling 8.4)',
    'OPERAND-ORDER': 'evaluation order inside one statement (operand / sub-expression order) or a height tie between two '
                     'statements: operand order, temporaries, compound assignment, member vs local operand',
    'UNEXPLAINED': 'no single-step hypothesis; read the window (tools/schedlog.py)',
    'UNMAPPED': 'read the window by hand (tools/schedlog.py)',
    'ARTEFACT': 'not a scheduling difference',
    'POST-SCHED': 'block layout after scheduling (tail duplication / cross-jump): BL rules in matching_rules.md, tools/c2replay_jo.py',
    'INSTR-DIFF': 'not an order problem: fix the instruction difference (firstdiff) first',
    'STACK-SLOT': 'frame slot assignment, not order: tools/slotorder.py / framescan.py (fx9 frame rules)',
}


ACTIONABLE = ('CTOR-ALIAS-ORIG', 'PARTS', 'COPY-CHAIN-ORIG', 'COPY-CHAIN-OURS', 'PSEUDO-ORIG', 'PSEUDO-OURS', 'CUT-SHIFT', 'OPERAND-ORDER', 'PRE-ORDER', 'ALIAS-ORIG', 'REG-DEP-ORIG', 'ALIAS-OURS', 'EDGE-ORIG', 'REGISTER+PRE-ORDER', 'FALSE-DEP-OURS', 'REGISTER',
              'CROSS-BARRIER', 'CROSS-BARRIER?', 'X87-ORDER', 'WINDOW-SPLIT', 'KNOCK-ON', 'UNEXPLAINED', 'UNMAPPED', 'ARTEFACT', 'STACK-SLOT', 'INSTR-DIFF', 'POST-SCHED')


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
        print('0x%x %s: %s%s' % (addr, r.get('name', ''), 'no entry' if res is None else
                                ', '.join(v for _, v, _ in res) or 'no SCHEDULING cluster',
                                ' (deadline cut %d)' % CUT[0] if CUT[0] else ''))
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
    ap.add_argument('--also', action='store_true', help='on PRE-ORDER verdicts also run the fp-pseudo / operand-order / '
                                                        'height what-ifs (other inputs that give the same order)')
    ap.add_argument('--windows', action='store_true', help='per full 81-entry window: where the original order allows the cut (consistent shifts, entries to add / remove before it) (sch1)')
    ap.add_argument('--mixed', action='store_true', help='(scc1) when firstdiff reports no SCHEDULING cluster: analyse '
                    'runs of SPILL / REGISTER / STACK-SLOT / CONSTANT clusters of one block (no call / jump) that are '
                    '>= 70%% the same instructions in another order (order residue firstdiff files elsewhere)')
    ap.add_argument('--deadline', type=float, default=110.0, help='(scb1) wall-clock seconds after which every '
                    'time-budgeted what-if search stops (0 = only the per-search budgets; a run used to take up to '
                    '6 min per cluster and an outer timeout left an EMPTY report)')
    ap.add_argument('--first', action='store_true', help='only the first SCHEDULING cluster of each function')
    ap.add_argument('--flipmem', action='store_true', help='(default since oa1, kept for old command lines)')
    ap.add_argument('--noflipmem', action='store_true', help='statement moves may NOT reverse a may-alias memory pair '
                                                             '(pre-oa1 behaviour; c2 itself builds the reverse edge)')
    ap.add_argument('--invert', action='store_true', help='(sch2) append the inverse-replay conflict list (tools/schedinv.py)')
    a = ap.parse_args()
    INVERT[0] = a.invert
    ALSO[0] = a.also
    FIRST[0] = a.first
    WINREP[0] = a.windows
    MIXED[0] = a.mixed
    import time as _t
    DEADLINE_S[0] = a.deadline
    FLIPMEM[0] = not a.noflipmem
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
            sys.stderr.write('[schedwhy] 0x%x\n' % addr)
            sys.stderr.flush()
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
            if CUT[0]:
                print('0x%x: (--deadline cut %d search(es): UNEXPLAINED may be a budget artefact)' % (addr, CUT[0]))
            for k, (num, v, text) in enumerate(res):
                tally[v] += 1
                if k == 0:
                    first[v] += 1
                print('0x%x #%d %s: %s' % (addr, num, v, text[:3000] if INVERT[0] else text[:300]))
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
        print('0x%x: %s' % (addr, 'no full 81-entry window' if WINREP[0] else 'firstdiff reports no SCHEDULING cluster'))
        return 0
    for num, v, text in res:
        print('#%d %s: %s' % (num, v, text))
        print('    lever: ' + LEVER.get(v, ''))
    if CUT[0]:
        print('(note: --deadline cut %d what-if search(es) short: an UNEXPLAINED verdict may be a budget artefact; '
              'rerun with --deadline 0 for the full per-search budgets)' % CUT[0])
    return 0


if __name__ == '__main__':
    import rule
    rule.run_main(main, old_ids=False)
