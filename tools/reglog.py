#!/usr/bin/env python
"""reglog.py - DUMP c2's register allocation for one function: the LOCAL (scratch) pass and the split / spill
events that tools/regprio.py does not show (worker cx4, 2026-11-21).

usage:
  python tools/reglog.py src/unit.cpp --fn 0xADDR|NAME [--variant SPEC.py NAME] [--defs] [--global] [--raw]
  python tools/reglog.py A.cpp --fn NAME --against B.cpp      # first scratch-allocation difference between two files
  python tools/reglog.py --selftest

Compiles the unit with the build's real cl.exe and flags under the tiepredict breakpoint logger (no source change, no
patched compiler; same method as regprio.py / schedlog.py) and prints, for the chosen function:

 1. LOCAL PASS (FUN_107336f4, notes/vc6_register_allocation.md Q1): every instruction in the order the local
    allocator walks it (block-list order = IL order, BEFORE the scheduler) with its source line and, for each
    temporary DEFINED there, the register it received and WHY:
       rr      round robin over {eax, ecx, edx}: took the first free, non-conflicting register at / after the cursor;
               the cursor (shown as `cur=reg` BEFORE the pick) moves to the entry after the one taken
       hint    the temp's hint register was free (copy from a physical register, `lea` base, or a hint left by the
               global pass / an earlier instruction): the cursor does NOT move
       pre     the temp is precoloured (call result eax, shift count ecx, idiv, thiscall ecx): the cursor does NOT move
       other   fallback paths (first free of the full table, steal, spill): return address printed
    `busy=` lists the registers occupied by live temporaries when the pick is made; `skip=` the registers the round
    robin passed over (busy, or conflicting with the temp's range = a precoloured register is used inside it).
    Frees (last use of a temp) are shown as `free reg`.
 2. POST-PASS (FUN_107337ec / FUN_1073a0fd, the load-op split, Q1 (b)): per block, instructions walked BACKWARDS;
    EVERY instruction whose opcode has property 0x400 (add sub and or xor cmp test ...) takes a pick and moves
    cursor2, whether or not it has a memory operand to split; the pick is the first register after cursor2
    (table eax ecx edx esi edi ebx ebp, wrapping, cursor2 itself excluded) that is not live and that some operand
    of the function already uses. A memory destination (`and [m],imm`) is split into load / op / store with it.
 3. SPLIT / SPILL events of the global pass: pressure pre-spill (FUN_1078eafe), region split (FUN_10762f4a), spill
    marking (FUN_10743722) with the range they hit.
 4. with --global: the regprio timeline (priority, benefit, tie key, commits) from the SAME compile.

--defs prints only the lines that define a temporary (the scratch SEQUENCE; compare it with the original's listing:
the first temporary whose register differs is the cause, everything after it is rotation).
--against B.cpp aligns the two definition sequences (by opcode + path) and prints the first difference.

Selftest: (1) every logged local-pass choice must equal the register of that same instruction record when the
scheduler later issues it (schedlog's PICK breakpoint; the instruction records are the same objects), over whole
units; (2) a replay of the round-robin rule from the logged busy / conflict state must reproduce every `rr` pick.
"""
import argparse
import os
import shutil
import sys
import lr2paths

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tiepredict as tp      # noqa: E402
import regprio as rp         # noqa: E402
import schedlog as sl        # noqa: E402

