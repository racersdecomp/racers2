#!/usr/bin/env python
"""slotorder.py - MEASURE and PREDICT VC6 c2's stack-slot assignment for one function (worker cmp10, 2026-11-17).

usage:
  python tools/slotorder.py src/unit.cpp --fn 0xADDR|SUBSTR [--refs] [--interf] [--orig]
                            [--add NAME[@first|@last|@N][=K] ...] [--drop NAME[@first|@last|@N][=K] ...]
                            [--scan NAME,NAME,...]
                            [--variant SPEC.py NAME]
  python tools/slotorder.py src/unit.cpp --all            # one line per function: does the model reproduce the frame?
  python tools/slotorder.py src/unit.cpp --fn 0xADDR --walk      # the reference walk itself: line, opcode, object, use/def
  python tools/slotorder.py src/unit.cpp --fn 0xADDR --phantom   # frame-time references vs the final /FAs listing (fr2)
  python tools/slotorder.py src/unit.cpp --all --phantom         # PH blocks: every function with a phantom / late reference
  python tools/slotorder.py --selftest [real]

Compiles the unit with the build's real cl.exe and flags under the tiepredict breakpoint logger (no source change, no
patched compiler) and reads c2's frame allocator FUN_10733bf8 (notes/vc6_layout.md A, notes/vc6_register_allocation.md
"cmp10 additions"; rules F17-F21):
  1. FUN_10733e75 walks the blocks in order, per instruction the USE operands then the DEF operands, and counts one
     reference per operand that names a stack object (kind 3 temporary, 4 local, 5 parameter): list L sorted by size
     ASCENDING, then reference count DESCENDING; a new object goes to the END of its size class, an object moves forward
     only past same-size entries with a strictly smaller count.
  2. FUN_1074b617 packs L in order into groups: a parameter slot first (object <= the slot, no interference; all undone
     when the locals total >= 0x70), else the NEWEST local group backwards (object <= 2 x group, no interference), else a
     new group. A group's count is the SUM of its members' counts.
  3. locals total > 0x80 (128): the local groups are re-sorted (FUN_10761bf0, quicksort, unstable) by DENSITY
     = count x 1000 / size, descending: small hot groups go to the bottom of the frame whatever their size.
  4. offsets: FPO frame: groups from the last to the first, allocated downward -> group 0 at [esp+0]. ebp frame (inline
     asm, alloca ...): group 0 first = at the top ([ebp-n]).
--phantom (fr2, 2026-12-05): the counts are taken when the frame is packed, BEFORE the last peephole passes, so an
object can rank by references that are not in the final code (PHANTOM) - an __asm instruction (opcode 0x191) defines
every address-taken local in scope once per asm instruction; `fstp m` + `fld m` later becomes one `fst m`; identical
arm stores are cross-jumped; `mov r,m / add / mov m,r` becomes `inc m`. An object that is ONE memory symbol at function
scope counts the SUM of all its uses (vc6_layout.md FR-12): compare per-offset final counts of the original with ours.
The tool prints the measured inputs (L with sizes / counts / names, interference), replays 1-4 in Python and checks the
result against the offsets the compiler chose (`model == compiler`). --add / --drop then replay the model with one
reference more / less on an object (position in the reference walk: first, last or after the N-th reference of the
function; default last) to find the count change that gives the original's order; interference is kept as measured.
--scan lists every single +1 / -1 reference change (on any object) that reorders the named objects, with the order
it gives. --orig prints the original function's stack slots (offsets from the top of the locals, reference counts
from its final code, and our own final-code counts `fin` from build/LEGORacers2.exe) next to our groups for mapping.  --variant applies fscore/tryv-style replacements first (as regprio.py).
Limits: 128 stack objects per function for the interference dump (more: sharing predictions are flagged), the what-if
keeps the measured interference and does not see new temporaries, and --orig counts FINAL code references (tail
duplication / cross-jumping change them; calibrate on ours, which prints both counts).
"""
import argparse
import os
import builddir
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tiepredict as tp      # noqa: E402

B_3BF8 = 0x10733bf8      # packing allocator entry: ecx = function record (+0x34 flags)
B_EA65 = 0x1075ea65      # simple allocator (no /O2 packing): every temporary gets its own slot in first-def order
B_REF = 0x1073c7e4       # one counted reference: ecx = stack object record
B_L = 0x10733fe4         # FUN_10733fbe loop: esi = object record, edi = its index in L
B_INT = 0x10733ccb       # after FUN_1074b107: interference sets DAT_1079f204[i]
B_PACK = 0x1074b617      # ecx = function record, edx = 1 for an FPO frame (0 = ebp frame)
B_PSHARE = 0x1074b7da    # object ebp joins parameter group esi / 0x14
B_JOIN = 0x1074bb50      # object edi joins local group esi / 0x14
B_NEW = 0x1074bc25       # object edi opens group eax / 5
B_UNDO = 0x1074b874      # locals >= 0x70 and something shared a parameter slot: all groups dropped, repacked
B_SORT = 0x1074b8fb      # locals > 0x80: FUN_10761bf0(ecx = first local group, edx = last)
B_SORTED = 0x1074b900
B_OFF_FPO = 0x1074baac   # eax = offset of group ebx / 0x14
B_OFF_EBP = 0x1074b934
NSYM = 128
NCHUNK = 4
NGRP = 96


def s32(x):
    return x - (1 << 32) if x & 0x80000000 else x


