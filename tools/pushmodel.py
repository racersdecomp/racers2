#!/usr/bin/env python
"""pushmodel.py (gpush1, 2026-12-07) - the callee-saved push / pop placement pass of c2 (FUN_10734647, "shrink-wrap",
KP12) as an exact machine, measured in c2.dll.

  python tools/pushmodel.py src/unit.cpp --fn 0xADDR        blocks, callee-saved use per block, save / restore points
                                                            (c2's, logged) and the model's replay of every step
  python tools/pushmodel.py src/unit.cpp --all              validate the model on every function of the unit
  python tools/pushmodel.py --selftest UNIT.cpp [...]       same, several units, one summary line each

Needs the unit's c2replay set (made on demand, tools/c2replay.py ensure). c2.dll runs unmodified under the breakpoint
logger tools/c2replay/c2force.c (actions Kblk / Ksr dump the block graph and the save / restore lists).

THE PASS (read in the decompile, every step checked against the logged state by this tool):
 0. Skipped (all registers pushed at entry) when the function has one block list entry, a 0x15 marker that names
    the 0x107ac8d4 register, or an esp-relative 0x107ac8d4 operand pattern (setjmp / alloca class). Our caller also
    skips it under /Oy- style flags (+0x34 & 0x10000 / 0xc0). Then each register's push is at the entry.
 1. USE. mask[B] = the callee-saved registers (ebx 4, ebp 6, esi 7, edi 8) named by any instruction of block B
    (FUN_1073861f), limited to the ones the function uses at all. Blocks with a +0x68 list OR their mask into the
    blocks that list names (switch tables / EH).
 2. CLOSURE. fwd[B] = mask[B] | fwd[pred] (fixed point), bwd[B] = mask[B] | bwd[succ]; mask[B] = fwd & bwd: a register
    is held through every block that lies BETWEEN two of its uses (some use before it on a path from the entry, some
    use after it on a path to an exit). Repeated until stable.
 3. POINTS (FUN_10734d79). For each block B and register r in mask[B]: if some predecessor lacks r, B needs a SAVE:
    at B's entry when no predecessor has r, else on each edge from a predecessor P lacking r (the record names P when P
    falls through to B and B is P's only... see code; else 0). RESTORES symmetric over successors.
 4. WIDEN. A register with more than one save record, a save record without a block, or no restore (same for
    restores) is widened: a save at block X adds r to X if X lacks it, else to every predecessor of X; an edge save
    adds r to the edge's source block (restores: successors / edge target). Back to 2. Ends when every register has
    exactly ONE save point and ONE restore point.
 5. NEST. For registers A, B (table order ebx ebp esi edi; skipping esp): if B is not held at A's save block but is
    held at A's restore block, B's save point is pulled up to A's (B added to every block from A's save block to B's
    save block in LIST order); symmetric for restores. Repeated until stable.
 6. EMIT. Pushes at each save point in the order edi, esi, ebp, ebx, each inserted first -> the listing order is
    ebx ebp esi edi at one save point.
Consequence for source work: a deferred `push` in the original = that register is used in NO block before the save
block on SOME path... precisely: the save block is the first block where every path from the entry meets the closure.
"""
import argparse
import os
import sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

FN_START = 0x1071b95b
ENTRY = 0x10734647
LOOP = 0x10734709       # outer loop head (masks entering the closure); [esp+0x10] = function record
CLOSED = 0x107347e0     # after the closure, before FUN_10734d79
POINTS = 0x107347ea     # after FUN_10734d79: save list at esp+0x20+4r, restore at esp+0x44+4r
NESTED = 0x10734879     # after the nest loop, before emission
REGS = (4, 6, 7, 8)
RN = {4: 'ebx', 5: 'esp', 6: 'ebp', 7: 'esi', 8: 'edi'}


def regs_of(m):
    return '{' + ' '.join(RN[r] for r in REGS if m >> r & 1) + '}'


