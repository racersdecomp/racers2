#!/usr/bin/env python
"""prilever.py - given a register-priority GAP, propose the cheapest source lever that closes it (res4, 2026-11-29).

  python tools/prilever.py src/unit.cpp --fn 0xADDR [--variant SPEC.py NAME] [--top N] [--gap W:L:G]

Input: the two facts c2 decides a register swap by (notes/vc6_register_allocation.md "Priority"):
  priority(R) = sum over blocks b where R is referenced of N_b x 2^depth(b) x cost_b(R)
              - sum over blocks b that R lives through unreferenced of N_b x 2^depth(b)
and the pair whose pop order must flip: W (popped first, wrong register; must DROP) and L (must RISE), gap G
(from tools/regwhatif.py NEEDED lines; --gap W:L:G overrides, e.g. --gap k4#7:k5#6:19).
It runs regwhatif (NEEDED) and regprio --nb (per-block N_b and every range's per-block term) on the same compile, then
prices every lever family with the formula and prints those whose predicted swing >= G, cheapest first:

  SPLIT    (code-neutral, measured res4 0x45de20 -36) the value W carries into a LATER region (after its last loop, a
           trailing if) moves to a new named variable that is then modified there (`int len = n;` + loop on len, or a
           file-local inline helper taking it by value). The copy is coalesced only AFTER the priorities are taken, so
           W loses all its terms in that region. A plain copy that is never modified does not split (copy-propagated).
           Swing = W's terms in the suffix (blocks after the cut) minus the copy's own reference (~2 x N_b x w).
  NB+1     (code-neutral, deep10 G-new2) name a value in a local inside block b (`T v = expr;` used once there)
           - ONLY a value that is not already an IL value: res4 measured 7 aliases (call result, *p load, CSE value,
           member address) on 0x45de20 / 0x4b85a0: priorities unchanged:
           +1 N_b. Every range referenced in b gains w x cost_b, every range live through b loses w.
           Swing for the pair = w x (cost_b(L) + [L referenced or live]) - w x (cost_b(W) + [W live]) with sign rules.
  NB-1     the reverse: un-name a local value used only in block b (inline the expression).
  BLOCK    (code-neutral, deep10 G-new) an if / else (or ternary / own local) whose arm is an empty copy after
           coalescing adds a block of ~2 values at depth d: every range live through it pays 2 x w. Placed where W is
           live and L is not (or the reverse to remove one). Swing = 2 x w.
  REF+/-   (CHANGES CODE: only when the original has that instruction) one more / one fewer operand of L / W in b:
           2 x N_b x w (+ N_b x w if it was the only reference: the live-through penalty goes).
Every row names the block, its depth, N_b, the source lines c2 attributed to it (from regwhatif's CONTRIBUTIONS), and
the predicted gap after the edit. Predictions are first-order (N_b of other ranges, rounds and the pick scores are not
re-simulated): verify each with tools/tiekey.py --src FILE / regwhatif --variant before writing it in.
"""
import argparse, os, re, subprocess, sys

TOOLDIR = os.path.dirname(os.path.abspath(__file__))


def run(cmd):
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True,
                       errors='replace')
    return p.stdout


def parse_nb(txt):
    """regprio --nb output -> (depth{b}, nb{b}, ranges{name: {b: (term, cost or None)}}, pri{name})"""
    depth, nb, ranges, pri = {}, {}, {}, {}
    cur = None
    for line in txt.splitlines():
        m = re.match(r'#\s+blk\(depth\)=N_b\s*:\s*(.*)', line)
        if m and depth:
            continue                                # later round: keep round 1's N_b
        if m:
            for b, d, n in re.findall(r'(\d+)\(d(\d+)\)=(\d+)', m.group(1)):
                depth[int(b)] = int(d); nb[int(b)] = int(n)
            continue
        m = re.match(r'\s{2}(\S+(?: \S+)?)\s+[0-9a-f]+\s+pri\s+(-?\d+)', line)
        if m:
            name = m.group(1).strip()
            k = name; i = 2
            if name in ranges and not name.startswith('const'):
                cur = None                          # later round: keep the first round's terms
                continue
            while k in ranges:                      # several 'const 0' pieces
                k = '%s~%d' % (name, i); i += 1
            cur = k; ranges[cur] = {}; pri[cur] = int(m.group(2))
            continue
        if cur and re.match(r'\s{4,}\d+:', line):
            for b, t, c in re.findall(r'(\d+):([+-]\d+)(?:\(c(\d+)\))?', line):
                ranges[cur][int(b)] = (int(t), int(c) if c != '' else None)
    return depth, nb, ranges, pri


