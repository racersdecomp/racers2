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
import re
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tiepredict as tp      # noqa: E402  (build_dbg, flags, fn_filter, words, dstr)
import builddir              # noqa: E402  (the one build path)

LIST_INSERT = 0x10731d21     # ecx = range record, edx = list head
COMMIT = 0x10733230          # [esp+4] = range record with +0x10 = the register object just assigned (+0x1c = number)
PICK = 0x10733101            # end of FUN_10732f7c: ebx = range, edi = register chosen, scores at 0x1079d868[reg]
POP = 0x1072fdff             # colouring loop, a range just popped from the list head: esi = range
# cmp9: the priority pass FUN_10724b25, per block (ebp = block record, +0x6c = number | depth << 16)
PRIO_ENTRY = 0x10724b25      # edx = register class (0 = integer); one call = one ROUND (priorities are rebuilt)
PRIO_NB = 0x10724c72         # after `imul esi, w`: esi = N_b * w, [esp+0x24] = w = 2^depth
PRIO_DIES = 0x1072540e       # range eax (referenced, dies in the block or already coloured): pri += esi * [eax+0x18]
PRIO_LIVE = 0x10725430       # range eax (referenced, stays live): pri += esi * [eax+0x18]
PRIO_THRU = 0x1072545b       # range eax (live through, not referenced): pri -= esi
RESCUE = 0x107321ca          # FUN_10732152 success: range edi (benefit 0 / -1) forced to benefit 1, only register = its
                             # preferred one ([ebx+0x1c] = register number or the coloured range it copies from/to)
# tie3: the split machinery (notes/vc6_register_allocation.md "tie3 additions"); always logged, shown by --pieces
EV_DEFER = 0x10732031        # FUN_10732001: benefit < 1, first time: flag 0x40, put back behind the positive ranges (esi)
EV_LOCAL = 0x1073207b        # FUN_10732001: benefit < 1 again and one block / no weight: left to the local pass (esi)
EV_CUTALL = 0x10743722       # FUN_10732001: benefit < 1 again: a cut at the head of every block it is live into (ecx)
EV_CUTENTRY = 0x1073df72     # same, for a range that hangs on the function-entry copy of a parameter (ecx)
EV_NOREG = 0x10762f4a        # popped with an empty register set (ecx)
EV_REGION = 0x107223d5       # FUN_10733230 -> FUN_107216f1: lost its LAST register to the commit just made (ecx)
EV_SCAN = 0x1072200a         # region scan of one block: ecx = range, edx = block, [esp+8] = 1 for a region's first block
EV_MARK = 0x107215d7         # a cut marker goes in AFTER instruction ecx, for range id edx
EV_SPLIT = 0x107204d6        # the splitter runs on the set of marked ranges (a new priority round follows)
EV_NEW1 = 0x10720d54         # new piece eax of parent ebx: the part that crosses block boundaries
EV_NEW2 = 0x10721475         # new piece esi (parent at +0x14): starts at a use inside a block (a reload)
EV_NEW3 = 0x10721540         # new piece esi (parent at +0x14): starts at a definition
EV_BATCH = 0x107216f1        # FUN_10733230: the set edx of ranges that lost their last register to this commit
EV_NOFREE = 0x1074d3c2       # batched mode: block ecx has no free register at all, range edx is cut inside it
EV_NAMES = {EV_DEFER: 'DEFER', EV_LOCAL: 'TO-LOCAL', EV_CUTALL: 'CUT-EVERY-BLOCK', EV_CUTENTRY: 'CUT-AT-ENTRY-COPY',
            EV_NOREG: 'NO-REGISTER', EV_REGION: 'LOST-LAST-REGISTER'}
EV_HOW = {EV_NEW1: 'across blocks', EV_NEW2: 'from a use', EV_NEW3: 'from a def'}
SAVE_COST = 3                # measured (cmp9 grid b.cpp): a callee-saved register that holds ONLY constants is kept
                             # when the benefits of the ranges coloured to it sum to >= 3, else they revert to immediates
REG = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 6: 'ebp', 7: 'esi', 8: 'edi'}


def s32(x):
    return x - (1 << 32) if x & 0x80000000 else x