def log_unit(unit, force=()):
    import c2replay as C
    import c2replay_force as F
    d = C.ensure(unit)
    d2, meta = C.load(d)
    bp = os.path.join(d2, 'pm-bp-%d.txt' % os.getpid())
    log = os.path.join(d2, 'pm-log-%d.txt' % os.getpid())
    with open(bp, 'w') as f:
        f.write('%x [ecx+0x18]+0:24\n' % FN_START)
        f.write('%x\n' % ENTRY)
        f.write('%x Kblk\n' % LOOP)
        f.write('%x Kblk\n' % CLOSED)
        f.write('%x Ksr\n' % POINTS)
        f.write('%x Ksr Kblk\n' % NESTED)
        POP, INS = 0x1072fdff, 0x10731d21      # c2forcepop sites: force SITE:HIT:OFF=HEX (range record writes)
        ws = {POP: [], INS: []}
        for spec in force:
            site, hit, rest = spec.split(':')
            off, val = rest.split('=')
            ad = POP if site == 'pop' else INS
            ws[ad].append('w%s:%s+%s=%s' % (hit, 'msi' if ad == POP else 'mcx', off, val))
        for ad, items in ws.items():
            if items:
                f.write('%x %s\n' % (ad, ' '.join(items)))
    rc, obj, out, w = C.run(d2, wrap=[F.debugger(C), bp], env_extra={'DBG_OUT': log}, tag='pm', timeout=1800)
    import shutil
    lines = open(log, encoding='latin-1').read().splitlines() if os.path.exists(log) else []
    shutil.rmtree(w, ignore_errors=True)
    for p in (bp, log):
        if os.path.exists(p):
            os.remove(p)
    return parse(lines)


def parse(lines):
    """-> {fn name: [events]}; event = (addr, payload) with payload = blocks list or sr dict"""
    import struct
    fns = defaultdict(list)
    cur = None
    ev = None
    for ln in lines:
        if ln.startswith('BP '):
            head = ln.split(' |')[0].split()
            addr = int(head[1], 16)
            if addr == FN_START:
                ws = [int(x, 16) for x in ln.split(' |')[1].partition(':')[2].split()]
                cur = b''.join(struct.pack('<I', x) for x in ws).split(b'\0')[0].decode('latin-1')
                ev = None
                continue
            ev = [addr, [], {'save': {}, 'restore': {}}]
            fns[cur].append(ev)
        elif ln.startswith('BLK ') and ev is not None:
            a, rest = ln[4:].split(' |', 1)
            f = a.split()
            parts = rest.split(' |')
            preds = [int(x, 16) for x in parts[0].split()]
            succs = [int(x, 16) for x in parts[1].split()]
            tail = parts[2].split()
            lr = tail[1][1:].split('-') if len(tail) > 1 else ['0', '0']
            ev[1].append(dict(addr=int(f[0], 16), idx=int(f[1]), mask=int(f[2], 16), m38=int(f[3], 16),
                              m3c=int(f[4], 16), preds=preds, succs=succs, x68=int(tail[0][4:], 16),
                              lo=int(lr[0]), hi=int(lr[1])))
        elif ln.startswith('SR ') and ev is not None:
            f = ln.split()
            recs = []
            for t in ln.split('(')[1:]:
                e, b = t.rstrip(') ').split()
                recs.append((int(e, 16), int(b, 16)))
            ev[2][f[1]][int(f[2])] = recs
    return fns


# ---------------------------------------------------------------- the model
class G:
    def __init__(self, blocks):
        self.order = [b['addr'] for b in blocks]
        self.b = {b['addr']: b for b in blocks}
        self.pos = {a: i for i, a in enumerate(self.order)}

    def preds(self, a):
        return self.b[a]['preds']

    def succs(self, a):
        return self.b[a]['succs']


def closure(g, mask):
    mask = dict(mask)
    while True:
        fwd = dict(mask)
        bwd = dict(mask)
        ch = True
        while ch:
            ch = False
            for a in reversed(g.order):       # c2 walks the block list backward for the forward problem
                v = fwd[a]
                for p in g.preds(a):
                    v |= fwd.get(p, 0)
                if v != fwd[a]:
                    fwd[a] = v
                    ch = True
        ch = True
        while ch:
            ch = False
            for a in g.order:
                v = bwd[a]
                for s in g.succs(a):
                    v |= bwd.get(s, 0)
                if v != bwd[a]:
                    bwd[a] = v
                    ch = True
        new = {a: fwd[a] & bwd[a] for a in g.order}
        if new == mask:
            return mask
        mask = new


