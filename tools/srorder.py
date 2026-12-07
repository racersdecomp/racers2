#!/usr/bin/env python
"""srorder.py 0xADDR [-v] | --all [--max-score S] [--out FILE]   (sr1, 2026-12-06)

Mechanical check of rule SR-IV-INIT-ORDER (fb2): when c2 strength-reduces two or more address expressions of one loop
(`&a[i]`, `&b[i]`), the preheader inits (`lea` + home store) come out in order of each expression's LAST occurrence in
the loop body, last-occurring one FIRST; the home slots and the bottom-of-loop update order follow the FIRST
occurrence (first-seen expression updated first; fb2 also saw it take the lower slot, but in 0x4f97f0 loop A the
original's slots follow neither: homes are shared across loops, so slot order is only reported, not judged).

For every loop (backward jump) of the original and of our build the tool finds the strength-reduced induction
variables (IVs): a home (stack slot or register) that the preheader initialises from a `lea` / register and that the
loop body advances by a constant (`add r, imm` -> home, `add [home], imm`, `lea r, [r + imm]`). Per IV it prints the
stride, the init position, the home, the update position and the first / last occurrence in the body (a load of the
home or a use of the home register as an address base; occurrences are POST-schedule positions in the binary, a
proxy for the source order). Loops of the original and ours are paired in address order, IVs by stride (then order).

Verdicts per loop with >= 2 IVs:
  SAME          init, slot and update orders agree with the original
  LAST-LEVER    the init order differs, the update order agrees: make the original's first-initialised expression
                the LAST strength-reduced occurrence of the body (move its last use later, or the other's earlier)
  FIRST-LEVER   the update order differs, the init order agrees: make the original's first-updated expression
                the FIRST occurrence (move its first use earlier)
  BOTH          both differ: swap first AND last occurrence (often: reverse the two uses)
  FIRST+LAST    the original needs ONE expression first and last (init first + updated first): it must occur
                before and after the other (0x4f97f0 loop C)
  UNPAIRED      the IV sets differ (count / strides): SR decision differs, not order (other rules first)
RULE-OK / RULE-MISS (ours): whether our own binary's occurrences predict our init and update order (validation).
"""
import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import firstdiff as fd      # noqa: E402

STK = re.compile(r'\[esp \+ (0x[0-9a-f]+|\d+)\]$')
MEMSTK = re.compile(r'\[esp \+ (0x[0-9a-f]+|\d+)\]')
REG = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp')
IMM = re.compile(r'^(0x[0-9a-f]+|\d+)$')


def ops2(ins):
    p = [x.strip() for x in ins.ops.split(',')]
    return (p + [''] * (2 - len(p)))[:2]


def num(s):
    return int(s, 0)


def esp_depths(f):
    """esp depth (bytes pushed since block entry) before each instruction; reset at block leaders."""
    lead = set(f.leaders)
    d, out = 0, {}
    for i in f.ins:
        if i.va in lead:
            d = 0
        out[i.va] = d
        if i.mn == 'push':
            d += 4
        elif i.mn == 'pop':
            d -= 4
        elif i.mn == 'add' and i.ops.startswith('esp, '):
            try:
                d -= num(i.ops[5:])
            except ValueError:
                pass
        elif i.mn == 'sub' and i.ops.startswith('esp, '):
            try:
                d += num(i.ops[5:])
            except ValueError:
                pass
        elif i.mn == 'call':
            pass
    return out


def slot_of(op, depth):
    m = STK.search(op.replace('dword ptr ', ''))
    if not m or not op.replace('dword ptr ', '').startswith('['):
        return None
    return 's%x' % (num(m.group(1)) - depth)


def is_jump(i):
    return i.mn.startswith('j') or i.mn.startswith('ret')


def find_loops(f):
    loops = []
    for j in f.ins:
        if (j.mn.startswith('j')) and j.tgt is not None and f.start <= j.tgt <= j.va:
            loops.append((j.tgt, j.va))
    loops.sort()
    return loops


