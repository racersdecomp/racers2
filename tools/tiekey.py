#!/usr/bin/env python
"""tiekey.py - on a register-only row: is the wrong register a TIE (statement order can fix it) or not? (cx21)

  python tools/tiekey.py [src/unit.cpp] --fn 0xADDR [-v] [--src FILE]     # one function, full report
  python tools/tiekey.py --batch LIST --out F.tsv [--jobs N]             # LIST: lines starting 0xADDR; one row each
  python tools/tiekey.py --keymodel F.tsv                                # tie-key model accuracy over a batch
  python tools/tiekey.py --force-ties [--fn 0xADDR | --batch LIST] [--out F.tsv] [--jobs N] [--depth 2] [--cap N]
        # op223: run every equal-priority exchange in the REAL c2 and score it (no target registers needed)

Builds on tools/regwhatif.py (same logger compile, same replay of c2's global colouring, same target vote). What it
adds: c2 pops ranges by priority, and among EQUAL priorities by the tie key (+0x40: ordinal of the range's last
definition in a blocks-forward / instructions-backward walk; larger first; then later insertion first). So for the
first colouring round whose result is not the original's:
  TIE      exchanging the pop order of two (or a permutation of a few) EQUAL-priority ranges makes the replay give the
           original's registers. Printed: the ranges, their keys, their definition lines, and which range's last
           definition must move (LATER block, or EARLIER inside the same block) for the order to flip.
  UNEQUAL  only a priority CHANGE does it (the smallest one is printed with the range it must overtake and both
           ranges' counted references by line): statement order cannot fix it; a count / block / type fact is off.
  CANNOT   no single exchange or priority change of the round gives the target (split, reload, two changes).
  LOCAL    every global range already has the original's register: the difference is in the local pass (scratch
           temporaries, round-robin cursor). The tie key does not apply; the first differing source line is printed.
           Statement order still moves these (tools/regscreen_il.py --kinds movestmt searches it).
  NO-CHANGE / UNKNOWN-TARGET / MODEL-MISMATCH / NO-DATA as in regwhatif.
`--force-ties` needs no target vote (the analysis above says UNKNOWN-TARGET when an inline line is shared by several
ranges). For every colouring round and every group of ranges inserted in it with equal priority it re-orders the group
(each exchange of two, each move of one range to another place) by writing the group's own tie keys in the new order at
the ranges' list insertions (c2force, the w<hit>:mcx+40 action), compiles in the real c2 and scores the object. Orders
the replay says give the same registers are skipped when the replay reproduces our round. Verdict per row:
  REAL-TIE     a forced order reaches 100 (or 100 effective)      TIE-PART  a forced order scores higher, not 100
  NO-TIE       every order that changes a register scores <= ours  NO-GROUP  no equal-priority group can change anything
--spilled runs only the orders that move a range the round left WITHOUT a register (the replay cannot judge those).
--depth 2 repeats from the best gaining order with one more re-order (two independent ties).
`--keymodel` compares, for every pair of ranges of a round with different logged keys, the key order computed from
the logged definitions (last block, then position inside it) with the logged +0x40: the honest accuracy of the
reading "last definition in the later block wins; inside one block the earlier one wins".
"""
import argparse
import itertools
import json
import os
import re
import shutil
import sys
import threading
import lr2paths
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import regwhatif as rw      # noqa: E402
import tiepredict as tp     # noqa: E402

REG = rw.REG


def refs_of(log, r, k):
    """(round record, counted references) of range k as seen in round r: a range inserted in an earlier priority pass
    is not walked again by the later ones, so fall back to the latest pass that has it."""
    for i in range(min(r, len(log['rounds']) - 1), -1, -1):
        if log['rounds'][i]['refs'].get(k):
            return log['rounds'][i], log['rounds'][i]['refs'][k]
    return log['rounds'][r], []


def key_model(log, segs):
    """-> Counter of (hypothesis, 'ok'/'bad', 'cross'/'same') over pairs of ranges with different logged keys."""
    c = Counter()
    for s in segs:
        info = {}
        seen = set()
        for k, n in s['nodes'].items():
            rnd, rf = refs_of(log, n.round, k)
            if rnd is not log['rounds'][n.round]:
                continue
            blocks = rnd['blocks']
            defs = [x for x in rf if x['kind'] == 'def']
            if not defs:
                continue
            lastb = max(blocks[x['bi']][0] for x in defs)
            inb = [x for x in defs if blocks[x['bi']][0] == lastb]
            info[k] = (n.tie, lastb, min(x['q'] for x in inb), max(x['q'] for x in inb), min(x['line'] for x in inb),
                       max(x['bi'] for x in defs))
        for a, b in itertools.combinations(sorted(info), 2):
            ta, tb = info[a][0], info[b][0]
            if ta == tb:
                continue
            big = ta > tb
            if info[a][1] != info[b][1]:
                c[('block', 'ok' if (info[a][1] > info[b][1]) == big else 'bad', 'cross')] += 1
                c[('passorder', 'ok' if (info[a][5] > info[b][5]) == big else 'bad', 'cross')] += 1
                continue
            for name, i, sense in (('qmin-earlier', 2, -1), ('qmax-earlier', 3, -1), ('line-earlier', 4, -1)):
                if info[a][i] == info[b][i]:
                    c[(name, 'eq', 'same')] += 1
                else:
                    c[(name, 'ok' if ((info[a][i] < info[b][i]) == big) else 'bad', 'same')] += 1
    return c


