#!/usr/bin/env python
"""regwhatif.py - what change in the GLOBAL register allocator's inputs gives the original's registers? (regwhatif1)

usage:
  python tools/regwhatif.py src/unit.cpp --fn 0xADDR [-v]          # TARGET + CONTRIBUTIONS + EDITS for one function
  python tools/regwhatif.py src/unit.cpp --fn 0xADDR --try SPEC.py  # also compile each VARIANT of SPEC.py, print
                                                                    # predicted (EXPECT[name]) vs actual
  python tools/regwhatif.py src/unit.cpp --fn 0xADDR --target 'k4#e=ebp,k4#d=ebx,k4#a=-'
                                                  # pri2: set targets by hand (DESC or DESC/PRI = REG; '-' = any
                                                  # register / don't care); the listing votes go wrong where ours and
                                                  # the original's code differ (0x4bb210 F5, 0x456a00). --no-pairs
                                                  # skips the two-edit search (run when no single edit gives the target)
  python tools/regwhatif.py --calibrate [N]                         # model check on matched near-tie functions
  python tools/regwhatif.py --batch LIST [--out F]                  # one row per address (first column of LIST)
  mcn1: on MODEL-CANNOT / CROSS-ROUND rounds the MINCAUSE search runs by default (--no-mincause skips it): every
  single NON-priority edit (preference +-1, register removed / added at round start or before insertion, benefit,
  range kept in memory, a new one-register constant range over a range's extent), then pairs, then one edit plus a
  priority move; prints the edits that replay to the original (classes PREF AVAIL AVAIL0 CONST CONST+ BENEFIT MEM
  PRI), the candidate source construct per class (FORM ...) and the BF-NORM0 listing detector. Batch rows get a
  `MINCAUSE ... | classes ... |` column. Census of the 38 rows: notes/workers/mcn1.md.

Needs one finished tools/cmp.sh in the worktree (flags, reccmp.json, exe). One compile of the unit under the
tiepredict breakpoint logger (unmodified cl.exe / c2.dll, same method as regprio.py / reglog.py), ~5-20 s.

What it does
 1. MEASURE. Logs c2's global colouring of the function (FUN_1072fb58): every list insertion (priority +0x0c,
    benefit +0x3c, tie key +0x40, available registers +0x20, preference list +0x34), every pick (FUN_10732f7c entry:
    available set, the set of still-uncoloured interfering neighbours = its third argument; exit: the score array),
    every commit, the per-block N_b of the priority pass, and EVERY counted reference (FUN_10724b25 at 0x1072508d /
    0x107252fe: range, cost, weight 2^depth, instruction record -> source line and IL text).
 2. REPLAY (model == compiler check). Per colouring round, the pops are re-sorted by (priority desc, tie key desc,
    insertion later first) and re-coloured with c2's pick rule (score = neighbours' preferences for registers they can
    still take + 100 x benefit for a neighbour with one register left - own preferences; first lowest score in the
    table order eax ecx edx esi edi ebx ebp). The replay must reproduce every logged commit AND every logged score
    array; otherwise the function is marked MODEL-MISMATCH and no lever is printed for that round.
 3. TARGET. Our listing (/FAs of the same compile) is aligned with the original's (registers abstracted); every
    aligned register pair votes "our register R at source line L is the original's Q". A range's target register is
    the majority vote over the instructions at the lines where it is referenced, in its register.
 4. NEEDED CHANGE. Smallest priority change of ONE range (or none) that makes the replayed round give every range its
    target; else "model cannot" (the original's assignment is not reachable by re-ranking: two targets collide, a
    target register is not in a range's available set, or no single change does it -> split / local pass /
    scheduler / reload, not the ranking).
 5. CONTRIBUTIONS. For the ranges named, every counted reference: file:line, block(depth), N_b, cost, term
    N_b x 2^depth x cost, IL instruction (def / use). Compares with 0 cost 0 for constants (notes: C2/G14).
 6. EDITS (model level, predicted before any compile): +1 / -1 reference of a named range in a block where it is
    live, and +1 / -1 distinct value in a block (a named temporary, a cached member, G26 / K15). Each is applied to
    the logged per-block table (priorities of EVERY range recomputed: N_b changes when a value enters / leaves a
    block), the round is replayed, and the edits that give the target are printed with the lines of that block.
    `--try SPEC.py`: SPEC has VARIANTS (fscore format) and EXPECT = {name: 'E<n>'} naming the edit each variant is
    meant to be; the tool compiles each variant under the logger, prints the measured count change, the replayed and
    the actual assignment, and the fscore score. Never writes to src/.

Model parts and their status (tags as in notes/vc6_register_allocation.md): priority formula and N_b [R+M, D3];
reference costs [R+M, C2]; list order (priority, tie key, insertion) [R+M, C1]; pick score [R, F5] (checked here
against the logged score array per pick [M]); available set at a pick = +0x20 (commit removes the register from
neighbours, FUN_10733230) [R]; the third argument of FUN_10732f7c = uncoloured interfering neighbours [R, read in
FUN_10732f7c only; FUN_10732216 not read]; rounds after a split are replayed separately with earlier rounds fixed
[assumed]; a reference edit does not change range extents, splits, or later rounds [assumed]; source-level forms of
an edit (which C++ change adds exactly that reference) [assumed: confirm with --try].
rpl1 (2026-12-01, notes/vc6_register_allocation.md RL-1 / RL-2): copy-partner preferences [R+M]: the pick
FUN_10732f7c, after choosing register X for range R, calls FUN_107257e9(P, X) (+1 preference for X, only while P is
uncoloured) for every copy partner P that FUN_10732216 collected in DAT_1079d860; logged at ADDP and replayed exactly
(edge R -> P follows R's replayed register; additions before the round are fixed). Registers a range lost to
earlier rounds' commits stay lost (never-popped neighbours, and BP-1 detection no longer re-adds them) [M]. Replay
OK on every round of 21 of 22 sampled reg-alloc rows (was 5 of 22); open: 0x4dac90 rounds 3/5/7.
"""
import argparse
import difflib
import json
import os
import builddir
import re
import shutil
import subprocess
import sys
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tiepredict as tp      # noqa: E402
import regprio as rp         # noqa: E402
import reglog as rl          # noqa: E402

ROOT = tp.ROOT
SHARED = tp.SHARED
EXE = os.path.join(SHARED, 'iso', 'install', 'LEGO Racers 2.exe')
PICKE = 0x10732f7c           # pick entry: ecx = range, [esp+4] = bit set of uncoloured interfering neighbour ids
REFD = 0x1072508d            # priority pass, a counted reference (def list): esi = range, eax = cost, edi = instruction
REFU = 0x107252fe            # priority pass, a counted reference (use list): esi = range, edi = cost, [esp+0x14] = instr
NBAV = 0x10733068            # gcol1: pick loop, after FUN_10725863 counted a neighbour's registers: ebp = neighbour
                             # range, eax = count, edi = its available set (+0x20). Only neighbours with benefit > 0.
BP1N = 0x1074d63c            # gcol1: FUN_1074d63c(instr ecx, live set edx, range [esp+4]): called by FUN_10732216 while
                             # preparing the pick of a range that has NO non-byte register left at a byte-pressure
                             # instruction: every OTHER uncoloured range in the live set whose +0x20 still has esi/edi/ebp
                             # is intersected with {esi edi ebp} (FUN_10702545(set, DAT_107ac194)) [R]; ranges with none
                             # are split (not replayed)
ADDP = 0x107257e9            # rpl1: FUN_107257e9(range ecx, register object edx): +1 preference for edx's register
                             # (only while the range is uncoloured, +0x10 == 0); called by the pick FUN_10732f7c for each
                             # copy partner FUN_10732216 collected in DAT_1079d860 (mov R<-P / P<-R, P uncoloured)
COLL_DEF = 0x107324d2       # rpref1: FUN_10732216 collects copy partner P of R from `mov R <- P` ([esp+0x2c] = instruction)
COLL_USE = 0x10732876       # rpref1: ... from `mov P <- R` (ebx = instruction); edx = P's range id at both
REG = rp.REG
PREFE = [None]              # rpref1: logged preference edges of the analysed function (prefcat.edges_by_desc)
TARGET_OVR = {}      # pri2: --target DESC[/PRI]=REG overrides the listing votes
SEG_OFF = [False]    # tfix1: --old-votes = the line vote only (no segments, old hyp rule)
PAIRS = [True]       # pri2: try two-edit combinations when no single edit gives the target
EVENTS_MAX = [3]     # gcol2: mismatching picks given a source-event report (--events N)
NUM = {v: k for k, v in REG.items()}
TABLE = [1, 2, 3, 7, 8, 4, 6]   # PTR_DAT_107a0a0c[0]: eax ecx edx esi edi ebx ebp
SET_CHUNKS = 16     # gcol1: bit-set chunks dumped per neighbour set (was 5: 0x4dac90 rounds 3/5/7/8 'truncated')
PREF_NODES = 6      # gcol1: preference-list nodes dumped per range (was 3)
SUB = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx', 'dl': 'edx', 'dh': 'edx',
       'dx': 'edx', 'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp'}
REGS = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp')
REG_RE = re.compile(r'\b(e[abcd]x|e[sd]i|ebp|esp|[abcd][lhx]|si|di|bp)\b')


# ---------------------------------------------------------------- compile + log -----------------------------------
def chunks(base_chain, n=None):
    """dump specs for the first n chunks of a c2 bit set whose HEADER pointer is at base_chain (e.g. 'esp+4')."""
    reg, off = base_chain.split('+')
    n = n or SET_CHUNKS
    out = []
    inner = '[%s+%s]+0' % (reg, off)          # -> header -> first chunk pointer
    for k in range(n):
        out.append('[%s]+0:3' % inner)
        inner = '[%s]+4' % inner
    return out


def set_chunks(first, n=None):
    """dump specs for the chunks of a c2 bit set whose FIRST-CHUNK pointer is the expression `first` (e.g. '[edx+0]'
    when edx holds the set header)."""
    out = []
    for k in range(n or SET_CHUNKS):
        out.append('%s+0:3' % first)
        first = '[%s+4]' % first
    return out


def bp_text():
    # gcol1: preference list nodes {next, obj, count}: PREF_NODES nodes (was 3; a 4th preference was invisible)
    ins_extra = ['[[ecx+0x20]+0]+0:3']
    node = '[ecx+0x34]'
    for _k in range(PREF_NODES):
        ins_extra += ['%s+0:3' % node, '[%s+4]+0x1c:1' % node]
        node = '[%s+0]' % node
    lines = [
        '%x [ecx+0x18]+0:24' % tp.FN_START,
        '%x ecx+0:17 [ecx+0]+0:16 [[ecx+0]+0x28]+0:8 [ecx+0x28]+0:28 [ecx+0x30]+0:28 %s' % (
            rp.LIST_INSERT, ' '.join(ins_extra)),
        '%x [esp+4]+0:17 [[esp+4]+0x10]+0:8 esp+4:1 %s' % (rp.COMMIT, ' '.join(chunks('esp+8'))),
        '%x abs+0x1079d868:9' % rp.PICK,
        '%x esi+0:1' % rp.POP,
        '%x esp+0:1' % rp.PRIO_ENTRY,
        '%x ebp+0x6c:1 esp+0x24:1' % rp.PRIO_NB,
        '%x eax+0x18:1' % rp.PRIO_DIES,
        '%x eax+0x18:1' % rp.PRIO_LIVE,
        '%x eax+0:1' % rp.PRIO_THRU,
        '%x ebx+0x1c:1' % rp.RESCUE,
        '%x [[ecx+0x20]+0]+0:3 %s %s' % (PICKE, ' '.join(chunks('esp+4')), ' '.join(ins_extra[1:])),
        '%x esp+0x24:1 edi+0x10:1' % REFD,
        '%x esp+0x24:1 [esp+0x14]+0x10:1 esp+0x14:1' % REFU,
        # rpref1: + return address (call site = construct class), the priority pass's instruction [esp+0x18], the range
        # id and the opcode; plus the two RL-1 partner collection sites (tools/prefcat.py reads these)
        '%x ecx+0x10:1 edx+0x1c:1 esp+0:1 esp+0x18:1 ecx+0x1c:1 [esp+0x18]+4:1' % ADDP,
        '%x [esp+0x2c]+4:1 [esp+0x2c]+0x10:1 esp+0x2c:1' % COLL_DEF,
        '%x ebx+4:1 ebx+0x10:1' % COLL_USE,
        '%x ebp+0x1c:1 ebp+0x3c:1 [edi+0]+0:3 [[edi+0]+4]+0:3' % NBAV,
        '%x esp+4:1 %s' % (BP1N, ' '.join(set_chunks('[edx+0]'))),
    ]
    return '\n'.join(lines) + '\n' + rl.bp_lines().replace(';', '\n') + '\n'


def compile_unit(unit, variant=None, tag='rw'):
    unit = os.path.abspath(unit)
    if os.environ.get('REGPRIO_POKE'):     # op32: operand-order force (--poke) needs the c2force logger
        import c2replay as _C
        import c2replay_force as _CF
        dbg = _CF.debugger(_C)
    else:
        dbg = tp.build_dbg()
    base = os.path.join(ROOT, 'build', 'regwhatif')
    os.makedirs(base, exist_ok=True)
    import tempfile
    tmp = tempfile.mkdtemp(prefix=tag + '-', dir=base)
    src = unit
    if variant:                  # the variant text goes into the temp dir, never next to the real source
        ns = {}
        exec(open(variant[0], encoding='latin-1').read(), ns)
        text = open(unit, encoding='latin-1', newline='').read().replace('\r\n', '\n')
        for nm in list(ns.get('CHAIN', [])) + [variant[1]]:
            for e in ns['VARIANTS'][nm]:
                if e[0] not in text:
                    shutil.rmtree(tmp, ignore_errors=True)
                    raise SystemExit('variant text not found: %r' % e[0][:60])
                text = text.replace(e[0], e[1], e[2] if len(e) > 2 else 1)
        src = os.path.join(tmp, os.path.basename(unit))
        open(src, 'w', encoding='latin-1', newline='').write(text)
    bp = os.path.join(tmp, 'bp.txt')
    open(bp, 'w').write(bp_text() + rp.poke_line())   # op32: --poke comparator writes
    log = os.path.join(tmp, 'log.txt')
    env = dict(os.environ)
    env['DBG_OUT'] = log
    vc = os.path.join(SHARED, 'tools', 'msvc600-sp5', 'VC98')
    env['INCLUDE'] = os.path.join(vc, 'Include')
    env['PATH'] = tp.BIN + os.pathsep + env.get('PATH', '')
    cmd = [dbg, bp, os.path.join(tp.BIN, 'cl.exe'), '/nologo', '/c'] + tp.flags() + ['/I' + os.path.dirname(unit)] + \
        ['/Fo' + os.path.join(tmp, 'u.obj'), '/FAs', '/Fa' + os.path.join(tmp, 'u.asm'), src]
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=900)
    finally:
        pass
    if not os.path.exists(log) or not os.path.exists(os.path.join(tmp, 'u.asm')):
        raise SystemExit('compile failed: %s %s %s' % (r.stdout[-1500:], r.stderr[-500:], tp.log_tail(log)))
    return tmp


def _part(p):
    """' |*ecx20@1234:  w w' -> (address, words)"""
    head, _, rest = p.partition(':')
    m = re.search(r'@([0-9a-f]+)$', head)
    return (int(m.group(1), 16) if m else 0), tp.words(rest)


def bits_of(chunk):
    a, w = chunk
    if a < 0x10000 or len(w) < 3:
        return set()
    return {w[0] + k for k in range(32) if w[2] >> k & 1}


def setlist(parts):
    out = set()
    for a, w in parts:
        if a < 0x10000 or len(w) < 3:
            break
        out |= {w[0] + k for k in range(32) if w[2] >> k & 1}
    trunc = bool(parts) and parts[-1][0] >= 0x10000 and len(parts[-1][1]) >= 2 and parts[-1][1][1] != 0
    return out, trunc


def prefs_of(P, at):
    """preference list (+0x34: nodes {next, obj, count}, obj+0x1c = register) from three node dumps at P[at..at+5]"""
    prefs = []
    for k in range(at, at + 2 * PREF_NODES, 2):
        if len(P) > k + 1 and P[k][0] >= 0x10000 and len(P[k][1]) >= 3 and P[k][1][1]:
            prefs.append((P[k + 1][1][0] if P[k + 1][1] else 0, rp.s32(P[k][1][2])))
            if not P[k][1][0]:
                break
        else:
            break
    return prefs


