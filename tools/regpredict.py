#!/usr/bin/env python
"""regpredict.py - which SOURCE-LEVEL event moves a scratch-register choice? (rcur2, 2026-12-07)

  python tools/regpredict.py 0xADDR [--src FILE] [--all] [--max N] [--global]

The c2 local pass (notes/vc6_register_allocation.md, section "LOCAL PASS: exact model (rcur2)") is a deterministic
machine with ONE piece of state besides the busy registers: the round-robin cursor over {eax, ecx, edx}.
  * the cursor is reset per function and written ONLY by a successful round-robin pick (to the entry after the register
    taken; a busy / conflicting register is passed over). Hint picks, precoloured temps, fallback picks, calls, labels
    and block ends never move it;
  * the walk is the instruction list at the time of the pass (source order of the blocks), NOT the final layout;
  * identical blocks are merged AFTER the pass (cross-jumping), so a block that exists once in the listing may have
    been walked twice.
So a scratch residue has only these source-level explanations, and this tool replays each of them on OUR local-pass log
(tools/reglog.py) and reports the ones that reproduce every mapped register of the original:

  DUP   a jump-terminated block (switch arm, return arm) that the listing shows once was written TWICE in the source:
        the extra copy is walked at another place (taking one or more cursor steps there), comes out with the same
        registers as the surviving copy and is merged away after allocation. Evidence: the block has two entry labels
        (`case A: case B:`), or two source places do the same thing. Lever: write the arm at both places.
  MOVE  a block is walked at another place than ours (source order of arms / exits; RR-STEP). Only valid if c2's layout
        puts it at the same address either way (an exit after a loop, the last arm of a switch): check with cmp.sh.
  STEP  +1: one more round-robin temp in the window (a value read twice instead of cached, a store through a fresh
        load, a one-use temp); +2 (= -1): one fewer (a value named in a local, a reused load).
For each it prints the source lines and how many unverified assumptions the prediction rests on. The conflict sets
(conflict[eax|ecx|edx], the only other input of a pick) are read from c2 itself (reglog dumps the three bitsets at
every definition), so the replay is exact for our IL: 0 assumed-free is the normal case.

The GLOBAL pass (callee-saved and cross-block values) is not replayed here: when the differing registers are not
local-pass temps the tool says so and prints the regwhatif / tiekey commands (--global runs regwhatif --target).

Validated: 0x422710 (frontend.cpp, parked since xr45/xr50/xr51): `DUP block L99 before L48` is the only 0-assumption
explanation; source `case 13:` written as its own arm before `case 14:` (merged with `case 0x27:`) = 100.00.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import localwhy as lw            # noqa: E402
import localwhy_sim as S         # noqa: E402
import reglog as rl              # noqa: E402

SCR = S.SCR


def segments(fn, defs):
    """runs of local-pass instructions ending at an unconditional jump / return; -> list of dict(first, last, defs)."""
    by_ev = {}
    for i, x in enumerate(defs):
        by_ev.setdefault(x['ev'], []).append(i)
    segs, cur, line = [], [], None
    for k, e in enumerate(fn['events']):
        if e.get('t') != 'ins':
            continue
        if line is None:
            line = e.get('line')
        cur.extend(by_ev.get(k, []))
        txt = rl.ins_text(e).strip()
        if txt.startswith('jmp') or e['op'] == 0x19e:
            segs.append(dict(line=line, defs=cur, end=e.get('line')))
            cur, line = [], None
    if cur or line is not None:
        segs.append(dict(line=line, defs=cur, end=None))
    return segs


def pick(cur, x, force_free=()):
    """one definition under cursor `cur` -> (register, new cursor, assumptions)."""
    if x['path'] != 'rr':
        return x['reg'], cur, 0
    examined = set()
    d = x['d']
    order = [SCR[(d['cur'] + k) % 3] for k in range(3)]
    if x['reg'] in order:
        examined = set(order[:order.index(x['reg']) + 1])
    conf = d.get('conf')
    if conf is not None:           # exact conflict sets dumped from c2 (reglog conflict_spec)
        x['conflict'] = {S.RN[r] for r in conf if r > 0}
        examined = set(SCR) - {S.RN[-r] for r in conf if r < 0}
    skip = x['conflict'] | x['busy_now']
    assumed = 0
    for k in range(3):
        r = SCR[(cur + k) % 3]
        if r in skip:
            continue
        if r not in examined:
            assumed += 1           # ours never tested r for this temp: assumed free and non-conflicting
        return r, (cur + k + 1) % 3, assumed
    return x['reg'], cur, 1        # fallback path: keep ours


def replay(defs, order, extra_step=None):
    """order: list of (def index, is_copy). -> (regs per position, assumptions)."""
    cur, out, assumed = 0, [], 0
    holder = {}
    for pos, (i, _copy) in enumerate(order):
        x = defs[i]
        if extra_step and extra_step[0] == pos:
            cur = (cur + extra_step[1]) % 3
        # busy registers: ours' busy set, each translated to where its holder went in this replay
        x['busy_now'] = set()
        for r in x['busy_u']:
            x['busy_now'].add(holder.get(r, r))
        r, cur, a = pick(cur, x)
        assumed += a
        if x['reg'] in SCR:
            holder[x['reg']] = r
        out.append(r)
    return out, assumed


def score(defs, order, regs):
    ok = bad = 0
    wrong = []
    for (i, copy), r in zip(order, regs):
        x = defs[i]
        if copy or x['path'] != 'rr' or x['orig'] not in SCR:
            continue
        if r == x['orig']:
            ok += 1
        else:
            bad += 1
            wrong.append(i)
    return ok, bad, wrong


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr')
    ap.add_argument('--src')
    ap.add_argument('--all', action='store_true', help='list every candidate, not only full explanations')
    ap.add_argument('--max', type=int, default=12)
    ap.add_argument('--global', dest='glob', action='store_true', help='run regwhatif --target when not local')
    a = ap.parse_args()
    addr = int(a.addr, 16)
    unit, name, line0, fn, ui, oi = lw.collect(addr, a.src)
    ud, u2o, full = lw.pair_listings(oi, ui)
    try:                                    # gpush1: callee-saved push placement (tools/pushmodel.py)
        import pushmodel
        for ln in pushmodel.push_report(ui, oi):
            print('# ' + ln)
    except Exception as ex:                 # the report is advisory: never let it stop the local replay
        print('# push report failed: %s' % ex)
    defs = lw.local_defs(fn)
    lw.map_defs(defs, ui, ud, u2o, line0)
    S.prepare(defs)
    ndiff = sum(1 for u in ud if u[0] in u2o and u2o[u[0]][1] != u[1])
    rr = [x for x in defs if x['path'] == 'rr']
    mapped = [x for x in rr if x['orig'] in SCR]
    ldiff = [x for x in defs if x['orig'] and x['orig'] != x['reg']]
    print('# 0x%x %s (%s): %d local temps (%d rr, %d mapped); scratch defs differing in the listing: %d, of them '
          'local-pass temps: %d' % (addr, name, unit, len(defs), len(rr), len(mapped), ndiff, len(ldiff)))
    base = [(i, False) for i in range(len(defs))]
    regs, _ = replay(defs, base)
    self_bad = [i for i, r in enumerate(regs) if defs[i]['path'] == 'rr' and r != defs[i]['reg']]
    if self_bad:
        print('# WARNING: replay of ours differs at defs %s (fallback / unlogged conflict): predictions less reliable'
              % self_bad[:8])
    ok0, bad0, wrong0 = score(defs, base, regs)
    print('# baseline: %d of %d mapped rr temps have the original register' % (ok0, ok0 + bad0))
    for i in wrong0:
        x = defs[i]
        print('#   L%-4d %-44s ours %s orig %s (cursor %s)' % (line0 + x['line'], rl.ins_text(x['e'])[:44], x['reg'],
                                                           x['orig'], SCR[x['d']['cur']]))
    if not bad0:
        if ndiff:
            print('VERDICT: NOT-LOCAL: the differing registers are not round-robin temps (global pass, hint or '
                  'post-pass).\n  next: python tools/tiekey.py 0x%x ; python tools/regwhatif.py src/%s --fn 0x%x ; python tools/pushmodel.py src/%s --fn 0x%x ; '
                  'python tools/localwhy.py 0x%x (POST-PASS verdict)' % (addr, unit, addr, unit, addr, addr))
            if a.glob:
                subprocess.call([sys.executable, os.path.join(HERE, 'regwhatif.py'), os.path.join('src', unit),
                                 '--fn', hex(addr), '--no-pairs'], cwd=ROOT)
        else:
            print('VERDICT: no scratch-register difference')
        return 0
    segs = segments(fn, defs)
    segs_rr = [(k, s) for k, s in enumerate(segs) if any(defs[i]['path'] == 'rr' for i in s['defs'])]
    cands = []
    flat = [(k, i) for k, s in enumerate(segs) for i in s['defs']]

    def order_with(insert_at_seg, block, copy, drop_seg=None):
        o = []
        for k, s in enumerate(segs):
            if k == insert_at_seg:
                o.extend((i, copy) for i in block)
            if k == drop_seg:
                continue
            o.extend((i, False) for i in s['defs'])
        if insert_at_seg == len(segs):
            o.extend((i, copy) for i in block)
        return o

    # DUP / MOVE
    for j, sj in segs_rr:
        for p in range(len(segs) + 1):
            if p == j or (p == j + 1):
                continue
            for kind in ('DUP', 'MOVE'):
                o = order_with(p, sj['defs'], kind == 'DUP', j if kind == 'MOVE' else None)
                regs, assumed = replay(defs, o)
                ok, bad, wrong = score(defs, o, regs)
                same = True
                if kind == 'DUP':
                    final = {i: r for (i, c), r in zip(o, regs) if not c}
                    same = all(final[i] == r for (i, c), r in zip(o, regs) if c)
                    # the surviving copy must also have the original registers where known
                if bad < bad0 and same:
                    where = ('before the block at L%d' % (line0 + segs[p]['line'])) if p < len(segs) and \
                        segs[p]['line'] is not None else 'at the end'
                    cands.append((bad, assumed, kind, 'block L%d..L%d (%d rr temps) walked %s%s' % (
                        line0 + sj['line'], line0 + (sj['end'] or sj['line']),
                        sum(1 for i in sj['defs'] if defs[i]['path'] == 'rr'), 'ALSO ' if kind == 'DUP' else '',
                        where), ok))
    # STEP
    for pos in range(len(defs)):
        if defs[pos]['path'] != 'rr':
            continue
        for k in (1, 2):
            regs, assumed = replay(defs, base, (pos, k))
            ok, bad, wrong = score(defs, base, regs)
            if bad < bad0:
                x = defs[pos]
                prev = next((defs[q] for q in range(pos - 1, -1, -1) if defs[q]['path'] == 'rr'), None)
                cands.append((bad, assumed, 'STEP', '%s between L%s and L%d (%s)' % (
                    'one MORE rr temp' if k == 1 else 'one FEWER rr temp',
                    (line0 + prev['line']) if prev else 'start', line0 + x['line'], rl.ins_text(x['e'])[:36].strip()),
                    ok))
    order_kind = {'DUP': 0, 'MOVE': 1, 'STEP': 2}
    cands.sort(key=lambda c: (c[0], c[1], order_kind[c[2]]))
    seen, shown = set(), 0
    full_n = sum(1 for c in cands if c[0] == 0)
    print('# %d candidate events, %d reproduce every mapped register' % (len(cands), full_n))
    for bad, assumed, kind, text, ok in cands:
        if bad and not a.all and full_n:
            break
        key = (kind, text)
        if key in seen:
            continue
        seen.add(key)
        print('%-8s %-5s %s  [%d/%d mapped ok, %d assumed-free]' % ('EXPLAINS' if not bad else 'partial', kind, text,
                                                                    ok, ok + bad, assumed))
        shown += 1
        if shown >= a.max:
            break
    if not full_n:
        # two STEP events (0x467ff0 class): every pair of positions / amounts
        rrpos = [p for p in range(len(defs)) if defs[p]['path'] == 'rr']
        pairs = []
        for ai, pa in enumerate(rrpos):
            for ka in (1, 2):
                for pb in rrpos[ai + 1:]:
                    for kb in (1, 2):
                        cur, out, assumed, holder = 0, [], 0, {}
                        for pos in range(len(defs)):
                            x = defs[pos]
                            if pos == pa:
                                cur = (cur + ka) % 3
                            if pos == pb:
                                cur = (cur + kb) % 3
                            x['busy_now'] = {holder.get(r, r) for r in x['busy_u']}
                            r, cur, a1 = pick(cur, x)
                            assumed += a1
                            if x['reg'] in SCR:
                                holder[x['reg']] = r
                            out.append(r)
                        ok, bad, wrong = score(defs, base, out)
                        if not bad:
                            pairs.append((assumed, pa, ka, pb, kb))
        # a step is only pinned down to the gap between two MAPPED temps: report distinct gaps
        def gap(p):
            prev = next((q for q in range(p - 1, -1, -1) if defs[q]['path'] == 'rr' and defs[q]['orig'] in SCR), None)
            nxt = next((q for q in range(p, len(defs)) if defs[q]['path'] == 'rr' and defs[q]['orig'] in SCR), None)
            return ((line0 + defs[prev]['line']) if prev is not None else 'start',
                    (line0 + defs[nxt]['line']) if nxt is not None else 'end')
        seen2 = set()
        for assumed, pa, ka, pb, kb in sorted(pairs):
            key = (gap(pa), ka, gap(pb), kb)
            if key in seen2 or gap(pa) == gap(pb):
                continue
            seen2.add(key)
            print('EXPLAINS 2xSTEP %s in L%s..L%s AND %s in L%s..L%s  [%d assumed-free]' % (
                'one MORE' if ka == 1 else 'one FEWER', key[0][0], key[0][1],
                'one MORE' if kb == 1 else 'one FEWER', key[2][0], key[2][1], assumed))
            if len(seen2) >= a.max:
                break
        if seen2:
            print('VERDICT: LOCAL, two events (windows are bounded by the nearest temps mapped to the original).')
            return 0
        print('VERDICT: no single local event explains the residue: two events (python tools/localwhatif.py src/%s '
              '0x%x), a conflict difference (a precoloured register live across the temp: call / shift / idiv / '
              'thiscall position) or a global range first (python tools/tiekey.py 0x%x)' % (unit, addr, addr))
    else:
        print('VERDICT: LOCAL. Read: DUP = write the arm twice (two labels / two returns of the same statement); '
              'MOVE = source order of the block (check layout); STEP = add / remove one rr temp in the window. '
              'Prefer the candidate with 0 assumed-free and a natural source reading; confirm with tools/cmp.sh.')
    return 0


if __name__ == '__main__':
    sys.exit(main())