SCR = ('eax', 'ecx', 'edx')


def align2(ours, orig):
    """aligned instructions (register-abstracted): [(mnemonic, our regs, orig regs, our line)] in listing order"""
    import difflib
    ok = [rw.norm(t) for t, _ in ours]
    gk = [rw.norm(t) for t, _ in orig]
    sm = difflib.SequenceMatcher(None, [k for k, _ in ok], [k for k, _ in gk], autojunk=False)
    out = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag != 'equal':
            continue
        for a, b in zip(range(i1, i2), range(j1, j2)):
            if len(ok[a][1]) == len(gk[b][1]):
                out.append((ok[a][0][0], ok[a][1], gk[b][1], ours[a][1] or 0))
    return out


def local_class(al):
    """what kind of difference the aligned register pairs show, from the listing alone.
    -> (class, text, first line, last line)
    CMPSWAP    every differing instruction is a cmp with its two registers exchanged (rule G67)
    SWAP       the differing run ENDS: later scratch registers agree again, so both builds handed out the same
               number of temporaries (round-robin eax ecx edx, rule G4) in another ORDER -> statement order
    SHIFT      the differing run lasts to the end of the function: one build defines one temporary more -> a
               count fact (a value named or not, a type conversion), not order"""
    diff = [i for i, (mn, ra, rb, ln) in enumerate(al) if ra != rb]
    if not diff:
        return 'NONE', '', 0, 0
    if all(al[i][0] == 'cmp' and len(al[i][1]) == 2 and al[i][1] == al[i][2][::-1] for i in diff):
        return 'CMPSWAP', 'only compares with their two register operands exchanged: exchange the operands of that ' \
            '== / != in the source (rule G67)', al[diff[0]][3], al[diff[-1]][3]
    first, last = diff[0], diff[-1]
    after = [i for i in range(last + 1, len(al)) if any(r in SCR for r in al[i][1])]
    x = next((a for a, b in zip(al[first][1], al[first][2]) if a != b), None)
    y = next((b for a, b in zip(al[first][1], al[first][2]) if a != b), None)
    step = ''
    if x in SCR and y in SCR:
        d = (SCR.index(y) - SCR.index(x)) % 3
        step = ('the original has handed out one MORE temporary before this point: a statement that defines a '
                'temporary and stands AFTER line %d in ours comes BEFORE it in the original' if d == 1 else
                'the original has handed out one FEWER temporary before this point: a statement that defines a '
                'temporary and stands BEFORE line %d in ours comes AFTER it in the original') % al[first][3]
    lines = sorted({al[i][3] for i in diff if al[i][3]})
    lo, hi = (lines[0], lines[-1]) if lines else (0, 0)
    if len(after) >= 3:
        return 'SWAP', 'differing run of %d instruction(s), lines %d-%d, then the scratch registers agree again ' \
            '(%d later instructions): same number of temporaries in another order. %s' % (
                len(diff), lo, hi, len(after), step), lo, hi
    return 'SHIFT', 'the registers differ from line %d to the end of the aligned code: one build defines one ' \
        'temporary more (a value named / not named, a conversion): a count fact, not order. %s' % (lo, step), lo, hi


def defs_of(rnd, k, base, unitname):
    rnd, rf = refs_of(rnd['log'], rnd['idx'], k)
    blocks = rnd['blocks']
    out = []
    for x in rf:
        out.append((blocks[x['bi']][0], x['q'], base + x['line'] - 1, x['kind'], x['cost']))
    return out


def describe(rnd, k, n, base, srcl, unitname, tgt=None):
    ds = defs_of(rnd, k, base, unitname)
    dd = [d for d in ds if d[3] == 'def']
    last = None
    if dd:
        lb = max(d[0] for d in dd)
        last = min((d for d in dd if d[0] == lb), key=lambda d: d[1])
    lines = sorted({d[2] for d in ds})
    txt = '%-8s pri %4d key %3x refs %2d reg %-3s%s' % (
        n.desc, n.pri, n.tie, n.refs, REG.get(n.reg, '-'), (' -> ' + REG.get(tgt, '?')) if tgt and tgt != n.reg else '')
    if last:
        ln = last[2]
        txt += '  last def %s:%d (blk %d) `%s`' % (unitname, ln, last[0],
                                                  srcl[ln - 1].strip()[:50] if 0 < ln <= len(srcl) else '')
    else:
        txt += '  no definition logged (parameter / live-in); lines %s' % ','.join(map(str, lines[:6]))
    return txt, last, lines