LOCAL = 0x107336f4       # local pass entry (ecx = function record)
INSTR = 0x107384c2       # per instruction: uses pass entry (ecx = instruction record)
FREE = 0x107384fc        # a temp's register is released at its last use (eax = register number)
PRECOL = 0x10738593      # a precoloured temp definition (eax = register number, edx = temp symbol)
DEF = 0x107385b4         # call FUN_1073c97c (esi = definition operand, edi = instruction)
ASSIGN = 0x1073cc74      # FUN_1073cc74(ecx = register number, edx = temp symbol); [esp] = which path called it
RET_RR = 0x1073ca49
RET_HINT = 0x1073caf8
POST1 = 0x10733a7c       # after FUN_1073a0fd in the load-op post-pass (eax = register or 0)
POST2 = 0x10733b52       # second call (byte-register retry) for the same instruction
POSTBLK = 0x1073386a     # post-pass: cursor2 reset at the start of each block
PRESPILL = 0x1078eafe    # pressure pre-spill
SPLIT = 0x10762f4a       # region split of a range that found no register (ecx = range)
SPILLMARK = 0x10743722   # spill marking over the range's blocks (ecx = range)
CURSOR = 0x1079d710      # round-robin cursor (pointer into the table at 0x107adff4)
TABLE = 0x107adff4       # {eax, ecx, edx, esi, edi, ebx, ebp, 0}
REGOF = 0x1079d6ec       # reg_of[0..8]: temp symbol occupying each register
CURSOR2 = 0x107ac2dc
REGN = sl.REGN
SCR = (1, 2, 3)

OPSPEC = [('s', '[ecx+0x18]'), ('s', '[[ecx+0x18]+0]'), ('s', '[[[ecx+0x18]+0]+0]'),
          ('d', '[ecx+0x1c]'), ('d', '[[ecx+0x1c]+0]')]


def operand_spec(base='ecx'):
    out = []
    for _, o in OPSPEC:
        o = o.replace('ecx', base)
        out += ['%s+0:13' % o, '[%s+0x18]+0x1c:1' % o, '[[%s+0x28]+0x18]+0x1c:1' % o, '[[%s+0x2c]+0x18]+0x1c:1' % o,
                '[%s+0x14]+0x1c:1' % o, '[%s+0x14]+4:1' % o]
    return ' '.join(out)


def _one(x):
    return x[0] if x else 0


def rn(n):
    return REGN.get(n, 'r%d' % n)


def decode(ds):
    """operand dumps of an INSTR line -> (srcs, dsts) as text; temporaries print as t<id>."""
    srcs, dsts = [], []
    for k, (sd, _) in enumerate(OPSPEC):
        d = ds[k * 6:k * 6 + 6]
        if len(d) < 6 or len(d[0]) < 13 or d[0][1] == 0:
            continue
        w = d[0]
        kind = w[2] & 0xff
        if kind == 1:
            r = _one(d[1])
            sk = _one(d[5]) & 0xff
            if sk == 3:
                t = 't%d' % _one(d[4]) + (('=' + rn(r)) if 0 < r < 9 else '')
            elif 0 < r < 9:
                t = rn(r)
            else:
                t = 'v%d' % _one(d[4])
        elif kind in (5, 6):
            b, i = (_one(d[2]) if w[10] else 0), (_one(d[3]) if w[11] else 0)
            disp = w[9] - (1 << 32) if w[9] & 0x80000000 else w[9]
            t = '[%s%s]' % ('+'.join((rn(r) if 0 < r < 9 else 'T') for r in (b, i) if r or 1)[:0] or
                            '+'.join((rn(r) if 0 < r < 9 else '?') for r, on in ((b, w[10]), (i, w[11])) if on),
                            ('%+d' % disp) if disp else '')
        elif kind == 2:
            off = w[6] & 0xffff
            t = '[sym%d%s]' % (_one(d[4]), ('%+d' % off) if off else '')
        elif kind == 7:
            t = '%d' % (w[6] - (1 << 32) if w[6] & 0x80000000 else w[6])
        else:
            t = 'k%x' % kind
        (srcs if sd == 's' else dsts).append(t)
    return srcs, dsts


CONFSET = 0x1079d6c8     # conflict[reg]: sparse bitset (node = base, next, bits) of temp ids that may not take reg
CONF_NODES = 28


def conflict_spec():
    """dump the first CONF_NODES nodes of conflict[eax], [ecx], [edx] (rcur2: exact conflicts for regpredict)."""
    out = []
    for r in SCR:
        node = '[[abs+0x%x]+0]' % (CONFSET + 4 * r)
        for _ in range(CONF_NODES):
            out.append('%s+0:3' % node)
            node = '[%s+4]' % node
    return ' '.join(out) + ' [esi+0x18]+0x1c:1'