def parse_needed(txt):
    need = re.findall(r'NEEDED: (\S+) priority ([+-]\d+) \((-?\d+) -> (-?\d+)\)', txt)
    for w, l, g in re.findall(r'CROSS-ROUND: (\S+) \(round.*?must pop after (\S+) \(round.*?: lower \S+ by (\d+)', txt):
        need += [(l, '+' + g, '0', '0'), (w, '-' + g, '0', '0')]
    lines = {}
    for f, ln, b in re.findall(r'^\s+(\S+?):(\d+)\s+blk\s+(\d+)\(', txt, re.M):
        lines.setdefault(int(b), set()).add(int(ln))
    return need, lines


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit'); ap.add_argument('--fn', required=True)
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'))
    ap.add_argument('--gap', help='W:L:G override (W must drop, L must rise, G = points needed)')
    ap.add_argument('--top', type=int, default=12)
    a = ap.parse_args()
    var = ['--variant'] + a.variant if a.variant else []
    rw = run([sys.executable, os.path.join(TOOLDIR, 'regwhatif.py'), a.unit, '--fn', a.fn, '-v'] + var)
    rp = run([sys.executable, os.path.join(TOOLDIR, 'regprio.py'), a.unit, '--fn', a.fn, '--nb', '--quiet', '--round', '0'] + var)
    depth, nb, ranges, pri = parse_nb(rp)
    need, blines = parse_needed(rw)
    if a.gap:
        W, L, G = a.gap.split(':'); G = int(G)
    else:
        ups = [(n, int(d)) for n, d, _, _ in need if int(d) > 0]
        downs = [(n, -int(d)) for n, d, _, _ in need if int(d) < 0]
        m = re.search(r'^# TARGET \(round \d+\): (.*)$', rw, re.M)
        wrong = re.findall(r'(\S+) \S+ -> \S+', m.group(1)) if m else []
        if ups and not downs:                       # one-sided NEEDED: the other wrong range of the round
            o = [r for r in wrong if r != ups[0][0]]
            if o:
                downs = [(o[0], ups[0][1])]
        if downs and not ups:
            o = [r for r in wrong if r != downs[0][0]]
            if o:
                ups = [(o[0], downs[0][1])]
        if not ups or not downs:
            print('no NEEDED pair from regwhatif (verdict below); use --gap W:L:G')
            print('\n'.join(l for l in rw.splitlines() if re.match(r'(VERDICT|EDITS|NEEDED|# TARGET)', l)))
            return 1
        L, G = ups[0]; W = downs[0][0]
    if W not in ranges or L not in ranges:
        print('range %s or %s not in the regprio --nb table (have: %s)' % (W, L, ', '.join(sorted(ranges))))
        return 1
    print('# %s: W=%s (pri %d) must drop below L=%s (pri %d); gap %d' % (a.fn, W, pri[W], L, pri[L], G))
    rows = []

    def ln(b):
        s = sorted(blines.get(b, ()))
        return ('lines ' + ','.join(map(str, s))) if s else 'lines ?'

    wt, lt = ranges[W], ranges[L]
    blocks = sorted(nb)
    for b in blocks:
        w = 1 << depth[b]
        wref = b in wt and wt[b][1] is not None
        lref = b in lt and lt[b][1] is not None
        wlive = b in wt
        llive = b in lt
        wc = wt[b][1] if wref else 0
        lc = lt[b][1] if lref else 0
        # NB+1: referenced ranges gain w*cost, live-through ranges lose w
        dl = (w * lc if lref else (-w if llive else 0))
        dw = (w * wc if wref else (-w if wlive else 0))
        sw = dl - dw
        if sw > 0:
            rows.append((1, -sw, 'NB+1', b, sw, 'name a sub-expression that is NOT yet its own IL value (folded into an address / memory operand); aliases of a load, call result or CSE value add nothing (res4)'))
        if nb[b] > 1 and -sw > 0:
            rows.append((1, sw, 'NB-1', b, -sw, 'un-name a local value used only in this block'))
        # BLOCK: a new ~2-value block where W is live and L is not
        if wlive and not llive and not wref:
            rows.append((1, -2 * w, 'BLOCK', b, 2 * w, 'if/else or ternary with an empty-after-coalescing arm next to this block (W live, L not)'))
        # REF+ of L / REF- of W (code changes)
        if llive or lref:
            s = 2 * nb[b] * w + (0 if lref else nb[b] * w)
            rows.append((3, -s, 'REF+L', b, s, 'one more operand reading L here (CHANGES CODE)'))
        if wref and wc >= 2:
            s = 2 * nb[b] * w - (nb[b] * w if wc == 2 else 0)
            rows.append((3, -s, 'REF-W', b, s, 'one fewer operand of W here (CHANGES CODE)'))
    # SPLIT: suffix of W after a cut block where L is no longer live
    for k in blocks:
        suf = [b for b in blocks if b > k]
        if not suf or any(b in lt for b in suf):
            continue
        tail = sum(wt[b][0] for b in suf if b in wt)
        if tail <= 0:
            continue
        first = min(b for b in suf if b in wt) if any(b in wt for b in suf) else None
        if first is None:
            continue
        copy = 2 * nb[first] * (1 << depth[first])
        s = tail - copy
        if s > 0:
            rows.append((0, -s, 'SPLIT', first, s,
                         'from block %d on, carry W in a new variable that is modified there (copy at block %d)' % (first, first)))
            break
    rows.sort()
    hit = [r for r in rows if r[4] >= G]
    near = [r for r in rows if r[4] < G]
    print('# levers whose predicted swing closes the gap (cheapest family first: SPLIT/NB/BLOCK code-neutral, REF changes code):')
    for fam_rank, _, fam, b, s, what in hit[:a.top]:
        print('  %-6s blk %3d(d%d) N_b %2d swing %+4d -> gap %+d  %s; %s' % (fam, b, depth[b], nb[b], s, G - s, ln(b), what))
    if not hit:
        print('  (none alone)')
    print('# partial levers (combine; first-order sums):')
    for fam_rank, _, fam, b, s, what in sorted(near, key=lambda r: (r[0], -r[4]))[:a.top]:
        print('  %-6s blk %3d(d%d) N_b %2d swing %+4d  %s; %s' % (fam, b, depth[b], nb[b], s, ln(b), what))
    return 0


if __name__ == '__main__':
    sys.exit(main())