def points(g, mask):
    """FUN_10734d79 -> save[r], restore[r]: lists of (edge-ish, block) records; edge = ('e', from, to) or 0"""
    save = defaultdict(list)
    rest = defaultdict(list)
    for a in g.order:
        b = g.b[a]
        pr = b['preds']
        andm = 0 if not pr else -1
        orm = 0
        for p in pr:
            andm &= mask.get(p, 0)
            orm |= mask.get(p, 0)
        for r in (4, 5, 6, 7, 8):
            bit = 1 << r
            if mask[a] & bit and not andm & bit:
                if not orm & bit:
                    save[r].insert(0, (0, a))
                else:
                    for p in pr:
                        if mask.get(p, 0) & bit:
                            continue
                        ps = g.succs(p) if p in g.b else []
                        if not ps or len(ps) > 1:
                            blk = p if g.b.get(p, {}).get('idx') == b['idx'] - 1 else 0
                            save[r].insert(0, (('e', p, a), blk))
                        else:
                            save[r].insert(0, (0, p))
        sc = b['succs']
        andm = 0 if not sc else -1
        orm = 0
        for s in sc:
            andm &= mask.get(s, 0)
            orm |= mask.get(s, 0)
        for r in (4, 5, 6, 7, 8):
            bit = 1 << r
            if mask[a] & bit and not andm & bit:
                if not orm & bit:
                    rest[r].insert(0, (0, a))
                else:
                    for s in sc:
                        if mask.get(s, 0) & bit:
                            continue
                        sp = g.preds(s) if s in g.b else []
                        if not sp or len(sp) > 1:
                            blk = a if b['idx'] == g.b.get(s, {}).get('idx', -9) - 1 else 0
                            rest[r].insert(0, (('e', a, s), blk))
                        else:
                            rest[r].insert(0, (0, s))
    return save, rest


def widen(g, mask, save, rest):
    mask = dict(mask)
    any_ = False
    for r in (4, 5, 6, 7, 8):
        bit = 1 << r
        sv, rs = save.get(r, []), rest.get(r, [])
        if sv and (len(sv) > 1 or sv[0][1] == 0 or not rs):
            any_ = True
            for e, blk in sv:
                if e == 0:
                    if not mask[blk] & bit:
                        mask[blk] |= bit
                    else:
                        for p in g.preds(blk):
                            mask[p] |= bit
                else:
                    mask[e[1]] |= bit
        if rs and (len(rs) > 1 or rs[0][1] == 0):
            any_ = True
            for e, blk in rs:
                if e == 0:
                    if not mask[blk] & bit:
                        mask[blk] |= bit
                    else:
                        for s in g.succs(blk):
                            mask[s] |= bit
                else:
                    mask[e[2]] |= bit
    return any_, mask


def nest(g, mask, save, rest):
    """step 5 on single-point save / restore dicts r -> block"""
    save = dict(save)
    rest = dict(rest)
    mask = dict(mask)
    for r, blk in list(save.items()) + list(rest.items()):   # finalisation: the point's block holds r
        mask[blk] |= 1 << r
    ch = True
    guard = 0
    while ch and guard < 200:
        guard += 1
        ch = False
        for a in (4, 5, 6, 7, 8):
            if a not in save:
                continue
            for bb in (4, 5, 6, 7, 8):
                if bb == a or bb not in save:
                    continue
                bit = 1 << bb
                if not mask[save[a]] & bit and mask[rest[a]] & bit:
                    i = g.pos[save[a]]
                    while i < len(g.order) and g.order[i] != save[bb]:
                        mask[g.order[i]] |= bit
                        i += 1
                    save[bb] = save[a]
                    ch = True
                if not mask[rest[a]] & bit and mask[save[a]] & bit:
                    i = g.pos[rest[a]]
                    while i >= 0 and g.order[i] != rest[bb]:
                        mask[g.order[i]] |= bit
                        i -= 1
                    rest[bb] = rest[a]
                    ch = True
    return save, rest, mask


def fmt_sr(d):
    out = []
    for r in (4, 6, 7, 8):
        if d.get(r):
            out.append('%s:%s' % (RN[r], ','.join(('%x' % b) + ('/e' if e else '') for e, b in d[r])))
    return ' '.join(out)


def norm_logged(sr):
    """logged records (edge ptr, block) -> (edge?1:0, block) for comparison"""
    return {r: [(1 if e else 0, b) for e, b in v] for r, v in sr.items() if v}


def norm_model(sr):
    return {r: [(1 if e else 0, b) for e, b in v] for r, v in sr.items() if v}