def range_desc(sy, cv):
    """op97: label of a range record's symbol. Constant symbols (kind 0x0d) are keyed by FUN_10727f41 on the value
    node's OPERAND KIND + value: kind 7 = immediate (`const V`, value at node+0x18), kind 3/4 = ADDRESS constant
    (`addr@SYM`, the addressed symbol at node+0x14). Before op97 every kind-3 symbol printed as `const <node+0x18>`
    (0x50a470 showed &StackSpace2D / &TriList as two extra "const 0" ranges)."""
    kind = (sy[1] & 0xff) if len(sy) > 1 else -1
    if kind != 0xd:
        return 'k%x#%x' % (kind, sy[7] if len(sy) > 7 else 0)
    nk = (cv[2] & 0xff) if len(cv) > 2 else 7
    if nk != 7 and len(cv) > 5:
        return 'addr@%x' % cv[5]
    return 'const %d' % s32(cv[6]) if len(cv) > 6 else 'const ?'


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
    ap.add_argument('unit', nargs='?')
    ap.add_argument('--fn')
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'))
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--const', action='append', type=lambda v: int(v, 0), default=[])
    ap.add_argument('--commits', action='store_true', help='print only the COMMIT lines')
    ap.add_argument('--nb', action='store_true', help='per-block N_b table and per-range priority terms (cmp9)')
    ap.add_argument('--who', action='append', default=[], help='with --nb: only ranges whose description contains this')
    ap.add_argument('--pieces', action='store_true',
                    help='tie3: the split record (who lost its last register to whom, cuts, pieces) and a row per '
                         'range / piece with parent, blocks, priority, benefit, tie key, preference, round, register; '
                         '--who SUBSTR / id=N / #N filters (a piece matches through its ancestors), --all = also unsplit')
    ap.add_argument('--scan', action='store_true', help='with --pieces: every block of the region scan')
    ap.add_argument('--quiet', action='store_true', help='with --pieces / --nb: skip the insertion / commit timeline')
    ap.add_argument('--round', type=int, default=1, help='with --nb: which priority round to print (default 1; 0 = all)')
    ap.add_argument('--blk', action='append', type=int, default=[],
                    help='with --nb: list the values referenced in this block (repeatable)')
    ap.add_argument('--selftest', nargs='?', const='probes', choices=['probes', 'real'],
                    help='check the cmp9 model on built-in probes (and, with `real`, on three project functions)')
    a = ap.parse_args()
    if a.selftest:
        sys.exit(selftest(a.selftest == 'real'))
    if not a.unit or not a.fn:
        ap.error('unit and --fn are required')
    res = measure(a.unit, a.fn, a.variant)
    report(res, a)


def measure(unit, fn, variant=None, keep_asm=False):
    """Compile under the logger and parse one function; returns dict(name, out, rounds, descs, n, asm)."""
    tmp = compile_unit(unit, variant)
    res = parse(tmp, tp.fn_filter(os.path.abspath(unit), fn), keep_asm)
    if not os.environ.get('REGPRIO_KEEP'):
        shutil.rmtree(tmp, ignore_errors=True)
    else:
        print('# kept ' + tmp)
    return res



CMP_FN = 0x1070f6ae          # op32: the commutative-operand comparator FUN_1070f6ae (tiepredict CMP_FN)


def poke_line():
    """op32 (chained forces): env REGPRIO_POKE = 'HIT:REG+OFF=HEX,...' in tools/tiepredict.py --poke syntax (comparator
    hit numbers as tiepredict --all / --hits print them) -> one c2force logger line writing those operand rank keys, so an
    operand-order force (tiepredict) and a priority force (regsplit --force) act in the SAME compile. '' when unset."""
    spec = os.environ.get('REGPRIO_POKE', '').strip()
    if not spec:
        return ''
    acts = []
    for pk in re.split(r'[,;\s]+', spec):
        m = re.match(r'^(\d+):e?([a-d]x|[sd]i|bp)\+(?:0x)?([0-9a-fA-F]+)=(?:0x)?([0-9a-fA-F]+)$', pk)
        if not m:
            sys.exit('REGPRIO_POKE: bad poke %r (want HIT:edx+0xc=HEX)' % pk)
        acts.append('w%s:m%s+%x=%s' % (m.group(1), m.group(2), int(m.group(3), 16), m.group(4)))
    return '%x %s\n' % (CMP_FN, ' '.join(acts))