def fn_match(unit, addr):
    """-> (regex on c2's decorated function name, display name) for the function annotated at addr in unit"""
    src = open(unit, encoding='latin-1').read().split('\n')
    for i, l in enumerate(src):
        if re.search(r'//\s*FUNCTION:\s*LEGORACERS2\s+0x%x\b' % addr, l, re.I):
            for l2 in src[i + 1:i + 5]:
                s = tp.signature(l2)
                if s:
                    cls, name = s
                    disp = '%s::%s' % (cls, name) if cls else name
                    if name.startswith('operator') and name[8:] in tp.OPCODES:
                        pat = r'^\?\?%s%s' % (tp.OPCODES[name[8:]], re.escape(cls) + '@' if cls else '')
                    elif cls and name.lstrip('~') == cls:      # constructor ??0cFoo@@ / destructor ??1cFoo@@
                        pat = r'^\?\?%s%s@' % ('1' if name.startswith('~') else '0', cls)
                    elif cls:
                        pat = r'^\?%s@%s@' % (name, cls)
                    else:
                        pat = r'^(\?%s@@|_%s$|%s$)' % (name, name, name)
                    return re.compile(pat), disp
    raise SystemExit('no // FUNCTION: 0x%x in %s' % (addr, unit))


def narrow(tmp, filt, unit, addr):
    """Overloads (two constructors of a class, two methods of one name) all match fn_match's pattern: keep the one
    whose listing body starts nearest after the annotated function's opening brace."""
    asm = open(os.path.join(tmp, 'u.asm'), encoding='latin-1').read()
    hits = [(m.group(1), m.group(2)) for m in re.finditer(r'^(\S+)\s+PROC NEAR.*?$(.*?)^\1\s+ENDP', asm, re.M | re.S)
            if filt.search(m.group(1))]
    if len(hits) < 2:
        return filt
    base = brace_line(unit, addr)

    def dist(h):
        m = re.search(r'^\s*;\s*(\d+)\s*:', h[1], re.M)
        d = int(m.group(1)) - base if m else 1 << 30
        return d if d >= 0 else (1 << 29) - d
    return re.compile('^' + re.escape(min(hits, key=dist)[0][:90]))      # the logger truncates long names


