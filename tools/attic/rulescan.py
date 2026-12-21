#!/usr/bin/env python3
"""rulescan.py - flag sub-100 rows whose reccmp diff matches a SETTLED rule signature.

Rules (notes/state_of_the_art.md SETTLED):
  IVP-STORE   loop-invariant store hoisted to the preheader END. Signature: a constant store
              (`mov dword ptr [X], imm`) sits in an orig-only block and the same normalised store
              (slot offsets ignored) appears LATER in a recomp-only block of the same hunk (ours
              stores it after some other def), or ours repeats it more often (store left inside
              the loop / not hoisted).
  X87-CSE-ARG x87 values evaluated in call-argument order with `fst [tmp]` spills. Signature:
              orig has more non-popping `fst dword ptr [...]` (spill of a CSE temp) than ours in the
              diff hunks, or ours has more fsin/fcos/fsqrt (CSE missed).

Usage:
  python tools/rulescan.py [--json build/reccmp.json] [--tally notes/residue_tally.tsv]
                           [--all] [--skip 0xA,0xB] [--rule IVP|X87] [-v]
Prints one line per flagged row: addr score size rule evidence. --all scans every reccmp row < 1
instead of the tally rows. Held rows: pass --skip (research_cycle In flight, other claims).
"""
import argparse, json, re, sys, os
from collections import Counter

STK = re.compile(r'\[(ebp|esp) ([+-]) (0x[0-9a-f]+|\d+)\]')
CONST_ST = re.compile(r'^mov (dword|word|byte) ptr (\[[^\]]+\]), (0x[0-9a-f]+|-?\d+)$')
FST = re.compile(r'^fst (dword|qword) ptr \[')
TRIG = re.compile(r'^(fsin|fcos|fsqrt|fsincos)\b')


def clean(t):
    t = t.split('\t')[0].strip()
    return t


def norm(t):
    t = STK.sub(lambda m: '[%s~S]' % m.group(1), t)
    return t


REG = re.compile(r'\b(eax|ebx|ecx|edx|esi|edi|ax|bx|cx|dx|al|bl|cl|dl|ah|bh|ch|dh)\b')
DEF = re.compile(r'^(mov|fstp|fst|lea|fild|fld)\b')


def normr(t):
    return REG.sub('R', norm(t))


def hunks(entry):
    for h in entry.get('diff') or []:
        hdr, blocks = h[0], h[1]
        yield hdr, blocks


def scan_entry(e, verbose=False):
    hits = []
    o_fst = r_fst = o_trig = r_trig = 0
    o_cst = {}
    pairs = [0, 0]
    icopy = [0, 0]
    r_cst = {}
    moved = []
    for hdr, blocks in hunks(e):
        seq = []  # (side, idx, text)
        for b in blocks:
            for side in ('both', 'orig', 'recomp'):
                if side not in b:
                    continue
                for ins in b[side]:
                    t = clean(ins[1])
                    seq.append((side, ins[0], t))
        for side, a, t in seq:
            n = norm(t)
            if side in ('both', 'orig'):
                if FST.match(t):
                    o_fst += 1
                if TRIG.match(t):
                    o_trig += 1
                if CONST_ST.match(t):
                    o_cst[n] = o_cst.get(n, 0) + 1
            if side in ('both', 'recomp'):
                if FST.match(t):
                    r_fst += 1
                if TRIG.match(t):
                    r_trig += 1
                if CONST_ST.match(t):
                    r_cst[n] = r_cst.get(n, 0) + 1
        # moved-later const stores within this hunk
        # true reordering only: compare what precedes the k-th copy of the store in each stream
        # (slots and registers masked, so slot / register swaps do not count; pushes/pops ignored)
        O = [(a, t, normr(t)) for s, a, t in seq if s in ('both', 'orig')]
        R = [(a, t, normr(t)) for s, a, t in seq if s in ('both', 'recomp')]
        for L, side in ((O, 0), (R, 1)):
            for i in range(len(L) - 1):
                if FST.match(L[i][1]) and any(x[1].startswith("fstp ") and "ptr [" in x[1] for x in L[i + 1:i + 3]):
                    pairs[side] += 1
                m = re.match(r"^fstp dword ptr (\[(?:ebp|esp) [^\]]+\])$", L[i][1])
                if m and any(x[1].startswith("mov e") and x[1].endswith(m.group(1)) for x in L[i + 1:i + 3]):
                    icopy[side] += 1
        for i, (a, t, n) in enumerate(O):
            if not CONST_ST.match(t):
                continue
            # identity: the exact text when ours has it once (same slot), else the k-th masked copy
            ex = [j for j, x in enumerate(R) if x[1] == t]
            if len(ex) == 1 and sum(1 for x in O if x[1] == t) == 1:
                j = ex[0]
            else:
                k = sum(1 for x in O[:i] if x[2] == n)
                js = [j for j, x in enumerate(R) if x[2] == n]
                if len(js) <= k:
                    continue
                j = js[k]
            bo = Counter(x[2] for x in O[:i])
            br = Counter(x[2] for x in R[:j])
            extra = [x for x in (br - bo).elements() if DEF.match(x)]
            if extra:
                moved.append((a, t, len(extra)))
            # fc2 direction: ours issues this store EARLIER, ahead of constant stores the original
            # puts before it (those are the hoisted invariant stores, appended at the preheader end)
            early = [x for x in (bo - br).elements() if CONST_ST.match(x)]
            if early:
                moved.append((a, t, -len(early)))
    ivp_extra = []
    for n, c in r_cst.items():
        if c > o_cst.get(n, 0) and o_cst.get(n, 0) > 0:
            ivp_extra.append('%s x%d>%d' % (n, c, o_cst[n]))
    if moved:
        hits.append(('IVP', 'moved:' + ';'.join('%s %s +%d' % (a, t, b) for a, t, b in moved[:3])))
    elif ivp_extra:
        hits.append(('IVP', 'repeat:' + ';'.join(ivp_extra[:3])))
    if pairs[0] > pairs[1] or r_trig > o_trig or icopy[1] > icopy[0]:
        hits.append(('X87', 'icopy %d/%d ' % tuple(icopy) + 'pair %d/%d fst %d/%d trig %d/%d' % (pairs[0], pairs[1], o_fst, r_fst, o_trig, r_trig)))
    return hits


