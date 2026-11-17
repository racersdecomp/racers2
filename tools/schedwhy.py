#!/usr/bin/env python
"""schedwhy.py 0xADDR [--all] [--verbose] | --list FILE | --selftest      (worker cmp11, 2026-11-17)

Sub-classifies the SCHEDULING divergences that tools/firstdiff.py reports for one function, using GROUND TRUTH from the
compiler: tools/schedlog.py logs c2's scheduler for OUR build of the function (pre-schedule order, dependence edges,
priorities) and tools/schedsim.py replays it (exact on our builds: see --selftest). For every SCHEDULING cluster the
original's order is turned into a target order of our nodes and explained by the first hypothesis that the replay
confirms:

  CROSS-BARRIER   a call / jump / label lies inside the moved range, or the instructions sit in different scheduler
                  windows. The list scheduler never moves anything across those (barrier edges), so this is NOT the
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
    for a, b, n in sm.get_matching_blocks():
        for k in range(n):
            out[fr.ins[b + k].va] = ref[a + k]
    return out, len(A), len(B)


def regtokens(ops):
    return [PARENT.get(r, r) for r in RX.findall(ops)]


def shape(mn, ops):
    s = RX.sub('R', ops)
    s = re.sub(r'\[(R) [+-] (0x[0-9a-f]+|\d+)\]', lambda m: m.group(0), s)
    return mn + ' ' + s


def match_or(O, R):
    """orig instruction index -> ours instruction index (same instruction up to register / slot names)."""
    used = set()
    out = []
    regdiff = False
    for (ova, (omn, oops)) in O:
        best = None
        for j, (rva, (rmn, rops)) in enumerate(R):
            if j in used or rmn != omn:
                continue
            sc = 3 if rops == oops else (2 if shape(omn, oops) == shape(rmn, rops) else
                                         (1 if fd.STK_RE.sub('S', RX.sub('R', oops)) == fd.STK_RE.sub('S', RX.sub('R', rops)) else 0))
            if best is None or sc > best[0]:
                best = (sc, j)
        if best is None or best[0] == 0:
            return None, False
        used.add(best[1])
        out.append(best[1])
        if best[0] < 3 and regtokens(oops) != regtokens(R[best[1]][1][1]):
            regdiff = True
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
    return '%s %s <- %s' % (sl.OPN.get(n['op'], 'op%x' % n['op']), ', '.join(o['text'] for o in n['dsts']),
                           ', '.join(o['text'] for o in n['srcs']))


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


def explain(w, target, cl_nodes, t, verbose=False):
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
    for order in (None, {p: k for k, p in enumerate(target)}):
        w2 = reprio(w, drop=[(e[0], e[1]) for e in viol])
        if ss.replay(w2, t, order=order) == target:
            if true_dep and not mem:
                return 'REGISTER', 'the original\'s order breaks a true register dependence of ours: ' + '; '.join(names[:3])
            if mem:
                return 'ALIAS-OURS', 'without our memory dependence the replay gives the original\'s order: ' + '; '.join(names[:3])
            return 'FALSE-DEP-OURS', 'without our register anti/output dependence the replay gives the original\'s order: ' + '; '.join(names[:3])
    kind = 'REGISTER' if true_dep and not mem else ('ALIAS-OURS?' if mem else 'FALSE-DEP-OURS?')
    return 'UNEXPLAINED', 'the original\'s order violates %d dependence(s) of ours (%s) but dropping them does not reproduce it: %s' % (
        len(viol), kind, '; '.join(names[:3]))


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
    vmap, na, nb = map_nodes(wins, fr)
    t = ss.tables(tp.BIN)
    first_other = {}        # window -> earliest non-scheduling cluster position (ours) inside it
    for c in clusters:
        if c['cls'] == 'SCHEDULING' or not c['R']:
            continue
        for va, _ in c['R']:
            if va in vmap:
                wi = vmap[va][0]
                first_other.setdefault(wi, va)
                break
    for c in sch:
        O, R = c['O'], c['R']
        num = c['n'] + 1
        if any(p[0] == 'call' or p[0].startswith('j') or p[0].startswith('ret') for _, p in O + R):
            res.append((num, 'CROSS-BARRIER', 'a call / jump lies inside the moved range (the scheduler never crosses it)'))
            continue
        mo, regdiff = match_or(O, R)
        if mo is None:
            res.append((num, 'UNMAPPED', 'orig / ours instructions do not pair one to one'))
            continue
        refs = [vmap.get(va) for va, _ in R]
        if any(r is None for r in refs):
            res.append((num, 'UNMAPPED', '%d of %d instruction(s) not found among the scheduler nodes' % (
                sum(1 for r in refs if r is None), len(refs))))
            continue
        if len(set(r[0] for r in refs)) > 1:
            res.append((num, 'CROSS-BARRIER', 'the moved instructions sit in different scheduler windows (label / jump between)'))
            continue
        wi = refs[0][0]
        w = wins[wi]
        cl_nodes = [r[1] for r in refs]
        final = w['picks']
        pos = sorted(final.index(p) for p in cl_nodes)
        target = list(final)
        for slot, oi in zip(pos, range(len(O))):
            target[slot] = cl_nodes[mo[oi]]
        if target == final:
            res.append((num, 'UNMAPPED', 'the original\'s order maps onto our own order (aligner artefact)'))
            continue
        if regdiff:
            res.append((num, 'REGISTER', 'the moved instructions use other registers than the original\'s (the scheduler '
                                         'sees physical registers: settle the allocation first, tools/regprio.py)'))
            continue
        fo_va = first_other.get(wi)
        verdict, text = explain(w, target, cl_nodes, t, verbose)
        if verdict == 'UNEXPLAINED' and fo_va is not None and fo_va < R[0][0]:
            verdict, text = 'KNOCK-ON', 'an earlier non-scheduling difference at ours 0x%x is in the same window; ' % fo_va + text
        res.append((num, verdict, 'window %d: ' % wi + text))
        if verbose:
            pre = sorted(final, key=lambda p: w['nodes'][p]['order'])
            tp_ = {p: k for k, p in enumerate(target)}
            print('   window %d (pre-schedule order; fin = ours, orig = original\'s position):' % wi)
            for k, p in enumerate(pre):
                n = w['nodes'][p]
                print('     %2d fin %2d orig %2d  h%-2d %s line %-4d %s%s' % (
                    k, final.index(p), tp_[p], n['height'], 'L' if n['f3a'] & 1 else ' ', n['line'], ntext(n),
                    '   <<' if p in cl_nodes else ''))
    return res


LEVER = {
    'CROSS-BARRIER': 'not the scheduler: IL order. Statement order / named local before the call or branch (S1-S4, C1, Q7)',
    'REGISTER': 'allocation knock-on (Q5, Q8): tools/regprio.py first',
    'PRE-ORDER': 'statement / expression order (S1, S2, Q9)',
    'ALIAS-OURS': 'we have a may-alias the original lacks: one base pointer, no reference / helper pointer (Q6, Q10)',
    'FALSE-DEP-OURS': 'register reuse in ours (Q5)',
    'ALIAS-ORIG': 'the original has a dependence we lack: second pointer / reference / inline helper `this` (Q6, S18, Q10)',
    'KNOCK-ON': 'fix the earlier difference in the window first',
    'UNEXPLAINED': 'no single-step hypothesis; read the window (tools/schedlog.py)',
    'UNMAPPED': 'read the window by hand (tools/schedlog.py)',
    'ARTEFACT': 'not a scheduling difference',
}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--verbose', '-v', action='store_true', help='print the window of every explained cluster')
    ap.add_argument('--list', help='file with one address per line (first column): tally over all')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return sl.selftest()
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
    sys.exit(main())
