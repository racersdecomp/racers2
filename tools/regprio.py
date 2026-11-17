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
# cmp9: the priority pass FUN_10724b25, per block (ebp = block record, +0x6c = number | depth << 16)
PRIO_ENTRY = 0x10724b25      # edx = register class (0 = integer); one call = one ROUND (priorities are rebuilt)
PRIO_NB = 0x10724c72         # after `imul esi, w`: esi = N_b * w, [esp+0x24] = w = 2^depth
PRIO_DIES = 0x1072540e       # range eax (referenced, dies in the block or already coloured): pri += esi * [eax+0x18]
PRIO_LIVE = 0x10725430       # range eax (referenced, stays live): pri += esi * [eax+0x18]
PRIO_THRU = 0x1072545b       # range eax (live through, not referenced): pri -= esi
RESCUE = 0x107321ca          # FUN_10732152 success: range edi (benefit 0 / -1) forced to benefit 1, only register = its
                             # preferred one ([ebx+0x1c] = register number or the coloured range it copies from/to)
SAVE_COST = 3                # measured (cmp9 grid b.cpp): a callee-saved register that holds ONLY constants is kept
                             # when the benefits of the ranges coloured to it sum to >= 3, else they revert to immediates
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
    ap.add_argument('unit', nargs='?')
    ap.add_argument('--fn')
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'))
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--const', action='append', type=lambda v: int(v, 0), default=[])
    ap.add_argument('--commits', action='store_true', help='print only the COMMIT lines')
    ap.add_argument('--nb', action='store_true', help='per-block N_b table and per-range priority terms (cmp9)')
    ap.add_argument('--who', action='append', default=[], help='with --nb: only ranges whose description contains this')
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


def compile_unit(unit, variant=None):
    """Compile the unit under the logger; returns the temporary directory holding log.txt and u.asm."""
    unit = os.path.abspath(unit)
    dbg = tp.build_dbg()
    base = os.path.join(tp.ROOT, 'build', 'regprio')
    os.makedirs(base, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='rp-', dir=base)
    src = variant_source(unit, variant[0], variant[1]) if variant else unit
    bp = os.path.join(tmp, 'bp.txt')
    open(bp, 'w').write('%x [ecx+0x18]+0:24\n' % tp.FN_START +
                        '%x ecx+0:17 [ecx+0]+0:16 [[ecx+0]+0x28]+0:8 [ecx+0x28]+0:28 [ecx+0x30]+0:28\n' % LIST_INSERT +
                        '%x [esp+4]+0:17 [[esp+4]+0x10]+0:8 esp+4:1\n' % COMMIT +
                        '%x abs+0x1079d868:9\n' % PICK +
                        '%x esi+0:1\n' % POP +
                        '%x esp+0:1\n' % PRIO_ENTRY +
                        '%x ebp+0x6c:1 esp+0x24:1\n' % PRIO_NB +
                        '%x eax+0x18:1\n' % PRIO_DIES +
                        '%x eax+0x18:1\n' % PRIO_LIVE +
                        '%x eax+0:1\n' % PRIO_THRU +
                        '%x ebx+0x1c:1\n' % RESCUE +
                        os.environ.get('REGPRIO_BP', '').replace(';', '\n'))   # extra logger lines (research)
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
        if addr == PRIO_ENTRY:
            rnd = None
            if int(regs.get('edx', '1'), 16) == 0:
                rnd = {'blocks': [], 'terms': {}, 'ins': {}}
                rounds.append(rnd)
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
            continue
        if addr == RESCUE:
            rescued[regs.get('edi', '?').lstrip('0')] = ds[0][0] if ds and ds[0] else 0
            continue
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
            descs[key] = desc
            info[key] = (s32(rg[3]), s32(rg[15]), rg[9], desc, val)
            if rounds:
                rounds[-1]['ins'].setdefault(key, (s32(rg[3]), desc))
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
            if key in rescued:
                sct += '  PREF-RESCUED (ben forced to 1; FUN_10732152)'
            out.append(('com', key, '    COMMIT %-8s -> %s   %s%s' % (key, reg, txt, sct), val, reg,
                        info.get(key), key in rescued))
            rescued.pop(key, None)
    asm = ''
    if keep_asm and os.path.exists(os.path.join(tmp, 'u.asm')):
        asm = open(os.path.join(tmp, 'u.asm'), encoding='latin-1').read()
    return {'name': filt[0] if filt else cur, 'out': out, 'rounds': rounds, 'descs': descs, 'n': n, 'asm': asm}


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
                vals = [(r['ins'].get(k, (None, descs.get(k, '?')))[1], t[3], t[1]) for k, ts in r['terms'].items()
                        for t in ts if t[0] == bi and t[1] != 't']
                thru = [r['ins'].get(k, (None, descs.get(k, '?')))[1] for k, ts in r['terms'].items()
                        for t in ts if t[0] == bi and t[1] == 't']
                print('#   block %d(d%d): N_b=%d = %d candidates referenced [%s] + %d others (temporaries / evicted / not '
                      'candidates); live through: [%s]' % (
                          b, d, nb, len(vals),
                          ', '.join('%s c%d%s' % (v, c, '(ends)' if k == 'd' else '') for v, c, k in vals),
                          nb - len(vals), ', '.join(thru)))
        for key, terms in r['terms'].items():
            pri, desc = r['ins'].get(key, (None, descs.get(key, '?')))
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
    base = os.path.join(tp.ROOT, 'build', 'regprio')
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
    print('SELFTEST ' + ('PASS' if ok else 'FAIL'))
    return 0 if ok else 1


if __name__ == '__main__':
    main()