EXE = os.path.join((os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))), 'iso', 'install', 'LEGO Racers 2.exe')
_dis = {}


def orig_loops(addr):
    """backward jumps (jmp_addr, target) in the original function (x86dis)."""
    if addr in _dis:
        return _dis[addr]
    import subprocess
    out = subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'x86dis.py'),
                          EXE, 'func', addr], capture_output=True, text=True).stdout
    res = []
    for line in out.splitlines():
        m = re.match(r'([0-9a-f]{8})\s+j\w+ 0x([0-9a-f]+)$', line.strip())
        if m:
            j, t = int(m.group(1), 16), int(m.group(2), 16)
            if t <= j:
                res.append((j, t))
    _dis[addr] = res
    return res


def preheader(addr, store_va, span=0x60):
    """loop head (target of a backward jump) shortly AFTER the store = store sits in a preheader."""
    for j, t in orig_loops(addr):
        if store_va < t <= store_va + span:
            return t
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default='build/reccmp.json')
    ap.add_argument('--tally', default=None)
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--skip', default='')
    ap.add_argument('--rule', default=None)
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--loops', action='store_true', help='IVP moved: keep only stores followed by a loop head (orig)')
    ap.add_argument('--strict', action='store_true', help='validated signatures only (implies --loops)')
    a = ap.parse_args()
    d = json.load(open(a.json))['data']
    skip = set(x.strip().lower() for x in a.skip.split(',') if x.strip())
    rows = None
    if not a.all:
        tally = a.tally
        if tally is None:
            for c in ('notes/residue_tally.tsv', os.path.join(os.environ.get('LR2_SHARED', ''), 'notes/residue_tally.tsv')):
                if os.path.exists(c):
                    tally = c
                    break
        rows = set()
        for line in open(tally):
            f = line.rstrip('\n').split('\t')
            if f[0].startswith('0x'):
                rows.add(f[0].lower())
    n = nf = 0
    out = []
    for e in d:
        ad = e['address'].lower()
        if e.get('matching', 1) >= 1 or not e.get('diff'):
            continue
        if rows is not None and ad not in rows:
            continue
        if ad in skip:
            continue
        n += 1
        hs = scan_entry(e, a.v)
        if a.rule:
            hs = [h for h in hs if h[0] == a.rule]
        if a.strict:
            # only the validated fc2 direction (`+-N`: ours issues the store ahead of constant stores the
            # original puts before it) and the X87 fst/fstp argument pair or icopy
            hs = [(r, ev) for r, ev in hs if (r == 'IVP' and ' +-' in ev) or r == 'X87']
        if a.loops or a.strict:
            k = []
            for r, ev in hs:
                if r == 'IVP' and ev.startswith('moved:'):
                    vas = [int(x.split()[0], 16) for x in ev[6:].split(';')]
                    heads = [preheader(ad, v) for v in vas]
                    if not any(heads):
                        continue
                    ev = 'loop@%s ' % ','.join(hex(h) for h in heads if h) + ev
                k.append((r, ev))
            hs = k
        if hs:
            nf += 1
            for r, ev in hs:
                out.append((e.get('matching', 0), ad, r, ev, e.get('name', '')))
    out.sort()
    for m, ad, r, ev, name in out:
        print('%s %.4f %-4s %s  %s' % (ad, m, r, name[:40], ev[:200]))
    print('# scanned %d rows, flagged %d' % (n, nf), file=sys.stderr)


if __name__ == '__main__':
    main()