def conflict_of(ds, temp):
    """-> set of scratch register numbers whose conflict set holds temp id `temp` (None if the dump is absent)."""
    if len(ds) < 6 + 3 * CONF_NODES:
        return None
    out = set()
    for k, r in enumerate(SCR):
        for n in range(CONF_NODES):
            w = ds[5 + k * CONF_NODES + n]
            if len(w) < 3:
                break
            if w[0] == (temp & ~31) and (w[2] >> (temp & 31)) & 1:
                out.add(r)
            if not w[1]:
                break
        else:
            out.add(-r)        # list longer than the dump: unknown beyond
    return out


def bp_lines():
    return ';'.join([
        '%x' % LOCAL,
        '%x ecx+0:8 %s' % (INSTR, operand_spec()),
        '%x ebx+0x1c:1' % FREE,
        '%x edx+0x1c:1' % PRECOL,
        '%x [esi+0x14]+0x1c:1 [[esi+0x14]+0x2c]+0x1c:1 abs+0x%x:1 abs+0x%x:9 edi+0:2 %s' % (DEF, CURSOR, REGOF,
                                                                                             conflict_spec()),
        '%x edx+0x1c:1 esp+0:1' % ASSIGN,
        '%x' % POSTBLK,
        '%x abs+0x%x:1 ebp+0:8 %s' % (POST1, CURSOR2, operand_spec('ebp')),
        '%x abs+0x%x:1' % (POST2, CURSOR2),
        '%x ecx+0:17 [ecx+0]+0:8 esp+0:4' % PRESPILL,
        '%x ecx+0:17 [ecx+0]+0:8 [ecx+0x28]+0x6c:1 [ecx+0x30]+0x6c:1' % SPLIT,
        '%x ecx+0:17 [ecx+0]+0:8 [ecx+0x28]+0x6c:1 [ecx+0x30]+0x6c:1' % SPILLMARK,
        # the scheduler's view of the same instruction records (selftest cross-check)
        '%x [ecx+0x1c]+0:2 [[ecx+0x1c]+0x1c]+0:3 [[[ecx+0x1c]+0x1c]+0x18]+0x1c:1 [[[ecx+0x1c]+0x1c]+0x14]+0x1c:1 '
        'ecx+0x1c:1' % sl.PICK,
    ])


def compile_unit(unit, variant=None):
    old = os.environ.get('REGPRIO_BP')
    os.environ['REGPRIO_BP'] = (old + ';' if old else '') + bp_lines()
    try:
        return rp.compile_unit(unit, variant)
    finally:
        if old is None:
            del os.environ['REGPRIO_BP']
        else:
            os.environ['REGPRIO_BP'] = old


def range_text(ds):
    r = ds[0] if ds else []
    s = ds[1] if len(ds) > 1 else []
    if len(r) < 17:
        return '?'
    kind = (s[1] & 0xff) if len(s) > 1 else 0
    sid = s[7] if len(s) > 7 else 0
    blk = ''
    if len(ds) > 3 and ds[2] and ds[3]:
        blk = ' blk %d..%d' % (ds[2][0] & 0xffff, ds[3][0] & 0xffff)
    return 'range id %d (%s#%x) pri %d ben %d refs %d key %x%s' % (
        r[7], 'const' if kind == 0x0d else 'k%d' % kind, sid, rp.s32(r[3]), rp.s32(r[15]), r[9], r[16], blk)