def loop_ivs(f, head, latch, dep, verbose=False):
    idx = {i.va: k for k, i in enumerate(f.ins)}
    if head not in idx:
        return None
    h, l = idx[head], idx[latch]
    body = f.ins[h:l + 1]
    # preheader: fall-through run before the head (no jump / call), at most 40 instructions
    pre = []
    k = h - 1
    while k >= 0 and len(pre) < 40:
        i = f.ins[k]
        if is_jump(i) or i.mn == 'call':
            break
        pre.insert(0, i)
        k -= 1
    # updates in the body
    ivs = {}
    lastdef = {}
    for pos, i in enumerate(body):
        a, b = ops2(i)
        d = dep.get(i.va, 0)
        if i.mn == 'add' and IMM.match(b):
            s = slot_of(a, d)
            if s:
                ivs.setdefault(s, dict(home=s, stride=num(b), upd=pos))
            elif a in REG:
                lastdef[a] = (pos, num(b))
        elif i.mn == 'lea' and a in REG:
            m = re.fullmatch(r'\[(\w+) \+ (0x[0-9a-f]+|\d+)\]', b)
            if m and m.group(1) == a:
                lastdef[a] = (pos, num(m.group(2)))
            else:
                lastdef.pop(a, None)
        elif i.mn == 'mov' and b in REG:
            s = slot_of(a, d)
            if s and b in lastdef:
                p, st = lastdef[b]
                ivs.setdefault(s, dict(home=s, stride=st, upd=p))
        elif a in REG and i.mn not in ('cmp', 'test', 'push'):
            lastdef.pop(a, None)
    # register-only IVs: lastdef at the latch whose register is lea-initialised in the preheader and never stored
    for r, (p, st) in lastdef.items():
        if any(v['upd'] == p for v in ivs.values()):
            continue
        ivs.setdefault(r, dict(home=r, stride=st, upd=p))
    # inits in the preheader
    out = []
    for home, v in ivs.items():
        init = None
        src_reg = home if home in REG else None
        for q, i in enumerate(pre):
            a, b = ops2(i)
            if home in REG:
                if i.mn in ('lea', 'mov') and a == home:
                    init = (q, i)
                elif a == home:
                    init = None
            else:
                if i.mn == 'mov' and slot_of(a, dep.get(i.va, 0)) == home and b in REG:
                    # the store; the lea that defined b
                    init = (q, i)
                    for q2 in range(q - 1, -1, -1):
                        a2, b2 = ops2(pre[q2])
                        if a2 == b:
                            if pre[q2].mn in ('lea', 'mov'):
                                init = (q2, pre[q2])
                            break
        if init is None or not (0 < v['stride'] < 0x10000):
            continue              # absolute-address lea (`lea r, [r + 0x6ff540]`) is not a stride
        a0, b0 = ops2(init[1])
        if init[1].mn == 'lea':
            kind = 'lea'
        elif init[1].mn == 'mov' and (b0 in REG or b0.startswith('dword ptr [')):
            kind = 'ld'           # pointer member / parameter copy: SR of `&p->m[i]` or a source cursor
        else:
            continue              # counters (xor / constant): not an address IV
        v['kind'] = kind
        # occurrences: loads of the home slot / uses of the home register in the body
        occ = []
        for pos, i in enumerate(body):
            if pos == v['upd']:
                continue
            d = dep.get(i.va, 0)
            if home in REG:
                if re.search(r'\b%s\b' % home, i.ops):
                    occ.append(pos)
            else:
                for m in MEMSTK.finditer(i.ops):
                    if 's%x' % (num(m.group(1)) - d) == home:
                        occ.append(pos)
        v.update(occva=[body[q].va for q in occ], updva=body[v['upd']].va,
                 init=init[0], initva=init[1].va, lea=init[1].ops, first=min(occ) if occ else None,
                 last=max(occ) if occ else None, nocc=len(occ))
        out.append(v)
    return dict(head=head, latch=latch, pre=len(pre), ivs=out, body=body)


