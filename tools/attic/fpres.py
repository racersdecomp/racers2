#!/usr/bin/env python
"""fpres.py - log c2's x87 RESIDENCY decisions (which float variables live on the x87 stack) for one function.

Rebuild of tie5's lost bplog/fpdec pair (notes/workers/tie5.md section 1, notes/vc6_x87.md "tie5"). c2 FUN_107645d8
tries every float / double VARIABLE live range as a stack resident, in the order weight descending, then tie key
descending, and accepts it only if its lifetime nests with the ones already accepted; a rejected range is split at the
conflict points and its pieces are tried again in a later round.

usage:
  python tools/fpres.py src/unit.cpp --fn 0xADDR [--raw] [--cl "/DV=1"]

Output, per round, one line per candidate in the order tried:
  sym#id(name)  weight  benefit  key  -> STACK | MEM   [conflict A xN] [conflict B xN]
plus `store-made` (pseudo-op 0x164, a piece boundary store) and `exit-store -> fst` events in sequence.
`  benefit-check NAME benefit N -> kept | DROPPED` (xp1): every candidate / split piece passing FUN_1076504d; a piece
with benefit < 1 is DROPPED there (stays in memory and is never tried, so fpforce cannot flip it).
Reading it: a candidate tried AFTER the one it conflicts with loses; equal weights are ordered by the tie key
(printed), so the lever is whatever changes the weights (number of defs + uses, loop depth) or the key.
Rule X57 NEST-ORDER (x87s1, notes/matching_rules.md): the key is highest for the candidate whose LAST definition comes
first (in an if-arm redefinition: the one the arm defines first); a later candidate stays on the stack only if, on every
path, it is defined after the accepted ones and its last use comes before theirs. A MEM line prints the accepted
candidates it had to nest with. Unnamed candidates are scalarised aggregate pieces: `sym#ID+OFFSET` (fxorder.py
prints which source field an id is).
NOT every extra original store is a residency decision (x87m1 X61): an original-only dead `fst [tmp]` after fsqrt /
fsin / fcos is the rounding of a `(float)` cast of a double INSIDE an expression; run tools/deadfst.py --fn 0xADDR
first. tools/fpforce.py forces single tries (a forced MEM is split and re-tried: the result usually stays the same).
"""
import argparse
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tiepredict as tp  # noqa: E402