def parse(tmp, filt):
    """-> list of functions: dict(name, events=[...]); events in log order."""
    fns = []
    cur = None
    name = '?'
    pend = None          # the DEF waiting for its ASSIGN
    line = 0
    inlocal = False
    for raw in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        parts = raw.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if addr == tp.FN_START:
            name = tp.dstr(ds[0]) if ds else '?'
            cur = None
            inlocal = False
            continue
        if filt:
            nm, cls = filt
            if nm not in name or (cls and cls not in name):
                continue
        if cur is None or cur['name'] != name:
            cur = dict(name=name, events=[], sched={})
            fns.append(cur)
            line = 0
        regs = dict(x.split('=') for x in head[3:] if '=' in x)
        ev = cur['events']
        if addr == LOCAL:
            inlocal = True
            ev.append(dict(t='local'))
        elif addr == INSTR and inlocal:
            ins = ds[0] if ds and len(ds[0]) >= 8 else [0] * 8
            if ins[4] & 0xffff:
                line = ins[4] & 0xffff
            srcs, dsts = decode(ds[1:])
            ev.append(dict(t='ins', ptr=int(regs['ecx'], 16), op=ins[1], line=line, srcs=srcs, dsts=dsts, defs=[],
                           frees=[]))
        elif addr == FREE and inlocal:
            if ev and ev[-1]['t'] == 'ins':
                ev[-1]['frees'].append(int(regs['eax'], 16))
        elif addr == PRECOL and inlocal:
            if ev and ev[-1]['t'] == 'ins':
                ev[-1]['defs'].append(dict(temp=_one(ds[0]), reg=int(regs['eax'], 16), path='pre', cur=None,
                                           busy=[], hint=0))
        elif addr == DEF and inlocal:
            regof = ds[3] if len(ds) > 3 else []
            c = _one(ds[2])
            pend = dict(temp=_one(ds[0]), hint=_one(ds[1]), cur=(c - TABLE) // 4 if c else 0,
                        busy=[r for r in range(1, 9) if r < len(regof) and regof[r]], instr=int(regs['edi'], 16),
                        conf=conflict_of(ds, _one(ds[-1]) if len(ds) >= 6 + 3 * CONF_NODES else 0))
        elif addr == ASSIGN and inlocal and pend is not None:
            ret = _one(ds[1])
            reg = int(regs['ecx'], 16)
            pend['reg'] = reg
            pend['path'] = 'rr' if ret == RET_RR else 'hint' if ret == RET_HINT else 'other@%x' % ret
            for e in reversed(ev):
                if e['t'] == 'ins':
                    e['defs'].append(pend)
                    break
            pend = None
        elif addr == POSTBLK:
            ev.append(dict(t='postblk'))
        elif addr == POST1:
            ins = ds[1] if len(ds) > 1 and len(ds[1]) >= 8 else [0] * 8
            srcs, dsts = decode(ds[2:])
            ev.append(dict(t='post', reg=int(regs['eax'], 16), cur2=_one(ds[0]), op=ins[1], line=ins[4] & 0xffff,
                           srcs=srcs, dsts=dsts, split=any(x.startswith('[') for x in srcs + dsts)))
        elif addr == POST2:
            ev.append(dict(t='post2', reg=int(regs['eax'], 16), cur2=_one(ds[0])))
        elif addr == PRESPILL:
            ev.append(dict(t='prespill', text=range_text(ds)))
        elif addr == SPLIT:
            ev.append(dict(t='split', text=range_text(ds)))
        elif addr == SPILLMARK:
            ev.append(dict(t='spillmark', text=range_text(ds)))
        elif addr == sl.PICK:
            # instruction record -> register of its first destination operand at scheduling time
            if len(ds) >= 5 and ds[4]:
                opnd = ds[1]
                if len(opnd) >= 3 and (opnd[2] & 0xff) == 1:
                    cur['sched'][ds[4][0]] = (_one(ds[2]), _one(ds[3]))
    if filt and len(fns) > 1:
        # the filter above is a substring test (`CreateMenu` also selects `CreateMenuItems`, and callers take
        # fns[0]): keep the exactly named function(s) when there is one (rr1; localwhy / localwhatif / ildec /
        # decdist reported "3 local temps, NOT-LOCAL" for 0x41dec0 CreateMenu because of this)
        exact = [f for f in fns if tp.fn_match(tuple(filt), f['name']) or f['name'] == filt[0]]
        if exact:
            fns = exact
    return fns


TBL = [1, 2, 3, 7, 8, 4, 6]     # 0x107adff4 under /O2 (read from the logs: cursor index -> register)


def rr_order(curidx):
    """registers the round robin tries, in order, from a cursor index (0..2)."""
    return [TBL[(curidx + k) % 3] for k in range(3)]


