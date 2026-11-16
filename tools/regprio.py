#!/usr/bin/env python
"""regprio.py - MEASURE the global register allocator's decisions for one function (worker b12, 2026-11-16).

usage:
  python tools/regprio.py src/unit.cpp --fn 0xADDR [--variant SPEC.py NAME] [--callee] [--const V ...] [--all]

Compiles the unit with the build's real cl.exe and flags under the tiepredict breakpoint logger (no source change, no
patched compiler) and prints the TIMELINE of c2's global colouring for that function (notes/vc6_register_allocation.md):
  ins  = a live range entering the priority list (FUN_10731d21, ecx = range record): priority (+0x0c), benefit
         (+0x3c), references (+0x24), first..last block number with loop depth (block record +0x6c low / high word),
         tie key (+0x40), range id (+0x1c) and what it is: `const V` (symbol kind 0x0d, value at [[sym+0x28]+0x18]) or
         `k<kind>#<symbol id>` (k4 = user variable / parameter, k3 = optimizer temporary; ids as in tiepredict).
         `again` = the same record re-entered (after a split / a new round; the list is rebuilt several times).
  COMMIT = a range receiving its register (FUN_10733230, [esp+4] = range, +0x10 = register object, number at +0x1c:
         1 eax 2 ecx 3 edx 4 ebx 6 ebp 7 esi 8 edi), in pop order, with the range's latest `ins` line.
Reading it: ranges are popped by priority (descending); a range live across a call can only take esi, edi, ebx, ebp and
takes the first free one with the lowest neighbour score. Constants start with large NEGATIVE priorities (cost 1 per
use minus N_b per block they are live through), are split, and their pieces re-enter late - so a function-wide
constant gets whatever the case-local variables left over, and which of two constants comes first is decided by the
pieces' priorities shown here.

Default output: only ranges that cross calls (register esi/edi/ebx/ebp) and the constants; --all prints everything.
--const V: only constant V (repeatable). --variant SPEC.py NAME applies the fscore/tryv-style text replacements of
VARIANTS[NAME] (+ CHAIN) to a temporary copy of the unit first, so source forms can be compared without touching src/.
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tiepredict as tp      # noqa: E402  (build_dbg, flags, fn_filter, words, dstr)

LIST_INSERT = 0x10731d21     # ecx = range record, edx = list head
COMMIT = 0x10733230          # [esp+4] = range record with +0x10 = the register object just assigned (+0x1c = number)
PICK = 0x10733101            # end of FUN_10732f7c: ebx = range, edi = register chosen, scores at 0x1079d868[reg]
POP = 0x1072fdff             # colouring loop, a range just popped from the list head: esi = range
REG = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 6: 'ebp', 7: 'esi', 8: 'edi'}


def s32(x):
    return x - (1 << 32) if x & 0x80000000 else x


def variant_source(unit, spec, name):
    ns = {}
    exec(open(spec, encoding='latin-1').read(), ns)
    text = open(unit, encoding='latin-1', newline='').read()
    crlf = '\r\n' in text
    if crlf:
        text = text.replace('\r\n', '\n')
    edits = []
    for n in list(ns.get('CHAIN', [])) + [name]:
        edits += ns['VARIANTS'][n]
    for e in edits:
        if len(e) >= 3 and isinstance(e[0], str) and e[0].endswith('.h') and isinstance(e[2], str):
            sys.exit('header edits are not supported by regprio --variant')
        old, new = e[0], e[1]
        if old not in text:
            sys.exit('variant text not found: %r' % old[:60])
        text = text.replace(old, new, e[2] if len(e) > 2 else 1)
    if crlf:
        text = text.replace('\n', '\r\n')
    src = os.path.join(os.path.dirname(unit), '_regprio_%d_' % os.getpid() + os.path.basename(unit))
    open(src, 'w', encoding='latin-1', newline='').write(text)
    return src


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('--fn', required=True)
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'))
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--const', action='append', type=lambda v: int(v, 0), default=[])
    ap.add_argument('--commits', action='store_true', help='print only the COMMIT lines')
    a = ap.parse_args()
    unit = os.path.abspath(a.unit)
    filt = tp.fn_filter(unit, a.fn)
    dbg = tp.build_dbg()
    base = os.path.join(tp.ROOT, 'build', 'regprio')
    os.makedirs(base, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='rp-', dir=base)
    src = variant_source(unit, a.variant[0], a.variant[1]) if a.variant else unit
    bp = os.path.join(tmp, 'bp.txt')
    open(bp, 'w').write('%x [ecx+0x18]+0:24\n' % tp.FN_START +
                        '%x ecx+0:17 [ecx+0]+0:16 [[ecx+0]+0x28]+0:8 [ecx+0x28]+0:28 [ecx+0x30]+0:28\n' % LIST_INSERT +
                        '%x [esp+4]+0:17 [[esp+4]+0x10]+0:8 esp+4:1\n' % COMMIT +
                        '%x abs+0x1079d868:9\n' % PICK +
                        '%x esi+0:1\n' % POP)
    log = os.path.join(tmp, 'log.txt')
    env = dict(os.environ)
    env['DBG_OUT'] = log
    vc = os.path.join(tp.SHARED, 'tools', 'msvc600-sp5', 'VC98')
    env['INCLUDE'] = os.path.join(vc, 'Include')
    env['PATH'] = tp.BIN + os.pathsep + env.get('PATH', '')
    cmd = [dbg, bp, os.path.join(tp.BIN, 'cl.exe'), '/nologo', '/c'] + tp.flags() + \
        ['/Fo' + os.path.join(tmp, 'u.obj'), '/FAs', '/Fa' + os.path.join(tmp, 'u.asm'), src]
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=900)
    finally:
        if src != unit and os.path.exists(src):
            os.remove(src)
    if not os.path.exists(log):
        sys.exit('no log: %s %s' % (r.stdout, r.stderr))
    cur = '?'
    n = 0
    picks = {}
    last = {}     # range record -> (text, is_const, value)
    out = []        # (kind, key, text)
    for line in open(log, encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if addr == tp.FN_START:
            cur = tp.dstr(ds[0]) if ds else '?'
            continue
        if filt:
            name, cls = filt
            if name not in cur or (cls and cls not in cur):
                continue
        regs = dict(x.split('=') for x in head[3:] if '=' in x)
        if addr == LIST_INSERT and len(ds) >= 5 and len(ds[0]) >= 17 and len(ds[3]) >= 28 and len(ds[4]) >= 28:
            rg, sy, cv, b0, b1 = ds[:5]
            kind = (sy[1] & 0xff) if len(sy) > 1 else -1
            val = s32(cv[6]) if kind == 0xd and len(cv) > 6 else None
            desc = ('const %d' % val) if kind == 0xd else 'k%x#%x' % (kind, sy[7] if len(sy) > 7 else 0)
            key = regs.get('ecx', '?').lstrip('0')
            txt = 'pri=%5d ben=%3d refs=%3d blk %3d(d%d)..%3d(d%d) tie=%-4x id=%-3x %s' % (
                s32(rg[3]), s32(rg[15]), rg[9], b0[27] & 0xffff, b0[27] >> 16, b1[27] & 0xffff, b1[27] >> 16,
                rg[16], rg[7], desc)
            if len(ds) > 5 and ds[5]:      # +0x20 = bit set of the registers still available (word 0 = count?)
                txt += ' av=' + '/'.join('%x' % w for w in ds[5])
            out.append(('ins', key, 'ins %3d %-8s %s%s' % (n, key, txt, '  again' if key in last else ''), val, None))
            last[key] = (txt, val)
            n += 1
        elif addr == POP:
            key = regs.get('esi', '?').lstrip('0')
            txt, val = last.get(key, ('?', None))
            out.append(('pop', key, '  pop %-8s           %s' % (key, txt), val, None))
        elif addr == PICK and ds and len(ds[0]) >= 9:
            picks[regs.get('ebx', '?').lstrip('0')] = ds[0]
        elif addr == COMMIT and len(ds) >= 3 and ds[2] and len(ds[1]) > 7:
            key = ('%x' % ds[2][0]).lstrip('0')
            txt, val = last.get(key, ('?', None))
            reg = REG.get(ds[1][7], '%x' % ds[1][7])
            sc = picks.get(key)
            sct = ('  score edi/ebx/ebp %d/%d/%d' % (s32(sc[8]), s32(sc[4]), s32(sc[6]))) if sc and any(sc) else ''
            out.append(('com', key, '    COMMIT %-8s -> %s   %s%s' % (key, reg, txt, sct), val, reg))
    callee = set(k for kind, k, t, v, reg in out if kind == 'com' and reg in ('esi', 'edi', 'ebx', 'ebp'))
    print('# %s: %d list insertions, %d commits' % (filt[0] if filt else cur, n, sum(1 for o in out if o[0] == 'com')))
    # a pop that is not followed by its own COMMIT = the range got no register there (spilled / split and re-queued)
    keep = []
    for i, o in enumerate(out):
        if o[0] == 'pop':
            nxt = next((x for x in out[i + 1:] if x[0] in ('pop', 'com')), None)
            if nxt and nxt[0] == 'com' and nxt[1] == o[1]:
                continue
            o = (o[0], o[1], o[2] + '   <-- NOT COLOURED (split / spill)', o[3], None)
            callee.add(o[1])
        keep.append(o)
    out = keep
    for kind, key, txt, val, reg in out:
        if a.commits and kind == 'ins':
            continue
        if a.const:
            if val not in a.const:
                continue
        elif not a.all and key not in callee and val is None:
            continue
        print(txt)
    if not os.environ.get('REGPRIO_KEEP'):
        shutil.rmtree(tmp, ignore_errors=True)
    else:
        print('# kept ' + tmp)


if __name__ == '__main__':
    main()