def homekey(h):
    return (0, int(h[1:], 16)) if h.startswith('s') else (1, h)


def orders(ivs):
    init = [v['_id'] for v in sorted(ivs, key=lambda v: v['init'])]
    slot = [v['_id'] for v in sorted(ivs, key=lambda v: homekey(v['home']))]
    upd = [v['_id'] for v in sorted(ivs, key=lambda v: v['upd'])]
    return init, slot, upd


def predict(ivs):
    """SR-IV-INIT-ORDER from occurrences: init = last occurrence descending, slot / update = first occurrence."""
    if any(v['first'] is None for v in ivs):
        return None
    init = [v['_id'] for v in sorted(ivs, key=lambda v: v['last'], reverse=True)]
    upd = [v['_id'] for v in sorted(ivs, key=lambda v: v['first'])]
    return init, upd


def pair_ivs(io, ir):
    """give the IVs of both loops ids; pair by stride, then by position. -> ok"""
    if len(io) != len(ir):
        return False
    so = sorted(v['stride'] for v in io)
    sr = sorted(v['stride'] for v in ir)
    if so != sr:
        return False
    used = set()
    for k, v in enumerate(sorted(io, key=lambda v: v['init'])):
        v['_id'] = 'x%d/%s' % (k, hex(v['stride']))
    for v in sorted(ir, key=lambda v: v['init']):
        cands = [w for w in sorted(io, key=lambda w: w['init']) if w['stride'] == v['stride'] and w['_id'] not in used]
        # same stride twice: prefer the original's IV with the same lea displacement rank
        w = cands[0]
        used.add(w['_id'])
        v['_id'] = w['_id']
    return True


def verdict(lo, lr):
    io, ir = lo['ivs'], lr['ivs']
    if len(io) < 2 and len(ir) < 2:
        return None, ''
    if not pair_ivs(io, ir):
        return 'UNPAIRED', 'orig %d IV(s) strides %s, ours %d strides %s' % (
            len(io), [hex(v['stride']) for v in io], len(ir), [hex(v['stride']) for v in ir])
    oi, os_, ou = orders(io)
    ri, rs, ru = orders(ir)
    di = oi != ri
    du = ou != ru          # slot order is NOT part of the verdict: homes are shared by the loops of a function
                           # (0x4f97f0 loop A: slots follow neither first occurrence nor update order)
    if not di and not du:
        v = 'SAME'
    elif di and not du:
        v = 'LAST-LEVER'
    elif du and not di:
        v = 'FIRST-LEVER'
    else:
        v = 'BOTH'
    lever = []
    if di:
        lever.append('make %s the LAST SR occurrence (orig init order %s)' % (oi[0], oi))
    if du:
        lever.append('make %s the FIRST SR occurrence (orig update order %s)' % (ou[0], ou))
    if v != 'SAME' and oi[0] == ou[0]:
        v = 'FIRST+LAST'
        lever.append('%s must occur both before and after the others' % oi[0])
    po = sorted((v['_id'], v['init']) for v in io)
    pr = sorted((v['_id'], v['init']) for v in ir)
    if po != pr and v == 'SAME':
        v = 'SAME-ORDER/POS'
        lever.append('same init order, other preheader positions (orig %s, ours %s): a preheader statement moved '
                     'across an SR init (IL-MOVE-NOSRC / FB2c)' % (po, pr))
    if os_ != rs:
        lever.append('slot order differs (shared homes: check tools/slotorder.py)')
    txt = 'orig init %s slot %s upd %s | ours init %s slot %s upd %s%s' % (
        oi, os_, ou, ri, rs, ru, (' | ' + '; '.join(lever)) if lever else '')
    return v, txt