def check_fn(name, evs, verbose=False, show=False):
    """replay one function's logged pass; -> (status, notes)"""
    if not evs:
        return 'NOT-RUN', []
    if evs[0][0] == ENTRY and len(evs) == 1:
        return 'SKIPPED', []
    seq = [e for e in evs if e[0] != ENTRY]
    notes = []
    ok = True
    it = 0
    i = 0
    g = None
    final = None
    pred_next = None
    ps = pr = {}
    mc = {}
    while i < len(seq):
        a, blocks, sr = seq[i]
        if a == LOOP:
            it += 1
            g = G(blocks)
            m_in = {b['addr']: b['mask'] for b in blocks}
            if it > 1 and pred_next is not None:
                if pred_next != m_in:
                    ok = False
                    diff = [(x, pred_next.get(x), m_in.get(x)) for x in g.order if pred_next.get(x) != m_in.get(x)]
                    notes.append('iter %d: WIDEN predicted != logged on %d blocks %s' % (it, len(diff), diff[:4]))
            mc = closure(g, m_in)
        elif a == CLOSED:
            m_log = {b['addr']: b['mask'] for b in blocks}
            if mc != m_log:
                ok = False
                diff = [(x, mc.get(x), m_log.get(x)) for x in g.order if mc.get(x) != m_log.get(x)]
                notes.append('iter %d: CLOSURE predicted != logged on %d blocks %s' % (it, len(diff), diff[:4]))
                mc = m_log
            g = G(blocks)
        elif a == POINTS:
            ps, pr = points(g, mc)
            ls, lr = norm_logged(sr['save']), norm_logged(sr['restore'])
            if norm_model(ps) != ls or norm_model(pr) != lr:
                ok = False
                notes.append('iter %d: POINTS model save %s rest %s | c2 save %s rest %s' % (
                    it, fmt_sr(ps), fmt_sr(pr), fmt_sr(sr['save']), fmt_sr(sr['restore'])))
            any_, pred_next = widen(g, mc, ps, pr)
            if verbose:
                notes.append('iter %d: save %s restore %s%s' % (it, fmt_sr(sr['save']), fmt_sr(sr['restore']),
                                                                 ' -> widen' if any_ else ''))
        elif a == NESTED:
            final = (blocks, sr)
            # model: single points from the last POINTS (edge records split into new blocks: compare by block only)
            # finalisation: an edge record gets a block of its own (FUN_10726481) unless the block after the
            # record's block is already a split block (+0x6c == -1); new mask = prev.mask & next.mask (list order)
            g2 = G(blocks)
            mk = {x: mc.get(x, 0) for x in g2.order}
            for x in g2.order:
                if x not in mc:
                    k = g2.pos[x]
                    prv = mc.get(g2.order[k - 1], 0) if k > 0 else 0
                    nxt = mc.get(g2.order[k + 1], 0) if k + 1 < len(g2.order) else 0
                    mk[x] = prv & nxt

            def place(rec, kind):
                e, blk = rec
                if not e:
                    return blk
                src, dst = e[1], e[2]
                for x in g2.order:
                    if x not in mc and g2.b[x]['preds'] == [src] and g2.b[x]['succs'] == [dst]:
                        return x
                return None
            sv = {r: place(v[0], 's') for r, v in ps.items() if v}
            rs = {r: place(v[0], 'r') for r, v in pr.items() if v}
            if None in sv.values() or None in rs.values():
                notes.append('NEST not replayed (split block not found)')
            else:
                ns, nr, _ = nest(g2, mk, sv, rs)
                ls = {r: v[0][1] for r, v in sr['save'].items() if v}
                lr = {r: v[0][1] for r, v in sr['restore'].items() if v}
                if ns != ls or nr != lr:
                    ok = False
                    notes.append('NEST model save %s rest %s | c2 %s %s' % (
                        {RN[r]: '%x' % b for r, b in ns.items()}, {RN[r]: '%x' % b for r, b in nr.items()},
                        {RN[r]: '%x' % b for r, b in ls.items()}, {RN[r]: '%x' % b for r, b in lr.items()}))
            g = g2
        i += 1
    if show and final:
        blocks, sr = final
        entry = blocks[0]['addr'] if blocks else None
        sv = {r: v[0][1] for r, v in sr['save'].items() if v}
        rs = {r: v[0][1] for r, v in sr['restore'].items() if v}
        print('  blocks (list order): idx lines held{} preds -> succs   [S=save point R=restore point]')
        for b in blocks:
            tags = ''.join(' S:' + RN[r] for r in REGS if sv.get(r) == b['addr'])
            tags += ''.join(' R:' + RN[r] for r in REGS if rs.get(r) == b['addr'])
            print('   B%-3d L%d-%d %-18s %s -> %s%s' % (b['idx'], b['lo'], b['hi'], regs_of(b['mask']),
                  [g.b[p]['idx'] if g and p in g.b else '?' for p in b['preds']],
                  [g.b[s]['idx'] if g and s in g.b else '?' for s in b['succs']], tags))
        deferred = [RN[r] for r in REGS if r in sv and sv[r] != entry]
        print('  pushes deferred past the entry block: %s' % (' '.join(deferred) or 'none'))
    return ('OK' if ok else 'MISMATCH') + ' iters=%d' % it, notes


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?')
    ap.add_argument('--fn')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--selftest', nargs='*')
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--force', nargs='*', default=[], help='c2forcepop writes, e.g. pop:344:3c=0')
    a = ap.parse_args()
    units = a.selftest if a.selftest is not None else [a.unit]
    tot = defaultdict(int)
    for unit in units:
        u = os.path.basename(unit)
        fns = log_unit(u, a.force)
        target = None
        if a.fn:
            import c2replay as C
            import c2replay_il as IL
            import c2replay_force as F
            target = F.fn_name(IL.Unit(C.ensure(u)), a.fn)
        cnt = defaultdict(int)
        for name, evs in fns.items():
            if target and name != target:
                continue
            st, notes = check_fn(name, evs, verbose=a.v or bool(target), show=bool(target))
            cnt[st.split()[0]] += 1
            tot[st.split()[0]] += 1
            if target or a.v or not st.startswith(('OK', 'SKIPPED')):
                print('%-60s %s' % (name[:60], st))
                for n in notes:
                    print('    ' + n)
        print('== %s: %s' % (u, ' '.join('%s %d' % kv for kv in sorted(cnt.items()))))
    if len(units) > 1:
        print('== TOTAL: %s' % ' '.join('%s %d' % kv for kv in sorted(tot.items())))