BP_TRY = 0x107646c6       # call of the feasibility test, ebp = candidate record
BP_RES = 0x107646cb       # eax = result (1 = stack)
BP_CONF_A = 0x1076665f
BP_CONF_B = 0x10778aeb
BP_FST = 0x10765489       # exit store -> fst
BP_STORE = 0x10726309     # pseudo-op 0x164 created (piece boundary)
BP_DROP = 0x10765068      # FUN_1076504d loop head, ebx = candidate: benefit (+0x3c) < 1 -> dropped, never tried (xp1)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('--fn', required=True)
    ap.add_argument('--raw', action='store_true')
    ap.add_argument('--cl', default='')
    ap.add_argument('--bpline', action='append', default=[], help='extra raw logger line (tiepredict_dbg.c syntax, e.g. a w= poke on the X16 comparator 1070f6ae)')
    ap.add_argument('--keep-piece', action='append', default=[], metavar='HIT',
                    help='FORCE: at benefit-check hit HIT (printed) set the benefit to 1 so the piece is tried (xp1); '
                         'the forced u.asm is in the printed directory')
    a = ap.parse_args()
    unit = os.path.abspath(a.unit)
    filt = tp.fn_filter(unit, a.fn)
    dbg = tp.build_dbg()
    base = os.path.join(tp.ROOT, 'build', 'fpres')
    os.makedirs(base, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='fpres-', dir=base)
    bp = os.path.join(tmp, 'bp.txt')
    cand = 'ebp+0:20'
    for k in (0, 4, 8, 0x10, 0x14):
        cand += ' [ebp+%#x]+0:10 [[ebp+%#x]+0x18]+0:6' % (k, k)
    dcand = cand.replace('ebp', 'ebx')
    open(bp, 'w').write(
        '%x [ecx+0x18]+0:24\n' % tp.FN_START +
        '%x %s\n' % (BP_TRY, cand) +
        '%x\n%x\n%x\n%x\n%x\n' % (BP_RES, BP_CONF_A, BP_CONF_B, BP_FST, BP_STORE) +
        '%x %s%s\n' % (BP_DROP, dcand, ''.join(' w=ebx+0x3c=1@%s' % h for h in a.keep_piece)) +
        ''.join(l + '\n' for l in a.bpline))
    log = os.path.join(tmp, 'log.txt')
    env = dict(os.environ)
    env['DBG_OUT'] = log
    vc = os.path.join(tp.SHARED, 'tools', 'msvc600-sp5', 'VC98')
    env['INCLUDE'] = os.path.join(vc, 'Include')
    env['PATH'] = tp.BIN + os.pathsep + env.get('PATH', '')
    cmd = [dbg, bp, os.path.join(tp.BIN, 'cl.exe'), '/nologo', '/c'] + tp.flags() + a.cl.split() + \
        ['/Fo' + os.path.join(tmp, 'u.obj'), '/FAs', '/Fa' + os.path.join(tmp, 'u.asm'), unit]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=900)
    if not os.path.exists(log):
        sys.exit('no log: %s %s' % (r.stdout, r.stderr))
    cur = '?'
    pend = None
    accepted, lastw = [], None   # candidates accepted so far in this round (x87s1: X57 NEST-ORDER hint)
    ca = cb = 0
    for line in open(log, encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if addr == tp.FN_START:
            cur = tp.dstr(ds[0]) if ds else '?'
            accepted, lastw = [], None
            continue
        if filt and not tp.fn_match(filt, cur):
            continue
        regs = dict(x.split('=') for x in head[3:] if '=' in x)
        if addr == BP_TRY:
            rec = ds[0] if ds else []
            if a.raw:
                print('RAW', ' '.join('%x' % w for w in rec))
                for i in range(1, len(ds), 2):
                    print('    ptr%d' % ((i - 1) // 2), ' '.join('%x' % w for w in ds[i]), repr(tp.dstr(ds[i + 1])) if i + 1 < len(ds) else '')
            pend = rec
            ca = cb = 0
            pend_names = [(ds[i], tp.dstr(ds[i + 1])) for i in range(1, len(ds) - 1, 2)]
        elif addr == BP_CONF_A:
            ca += 1
        elif addr == BP_CONF_B:
            cb += 1
        elif addr == BP_RES and pend is not None:
            res = int(regs.get('eax', '0'), 16)
            nm = ''
            for sym, name in pend_names:
                if name and all(32 < ord(c) < 127 for c in name) and len(sym) > 7:
                    nm = 'sym#%x(%s)' % (sym[7], name)
                    break
            if not nm and pend_names and len(pend_names[0][0]) > 9:
                # unnamed = a scalarised piece of a local aggregate: symbol id + byte offset (x87s1);
                # tools/fxorder.py prints which source field each id is (e.g. #a = hit+8)
                s0 = pend_names[0][0]
                nm = 'sym#%x+%x' % (s0[7], s0[9])
            w = pend[3] if len(pend) > 3 else 0
            ben = pend[15] if len(pend) > 15 else 0
            key = pend[16] if len(pend) > 16 else 0
            if lastw is not None and w > lastw:
                accepted = []          # weights rise again = a new round (pieces of rejected ranges)
            lastw = w
            hint = ''
            if not res & 0xff and accepted:
                hint = '  (must nest LIFO with: %s)' % ', '.join(accepted[-4:])
            elif res & 0xff:
                accepted.append(nm or '?')
            print('%-28s weight %-4d benefit %-4d key %#x -> %s%s%s%s' % (
                nm or '?', w, ben if ben < 1 << 31 else ben - (1 << 32), key, 'STACK' if res & 0xff else 'MEM',
                '  conflict A x%d' % ca if ca else '', '  conflict B x%d' % cb if cb else '', hint))
            pend = None
        elif addr == BP_DROP:
            rec = ds[0] if ds else []
            names = [(ds[i], tp.dstr(ds[i + 1])) for i in range(1, len(ds) - 1, 2)]
            nm = ''
            for sym, name in names:
                if name and all(32 < ord(c) < 127 for c in name) and len(sym) > 7:
                    nm = 'sym#%x(%s)' % (sym[7], name)
                    break
            if not nm and names and len(names[0][0]) > 9:
                nm = 'sym#%x+%x' % (names[0][0][7], names[0][0][9])
            ben = rec[15] if len(rec) > 15 else 0
            ben = ben - (1 << 32) if ben >= 1 << 31 else ben
            print('  benefit-check %-24s weight %-4d benefit %-4d -> %s  (hit %s)' % (
                nm or '?', rec[3] if len(rec) > 3 else 0, ben, 'kept' if ben >= 1 else 'DROPPED', head[2]))
        elif addr == BP_FST:
            print('    exit-store -> fst')
        elif addr == BP_STORE:
            print('    store-made (0x164)')
    print('log:', log)


if __name__ == '__main__':
    main()