def align(LO, LR):
    """pair loops with >= 2 IVs by stride signature (LCS); -> [(lo|None, lr|None)]"""
    A = [l for l in LO if len(l['ivs']) >= 2]
    B = [l for l in LR if len(l['ivs']) >= 2]
    sig = lambda l: tuple(sorted(v['stride'] for v in l['ivs']))     # noqa: E731
    n, m = len(A), len(B)
    L = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            L[i][j] = L[i + 1][j + 1] + 1 if sig(A[i]) == sig(B[j]) else max(L[i + 1][j], L[i][j + 1])
    out, i, j = [], 0, 0
    while i < n and j < m:
        if sig(A[i]) == sig(B[j]):
            out.append((A[i], B[j]))
            i += 1
            j += 1
        elif L[i + 1][j] >= L[i][j + 1]:
            out.append((A[i], None))
            i += 1
        else:
            out.append((None, B[j]))
            j += 1
    out += [(x, None) for x in A[i:]] + [(None, y) for y in B[j:]]
    return out


def rulecheck(l, prekey=None):
    """prekey: va -> pre-schedule position (our build, --presched); else the binary (post-schedule) position."""
    ivs = l['ivs']
    if len(ivs) < 2:
        return ''
    for k, v in enumerate(sorted(ivs, key=lambda v: v['init'])):
        v.setdefault('_id', 'x%d' % k)
    if prekey is not None:
        ivs = [dict(v) for v in ivs]
        for v in ivs:
            ks = [prekey[a] for a in v['occva'] if a in prekey]
            v['first'], v['last'] = (min(ks), max(ks)) if ks else (None, None)
            if v['updva'] in prekey:
                v['upd'] = prekey[v['updva']]
            else:
                return 'RULE-? (update not mapped to a scheduler node)'
    p = predict(ivs)
    if p is None:
        return 'RULE-? (an IV has no occurrence)'
    init, slot, upd = orders(ivs)
    ok_i = p[0] == init
    ok_u = p[1] == upd
    return 'RULE-%s (init %s, update %s)' % ('OK' if ok_i and ok_u else 'MISS', 'ok' if ok_i else 'miss',
                                              'ok' if ok_u else 'miss')


def fmt_loop(f, l, tag):
    out = ['  %s loop %x..%x (preheader %d ins)' % (tag, l['head'], l['latch'], l['pre'])]
    for v in sorted(l['ivs'], key=lambda v: v['init']):
        out.append('    %-10s %-3s home %-6s stride %-5s init@%-3d upd@%-3d first@%s last@%s n=%d  lea %s' % (
            v.get('_id', '?'), v.get('kind', '?'), v['home'], hex(v['stride']), v['init'], v['upd'], v['first'], v['last'], v['nocc'],
            v['lea']))
    return out


def load_entries():
    jp = os.path.join(fd.BUILD, 'reccmp.json')
    return {int(e['address'], 16): e for e in json.load(open(jp))['data'] if e.get('type') == 1}


def presched_keys(addr, fr):
    """our build: va -> (window, pre-schedule order) from c2's scheduler log (tools/schedlog.py, ~5-10 s)."""
    import schedlog as sl
    import schedwhy as sw
    unit = fd.find_unit(addr)
    if not unit:
        return None
    m = sl.measure(os.path.join(fd.ROOT, 'src', unit), '0x%x' % addr)
    wins = m['wins']
    vmap, _, _ = sw.map_nodes(wins, fr)
    return {va: (wi, wins[wi]['nodes'][p]['order']) for va, (wi, p) in vmap.items()}


PRESCHED = [False]