def ins_text(e):
    return '%s %s <- %s' % (sl.OPN.get(e['op'], 'op%x' % e['op']), ', '.join(e['dsts']), ', '.join(e['srcs']))


def def_text(d):
    if d['path'] == 'pre':
        return 't%d := %s pre' % (d['temp'], rn(d['reg']))
    t = 't%d := %s %s' % (d['temp'], rn(d['reg']), d['path'])
    if d['path'] == 'rr':
        order = rr_order(d['cur'])
        skipped = order[:order.index(d['reg'])] if d['reg'] in order else order
        t += ' cur=%s' % rn(TBL[d['cur']] if d['cur'] < len(TBL) else 0)
        if skipped:
            t += ' skip=' + ','.join('%s(%s)' % (rn(r), 'busy' if r in d['busy'] else 'conflict') for r in skipped)
    elif d['hint']:
        t += ' hint=%s' % rn(d['hint'])
    if d['busy']:
        t += ' busy=' + ','.join(rn(r) for r in d['busy'])
    if d.get('conf'):
        t += ' conf=' + ','.join(rn(r) if r > 0 else rn(-r) + '?' for r in sorted(d['conf'], key=abs))
    return t


def def_seq(fn):
    """the scratch SEQUENCE: (line, opcode, temp, reg, path) per temporary definition."""
    out = []
    for e in fn['events']:
        if e['t'] == 'ins':
            for d in e['defs']:
                out.append((e['line'], e['op'], d['temp'], d['reg'], d['path'].split('@')[0], e, d))
    return out


def report(fn, a):
    print('# %s' % fn['name'])
    n = 0
    for e in fn['events']:
        if e['t'] == 'local':
            print('== local pass (IL order; cursor starts at eax) ==')
        elif e['t'] == 'ins':
            if a.defs and not e['defs']:
                continue
            extra = ['   ' + def_text(d) for d in e['defs']]
            if e['frees'] and not a.defs:
                extra.append('   free ' + ','.join(rn(r) for r in e['frees']))
            print('  L%-4d %-44s%s' % (e['line'], ins_text(e)[:44], ';'.join(extra)))
            n += len(e['defs'])
        elif e['t'] == 'postblk':
            if not a.defs:
                print('  -- post-pass block (instructions walked BACKWARDS; cursor2 reset) --')
        elif e['t'] == 'post':
            if not a.defs:
                print('  post  %-44s   %s %s' % (ins_text(e)[:44], rn(e['reg']) if e['reg'] else 'none',
                                                 'SPLIT candidate (memory operand)' if e['split'] else '(advances cursor2 only)'))
        elif e['t'] == 'post2':
            if not a.defs:
                print('  post  (byte retry) -> %s' % (rn(e['reg']) if e['reg'] else 'none'))
        else:
            print('  %s: %s' % (e['t'].upper(), e['text']))
    seq = def_seq(fn)
    rr = [s for s in seq if s[4] == 'rr']
    print('# %d temporaries: %d round-robin, %d hinted, %d precoloured, %d other' % (
        len(seq), len(rr), sum(1 for s in seq if s[4] == 'hint'), sum(1 for s in seq if s[4] == 'pre'),
        sum(1 for s in seq if s[4] == 'other')))


def against(fa, fb):
    sa, sb = def_seq(fa), def_seq(fb)
    k = 0
    while k < len(sa) and k < len(sb) and (sa[k][1], sa[k][3], sa[k][4]) == (sb[k][1], sb[k][3], sb[k][4]):
        k += 1
    if k == len(sa) == len(sb):
        print('scratch sequences identical (%d temporaries)' % k)
        return
    print('first scratch difference at temporary #%d of %d / %d:' % (k, len(sa), len(sb)))
    for tag, s in (('A', sa), ('B', sb)):
        for j in range(max(0, k - 2), min(len(s), k + 3)):
            print('  %s%s #%-3d L%-4d %-40s %s' % (tag, '>' if j == k else ' ', j, s[j][0], ins_text(s[j][5])[:40],
                                                  def_text(s[j][6])))