def bp_text():
    tab = ' '.join('[abs+0x1079f228]+%d:60' % (k * 240) for k in range(NGRP * 5 // 60))
    it = ['abs+0x1079f20c:1']
    for i in range(NSYM):
        for c in range(NCHUNK):
            it.append('[' * (3 + c) + 'abs+0x1079f204]+%d]+0]' % (4 * i) + '+4]' * c + '+0:3')
    return ('%x [ecx+0x18]+0:24\n' % tp.FN_START +
            '%x ecx+0x34:1\n' % B_3BF8 +
            '%x ecx+0x34:1\n' % B_EA65 +
            '%x ecx+0:1 ebx+0:5 esp+0:1\n' % B_REF +
            '%x esi+0:21 [esi+0]+0:8 [[esi+0]+0x18]+0:8\n' % B_L +
            '%x %s\n' % (B_INT, ' '.join(it)) +
            '%x ecx+0x34:1 abs+0x107ac108:1 abs+0x1079f230:1 abs+0x107ac0f4:1\n' % B_PACK +
            '%x esp+0:1\n' % B_PSHARE + '%x esp+0:1\n' % B_JOIN + '%x esp+0:1\n' % B_NEW + '%x esp+0:1\n' % B_UNDO +
            '%x %s\n' % (B_SORT, tab) + '%x %s\n' % (B_SORTED, tab) +
            '%x esp+0:1\n' % B_OFF_FPO + '%x esp+0:1\n' % B_OFF_EBP)


def compile_unit(unit, variant=None):
    import regprio
    unit = os.path.abspath(unit)
    dbg = tp.build_dbg()
    base = os.path.join(tp.ROOT, 'build', 'slotorder')
    os.makedirs(base, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='so-', dir=base)
    src = regprio.variant_source(unit, variant[0], variant[1]) if variant else unit
    bp = os.path.join(tmp, 'bp.txt')
    open(bp, 'w').write(bp_text())
    log = os.path.join(tmp, 'log.txt')
    env = dict(os.environ)
    env['DBG_OUT'] = log
    vc = os.path.join(tp.SHARED, 'tools', 'msvc600-sp5', 'VC98')
    # Set up the toolchain like tools/env.sh and fscore.cl_env(), so env.sh need not be sourced.
    env['INCLUDE'] = os.path.join(vc, 'Include')
    env['LIB'] = os.path.join(vc, 'Lib')
    env['PATH'] = os.pathsep.join([tp.BIN, os.path.join(os.path.dirname(vc), 'VC', 'Common', 'MSDev98', 'Bin'),
                                   env.get('PATH', '')])
    cmd = [dbg, bp, os.path.join(tp.BIN, 'cl.exe'), '/nologo', '/c'] + tp.flags() + \
        ['/Fo' + os.path.join(tmp, 'u.obj'), '/FAs', '/Fa' + os.path.join(tmp, 'u.asm'), src]
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=900)
    finally:
        if src != unit and os.path.exists(src):
            os.remove(src)
    if not os.path.exists(log) or not os.path.exists(os.path.join(tmp, 'u.obj')):
        sys.exit('compile failed under the logger (kept %s): %s %s %s' % (
            tmp, r.stdout[-2000:], r.stderr[-2000:], tp.log_tail(log)))
    return tmp


def new_fn(name):
    return dict(name=name, path=None, flags=0, refs=[], refins=[], L=[], interf={}, nsym=0, ev=[], off=[], fpo=1, cur0=0,
                bias=0, align=4, sort=None, sorted=None, undo=False)


def parse(tmp, filt=None):
    """-> list of per-function dicts (only functions that reached a frame allocator)."""
    fns = []
    cur = None
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if addr == tp.FN_START:
            cur = new_fn(tp.dstr(ds[0]) if ds else '?')
            fns.append(cur)
            continue
        if cur is None:
            continue
        regs = dict((k, int(v, 16)) for k, v in (x.split('=') for x in head[3:] if '=' in x))
        if addr == B_3BF8:
            cur['path'] = 'pack'
            cur['flags'] = ds[0][0] if ds and ds[0] else 0
        elif addr == B_EA65:
            cur['path'] = 'simple'
            cur['flags'] = ds[0][0] if ds and ds[0] else 0
        elif addr == B_REF:
            cur['refs'].append(regs['ecx'])
            ins = ds[1] if len(ds) > 1 and len(ds[1]) >= 5 else [0] * 5
            ret = ds[2][0] if len(ds) > 2 and ds[2] else 0
            # fr2: the instruction that holds this reference (ebx = instruction record: +4 opcode, +0x10 source line);
            # return address 0x10733edf = USE operand loop, else DEF operand loop of FUN_10733e75
            cur['refins'].append((regs.get('ebx', 0), ins[1] & 0xffff, ins[4] & 0xffff, 'u' if ret == 0x10733edf else 'd'))
        elif addr == B_L and len(ds) >= 3 and len(ds[0]) >= 21:
            rec, fe, nm = ds[0], ds[1], ds[2]
            kind = rec[1] & 0xff
            name = tp.dstr(nm) if rec[0] else ''
            if not name or not all(32 < ord(c) < 127 for c in name):
                name = ''
            if kind == 3 or not name:
                name = ('t#%x' if kind == 3 else 'k%d#%%x' % kind) % rec[7]
            cur['L'].append(dict(rec=regs['esi'], idx=regs['edi'], kind=kind, size=s32(rec[8]), refs=s32(rec[13]),
                                 all=bool((rec[1] >> 16) & 4), name=name, fesize=fe[4] if len(fe) > 4 else 0,
                                 feoff=s32(fe[3]) if len(fe) > 3 else 0))
        elif addr == B_INT and ds and ds[0]:
            cur['nsym'] = n = ds[0][0]
            for i in range(min(n, NSYM)):
                st = set()
                for c in range(NCHUNK):
                    w = ds[1 + i * NCHUNK + c] if 1 + i * NCHUNK + c < len(ds) else []
                    if len(w) >= 3 and w[0] % 32 == 0 and w[0] < 4096:
                        st.update(w[0] + b for b in range(32) if w[2] >> b & 1)
                cur['interf'][i] = st
        elif addr == B_PACK and len(ds) >= 4:
            cur['fpo'] = regs['edx']
            cur['flags'] = ds[0][0]
            cur['cur0'] = s32(ds[1][0])
            cur['bias'] = s32(ds[2][0])
            cur['align'] = ds[3][0] or 4
        elif addr == B_PSHARE:
            cur['ev'].append(('pshare', regs['esi'] // 0x14, regs['ebp']))
        elif addr == B_JOIN:
            cur['ev'].append(('join', regs['esi'] // 0x14, regs['edi']))
        elif addr == B_NEW:
            cur['ev'].append(('new', regs['eax'] // 5, regs['edi']))
        elif addr == B_UNDO:
            cur['undo'] = True
            cur['ev'].append(('undo', 0, 0))
        elif addr in (B_SORT, B_SORTED):
            tab = [w for d in ds for w in d]
            cur['sort' if addr == B_SORT else 'sorted'] = (regs['ecx'], regs['edx'], tab)
        elif addr == B_OFF_FPO:
            cur['off'].append((regs['ebx'] // 0x14, s32(regs['eax'])))
        elif addr == B_OFF_EBP:
            cur['off'].append((regs['ebx'] // 0x14, s32(regs['eax'])))
    out = [f for f in fns if f['path']]
    if filt:
        name, cls = filt
        # frc1: --fn 0x4fce60 (Update) also picked ?UpdateBezier@..; tfx1: constructors / destructors / operators
        exact = [f for f in out if tp.fn_match(filt, f['name'])]
        out = exact or [f for f in out if name in f['name'] and (not cls or cls in f['name'])]
    return out


# ---------------------------------------------------------------------------------------------------------------------
# the model: literal ports of FUN_1073c7e4 (list), FUN_1074b617 / FUN_1074bae6 (packing), FUN_10761bf0 (density sort),
# FUN_10703f31 / FUN_10703f7b (offsets)
def build_list(refseq, size_of):
    """refseq: object keys in reference-walk order -> L order [(key, count)] (FUN_1073c7e4)."""
    L = []          # [key, size, count]
    for k in refseq:
        sz = size_of[k]
        pos = next((i for i, e in enumerate(L) if e[0] == k), None)
        if pos is None:
            i = 0
            while i < len(L) and L[i][1] <= sz:
                i += 1
            L.insert(i, [k, sz, 1])
            continue
        e = L.pop(pos)
        e[2] += 1
        i = pos
        while i > 0 and L[i - 1][1] == sz and L[i - 1][2] < e[2]:
            i -= 1
        L.insert(i, e)
    return [(e[0], e[2]) for e in L]


def alignfn(x, size, al):
    if size == 2:
        if al > 1:
            return (x + 1) & ~1
    elif size == 1:
        return x
    return (x - 1 + al) & ~(al - 1)


def model(objs, interf, fpo=1, flags=0, cur0=0, bias=0, al=4, complete=True):
    """objs: L order list of dict(idx, kind, size, refs, all, fesize, feoff). interf: idx -> set(idx).
    -> dict(groups=[dict(members, size, refs, off, param)], off={idx: offset}, total, sorted, undo, frame)."""
    n = len(objs)
    interf = dict((i, set(s)) for i, s in interf.items())
    for o in objs:
        interf.setdefault(o['idx'], set())
        if o['all']:
            interf[o['idx']] = set(range(n))
    groups = []
    for o in objs:
        if o['kind'] == 5:
            groups.append(dict(members=[o['idx']], interf=set(interf[o['idx']]), size=(o['fesize'] + 3) & ~3, refs=0,
                               off=o['feoff'], param=True))
    nparam = len(groups)
    nshare = 0 if flags & 0x600040 else nparam
    state = dict(total=0, nparam=nparam)

    def clash(g, i):
        return i in g['interf'] or bool(set(g['members']) & interf[i])

    def bae6(o):
        i = o['idx']
        for gi in range(len(groups) - 1, state['nparam'] - 1, -1):
            g = groups[gi]
            if o['size'] <= g['size'] * 2 and not clash(g, i):
                g['members'].append(i)
                g['interf'] |= interf[i]
                g['refs'] += o['refs']
                if g['size'] < o['size']:
                    state['total'] += o['size'] - g['size']
                    g['size'] = o['size']
                return
        groups.append(dict(members=[i], interf=set(interf[i]), size=o['size'], refs=o['refs'], off=None, param=False))
        state['total'] += o['size']

    shared = 0
    for o in objs:
        if o['kind'] == 5:
            continue
        for gi in range(nshare):
            g = groups[gi]
            if o['size'] <= g['size'] and not clash(g, o['idx']):
                g['members'].append(o['idx'])
                g['interf'] |= interf[o['idx']]
                shared += 1
                break
        else:
            bae6(o)
    undo = False
    if fpo and shared > 0 and state['total'] >= 0x70:
        undo = True
        del groups[:]
        state['total'] = 0
        state['nparam'] = nparam = 0
        for o in objs:
            if o['kind'] != 5:
                bae6(o)
    did_sort = False
    if state['total'] > 0x80:
        did_sort = True
        quicksort(groups, nparam, len(groups) - 1)
    off = {}
    size_of = dict((o['idx'], o['size']) for o in objs)
    cur = cur0
    order = range(len(groups) - 1, -1, -1) if fpo else range(len(groups))
    for gi in order:
        g = groups[gi]
        if gi < nparam:
            go = g['off']
        else:
            cur -= g['size']
            cur = -alignfn(-cur, g['size'], al)
            go = cur + (0 if fpo else bias)
            g['off'] = go
        for i in g['members']:
            if g['param'] and i == g['members'][0]:
                continue
            off[i] = go if fpo else -alignfn(-((g['size'] - size_of[i]) + go), size_of[i], al)
    return dict(groups=groups, off=off, total=state['total'], sorted=did_sort, undo=undo, frame=(-cur + 3) & ~3,
                nparam=nparam)


def density(g):
    return (g['refs'] * 1000) // g['size'] if g['size'] else 0


def quicksort(g, lo, hi):
    """FUN_10761bf0: pivot = middle element swapped to the front; descending density; unstable."""
    while lo < hi:
        m = (lo + hi) // 2
        g[lo], g[m] = g[m], g[lo]
        last = lo
        for i in range(lo + 1, hi + 1):
            if density(g[lo]) < density(g[i]):
                last += 1
                g[last], g[i] = g[i], g[last]
        g[lo], g[last] = g[last], g[lo]
        quicksort(g, lo, last - 1)
        lo = last + 1


def measured(f):
    """Replay the logged packing events -> (groups {gi: [idx]}, off {idx: offset}) as the compiler did it."""
    groups = {}
    nparam = 0
    for o in f['L']:
        if o['kind'] == 5:
            groups[nparam] = [o['idx']]
            nparam += 1
    for kind, g, i in f['ev']:
        if kind == 'undo':
            groups = {}
            nparam = 0
        elif kind == 'new':
            groups[g] = [i]
        else:
            groups.setdefault(g, []).append(i)
    return groups, nparam


def check(f):
    """-> (ok, text, m): compare the model with what the compiler logged."""
    objs = f['L']
    bykey = dict((o['rec'], o) for o in objs)
    probs = []
    # 1. the list order from the reference walk
    seq = [r for r in f['refs'] if r in bykey]
    L2 = build_list(seq, dict((o['rec'], o['size']) for o in objs))
    if [k for k, c in L2] != [o['rec'] for o in objs] or [c for k, c in L2] != [o['refs'] for o in objs]:
        probs.append('list order / counts differ from the replayed reference walk')
    complete = f['nsym'] <= NSYM
    m = model(objs, f['interf'], f['fpo'], f['flags'], f['cur0'], f['bias'], f['align'])
    mg, nparam = measured(f)
    # 2. group membership before the sort (compare as sets of member sets)
    want = sorted(sorted(v) for g, v in mg.items() if g >= nparam or len(v) > 1)
    got = sorted(sorted(g['members']) for gi, g in enumerate(m['groups']) if not g['param'] or len(g['members']) > 1)
    if want != got:
        probs.append('group membership differs' + ('' if complete else ' (more than %d objects: interference '
                                                   'dump incomplete)' % NSYM))
    if bool(f['sort']) != m['sorted'] or f['undo'] != m['undo']:
        probs.append('sort / undo decision differs (compiler sort=%s undo=%s)' % (bool(f['sort']), f['undo']))
    # 3. offsets: the logged (group index after sort, offset) pairs against the model's groups
    for gi, off in f['off']:
        if gi >= len(m['groups']) or m['groups'][gi]['off'] != off + (0 if f['fpo'] else f['bias']):
            probs.append('offset of group %d: compiler %d, model %s' % (
                gi, off, m['groups'][gi]['off'] if gi < len(m['groups']) else 'none'))
            break
    return (not probs, '; '.join(probs), m)


def name_of(f):
    return dict((o['idx'], o) for o in f['L'])


def frame_text(f, m, mark=None):
    by = name_of(f)
    rows = []
    for gi, g in enumerate(m['groups']):
        if g['param'] and len(g['members']) == 1:
            continue
        mem = ', '.join('%s(%d refs, %d B)' % (by[i]['name'], by[i]['refs'], by[i]['size']) for i in g['members'])
        rows.append((g['off'], '  %s%+5d  size %3d  refs %3d  density %5s  %s' % (
            'param ' if g['param'] else ('ebp' if not f['fpo'] else 'top') + '   ', g['off'], g['size'], g['refs'],
            '-' if g['param'] else density(g), mem)))
    rows.sort(key=lambda r: r[0])
    return '\n'.join(r[1] for r in rows)


def report(f, a):
    ok, why, m = check(f)
    print('# %s' % f['name'])
    if f['path'] == 'simple':
        print('#   SIMPLE allocator (FUN_1075ea65: function flag 0x1000 / no /Og): every temporary gets its own slot in '
              'first-definition order, locals keep the front end\'s offsets; no packing, no sorting')
        return ok
    print('#   %s frame, %d stack objects, locals total %d (0x%x) -> %s%s; frame %d (0x%x)' % (
        'FPO (esp)' if f['fpo'] else 'ebp', len(f['L']), m['total'], m['total'],
        'DENSITY-SORTED (total > 0x80)' if m['sorted'] else 'list order (total <= 0x80)',
        ', parameter sharing undone (total >= 0x70)' if m['undo'] else '', m['frame'], m['frame']))
    print('#   model == compiler: %s' % ('YES' if ok else 'NO - ' + why))
    print('#   slots, lowest address first (offsets relative to the top of the locals; params = their own offset):')
    print(frame_text(f, m))
    if a.refs:
        by = dict((o['rec'], o) for o in f['L'])
        seq = [by[r]['name'] for r in f['refs'] if r in by]
        print('#   reference walk (%d): %s' % (len(seq), ' '.join('%d:%s' % (i, n) for i, n in enumerate(seq))))
    if getattr(a, 'walk', False) or getattr(a, 'phantom', False):
        walk_report(f, m, a)
    if a.interf:
        by = name_of(f)
        for o in f['L']:
            print('#   %-14s interferes with: %s' % (o['name'], ' '.join(
                by[i]['name'] for i in sorted(f['interf'].get(o['idx'], ())) if i in by and i != o['idx'])))
    if a.add or a.drop:
        whatif(f, a, m)
    if a.scan:
        scan(f, a.scan.split(','))
    return ok


def whatif(f, a, m0):
    by = dict((o['rec'], o) for o in f['L'])
    seq = [r for r in f['refs'] if r in by]
    names = {}
    for o in f['L']:
        names.setdefault(o['name'], o['rec'])
    for spec, sign in [(s, 1) for s in a.add] + [(s, -1) for s in a.drop]:
        mm = re.match(r'^(.*?)(?:@(first|last|\d+))?(?:=(\d+))?$', spec)
        nm, pos, k = mm.group(1), mm.group(2) or 'last', int(mm.group(3) or 1)
        if nm not in names:
            sys.exit('no stack object named %r (have: %s)' % (nm, ' '.join(sorted(names))))
        rec = names[nm]
        for _ in range(k):
            if sign > 0:
                at = 0 if pos == 'first' else len(seq) if pos == 'last' else int(pos) + 1
                seq.insert(at, rec)
            else:
                idxs = [i for i, r in enumerate(seq) if r == rec]
                if not idxs:
                    break
                del seq[idxs[0] if pos == 'first' else idxs[-1] if pos == 'last' else min(
                    idxs, key=lambda i: abs(i - int(pos)))]
    L2 = build_list(seq, dict((o['rec'], o['size']) for o in f['L']))
    objs = []
    for k, c in L2:
        o = dict(by[k])
        o['refs'] = c
        objs.append(o)
    m = model(objs, f['interf'], f['fpo'], f['flags'], f['cur0'], f['bias'], f['align'])
    f2 = dict(f)
    f2['L'] = objs
    print('#   WHAT-IF %s%s: locals total %d, %s; frame 0x%x (interference as measured)' % (
        ' '.join('+' + s for s in a.add), ' '.join(' -' + s for s in a.drop), m['total'],
        'density-sorted' if m['sorted'] else 'list order', m['frame']))
    print(frame_text(f2, m))


def scan(f, names):
    """Single-reference changes (+1 / -1 at the end of the walk, on every object) that change the bottom-up order of
    the named objects; prints the order each gives."""
    by = dict((o['rec'], o) for o in f['L'])
    seq0 = [r for r in f['refs'] if r in by]
    sizes = dict((o['rec'], o['size']) for o in f['L'])
    want = [n if n.startswith('_') or n.startswith('t#') else '_' + n for n in names]

    def order(seq):
        objs = []
        for k, c in build_list(seq, sizes):
            o = dict(by[k])
            o['refs'] = c
            objs.append(o)
        m = model(objs, f['interf'], f['fpo'], f['flags'], f['cur0'], f['bias'], f['align'])
        offs = dict((by2['name'], m['off'].get(by2['idx'])) for by2 in objs)
        return ' < '.join('%s@%s' % (n, offs.get(n)) for n in sorted(want, key=lambda n: (offs.get(n) is None, offs.get(n)))), m
    base, m0 = order(seq0)
    print('#   SCAN (one reference more / less at the end of the walk; interference as measured). now: %s' % base)
    seen = {}
    for o in f['L']:
        for d in (1, -1):
            seq = list(seq0)
            if d > 0:
                seq.append(o['rec'])
            else:
                idx = [i for i, r in enumerate(seq) if r == o['rec']]
                if len(idx) < 2:
                    continue
                del seq[idx[-1]]
            txt, m = order(seq)
            if txt != base:
                seen.setdefault(txt + ('' if m['frame'] == m0['frame'] else '  (frame 0x%x)' % m['frame']), []).append(
                    '%s%+d' % (o['name'], d))
    for txt, who in seen.items():
        print('  %s   <- %s' % (txt, ' | '.join(who)))


# ---------------------------------------------------------------------------------------------------------------------
# the original's slots from its final code (and ours from the listing-independent exe), entry-relative
def orig_slots(addr, exe=None, per=None):
    """-> (slots {entry-relative offset: [refs, widest access]}, ebp_frame, frame size). FPO depth tracking: pushes of
    callee-saved registers that are popped again are saves; a direct call pops what its callee's `ret N` says, an
    indirect call (vtable, import) all pending argument pushes unless `add esp, N` follows."""
    import capstone
    import pefile
    from capstone import x86 as X
    exe = exe or os.path.join(tp.SHARED, 'iso', 'install', 'LEGO Racers 2.exe')
    pe = pefile.PE(exe, fast_load=True)
    data = open(exe, 'rb').read()
    base = pe.OPTIONAL_HEADER.ImageBase
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True

    def code(va, n):
        try:
            off = pe.get_offset_from_rva(va - base)
        except Exception:
            return b''
        return data[off:off + n]

    def callee_pop(va, hops=0):
        for x in md.disasm(code(va, 0x1000), va):
            if x.mnemonic == 'jmp' and x.address == va and x.operands[0].type == X.X86_OP_IMM and hops < 3:
                return callee_pop(x.operands[0].imm, hops + 1)
            if x.mnemonic == 'ret':
                return x.operands[0].imm if x.operands else 0
        return None

    ins = list(md.disasm(code(addr, 0x4000), addr))
    targets = set()
    end = len(ins)
    for i, x in enumerate(ins):
        if x.mnemonic.startswith('j') and x.operands and x.operands[0].type == X.X86_OP_IMM:
            targets.add(x.operands[0].imm)
        if x.mnemonic in ('ret', 'jmp') and i + 1 < len(ins):
            if not any(t >= ins[i + 1].address for t in targets):
                end = i + 1
                break
    ins = ins[:end]
    ebp_frame = len(ins) > 1 and ins[0].mnemonic == 'push' and ins[0].op_str == 'ebp' and ins[1].op_str == 'ebp, esp'
    popped = set(x.op_str for x in ins if x.mnemonic == 'pop')
    saved = set()
    frame = 0
    slots = {}
    at = {}
    depth = pend = 0
    for k, x in enumerate(ins):
        if x.address in at:
            depth, pend = at[x.address]
        for op in x.operands:
            if op.type == X.X86_OP_MEM and op.mem.index == 0 and op.mem.base:
                b = x.reg_name(op.mem.base)
                if b == 'esp' and not ebp_frame:
                    e = op.mem.disp - depth
                elif b == 'ebp' and ebp_frame:
                    e = op.mem.disp - 4
                else:
                    continue
                sl = slots.setdefault(e, [0, 0])
                if per is not None:
                    per.append((k, e))
                sl[0] += 1
                sl[1] = max(sl[1], 0 if x.mnemonic == 'lea' else op.size)
        mn = x.mnemonic
        pro = 2 if ebp_frame else 0          # first instruction after the (ebp) prologue
        if k == pro and mn == 'push' and x.op_str == 'ecx':
            depth += 4                       # frc1: `push ecx` allocates a 4-byte frame (no sub esp)
            frame = frame or 4
            continue
        if k == pro + 1 and mn == 'call' and ins[pro].mnemonic == 'mov' and ins[pro].op_str.startswith('eax, ')                 and ins[pro].operands[1].type == X.X86_OP_IMM:
            v = ins[pro].operands[1].imm     # frc1: `mov eax, N; call __chkstk` = sub esp, N (frames >= 0x1000)
            depth += v
            frame = frame or v
            continue
        if mn == 'push':
            depth += 4
            if x.op_str in ('ebx', 'esi', 'edi', 'ebp') and x.op_str in popped and x.op_str not in saved:
                saved.add(x.op_str)
            else:
                pend += 1
        elif mn == 'pop':
            depth -= 4
        elif mn in ('sub', 'add') and x.op_str.startswith('esp,') and x.operands[1].type == X.X86_OP_IMM:
            v = x.operands[1].imm
            if mn == 'sub':
                depth += v
                frame = frame or v
            else:
                depth -= v
                pend = max(0, pend - v // 4)
        elif mn == 'call':
            n = None
            if x.operands[0].type == X.X86_OP_IMM:
                n = callee_pop(x.operands[0].imm)
            nxt = ins[k + 1] if k + 1 < len(ins) else None
            if n is None:
                cdecl = nxt is not None and nxt.mnemonic == 'add' and nxt.op_str.startswith('esp,')
                n = 0 if cdecl else pend * 4
            n = min(n, pend * 4)
            depth -= n
            pend -= n // 4
        if mn.startswith('j') and x.operands and x.operands[0].type == X.X86_OP_IMM:
            at.setdefault(x.operands[0].imm, (depth, pend))
    if per is not None:
        per.append(('shape', [re.sub(r'0x[0-9a-f]+|\b\d+\b', 'N', '%s %s' % (x.mnemonic, x.op_str)) for x in ins]))
    return slots, ebp_frame, frame


def print_orig(addr, f=None, m=None):
    slots, ebpf, frame = orig_slots(addr)
    if ebpf:
        frame = -min([e for e in slots if e < -4] or [0]) - 4
    conv = (lambda e: e + 4) if ebpf else (lambda e: e)
    loc = sorted((conv(e), v) for e, v in slots.items() if -frame <= conv(e) < 0)
    ours = {}
    if f and m:
        by = name_of(f)
        for g in m['groups']:
            if not g['param'] or len(g['members']) > 1:
                ours[g['off']] = (g, ', '.join('%s(%d)' % (by[i]['name'], by[i]['refs']) for i in g['members']
                                               if not (g['param'] and i == g['members'][0])))
    print('#   ORIGINAL 0x%x: %s frame 0x%x (ours 0x%x). Offsets from the top of the locals (%s). orig refs = FINAL-code '
          'operands of that dword; ours = the group at that offset with frame-time counts. `in` = inside the object above.'
          % (addr, 'ebp' if ebpf else 'FPO', frame, m['frame'] if m else 0, '[ebp-n]' if ebpf else 'entry esp'))
    ofin = {}
    try:                                   # our own FINAL-code counts (calibration: frame-time vs final counts)
        import json
        rj = json.load(open(os.path.join(builddir.default(), 'reccmp.json')))['data']
        e = [x for x in rj if int(x['address'], 16) == addr and x.get('recomp')]
        if e:
            s2, ebpf2, fr2 = orig_slots(int(e[0]['recomp'], 16), os.path.join(builddir.default(), 'LEGORacers2.exe'))
            ofin = dict(((k + 4) if ebpf2 else k, v[0]) for k, v in s2.items())
    except Exception as ex:
        print('#   (no final-code counts for ours: %s)' % ex)
    if ofin:
        print('#   third column `fin` = OUR final-code count at that offset in build/LEGORacers2.exe (the last cmp.sh '
              'build, not this compile): compare orig with fin, not with the frame-time refs.')
    offs = sorted(set(o for o, v in loc) | set(o for o in ours if o < 0))
    cur_end = None
    for o in offs:
        orig = dict(loc).get(o)
        g = ours.get(o)
        ot = 'refs %3d (%d B)' % (orig[0], orig[1]) if orig else '   -        '
        if ofin:
            ot += ' fin %3s%s' % (ofin.get(o, '-'), ' ' if not orig or ofin.get(o) == orig[0] else '*')
        if g:
            ut = 'size %3d refs %3d  %s' % (g[0]['size'], g[0]['refs'], g[1])
            cur_end = o + g[0]['size']
        else:
            ut = '   in' if cur_end is not None and o < cur_end else '   -  (no object of ours starts here)'
        print('  %+5d  orig %s | ours %s' % (o, ot, ut))
    pr = sorted((e, v) for e, v in slots.items() if e >= 4)
    if pr:
        print('  orig parameter slots: ' + ', '.join('%+d: %d refs' % (e + 4, v[0]) for e, v in pr))
    if m:
        pg = [(g['off'], g) for g in m['groups'] if g['param']]
        by = name_of(f)
        print('  ours parameter slots: ' + ', '.join('%+d: %s' % (o, '+'.join('%s(%d)' % (by[i]['name'], by[i]['refs'])
                                                                             for i in g['members'])) for o, g in sorted(pg)))


# ---------------------------------------------------------------------------------------------------------------------
SELFTEST_SRC = r'''
extern void U(void*);
extern void U2(void*, void*);
extern int G(int);
struct V3 { float x, y, z; };
struct M9 { float m[9]; };
struct B40 { char b[40]; };
struct B100 { char b[100]; };
// count order: j (3 refs) below k (2 refs)
void t_count() { int k, j; U(&k); U(&j); U(&j); G(k); G(j); G(j); }
// size order below 0x80: int below V3 below M9 whatever the counts
void t_size() { M9 m; V3 v; int i; U(&m); U(&m); U(&m); U(&m); U(&v); U(&v); U(&i); G(i); }
// above 0x80: density order: the hot V3 (many refs / 12) goes below the cold int
void t_dens() { B100 big; B40 mid; V3 v; int i; U(&big); U(&mid); U(&v); U(&v); U(&v); U(&v); U(&v); U(&v); U(&v);
                U(&v); U(&i); U2(&big, &mid); }
// same objects, total <= 0x80 (no B100): size order again
void t_nodens() { B40 mid; V3 v; int i; U(&mid); U(&v); U(&v); U(&v); U(&v); U(&v); U(&v); U(&v); U(&v); U(&i);
                  U2(&mid, &mid); }
// a local in a dead parameter's slot; with a big frame the sharing is undone
int t_param(int a) { int r = G(a); { int k; U(&k); r += k; } return r; }
int t_param_big(int a) { B100 big; B40 mid; int r = G(a); { int k; U(&k); r += k; } U2(&big, &mid); return r; }
// sibling scopes share one group (<= 2 x)
void t_share(int c) { if (c) { V3 a; U(&a); U(&a); } else { V3 b; U(&b); } { int q; U(&q); } }
// ebp frame (inline asm): group 0 at the top
void t_ebp() { int k, j; V3 v; U(&k); U(&j); U(&j); U(&j); U(&j); U(&v); __asm { mov eax, 0 } G(k); }
// byte objects are not aligned
void t_bytes() { char a, b; int i; U(&a); U(&b); U(&b); U(&i); G(a + b + i); }
'''
SELFTEST_FNS = ['t_count', 't_size', 't_dens', 't_nodens', 't_param', 't_param_big', 't_share', 't_ebp', 't_bytes']
SELFTEST_REAL = ['src/waterfall.cpp', 'src/hud.cpp', 'src/carai.cpp', 'src/checkpoint.cpp', 'src/legocar.cpp']


def off_of(f, m, name):
    for o in f['L']:
        if o['name'] in (name, '_' + name):
            return m['off'].get(o['idx'])
    return None


def walk_report(f, m, a):
    """fr2 --walk / --phantom: every frame-time reference with the instruction that holds it (opcode, source line,
    use / def), and per object the references that are NOT in the final listing any more (PHANTOM: counted by
    FUN_10733e75 when the frame was packed, deleted later by the jump optimiser / copy elimination / peepholes) or
    that the listing has in addition (LATE)."""
    import schedlog
    by = dict((o['rec'], o) for o in f['L'])
    rows = []
    for i, r in enumerate(f['refs']):
        if r not in by or i >= len(f['refins']):
            continue
        ins, op, line, ud = f['refins'][i]
        rows.append((len(rows), by[r], ins, op, line, ud))
    opn = lambda op: schedlog.OPN.get(op, 'op%x' % op)
    if a.walk:
        print('#   WALK (frame-time references in FUN_10733e75 order; idx:object opcode/use-def @source line; | = next instruction):')
        out, last = [], None
        for i, o, ins, op, line, ud in rows:
            if ins != last:
                out.append('| L%d %s' % (line, opn(op)))
                last = ins
            out.append('%d:%s/%s' % (i, o['name'], ud))
        print('    ' + ' '.join(out).replace('| ', '\n    ').lstrip())
    if not a.phantom:
        return
    asm = f.get('asm') or ''
    body = re.search(r'^(\S*)\s+PROC NEAR[^\n]*; (?:%s)\b.*?^\1\s+ENDP' % '|'.join(
        re.escape(x) for x in [f['name']]), asm, re.S | re.M) or \
        re.search(r'^(%s)\s+PROC.*?^\1\s+ENDP' % re.escape(f['name']), asm, re.S | re.M)
    if not body:
        print('#   PHANTOM: function body not found in the /FAs listing')
        return
    head = asm[:body.start()].rsplit('_TEXT\tSEGMENT', 1)[-1]
    eq = dict((mm.group(1), int(mm.group(2))) for mm in re.finditer(r'^(\S*\$\S*) = (-?\d+)', head, re.M))
    fin = {}                                   # (listing symbol) -> {line: [mnemonics]}
    line = 0
    base = None
    for ln in body.group(0).split('\n'):
        mm = re.match(r'; (\d+)\s+:', ln)
        if mm:
            if base is None:                   # c2's line field is relative: the function's `{` line is 1
                base = int(mm.group(1)) - 1
            line = int(mm.group(1)) - base
            continue
        mi = re.match(r'\t(\w+)\t(.*)', ln)
        if not mi:
            continue
        for sym in re.findall(r'((?:[_?@\w]+\$\w*)|(?:\$T\d+))\[e[sb]p', mi.group(2)):
            fin.setdefault(sym, {}).setdefault(line, []).append(mi.group(1))
        for num in re.findall(r'(-?\d+)\+\[e[sb]p', mi.group(2)):     # unnamed spill temporaries: `-12+[esp+32]`
            eq.setdefault('tmp%s' % num, int(num))
            fin.setdefault('tmp%s' % num, {}).setdefault(line, []).append(mi.group(1))
    top = -m['frame'] if f['fpo'] else 0
    # frame-time side: (offset) -> {line: [ops]} per object; listing side keyed by its equate offset
    print('#   PHANTOM check (frame-time references of FUN_10733e75 against the final /FAs listing, per stack offset and source line).')
    print('#   PHANTOM = counted when the frame was packed but gone from the final code; LATE = only in the final code.')
    foff = {}
    goff = dict((i, g['off']) for g in m['groups'] for i in g['members'])
    for i, o, ins, op, line, ud in rows:
        off = goff.get(o['idx'])
        foff.setdefault(off, {}).setdefault(line, []).append('%s:%s/%s' % (o['name'], opn(op), ud))
    loff = {}
    for sym, d in fin.items():
        off = eq.get(sym)
        if off is None:
            continue
        for line, ops in d.items():
            loff.setdefault(off, {}).setdefault(line, []).extend('%s:%s' % (sym, x) for x in ops)
    tot_f = tot_l = 0
    for off in sorted(set(foff) | set(loff), key=lambda x: (x is None, x)):
        fd, ld = foff.get(off, {}), loff.get(off, {})
        nf, nl = sum(map(len, fd.values())), sum(map(len, ld.values()))
        tot_f += nf
        tot_l += nl
        diffs = []
        for line in sorted(set(fd) | set(ld)):
            a1, b1 = fd.get(line, []), ld.get(line, [])
            if len(a1) != len(b1) and nf != nl:
                diffs.append('      L%-5d %s %+d   frame-time: %s   final: %s' % (
                    line, 'PHANTOM' if len(a1) > len(b1) else 'LATE   ', len(a1) - len(b1), ' '.join(a1) or '-', ' '.join(b1) or '-'))
        print('    off %s  frame-time %3d  final %3d%s' % ('%5d' % off if off is not None else '    ?', nf, nl,
                                                          '' if nf == nl else '   <-- %+d %s' % (nf - nl, 'PHANTOM' if nf > nl else 'LATE')))
        for d in diffs:
            print(d)
    print('#   total frame-time %d, final %d' % (tot_f, tot_l))


def listing_offsets(asm, fn):
    body = re.search(r'^(\S*%s\S*)\s+PROC.*?^\1\s+ENDP' % re.escape(fn), asm, re.S | re.M)
    if not body:
        return {}
    head = asm[:body.start()].rsplit('_TEXT\tSEGMENT', 1)[-1]
    return dict((m.group(1), int(m.group(2))) for m in re.finditer(r'^_(\w+)\$ = (-?\d+)', head, re.M))


def selftest(real):
    base = os.path.join(tp.ROOT, 'build', 'slotorder')
    os.makedirs(base, exist_ok=True)
    src = os.path.join(base, 'selftest_%d.cpp' % os.getpid())
    open(src, 'w').write(SELFTEST_SRC)
    bad = 0
    try:
        tmp = compile_unit(src)
        fns = dict((f['name'], f) for f in parse(tmp))
        asm = open(os.path.join(tmp, 'u.asm'), encoding='latin-1').read()
        shutil.rmtree(tmp, ignore_errors=True)
    finally:
        os.remove(src)
    res = {}
    for fn in SELFTEST_FNS:
        f = next((v for k, v in fns.items() if '?%s@@' % fn in k), None)
        if not f:
            print('  %-12s NOT FOUND' % fn)
            bad += 1
            continue
        ok, why, m = check(f)
        res[fn] = (f, m)
        # the model's offsets against the LISTING's (independent of the logged offsets)
        lo = listing_offsets(asm, '?%s@@' % fn)
        top = -m['frame'] if f['fpo'] else 0
        miss = []
        for o in f['L']:
            nm = o['name'][1:] if o['name'].startswith('_') else o['name']
            if o['kind'] == 4 and nm in lo and o['idx'] in m['off']:
                miss.append((nm, lo[nm], m['off'][o['idx']]))
        # listing offsets are relative to the frame top (FPO: esp at entry); the model's are too
        lok = all(w == g for n, w, g in miss)
        print('  %-12s model == compiler: %-3s listing offsets: %s  %s' % (
            fn, 'YES' if ok else 'NO', 'ok' if lok else 'DIFFER ' + str(miss), why))
        bad += (not ok) + (not lok)

    def below(fn, a, b):
        f, m = res[fn]
        x, y = off_of(f, m, a), off_of(f, m, b)
        return x is not None and y is not None and x < y
    exp = [('t_count', 'j', 'k', True, 'more references = lower'),
           ('t_size', 'i', 'v', True, 'smaller = lower (total <= 0x80)'),
           ('t_size', 'v', 'm', True, 'smaller = lower (total <= 0x80)'),
           ('t_nodens', 'i', 'v', True, 'total <= 0x80: the cold int stays below the hot V3'),
           ('t_dens', 'v', 'i', True, 'total > 0x80: the hot V3 goes BELOW the cold int (density sort)'),
           ('t_ebp', 'k', 'j', True, 'ebp frame: the order is reversed (j, more refs, at the top)')]
    for fn, a, b, want, what in exp:
        if fn not in res:
            continue
        got = below(fn, a, b)
        print('  expect %-10s %s below %s: %s  (%s)' % (fn, a, b, 'ok' if got == want else 'MISS', what))
        bad += got != want
    for fn, want in (('t_dens', True), ('t_nodens', False), ('t_param_big', True)):
        if fn in res and res[fn][1]['sorted'] != want:
            print('  expect %s sorted=%s: MISS' % (fn, want))
            bad += 1
    if 't_param' in res and 't_param_big' in res:
        a = any(g['param'] and len(g['members']) > 1 for g in res['t_param'][1]['groups'])
        b = res['t_param_big'][1]['undo']
        print('  expect t_param: local in the parameter slot: %s; t_param_big: sharing undone: %s' % (
            'ok' if a else 'MISS', 'ok' if b else 'MISS'))
        bad += (not a) + (not b)
    if real:
        tot = okn = 0
        for unit in SELFTEST_REAL:
            path = os.path.join(tp.ROOT, unit)
            if not os.path.exists(path):
                continue
            tmp = compile_unit(path)
            fl = parse(tmp)
            shutil.rmtree(tmp, ignore_errors=True)
            n = k = 0
            for f in fl:
                if f['path'] != 'pack' or not any(o['kind'] != 5 for o in f['L']):
                    continue
                ok, why, m = check(f)
                n += 1
                k += ok
                if not ok:
                    print('    %s: %s' % (f['name'][:60], why))
            print('  %-22s model == compiler on %d/%d functions with stack objects' % (unit, k, n))
            tot += n
            okn += k
        print('real units: %d/%d' % (okn, tot))
        bad += tot - okn
    print('SELFTEST ' + ('PASS' if not bad else 'FAIL'))
    return 1 if bad else 0


# ---------------------------------------------------------------------------------------------------------------------
# --solve (frm3): which reference-count change reproduces the ORIGINAL's frame
def slot_targets(addr):
    """Align our final listing with the original's instruction by instruction (opcode shapes, displacements and
    immediates blanked) and vote, per stack slot of ours, the original slot at the same instruction. Offsets are
    from the top of the locals (the model's space). -> ({our offset: original offset}, {our offset: votes text})."""
    import difflib
    import json
    rj = json.load(open(os.path.join(builddir.default(), 'reccmp.json')))['data']
    e = [x for x in rj if int(x['address'], 16) == addr and x.get('recomp')]
    if not e:
        return None, 'function not in build/reccmp.json'
    po, pu = [], []
    so, ebo, fro = orig_slots(addr, per=po)
    su, ebu, fru = orig_slots(int(e[0]['recomp'], 16), os.path.join(builddir.default(), 'LEGORacers2.exe'), per=pu)
    sho, shu = po.pop()[1], pu.pop()[1]
    mo, mu = {}, {}
    # frc1: FPO parameter offsets are entry-relative (+4 = first parameter) in orig_slots but c2's own (+8 = first
    # parameter, as the model prints them) in m['off']: shift them so temporaries in dead parameter slots vote right.
    for k, off in po:
        mo.setdefault(k, []).append(off + (4 if ebo or off >= 0 else 0))
    for k, off in pu:
        mu.setdefault(k, []).append(off + (4 if ebu or off >= 0 else 0))
    votes = {}
    sm = difflib.SequenceMatcher(None, shu, sho, autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag not in ('equal', 'replace') or (tag == 'replace' and i2 - i1 != j2 - j1):
            continue
        for d in range(i2 - i1):
            a, b = mu.get(i1 + d, []), mo.get(j1 + d, [])
            for x, y in zip(a, b):
                votes.setdefault(x, {}).setdefault(y, 0)
                votes[x][y] += 1
    tgt, txt = {}, {}
    for x, v in votes.items():
        tgt[x] = dict(v)
        txt[x] = ' '.join('%+d:%d' % (k, n) for k, n in sorted(v.items(), key=lambda kv: -kv[1]))
    return tgt, txt


def solve(f, addr, depth=2, kmax=3, show=8):
    """Search +k / -k reference changes (k <= kmax, at the end or the start of the walk) on one object, then on pairs
    (depth 2), for the change that puts every object at the original's offset (slot_targets)."""
    ok, why, m0 = check(f)
    tgt, txt = slot_targets(addr)
    if tgt is None:
        print('#   SOLVE: ' + txt)
        return
    by = dict((o['rec'], o) for o in f['L'])
    byi = name_of(f)
    sizes = dict((o['rec'], o['size']) for o in f['L'])
    seq0 = [r for r in f['refs'] if r in by]
    cur = {}
    for o in f['L']:
        if o['kind'] != 5 and m0['off'].get(o['idx']) in tgt:
            cur[o['rec']] = m0['off'][o['idx']]
    full = sum(sum(v.values()) for x, v in tgt.items() if any(c == x for c in cur.values()))
    # fr5: COUNT check. The votes only say "some member of our group lands on the voted slot"; two different packings
    # can satisfy them (0x4882e0: `_quad+1@first` got 52/52 with -72 holding 5 references against the original's 6).
    # So every candidate is also checked slot by slot: sum of the (unedited) frame-time counts of the <= 4-byte
    # objects landing on a slot against the ORIGINAL's final-code count of that dword. A phantom reference (--phantom)
    # makes a constant mismatch: compare a candidate's `cnt-bad` with the `now` value.
    oslots, oebp, _ofr = orig_slots(addr)
    ocnt = dict(((e + 4) if oebp else e, v[0]) for e, v in oslots.items())
    small = [o for o in f['L'] if o['kind'] != 5 and o['size'] <= 4]
    bigoffs = set()
    for o in f['L']:
        if o['kind'] != 5 and o['size'] > 4 and m0['off'].get(o['idx']) is not None:
            bigoffs.update(range(m0['off'][o['idx']], m0['off'][o['idx']] + o['size'], 4))

    def cntbad(m, alias=None):
        pred = {}
        for o in small:
            r2 = (alias or {}).get(o['rec'], o['rec'])
            y = m['off'].get(by[r2]['idx'])
            if y is not None and y < 0:
                pred[y] = pred.get(y, 0) + o['refs']
        return sum(1 for y, c in pred.items() if y not in bigoffs and ocnt.get(y, 0) != c)
    print('#   SOLVE 0x%x: our slot -> original slot(s) with votes (aligned final listings; a split = the group\'s members '
          'sit in different slots in the original):' % addr)
    for x in sorted(tgt):
        names = ', '.join(byi[i]['name'] for g in m0['groups'] for i in g['members'] if g['off'] == x and not
                          (g['param'] and i == g['members'][0]))
        moves = list(tgt[x]) != [x]
        print('     %+5d  %-6s %-40s [%s]' % (x, 'SPLIT' if len(tgt[x]) > 1 else 'MOVES' if moves else '', names[:40], txt[x]))

    def score(seq, interf=None, alias=None):
        objs = []
        for k, c in build_list(seq, sizes):
            o = dict(by[k])
            o['refs'] = c
            objs.append(o)
        m = model(objs, interf or f['interf'], f['fpo'], f['flags'], f['cur0'], f['bias'], f['align'])
        land = {}
        for r, x in cur.items():
            r2 = (alias or {}).get(r, r)
            land.setdefault(x, set()).add(m['off'].get(by[r2]['idx']))
        good = sum(sum(tgt[x].get(y, 0) for y in ys) for x, ys in land.items())
        m['cntbad'] = cntbad(m, alias)
        return good, m
    base, _mb = score(seq0)
    bad0 = _mb['cntbad']
    want = range(full)
    print('#   votes covered now: %d of %d; slots whose count differs from the original now: %d (cnt-bad; a candidate '
          'that does not lower it is a different packing that merely satisfies the votes)' % (base, full, bad0))
    if base == len(want):
        print('#   nothing to solve: every mapped object already sits at the original offset')
        return
    dup = {}
    for o in f['L']:
        dup[o['name']] = dup.get(o['name'], 0) + 1
    walk = [by[r]['name'] for r in seq0]

    def label(rec):
        # duplicate names (one per scope / inline instance): name#N = the N-th of that name in walk order, with the
        # walk positions of its first reference so it can be found in --refs
        nm = by[rec]['name']
        if dup[nm] < 2:
            return nm
        firsts = []
        for i, r in enumerate(seq0):
            if by[r]['name'] == nm and r not in firsts:
                firsts.append(r)
        return '%s#%d(@%d)' % (nm, firsts.index(rec) + 1, seq0.index(rec))

    def edits(rec):
        out = []
        idx = [i for i, r in enumerate(seq0) if r == rec]
        nm0 = label(rec)
        for k in range(1, kmax + 1):
            out.append(('%s+%d' % (nm0, k), ('add', rec, k, 'last')))
            out.append(('%s+%d@first' % (nm0, k), ('add', rec, k, 'first')))
            if len(idx) > k:
                out.append(('%s-%d' % (nm0, k), ('drop', rec, k, 'last')))
                out.append(('%s-%d@first' % (nm0, k), ('drop', rec, k, 'first')))
        return out
    def apply(seq, e):
        kind, rec, k, pos = e
        seq = list(seq)
        for _ in range(k):
            if kind == 'add':
                seq.insert(0 if pos == 'first' else len(seq), rec)
            else:
                idx = [i for i, r in enumerate(seq) if r == rec]
                del seq[idx[0] if pos == 'first' else idx[-1]]
        return seq
    def toggled(base_itf, i1, i2, on):
        itf = dict((k, set(v)) for k, v in base_itf.items())
        for x, y in ((i1, i2), (i2, i1)):
            st = itf.setdefault(x, set())
            if on:
                st.add(y)
            else:
                st.discard(y)
        return itf
    # every single edit = (label, kind, data): kind 'ref' (reference count, FR-1..4) or 'itf' (frc1 FR-11: toggle ONE
    # interference edge = a live-range edit: a parameter <-> local edge decides which dead parameter slot a local
    # takes (define the local after the parameter's last IL read / read the parameter later); local <-> local edge
    # removal = later definition / earlier last use / block scope). Pairs combine any two edits.
    singles = []
    for o in f['L']:
        if o['kind'] == 5:
            continue
        for nm, e in edits(o['rec']):
            g, m = score(apply(seq0, e))
            singles.append((g, nm, ('ref', e), (m['frame'], m['cntbad'])))
    objs_all = list(f['L'])
    if len(objs_all) <= 80:
        for i1, a1 in enumerate(objs_all):
            for a2 in objs_all[i1 + 1:]:
                if a1['kind'] == 5 and a2['kind'] == 5:
                    continue
                now = a2['idx'] in f['interf'].get(a1['idx'], ()) or a1['idx'] in f['interf'].get(a2['idx'], ())
                if not now and a1['kind'] != 5 and a2['kind'] != 5:
                    continue               # adding a local-local edge = a longer live range: rarely natural
                e = ('itf', (a1['idx'], a2['idx'], not now))
                g, m = score(seq0, toggled(f['interf'], *e[1]))
                singles.append((g, '%s %s ~ %s' % ('UNINTERF' if now else 'INTERF', label(a1['rec']), label(a2['rec'])),
                                e, (m['frame'], m['cntbad'])))

    # FIRST-USE what-if (frc1, FR-3 ties): move the first reference of one object to just before the first reference
    # of another same-size object (counts unchanged): a tie in the size class is decided by walk order (a statement /
    # temporary that is evaluated earlier).
    def mvfirst(seq, r1, r2):
        seq = list(seq)
        i1, i2 = seq.index(r1), seq.index(r2)
        if i1 < i2:
            return None
        del seq[i1]
        seq.insert(i2, r1)
        return seq
    objs5f = [o for o in f['L'] if o['kind'] != 5]
    if len(objs5f) <= 120:
        for a1 in objs5f:
            for a2 in objs5f:
                if a1 is a2 or a1['size'] != a2['size'] or a1['rec'] not in seq0 or a2['rec'] not in seq0:
                    continue
                s1 = mvfirst(seq0, a1['rec'], a2['rec'])
                if s1 is None:
                    continue
                g, m = score(s1)
                singles.append((g, 'FIRST %s<%s' % (label(a1['rec']), label(a2['rec'])),
                                ('first', (a1['rec'], a2['rec'])), (m['frame'], m['cntbad'])))

    def apply2(seq, itf, e):
        if e[0] == 'first':
            return (mvfirst(seq, *e[1]) or seq), itf
        if e[0] == 'ref':
            return apply(seq, e[1]), itf
        return seq, toggled(itf, *e[1])
    res = [(g, nm, fr) for g, nm, e, fr in singles if g > base]
    if depth >= 2:
        top = sorted(singles, key=lambda t: -t[0])[:40]
        for g1, nm1, e1, _ in top:
            s1, i1 = apply2(seq0, f['interf'], e1)
            for g2, nm2, e2, _ in singles:
                if e2 == e1 or (e2[0] == e1[0] == 'ref' and e2[1][1] == e1[1][1]) or nm2 < nm1:
                    continue
                s2, i2 = apply2(s1, i1, e2)
                g, m = score(s2, i2)
                if g > base:
                    res.append((g, nm1 + ' ' + nm2, (m['frame'], m['cntbad'])))
    # MERGE what-if: two same-size objects that do not interfere written as ONE variable (union of references and
    # interference; the walk keeps every reference where it was). FR-1: plain re-spellings rarely change counts,
    # merges / splits of objects do (ilr1 0x4cf2b0, il_targets 0x44b3d0).
    objs5 = [o for o in f['L'] if o['kind'] != 5]
    for i1, a1 in enumerate(objs5):
        for a2 in objs5[i1 + 1:]:
            if a1['size'] != a2['size'] or a2['idx'] in f['interf'].get(a1['idx'], ()) or \
                    a1['idx'] in f['interf'].get(a2['idx'], ()) or a1['all'] or a2['all']:
                continue
            seq = [a1['rec'] if r == a2['rec'] else r for r in seq0]
            itf = dict((k, set(v)) for k, v in f['interf'].items())
            u = itf.get(a1['idx'], set()) | itf.get(a2['idx'], set())
            itf[a1['idx']] = u
            for k in u:
                itf.setdefault(k, set()).add(a1['idx'])
            g, m = score(seq, itf, {a2['rec']: a1['rec']})
            if g > base:
                res.append((g, 'MERGE %s = %s' % (label(a1['rec']), label(a2['rec'])), (m['frame'], m['cntbad'])))
    res = sorted(set(res), key=lambda t: (-t[0], t[2][1], t[1].count(' '), t[1]))
    if not res:
        print('#   no change of <= %d references on %s object%s improves it (interference as measured: a new or merged '
              'object, a scope or an aggregate is needed)' % (kmax, 'one' if depth < 2 else 'one or two',
                                                              '' if depth < 2 else 's'))
        return
    for g, nm, fr in res[:show]:
        print('  %3d/%d votes cnt-bad %d%s  <- %s' % (g, len(want), fr[1], '' if fr[0] == m0['frame'] else
                                                     ' (frame 0x%x)' % fr[0], nm))
    if any(re.search(r'[+-]\d', r[1]) for r in res[:show]):
        # fr4 (rule DUP-ARM): the counts are FRAME-TIME references, taken before c2 cross-jumps identical arms.
        print('#   hint (DUP-ARM, fr4): compare --orig `orig refs` with `fin`. If they are EQUAL for an object the solve '
              'wants +N on, the\n#   original had a statement naming it written in TWO arms that were merged later '
              '(`if (a) { if (b) T else E } else E`:\n#   python tools/duparm.py UNIT.cpp 0xADDR --run); -N on an '
              'object = OUR source writes a statement twice (TM1 device: drop it).')
    merges = [r for r in res if r[1].startswith('MERGE')]
    if merges and merges[0] not in res[:show]:
        print('#   best object merges (one variable for two non-interfering objects):')
        for g, nm, fr in merges[:4]:
            print('  %3d/%d votes cnt-bad %d%s  <- %s' % (g, len(want), fr[1], '' if fr[0] == m0['frame'] else
                                                     ' (frame 0x%x)' % fr[0], nm))
    if not merges:
        print('#   no merge of two non-interfering same-size objects improves it')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?')
    ap.add_argument('--fn')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--refs', action='store_true', help='print the reference walk (positions for --add NAME@N)')
    ap.add_argument('--walk', action='store_true', help='fr2: reference walk with the instruction (opcode, line, use/def)')
    ap.add_argument('--phantom', action='store_true', help='fr2: frame-time references missing from the final listing')
    ap.add_argument('--interf', action='store_true', help='print each object\'s interference set')
    ap.add_argument('--orig', action='store_true', help='print the original function\'s slots (needs --fn 0xADDR)')
    ap.add_argument('--add', action='append', default=[])
    ap.add_argument('--drop', action='append', default=[])
    ap.add_argument('--scan', metavar='NAME,NAME,..', help='which single +1 / -1 reference changes reorder these objects')
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'))
    ap.add_argument('--solve', action='store_true', help='which reference-count change gives the original\'s frame '
                    '(needs --fn 0xADDR and a current build: aligns both final listings)')
    ap.add_argument('--selftest', nargs='?', const='probes', choices=['probes', 'real'])
    a = ap.parse_args()
    if a.selftest:
        sys.exit(selftest(a.selftest == 'real'))
    if a.unit:
        a.unit, addr = tp.resolve_unit(a.unit)
        a.fn = a.fn or addr
    if not a.unit or not (a.fn or a.all):
        ap.error('unit and --fn (or --all) are required')
    filt = tp.fn_filter(a.unit, a.fn) if a.fn else None      # fails on a wrong unit before the compile
    tmp = compile_unit(a.unit, a.variant)
    fns = parse(tmp, filt)
    if a.phantom:
        asm_text = open(os.path.join(tmp, 'u.asm'), encoding='latin-1').read()
        for f in fns:
            f['asm'] = asm_text
    if len(fns) > 1 and a.fn and a.fn.startswith('0x'):    # overloads: only the one annotated at that address
        import regwhatif as rw
        addr = int(a.fn, 16)
        one = rw.narrow(tmp, rw.fn_match(a.unit, addr)[0], a.unit, addr)
        fns = [f for f in fns if one.search(f['name'])] or fns
    if os.environ.get('SLOTORDER_KEEP'):
        print('# kept ' + tmp)
    else:
        shutil.rmtree(tmp, ignore_errors=True)
    if a.all:
        n = k = 0
        for f in fns:
            if f['path'] != 'pack' or not any(o['kind'] != 5 for o in f['L']):
                continue
            ok, why, m = check(f)
            n += 1
            k += ok
            if a.phantom:
                import io
                import contextlib
                buf = io.StringIO()
                a.walk = False
                with contextlib.redirect_stdout(buf):
                    walk_report(f, m, a)
                hits = [x for x in buf.getvalue().splitlines() if '<--' in x or 'PHANTOM +' in x or 'LATE  ' in x]
                if hits:
                    print('PH %s' % f['name'][:90])
                    for x in hits:
                        print(x)
                continue
            print('%-3s %-70s objs %3d total %4d %s%s %s' % ('ok' if ok else 'NO', f['name'][:70], len(f['L']), m['total'],
                                                           'SORT ' if m['sorted'] else '', 'UNDO' if m['undo'] else '', why))
        print('# model == compiler: %d/%d functions with stack objects' % (k, n))
        return
    if not fns:
        sys.exit('function not found in the log (no stack objects, or the name filter did not match)')
    for f in fns:
        report(f, a)
        if a.orig and a.fn and a.fn.startswith('0x') and f['path'] == 'pack':
            print_orig(int(a.fn, 16), f, check(f)[2])
        if a.solve and a.fn and a.fn.startswith('0x') and f['path'] == 'pack':
            solve(f, int(a.fn, 16))


if __name__ == '__main__':
    main()