def compile_unit(unit, variant=None, li=None):
    """Compile the unit under the logger; returns the temporary directory holding log.txt and u.asm.
    op223: li = write actions for the list-insert breakpoint; then ONLY that breakpoint is set, with no dumps (fast)."""
    unit = os.path.abspath(unit)
    if li is not None or os.environ.get('REGPRIO_DBG') == 'force' or os.environ.get('REGPRIO_POKE'):   # write actions (c2force.c)
        import c2replay as _C
        import c2replay_force as _CF
        dbg = _CF.debugger(_C)
    else:
        dbg = tp.build_dbg()
    base = os.path.join(builddir.default(), 'regprio')
    os.makedirs(base, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='rp-', dir=base)
    src = variant_source(unit, variant[0], variant[1]) if variant else unit
    bp = os.path.join(tmp, 'bp.txt')
    if li is not None:
        open(bp, 'w').write('%x ecx+0xc:1%s\n' % (LIST_INSERT, li))
    else:
        open(bp, 'w').write('%x [ecx+0x18]+0:24' % tp.FN_START + os.environ.get('REGPRIO_FNS', '') + '\n' +   # op71: gate (A<hit>)
                            '%x ecx+0:17 [ecx+0]+0:16 [[ecx+0]+0x28]+0:8 [ecx+0x28]+0:28 [ecx+0x30]+0:28 '
                            '[[ecx+0x20]+0]+0:3 [ecx+0x34]+0:3 [[ecx+0x34]+4]+0:8' % LIST_INSERT +
                            os.environ.get('REGPRIO_LI', '') + '\n' +   # write actions (regsplit --force, c2force logger)
                            '%x [esp+4]+0:17 [[esp+4]+0x10]+0:8 esp+4:1\n' % COMMIT +
                            '%x abs+0x1079d868:9\n' % PICK +
                            '%x esi+0:1\n' % POP +
                            '%x esp+0:1 ecx+0x24:1' % PRIO_ENTRY + os.environ.get('REGPRIO_PE', '') + '\n' +   # op71: R (round count)
                            '%x ebp+0x6c:1 esp+0x24:1' % PRIO_NB + os.environ.get('REGPRIO_NBW', '') + '\n' +   # op71: N<blk>:<d> (regsplit --nb)
                            # fab32: also the symbol + value node, so a record is labelled at first sight
                            '%x eax+0x18:1 [eax+0]+0:16 [[eax+0]+0x28]+0:8\n' % PRIO_DIES +
                            '%x eax+0x18:1 [eax+0]+0:16 [[eax+0]+0x28]+0:8\n' % PRIO_LIVE +
                            '%x eax+0:1\n' % PRIO_THRU +
                            '%x ebx+0x1c:1\n' % RESCUE +
                            ''.join('%x %s+0x1c:1\n' % (ad, rg) for ad, rg in (
                                (EV_DEFER, 'esi'), (EV_LOCAL, 'esi'), (EV_CUTALL, 'ecx'), (EV_CUTENTRY, 'ecx'),
                                (EV_NOREG, 'ecx'), (EV_REGION, 'ecx'))) +
                            '%x ecx+0x1c:1 edx+0x6c:1 esp+8:1 [[esp+4]+0]+0:3\n' % EV_SCAN +
                            '%x [edx+0]+0:3 [[edx+0]+4]+0:3 [[[edx+0]+4]+4]+0:3 [[[[edx+0]+4]+4]+4]+0:3 '
                            '[[[[[edx+0]+4]+4]+4]+4]+0:3\n' % EV_BATCH +
                            '%x ecx+0x6c:1 edx+0x1c:1\n' % EV_NOFREE +
                            '%x ecx+0:5 [ecx+0]+0:5\n' % EV_MARK +
                            '%x [edx+0]+0:3\n' % EV_SPLIT +
                            '%x eax+0x1c:1 ebx+0x1c:1\n' % EV_NEW1 +
                            '%x esi+0x1c:1 [esi+0x14]+0x1c:1\n' % EV_NEW2 +
                            '%x esi+0x1c:1 [esi+0x14]+0x1c:1\n' % EV_NEW3 +
                            os.environ.get('REGPRIO_BP', '').replace(';', '\n') + '\n' + poke_line())   # extra lines; op32 pokes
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
    return tmp


