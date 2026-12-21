#!/usr/bin/env python
"""narrowscan.py - candidates for the XR39 rules NARROW-USES and STORE-FWD-KILL (worker xr42).

usage: python tools/narrowscan.py [--json build/reccmp.json] [--exe build/LEGORacers2.exe] [--fn 0xADDR ...] [-v]
                                  [--top N]

For every open game function (matching < 1, not library, not in notes/parked.md) both listings are decoded with
reloadscan.Exe and each memory operand is keyed by (base class, displacement): base class = ebp / esp / abs / reg
(any other GP register; register names differ between the builds, so all of them share one key per displacement).
  NARROW : at one key the original has more dword `mov r32,[m]` loads and fewer narrow loads (movzx/movsx/mov r8/r16)
           than ours, or the reverse.  Rule NARROW-USES (matching_rules XR39): narrow when the load has one use,
           dword when it has 2+ uses or flows through an int temp.
  FWD    : at one key both sides store, and the original LOADS more often than ours (ours forwards the stored value:
           look for a store through a memory-loaded pointer the original has in between, STORE-FWD-KILL), or fewer
           (the original forwards, ours reloads: something of ours kills the forward or the value went through memory).
Rows are ranked by unmatched bytes (notes/fnindex.md). A heuristic finder: read the cmp.sh diff before editing.
"""
import argparse
import collections
import csv
import json
import os
import re
import sys

import builddir
from capstone import x86_const as X

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from reloadscan import Exe  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))


def keyof(ins, op):
    m = op.mem
    base = ins.reg_name(m.base) if m.base else None
    if m.index:
        return None
    if base is None:
        return ('abs', m.disp & 0xffffffff)
    if base in ('ebp', 'esp'):
        return (base, m.disp)
    return ('reg', m.disp)


SUB = {'eax': ('ax', 'al'), 'ecx': ('cx', 'cl'), 'edx': ('dx', 'dl'), 'ebx': ('bx', 'bl'),
       'esi': ('si',), 'edi': ('di',), 'ebp': ('bp',)}


def pattern(insns, win=10):
    """count loads whose value is stored narrow: 'W' dword load -> r8/r16 store, 'N' narrow load -> store"""
    c = collections.Counter()
    for n, ins in enumerate(insns):
        ops = ins.operands
        if ins.mnemonic not in ('mov', 'movzx', 'movsx') or len(ops) != 2 or ops[1].type != X.X86_OP_MEM \
                or ops[0].type != X.X86_OP_REG:
            continue
        r = ins.reg_name(ops[0].reg)
        wide = ins.mnemonic == 'mov' and ops[1].size == 4
        top = r if r in SUB else next((k for k, v in SUB.items() if r in v), None)
        if top is None:
            continue
        names = (top,) + SUB[top]
        for j in insns[n + 1:n + 1 + win]:
            jo = j.operands
            if j.mnemonic == 'mov' and len(jo) == 2 and jo[0].type == X.X86_OP_MEM and jo[1].type == X.X86_OP_REG \
                    and j.reg_name(jo[1].reg) in names and jo[0].size < 4:
                c['W' if wide else 'N'] += 1
                break
            if j.mnemonic == 'call' or (jo and jo[0].type == X.X86_OP_REG and j.reg_name(jo[0].reg) in names):
                break
    return c


def reloads(insns, win=40):
    """STORE-FWD signature: `mov [R+d], x` followed (R not rewritten, no call) by a load of [R+d].
    Returns Counter keyed by (base class, disp) of such store->reload pairs."""
    c = collections.Counter()
    for n, ins in enumerate(insns):
        ops = ins.operands
        if ins.mnemonic != 'mov' or len(ops) != 2 or ops[0].type != X.X86_OP_MEM:
            continue
        m = ops[0].mem
        if m.index or not m.base:
            continue
        R = ins.reg_name(m.base)
        if R == 'esp':
            continue
        k = keyof(ins, ops[0])
        for j in insns[n + 1:n + 1 + win]:
            jo = j.operands
            if j.mnemonic in ('call', 'ret') or j.mnemonic.startswith('j') and j.mnemonic != 'jmp' and False:
                break
            if j.mnemonic in ('call', 'ret'):
                break
            if len(jo) == 2 and jo[1].type == X.X86_OP_MEM and jo[0].type == X.X86_OP_REG and \
                    jo[1].mem.base == m.base and not jo[1].mem.index and jo[1].mem.disp == m.disp:
                c[k] += 1
                break
            if jo and jo[0].type == X.X86_OP_REG and j.reg_name(jo[0].reg) in ((R,) + SUB.get(R, ())):
                break
            if jo and jo[0].type == X.X86_OP_MEM and jo[0].mem.base == m.base and jo[0].mem.disp == m.disp:
                break
    return c


def scan(insns):
    """per key: Counter of 'ld4', 'ldn', 'st'"""
    c = collections.defaultdict(collections.Counter)
    for ins in insns:
        mn = ins.mnemonic
        ops = ins.operands
        if mn in ('mov', 'movzx', 'movsx') and len(ops) == 2:
            d, s = ops
            if s.type == X.X86_OP_MEM and d.type == X.X86_OP_REG:
                k = keyof(ins, s)
                if k is None:
                    continue
                if mn == 'mov' and s.size == 4:
                    c[k]['ld4'] += 1
                else:
                    c[k]['ldn'] += 1
            elif d.type == X.X86_OP_MEM:
                k = keyof(ins, d)
                if k is not None:
                    c[k]['st'] += 1
    return c