def parse_log(tmp, filt):
    """-> dict(rounds=[...], nodes=..., events=[...]) for the one function selected by filt."""
    cur = '?'
    matched = '?'
    rounds = []
    rnd = None
    seq = 0
    ev = []            # ordered: ('ins', key, info) ('pick', key, avail, nbrs) ('score', key, sc) ('com', key, reg) ...
    pend = []
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        if addr == tp.FN_START:
            ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
            cur = tp.dstr(ds[0]) if ds else '?'
            continue
        if not filt.search(cur):
            continue
        matched = cur
        regs = dict(x.split('=') for x in head[3:] if '=' in x)
        P = [_part(p) for p in parts[1:]]
        ds = [w for a, w in P]
        if addr == rp.PRIO_ENTRY:
            rnd = None
            if int(regs.get('edx', '1'), 16) == 0:
                rnd = dict(blocks=[], terms=defaultdict(list), refs=defaultdict(list), idx=len(rounds))
                rounds.append(rnd)
                ev.append(('round', len(rounds) - 1))
            pend = []
            continue
        if addr in (REFD, REFU):
            if rnd is None:
                continue
            key = regs.get('esi', '?').lstrip('0')
            if addr == REFD:
                cost, w, ln, ptr = rp.s32(int(regs['eax'], 16)), ds[0][0], ds[1][0], int(regs['edi'], 16)
            else:
                cost, w, ln, ptr = rp.s32(int(regs['edi'], 16)), ds[0][0], ds[1][0], ds[2][0]
            pend.append((key, cost, ln & 0xffff, ptr, 'def' if addr == REFD else 'use'))
            continue
        if addr in (rp.PRIO_NB, rp.PRIO_DIES, rp.PRIO_LIVE, rp.PRIO_THRU):
            if rnd is None:
                continue
            nw = rp.s32(int(regs.get('esi', '0'), 16))
            if addr == rp.PRIO_NB:
                bw = ds[0][0] if ds and ds[0] else 0
                w = ds[1][0] if len(ds) > 1 and ds[1] else 1
                bi = len(rnd['blocks'])
                rnd['blocks'].append((bw & 0xffff, bw >> 16, w, nw // w if w else nw))
                for qi, (key, cost, ln, ptr, kd) in enumerate(pend):
                    rnd['refs'][key].append(dict(bi=bi, cost=cost, line=ln, ptr=ptr, kind=kd, q=qi))
                pend = []
            elif rnd['blocks']:
                key = regs.get('eax', '?').lstrip('0')
                cost = rp.s32(ds[0][0]) if ds and ds[0] else 0
                bi = len(rnd['blocks']) - 1
                kind = {rp.PRIO_DIES: 'd', rp.PRIO_LIVE: 'r', rp.PRIO_THRU: 't'}[addr]
                rnd['terms'][key].append((bi, kind, -nw if addr == rp.PRIO_THRU else nw * cost, cost))
            continue
        if addr == rp.LIST_INSERT and len(ds) >= 5 and len(ds[0]) >= 17 and len(ds[3]) >= 28 and len(ds[4]) >= 28:
            rg, sy, cv, b0, b1 = ds[:5]
            kind = (sy[1] & 0xff) if len(sy) > 1 else -1
            val = rp.s32(cv[6]) if kind == 0xd and len(cv) > 6 else None
            desc = rp.range_desc(sy, cv)
            if desc.startswith('addr@'):
                val = None
            key = regs.get('ecx', '?').lstrip('0')
            avail = bits_of(P[5]) if len(P) > 5 else set()
            prefs = prefs_of(P, 6)
            info =dict(key=key, pri=rp.s32(rg[3]), ipri=rp.s32(rg[3]), ben=rp.s32(rg[15]), refs=rg[9], b0=b0[27] & 0xffff,
                        d0=b0[27] >> 16, b1=b1[27] & 0xffff, d1=b1[27] >> 16, tie=rg[16], id=rg[7], desc=desc,
                        val=val, avail=avail, prefs=prefs, seq=seq, round=len(rounds) - 1, sym=sy[7] if len(sy) > 7 else 0,
                        hit=int(head[2].lstrip('#')))     # op223: list-insert hit number (tiekey --force-ties)
            seq += 1
            ev.append(('ins', key, info))
        elif addr == rp.POP:
            ev.append(('pop', regs.get('esi', '?').lstrip('0')))
        elif addr == PICKE:
            nb, tr = setlist(P[1:1 + SET_CHUNKS])
            ev.append(('pick', regs.get('ecx', '?').lstrip('0'), bits_of(P[0]), nb, tr, prefs_of(P, 1 + SET_CHUNKS)))
        elif addr == rp.PICK and ds and len(ds[0]) >= 9:
            ev.append(('score', regs.get('ebx', '?').lstrip('0'), [rp.s32(x) for x in ds[0][:9]]))
        elif addr == BP1N and ds and ds[0]:
            ev.append(('bp1n', ('%x' % ds[0][0]).lstrip('0'), setlist(P[1:1 + SET_CHUNKS])[0]))
        elif addr == NBAV and len(ds) >= 3 and ds[0]:
            ev.append(('nbav', ds[0][0], int(regs.get('eax', '0'), 16), setlist(P[2:4])[0]))
        elif addr == ADDP and len(ds) >= 2 and ds[0] and ds[1]:
            if ds[0][0] == 0:
                ev.append(('addp', regs.get('ecx', '?').lstrip('0'), ds[1][0]))
        elif addr == rp.RESCUE:
            ev.append(('rescue', regs.get('edi', '?').lstrip('0')))
        elif addr == rp.COMMIT and len(ds) >= 3 and ds[2] and len(ds[1]) > 7:
            # gcol1: param_4 = the set the commit removes the register from (FUN_10733230 -> FUN_107026a6); it can
            # differ from the pick's neighbour set (0x4dac90 round 6: eax/ebx left ranges not in the pick set)
            cs, _ = setlist(P[3:3 + SET_CHUNKS])
            ev.append(('com', ('%x' % ds[2][0]).lstrip('0'), ds[1][7], cs))
    # unk2: c2 counts a range's references only in the round that created it (xr55). For the listing votes and the
    # EVENTS line spans, a range that survives into a later round keeps the references of the latest earlier round
    # that counted it (refs_any); rnd['refs'] itself stays this round's own counts (priority terms use it).
    carry = {}
    for r in rounds:
        carry.update({k: v for k, v in r['refs'].items() if v})
        r['refs_any'] = dict(carry)
    return dict(rounds=rounds, events=ev, name=matched, has_addp=any(e[0] == 'addp' for e in ev))


# ---------------------------------------------------------------- rounds, replay ----------------------------------
class Node(object):
    def __init__(self, info):
        self.__dict__.update(info)
        self.reg = None          # observed commit in this round
        self.pick = None         # (avail, nbr ids, truncated)
        self.score = None
        self.popi = None
        self.rescued = False
        self.bp1n = []           # gcol1: live sets of FUN_1074d63c calls made while preparing this range's pick
        self.nbav = {}           # gcol1: neighbour range id -> its available set at this pick (logged, NBAV)


def build_rounds(log):
    """Split the event stream into colouring segments (one per priority round). -> list of dict(nodes, order, ...)"""
    segs = []
    latest = {}                 # key -> latest ins info
    latest_id = {}              # range id -> latest ins info (for neighbours never popped in the round)
    seg = None
    # rpl1: registers a range lost since its latest insertion through commits of interfering ranges (FUN_10733230
    # removes the committed register from every neighbour's +0x20). A neighbour that is never popped in a later round
    # (a "ghost") keeps that reduced set; its insertion snapshot alone missed it (0x456a00 round 3: const 254 had
    # only edx left, +300 one-register-left bonus in the logged score).
    lost = defaultdict(set)     # range id -> registers removed since its insertion
    lseg = defaultdict(set)     # range id -> registers first removed in the current round
    last_nb = {}                # key -> neighbour ids of its latest pick
    # rpl1: logged preference additions (FUN_107257e9, see ADDP): per range since its insertion, per round, and the
    # partner edges (range being picked -> uncoloured copy partner that gets +1 for the register chosen)
    addp = defaultdict(Counter)
    radd = defaultdict(Counter)
    cur_pick = None
    for e in log['events']:
        if e[0] == 'round':
            seg = dict(r=e[1], nodes={}, order=[], before=None, ghost_info={},
                       pre_lost={}, pre_addp={}, edges=[], has_addp=log.get('has_addp', False))
            segs.append(seg)
            radd = defaultdict(Counter)
            lseg = defaultdict(set)
            cur_pick = None
            continue
        if e[0] == 'ins':
            latest[e[1]] = e[2]
            latest_id[e[2]['id']] = e[2]
            lost.pop(e[2]['id'], None)
            lseg.pop(e[2]['id'], None)
            addp.pop(e[1], None)
            radd.pop(e[1], None)
            continue
        if e[0] == 'bp1n':
            if seg is not None and e[1] in seg['nodes']:
                seg['nodes'][e[1]].bp1n.append(e[2])
            continue
        if e[0] == 'nbav':
            if seg is not None and cur_pick in seg['nodes']:
                seg['nodes'][cur_pick].nbav[e[1]] = e[3]
            continue
        if e[0] == 'addp':
            addp[e[1]][e[2]] += 1
            if seg is not None and cur_pick is not None:     # made by a pick of this round: the replay redoes it
                radd[e[1]][e[2]] += 1
                seg['edges'].append((cur_pick, e[1], e[2]))
            continue
        if e[0] in ('pop', 'com'):
            cur_pick = None
        if e[0] == 'pick':
            last_nb[e[1]] = e[3]
            cur_pick = e[1]
            if seg is not None and e[1] in seg['nodes']:
                seg['nodes'][e[1]].xadd = addp[e[1]] - radd[e[1]]   # added before this round (after insertion)
                nid = seg['nodes'][e[1]].id
                seg['nodes'][e[1]].xlost = set() if os.environ.get('RW_NOLOST') else \
                    lost.get(nid, set()) - lseg.get(nid, set())    # lost before this round
        elif e[0] == 'com' and e[2] is not None:
            for i in (e[3] if len(e) > 3 and not os.environ.get('RW_PICKNB') else last_nb.get(e[1], ())):
                if i not in lost or e[2] not in lost[i]:
                    if seg is not None:
                        lseg[i].add(e[2])
                lost[i].add(e[2])
        if seg is None:
            continue
        key = e[1]
        if e[0] == 'pop':
            info = latest.get(key)
            if info is None:
                continue
            n = Node(info)
            n.popi = len(seg['order'])
            # gcol2: registers lost before this round, also for a range popped WITHOUT its own pick (re-queued /
            # not coloured): its set at a neighbour's later pick is the insertion set minus these (0x4ce7a0 r12)
            n.xlost = set() if os.environ.get('RW_NOLOST') else \
                lost.get(info['id'], set()) - lseg.get(info['id'], set())
            seg['nodes'][key] = n           # a later pop of the same record in the same round replaces it
            seg['order'].append(key)
        elif e[0] == 'pick' and key in seg['nodes']:
            seg['nodes'][key].pick = e[2:]
            for i in e[3]:
                if i in latest_id and i not in seg['ghost_info']:
                    seg['ghost_info'][i] = latest_id[i]
                    seg['pre_lost'][i] = set(lost.get(i, ()))
                    rk = latest_id[i]['key']
                    seg['pre_addp'][i] = addp[rk] - radd[rk]
        elif e[0] == 'score' and key in seg['nodes']:
            seg['nodes'][key].score = e[2]
        elif e[0] == 'rescue' and key in seg['nodes']:
            seg['nodes'][key].rescued = True
        elif e[0] == 'com' and key in seg['nodes']:
            seg['nodes'][key].reg = e[2]
    # gcol2: a range popped twice in one round (the first pop re-queued it without a pick, FUN_10732216 sent it
    # back) is ONE pick in c2. Keep only its last pop: replaying both applied its copy-partner +1 twice and its
    # fixed preferences twice (0x4d4a50 r4 k3#2f3, 0x4d3590 r13 const 1, 0x41dec0 r19). [M: selftest]
    if not os.environ.get('RW_DUPPOP'):
        for s in segs:
            s['order_raw'] = list(s['order'])        # first pops: the list-order check uses these
            last = {k: i for i, k in enumerate(s['order'])}
            s['order'] = [k for i, k in enumerate(s['order']) if last[k] == i]
            for i, k in enumerate(s['order']):
                s['nodes'][k].popi = i
    # priorities of the round: list priority of ranges inserted in it, else the block-term sum, else the latest ins
    for s in segs:
        rnd = log['rounds'][s['r']]
        for k, n in s['nodes'].items():
            if n.round != s['r'] and k in rnd['terms']:
                n.pri = sum(t[2] for t in rnd['terms'][k])
        popped = {n.id for n in s['nodes'].values()}
        s['live'] = {k: {t[0] for t in v} for k, v in rnd['terms'].items()}
        s['bw'] = [blk[2] for blk in rnd['blocks']]
        s['ghosts'] = {}
        for i, info in s['ghost_info'].items():
            if i not in popped:
                g = Node(info)
                if not os.environ.get('RW_NOLOST'):
                    g.avail = set(g.avail) - s['pre_lost'].get(i, set()) or set(g.avail)
                if s['has_addp']:
                    c = Counter(dict(g.prefs))
                    c.update(s['pre_addp'].get(i, Counter()))
                    g.prefs = sorted(c.items())
                s['ghosts']['g%x' % i] = g
    return segs


def idmap(seg):
    m = {n.id: k for k, n in seg.get('ghosts', {}).items()}
    m.update({n.id: k for k, n in seg['nodes'].items()})
    return m


def allnodes(seg):
    d = dict(seg.get('ghosts', {}))
    d.update(seg['nodes'])
    return d


def neighbours(seg):
    """symmetric interference among the round's popped ranges from the logged pick-time neighbour sets."""
    ids = idmap(seg)
    nb = defaultdict(set)
    for k, n in seg['nodes'].items():
        if n.pick:
            for i in n.pick[1]:
                if i in ids and ids[i] != k:
                    nb[k].add(ids[i])
                    nb[ids[i]].add(k)
    return nb


BYTE = {1, 2, 3, 4}          # DAT_107ac190: eax ecx edx ebx
NONBYTE = {6, 7, 8}          # DAT_107ac194: ebp esi edi


def base_avail(seg, nb):
    """available registers of each range at the start of the round = its pick-time set plus the registers that
    earlier commits of THIS round's neighbours removed (bounded by the set at insertion).
    BP-1 (ral1, read in FUN_10732216 at 0x10732cf5..0x10732d3c): right before a range's own pick, if it is live across
    an instruction with a byte-register operand at which three byte-capable registers are in demand, its set is
    intersected with {esi edi ebp} when that leaves something. The pick-time set then lacks eax/ecx/edx/ebx although no
    neighbour took them; for the NEIGHBOUR terms of earlier picks (one-register-left test) the range still had them.
    seg['bp'] = ranges under that restriction (observed, or live in the pressure block), seg['bp_trig'] = the ranges
    whose byte registers create the pressure (coloured before the first restricted pick)."""
    out = {k: set(g.avail) for k, g in seg.get('ghosts', {}).items()}
    order = seg['order']
    restricted = []
    free = []                  # picked after the pressure existed with byte AND non-byte registers: not exposed
    for k in order:
        n = seg['nodes'][k]
        if not n.pick:
            out[k] = set(n.avail) - getattr(n, 'xlost', set())     # gcol2: was the insertion set
            continue
        av = set(n.pick[0])
        for j in order[:n.popi]:
            m = seg['nodes'][j]
            if j in nb[k] and m.reg:
                av.add(m.reg)
        lost = (set(n.avail) & BYTE) - av - getattr(n, 'xlost', set())   # rpl1: not lost in an earlier round
        if lost and not (set(n.pick[0]) & BYTE) and (set(n.pick[0]) & NONBYTE):
            av |= lost
            restricted.append(k)
        elif restricted and (set(n.pick[0]) & BYTE) and (set(n.pick[0]) & NONBYTE):
            free.append(k)
        out[k] = av & n.avail if n.avail else av
        out[k] -= getattr(n, 'xlost', set()) - set(n.pick[0])
    seg['bp'] = set(restricted)
    seg['bp_trig'] = set()
    seg['bp_blocks'] = set()
    live = seg.get('live', {})
    if restricted and all(k in live for k in restricted):
        common = set.intersection(*[set(live[k]) for k in restricted])
        for k in free:
            common -= live.get(k, set())
        bw = seg.get('bw', [])
        if common:
            top = max(bw[b] if b < len(bw) else 1 for b in common)
            common = {b for b in common if (bw[b] if b < len(bw) else 1) == top}
        seg['bp_blocks'] = common
        first = seg['nodes'][restricted[0]].popi
        for k in order[:first]:
            if seg['nodes'][k].reg in BYTE and live.get(k, set()) & common:
                seg['bp_trig'].add(k)
        for k in order:
            if k not in free and live.get(k, set()) & common and seg['nodes'][k].popi >= first:
                seg['bp'].add(k)
    return out


def sort_key(n, pri=None):
    return (-(n.pri if pri is None else pri), -n.tie, -n.seq)


def replay(seg, nb, av0, order, pri=None, collect=False, snap=None):
    """re-colour the round in `order`; -> (assign key->reg or None, scores key->list). gcol2: snap (dict) receives,
    per picked key, the state the pick saw (neighbour sets, colours so far, preference counters, own set)."""
    nodes = allnodes(seg)
    assign = {}
    scores = {}
    av = {k: set(v) for k, v in av0.items()}
    pref = {}
    for k, n in nodes.items():
        pref[k] = Counter()
        for r, c in n.prefs:
            pref[k][r] += c
        for r, c in seg.get('fixed', {}).get(k, ()):
            pref[k][r] += c
    dyn = seg.get('dyn', {})               # partner key -> [(key, count)]: a commit of partner to X adds X to key
    bpset = seg.get('bp', ())
    bptrig = seg.get('bp_trig', ())

    def commit(k, r):
        assign[k] = r
        if r is None:
            return
        for j in nb[k]:
            if j in av:
                av[j].discard(r)
        for j, c in dyn.get(k, ()):
            pref[j][r] += c

    for k in order:
        n = nodes[k]
        if n.reg is None and not n.rescued:
            assign[k] = None           # popped and not coloured in the log (benefit test / split): kept as observed
            continue
        if n.rescued:
            commit(k, n.reg)           # preference rescue: one register forced (G17), not re-modelled
            continue
        if n.bp1n and not os.environ.get('RW_NOBP1N'):
            ids = {m.id: j for j, m in nodes.items()}
            for live in n.bp1n:
                for i in live:
                    j = ids.get(i)
                    if j is None or j == k or assign.get(j) is not None or j not in av:
                        continue
                    if av[j] & NONBYTE:
                        av[j] &= NONBYTE
        sc = [0] * 9
        if collect == 'av' and n.nbav:
            ids = {m.id: j for j, m in nodes.items()}
            for i, lav in n.nbav.items():
                j = ids.get(i)
                if j is None or j not in nb[k] or assign.get(j) is not None:
                    seg.setdefault('avbad', []).append((k, j or 'id%x' % i, None, lav))
                elif set(av[j]) != set(lav):
                    seg.setdefault('avbad', []).append((k, j, set(av[j]), lav))
            for j in nb[k]:
                if assign.get(j) is None and nodes[j].ben > 0 and nodes[j].id not in n.nbav:
                    seg.setdefault('avbad', []).append((k, j, set(av[j]), None))
        for j in nb[k]:
            if assign.get(j) is not None:     # gcol1: popped without a register = still uncoloured in c2
                continue
            m = nodes[j]
            if m.ben <= 0:
                continue
            for r, c in pref[j].items():
                if 0 <= r < 9 and r in av[j]:
                    sc[r] += c
            if len(av[j]) == 1:
                sc[next(iter(av[j]))] += 100 * m.ben
        for r, c in pref[k].items():
            if 0 <= r < 9:
                sc[r] -= c
        eff = av[k]
        if k in bpset and all(t in assign for t in bptrig) and (eff & NONBYTE):
            eff = eff & NONBYTE            # BP-1: byte-register pressure, keep eax/ecx/edx/ebx free
            av[k] = set(eff)
        best = None
        for r in TABLE:
            if r in eff and (best is None or sc[r] < sc[best]):
                best = r
        if snap is not None:
            snap[k] = dict(av={j: set(v) for j, v in av.items()}, assign=dict(assign),
                           pref={j: Counter(c) for j, c in pref.items()}, eff=set(eff))
        scores[k] = sc
        commit(k, best)
    return assign, scores


def derive_dyn(seg, nb):
    """preferences that appear between insertion and pick: attributed to the partner committed (earlier in the round)
    to that register, preferring a non-interfering one (copy partners do not interfere), then the latest. [M: the
    pick-entry preference list; the commit-side code that adds them was not read]"""
    nodes = seg['nodes']
    dyn = defaultdict(list)
    fixed = defaultdict(list)
    if seg.get('has_addp'):
        # rpl1: exact. dyn = the logged partner edges (picked range -> partner, +1 per pick); fixed = additions made
        # after the range's insertion but before this round (earlier rounds' commits of its partners)
        rec = {n.key: g for g, n in seg.get('ghosts', {}).items()}
        rec.update({k: k for k in nodes})
        seen = set()
        for k, j, r in seg['edges']:
            if j in rec and (k, j) not in seen:
                seen.add((k, j))
                dyn[k].append((rec[j], 1))
        for k in seg['order']:
            for r, c in getattr(nodes[k], 'xadd', Counter()).items():
                if c > 0:
                    fixed[k].append((r, c))
        seg['dyn'] = dyn
        seg['fixed'] = fixed
        return
    for k in seg['order']:
        n = nodes[k]
        if not n.pick or len(n.pick) < 4:
            continue
        d = Counter()
        for r, c in n.pick[3]:
            d[r] += c
        for r, c in n.prefs:
            d[r] -= c
        for r, c in d.items():
            if c <= 0:
                continue
            cand = [j for j in seg['order'][:n.popi] if nodes[j].reg == r]
            cand.sort(key=lambda j: (j not in nb[k], nodes[j].popi))
            if cand:
                dyn[cand[-1]].append((k, c))
            else:
                fixed[k].append((r, c))
    seg['dyn'] = dyn
    seg['fixed'] = fixed


def check_round(seg):
    nb = neighbours(seg)
    av0 = base_avail(seg, nb)
    derive_dyn(seg, nb)
    nodes = seg['nodes']
    obs = seg['order']
    srt = sorted(obs, key=lambda k: sort_key(nodes[k]))
    # order is checked over the ranges (re)inserted in this round; a range popped again without a new insertion
    # carries the priority of an earlier round (stale in the log) and is not compared
    cur = []
    for k in seg.get('order_raw', obs):   # first pop of each range (a failed range is popped again after the others)
        if nodes[k].round == seg['r'] and k not in cur:
            cur.append(k)
    order_ok = sorted(cur, key=lambda k: sort_key(nodes[k])) == cur
    ghosts = seg.get('ghosts', {})
    for _ in range(8):     # never-picked neighbours gain preferences too: infer them from the logged score residuals
        asg, sc = replay(seg, nb, av0, obs)
        fix = None
        for i, k in enumerate(obs):
            n = nodes[k]
            if not n.score or k not in sc:
                continue
            d = [n.score[r] - sc[k][r] for r in range(9)]
            if any(d[r] for r in TABLE):
                fix = (i, k, d)
                break
        if not fix:
            break
        i, k, d = fix
        done = False
        for r in TABLE:
            if d[r] <= 0:
                continue
            cand = [g for g in nb[k] if g in ghosts and ghosts[g].ben > 0 and r in av0.get(g, ()) and
                    not any(asg.get(j) == r and g in nb[j] for j in obs[:i])]
            part = [j for j in obs[:i] if nodes[j].reg == r]
            if not cand or not part:
                continue
            g = max(cand, key=lambda g: sum(1 for j in obs[i + 1:] if g in nb[j]))
            part.sort(key=lambda j: (j not in nb[g], nodes[j].popi))
            seg['dyn'][part[-1]].append((g, d[r]))
            seg.setdefault('inferred', []).append((g, r, d[r]))
            done = True
        if not done:
            break
    asg, sc = replay(seg, nb, av0, obs)
    bad = [k for k in obs if nodes[k].reg is not None and asg.get(k) != nodes[k].reg]
    sbad = [k for k in obs if nodes[k].score and k in sc and
            [sc[k][r] for r in TABLE] != [nodes[k].score[r] for r in TABLE]]
    trunc = any(nodes[k].pick and nodes[k].pick[2] for k in obs)
    return dict(nb=nb, av0=av0, order_ok=order_ok, sorted=srt, bad=bad, sbad=sbad, trunc=trunc)


# ---------------------------------------------------------------- listings, target --------------------------------
def our_body(tmp, filt):
    asm = open(os.path.join(tmp, 'u.asm'), encoding='latin-1').read()
    for m in re.finditer(r'^(\S+)\s+PROC NEAR.*?$(.*?)^\1\s+ENDP', asm, re.M | re.S):
        if filt.search(m.group(1)):
            return m.group(2)
    return ''


def parse_ours(body):
    out, src = [], None
    for l in body.splitlines():
        s = l.strip()
        m = re.match(r';\s*(\d+)\s*:', s)
        if m:
            src = int(m.group(1))
            continue
        if not s or s.startswith(';') or re.match(r'\$\w+:$', s) or s.upper().startswith(('DD ', 'NPAD', 'ALIGN')):
            continue
        t = re.sub(r'\s+', ' ', s.split(';')[0]).strip()
        if re.match(r'^\$\w+:', t):
            t = t.split(':', 1)[1].strip()
        if t:
            out.append((t, src))
    return out


def parse_orig(addr):
    t = subprocess.run([sys.executable, os.path.join(HERE, 'x86dis.py'), EXE, 'func', hex(addr), '0x4000'],
                       capture_output=True, text=True).stdout
    out = []
    for l in t.splitlines():
        m = re.match(r'([0-9a-f]{8})  (.*)', l)
        if m:
            out.append((m.group(2).split(';')[0].strip(), None))
    return out


def norm(text):
    """-> (shape key, [registers in operand order])"""
    t = text.lower().replace('short ', '')
    t = re.sub(r'\b(dword|word|byte|qword|tbyte) ptr\b', lambda m: m.group(1)[0], t)
    mn, _, ops = t.partition(' ')
    if mn.startswith('j') or mn == 'call':
        return (mn if mn == 'call' else 'j',), []
    key = [mn]
    regs = []
    for op in [o.strip() for o in ops.split(',')] if ops else []:
        rs = [SUB.get(r, r) for r in REG_RE.findall(op)]
        if '[' in op:
            sz = op[0] if op[:1] in 'dwbqt' and not op.startswith('[') else 'd'
            key.append('M' + sz + ('s' if 'esp' in rs or 'ebp' in rs and '$' in op else ''))
            regs += [r for r in rs if r != 'esp']
        elif rs:
            r0 = REG_RE.findall(op)[0]
            key.append('R' + ('8' if len(r0) == 2 and r0[1] in 'lh' else '16' if len(r0) == 2 else ''))
            regs += rs
        else:
            key.append('I')
    return tuple(key), regs


PURE_DEF = ('mov', 'movzx', 'movsx', 'lea', 'pop')
READ_ONLY = ('cmp', 'test', 'push')


def roles(text):
    """tfix1: -> ([role per register occurrence, in norm()'s order], implicit [(reg, role)] after the operands, copy src).
    role 'r' = read (the value live before the instruction), 'w' = a new value (pure definition), 'rw' = modified in
    place (same value continues). Partial-register writes count as 'rw'."""
    t = text.lower().replace('short ', '')
    t = re.sub(r'\b(dword|word|byte|qword|tbyte) ptr\b', '', t)
    mn, _, ops = t.partition(' ')
    if mn.startswith('j'):
        return [], [], None
    if mn == 'call':
        return [], [('eax', 'w'), ('ecx', 'w'), ('edx', 'w')], None
    imp = []
    if mn == 'cdq':
        imp = [('eax', 'r'), ('edx', 'w')]
    elif mn in ('idiv', 'div') or (mn in ('imul', 'mul') and ops.count(',') == 0):
        imp = [('eax', 'rw'), ('edx', 'rw')]
    elif mn.startswith('rep') or mn.startswith(('movs', 'stos', 'scas', 'cmps')) and mn not in ('movsx',):
        imp = [('ecx', 'rw'), ('esi', 'rw'), ('edi', 'rw')]
    ol = [o.strip() for o in ops.split(',')] if ops else []
    out = []
    copy = None
    for i, op in enumerate(ol):
        rs = REG_RE.findall(op)
        if '[' in op:
            out += ['r' for r in rs if SUB.get(r, r) != 'esp']
            continue
        if not rs:
            continue
        part = len(rs[0]) == 2
        if i == 1 and mn in ('xor', 'sub') and ol[0] == ol[1]:
            out.append('d')                              # `xor r, r`: the second operand is the same new value
        elif i > 0 or mn in READ_ONLY:
            out += ['r'] * len(rs)
        elif mn.startswith('set'):
            out.append('rw')
        elif mn in PURE_DEF or (mn == 'imul' and len(ol) == 3) or \
                (mn in ('xor', 'sub') and len(ol) == 2 and ol[0] == ol[1]):
            out.append('rw' if part and mn not in ('movzx', 'movsx') else 'w')
        else:
            out.append('rw')
    if mn == 'mov' and len(ol) == 2 and '[' not in ol[1] and REG_RE.fullmatch(ol[1]) and len(ol[1]) == 3:
        copy = ol[1]
    return out, imp, copy


def segments(listing):
    """tfix1: linear value numbering of a listing -> per instruction [segment id per norm() register occurrence],
    plus {segment: copy-source segment} for segments defined by `mov R, R2`. A segment is one register value from
    its pure definition to the next one (reads before writes inside an instruction; calls end eax/ecx/edx)."""
    cur = {}
    nxt = [0]
    copyof = {}

    def new(r):
        nxt[0] += 1
        cur[r] = nxt[0]
        return nxt[0]

    per = []
    nref = Counter()
    copydef = {}
    for idx, (t, _) in enumerate(listing):
        _, regs = norm(t)
        rl, imp, copy = roles(t)
        if len(rl) != len(regs):
            rl = ['r'] * len(regs)
        ids = [None] * len(regs)
        for i, (r, ro) in enumerate(zip(regs, rl)):
            if ro in ('r', 'rw'):
                ids[i] = cur.get(r) or new(r)
        for r, ro in imp:
            if ro != 'w' and r not in cur:
                new(r)
        for i, (r, ro) in enumerate(zip(regs, rl)):
            if ro == 'w':
                src = cur.get(SUB.get(copy, copy)) if copy else None
                ids[i] = new(r)
                if src:
                    copyof[ids[i]] = src
                    copydef[ids[i]] = idx
            elif ro == 'd':
                ids[i] = cur.get(r) or new(r)
        for r, ro in imp:
            if ro == 'w':
                new(r)
        for sid, ro in zip(ids, rl):
            nref[sid] += {'rw': 2, 'd': 0}.get(ro, 1)     # c2 counts an in-place operand as a use and a def
        per.append(ids)
    segments.nref = nref
    segments.copydef = copydef
    return per, copyof


def _consistency(mp, ok, gk, os_, gs_):
    m = defaultdict(Counter)
    for a, b in mp:
        if len(ok[a][1]) == len(gk[b][1]):
            for sa, sb in zip(os_[a], gs_[b]):
                if sa is not None and sb is not None:
                    m[sa][sb] += 1
    return sum(max(c.values()) for c in m.values())


def unswap(mp, ok, gk, os_, gs_):
    """tfix1: the shape alignment pairs two same-shape instructions crosswise when the two listings emit them in the
    other order (0x4f97f0: two pointer inits `lea esi / lea edi` vs `lea edi / lea esi`, and their two stores). Swap
    such pairs (same shape, at most two apart in the matched list) while the swap makes the value correspondence
    (our register value -> original register value, over every aligned operand) strictly more consistent."""
    mp = list(mp)
    base = _consistency(mp, ok, gk, os_, gs_)
    for _ in range(4):
        moved = False
        for i in range(len(mp)):
            for j in (i + 1, i + 2):
                if j >= len(mp) or ok[mp[i][0]][0] != ok[mp[j][0]][0] or not ok[mp[i][0]][1]:
                    continue
                if mp[j][0] - mp[i][0] > 3 or mp[j][1] - mp[i][1] > 3:
                    continue
                if ok[mp[i][0]][1] == gk[mp[i][1]][1] and ok[mp[j][0]][1] == gk[mp[j][1]][1]:
                    continue                             # both already pair identical registers
                if len(gk[mp[i][1]][1]) != len(ok[mp[j][0]][1]) or len(gk[mp[j][1]][1]) != len(ok[mp[i][0]][1]):
                    continue
                trial = list(mp)
                trial[i], trial[j] = (mp[i][0], mp[j][1]), (mp[j][0], mp[i][1])
                sc = _consistency(trial, ok, gk, os_, gs_)
                if sc > base:
                    mp, base, moved = trial, sc, True
        if not moved:
            break
    return mp


class Pairs(list):
    """align() result: list of (our reg, orig reg, our line); .seg = parallel (our segment, orig segment) ids,
    .gcopy = the original's {segment: copy-source segment}, .oseg_lines = {our segment: lines}."""
    seg = None


def align(ours, orig):
    """-> list of (our reg, orig reg, our line) over the register-abstracted alignment."""
    ok = [norm(t) for t, _ in ours]
    gk = [norm(t) for t, _ in orig]
    os_, _ = segments(ours)
    onref = segments.nref
    gs_, gcopy = segments(orig)
    gcopydef = segments.copydef
    sm = difflib.SequenceMatcher(None, [k for k, _ in ok], [k for k, _ in gk], autojunk=False)
    mp = [(a, b) for tag, i1, i2, j1, j2 in sm.get_opcodes() if tag == 'equal'
          for a, b in zip(range(i1, i2), range(j1, j2))]
    if not SEG_OFF[0]:
        mp = unswap(mp, ok, gk, os_, gs_)
    gmatched = {b for a, b in mp}
    pairs = Pairs()
    pairs.seg = []
    pairs.gcopy = gcopy
    pairs.gcopy_unaligned = {s for s, idx in gcopydef.items() if idx not in gmatched}
    pairs.oseg_lines = defaultdict(set)
    pairs.oseg_reg = {}
    pairs.oseg_nref = onref
    pairs.greg_of = {}
    for b in range(len(orig)):
        for r, sid in zip(gk[b][1], gs_[b]):
            if sid is not None and r in REGS:
                pairs.greg_of[sid] = r
    for a, (t, ln) in enumerate(ours):
        for r, sid in zip(ok[a][1], os_[a]):
            if sid is not None and ln is not None:
                pairs.oseg_lines[sid].add(ln)
                pairs.oseg_reg[sid] = r
    matched = 0
    for a, b in mp:
        matched += 1
        ra, rb = ok[a][1], gk[b][1]
        if len(ra) != len(rb):
            continue
        for x, y, sa, sb in zip(ra, rb, os_[a], gs_[b]):
            if x in REGS and y in REGS:
                pairs.append((x, y, ours[a][1]))
                pairs.seg.append((sa, sb))
    return pairs, matched, len(ok), len(gk)


def seg_owner(sl, nref, cands):
    """tfix1: the range (index into cands [(lines, refs)]) a listing segment with lines sl and nref references is.
    Candidates = ranges whose reference-line span (+-1: the listing's line markers drift with scheduling) contains
    every line of the segment; among several, the closest reference count (c2 counts an in-place operand twice), then
    the best line overlap. -> index or None (a local-pass temporary / unattributed)."""
    best = None
    for i, (L, refs) in enumerate(cands):
        if not L or min(sl) < min(L) - 1 or max(sl) > max(L) + 1:
            continue
        key = (abs(refs - nref), -len(sl & L) / float(len(sl | L)))
        if best is None or key < best[0]:
            best = (key, i)
    return None if best is None else best[1]


def seg_votes(r, lines, refs, pairs, ranges):
    """tfix1: votes for the range in register r referenced at `lines` (refs references), from the listing segments
    (register values) that ARE it (seg_owner over every coloured range of r in `ranges` [(reg, lines, refs)]). Votes
    are counted per ORIGINAL segment; an original segment defined by a copy `mov Q, Q2` from another voted original
    segment adds to that one (the original keeps the value in Q2 and modifies a copy where ours modifies the value in
    place: 0x4d92a0 srcWidth). -> Counter or None (no segment: the caller falls back to the line vote)."""
    if not lines or getattr(pairs, 'seg', None) is None:
        return None
    L = set(lines)
    cands = [(set(l2), rf) for r2, l2, rf in ranges if r2 == r]
    me = [i for i, c in enumerate(cands) if c[0] == L and c[1] == refs] or [len(cands)]
    if me[0] == len(cands):
        cands.append((L, refs))
    mine = set()
    for sid, sl in pairs.oseg_lines.items():
        if pairs.oseg_reg.get(sid) != r or not (sl & L):
            continue
        if seg_owner(sl, pairs.oseg_nref.get(sid, 0), cands) in me:
            mine.add(sid)
    if not mine:
        return None
    g = Counter()
    greg = {}
    for (x, y, ln), (sa, sb) in zip(pairs, pairs.seg):
        if sa in mine and x == r:
            g[sb] += 1
            greg[sb] = y
    gun = getattr(pairs, 'gcopy_unaligned', set())
    todo = sorted(g, reverse=True)
    while todo:                                   # later segments first: chains fold onto their roots
        sb = todo.pop(0)
        src = pairs.gcopy.get(sb)
        if src and src not in g and src not in todo and src != sb:
            todo = sorted(todo + [src], reverse=True)
        # fold when the copy source is also this value (voted), or when ours has no such copy (the original's
        # `mov Q, Q2` is unaligned: ours keeps working on the one value the original copied)
        if src and src != sb and g[sb] and (src in g or sb in gun):
            if src not in greg:
                greg[src] = pairs.greg_of.get(src)
            if greg[src] is None:
                continue
            g[src] += g[sb]
            g[sb] = 0
    v = Counter()
    for sb, c in g.items():
        if c:
            v[greg[sb]] += c
    return v


def targets(seg_nodes, refs_lines, pairs, ranges=None):
    """key -> (target reg number or None, votes Counter) from aligned pairs at the range's reference lines.
    tfix1: with `ranges` [(reg name, lines)] (every coloured range of the function) the votes come only from the
    listing segments that are this range's value (seg_votes); the line vote is the fallback."""
    byline = defaultdict(Counter)
    whole = defaultdict(Counter)
    for x, y, ln in pairs:
        byline[(x, ln)][y] += 1
        whole[x][y] += 1
    out = {}
    for k, n in seg_nodes.items():
        if n.reg is None or n.reg not in REG:
            continue
        r = REG[n.reg]
        v = seg_votes(r, refs_lines.get(k), getattr(n, 'refs', 0), pairs, ranges) if ranges is not None and not SEG_OFF[0] else None
        if v and sum(v.values()) >= 2:
            src = 'seg'
            tot = sum(v.values())
            q, c = v.most_common(1)[0]
            if c * 10 >= tot * 7:
                out[k] = (NUM[q], v, src)
                continue
            oth = [(cc, qq) for qq, cc in v.items() if qq != r]
            if oth:
                cc, qq = max(oth)
                if cc >= 2 and cc * 3 >= tot and cc >= v.get(r, 0):   # never against a plurality for ours
                    out[k] = (NUM[qq], v, src + ' hyp')
                    continue
            if v.get(r, 0) > max([cc for cc, _ in oth] or [0]):   # strict plurality for ours: keep ours
                out[k] = (NUM[r], v, src + ' plur')
                continue
            out[k] = (None, v, src)
            continue
        v = Counter()
        for ln in refs_lines.get(k, ()):
            v.update(byline.get((r, ln), Counter()))
        if sum(v.values()) < 2 and refs_lines.get(k):
            # unk2: short copy ranges (2 refs) scheduled into a neighbouring statement carry the listing line of that
            # statement (0x449750 `Vector offset = want;` loads sit under line 788): widen to +-2 lines, same register
            lo, hi = min(refs_lines[k]) - 2, max(refs_lines[k]) + 2
            v = Counter()
            for ln in range(lo, hi + 1):
                v.update(byline.get((r, ln), Counter()))
            src = 'win'
        if sum(v.values()) < 2:
            v = whole.get(r, Counter())
            src = 'fn'
        else:
            src = 'lines'
        tot = sum(v.values())
        if not tot:
            out[k] = (None, v, src)
            continue
        q, c = v.most_common(1)[0]
        if c * 10 >= tot * 7:
            out[k] = (NUM[q], v, src)
            continue
        # mixed votes: hypothesis = the most common OTHER register (>= 2 votes and >= a third of them); marked 'hyp'
        oth = [(cc, qq) for qq, cc in v.items() if qq != r]
        if oth:
            cc, qq = max(oth)
            if cc >= 2 and cc * 3 >= tot and (SEG_OFF[0] or cc >= v.get(r, 0)):  # tfix1: not against our plurality
                out[k] = (NUM[qq], v, src + ' hyp')
                continue
        out[k] = (None, v, src)
    return out


# ---------------------------------------------------------------- priority table, edits ----------------------------
def table(log, r):
    """per-block table of round r: blocks [(b,d,w,N)], per key: {bi: (cost, kind)} with kind ref/thru."""
    rnd = log['rounds'][r]
    per = defaultdict(dict)
    for k, ts in rnd['terms'].items():
        for bi, kind, amt, cost in ts:
            if kind == 't':
                per[k][bi] = (0, 't')
            else:
                c0 = per[k].get(bi, (0, 'r'))[0]
                per[k][bi] = (c0 + cost, 'r')
    return rnd['blocks'], per


def priorities(blocks, per, extra_vals=None):
    """recompute every priority from the table; extra_vals = {bi: +-n distinct values}"""
    extra_vals = extra_vals or {}
    nb = {bi: blocks[bi][3] + extra_vals.get(bi, 0) for bi in range(len(blocks))}
    out = {}
    for k, row in per.items():
        p = 0
        for bi, (c, kind) in row.items():
            w = blocks[bi][2]
            p += -nb[bi] * w if kind == 't' else nb[bi] * w * c
        out[k] = p
    return out


def apply_edit(blocks, per, ed):
    """ed = ('ref', key, bi, dcost) or ('val', bi, dn) -> (new per, extra_vals) or None when not modelled."""
    per2 = {k: dict(v) for k, v in per.items()}
    extra = {}
    if ed[0] == 'pair':                        # pri2: two edits applied in turn, value counts added
        r1 = apply_edit(blocks, per, ed[1])
        if r1 is None:
            return None
        r2 = apply_edit(blocks, r1[0], ed[2])
        if r2 is None:
            return None
        ex = dict(r1[1])
        for bi, dn in r2[1].items():
            ex[bi] = ex.get(bi, 0) + dn
        return r2[0], ex
    if ed[0] == 'copy':                        # pri2 COPY-AFTER-USE: all but one reference of k in bi move to a new
        _, k, bi, cst = ed                     # temporary (int t = e; ..uses of t..; k = t;): k keeps its def, N_b +1
        c, kind = per2[k].get(bi, (0, 't'))
        if kind != 'r' or c <= cst:
            return None
        per2[k][bi] = (cst, 'r')
        extra[bi] = 1
        return per2, extra
    if ed[0] == 'val':
        extra[ed[1]] = ed[2]
        return per2, extra
    _, k, bi, dc = ed
    c, kind = per2[k].get(bi, (0, 't'))
    if kind == 't':
        if dc <= 0:
            return None
        per2[k][bi] = (dc, 'r')
        extra[bi] = 1
    else:
        if c + dc < 0:
            return None
        if c + dc == 0:
            per2[k][bi] = (0, 't')       # its only reference in the block removed: live through (extent assumed)
            extra[bi] = -1
        else:
            per2[k][bi] = (c + dc, 'r')
    return per2, extra


# Measured catalogue rows (cx17, tools/refprobe.py; notes/vc6_refcount_catalogue.md). Every row is [M]: the delta
# is what the instrumented compiler logged for the probe function, per occurrence, at depth 0 (x 2^depth in loops).
# 'neutral' = the emitted code of the probe did not change. A row with neutral False changes the code, so it is a
# lever only where the original's code differs in the same way.
# (edit kind, sign, range kinds it applies to, form, measured effect, neutral)
CATALOGUE = [
    ('ref', +1, 'k4 k5', 'one more instruction operand that reads the variable (call argument, store, arithmetic, '
     'compare, index)', '+1 ref, +2 benefit; every spelling of the same operation counts the same', False),
    ('ref', +1, 'k3', 'take the address / expression into a pointer local and use it for one more access '
     '(p = &m; p->f where the code had this->m.f)', '+1 ref of the address temporary per access through it', False),
    ('ref', +1, 'k3', 'repeat the common subexpression once more in the block (the temporary is used, not the '
     'operands)', '+1 ref of the temporary, 0 of its operands', False),
    ('ref', -1, 'k4 k5', 'remove one operand use: duplicated statement in two arms -> one copy after the join; '
     't = x + 1 named or repeated (the uses move to the temporary)', '-1 ref; block structure may change', False),
    ('ref', -1, 'k3', 'make one access go through the base (this->m) instead of the address temporary',
     '-1 ref of the temporary, +1 of the base', False),
    ('val', +1, 'k3 k4 k5', 'a second use of an expression in the block (CSE temporary), an address used twice '
     '(lea temporary), a named value that is NOT a plain copy (t = x + 1; t = m used twice)',
     'N_b +1: every range referenced there gains 2 x refs, every range living through loses 1', False),
    ('val', -1, 'k3 k4 k5', 'use the member / expression once only in the block, or move a statement that brings '
     'its own value to a neighbouring block', 'N_b -1', False),
    ('none', 0, 'k3 k4 k5', 'NO EFFECT (do not try): x++ / ++x / x += 1 / x = x + 1; if (x) / if (x != 0) / '
     'if (!x) with arms swapped; && against nested ifs; t = x copies (coalesced); int t = x at the top or at the '
     'use; declaration order; casts between int / unsigned / pointer; tab[x] against *(tab + x); p_s->Meth(x) '
     'against a free call; dead code, (void) x, x = x, if (0)', 'no count, priority or code change', True),
    ('struct', 0, 'k3 k4 k5', 'if / else against a branch-free ternary (constant arms), if + if against if / else '
     'if, early return against fall-through', 'no reference changes, but blocks appear or go: N_b and the '
     'live-through penalty of EVERY range move (measured +-3 .. +-30)', False),
    # rpw1 (2026-12-01, measured on 0x4c46e0; notes/workers/rpw1.md): what a "distinct value" is = a candidate
    # range: user variable, multi-reference temporary (cross-block CSE, forwarded value, derived pointer IV),
    # constant pseudo-variable (immediate of add / and / cmp / push / a zero store; not inc, lea, mov reg,imm).
    ('val', -1, 'k3 k4 k5', 'TM1: write the last statement of the block (v++ / v += c) in BOTH arms of the if in front of '
     'it (cross-jumped back after allocation); only for a v without a derived induction variable',
     'N_b of the join block -2 (v and its constant leave it); the merged statement is emitted FIRST in the tail',
     False),
    ('val', -1, 'k3 k4 k5', 're-read the expression in the test instead of the value just stored '
     '(*p = e; if (e == 0) against if (*p == 0))', 'N_b -1 (no forwarded temporary range)', False),
    ('val', 1, 'k3 k4 k5', 'an explicit guard if (a <= b) in front of a for (refs of a, b in the guard block), a '
     'second use of a loaded member in ANOTHER block (cross-block CSE range), an immediate operand of add / and / '
     'cmp / push', 'N_b +1 in each block that uses the new range', False),
    ('none', 0, 'k3 k4 k5', 'NO EFFECT (rpw1): for / guard + do-while / while spelling of an inner loop; '
     'initialiser against a later assignment; bit-field against & 1; assignment inside the if; goto into an arm; '
     'a dead store in an arm; a named local for a value that is already forwarded; (float) i (fild is no '
     'reference of i)', 'no count, priority or code change', True),
]


def forms_for(kind, sign, desc):
    """Catalogue rows for an edit: kind 'ref' / 'val', sign +1 / -1, desc the range description (k3#.., k4#.., k5#..)."""
    rk = desc[:2] if desc[:2] in ('k3', 'k4', 'k5') else 'k4'
    rows = [c for c in CATALOGUE if (c[0] == kind and c[1] == sign and rk in c[2]) or c[0] in ('none', 'struct')]
    out = ['%s => %s%s' % (c[3], c[4], '' if c[5] else ' [changes code]') for c in rows]
    out.append('measured: no single-construct edit changes one count by one with the code unchanged; a count '
               'moves only when an instruction operand does')
    return out


def segment_order(seg, pri):
    return sorted(seg['order'], key=lambda k: sort_key(seg['nodes'][k], pri.get(k)))


def goal_ok(seg, asg, tgt, spill=()):
    for k, t in tgt.items():
        if t is None:
            continue
        if asg.get(k) != t:
            return False
    for k in spill:                            # ral1: ranges the original keeps in memory must not be coloured
        if asg.get(k) is not None:
            return False
    for k, n in seg['nodes'].items():          # nobody may lose a register it had
        if n.reg is not None and asg.get(k) is None and k not in spill:
            return False
    return True


# ---------------------------------------------------------------- analysis ------------------------------------------
def unit_of(addr):
    pat = re.compile(r'//\s*FUNCTION:\s*LEGORACERS2\s+0x%x\b' % addr, re.I)
    for dp, _, fs in os.walk(os.path.join(ROOT, 'src')):
        for f in fs:
            if f.endswith('.cpp') and not f.startswith('_'):
                p = os.path.join(dp, f)
                if pat.search(open(p, encoding='latin-1').read()):
                    return p
    return None


def brace_line(path, addr):
    src = open(path, encoding='latin-1').read().split('\n')
    for i, l in enumerate(src):
        if re.search(r'//\s*FUNCTION:\s*LEGORACERS2\s+0x%x\b' % addr, l, re.I):
            for k in range(i + 1, min(i + 12, len(src))):
                if '{' in src[k]:
                    return k + 1
    return 0


def il_texts(tmp, filt):
    out = {}
    for fn in rl.parse(tmp, filt):
        for e in fn['events']:
            if e['t'] == 'ins':
                out[e['ptr']] = rl.ins_text(e)
    return out


REFS_BLK = set()
WHATIF = []          # rap2: --whatif SPEC ... (one-round replay with hand edits, rpl1's whatif.py)
ROUND_SEL = [None]   # rap2: --round N analyses round N instead of the first round with a wrong range


def whatif_apply(s, nb, av0, specs, P):
    """rap2 (rpl1 whatif.py): replay round s with hand edits; SPEC = DESC:EDIT[;EDIT..], EDIT one of
    pri=N | pri+N | pri-N (priority), -eax,ecx (remove from the available set at round start), +eax (add),
    pref:ebx+N / pref:ebx-N (preference count), ben=N (benefit), tie=HEX. DESC is the range name (k3#327) as
    printed; a /PRI suffix is ignored; DESC@TIEHEX (k3#327@42) picks one piece of a name shared by several. Ghost neighbours (later rounds) can be edited too (prefs / ben / set).
    Prints the replayed assignment next to ours and the original's."""
    nodes = allnodes(s)
    bydesc = {}
    for k, n in nodes.items():
        bydesc.setdefault(n.desc, k)
    pri = {k: s['nodes'][k].pri for k in s['order']}
    av = {k: set(v) for k, v in av0.items()}
    saved = {}
    for spec in specs:
        desc, _, eds = spec.partition(':')
        desc = desc.split('/')[0].strip()
        if '@' in desc:   # rsv1: DESC@TIEHEX picks one piece when several share a name (k3#327@42)
            d0, _, th = desc.partition('@')
            hit = [k for k, n in nodes.items() if n.desc == d0 and n.tie == int(th, 16)]
            if hit:
                bydesc[desc] = hit[0]
        if desc not in bydesc:
            P('# WHATIF: unknown range %s (known: %s)' % (desc, ' '.join(sorted(bydesc))[:300]))
            continue
        k = bydesc[desc]
        n = nodes[k]
        for ed in eds.split(';'):
            ed = ed.strip()
            m = re.match(r'pri\s*([=+-])\s*(\d+)$', ed)
            if m:
                v = int(m.group(2))
                base = pri.get(k, n.pri)
                pri[k] = v if m.group(1) == '=' else base + v if m.group(1) == '+' else base - v
                continue
            m = re.match(r'pref:(\w+)([+-]\d+)$', ed)
            if m:
                saved.setdefault((k, 'prefs'), list(n.prefs))
                n.prefs = list(n.prefs) + [(NUM[m.group(1)], int(m.group(2)))]
                continue
            m = re.match(r'(ben|tie)=(\w+)$', ed)
            if m:
                saved.setdefault((k, m.group(1)), getattr(n, m.group(1)))
                setattr(n, m.group(1), int(m.group(2), 16 if m.group(1) == 'tie' else 10))
                continue
            m = re.match(r'([+-])([a-z,]+)$', ed)
            if m:
                regs = {NUM[r] for r in m.group(2).split(',') if r}
                av.setdefault(k, set())
                if m.group(1) == '-':
                    av[k] -= regs
                else:
                    av[k] |= regs
                continue
            P('# WHATIF: cannot parse edit %r' % ed)
    order = segment_order(s, pri)
    asg, sc = replay(s, nb, av, order, pri)
    for (k, a), v in saved.items():
        setattr(nodes[k], a, v)
    tgt = {k: v[0] for k, v in s['tgt'].items()}
    P('# WHATIF round %d: %s' % (s['r'] + 1, ' '.join(specs)))
    hits = 0
    for k in order:
        n = s['nodes'][k]
        t = tgt.get(k)
        got = asg.get(k)
        ok = t is None or got == t
        hits += ok
        P('   %-9s pri %5d  ours %-4s whatif %-4s orig %-4s %s score %s' % (
            n.desc, pri[k], REG.get(n.reg, '-'), REG.get(got, '-'), REG.get(t, '?') if t else '?',
            '' if ok else '<== ', ' '.join('%s=%d' % (REG[r], sc[k][r]) for r in TABLE if k in sc and sc[k][r])))
    for k, n in sorted(s.get('ghosts', {}).items(), key=lambda t: t[1].desc):
        if k in s['nodes']:
            continue
        P('   ghost %-9s ben %3d avail {%s} prefs %s  (neighbour of %s)' % (
            n.desc, n.ben, ' '.join(REG.get(r, str(r)) for r in sorted(av.get(k, ()))),
            ' '.join('%s%+d' % (REG.get(r, r), c) for r, c in n.prefs) or '-',
            ' '.join(s['nodes'][j].desc for j in s['order'] if k in nb.get(j, ())) or '-'))
    P('# WHATIF: %d / %d ranges at the original register%s' % (
        hits, len(order), '' if hits < len(order) else ' -> this round would match'))


MC_ROUND = [0]       # rpref1: round of the MINCAUSE search (for pref_sources)
MINCAUSE = [True]    # mcn1: minimal non-priority what-if search on MODEL-CANNOT / CROSS-ROUND rounds


class _Ghost(object):
    """mcn1: a synthetic constant range (CONST+ what-if): one register available, benefit b."""
    def __init__(self, desc, reg, ben):
        self.desc, self.ben, self.prefs, self.avail = desc, ben, [], {reg}
        self.reg, self.pick, self.score, self.popi, self.rescued, self.id = None, None, None, None, False, None


def mincause(s, nb, av0, tgt, spill, P, maxpairs=90):
    """mcn1: the smallest NON-priority edit of the round's inputs that replays to the original's assignment.
    Edit kinds (class): pref:R+1 / pref:R-1 of any range or ghost (PREF, RL-1 copy partner), a register removed from /
    added to a popped range's set at round start (AVAIL, BP-1 / RL-2 / byte op / call), ben=0 / +1 / -1 of a constant
    ghost (CONST: the constant range removed / cheaper, RESERVE-1 / S17 / CONST-GHOST) or of another range (BENEFIT),
    a new constant range with one register R left, benefit 1, interfering with range J and J's neighbours (CONST+).
    Singles first; if none, pairs among the singles that move the most ranges to target.
    -> list of (n_edits, hits, [(class, text)])"""
    nodes = allnodes(s)
    pri = {k: s['nodes'][k].pri for k in s['order']}
    order = segment_order(s, pri)
    goal = [k for k in s['order'] if tgt.get(k) is not None]
    ncount = len(goal) + len(spill)

    def score(asg):
        h = sum(1 for k in goal if asg.get(k) == tgt[k]) + sum(1 for k in spill if asg.get(k) is None)
        return h

    edits = []
    keys = list(s['order']) + [k for k in s.get('ghosts', {}) if k not in s['nodes']]
    for k in keys:
        n = nodes[k]
        isc = n.desc.startswith('const')
        ghost = k not in s['nodes']
        if not ghost and n.reg is None:
            continue
        cur = Counter()
        for r, c in n.prefs:
            cur[r] += c
        for r in TABLE:
            cls = 'PREF'
            edits.append((cls, '%s:pref:%s+1' % (n.desc, REG[r]), ('pref', k, r, 1)))
            if cur[r] > 0:
                edits.append((cls, '%s:pref:%s-1' % (n.desc, REG[r]), ('pref', k, r, -1)))
            if r in av0.get(k, set()):
                edits.append(('CONST' if isc else 'AVAIL', '%s:-%s' % (n.desc, REG[r]), ('av', k, r, -1)))
            elif r in (n.avail or set(TABLE)):
                edits.append(('CONST' if isc else 'AVAIL', '%s:+%s' % (n.desc, REG[r]), ('av', k, r, 1)))
            else:              # lost before the range entered the list: call crossing, earlier round (RL-2), byte op
                edits.append(('CONST' if isc else 'AVAIL0', '%s:+%s(ins)' % (n.desc, REG[r]), ('av', k, r, 1)))
        bcls = 'CONST' if isc else 'BENEFIT'
        if n.ben > 0:
            edits.append((bcls, '%s:ben=0' % n.desc, ('ben', k, 0)))
            edits.append((bcls, '%s:ben=%d' % (n.desc, n.ben + 1), ('ben', k, n.ben + 1)))
            if n.ben > 1:
                edits.append((bcls, '%s:ben=%d' % (n.desc, n.ben - 1), ('ben', k, n.ben - 1)))
        elif ghost:
            edits.append((bcls, '%s:ben=1' % n.desc, ('ben', k, 1)))
    for j in s['order']:
        if s['nodes'][j].reg is None:
            continue
        # MEM: the range stays in its stack slot (benefit test fails at its pop: ben <= 0, or split away)
        edits.append(('MEM', '%s:memory' % s['nodes'][j].desc, ('mem', j)))
        for r in TABLE:
            edits.append(('CONST+', 'new const {%s} ben 1 over %s' % (REG[r], s['nodes'][j].desc), ('new', j, r)))

    def run(eds):
        av = {k: set(v) for k, v in av0.items()}
        nb2 = nb
        saved = []
        newk = []
        for ed in eds:
            if ed[0] == 'pref':
                _, k, r, d = ed
                saved.append((k, 'prefs', nodes[k].prefs))
                nodes[k].prefs = list(nodes[k].prefs) + [(r, d)]
            elif ed[0] == 'av':
                _, k, r, d = ed
                av.setdefault(k, set())
                (av[k].add if d > 0 else av[k].discard)(r)
            elif ed[0] == 'ben':
                _, k, b = ed
                saved.append((k, 'ben', nodes[k].ben))
                nodes[k].ben = b
            elif ed[0] == 'mem':
                saved.append((ed[1], 'reg', nodes[ed[1]].reg))
                saved.append((ed[1], 'rescued', nodes[ed[1]].rescued))
                nodes[ed[1]].reg, nodes[ed[1]].rescued = None, False
            elif ed[0] == 'new':
                _, j, r = ed
                key = ('mcn1new', j, r, len(newk))
                g = _Ghost('new const', r, 1)
                s.setdefault('ghosts', {})[key] = g
                newk.append(key)
                if nb2 is nb:
                    nb2 = defaultdict(set, {a: set(b) for a, b in nb.items()})
                for x in {j} | set(nb.get(j, ())):
                    if x in s['nodes']:
                        nb2[x].add(key)
                        nb2[key].add(x)
                av[key] = {r}
        try:
            asg, _ = replay(s, nb2, av, order, pri)
        finally:
            for k, a, v in reversed(saved):
                setattr(nodes[k], a, v)
            for key in newk:
                del s['ghosts'][key]
        return asg

    base_h = score(run([]))
    singles = []
    for e in edits:
        asg = run([e[2]])
        h = score(asg)
        singles.append((h, e))
        if goal_ok(s, asg, tgt, spill):
            pass
    hits = [(1, h, [(e[0], e[1])]) for h, e in singles if h == ncount and goal_ok(s, run([e[2]]), tgt, spill)]
    if not hits:
        top = sorted([x for x in singles if x[0] >= base_h], key=lambda t: -t[0])[:maxpairs]
        for i in range(len(top)):
            for j in range(i + 1, len(top)):
                a, b = top[i][1], top[j][1]
                if a[2][0] != 'new' and b[2][0] != 'new' and a[2][:2] == b[2][:2] and a[2][0] in ('ben',):
                    continue
                asg = run([a[2], b[2]])
                if goal_ok(s, asg, tgt, spill):
                    hits.append((2, ncount, [(a[0], a[1]), (b[0], b[1])]))
    if not hits:       # one non-priority edit plus one range's priority moved (PRI+class)
        top = sorted([x for x in singles if x[0] >= base_h], key=lambda t: -t[0])[:25]
        for h0, e in [(base_h, ('PRI', 'none', None))] + top:
            for k in s['order']:
                if s['nodes'][k].reg is None:
                    continue
                for d in sorted(range(-96, 97), key=abs):
                    if d == 0:
                        continue
                    pri[k] += d
                    order = segment_order(s, pri)
                    try:
                        asg = run([e[2]] if e[2] else [])
                    finally:
                        pri[k] -= d
                    if goal_ok(s, asg, tgt, spill):
                        hits.append((2, ncount, [('PRI', '%s:pri%+d' % (s['nodes'][k].desc, d))] +
                                     ([(e[0], e[1])] if e[2] else [])))
                        break
                if len(hits) > 12:
                    break
            if len(hits) > 12:
                break
        order = segment_order(s, pri)
    best = max([h for h, _ in singles] or [base_h])
    P('# MINCAUSE (mcn1) round %d: %d ranges with a target, base replay %d at target, best single edit %d; %d edits tried' % (
        s['r'] + 1, ncount, base_h, best, len(edits)))
    order_cls = {'PREF': 0, 'CONST': 1, 'AVAIL': 2, 'AVAIL0': 3, 'BENEFIT': 4, 'CONST+': 5, 'MEM': 6, 'PRI': 7}
    hits.sort(key=lambda t: (t[0], min(order_cls.get(c, 9) for c, _ in t[2])))
    for n_e, _, eds in hits[:12]:
        P('   MINCAUSE %s: %s' % ('+'.join(sorted({c for c, _ in eds})), ' & '.join(t for _, t in eds)))
    if not hits:
        for h, e in sorted(singles, key=lambda t: -t[0])[:5]:
            P('   partial (%d/%d) %s: %s' % (h, ncount, e[0], e[1]))
    return hits, base_h, best, ncount


MC_FORMS = {    # mcn1: candidate source constructs per minimal what-if class (census notes/workers/mcn1.md)
    'AVAIL': 'the original holds an EXTRA value in {R} over the extent of {K}: a load / modify / store through a register '
             '(BF-NORM0: a bitfield set from `x != 0` / `x ? 1 : 0` that is 0, ilab t24), a named local copy, a call '
             'result kept, or a constant kept in a register',
    'CONST+': 'same as AVAIL: a value / constant held in {R} while {K} is live (BF-NORM0, named local, kept result)',
    'PREF': '{K} is a copy partner of a range in {R} (RL-1); for eax: assigned from a call result / returned; for ecx: '
            'passed as `this` of a (thiscall) call or a shift count; other: `{K} = v` / `v = {K}` with v in {R}',
    'MEM': '{K} lives in memory in the original (benefit <= 0 at its pop): re-read the member at each use (no named '
           'local), fewer references, or a split',
    'AVAIL0': '{R} was lost before the round of {K}: a call it crosses (eax/ecx/edx: a narrower extent, no call inside) or '
              'an earlier round commit (RL-2): change the earlier round owner of {R}',
    'CONST': 'the benefit / set of a constant range / set: spell the constant at full width (S17) or let it fold into the '
             'instruction (CONST-GHOST, RESERVE-1)',
    'BENEFIT': 'the benefit of {K} (store / address cost): fewer or more references of {K}',
    'PRI': 'a priority change of {K} together with the other edit',
}


def mc_forms(hits, ours, orig, P):
    """mcn1: print the source constructs for the first minimal what-ifs, plus the BF-NORM0 listing detector."""
    seen = set()
    for n_e, _, eds in hits[:6]:
        for cls, txt in eds:
            m = re.match(r'(?:new const \{(\w+)\} ben 1 over (\S+))|(\S+?):(?:pref:)?[-+]?(\w+)', txt)
            if not m:
                continue
            R, K = (m.group(1), m.group(2)) if m.group(1) else (m.group(4), m.group(3))
            key = (cls, R, K)
            if key in seen or cls not in MC_FORMS:
                continue
            seen.add(key)
            P('   FORM %s (%s): %s' % (cls, txt, MC_FORMS[cls].format(R=R, K=K)))
            if cls == 'PREF':                   # rpref1: the concrete constructs behind this preference edit
                m2 = re.match(r'(\S+?):pref:(\w+)([+-])1$', txt)
                if m2:
                    pref_sources(m2.group(1), m2.group(2), m2.group(3), MC_ROUND[0], P, indent='     ')
    bre = re.compile(r'^(and|or) [abcd]l, ', re.I)
    ob = sum(1 for x, _ in orig if bre.match(x))
    ub = sum(1 for x, _ in ours if bre.match(x))
    um = [(x, s) for x, s in ours if re.match(r'^(and|or) DWORD PTR \[', x, re.I)]
    if ob > ub and um:
        P('   FORM BF-NORM0 candidate: the original has %d byte-register and/or (load / modify / store), ours %d and '
          'a memory RMW at line(s) %s: set the bitfield through `x != 0` / `x ? 1 : 0` (an inline setter called with '
          '0); ilab t24, 0x4d7300' % (ob, ub, ','.join(str(s) for _, s in um[:4])))
        return True
    return False


def _span(rnd, key, base, srcl):
    """-> (first line, last line, short text of the first) of a range's counted references in this round."""
    ls = sorted({base + x['line'] - 1 for x in rnd.get('refs_any', rnd['refs']).get(key, [])})
    if not ls:
        return None, None, ''
    t = srcl[ls[0] - 1].strip()[:50] if 0 < ls[0] <= len(srcl) else ''
    return ls[0], ls[-1], t


def source_events(s, k, Q, nb, av0, rnd, base, srcl, P):
    """gcol2 (regpredict global report): why the replayed pick of range k gives its register R and not the
    original's Q, as score terms, each with the range / source lines behind it and the source event that removes it.
    Pick rule (FUN_10732f7c [R+M]): score[r] = sum over uncoloured neighbours j with benefit > 0 of (j's preference
    count for r if r is still in j's set) + 100*ben(j) if j has r as its ONLY register - own preference count for r;
    the first lowest score in the order eax ecx edx esi edi ebx ebp among k's available registers wins."""
    nodes = allnodes(s)
    snap = {}
    asg, sc = replay(s, nb, av0, s['order'], snap=snap)
    if k not in snap:
        return []
    st = snap[k]
    R = asg.get(k)
    n = nodes[k]
    ev = []
    f0, f1, ft = _span(rnd, k, base, srcl)
    P('EVENTS %s (pri %d, lines %s..%s `%s`): ours %s, original %s' % (n.desc, n.pri, f0, f1, ft, REG.get(R),
                                                                     REG.get(Q)))
    if Q not in st['eff']:
        took = [j for j in s['order'][:n.popi] if asg.get(j) == Q and j in nb[k]]
        if took:
            for j in took:
                m = nodes[j]
                g0, g1, gt = _span(rnd, j, base, srcl)
                need = m.pri - n.pri + (0 if n.tie > m.tie else 1)
                P('  AVAIL %s taken earlier by %s (pri %d vs %d, lines %s..%s `%s`)' % (REG[Q], m.desc, m.pri, n.pri,
                                                                                    g0, g1, gt))
                P('    event ORDER: %s pops first: +%d priority for %s or -%d for %s (refs in deeper blocks / one more'
                  ' use; NEEDED lists the exact one)' % (n.desc, need, n.desc, need, m.desc))
                P('    event LIVE-RANGE: %s and %s stop interfering: end one before the other starts (statement order: '
                  'last use of %s at L%s vs first ref of %s at L%s; a narrower scope / a later first assignment)' % (
                      m.desc, n.desc, m.desc, g1, n.desc, f0))
                if m.desc.startswith('const'):
                    P('    event CONST: %s is a constant range: spell the literal so it is not one shared range '
                      '(a different value / a cast / a named local) or so it dies before %s' % (m.desc, n.desc))
                ev.append(('AVAIL', j))
        elif Q not in av0.get(k, set()):
            P('  AVAIL %s not in %s\'s set at round start {%s} (lost in an earlier round, byte pressure or '
              'insertion): the cause is outside this round - run --round on the earlier one' % (
                  REG[Q], n.desc, ' '.join(REG.get(r, str(r)) for r in sorted(av0.get(k, ())))))
            ev.append(('AVAIL0', None))
        else:
            P('  AVAIL %s removed by byte pressure (BP-1): %s is live across a byte store; shorten it past the '
              'byte store or give the byte value an own local' % (REG[Q], n.desc))
            ev.append(('BP1', None))
        return ev
    # both available: score terms
    terms = {R: [], Q: []}
    for j in sorted(nb[k], key=lambda x: str(x)):
        if st['assign'].get(j) is not None:
            continue
        m = nodes[j]
        if m.ben <= 0:
            continue
        for r in (R, Q):
            c = st['pref'][j].get(r, 0)
            if c and r in st['av'][j]:
                terms[r].append((c, 'NBPREF', j))
            if len(st['av'][j]) == 1 and r in st['av'][j]:
                terms[r].append((100 * m.ben, 'SINGLE', j))
    for r in (R, Q):
        c = st['pref'][k].get(r, 0)
        if c:
            terms[r].append((-c, 'OWNPREF', k))
    sR = sum(t[0] for t in terms[R])
    sQ = sum(t[0] for t in terms[Q])
    gap = sQ - sR + (0 if TABLE.index(Q) < TABLE.index(R) else 1)    # Q needs score < R's (or equal if earlier)
    P('  SCORE %s=%d %s=%d (table order %s first): %s needs %d less (or %s %d more)' % (
        REG[R], sR, REG[Q], sQ, REG[R] if TABLE.index(R) < TABLE.index(Q) else REG[Q], REG[Q], gap, REG[R], gap))
    partners = defaultdict(list)                 # picked range -> partner that got +1 (copy partners, ADDP)
    for a, b, _r in s.get('edges', []):
        partners[b].append(a)
    for r in (R, Q):
        for c, kind, j in terms[r]:
            m = nodes[j]
            g0, g1, gt = _span(rnd, j, base, srcl)
            if kind == 'OWNPREF':
                who = [nodes[p].desc for p in partners.get(k, []) if p in nodes and asg.get(p) == r]
                P('  %+5d %s own preference for %s%s: a copy `%s = x` / `x = %s` with x in %s. event: write the copy '
                  'away (assign the value directly / name it once) or copy from a value that is in %s' % (
                      c, REG[r], n.desc, (' (partner %s)' % ', '.join(who)) if who else '', n.desc, n.desc, REG[r],
                      REG[Q] if r == R else REG[R]))
                pref_sources(n.desc, REG[r], '-' if r == R else '+', s['r'], P)
            elif kind == 'NBPREF':
                P('  %+5d %s neighbour %s (lines %s..%s `%s`) prefers %s (copy partner). event: %s not live across '
                  '%s (statement order / scope), or its copy partner in another register' % (
                      c, REG[r], m.desc, g0, g1, gt, REG[r], m.desc, n.desc))
                pref_sources(m.desc, REG[r], '-' if r == Q else '+', s['r'], P)
            else:
                P('  %+5d %s neighbour %s (ben %d, lines %s..%s `%s`) has ONLY %s left. event: %s keeps a second '
                  'register (one fewer interfering range: shorten a range around it) or stops interfering with %s, '
                  'or its benefit drops to <= 0 (fewer uses: spell a member/element at its uses)' % (
                      c, REG[r], m.desc, m.ben, g0, g1, gt, REG[r], m.desc, n.desc))
            ev.append((kind, j, r, c))
    if not terms[R] and not terms[Q]:
        P('  (no terms: pure table order %s before %s) event: one +1 preference for %s on %s (a copy from a value '
          'coloured %s: a local an author would name and assign from it), or a neighbour of %s preferring %s' % (
              REG[R], REG[Q], REG[Q], n.desc, REG[Q], n.desc, REG[R]))
        pref_sources(n.desc, REG[Q], '+', s['r'], P)
        ev.append(('TABLE', None))
    if terms[R] or terms[Q]:
        pref_sources(n.desc, REG[Q], '+', s['r'], P)     # rpref1: what gives the original's register one more
    return ev


def pref_sources(desc, reg, sign, rnd, P, indent='    '):
    """rpref1: the source constructs that supply (sign '+') or remove (sign '-') one preference of `desc` for `reg`:
    the range's own logged edges (tools/prefcat.py sites, with the line that made each), copy-partner edges that exist
    but are INACTIVE (the partner was coloured first: a pop-order change activates them) and, for '+', the construct
    catalog rows for that register (prefcat.CATALOG, measured with probes; r2+ rows need a range coloured in an earlier
    round, i.e. a split)."""
    E = PREFE[0]
    if E is None:
        return
    try:
        import prefcat
    except Exception:                           # noqa: BLE001
        return
    # only edges made in this round or earlier ones (a later round's priority pass cannot have caused this pick)
    mine = [e for e in E.get(desc, []) if min(int(x) for x in e['rounds'].split(',')) <= rnd + 1]
    same = [e for e in mine if e['reg'] == reg and not e['inactive']]
    inact = [e for e in mine if e['inactive']]
    if sign == '-':
        if same:
            for e in same[:4]:
                P('%sPREFSRC -1 %s %s: remove the construct behind %s r%s L%s `%s` (IL %s)' % (
                    indent, reg, desc, e['site'], e['rounds'], e['line'], e['src'], e['how'][:70]))
        else:
            P('%sPREFSRC -1 %s %s: no logged edge (the +1 is replayed from a partner pick in this round)' % (
                indent, reg, desc))
        return
    have = ', '.join('%s %s L%s' % (e['site'], e['reg'], e['line']) for e in mine if not e['inactive'])[:120]
    P('%sPREFSRC +1 %s %s (has: %s)' % (indent, reg, desc, have or 'no preference'))
    for e in inact[:3]:
        P('%s  inactive partner edge %s L%s `%s` (IL %s): gives %s +1 for its partner\'s register when %s pops '
          'before the partner' % (indent, e['site'], e['line'], e['src'], e['how'][:60], desc, desc))
    rows = prefcat.catalog_for(reg)
    for row in rows:
        if row[2] == 'r2+' and rnd == 0:
            continue
        P('%s  %-5s %s %s' % (indent, row[0], row[2], row[3][:150]))
    if rnd == 0:
        P('%s  (round 1: ULEA / DLEA / UCOPY / DCOPY rows need %s split from an earlier-coloured range: skipped)' % (
            indent, desc))


def analyse(unit, addr, tmp=None, variant=None, verbose=False, quiet=False):
    """-> dict with everything; prints the report unless quiet."""
    unit = tp.resolve_unit(unit)[0]
    own = tmp is None
    if tmp is None:
        tmp = compile_unit(unit, variant)
    filt0 = tp.fn_filter(os.path.abspath(unit), hex(addr))
    filt = fn_match(unit, addr)[0]
    out = []
    P = out.append
    try:
        filt = narrow(tmp, filt, unit, addr)
        log = parse_log(tmp, filt)
        segs = build_rounds(log)
        ours = parse_ours(our_body(tmp, filt))
        il = il_texts(tmp, filt0) if not quiet or verbose else {}
        try:                                    # rpref1: preference edges with their source constructs
            import prefcat
            PREFE[0] = prefcat.edges_by_desc(unit, addr, log, il, prefcat.parse_extra(tmp, filt))
        except Exception as ex:                 # noqa: BLE001 - advisory
            PREFE[0] = None
            out.append('# prefcat: edges not available (%s)' % ex)
    finally:
        if own and not os.environ.get('REGWHATIF_KEEP'):
            shutil.rmtree(tmp, ignore_errors=True)
    base = brace_line(unit, addr)
    srcl = open(unit, encoding='latin-1').read().split('\n')
    res = dict(addr=addr, name=log['name'], verdict=None, needed=[], edits=[], model_ok=True, rounds=len(segs), out=out)
    if not segs or not ours:
        res['verdict'] = 'NO-DATA'
        P('# 0x%x: no global colouring logged (%s)' % (addr, 'no listing' if not ours else 'no rounds'))
        if not quiet:
            print('\n'.join(out))
        return res
    orig = parse_orig(addr)
    pairs, matched, no, ng = align(ours, orig)
    mism = Counter((x, y) for x, y, _ in pairs if x != y)
    P('# %s  (0x%x): %d colouring round(s); listing ours %d / orig %d instructions, %d aligned, %d register pairs, '
      '%d differ' % (log['name'], addr, len(segs), no, ng, matched, len(pairs), sum(mism.values())))
    if mism:
        P('#   differing pairs ours->orig: ' + ', '.join('%s->%s x%d' % (a, b, c) for (a, b), c in mism.most_common(8)))
    res['diffpairs'] = sum(mism.values())
    # reference lines per key per round
    first_bad = None
    allt = {}
    allr = []
    for s in segs:
        rnd = log['rounds'][s['r']]
        s['lines'] = {k: {base + x['line'] - 1 for x in rnd.get('refs_any', rnd['refs']).get(k, [])} for k in s['nodes']}
        allr += [(REG[n.reg], s['lines'][k], getattr(n, 'refs', 0)) for k, n in s['nodes'].items() if n.reg in REG and s['lines'][k]]
    for s in segs:
        lines = s['lines']
        s['tgt'] = targets(s['nodes'], lines, pairs, allr)
        if TARGET_OVR:                         # pri2: manual targets (listing votes are unreliable where code differs)
            rev = {v: kk for kk, v in REG.items()}
            for k, n in s['nodes'].items():
                for key in (n.desc, '%s/%d' % (n.desc, n.pri)):
                    if key in TARGET_OVR:
                        t = TARGET_OVR[key]
                        s['tgt'][k] = (None if t in ('-', 'mem') else rev[t], Counter(), 'manual')
        res.setdefault('round_pri', []).append([(s['nodes'][k].desc, s['nodes'][k].pri, REG.get(s['nodes'][k].reg, '-'))
                                                for k in s['order']])
        s['chk'] = check_round(s)
        allt.update({k: v for k, v in s['tgt'].items()})
        for k, (t, v, src) in s['tgt'].items():
            if t is not None and t != s['nodes'][k].reg and first_bad is None:
                first_bad = s
    for s in segs:
        c = s['chk']
        ok = not c['bad'] and not c['sbad'] and c['order_ok']
        res['model_ok'] &= ok or s is not first_bad
        res.setdefault('rounds_bad', []).append('' if ok else '%d:%s%s%s' % (
            s['r'] + 1, 'C' if c['bad'] else '', 'S' if c['sbad'] else '', 'O' if not c['order_ok'] else ''))
        if verbose or s is first_bad or not ok:
            P('# round %d: %d pops; replay %s; list order %s; scores %s%s' % (
                s['r'] + 1, len(s['order']), 'OK' if not c['bad'] else 'MISMATCH on %d' % len(c['bad']),
                'OK' if c['order_ok'] else 'NOT the sort order', 'OK' if not c['sbad'] else 'MISMATCH on %d' %
                len(c['sbad']), ' (neighbour set truncated)' if c['trunc'] else ''))
        if verbose or s is first_bad:
            for k in s['order']:
                n = s['nodes'][k]
                t, v, src = s['tgt'].get(k, (None, Counter(), ''))
                P('   %-9s pri %5d ben %3d refs %3d tie %3x  ours %-4s orig %-4s %s%s' % (
                    n.desc, n.pri, n.ben, n.refs, n.tie, REG.get(n.reg, '-'), REG.get(t, '?') if t else '?',
                    '' if t is None or t == n.reg else '<== ', ('votes ' + ' '.join('%s:%d' % x for x in v.items()) +
                                                               ' (%s)' % src) if verbose else ''))
    if ROUND_SEL[0] is not None:
        first_bad = next(x for x in segs if x['r'] == ROUND_SEL[0] - 1)
    if first_bad is None:
        res['verdict'] = 'NO-CHANGE'
        P('VERDICT: no change needed: every global-pass range already has the original\'s register' +
          ('' if not mism else ' (the %d differing register pairs are local-pass temporaries / unattributed: '
           'tools/reglog.py --defs)' % sum(mism.values())))
        if mism:
            res['verdict'] = 'LOCAL'
            dregs = {a for a, b in mism}
            unk = sorted({n.desc for s2 in segs for k, n in s2['nodes'].items() if n.reg in REG and
                          REG[n.reg] in dregs and s2['tgt'].get(k, (None,))[0] is None})
            if unk:
                res['verdict'] = 'UNKNOWN-TARGET'
                out[-1] = ('VERDICT: unknown - global ranges in the differing registers have no clear original '
                           'register (mixed votes): %s; local pass not excluded' % ', '.join(unk[:6]))
        if not quiet:
            print('\n'.join(out))
        return res
    s = first_bad
    nodes = s['nodes']
    c = s['chk']
    tgt = {k: v[0] for k, v in s['tgt'].items()}
    for k in s['order']:                     # ranges without votes keep their register (they must not move)
        if tgt.get(k) is None and nodes[k].reg is not None:
            tgt[k] = None
    wrong = [k for k in s['order'] if tgt.get(k) is not None and tgt[k] != nodes[k].reg]
    if c['bad'] or c['sbad'] or not c['order_ok']:
        res['verdict'] = 'MODEL-MISMATCH'
        P('VERDICT: unknown - the replay does not reproduce round %d of our own build (%s); no lever printed' % (
            s['r'] + 1, ', '.join(x for x in ('commits' if c['bad'] else '', 'scores' if c['sbad'] else '',
                                              'order' if not c['order_ok'] else '') if x)))
        res['needed'] = ['%s %s->%s' % (nodes[k].desc, REG.get(nodes[k].reg), REG.get(tgt[k])) for k in wrong]
        if not quiet:
            print('\n'.join(out))
        return res
    # ral1: a call-crossing range (no scratch register available) whose listing votes name a scratch register is NOT
    # coloured in the original (it lives in its stack slot and is loaded into a scratch register at each use; 0x4bb210
    # y1). Its target is 'no register in this round', not an impossible register.
    spill = [k for k in wrong if tgt[k] in (1, 2, 3) and c['av0'].get(k) and not (c['av0'][k] & {1, 2, 3})]
    for k in spill:
        tgt[k] = None
    wrong = [k for k in wrong if k not in spill]
    if spill:
        P('# SPILLED in the original (target: no register): ' + ' '.join(nodes[k].desc for k in spill))
    # impossible targets: two interfering ranges with one target register, or target not available at all
    imposs = []
    for k in wrong:
        if tgt[k] not in c['av0'].get(k, set()):
            imposs.append('%s: %s is not in its available set {%s} at round start' % (
                nodes[k].desc, REG[tgt[k]], ' '.join(REG.get(r, str(r)) for r in sorted(c['av0'].get(k, ())))))
    for k in tgt:
        for j in c['nb'][k]:
            if k < j and tgt.get(k) is not None and tgt.get(k) == tgt.get(j):
                imposs.append('%s and %s interfere but both map to %s' % (nodes[k].desc, nodes[j].desc, REG[tgt[k]]))
    P('# TARGET (round %d): ' % (s['r'] + 1) + '; '.join('%s %s -> %s' % (nodes[k].desc, REG.get(nodes[k].reg),
                                                                          REG[tgt[k]]) for k in wrong))
    nb, av0 = c['nb'], c['av0']
    # gcol2: source events per mismatching pick, in pop order (the first one is the cause; later ones may cascade)
    res['events'] = {}
    for k in sorted(wrong, key=lambda x: nodes[x].popi)[:EVENTS_MAX[0]]:
        try:
            res['events'][nodes[k].desc] = source_events(s, k, tgt[k], nb, av0, log['rounds'][s['r']], base, srcl, P)
        except Exception as ex:                  # noqa: BLE001 - advisory report
            P('EVENTS %s: failed %s' % (nodes[k].desc, ex))
    pri0 = {k: nodes[k].pri for k in s['order']}
    if WHATIF:
        whatif_apply(s, nb, av0, WHATIF, P)
    # NEEDED: one range's priority moved by d
    needed = []
    span = max(abs(p) for p in pri0.values()) * 2 + 10
    for k in s['order']:
        if nodes[k].reg is None:
            continue
        for d in sorted(range(-span, span + 1), key=abs):
            if d == 0:
                continue
            p2 = dict(pri0)
            p2[k] += d
            asg, _ = replay(s, nb, av0, segment_order(s, p2), p2)
            if goal_ok(s, asg, tgt, spill):
                needed.append((abs(d), k, d))
                break
    needed.sort()
    if imposs:
        res['verdict'] = 'MODEL-CANNOT'
        P('VERDICT: model cannot - ' + '; '.join(imposs) + ' -> the cause is outside the ranking (split / reload / '
          'local pass / scheduler)')
    elif not needed:
        res['verdict'] = 'MODEL-CANNOT'
        P('VERDICT: model cannot - no single priority change of one range gives the original\'s assignment in this '
          'round (score / availability decide it, or two ranges must move: the cause may be a split, the local pass '
          'or the scheduler)')
    else:
        res['verdict'] = 'NEEDED'
        for ad, k, d in needed[:4]:
            n = nodes[k]
            txt = 'NEEDED: %s priority %+d (%d -> %d)' % (n.desc, d, n.pri, n.pri + d)
            P(txt)
            res['needed'].append(txt[8:])
    # CROSS-ROUND (deep10, 0x4c9260): the replay above re-ranks one round only. A wrong range W that took register R
    # while an interfering range L of a LATER round has the original target R is the pop order across the round
    # boundary: L must pop first (it then takes R and W the next register). Predicted, not replayed.
    if res['verdict'] == 'MODEL-CANNOT':
        cross = []
        for k in wrong:
            W = nodes[k]
            nbr = set(W.pick[1]) if W.pick else set()
            for s2 in segs:
                if s2['r'] <= s['r']:
                    continue
                for k2 in s2['order']:
                    L = s2['nodes'][k2]
                    t2 = s2['tgt'].get(k2, (None,))[0]
                    if t2 is None or t2 != W.reg or L.reg == t2 or L.id not in nbr:
                        continue
                    need = W.pri - L.pri + (0 if L.tie > W.tie else 1)
                    cross.append(need)
                    P('CROSS-ROUND: %s (round %d, pri %d, tie %x, took %s) must pop after %s (round %d, pri %d, tie %x, '
                      'original %s, blk %d..%d): lower %s by %d or raise %s by %d. Lever (deep10 rule): the number '
                      'of blocks a range lives through without a reference - an if / else or ternary instead of a '
                      'default plus a one-armed if (an own local for the result), on one range\'s path only; screen: '
                      'tools/regscreen_edits.py run 0x%x --kinds ifelse' % (
                          W.desc, s['r'] + 1, W.pri, W.tie, REG.get(W.reg), L.desc, s2['r'] + 1, L.pri, L.tie,
                          REG.get(t2), L.b0, L.b1, W.desc, need, L.desc, need, addr))
        if cross:
            res['verdict'] = 'CROSS-ROUND'
            res['needed'] += ['cross-round %d' % c for c in cross]
    if MINCAUSE[0] and res['verdict'] in ('MODEL-CANNOT', 'CROSS-ROUND'):
        MC_ROUND[0] = s['r']
        hits, bh, best, nc = mincause(s, nb, av0, tgt, spill, P)
        res['mincause'] = hits
        if mc_forms(hits, ours, orig, P):
            res['needed'].append('BF-NORM0 candidate')
        if hits:
            n_e, _, eds = hits[0]
            res['mc'] = '%s: %s' % ('+'.join(sorted({c for c, _ in eds})), ' & '.join(t for _, t in eds))
            res['mc_all'] = sorted({'+'.join(sorted({c for c, _ in e})) for n2, _, e in hits if n2 == n_e})
        else:
            res['mc'] = 'NONE (base %d, best single %d of %d)' % (bh, best, nc)
            res['mc_all'] = ['NONE']
    # why each wrong one went where it did (score / availability)
    for k in wrong:
        n = nodes[k]
        sc = n.score or [0] * 9
        P('#   %s took %s (score %s); target %s %s' % (
            n.desc, REG.get(n.reg), ' '.join('%s=%d' % (REG[r], sc[r]) for r in TABLE if sc[r]) or 'all 0',
            REG[tgt[k]], 'was available' if n.pick and tgt[k] in n.pick[0] else 'was NOT available (taken by a neighbour)'))
    # rap2 CONST-GHOST (0x4c6980 84.12 -> 98.28): a constant range of a later round with benefit > 0 whose available
    # set shrinks to ONE register adds 100 x benefit to that register in every neighbour's pick. When that register is
    # a wrong range's target, the constant is usually one c2 narrows late (`test byte [x+3],0x80`, `and al,0xfe`):
    # the original spelled it at full width (S17 `(*(unsigned*) &f & 0x80000000) == 0`), so the byte constant never
    # existed as a range. Test: --whatif 'const 128:ben=0'.
    gh = s.get('ghosts', {})
    for k in wrong:
        n = nodes[k]
        t = tgt[k]
        sc = n.score or [0] * 9
        for j in c['nb'].get(k, ()):
            m = gh.get(j)
            if m is None or j in nodes or not m.desc.startswith('const') or m.ben <= 0:
                continue
            avj = set(c['av0'].get(j, ()))
            if t in avj and avj <= {1, 2, 3, 4} and sc[t] >= 100 * m.ben:   # byte-register constant
                txt = ('CONST-GHOST: %s (ben %d, available {%s}) puts +%d on %s for %s: spell that constant at full '
                       'width / drop its byte form; check: --whatif \'%s:ben=0\'' % (
                           m.desc, m.ben, ' '.join(REG.get(r, str(r)) for r in sorted(c['av0'].get(j, ()))),
                           100 * m.ben, REG[t], n.desc, m.desc))
                P(txt)
                res['needed'].append(txt[:60])
    # CONTRIBUTIONS
    rnd = log['rounds'][s['r']]
    blocks = rnd['blocks']
    named = set(wrong) | {k for _, k, _ in needed[:4]}
    for _, _, eds in res.get('mincause', [])[:3]:          # mcn1: the ranges a minimal what-if edits
        for _, txt in eds:
            named |= {k for k in s['order'] if txt.startswith(nodes[k].desc + ':')}
    for k in s['order']:
        if k not in named:
            continue
        n = nodes[k]
        P('# CONTRIBUTIONS %s (pri %d = sum of terms; ben %d; refs %d)' % (n.desc, n.pri, n.ben, n.refs))
        # xr55: c2 counts a range's references (FUN_10724b25 0x1072508d / 0x107252fe) only in the priority pass of the
        # round that CREATED it; later rounds re-run the per-block terms from the stored costs without recounting. So
        # a range that survives into round r has no refs in rounds[r]: show its counted references from the latest
        # earlier round that has them (block numbers / N_b of THAT round), then the per-block terms of THIS round.
        rr, rblocks = rnd, blocks
        if not rnd['refs'].get(k):
            for q in range(s['r'] - 1, -1, -1):
                if log['rounds'][q]['refs'].get(k):
                    rr, rblocks = log['rounds'][q], log['rounds'][q]['blocks']
                    P('   (references counted in round %d, not recounted in round %d: blk/N_b below are round %d\'s)'
                      % (q + 1, s['r'] + 1, q + 1))
                    break
        for x in rr['refs'].get(k, []):
            b, d, w, N = rblocks[x['bi']]
            ln = base + x['line'] - 1
            P('   %s:%-5d blk %3d(d%d) N_b %2d cost %d term %+4d  %-4s %-34s %s' % (
                os.path.basename(unit), ln, b, d, N, x['cost'], N * w * x['cost'], x['kind'],
                il.get(x['ptr'], '?')[:34], srcl[ln - 1].strip()[:60] if 0 < ln <= len(srcl) else ''))
        tr, tq = rnd, s['r']
        if not rnd['terms'].get(k):                # a range of a later round: its terms are in its creating round
            tr, tq = rr, rr['idx']
        terms, tb = tr['terms'].get(k, []), tr['blocks']
        thru = [(tb[bi][0], -tb[bi][3] * tb[bi][2]) for bi, kind, amt, cost in terms if kind == 't']
        if thru:
            P('   live through without reference: ' + ' '.join('blk %d %+d' % t for t in thru))
        if terms:                                  # xr55: per-block terms (r ref, t live-through, d dies); sum = pri
            P('   round %d per-block terms (sum %+d): ' % (tq + 1, sum(t[2] for t in terms)) + ' '.join(
                'blk %d(d%d,N%d)%s%+d' % (tb[bi][0], tb[bi][1], tb[bi][3], kind, amt)
                for bi, kind, amt, cost in terms))
    # --blk: every counted reference of every range in the named blocks (rpw1)
    for want in sorted(REFS_BLK):
        rows = []
        for k in rnd['refs']:
            for x in rnd['refs'][k]:
                if blocks[x['bi']][0] == want:
                    rows.append((x['line'], k, x))
        hit = [t for t in blocks if t[0] == want]
        if hit:
            P('# BLOCK %d(d%d) N_b %d: counted references in IL line order' % (want, hit[0][1], hit[0][3]))
        for ln0, k, x in sorted(rows, key=lambda t: (t[0], t[2]['kind'] == 'def')):
            ln = base + x['line'] - 1
            P('   %-10s %s:%-5d cost %d %-4s %-40s %s' % (
                nodes[k].desc if k in nodes else str(k), os.path.basename(unit), ln, x['cost'], x['kind'],
                il.get(x['ptr'], '?')[:40], srcl[ln - 1].strip()[:50] if 0 < ln <= len(srcl) else ''))
    # EDITS: model-level, predicted
    if res['verdict'] == 'NEEDED' or (res['verdict'] in ('MODEL-CANNOT', 'CROSS-ROUND') and not imposs):
        _, per = table(log, s['r'])
        ptab = priorities(blocks, per)
        tbad = [nodes[k].desc for k in s['order'] if k in ptab and ptab[k] != pri0[k]]
        if tbad:
            P('# note: the block table does not reproduce the logged priority of %s (range extents changed in the '
              'round?): edits touching them are less certain' % ', '.join(tbad))
        for k in s['order']:
            if k in ptab:
                pri0[k] = ptab[k]
        edits = []
        for k in s['order']:
            if k not in per or nodes[k].reg is None:
                continue
            cst = 1 if nodes[k].val is not None else 2
            for bi in per[k]:
                for dc in (cst, -cst):
                    edits.append(('ref', k, bi, dc))
                if per[k][bi][1] == 'r' and per[k][bi][0] > cst:
                    edits.append(('copy', k, bi, cst))
        for bi in range(len(blocks)):
            if any(bi in per[k] for k in s['order'] if k in per):
                edits += [('val', bi, 1), ('val', bi, -1)]
        good = []
        for ed in edits:
            r2 = apply_edit(blocks, per, ed)
            if r2 is None:
                continue
            p2 = priorities(blocks, r2[0], r2[1])
            pr = {k: p2.get(k, pri0[k]) for k in s['order']}
            if ed[0] == 'ref':
                n = nodes[ed[1]]
                if n.ben + ed[3] * blocks[ed[2]][2] < 1:
                    continue
            if ed[0] == 'val' and blocks[ed[1]][3] + ed[2] < 1:
                continue
            asg, _ = replay(s, nb, av0, segment_order(s, pr), pr)
            if goal_ok(s, asg, tgt, spill):
                moved = sum(1 for k in s['order'] if pr[k] != pri0[k])
                good.append((moved, ed, pr))
        if not good and PAIRS[0]:              # pri2: two edits (each must move a range of the wrong set or a value)
            wrongk = set(wrong)
            sel = [e for e in edits if e[0] == 'val' or e[1] in wrongk or
                   any(e[2] in per.get(w, {}) for w in wrongk if e[0] != 'val')]
            for i1 in range(len(sel)):
                for i2 in range(i1 + 1, len(sel)):
                    ed = ('pair', sel[i1], sel[i2])
                    r2 = apply_edit(blocks, per, ed)
                    if r2 is None:
                        continue
                    p2 = priorities(blocks, r2[0], r2[1])
                    pr = {k: p2.get(k, pri0[k]) for k in s['order']}
                    asg, _ = replay(s, nb, av0, segment_order(s, pr), pr)
                    if goal_ok(s, asg, tgt, spill):
                        moved = sum(1 for k in s['order'] if pr[k] != pri0[k])
                        good.append((moved, ed, pr))
        good.sort(key=lambda g: (g[0], g[1][0] != 'ref'))
        def edtext(ed):
            if ed[0] == 'pair':
                a1, w1 = edtext(ed[1])
                a2, w2 = edtext(ed[2])
                return 'PAIR (%s) + (%s)' % (a1, a2), '%s / %s' % (w1, w2)
            bi = ed[2] if ed[0] in ('ref', 'copy') else ed[1]
            b, d, w, N = blocks[bi]
            lns = sorted({base + x['line'] - 1 for kk in rnd['refs'] for x in rnd['refs'][kk] if x['bi'] == bi})
            where = '%s:%s' % (os.path.basename(unit), '%d-%d' % (lns[0], lns[-1]) if lns else '?')
            if ed[0] == 'copy':
                return ('COPY-AFTER-USE: %s keeps one reference in blk %d(d%d, N_b %d -> %d), the others move to a new '
                        'temporary assigned to it after its uses' % (nodes[ed[1]].desc, b, d, N, N + 1)), where
            if ed[0] == 'ref':
                n = nodes[ed[1]]
                return '%s one %s reference of %s (cost %d) in blk %d(d%d, N_b %d)' % (
                    'ADD' if ed[3] > 0 else 'DROP', 'more' if ed[3] > 0 else '', n.desc, abs(ed[3]), b, d, N), where
            return '%s one distinct value in blk %d(d%d, N_b %d -> %d)' % (
                'ADD' if ed[2] > 0 else 'DROP', b, d, N, N + ed[2]), where
        for i, (moved, ed, pr) in enumerate(good[:12]):
            what, where = edtext(ed)
            ch = ', '.join('%s %d->%d' % (nodes[k].desc, pri0[k], pr[k]) for k in s['order'] if pr[k] != pri0[k])
            txt = 'E%d: %s at %s; predicted %s; moves %d range(s): %s' % (
                i + 1, what, where, 'ORIGINAL assignment', moved, ch[:160])
            P(txt)
            for e1 in (ed[1:] if ed[0] == 'pair' else [ed]):
                if e1[0] == 'copy':
                    P('     form [M, pri2 0x4bb210]: int t = <expr>; <uses of t>; v = t; (the copy AFTER the uses; a copy '
                      'before them is coalesced back) => v -(refs-1) x 2 x N_b x w, N_b +1')
                    continue
                for f in forms_for(e1[0], 1 if (e1[3] if e1[0] == 'ref' else e1[2]) > 0 else -1,
                                   nodes[e1[1]].desc if e1[0] == 'ref' else ''):
                    P('     form [M, catalogue]: ' + f)
            res['edits'].append(dict(id='E%d' % (i + 1), ed=ed, text=txt, round=s['r'],
                                     moves=[(nodes[k].desc, pr[k] - pri0[k]) for k in s['order'] if pr[k] != pri0[k]]))
        if not good:
            P('EDITS: no single reference / value edit in this round gives the target (needs a larger change)')
    if not quiet:
        print('\n'.join(out))
    res['out'] = out
    return res


# ---------------------------------------------------------------- try mode -----------------------------------------
def try_variants(unit, addr, spec, base_res):
    ns = {}
    exec(open(spec, encoding='latin-1').read(), ns)
    expect = ns.get('EXPECT', {})
    names = [n for n in ns['VARIANTS'] if n != 'CHAIN']
    rows = []
    sc = subprocess.run([sys.executable, os.path.join(HERE, 'fscore.py'), hex(addr), '--variant', spec, '--names'] +
                        names, capture_output=True, text=True, cwd=ROOT).stdout.strip().splitlines()
    fs = {}
    for l in sc:
        m = re.match(r'(\S+)\s+0x[0-9a-f]+\s+([\d.]+%)', l)
        if m:
            fs[m.group(1)] = m.group(2)
    print('## base fscore %s' % fs.get('base', '?'))
    r0 = base_res.get('round_pri', [])
    for name in names:
        print('## variant %s (expected edit: %s)' % (name, expect.get(name, '-')))
        pred = next((e for e in base_res.get('edits', []) if e['id'] == expect.get(name)), None)
        print('   predicted: ' + (pred['text'] if pred else 'no prediction (no matching edit id)'))
        try:
            r = analyse(unit, addr, variant=(spec, name), quiet=True)
        except SystemExit as e:
            print('   compile failed: %s' % str(e)[:200])
            continue
        r1 = r.get('round_pri', [])
        for i in range(min(len(r0), len(r1), 2)):           # measured priority change, matched by range description
            a = Counter(d for d, p, g in r0[i])
            ch = []
            for (d0, p0, g0), (d1, p1, g1) in zip(r0[i], r1[i]):
                if d0 == d1 and (p0 != p1 or g0 != g1):
                    ch.append('%s %d->%d %s->%s' % (d0, p0, p1, g0, g1))
            if [d for d, p, g in r0[i]] != [d for d, p, g in r1[i]]:
                ch.append('pop order changed: %s' % ' '.join('%s/%d/%s' % x for x in r1[i])[:200])
            print('   measured round %d: %s' % (i + 1, '; '.join(ch) or 'no priority / register change'))
        print('   actual verdict: %s %s' % (r['verdict'], ('; '.join(r['needed'])) or ''))
        realised = None
        if pred and pred['round'] < len(r0) and pred['round'] < len(r1):
            i = pred['round']
            d0 = defaultdict(list)
            for d, p, g in r0[i]:
                d0[d].append(p)
            d1 = defaultdict(list)
            for d, p, g in r1[i]:
                d1[d].append(p)
            want = Counter(pred['moves'])
            got = Counter()
            for d in d0:
                for p0, p1 in zip(d0[d], d1.get(d, [])):
                    if p1 != p0:
                        got[(d, p1 - p0)] += 1
            realised = got == want
            print('   edit realised: %s (wanted %s; measured %s)' % (
                'YES' if realised else 'NO', ' '.join('%s%+d' % m for m in want) or '-',
                ' '.join('%s%+d' % m for m in got) or 'no change'))
        # a prediction is tested only when the edit was realised: then the model says ORIGINAL assignment
        hit = None if not realised else r['verdict'] in ('NO-CHANGE', 'LOCAL')
        print('   fscore: %s (base %s); prediction %s' % (fs.get(name, '?'), fs.get('base', '?'),
                                                         'untested (edit not realised)' if hit is None else
                                                         'HIT' if hit else 'MISS'))
        rows.append((name, expect.get(name), pred is not None, r['verdict'], fs.get(name, '?'), hit))
    return rows


# ---------------------------------------------------------------- calibration / batch ------------------------------
def scores():
    d = json.load(open(os.path.join(builddir.default(), 'reccmp.json')))
    return {int(x['address'], 16): x.get('matching', 0) for x in d['data']}


def calibrate(nwant, out=None):
    sc = scores()
    byunit = defaultdict(list)
    for dp, _, fs in os.walk(os.path.join(ROOT, 'src')):
        for f in fs:
            if not f.endswith('.cpp') or f.startswith('_'):
                continue
            p = os.path.join(dp, f)
            for m in re.finditer(r'//\s*FUNCTION:\s*LEGORACERS2\s+(0x[0-9a-f]+)', open(p, encoding='latin-1').read(), re.I):
                a = int(m.group(1), 16)
                if sc.get(a, 0) >= 1.0:
                    byunit[p].append(a)
    units = sorted(byunit, key=lambda u: -len(byunit[u]))
    rows = []
    for u in units:
        if len([r for r in rows if r[3]]) >= nwant:
            break
        try:
            tmp = compile_unit(u, tag='cal')
        except SystemExit:
            continue
        for a in byunit[u]:
            try:
                filt = fn_match(u, a)[0]
                log = parse_log(tmp, filt)
            except SystemExit:
                continue
            segs = build_rounds(log)
            near = False
            gap = None
            for s in segs:
                nb = neighbours(s)
                cal = [k for k in s['order'] if s['nodes'][k].reg in (4, 6, 7, 8)]
                for i, k in enumerate(cal):
                    for j in cal[i + 1:]:
                        if j in nb[k]:
                            g = abs(s['nodes'][k].pri - s['nodes'][j].pri)
                            gap = g if gap is None else min(gap, g)
            near = gap is not None and gap <= 2
            if not near:
                continue
            r = analyse(u, a, tmp=tmp, quiet=True)
            rows.append((a, os.path.relpath(u, ROOT), gap, True, r['verdict'], r.get('model_ok'), r.get('diffpairs')))
            rb = [x for x in r.get('rounds_bad', []) if x]
            print('0x%x %-28s gap %d -> %s; replay %d/%d rounds exact%s' % (
                a, os.path.relpath(u, ROOT), gap, r['verdict'], r.get('rounds', 0) - len(rb), r.get('rounds', 0),
                (' (bad: %s)' % ' '.join(rb)) if rb else ''), flush=True)
            rows[-1] = rows[-1] + (len(rb),)
            if len(rows) >= nwant:
                break
        shutil.rmtree(tmp, ignore_errors=True)
    ok = sum(1 for r in rows if r[4] == 'NO-CHANGE')
    print('CALIBRATION: %d/%d matched near-tie functions get "no change needed"' % (ok, len(rows)))
    print('  verdicts: ' + ', '.join('%s %d' % x for x in Counter(r[4] for r in rows).items()))
    print('  replay exact in every round: %d/%d functions' % (sum(1 for r in rows if len(r) > 7 and not r[7]), len(rows)))
    return rows


def batch(path, out=None):
    rows = []
    addrs = []
    for l in open(path, encoding='latin-1'):
        m = re.match(r'\s*\|?\s*(0x[0-9a-f]+)', l, re.I)
        if m:
            addrs.append(int(m.group(1), 16))
    for a in addrs:
        u = unit_of(a)
        if not u:
            print('0x%x: no unit' % a)
            continue
        try:
            r = analyse(u, a, quiet=True)
        except SystemExit as e:
            print('0x%x: failed %s' % (a, str(e)[:100]))
            continue
        if out:
            os.makedirs(out + '.d', exist_ok=True)
            open(os.path.join(out + '.d', '0x%x.txt' % a), 'w').write('\n'.join(r.get('out', [])) + '\n')
        line = '| 0x%x | %s | %s | %s | %s |' % (a, os.path.basename(u), r['verdict'], '; '.join(r['needed'])[:200] or '-',
                                                 '; '.join(e['text'][:150] for e in r['edits'][:2]) or '-')
        if r.get('mc'):
            line += ' MINCAUSE %s | classes %s |' % (r['mc'][:160], ','.join(r.get('mc_all', [])))
        print(line, flush=True)
        rows.append(line)
    if out:
        open(out, 'w').write('\n'.join(rows) + '\n')
    return rows


def fn_names(tmp):
    """function names in compile order from the log (FN_START lines)"""
    out = []
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) >= 2 and head[0] == 'BP' and int(head[1], 16) == tp.FN_START and len(parts) > 1:
            nm = tp.dstr(tp.words(parts[1].partition(':')[2]))
            if nm and nm not in out:
                out.append(nm)
    return out


def check_fn(tmp, name, verbose=False):
    """gcol1: model == compiler for every round of one function. Checks, per pick: the list order of the ranges
    (re)inserted in the round, the committed register, the whole score array and the available set of every
    neighbour with benefit > 0 (logged inside FUN_10732f7c). -> dict(rounds, picks, bad: list of strings)"""
    log = parse_log(tmp, re.compile('^' + re.escape(name) + '$'))
    segs = build_rounds(log)
    st = dict(rounds=0, picks=0, bad=[])
    for sg in segs:
        if not sg['order']:
            continue
        st['rounds'] += 1
        c = check_round(sg)
        sg.pop('avbad', None)
        replay(sg, c['nb'], c['av0'], sg['order'], collect='av')
        st['picks'] += sum(1 for k in sg['order'] if sg['nodes'][k].pick)
        why = []
        if not c['order_ok']:
            why.append('order')
        if c['bad']:
            why.append('commit x%d' % len(c['bad']))
        if c['sbad']:
            why.append('score x%d' % len(c['sbad']))
        if sg.get('avbad'):
            why.append('nbavail x%d' % len(sg['avbad']))
        if sg.get('inferred'):
            why.append('inferred x%d' % len(sg['inferred']))
        if why:
            st['bad'].append('round %d: %s' % (sg['r'] + 1, ', '.join(why)))
            if verbose:
                nodes = allnodes(sg)
                for k, j, mav, lav in sg.get('avbad', []):
                    st['bad'].append('  pick %s %s: nb %s %s model %s logged %s' % (
                        k, sg['nodes'][k].desc, j, nodes[j].desc if j in nodes else '?',
                        sorted(REG.get(r, r) for r in mav) if mav is not None else None,
                        sorted(REG.get(r, r) for r in lav) if lav is not None else None))
                for k in c['sbad']:
                    n = sg['nodes'][k]
                    st['bad'].append('  score %s %s logged %s' % (k, n.desc, [n.score[r] for r in TABLE]))
    return st


def selftest(units, verbose=False):
    """gcol1: one logged compile per unit, every function replayed (see check_fn). Prints one line per unit and the
    functions that mismatch."""
    tot = Counter()
    for u in units:
        unit = tp.resolve_unit(u)[0]
        tmp = compile_unit(unit, tag='st')
        try:
            names = fn_names(tmp)
            ok = n = rounds = picks = 0
            badl = []
            for nm in names:
                try:
                    st = check_fn(tmp, nm, verbose)
                except Exception as ex:                 # noqa: BLE001
                    badl.append('%s: EXC %s' % (nm, ex))
                    continue
                if not st['rounds']:
                    continue
                n += 1
                rounds += st['rounds']
                picks += st['picks']
                if st['bad']:
                    badl.append('%s: %s' % (nm, '; '.join(st['bad'])))
                else:
                    ok += 1
            print('== %s: %d/%d functions exact, %d rounds, %d picks' % (os.path.basename(unit), ok, n, rounds, picks))
            for b in badl:
                print('   MISMATCH ' + b)
            tot.update(dict(fn=n, ok=ok, rounds=rounds, picks=picks))
        finally:
            if not os.environ.get('REGWHATIF_KEEP'):
                shutil.rmtree(tmp, ignore_errors=True)
    print('== total: %d/%d functions exact, %d rounds, %d picks' % (tot['ok'], tot['fn'], tot['rounds'], tot['picks']))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?')
    ap.add_argument('--fn')
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'))
    ap.add_argument('--try', dest='tryspec')
    ap.add_argument('--calibrate', nargs='?', const=30, type=int)
    ap.add_argument('--batch')
    ap.add_argument('--out')
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--poke', action='append', default=[], metavar='HIT:REG+OFF=HEX',
                    help='op32 chained force: write an operand rank key at comparator hit HIT before the model runs '
                         '(tools/tiepredict.py --poke syntax; numbers from tiepredict --all log), so the TARGET / '
                         'NEEDED / MINCAUSE analysis is of the operand-order-forced compile')
    ap.add_argument('--target', help='pri2: override target registers, DESC[/PRI]=REG,... (REG mem / - = no register)')
    ap.add_argument('--old-votes', action='store_true', help='tfix1: pre-tfix1 target votes (line vote, old hyp rule)')
    ap.add_argument('--no-pairs', action='store_true', help='pri2: skip the two-edit search')
    ap.add_argument('--blk', action='append', type=int, default=[],
                    help='list every counted reference (all ranges) in this block; repeatable')
    ap.add_argument('--whatif', nargs='+', metavar='SPEC',
                    help="rap2: replay the round with edits, SPEC = DESC:EDIT[;EDIT], EDIT pri=N|pri+N|pri-N|-eax,ecx|"
                         "+eax|pref:ebx+N|ben=N|tie=HEX (e.g. 'k3#327:pri=32' 'k4#2ec:-eax,ecx')")
    ap.add_argument('--no-mincause', action='store_true', help='mcn1: skip the minimal non-priority what-if search')
    ap.add_argument('--round', type=int, help='rap2: analyse this colouring round (1-based) instead of the first bad one')
    ap.add_argument('--selftest', nargs='+', metavar='UNIT', help='gcol1: model == compiler on every function')
    ap.add_argument('--events', type=int, default=3, help='gcol2: source-event report for the first N mismatching picks')
    a = ap.parse_args()
    if a.poke:
        os.environ['REGPRIO_POKE'] = ','.join(a.poke)
    EVENTS_MAX[0] = a.events
    if a.selftest:
        selftest(a.selftest, a.v)
        return
    WHATIF.extend(a.whatif or [])
    ROUND_SEL[0] = a.round
    MINCAUSE[0] = not a.no_mincause
    REFS_BLK.update(a.blk)
    for t in (a.target or '').split(','):
        if '=' in t:
            kk, vv = t.split('=')
            TARGET_OVR[kk.strip()] = vv.strip()
    PAIRS[0] = not a.no_pairs
    SEG_OFF[0] = a.old_votes
    if a.calibrate:
        calibrate(a.calibrate)
        return
    if a.batch:
        batch(a.batch, a.out)
        return
    if not a.fn:
        ap.error('--fn required')
    addr = int(a.fn, 16)
    unit = tp.resolve_unit(a.unit)[0] if a.unit else unit_of(addr)
    res = analyse(unit, addr, variant=tuple(a.variant) if a.variant else None, verbose=a.v)
    if a.tryspec:
        try_variants(unit, addr, a.tryspec, res)


if __name__ == '__main__':
    main()