def check(addr, ent, pe_o, d_o, pe_r, d_r, verbose=False):
    osz = fd.load_sizes(addr)
    if not osz or not ent.get('recomp'):
        return None
    rstart = int(ent['recomp'], 16)
    fo = fd.analyse(pe_o, d_o, addr, addr + osz)
    fr = fd.analyse(pe_r, d_r, rstart, fd.our_end(rstart))
    lo_ = find_loops(fo)
    lr_ = find_loops(fr)
    if not lo_ and not lr_:
        return []
    do, dr = esp_depths(fo), esp_depths(fr)
    LO = [x for x in (loop_ivs(fo, h, t, do) for h, t in lo_) if x]
    LR = [x for x in (loop_ivs(fr, h, t, dr) for h, t in lr_) if x]
    res = []
    for k, (lo, lr) in enumerate(align(LO, LR)):
        if lo is None or lr is None:
            res.append((k, 'UNPAIRED', 'no loop with the same IV strides on the %s side' % ('original' if lo is None else 'our'),
                        lo, lr, rulecheck(lr) if lr else ''))
            continue
        v, txt = verdict(lo, lr)
        if v is None:
            continue
        rc = 'ours %s, orig %s' % (rulecheck(lr), rulecheck(lo))
        if PRESCHED[0] and len(lr['ivs']) >= 2:
            if 'pk' not in locals():
                pk = presched_keys(addr, fr)
            rc += ', ours pre-schedule %s' % (rulecheck(lr, pk) if pk else 'RULE-? (no unit)')
        res.append((k, v, txt, lo, lr, rc))
    return res


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('addr', nargs='?')
    ap.add_argument('-v', '--verbose', action='store_true')
    ap.add_argument('--all', action='store_true', help='every function below 100%% (or --max-score) with a loop')
    ap.add_argument('--max-score', type=float, default=99.999)
    ap.add_argument('--out')
    ap.add_argument('--presched', action='store_true', help='also check the rule on OUR pre-schedule order '
                    '(scheduler log, ~5-10 s per function): validates the rule without the scheduler noise')
    a = ap.parse_args()
    PRESCHED[0] = a.presched
    ents = load_entries()
    pe_o, d_o = fd.load_pe(fd.ORIG_EXE)
    pe_r, d_r = fd.load_pe(os.path.join(fd.BUILD, 'LEGORacers2.exe'))
    if a.all:
        lines = []
        import collections
        tally = collections.Counter()
        for addr in sorted(ents):
            e = ents[addr]
            if e['matching'] * 100 > a.max_score or not e.get('recomp'):
                continue
            try:
                res = check(addr, e, pe_o, d_o, pe_r, d_r)
            except Exception as ex:      # keep the sweep going
                lines.append('0x%x %.2f FAILED %r' % (addr, e['matching'] * 100, ex))
                continue
            for k, v, txt, lo, lr, rc in res or []:
                tally[v] += 1
                lines.append('0x%x %.2f loop%d %s %s %s %s' % (addr, e['matching'] * 100, k, v, txt, rc, e['name']))
        lines.append('TALLY ' + ', '.join('%s %d' % kv for kv in tally.most_common()))
        text = '\n'.join(lines) + '\n'
        if a.out:
            open(a.out, 'w').write(text)
        print(text if not a.out else lines[-1])
        return 0
    if not a.addr:
        ap.error('address or --all')
    addr = int(a.addr, 0)
    e = ents.get(addr)
    if not e:
        print('0x%x: no entry in reccmp.json' % addr)
        return 2
    res = check(addr, e, pe_o, d_o, pe_r, d_r, a.verbose)
    print('srorder 0x%x %s %.2f%%' % (addr, e['name'], e['matching'] * 100))
    if not res:
        print('  no loop with >= 2 strength-reduced IVs')
        return 0
    for k, v, txt, lo, lr, rc in res:
        print('loop %d: %s  %s  [%s]' % (k, v, txt, rc))
        if a.verbose or v != 'SAME':
            if lo:
                print('\n'.join(fmt_loop(None, lo, 'orig')))
            if lr:
                print('\n'.join(fmt_loop(None, lr, 'ours')))
    return 0


if __name__ == '__main__':
    sys.exit(main())