def analyse(unit, addr, tmp=None, verbose=False, srcfile=None, target_src=None):
    own = tmp is None
    if own:
        tmp = rw.compile_unit(srcfile or unit)
    textpath = srcfile or unit
    filt = rw.fn_match(textpath, addr)[0]
    try:
        filt = rw.narrow(tmp, filt, textpath, addr)
        log = rw.parse_log(tmp, filt)
        segs = rw.build_rounds(log)
        ours = rw.parse_ours(rw.our_body(tmp, filt))
    finally:
        if own and not os.environ.get('REGWHATIF_KEEP'):
            shutil.rmtree(tmp, ignore_errors=True)
    out = []
    P = out.append
    res = dict(addr=addr, unit=os.path.basename(unit), verdict=None, detail='', out=out, keymodel=Counter(), pairs=[])
    base = rw.brace_line(textpath, addr)
    srcl = open(textpath, encoding='latin-1').read().split('\n')
    un = os.path.basename(unit)
    if not segs or not ours:
        res['verdict'] = 'NO-DATA'
        P('VERDICT NO-DATA: no global colouring logged for 0x%x' % addr)
        return res
    res['keymodel'] = key_model(log, segs)
    if target_src:
        t2 = rw.compile_unit(target_src, tag='tkt')
        try:
            f2 = rw.narrow(t2, rw.fn_match(target_src, addr)[0], target_src, addr)
            orig = rw.parse_ours(rw.our_body(t2, f2))
        finally:
            shutil.rmtree(t2, ignore_errors=True)
    else:
        orig = rw.parse_orig(addr)
    pairs, matched, no, ng = rw.align(ours, orig)
    lc = local_class(align2(ours, orig))
    res['local'] = lc[0]
    mism = Counter((x, y) for x, y, _ in pairs if x != y)
    res['diffpairs'] = sum(mism.values())
    P('# %s 0x%x: %d round(s); ours %d / orig %d instructions, %d aligned; %d register pairs differ%s' % (
        log['name'], addr, len(segs), no, ng, matched, sum(mism.values()),
        (': ' + ', '.join('%s->%s x%d' % (a, b, c) for (a, b), c in mism.most_common(6))) if mism else ''))
    first_bad = None
    for r0 in log['rounds']:
        r0['log'] = log
    for s in segs:
        rnd = log['rounds'][s['r']]
        lines = {k: {base + x['line'] - 1 for x in refs_of(log, s['r'], k)[1]} for k in s['nodes']}
        s['tgt'] = rw.targets(s['nodes'], lines, pairs)
        s['chk'] = rw.check_round(s)
        for k, (t, v, src) in s['tgt'].items():
            if t is not None and t != s['nodes'][k].reg and first_bad is None:
                first_bad = s
    fl = [(ln, x, y) for x, y, ln in pairs if x != y and ln]
    if verbose:
        for s in segs:
            rnd = log['rounds'][s['r']]
            P('# round %d (%d pops)' % (s['r'] + 1, len(s['order'])))
            for k in s['order']:
                t, v, src = s['tgt'].get(k, (None, Counter(), ''))
                n = s['nodes'][k]
                P('   ' + describe(rnd, k, n, base, srcl, un, t)[0] + '  votes ' +
                  ' '.join('%s:%d' % x for x in v.items()) + ' (%s)' % src)
                if n.pick:
                    P('        avail {%s} score %s' % (' '.join(REG.get(x, str(x)) for x in sorted(n.pick[0])),
                                                     ' '.join('%s=%d' % (REG[x], n.score[x]) for x in rw.TABLE if n.score and n.score[x])))
    if first_bad is None:
        if not mism:
            res['verdict'] = 'NO-CHANGE'
            P('VERDICT NO-CHANGE: no register pair differs in the alignment (the residue is not register choice)')
            return res
        dregs = {a for a, b in mism}
        # a range whose register differs somewhere and whose line vote is unknown OR contested (several registers
        # voted: its references share source lines with other ranges, e.g. all inside one inline header line) has
        # no trustworthy target: the majority can simply be ours (cs1: 0x4fb080 votes esi:6 edi:2 on one line).
        def _vague(s2, k):
            t = s2['tgt'].get(k, (None, Counter(), ''))
            return t[0] is None or len(t[1]) > 1
        unk = sorted({n.desc for s2 in segs for k, n in s2['nodes'].items() if n.reg in REG and
                      REG[n.reg] in dregs and _vague(s2, k)})
        scr = all(a in ('eax', 'ecx', 'edx') and b in ('eax', 'ecx', 'edx') for a, b in mism)
        res['verdict'] = 'CMPSWAP' if lc[0] == 'CMPSWAP' else 'UNKNOWN-TARGET' if unk else 'LOCAL-' + lc[0]
        # a->b xN with b->a xN on ONE source line: two operands / reloads in the other order (x87 operand order,
        # reload order at a block exit), or a tie of ranges whose refs share that line (cs1: 0x477830 0x4da240 order; 0x4fb080 tie)
        sym = all(mism[(b, a)] == c for (a, b), c in mism.items()) and lc[2] == lc[3] and lc[2]
        res['detail'] = ('ONE-LINE-SWAP (operand/reload order or an inline-line tie) ' if sym else '') + ('scratch-only ' if scr else 'mixed ') +', '.join('%s->%s x%d' % (a, b, c) for (a, b), c in mism.most_common(3)) + ' lines %d-%d' % lc[2:]
        if lc[0] == 'CMPSWAP':
            P('VERDICT CMPSWAP: ' + lc[1])
        elif unk:
            P('VERDICT UNKNOWN-TARGET: global ranges in the differing registers get mixed votes (%s); listing says %s: %s' % (
                ', '.join(unk[:6]), lc[0], lc[1]))
        else:
            P('VERDICT LOCAL-%s: every global range has the original\'s register; the %d differing pairs (%s) are '
              'local-pass temporaries (the tie key does not apply). %s' % (
                  lc[0], sum(mism.values()), 'scratch only' if scr else 'callee-saved involved', lc[1]))
            if lc[0] == 'SWAP':
                P('   search: python tools/regscreen_il.py UNIT.cpp:0xADDR --kinds movestmt,movexblk')
        for ln, x, y in fl[:4]:
            P('   %s:%d ours %s orig %s  `%s`' % (un, ln, x, y, srcl[ln - 1].strip()[:60] if 0 < ln <= len(srcl) else ''))
        if fl:
            res['detail'] += ' first line %d' % fl[0][0]
        return res
    s = first_bad
    nodes = s['nodes']
    c = s['chk']
    rnd = log['rounds'][s['r']]
    tgt = {k: v[0] for k, v in s['tgt'].items()}
    for k in s['order']:
        if tgt.get(k) is None and nodes[k].reg is not None:
            tgt[k] = None
    wrong = [k for k in s['order'] if tgt.get(k) is not None and tgt[k] != nodes[k].reg]
    P('# round %d: %d pops; wrong: %s' % (s['r'] + 1, len(s['order']), '; '.join(
        '%s %s->%s' % (nodes[k].desc, REG.get(nodes[k].reg), REG[tgt[k]]) for k in wrong)))
    if verbose:
        for k in s['order']:
            P('   ' + describe(rnd, k, nodes[k], base, srcl, un, tgt.get(k))[0])
    if lc[0] == 'CMPSWAP':
        res['verdict'] = 'CMPSWAP'
        res['detail'] = 'lines %d-%d' % lc[2:]
        P('VERDICT CMPSWAP: ' + lc[1])
        return res
    fwd = []
    for k in wrong:
        r2, rf = refs_of(log, s['r'], k)
        nd = [x for x in rf if x['kind'] == 'def']
        nu = [x for x in rf if x['kind'] == 'use']
        if len(nd) == 1 and len(nu) == 1 and nd[0]['bi'] == nu[0]['bi'] and nodes[k].val is None and nd[0]['line'] != nu[0]['line']:
            fwd.append((k, base + nd[0]['line'] - 1, base + nu[0]['line'] - 1))
    if fwd and len(fwd) == len(wrong):
        res['verdict'] = 'FORWARD'
        res['detail'] = '; '.join('%s def %d use %d' % (nodes[k].desc, a, b) for k, a, b in fwd)
        for k, a, b in fwd:
            P('VERDICT FORWARD: %s (%s -> %s) has ONE definition (line %d) and ONE use (line %d) in one block, yet is a '
              'global range here: other statements stand between the two. In the original the value is a temporary '
              '(local pass): write the use directly after the definition (move the statements between them out), or '
              'spell the expression at its use.' % (nodes[k].desc, REG.get(nodes[k].reg), REG[tgt[k]], a, b))
        return res
    touched = set(c['bad']) | set(c['sbad'])
    if (c['bad'] or not c['order_ok']) or (touched & set(wrong)):
        res['verdict'] = 'MODEL-MISMATCH'
        P('VERDICT MODEL-MISMATCH: the replay does not reproduce round %d of our own build (%s); nothing predicted' % (
            s['r'] + 1, ' '.join(x for x in ('commits:' + ','.join(nodes[k].desc for k in c['bad']) if c['bad'] else '',
                                             'scores:' + ','.join(nodes[k].desc for k in c['sbad']) if c['sbad'] else '',
                                             'order' if not c['order_ok'] else '') if x)))
        res['detail'] = ('C' if c['bad'] else '') + ('S' if c['sbad'] else '') + ('O' if not c['order_ok'] else '')
        return res
    nb, av0 = c['nb'], c['av0']
    order = list(s['order'])
    # ---- TIE: exchange two equal-priority ranges
    groups = defaultdict(list)
    for i, k in enumerate(order):
        if nodes[k].reg is not None:
            groups[nodes[k].pri].append(i)
    res['tiegroups'] = sum(1 for g in groups.values() if len(g) > 1)
    hits = []
    for pri, idx in groups.items():
        if len(idx) < 2:
            continue
        for i, j in itertools.combinations(idx, 2):
            o2 = list(order)
            o2[i], o2[j] = o2[j], o2[i]
            asg, _ = rw.replay(s, nb, av0, o2)
            if rw.goal_ok(s, asg, tgt):
                hits.append(((order[i], order[j]), o2))
    perm_hit = None
    if not hits:
        for pri, idx in groups.items():
            if 3 <= len(idx) <= 5:
                for pm in itertools.permutations(idx):
                    if list(pm) == idx:
                        continue
                    o2 = list(order)
                    for a, b in zip(idx, pm):
                        o2[a] = order[b]
                    asg, _ = rw.replay(s, nb, av0, o2)
                    if rw.goal_ok(s, asg, tgt):
                        perm_hit = ([order[b] for b in pm], pri)
                        break
            if perm_hit:
                break
    if hits:
        res['verdict'] = 'TIE'
        (a, b), _ = hits[0]
        for (a, b), _ in hits[:3]:
            na, nbn = nodes[a], nodes[b]
            ta, la, _ = describe(rnd, a, na, base, srcl, un, tgt.get(a))
            tb, lb, _ = describe(rnd, b, nbn, base, srcl, un, tgt.get(b))
            P('VERDICT TIE: equal priority %d; ours pops A then B, the original pops B then A.' % na.pri)
            P('   A ' + ta)
            P('   B ' + tb)
            if la and lb:
                if la[0] == lb[0]:
                    how = ('both last definitions are in blk %d: write B\'s (line %d) BEFORE A\'s (line %d), or move B\'s '
                           'into a later block' % (la[0], lb[2], la[2]))
                else:
                    how = ('A\'s last definition is in blk %d, B\'s in blk %d: B needs its last definition in a block '
                           'after blk %d (or A\'s moved up to blk %d or earlier)' % (la[0], lb[0], la[0], lb[0]))
            else:
                how = 'one of the two has no logged definition (parameter): give B a later (re)definition, or A none'
            P('   FLIP: ' + how)
            res['pairs'].append((na.desc, nbn.desc, la[2] if la else 0, lb[2] if lb else 0))
        (a, b), _ = hits[0]
        res['detail'] = '%s <-> %s pri %d; lines %s' % (nodes[a].desc, nodes[b].desc, nodes[a].pri, res['pairs'][0][2:])
        return res
    if perm_hit:
        res['verdict'] = 'TIE'
        P('VERDICT TIE (%d ranges): equal priority %d; the original pops them in the order below (larger key first: '
          'later block, or earlier in the same block).' % (len(perm_hit[0]), perm_hit[1]))
        for k in perm_hit[0]:
            P('   ' + describe(rnd, k, nodes[k], base, srcl, un, tgt.get(k))[0])
        res['detail'] = 'permutation of %d ranges at pri %d' % (len(perm_hit[0]), perm_hit[1])
        return res
    # ---- UNEQUAL: smallest priority change of one range
    pri0 = {k: nodes[k].pri for k in order}
    span = max(abs(p) for p in pri0.values()) * 2 + 10
    needed = []
    for k in order:
        if nodes[k].reg is None:
            continue
        for d in sorted(range(-span, span + 1), key=abs):
            if d == 0:
                continue
            p2 = dict(pri0)
            p2[k] += d
            asg, _ = rw.replay(s, nb, av0, rw.segment_order(s, p2), p2)
            if rw.goal_ok(s, asg, tgt):
                needed.append((abs(d), k, d))
                break
    needed.sort()
    imposs = [k for k in wrong if tgt[k] not in c['av0'].get(k, set())]
    if not needed or imposs:
        res['verdict'] = 'CANNOT'
        res['detail'] = ('target not available: %s' % ', '.join(nodes[k].desc for k in imposs)) if imposs else \
            'no single exchange / priority change'
        P('VERDICT CANNOT: %s in round %d (split / reload / two changes / local pass)' % (res['detail'], s['r'] + 1))
        for k in wrong:
            P('   ' + describe(rnd, k, nodes[k], base, srcl, un, tgt.get(k))[0])
        return res
    res['verdict'] = 'UNEQUAL'
    ad, k, d = needed[0]
    n = nodes[k]
    lo, hi = sorted((n.pri, n.pri + d))
    crossed = [j for j in order if j != k and nodes[j].reg is not None and lo <= nodes[j].pri <= hi]
    P('VERDICT UNEQUAL: statement order cannot fix it. Smallest change: %s priority %+d (%d -> %d); it must %s %s.' % (
        n.desc, d, n.pri, n.pri + d, 'overtake' if d > 0 else 'fall behind',
        ', '.join('%s (pri %d)' % (nodes[j].desc, nodes[j].pri) for j in crossed[:4]) or '?'))
    P('   priority = sum over blocks of N_b x 2^depth x cost of each counted reference. %s has one counted reference '
      'too %s (or %s one too %s): look for a value named / not named, a narrower type, a reference in a deeper loop.' % (
          n.desc, 'few' if d > 0 else 'many', nodes[crossed[0]].desc if crossed else 'its rival', 'many' if d > 0 else 'few'))
    for j in [k] + crossed[:2]:
        t, _, lines = describe(rnd, j, nodes[j], base, srcl, un, tgt.get(j))
        P('   ' + t)
        r2, rf = refs_of(log, s['r'], j)
        blocks = r2['blocks']
        per = Counter()
        for x in rf:
            b, dep, w, N = blocks[x['bi']]
            per[(base + x['line'] - 1, b, dep)] += N * w * x['cost']
        P('      refs: ' + ' '.join('L%d(blk %d d%d)%+d' % (ln, b, dep, v) for (ln, b, dep), v in sorted(per.items())[:14]))
    res['detail'] = '%s %+d (%d->%d) vs %s; gap %d' % (n.desc, d, n.pri, n.pri + d,
                                                     ','.join(nodes[j].desc for j in crossed[:2]), ad)
    res['gap'] = ad
    return res