def parked(shared):
    p = os.path.join(shared, 'notes', 'parked.md')
    s = set()
    if os.path.exists(p):
        for ln in open(p, encoding='utf-8', errors='replace'):
            m = re.match(r'\|\s*(0x[0-9a-fA-F]+)', ln)
            if m:
                s.add(int(m.group(1), 16))
    return s


def unmatched(shared):
    p = os.path.join(shared, 'notes', 'fnindex.md')
    u = {}
    for ln in open(p, encoding='utf-8', errors='replace'):
        f = [x.strip() for x in ln.split('|')]
        if len(f) > 7 and f[1].startswith('0x'):
            try:
                u[int(f[1], 16)] = float(f[6])
            except ValueError:
                pass
    return u


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=os.path.join(builddir.default(), 'reccmp.json'))
    ap.add_argument('--exe', default=os.path.join(builddir.default(), 'LEGORacers2.exe'))
    ap.add_argument('--orig', default=None)
    ap.add_argument('--fn', action='append')
    ap.add_argument('--top', type=int, default=60)
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    shared = os.environ.get('LR2_SHARED') or os.path.dirname(HERE)
    if not os.path.exists(os.path.join(shared, 'notes', 'fnindex.md')):
        shared = (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')))
    orig = Exe(a.orig or os.path.join(shared, 'iso', 'install', 'LEGO Racers 2.exe'))
    ours = Exe(a.exe)
    data = json.load(open(a.json))['data']
    lib = set()
    for f in ('library_functions.csv', 'library_functions_strmbase.csv', 'library_functions_xiph.csv'):
        p = os.path.join(shared, 'notes', f)
        if os.path.exists(p):
            for row in csv.reader(open(p, encoding='utf-8', errors='replace')):
                if row and row[0].startswith('0x'):
                    lib.add(int(row[0], 16))
    skip = parked(shared)
    um = unmatched(shared)
    want = {int(x, 16) for x in a.fn} if a.fn else None
    rows = []
    for e in data:
        oa = int(e['address'], 16)
        if e.get('type') != 1 or not e.get('recomp'):
            continue
        if want is not None:
            if oa not in want:
                continue
        elif e.get('matching', 1) >= 1 or e.get('effective_match') or oa in lib or oa in skip \
                or not (0x401000 <= oa < 0x519e90):
            continue
        ra = int(e['recomp'], 16)
        try:
            A = scan(orig.func(oa))
            B = scan(ours.func(ra))
        except Exception as ex:  # noqa
            print('ERR', e['address'], ex, file=sys.stderr)
            continue
        hits = []
        po, pr = pattern(orig.func(oa)), pattern(ours.func(ra))
        if po['W'] != pr['W'] or po['N'] != pr['N']:
            hits.append(('NWPAT', ('pat', 0), po, pr))
        ro, rr = reloads(orig.func(oa)), reloads(ours.func(ra))
        for k in sorted(set(ro) | set(rr), key=str):
            if ro[k] != rr[k]:
                hits.append(('RELOAD-orig' if ro[k] > rr[k] else 'RELOAD-ours', k,
                             collections.Counter(st=ro[k]), collections.Counter(st=rr[k])))
        for k in sorted(set(A) | set(B), key=str):
            o, r = A.get(k, collections.Counter()), B.get(k, collections.Counter())
            if (o['ld4'] > r['ld4'] and r['ldn'] > o['ldn']) or (r['ld4'] > o['ld4'] and o['ldn'] > r['ldn']):
                hits.append(('NARROW', k, o, r))
            if o['st'] and r['st']:
                lo, lr = o['ld4'] + o['ldn'], r['ld4'] + r['ldn']
                if lo != lr:
                    hits.append(('FWD-orig+%d' % (lo - lr) if lo > lr else 'FWD-ours+%d' % (lr - lo), k, o, r))
        if hits:
            rows.append((um.get(oa, 0.0), e, hits))
    rows.sort(key=lambda t: -t[0])
    for u, e, hits in rows[:a.top]:
        kinds = collections.Counter(h[0].split('+')[0] for h in hits)
        print('%s %6.1f %6.2f %-40s %s' % (e['address'], u, 100 * e['matching'], (e.get('name') or '')[:40],
                                          ' '.join('%s:%d' % kv for kv in sorted(kinds.items()))))
        if a.v:
            for kind, k, o, r in hits:
                if kind == 'NWPAT':
                    print('     NWPAT  orig wide->narrow-store=%d narrow=%d | ours %d %d' % (o['W'], o['N'], r['W'], r['N']))
                    continue
                print('     %-12s %-4s %+5d  orig ld4=%d ldn=%d st=%d | ours ld4=%d ldn=%d st=%d' % (
                    kind, k[0], k[1] if k[0] != 'abs' else 0, o['ld4'], o['ldn'], o['st'], r['ld4'], r['ldn'], r['st'])
                    + ('  [0x%x]' % k[1] if k[0] == 'abs' else ''))
    print('# %d functions with hits' % len(rows), file=sys.stderr)


if __name__ == '__main__':
    main()