def _branches_before(ins, k):
    return sum(1 for t, _ in ins[:k] if t.split()[:1] and t.split()[0].startswith('j') and t.split()[0] != 'jmp')


def push_report(ui, oi):
    """listing-level hand-off (regpredict): compare where each callee-saved register is pushed in ours and in the
    original. ui / oi = [(text, src)] as regwhatif.parse_ours / parse_orig give them. -> list of report lines.
    A push after k conditional branches = deferred (shrink-wrapped) past k tests. By the model above the original's
    register R is then named by NO instruction on the paths before its save block; the lines list our instructions
    naming R before our k-th conditional branch: those values are what the global pass must keep out of R."""
    out = []
    norm = lambda ins: [(x["text"], x.get("src")) if isinstance(x, dict) else tuple(x[:2]) for x in ins]
    ui, oi = norm(ui), norm(oi)

    def sites(ins):
        s = {}
        for k, (t, _) in enumerate(ins):
            w = t.replace(',', ' ').split()
            if len(w) == 2 and w[0] == 'push' and w[1] in ('ebx', 'ebp', 'esi', 'edi') and w[1] not in s:
                s[w[1]] = (k, _branches_before(ins, k))
        return s
    so, su = sites(oi), sites(ui)
    for r in ('ebx', 'ebp', 'esi', 'edi'):
        o, u = so.get(r), su.get(r)
        if o == u or (o and u and o[1] == u[1]):
            continue
        if not o:
            out.append('PUSH %s: ours pushes it (after %d branches), the original never uses it' % (r, u[1]))
            continue
        if not u:
            out.append('PUSH %s: the original pushes it (after %d branches), ours never uses it' % (r, o[1]))
            continue
        out.append('PUSH %s: original after %d conditional branch(es) (insn %d), ours after %d (insn %d)'
                   % (r, o[1], o[0], u[1], u[0]))
        if o[1] > u[1]:
            nb = 0
            for k, (t, src) in enumerate(ui):
                w = t.split()
                if w and w[0].startswith('j') and w[0] != 'jmp':
                    nb += 1
                    if nb >= o[1]:
                        break
                if r in t.replace(',', ' ').replace('[', ' ').replace(']', ' ').replace('+', ' ').split() \
                        and not (w[0] in ('push', 'pop')):
                    out.append('    ours names %s before that point: %s%s' % (r, t, ('   ; ' + src) if src else ''))
            out.append('    -> global pass: no range may hold %s on a path before the original\'s save block; '
                       'find the range (regwhatif --fn ADDR, CONTRIBUTIONS) and give it another register / keep it '
                       'in memory (KP12)' % r)
    return out


if __name__ == '__main__':
    main()