def unit_groups(path):
    addrs = []
    for l in open(path, encoding='latin-1'):
        m = re.match(r'\s*\|?\s*(0x[0-9a-f]+)', l, re.I)
        if m:
            addrs.append(int(m.group(1), 16))
    by = defaultdict(list)
    for a in addrs:
        u = rw.unit_of(a)
        if u:
            by[u].append(a)
        else:
            print('0x%x: no unit' % a, flush=True)
    return by


def batch(path, out, jobs):
    by = unit_groups(path)
    tp.build_dbg()                         # once, before the threads race to write it (WinError 32)
    done = set()
    if os.path.exists(out):
        done = {l.split('\t')[0] for l in open(out)}
    lock = threading.Lock()
    os.makedirs(out + '.d', exist_ok=True)

    def one(item):
        u, addrs = item
        addrs = [a for a in addrs if '0x%x' % a not in done]
        if not addrs:
            return
        try:
            tmp = rw.compile_unit(u, tag='tk')
        except (SystemExit, Exception) as e:   # pylint: disable=broad-except
            with lock, open(out, 'a') as f:
                for a in addrs:
                    f.write('0x%x\t%s\tCOMPILE-FAILED\t%s\t{}\n' % (a, os.path.basename(u), str(e)[:80].replace('\n', ' ')))
            return
        try:
            for a in addrs:
                try:
                    r = analyse(u, a, tmp=tmp)
                    row = (r['verdict'], r['detail'], json.dumps({'%s|%s|%s' % k: v for k, v in r['keymodel'].items()}))
                    open(os.path.join(out + '.d', '0x%x.txt' % a), 'w').write('\n'.join(r['out']) + '\n')
                except (SystemExit, Exception) as e:   # pylint: disable=broad-except
                    row = ('FAILED', repr(e)[:120].replace('\n', ' '), '{}')
                with lock, open(out, 'a') as f:
                    f.write('0x%x\t%s\t%s\t%s\t%s\n' % ((a, os.path.basename(u)) + row))
                print('0x%x %s %s %s' % (a, os.path.basename(u), row[0], row[1]), flush=True)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

    import slots
    with slots.hold(cpu=jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        with ThreadPoolExecutor(jobs) as ex:
            list(ex.map(one, sorted(by.items())))
    c = Counter(l.split('\t')[2] for l in open(out))
    print('verdicts: ' + ', '.join('%s %d' % x for x in c.most_common()))


ORDERV = ('TIE', 'LOCAL-SWAP', 'FORWARD')
COUNTV = ('UNEQUAL', 'LOCAL-SHIFT', 'CANNOT')


def validate(path, out, jobs):
    """each row: a mutant with a KNOWN cause (expected: order / cmp / count) against its own base as the target"""
    rows = [l.rstrip('\n').split('\t') for l in open(path) if l.strip() and not l.startswith('#')]
    lock = threading.Lock()
    res = []

    def one(r):
        unit, fn, mut, basef, exp = r[:5]
        try:
            x = analyse(lr2paths.srcfile(unit), int(fn, 16), srcfile=mut, target_src=basef)
            v, d = x['verdict'], x['detail']
        except (SystemExit, Exception) as e:   # pylint: disable=broad-except
            v, d = 'FAILED', repr(e)[:100]
        got = 'order' if v in ORDERV else 'cmp' if v == 'CMPSWAP' else 'count' if v in COUNTV else 'none'
        with lock:
            res.append((unit, fn, os.path.basename(mut), exp, v, got, d))
            print('%s %s %-44s expected %-5s got %-5s (%s) %s' % (unit, fn, os.path.basename(mut)[-44:], exp, got, v, d[:70]), flush=True)

    import slots
    with slots.hold(cpu=jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        with ThreadPoolExecutor(jobs) as ex:
            list(ex.map(one, rows))
    c = Counter((r[3], r[5]) for r in res)
    for exp in sorted({r[3] for r in res}):
        n = sum(v for (e, g), v in c.items() if e == exp)
        print('expected %-5s: %d rows; right %d; said nothing %d; wrong %d' % (
            exp, n, c[(exp, exp)], c[(exp, 'none')], n - c[(exp, exp)] - c[(exp, 'none')]))
    if out:
        with open(out, 'w') as f:
            for r in res:
                f.write('\t'.join(r) + '\n')


def keymodel_report(path):
    tot = Counter()
    for l in open(path):
        f = l.rstrip('\n').split('\t')
        if len(f) >= 5:
            for k, v in json.loads(f[4]).items():
                tot[tuple(k.split('|'))] += v
    for h in sorted({k[0] for k in tot}):
        ok, bad, eq = tot[(h, 'ok', 'cross')] + tot[(h, 'ok', 'same')], tot[(h, 'bad', 'cross')] + tot[(h, 'bad', 'same')], tot[(h, 'eq', 'same')]
        print('%-14s ok %6d  bad %6d  undecided %5d  accuracy %.1f%%' % (h, ok, bad, eq, 100.0 * ok / max(1, ok + bad)))


# ---- op223: every equal-priority order in the real c2
def tie_moves(segs, cap, spilled=False):
    """-> ([(round, pri, [(node, new key)], text)], groups, moves skipped by the replay, rounds the replay misses)"""
    moves, ngroups, pruned, unmodelled = [], 0, 0, 0
    for s in segs:
        chk = rw.check_round(s)
        nodes, order = s['nodes'], s['order']
        ok = not chk['bad'] and not chk['sbad'] and chk['order_ok']
        unmodelled += not ok
        base = rw.replay(s, chk['nb'], chk['av0'], order)[0] if ok else None
        seen = {tuple(sorted((k, r or 0) for k, r in base.items()))} if ok else set()
        groups = defaultdict(list)
        for k in order:
            if nodes[k].reg is not None or spilled:     # (a range popped here can sit in the list since an earlier round)
                groups[nodes[k].ipri].append(k)
        for pri, g in groups.items():
            if len(g) < 2:
                continue
            ngroups += 1
            keys = sorted((nodes[k].tie for k in g), reverse=True)
            for i in range(1, len(keys)):           # equal keys (split pieces): make them strictly falling
                keys[i] = min(keys[i], keys[i - 1] - 1)
            if keys[-1] < 0:
                keys = [x - keys[-1] for x in keys]
            perms = {}
            for i, j in itertools.combinations(range(len(g)), 2):
                o = list(g)
                o[i], o[j] = o[j], o[i]
                perms.setdefault(tuple(o), '%s <-> %s' % (nodes[g[i]].desc, nodes[g[j]].desc))
                o = list(g)
                o.insert(i, o.pop(j))
                perms.setdefault(tuple(o), '%s before %s' % (nodes[g[j]].desc, nodes[g[i]].desc))
                o = list(g)
                o.insert(j, o.pop(i))
                perms.setdefault(tuple(o), '%s after %s' % (nodes[g[i]].desc, nodes[g[j]].desc))
            at = [order.index(k) for k in g]
            none = [k for k in g if nodes[k].reg is None]
            for o, txt in perms.items():
                # a range the round left without a register: the replay keeps that as observed, so it cannot say what
                # an order that moves it does -> run it (--spilled)
                if none and any((o.index(a) < o.index(b)) != (g.index(a) < g.index(b)) for a in none for b in g if a != b):
                    if txt.find(' <-> ') < 0 and len(g) > 3:
                        continue
                elif spilled:
                    continue
                elif ok:
                    o2 = list(order)
                    for a, k in zip(at, o):
                        o2[a] = k
                    sig = tuple(sorted((k, r or 0) for k, r in rw.replay(s, chk['nb'], chk['av0'], o2)[0].items()))
                    if sig in seen:
                        pruned += 1
                        continue
                    seen.add(sig)
                moves.append((s['r'] + 1, pri, [(nodes[k], key) for k, key in zip(o, keys)], txt))
    uniq = {}
    for m in moves:
        uniq.setdefault(tuple(sorted((n.hit, key) for n, key in m[2])), m)
    moves = sorted(uniq.values(), key=lambda m: (m[0], -m[1]))
    return moves[:cap] if cap else moves, ngroups, pruned, unmodelled


def force_ties(addrs_by_unit, out, jobs, cap, depth, spilled=False):
    import contextlib
    import io
    import fscore as fs
    import regprio as rp
    with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
        fs.ensure_pairing_hook()
        scorer = fs.Scoring(fs.snapshot(os.path.abspath(os.path.join(fs.ROOT, os.environ.get('LR2_BUILD', 'build')))))
    import c2replay
    import c2replay_force
    c2replay_force.debugger(c2replay)      # build the logger once, before the threads start
    slock = threading.Lock()

    def score(addr, unit, tmp):
        with slock, contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            r = scorer.score(addr, os.path.basename(unit), os.path.join(tmp, 'u.obj'))
        return None if not r or r.get('ratio') is None else (100 * r['ratio'], bool(r.get('effective')))

    def forced(addr, unit, writes, keep=False):
        tmp = rp.compile_unit(unit, li=''.join(' w%d:mcx+40=%x' % w for w in writes))
        sc = None
        try:
            done = sum(l.startswith('WRITE') for l in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'))
            if done == len(writes):
                sc = score(addr, unit, tmp)
        finally:
            if not keep:
                shutil.rmtree(tmp, ignore_errors=True)
        return sc, tmp

    def one(addr, unit, ex):
        filt0 = rw.fn_match(unit, addr)[0]
        tmp = rw.compile_unit(unit, tag='tf')
        try:
            filt = rw.narrow(tmp, filt0, unit, addr)
            log = rw.parse_log(tmp, filt)
            bs = score(addr, unit, tmp)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
        segs = rw.build_rounds(log)
        moves, ng, pruned, unm = tie_moves(segs, cap, spilled)
        lines = ['# 0x%x %s ours %s: %d round(s), %d tie group(s), %d orders run, %d same registers in the replay, '
                 '%d round(s) not modelled' % (addr, os.path.basename(unit), fmt(bs), len(segs), ng, len(moves), pruned, unm)]
        srcl = open(unit, encoding='latin-1').read().split('\n')
        base = rw.brace_line(unit, addr)
        for r0 in log['rounds']:
            r0['log'] = log
        run = list(ex.map(lambda m: (forced(addr, unit, [(n.hit, k) for n, k in m[2]])[0], m), moves))
        good = sorted((x for x in run if x[0]), key=lambda x: -x[0][0])
        nofail = len(run) - len(good)
        b0 = bs[0] if bs else 0
        for sc, m in good[:6]:
            lines.append('%s %+.2f  R%d pri %d  %s' % (fmt(sc), sc[0] - b0, m[0], m[1], m[3]))
        if good and good[0][0][0] > b0:
            sc, m = good[0]
            lines.append('   group in the forced order:')
            for n, key in m[2]:
                lines.append('     ' + describe(log['rounds'][m[0] - 1], n.key, n, base, srcl, os.path.basename(unit))[0])
        best = good[0][0] if good else None
        if depth > 1 and best and b0 < best[0] < 100 and not best[1]:
            m = good[0][1]
            fix = {n.hit: k for n, k in m[2]}
            second = [x for x in moves if not ({n.hit for n, _ in x[2]} & set(fix))]
            run2 = list(ex.map(lambda x: (forced(addr, unit, sorted(fix.items()) + [(n.hit, k) for n, k in x[2]])[0], x), second))
            run2 = sorted((x for x in run2 if x[0]), key=lambda x: -x[0][0])
            for sc, x in run2[:3]:
                lines.append('%s %+.2f  + R%d pri %d  %s' % (fmt(sc), sc[0] - b0, x[0], x[1], x[3]))
            if run2 and run2[0][0][0] > best[0]:
                best = run2[0][0]
        v = 'NO-GROUP' if not moves else 'NO-SCORE' if best is None or bs is None else \
            'REAL-TIE' if best[0] > b0 and (best[0] >= 99.995 or best[1]) else 'TIE-PART' if best[0] > b0 else 'NO-TIE'
        lines.append('FORCE-TIES 0x%x %s: ours %s best %s (%d orders%s)' % (
            addr, v, fmt(bs), fmt(best), len(moves), ', %d without a score' % nofail if nofail else ''))
        print('\n'.join(lines), flush=True)
        if out:
            with open(out, 'a') as f:
                f.write('0x%x\t%s\t%s\t%s\t%s\t%s\n' % (addr, os.path.basename(unit), v, fmt(bs), fmt(best),
                                                     good[0][1][3] if good and good[0][0][0] > b0 else ''))

    import slots
    with slots.hold(cpu=jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        with ThreadPoolExecutor(jobs) as ex:
            for unit, addrs in sorted(addrs_by_unit.items()):
                for a in addrs:
                    try:
                        one(a, unit, ex)
                    except (SystemExit, Exception) as e:   # pylint: disable=broad-except
                        print('FORCE-TIES 0x%x FAILED %s' % (a, repr(e)[:200]), flush=True)


def fmt(sc):
    return 'n/a' if not sc else '%.2f%s' % (sc[0], '*' if sc[1] else '')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?')
    ap.add_argument('--fn')
    ap.add_argument('--src', help='compile this text in place of the unit (a copy named like the unit, in another dir)')
    ap.add_argument('--target-src', help='take the TARGET registers from a compile of this text, not from the original '
                    '(validation: FILE = the matched source, --src = a mutant of it)')
    ap.add_argument('--validate', help='TSV: unit, 0xADDR, mutant file, base file, expected class; one row each')
    ap.add_argument('--batch')
    ap.add_argument('--out')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--keymodel')
    ap.add_argument('--force-ties', action='store_true', help='op223: every equal-priority order in the real c2, scored')
    ap.add_argument('--depth', type=int, default=1, help='--force-ties: 2 = one more re-order on top of the best one')
    ap.add_argument('--spilled', action='store_true', help='--force-ties: instead run the orders that move a range '
                    'the round left WITHOUT a register past an equal-priority one (who gets spilled)')
    ap.add_argument('--cap', type=int, default=0, help='--force-ties: at most N orders per function')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    if a.keymodel:
        keymodel_report(a.keymodel)
        return
    if a.validate:
        validate(a.validate, a.out, a.jobs)
        return
    if a.force_ties:
        if a.batch:
            by = unit_groups(a.batch)
        else:
            ad = int(a.fn or ap.error('--fn or --batch required'), 16)
            by = {a.src or (rw.tp.resolve_unit(a.unit)[0] if a.unit else rw.unit_of(ad)): [ad]}
        force_ties(by, a.out, a.jobs, a.cap, a.depth, a.spilled)
        return
    if a.batch:
        batch(a.batch, a.out or os.path.join(tp.ROOT, 'build', 'tiekey.tsv'), a.jobs)
        return
    if not a.fn:
        ap.error('--fn required')
    addr = int(a.fn, 16)
    unit = rw.tp.resolve_unit(a.unit)[0] if a.unit else rw.unit_of(addr)
    r = analyse(unit, addr, verbose=a.v, srcfile=a.src, target_src=a.target_src)
    print('\n'.join(r['out']))
    if a.v:
        for k, v in sorted(r['keymodel'].items()):
            print('# keymodel %s: %d' % (' '.join(k), v))


if __name__ == '__main__':
    main()