def parse(tmp, filt, keep_asm=False):
    """Read the logger output for the function selected by filt = (name substring, class substring or None)."""
    log = os.path.join(tmp, 'log.txt')
    cur = '?'
    n = 0
    picks = {}
    last = {}     # range record -> (text, is_const, value)
    out = []        # (kind, key, text)
    rounds = []     # cmp9: one per FUN_10724b25 call of class 0: dict(blocks=[(blk, depth, w, N)], terms={key: [..]})
    rnd = None
    descs = {}      # range record -> latest description
    rescued = {}    # range record -> preferred register number / range id at the time of the rescue
    info = {}       # range record -> (pri, ben, refs, desc, val) of the latest ins
    # tie3: split pieces. One object per range record LIFETIME (a split frees the parent, its record can be reused).
    tl = []         # chronological: ('round', n) ('ins', o) ('pop', o) ('com', o, reg) ('ev', addr, o) ('scan', ...) ...
    objs = []
    curobj = {}     # record address -> object
    byid = {}       # range id -> object
    base_line = [0]

    def new_obj(key, rid, parent=None, how=''):
        o = {'n': len(objs), 'key': key, 'id': rid, 'parent': parent, 'how': how, 'ins': [], 'reg': None,
             'desc': parent['desc'] if parent else '?', 'val': None, 'fate': [], 'kids': []}
        objs.append(o)
        curobj[key] = o
        if rid is not None:
            byid[rid] = o
        if parent:
            parent['kids'].append(o)
        return o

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
            if not tp.fn_match((name, cls), cur):
                continue
        regs = dict(x.split('=') for x in head[3:] if '=' in x)
        if addr == PRIO_ENTRY:
            rnd = None
            if int(regs.get('edx', '1'), 16) == 0:
                rnd = {'blocks': [], 'terms': {}, 'ins': {}}
                rounds.append(rnd)
                tl.append(('round', len(rounds)))
                if len(ds) > 1 and ds[1]:
                    base_line[0] = ds[1][0]
            continue
        if addr in EV_NAMES and ds and ds[0]:
            o = byid.get(ds[0][0])
            if o is not None:
                o['fate'].append((len(rounds), EV_NAMES[addr]))
            tl.append(('ev', addr, o, ds[0][0]))
            continue
        if addr == EV_SCAN and len(ds) >= 4 and ds[0] and ds[1]:
            tl.append(('scan', byid.get(ds[0][0]), ds[1][0] & 0xffff, ds[1][0] >> 16, ds[2][0] if ds[2] else 0,
                       ds[3][2] if len(ds[3]) > 2 and ds[3][0] == 0 else 0))
            continue
        if addr == EV_MARK and len(ds) >= 2 and len(ds[0]) >= 5:
            nxt = ds[1] if len(ds[1]) >= 5 else [0] * 5
            ln = (nxt[4] & 0xffff) or (ds[0][4] & 0xffff)
            tl.append(('mark', byid.get(int(regs.get('edx', '0'), 16)), base_line[0] + ln if ln else 0, nxt[1],
                       int(regs.get('edx', '0'), 16)))
            continue
        if addr == EV_SPLIT:
            tl.append(('split',))
            continue
        if addr == EV_BATCH:
            ids = []
            for ch in ds:                       # bit-set chunks: [first bit number, next chunk, 32 bits]
                if len(ch) > 2 and ch[2]:
                    ids += [ch[0] + b for b in range(32) if ch[2] >> b & 1]
            more = bool(len(ds) > 4 and len(ds[4]) > 1 and ds[4][1])
            tl.append(('batch', [byid.get(i) for i in ids], ids, more))
            continue
        if addr == EV_NOFREE and len(ds) >= 2 and ds[0] and ds[1]:
            tl.append(('nofree', byid.get(ds[1][0]), ds[0][0] & 0xffff, ds[1][0]))
            continue
        if addr in EV_HOW and len(ds) >= 2 and ds[0] and ds[1]:
            key = regs.get('eax' if addr == EV_NEW1 else 'esi', '?').lstrip('0')
            par = byid.get(ds[1][0])
            if par is not None and par['key'] == key:      # cannot happen: a piece is a new record
                par = None
            o = new_obj(key, ds[0][0], par, EV_HOW[addr])
            tl.append(('new', o))
            continue
        if addr in (PRIO_NB, PRIO_DIES, PRIO_LIVE, PRIO_THRU):
            if rnd is None:
                continue
            nw = s32(int(regs.get('esi', '0'), 16))
            if addr == PRIO_NB:
                bw = ds[0][0] if ds and ds[0] else 0
                w = ds[1][0] if len(ds) > 1 and ds[1] else 1
                rnd['blocks'].append((bw & 0xffff, bw >> 16, w, nw // w if w else nw))
            elif rnd['blocks']:
                key = regs.get('eax', '?').lstrip('0')
                cost = s32(ds[0][0]) if ds and ds[0] else 0
                bi = len(rnd['blocks']) - 1
                kind = {PRIO_DIES: 'd', PRIO_LIVE: 'r', PRIO_THRU: 't'}[addr]
                rnd['terms'].setdefault(key, []).append((bi, kind, -nw if addr == PRIO_THRU else nw * cost, cost))
                if addr != PRIO_THRU and len(ds) >= 3 and len(ds[1]) > 7:
                    # fab32: label the record where the priority pass first references it. A record that never enters
                    # the list in this round (a once-used constant) used to take the label of a LATER reuse of the
                    # same record (fab31: two extra 'const 0' / 'const 1' that were 16 and 15).
                    rnd.setdefault('seen', {}).setdefault(key, range_desc(ds[1], ds[2]))
            continue
        if addr == RESCUE:
            rescued[regs.get('edi', '?').lstrip('0')] = ds[0][0] if ds and ds[0] else 0
            continue
        if addr == LIST_INSERT and len(ds) >= 5 and len(ds[0]) >= 17 and len(ds[3]) >= 28 and len(ds[4]) >= 28:
            rg, sy, cv, b0, b1 = ds[:5]
            kind = (sy[1] & 0xff) if len(sy) > 1 else -1
            val = s32(cv[6]) if kind == 0xd and len(cv) > 6 else None
            desc = range_desc(sy, cv)
            if desc.startswith('addr@'):
                val = None
            if kind == 0xd and os.environ.get('REGPRIO_SYM') and len(cv) > 2:   # op97: which constant SYMBOL
                # (FUN_10727f41 keys it on operand kind + value) and the value node's kind/type ([+8] byte, [+0xa] word)
                desc += ' sym=%x nk=%x nt=%x' % (rg[0], cv[2] & 0xff, (cv[2] >> 16) & 0xffff)
            key = regs.get('ecx', '?').lstrip('0')
            txt = 'pri=%5d ben=%3d refs=%3d blk %3d(d%d)..%3d(d%d) tie=%-4x id=%-3x %s' % (
                s32(rg[3]), s32(rg[15]), rg[9], b0[27] & 0xffff, b0[27] >> 16, b1[27] & 0xffff, b1[27] >> 16,
                rg[16], rg[7], desc)
            o = curobj.get(key)
            if o is None or (o['id'] is not None and o['id'] != rg[7]):
                o = new_obj(key, rg[7])
            o['id'] = rg[7]
            byid[rg[7]] = o
            o['desc'], o['val'] = desc, val
            avail = ds[5][2] if len(ds) > 5 and len(ds[5]) > 2 and ds[5][0] == 0 else 0
            pref = None
            if len(ds) > 7 and len(ds[6]) > 2 and ds[6][1] and len(ds[7]) > 7:
                pref = (ds[7][7], s32(ds[6][2]), ds[6][0] != 0)     # (register number / range id, count, more entries)
            o['ins'].append({'round': len(rounds), 'pri': s32(rg[3]), 'ben': s32(rg[15]), 'refs': rg[9],
                             'b0': b0[27] & 0xffff, 'd0': b0[27] >> 16, 'b1': b1[27] & 0xffff, 'd1': b1[27] >> 16,
                             'tie': rg[16], 'f5': (rg[1] >> 8) & 0xff, 'f6': (rg[1] >> 16) & 0xff, 'avail': avail,
                             'pref': pref})
            tl.append(('ins', o))
            out.append(('ins', key, 'ins %3d %-8s %s%s' % (n, key, txt, '  again' if key in last else ''), val, None))
            last[key] = (txt, val)
            descs[key] = desc
            info[key] = (s32(rg[3]), s32(rg[15]), rg[9], desc, val)
            if rounds:
                rounds[-1]['ins'].setdefault(key, (s32(rg[3]), desc))
            n += 1
        elif addr == POP:
            key = regs.get('esi', '?').lstrip('0')
            txt, val = last.get(key, ('?', None))
            out.append(('pop', key, '  pop %-8s           %s' % (key, txt), val, None))
            tl.append(('pop', curobj.get(key)))
        elif addr == PICK and ds and len(ds[0]) >= 9:
            picks[regs.get('ebx', '?').lstrip('0')] = ds[0]
        elif addr == COMMIT and len(ds) >= 3 and ds[2] and len(ds[1]) > 7:
            key = ('%x' % ds[2][0]).lstrip('0')
            txt, val = last.get(key, ('?', None))
            reg = REG.get(ds[1][7], '%x' % ds[1][7])
            sc = picks.get(key)
            sct = ('  score edi/ebx/ebp %d/%d/%d esi %d' % (s32(sc[8]), s32(sc[4]), s32(sc[6]), s32(sc[7]))) if sc and any(sc) else ''   # op73: + esi
            if key in rescued:
                sct += '  PREF-RESCUED (ben forced to 1; FUN_10732152)'
            out.append(('com', key, '    COMMIT %-8s -> %s   %s%s' % (key, reg, txt, sct), val, reg,
                        info.get(key), key in rescued))
            rescued.pop(key, None)
            o = curobj.get(key)
            if o is not None:
                o['reg'] = reg
                o['round_col'] = len(rounds)
                o['score'] = sc
            tl.append(('com', o, reg))
    asm = ''
    if keep_asm and os.path.exists(os.path.join(tmp, 'u.asm')):
        asm = open(os.path.join(tmp, 'u.asm'), encoding='latin-1').read()
    return {'name': filt[0] if filt else cur, 'out': out, 'rounds': rounds, 'descs': descs, 'n': n, 'asm': asm,
            'tl': tl, 'objs': objs}


def regset(bits):
    return ','.join(REG[i] for i in (1, 2, 3, 7, 8, 4, 6) if bits >> i & 1) or 'none'


def obj_text(o, which=-1):
    """One line for a range / piece object from its latest (or which-th) list insertion."""
    if o is None:
        return '(range never listed)'
    head = '#%-3d id=%-3x %-10s' % (o['n'], o['id'] or 0, o['desc'])
    if not o['ins']:
        return head + ' (never listed)'
    i = o['ins'][which]
    pref = ''
    if i['pref']:
        pref = ' pref=%s x%d%s' % (REG.get(i['pref'][0], 'id%x' % i['pref'][0]), i['pref'][1], '+' if i['pref'][2] else '')
    return head + ' blk %3d(d%d)..%3d(d%d) refs=%3d pri=%5d ben=%4d tie=%-4x can=%s%s' % (
        i['b0'], i['d0'], i['b1'], i['d1'], i['refs'], i['pri'], i['ben'], i['tie'], regset(i['avail']), pref)


def print_pieces(res, a):
    """tie3: the split record. Part 1 = every split in order (who took the last register, the region scan with the
    registers still free, the cuts, the pieces made). Part 2 = one row per range / piece with its ancestry."""
    tl, objs = res['tl'], res['objs']

    def want(o):
        if not a.who:
            return True
        while o is not None:
            if any(w in o['desc'] or w == 'id=%x' % (o['id'] or 0) or w == '#%d' % o['n'] for w in a.who):
                return True
            o = o['parent']
        return False

    print('# split record (R = priority round; `can` = registers still possible at the list insertion)')
    rnd = 0
    lastcom = None
    shown_com = None
    for i, e in enumerate(tl):
        k = e[0]
        if k == 'round':
            rnd = e[1]
        elif k == 'com':
            lastcom = e
        elif k == 'ev':
            o = e[2]
            if not want(o):
                continue
            if e[1] in (EV_REGION, EV_NOREG) and lastcom is not None and shown_com is not lastcom:
                print('R%-2d COMMIT -> %s  %s' % (rnd, lastcom[2], obj_text(lastcom[1])))
                shown_com = lastcom
            print('R%-2d   %-18s %s' % (rnd, EV_NAMES[e[1]], obj_text(o) if o else 'id=%x' % e[3]))
        elif k == 'scan':
            if want(e[1]) and a.scan:
                print('R%-2d       scan blk %3d(d%d)%s free so far: %s' % (
                    rnd, e[2], e[3], ' REGION START' if e[4] else '             ', regset(e[5])))
        elif k == 'mark':
            if want(e[1]):
                print('R%-2d       CUT id=%x before %s' % (
                    rnd, e[4], ('source line %d' % e[2]) if e[2] else 'an instruction with no line', ))
        elif k == 'batch':
            sel = [o for o in e[1] if o is not None and want(o)]
            if not sel:
                continue
            if lastcom is not None and shown_com is not lastcom:
                print('R%-2d COMMIT -> %s  %s' % (rnd, lastcom[2], obj_text(lastcom[1])))
                shown_com = lastcom
            nblk = max([i['b1'] for o in objs for i in o['ins'] if i['b1'] != 0xffff] or [0])
            print('R%-2d   %d range(s) lost their last register%s:' % (
                rnd, len(e[2]), ' (BATCHED: >= 3 ranges and >= 100 blocks, all cut together at the borders of '
                'block regions that share a free register)' if len(e[2]) >= 3 and nblk >= 100 else
                ' (each scanned on its own: cut before the first reference with no register free since the last cut)'))
            for o in sel:
                print('R%-2d       %s' % (rnd, obj_text(o)))
        elif k == 'nofree':
            if want(e[1]) and a.scan:
                print('R%-2d       blk %3d has no free register: id=%x cut inside it' % (rnd, e[2], e[3]))
        elif k == 'split':
            print('R%-2d   -- splitter runs; priorities are rebuilt (round %d follows)' % (rnd, rnd + 1))
        elif k == 'new':
            o = e[1]
            if want(o):
                print('R%-2d       piece #%d id=%x of #%s (%s)' % (
                    rnd, o['n'], o['id'], o['parent']['n'] if o['parent'] else '?', o['how']))
    print('# ranges and pieces (parent = the range it was cut from; fate = what the colouring did with it)')
    for o in objs:
        if not want(o) or not o['ins']:
            continue
        if not a.all and not o['parent'] and not o['kids']:
            continue
        fate = []
        if o['reg']:
            fate.append('-> %s in round %d' % (o['reg'], o.get('round_col', 0)))
        fate += ['%s(R%d)' % (nm, r) for r, nm in o['fate']]
        if o['kids']:
            fate.append('cut into ' + ' '.join('#%d' % c['n'] for c in o['kids']))
        if not fate:
            fate.append('no register (stack / local pass)')
        print('%s first R%d %s| %s' % (obj_text(o), o['ins'][0]['round'],
                                       ('of #%d %s ' % (o['parent']['n'], o['how'])) if o['parent'] else '',
                                       '; '.join(fate)))


def final_commits(out):
    """The colouring that stands at the end: the last COMMIT of every range record."""
    fin = {}
    for o in out:
        if o[0] == 'com':
            fin[o[1]] = o
    return list(fin.values())


def const_verdicts(out):
    """cmp9 rule G16: per callee-saved register, sum the benefits of the ranges that end up in it. A register that
    holds only constants keeps them when the sum is >= SAVE_COST (3); one that also holds a variable keeps every
    constant coloured to it. Returns [(value, reg, ben, rescued, keep, why)]."""
    byreg = {}
    for o in final_commits(out):
        if o[4] in ('esi', 'edi', 'ebx', 'ebp') and o[5]:
            byreg.setdefault(o[4], []).append(o)
    res = []
    for reg, lst in sorted(byreg.items()):
        tot = sum(o[5][1] for o in lst)
        hasvar = any(o[3] is None for o in lst)
        for o in lst:
            if o[3] is None:
                continue
            keep = hasvar or tot >= SAVE_COST
            why = 'shares %s with a variable' % reg if hasvar else '%s holds only constants, benefits sum %d %s %d' % (
                reg, tot, '>=' if tot >= SAVE_COST else '<', SAVE_COST)
            res.append((o[3], reg, o[5][1], o[6], keep, why))
    return res


def print_nb(res, a):
    rounds, descs = res['rounds'], res['descs']
    sel = range(len(rounds)) if a.round == 0 else [a.round - 1]
    for ri in sel:
        if ri >= len(rounds):
            continue
        r = rounds[ri]
        print('# round %d: %d blocks with candidates. N_b = values referenced in the block; term = N_b x 2^depth x cost'
              % (ri + 1, len(r['blocks'])))
        print('#   blk(depth)=N_b : ' + ' '.join('%d(d%d)=%d' % (b, d, nb) for b, d, w, nb in r['blocks']))
        for bn in a.blk:
            for bi, (b, d, w, nb) in enumerate(r['blocks']):
                if b != bn:
                    continue
                vals = [((r.get('seen', {}).get(k) or r['ins'].get(k, (None, descs.get(k, '?')))[1]), t[3], t[1]) for k, ts in r['terms'].items()
                        for t in ts if t[0] == bi and t[1] != 't']
                thru = [(r.get('seen', {}).get(k) or r['ins'].get(k, (None, descs.get(k, '?')))[1]) for k, ts in r['terms'].items()
                        for t in ts if t[0] == bi and t[1] == 't']
                print('#   block %d(d%d): N_b=%d = %d candidates referenced [%s] + %d others (temporaries / evicted / not '
                      'candidates); live through: [%s]' % (
                          b, d, nb, len(vals),
                          ', '.join('%s c%d%s' % (v, c, '(ends)' if k == 'd' else '') for v, c, k in vals),
                          nb - len(vals), ', '.join(thru)))
        for key, terms in r['terms'].items():
            pri, desc = r['ins'].get(key, (None, descs.get(key, '?')))
            desc = r.get('seen', {}).get(key) or desc
            if a.who and not any(w in desc for w in a.who):
                continue
            if not a.who and pri is None:
                continue
            gain = sum(t[2] for t in terms if t[1] != 't')
            loss = -sum(t[2] for t in terms if t[1] == 't')
            tot = gain - loss
            flag = '' if pri is None or pri == tot else '   (list priority %d: MODEL MISMATCH)' % pri
            print('  %-10s %-8s pri %5d = +%d referenced -%d live-through%s' % (desc, key, tot, gain, loss, flag))
            line = '      '
            for bi, kind, amt, cost in terms:
                b, d, w, nb = r['blocks'][bi]
                part = '%d:%+d' % (b, amt) + ('' if kind == 't' else '(c%d)' % cost)
                if len(line) + len(part) > 150:
                    print(line)
                    line = '      '
                line += part + ' '
            print(line)


def report(res, a):
    full = res['out']
    out = [o[:5] for o in full]
    n = res['n']
    filt = (res['name'],)
    cur = res['name']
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
        if a.quiet:
            break
        if a.commits and kind == 'ins':
            continue
        if a.const:
            if val not in a.const:
                continue
        elif not a.all and key not in callee and val is None:
            continue
        print(txt)
    for val, reg, ben, resc, keep, why in const_verdicts(full):
        print('# G16 const %d in %s ben=%d%s: predicted %s (%s)' % (
            val, reg, ben, ' pref-rescued' if resc else '', 'REGISTER' if keep else 'IMMEDIATES', why))
    if a.nb:
        print_nb(res, a)
    if a.pieces:
        print_pieces(res, a)


# ---- selftest (cmp9): probes whose outcome was measured with the unmodified compiler -------------------------------
SELFTEST_SRC = r'''
extern int G(int);
extern int ga, gb, gc, gd, ge, gf, gg, gh;
struct S { int a, b, c, d, e, f, g, h; };
void h0(S* s) { s->b = 7; G(1); s->c = 7; G(2); }
void h1a(S* s) { s->b = 7; G(1); s->c = 7; G(2); int x = G(3); int y = G(4); G(5); G(x); G(y); G(x + y); }
void h1c(S* s) { s->b = 7; G(1); s->c = 7; G(2); s->d = 7; G(3); }
int h2a(S* s) { s->b = 0; G(1); int v = 0; do { v += G(v); } while (v < 10); return v; }
int h2b(S* s) { s->b = 7; G(1); s->c = 7; int v = 7; do { v += G(v); } while (v < 100); return v; }
int h2c(S* s) { s->b = 7; G(1); int v = 7; do { v += G(v); } while (v < 100); return v; }
void a0() { ga = 7; G(1); gb = 7; G(2); }
void a1() { ga = 7; G(1); gb = 7; G(2); int x = G(3); G(4); G(x); }
void a2() { ga = 7; G(1); gb = 7; G(2); gc = 7; int x = G(3); G(4); G(x); }
void a3() { ga = 7; G(1); gb = 7; G(2); gc = 7; G(3); }
void a4() { ga = 7; G(1); gb = 7; G(2); gc = 7; G(3); gd = 7; G(4); }
void b1() { ga = 7; G(1); gb = 7; G(2); gc = 9; G(3); gd = 9; G(4); }
void b2() { ga = 7; G(1); gb = 7; G(2); gc = 9; G(3); gd = 9; G(4); ge = 9; G(5); }
void b3() { ga = 7; G(1); gb = 7; G(2); gf = 7; G(6); gc = 9; G(3); gd = 9; G(4); ge = 9; G(5); }
void d1() { ga = 7; gb = 9; G(1); gc = 7; gd = 9; G(2); ge = 7; gf = 9; G(3); }
void d2() { ga = 7; gb = 9; G(1); gc = 7; gd = 9; G(2); ge = 7; G(3); gf = 7; G(4); }
void e1() { int x = G(3); G(4); G(x); ga = 7; G(1); gb = 7; G(2); }
void f1() { int x = G(3); ga = 7; G(1); gb = 7; G(x); }
void L2(S* s, int n) { for (int i = 0; i < n; i++) { s[i].b = 7; G(i); s[i].c = 7; } }
void L3(S* s, int n) { for (int i = 0; i < n; i++) { s[i].b = 7; G(i); s[i].c = 7; s[i].d = 7; } }
'''
SELFTEST_FNS = ['h0', 'h1a', 'h1c', 'h2a', 'h2b', 'h2c', 'a0', 'a1', 'a2', 'a3', 'a4', 'b1', 'b2', 'b3', 'd1', 'd2',
                'e1', 'f1', 'L2', 'L3']
SELFTEST_REAL = [('src/checkpoint.cpp', '0x4bc1c0'), ('src/carai.cpp', '0x456a00'), ('src/renderstate.cpp', '0x4e2850')]


def asm_body(asm, name, cls=None):
    import re
    for m in re.finditer(r'^(\S*%s\S*)\s+PROC.*?^\1\s+ENDP' % re.escape(name), asm, re.S | re.M):
        if not cls or cls in m.group(1):
            return m.group(0)
    return ''


def asm_const_in_reg(body, reg, val):
    import re
    pat = r'^\s+xor\s+%s, %s\b' % (reg, reg) if val == 0 else r'^\s+mov\s+%s, %d\b' % (reg, val)
    return re.search(pat, body, re.M) is not None


def selftest_one(res, name, tally, verbose, cls=None):
    body = asm_body(res['asm'], name, cls)
    if not body:
        print('  %s: function not found in the listing' % name)
        tally['err'] += 1
        return
    for r in res['rounds']:
        for key, (pri, desc) in r['ins'].items():
            if key in r['terms']:
                tally['pri_n'] += 1
                tally['pri_ok'] += (sum(t[2] for t in r['terms'][key]) == pri)
    for o in res.get('objs', []):            # tie3: a split piece lies inside its parent and keeps the tie key
        p = o['parent']
        if p is None or not o['ins'] or not p['ins']:
            continue
        i, j = o['ins'][0], p['ins'][-1]
        tally['pc_n'] = tally.get('pc_n', 0) + 1
        tally['pc_ok'] = tally.get('pc_ok', 0) + (i['tie'] == j['tie'] and o['desc'] == p['desc'])
    seen = set()
    for val, reg, ben, resc, keep, why in const_verdicts(res['out']):
        if (val, reg) in seen:
            continue
        seen.add((val, reg))
        actual = asm_const_in_reg(body, reg, val)
        old = ben >= 3                       # G14 as written by cmp7: a constant keeps its register from benefit 3
        tally['n'] += 1
        tally['old'] += (old == actual)
        tally['new'] += (keep == actual)
        if verbose or keep != actual:
            print('  %-10s const %-4d %s ben=%2d%s: code %-10s G14 %-4s G16 %-4s (%s)' % (
                name, val, reg, ben, ' rescued' if resc else '', 'REGISTER' if actual else 'immediates',
                'ok' if old == actual else 'MISS', 'ok' if keep == actual else 'MISS', why))


def selftest(real, verbose=True):
    base = os.path.join(builddir.default(), 'regprio')
    os.makedirs(base, exist_ok=True)
    src = os.path.join(base, 'selftest_%d.cpp' % os.getpid())
    open(src, 'w').write(SELFTEST_SRC)
    tally = dict(n=0, old=0, new=0, pri_n=0, pri_ok=0, err=0)
    try:
        tmp = compile_unit(src)
        for fn in SELFTEST_FNS:
            selftest_one(parse(tmp, ('?%s@@' % fn, None), keep_asm=True), '?%s@@' % fn, tally, verbose)
        shutil.rmtree(tmp, ignore_errors=True)
    finally:
        os.remove(src)
    print('probes: constants coloured callee-saved: G14 (benefit >= 3 per constant) %d/%d, G16 (per-register sum) %d/%d; '
          'priority = sum of block terms: %d/%d ranges' % (tally['old'], tally['n'], tally['new'], tally['n'],
                                                           tally['pri_ok'], tally['pri_n']))
    ok = tally['new'] == tally['n'] and tally['pri_ok'] == tally['pri_n'] and not tally['err']
    if real:
        t2 = dict(n=0, old=0, new=0, pri_n=0, pri_ok=0, err=0)
        for unit, fn in SELFTEST_REAL:
            unit = os.path.join(tp.ROOT, unit)
            if not os.path.exists(unit):
                print('  %s missing, skipped' % unit)
                continue
            filt = tp.fn_filter(unit, fn)
            tmp = compile_unit(unit)
            selftest_one(parse(tmp, filt, keep_asm=True), filt[0], t2, verbose, filt[1])
            shutil.rmtree(tmp, ignore_errors=True)
        print('real (0x4bc1c0, 0x456a00, 0x4e2850): G14 %d/%d, G16 %d/%d; priority = sum of block terms: %d/%d ranges' % (
            t2['old'], t2['n'], t2['new'], t2['n'], t2['pri_ok'], t2['pri_n']))
        print('real: split pieces that keep their parent\'s tie key and variable: %d/%d' % (
            t2.get('pc_ok', 0), t2.get('pc_n', 0)))
        ok = ok and t2.get('pc_ok', 0) == t2.get('pc_n', 0)
    print('SELFTEST ' + ('PASS' if ok else 'FAIL'))
    return 0 if ok else 1


if __name__ == '__main__':
    main()