def measure(unit, fn, variant=None, keep=False):
    tmp = compile_unit(unit, variant)
    filt = tp.fn_filter(os.path.abspath(unit), fn) if fn else None
    fns = parse(tmp, filt)
    glob = rp.parse(tmp, filt, False) if (filt and keep) else None
    if not os.environ.get('REGLOG_KEEP'):
        shutil.rmtree(tmp, ignore_errors=True)
    else:
        print('# kept ' + tmp)
    return fns, glob


def full_reg(n):
    """c2 register numbers: 1..8 dword, 9..16 the word forms, 17..20 al cl dl bl, 21..24 ah ch dh bh."""
    if 9 <= n <= 16:
        return n - 8
    if 17 <= n <= 20:
        return n - 16
    if 21 <= n <= 24:
        return n - 20
    return n


def check(fns):
    """selftest core -> (defs, defs checked against the scheduler, mismatches, rr picks, rr replay misses)."""
    tot = chk = bad = nrr = rrbad = 0
    for fn in fns:
        for (_, _, temp, reg, path, e, d) in def_seq(fn):
            tot += 1
            s = fn['sched'].get(e['ptr'])
            # same record AND still the same temporary (later passes delete copies and recycle their records)
            if s is not None and len(e['defs']) == 1 and s[1] == temp:
                chk += 1
                if full_reg(s[0]) != reg:
                    bad += 1
                    if bad <= 5:
                        print('  MISMATCH %s L%d %s: logged %s, scheduler sees %s' % (fn['name'][:40], e['line'],
                                                                                      ins_text(e), rn(reg), rn(s[0])))
            if path == 'rr':
                nrr += 1
                order = rr_order(d['cur'])
                # the pick must be in the rotation order and nothing BEFORE it may be both free and (by the log)
                # eligible: registers skipped while free are conflicts, which the replay cannot see - so the
                # replayable statement is: every busy register is skipped
                if reg not in order or reg in d['busy']:
                    rrbad += 1
    return tot, chk, bad, nrr, rrbad


SELFTEST_UNITS = ('hud.cpp', 'waterfall.cpp', 'menuitems.cpp')


def selftest():
    T = [0, 0, 0, 0, 0]
    for u in SELFTEST_UNITS:
        path = lr2paths.srcfile(u)
        if not os.path.exists(path):
            print('selftest: %s missing, skipped' % u)
            continue
        fns, _ = measure(path, None)
        r = check(fns)
        T = [x + y for x, y in zip(T, r)]
        print('selftest %s: %d functions, %d temp definitions, %d checked against the scheduler, %d mismatches; '
              '%d rr picks, %d outside the rotation rule' % (u, len(fns), r[0], r[1], r[2], r[3], r[4]))
    good = T[1] > 0 and T[2] == 0 and T[4] == 0
    print('selftest: %d definitions, %d cross-checked, %d mismatches, %d/%d rr picks consistent: %s' % (
        T[0], T[1], T[2], T[3] - T[4], T[3], 'PASS' if good else 'FAIL'))
    return 0 if good else 1


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?')
    ap.add_argument('--fn')
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'))
    ap.add_argument('--defs', action='store_true', help='only the lines that define a temporary')
    ap.add_argument('--global', dest='glob', action='store_true', help='also the regprio timeline')
    ap.add_argument('--against', metavar='B.cpp')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        sys.exit(selftest())
    if not a.unit or not a.fn:
        ap.error('unit and --fn are required')
    fns, glob = measure(a.unit, a.fn, a.variant, keep=a.glob)
    if not fns:
        sys.exit('function not found in the log')
    if a.against:
        fb, _ = measure(a.against, a.fn)
        if not fb:
            sys.exit('function not found in B')
        against(fns[0], fb[0])
        return
    for fn in fns:
        report(fn, a)
    if a.glob and glob:
        ns = argparse.Namespace(all=True, callee=False, const=[], commits=False, nb=False, who=[], round=1, blk=[])
        try:
            rp.report(glob, ns)
        except Exception as ex:        # regprio's report signature is its own; never fail the local dump on it
            print('# regprio report unavailable: %s' % ex)


if __name__ == '__main__':
    main()
