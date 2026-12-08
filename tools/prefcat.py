"""prefcat (rpref1, 2026-12-07): which source constructs create register PREFERENCES in c2's global allocator.

Every preference entry of a live range (+0x34 list, counted by the pick FUN_10732f7c) is added by ONE function,
FUN_107257e9(range ecx, register object edx) = +1 for that register while the range is uncoloured. It has six call
sites in c2.dll [R, rpref1]; this tool logs each call with the site, the IL instruction and the source line:

  site   caller                         IL condition (decomp.c of build-c2log)                    who gains the +1
  UCOPY  priority pass 0x10724d6b       `mov D <- U`  (op 1), U already coloured                   D prefers U's reg
  ULEA   priority pass 0x10724ec1       `op12 D <- U` with U coloured, OR `mov D <- physreg`      D prefers U / physreg
  DLEA   priority pass 0x10724fc7       `op12 D <- [B + k]` (address operand kind 5), D coloured   base B prefers D's reg
  DCOPY  priority pass 0x10724ff3       `mov D <- U`, D coloured, U a candidate                    U prefers D's reg
  DPHYS  priority pass 0x107253e5       `mov physreg <- U` (call argument in a register, return    U prefers physreg
                                        value, `this` in ecx, shift count, idiv operands)
  PART   pick FUN_10732f7c 0x1073321a   RL-1: when R commits to X, each uncoloured copy partner    P prefers X
                                        P of R (collected by FUN_10732216 at 0x107324d2 `mov R<-P`
                                        and 0x10732876 `mov P<-R`) gets +1

"Coloured" in the priority pass means a range coloured in an EARLIER round (the pass reruns after each split
round) or a precoloured symbol. In round 1 only physical registers are coloured, so the round-1 fixed preferences
are all ULEA(physreg) / DPHYS edges; UCOPY / DCOPY / DLEA appear from round 2 on.

usage: python tools/prefcat.py UNIT.cpp 0xADDR [--variant SPEC.py NAME] [--all]
  prints, per range (k<kind>#<sym> as regwhatif names them), every preference addition with site, register,
  round, source line and IL text. --all also lists ranges without preferences.
  python tools/prefcat.py --catalog     prints the construct catalog (CATALOG below, measured with probes).
"""
import argparse
import os
import re
import shutil
import sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import regwhatif as rw   # noqa: E402
import tiepredict as tp  # noqa: E402

SITES = {0x10724d70: 'UCOPY', 0x10724ec6: 'ULEA', 0x10724fcc: 'DLEA', 0x10724ff8: 'DCOPY', 0x107253ea: 'DPHYS',
         0x1073321f: 'PART'}
COLL_DEF = 0x107324d2      # FUN_10732216: R defined by `mov R <- P` ([esp+0x2c] = instruction, edx = P's range id)
COLL_USE = 0x10732876      # FUN_10732216: R used by `mov P <- R` (ebx = instruction, edx = P's range id)

# Construct catalog: source construct -> IL -> preference edge (measured by rpref1 probes, build/scratch-rpref1/
# probes; see notes/workers/rpref1.md). Filled from measurements; key = (site, register class).
CATALOG = [
    # (site, register(s), round, source construct, IL, evidence probe)
    ('UPHYS', 'eax', 'r1+', 'local assigned from a call result `x = f(...)`', 'mov x <- eax(call)', 'P_callret'),
    ('UPHYS', 'eax', 'r1+', 'load through a call result `x = f(...)->m`', 'mov x <- [eax+m]', 'R_loadret'),
    ('UPHYS', 'eax', 'r1+', 'quotient `x = a / b`', 'mov x <- eax(idiv)', 'P_div'),
    ('UPHYS', 'edx', 'r1+', 'remainder `x = a % b`; high half of a 64-bit product', 'mov x <- edx', 'P_div Q_mul64'),
    ('UPHYS', 'ecx', 'r1+', '`this` of a member function (entry copy); `n = strlen(s)` result', 'mov this <- ecx',
     'T::Set Q_strlen'),
    ('DPHYS', 'eax', 'r1+', '`return x` (x a register range: a plain value, not `return p->m`); dividend `x / b`, '
     '`x % b`; operand of a 64-bit multiply', 'mov eax <- x', 'P_return Q_retparam P_div Q_mul64'),
    ('DPHYS', 'ecx', 'r1+', '`x->F()` thiscall object held in a local / parameter (a member chain `p->m->F()` gives '
     'NO edge; a named first link `T* n = p->m; n->F()` does); variable shift count `a << x`; 1st __fastcall arg',
     'mov ecx <- x', 'P_this P_getter R_chainlocal P_shift Q_fastcall'),
    ('DPHYS', 'edx', 'r1+', '2nd __fastcall argument', 'mov edx <- x', 'Q_fastcall'),
    ('DPHYS', 'edi', 'r1+', 'destination of inline memset / memcpy / struct assignment `*q = s`; string of an inline '
     'strlen', 'mov edi <- x', 'Q_memset Q_memcpy Q_structcopy Q_strlen'),
    ('DPHYS', 'esi', 'r1+', 'source of an inline memcpy / struct copy', 'mov esi <- x', 'Q_memcpy'),
    ('PART', 'any', 'r1+', 'a copy that survives coalescing, between two ranges: select arm `z = c ? x : y` (x gets '
     'the reg of z), swap temp `t = x`, cursor `q = p` with p live after the loop, `i = 0` / `n = 0` (the constant gets '
     'the reg of the counter: D2 rescue). The +1 goes to whichever side is still uncoloured when the other commits',
     'mov R <- P / mov P <- R', 'P_ternary P_swap Q_cursor P_loop Q_cmpzero R_loop'),
    ('ULEA', 'any', 'r2+', 'AM2 `u = x + K`, `v = y + z`, `p = base + off` with x / base coloured in an earlier '
     'round: u prefers the reg of x', 'lea u <- [x+K]', 'Q_am2press screenshot L91'),
    ('DLEA', 'any', 'r2+', '`y1 = y0 + k` with y1 coloured in an earlier round: base y0 prefers the reg of y1',
     'lea D <- [B+..]', 'screenshot L59'),
    ('UCOPY', 'any', 'r2+', '`x = y`, `x = *p`, `x = p->m` with y / p coloured in an earlier round: x prefers that '
     'reg (any op-1 instruction whose use list holds a coloured range, loads included)', 'mov x <- y / [p]',
     'screenshot L57 L93'),
    ('DCOPY', 'any', 'r2+', '`x = y` with x coloured in an earlier round: y prefers the reg of x', 'mov x <- y',
     'screenshot L88 L103'),
    ('NONE', '-', '-', 'no preference: pushed call arguments (cdecl / thiscall / stdcall), compares, casts, '
     'inline-function parameters (substituted by c1), plain copies that coalesce (`x = a` of a parameter), '
     '`return p->m`, member chains as `this`, byte stores (BP-1 removes registers instead), globals', '-',
     'P_copy P_cmp P_cast P_inline P_ptrcopy P_global R_retmember R_chain Q_byte'),
]


def catalog_for(reg, round1=True):
    """catalog rows that can give a range +1 for reg (round1: only r1+ rows count unless the range is split)"""
    out = []
    for row in CATALOG:
        site, regs, rnd = row[0], row[1], row[2]
        if site == 'NONE':
            continue
        if regs != 'any' and reg not in regs.split('/'):
            continue
        out.append(row)
    return out


def compile_logged(unit, variant=None):
    return rw.compile_unit(unit, variant, tag='pc')      # regwhatif's breakpoints include the prefcat sites


def run(unit, addr, variant=None, keep=False, tmp=None):
    unit = tp.resolve_unit(unit)[0]
    own = tmp is None
    if own:
        tmp = compile_logged(unit, variant)
    try:
        filt = rw.narrow(tmp, rw.fn_match(unit, addr)[0], unit, addr)
        log = rw.parse_log(tmp, filt)
        il = rw.il_texts(tmp, tp.fn_filter(os.path.abspath(unit), hex(addr)))
        raw = parse_extra(tmp, filt)
    finally:
        if own and not keep:
            shutil.rmtree(tmp, ignore_errors=True)
    return unit, log, il, raw


def parse_extra(tmp, filt):
    cur = '?'
    out = []
    rnd = -1
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        a = int(head[1], 16)
        if a == tp.FN_START:
            ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
            cur = tp.dstr(ds[0]) if ds else '?'
            rnd = -1
            continue
        if not filt.search(cur):
            continue
        regs = dict(x.split('=') for x in head[3:] if '=' in x)
        ds = [rw._part(p)[1] for p in parts[1:]]
        if a == rw.rp.PRIO_ENTRY and int(regs.get('edx', '1'), 16) == 0:
            rnd += 1
        elif a == rw.ADDP and len(ds) >= 5 and all(ds[:5]):
            site = SITES.get(ds[2][0], '%x' % ds[2][0])
            op = ds[5][0] if site != 'PART' and len(ds) > 5 and ds[5] else None
            if site == 'ULEA' and op == 1:
                site = 'UPHYS'      # `mov D <- physical register` (same call site as the coloured-use op12 case)
            out.append(dict(t='add', round=rnd, key=regs.get('ecx', '?').lstrip('0'), coloured=ds[0][0],
                            reg=ds[1][0], site=site, ins=ds[3][0], rid=ds[4][0], op=op))
        elif a == rw.PICKE:
            out.append(dict(t='pick', round=rnd, key=regs.get('ecx', '?').lstrip('0')))
        elif a in (COLL_DEF, COLL_USE) and len(ds) >= 2 and ds[0] and ds[1]:
            ptr = ds[2][0] if a == COLL_DEF and len(ds) > 2 and ds[2] else int(regs.get('ebx', '0'), 16)
            out.append(dict(t='coll', round=rnd, dir='def' if a == COLL_DEF else 'use', op=ds[0][0],
                            line=ds[1][0] & 0xffff, ins=ptr, pid=int(regs.get('edx', '0'), 16)))
    return out


def edges_by_desc(unit, addr, log, il, raw):
    """-> {range desc: [dict(site, reg, rounds, line, src, how, inactive, partner)]} (merged over rounds).
    Priority-pass additions to an already coloured range (re-runs) are dropped; a PART addition to a coloured
    partner is kept as inactive (it counts once the pop order puts the partner after the range that commits)."""
    base = rw.brace_line(unit, addr)
    srcl = open(unit, encoding='latin-1').read().split('\n')
    desc = {}
    for e in log['events']:
        if e[0] == 'ins':
            desc[e[2]['key']] = e[2]['desc']
    insline = {}
    for r in log['rounds']:
        for k, v in r['refs'].items():
            for x in v:
                insline[x['ptr']] = base + x['line'] - 1
    for e in raw:
        if e['t'] == 'coll':
            insline.setdefault(e['ins'], base + e['line'] - 1)

    def src(ln):
        return srcl[ln - 1].strip()[:60] if ln and 0 < ln <= len(srcl) else ''

    pending = {}
    cur_pick = None
    merged = {}
    for e in raw:
        if e['t'] == 'coll':
            pending[e['pid']] = e
            continue
        if e['t'] == 'pick':
            cur_pick = e['key']
            continue
        d = desc.get(e['key'], 'r' + e['key'])
        partner = None
        if e['site'] == 'PART':
            c = pending.get(e['rid'])
            ln = base + c['line'] - 1 if c else None
            partner = desc.get(cur_pick, '?')
            how = ('partner of %s via `%s` (%s)' % (partner, il.get(c['ins'], '?'), c['dir'])) if c else \
                'partner of %s' % partner
        else:
            ln = insline.get(e['ins'])
            how = il.get(e['ins'], 'ins %x' % e['ins'])
            if e.get('op') not in (None, 1):
                how += ' (op %x)' % e['op']
        inactive = bool(e['coloured'])
        if inactive and e['site'] != 'PART':
            continue
        key = (d, e['site'], e['reg'], ln, how, inactive)
        if key not in merged:
            merged[key] = dict(site=e['site'], reg=rw.REG.get(e['reg'], str(e['reg'])), rounds=[], line=ln,
                               src=src(ln), how=how, inactive=inactive, partner=partner)
        merged[key]['rounds'].append(e['round'] + 1)
    out = defaultdict(list)
    for key, v in merged.items():
        v['rounds'] = ','.join(map(str, sorted(set(v['rounds']))))
        out[key[0]].append(v)
    return out


def report(unit, addr, log, il, raw, show_all=False):
    base = rw.brace_line(unit, addr)
    lines = defaultdict(set)
    desc = {}
    for e in log['events']:
        if e[0] == 'ins':
            desc[e[2]['desc']] = e[2]['key']
    for r in log['rounds']:
        for k, v in r['refs'].items():
            for x in v:
                lines[k].add(base + x['line'] - 1)
    print('# prefcat %s 0x%x (%s): %d rounds' % (os.path.basename(unit), addr, log['name'], len(log['rounds'])))
    E = edges_by_desc(unit, addr, log, il, raw)
    for d in sorted(E, key=lambda x: (len(x), x)):
        print('%s  (refs L%s)' % (d, ','.join(str(x) for x in sorted(lines.get(desc.get(d, ''), ()))[:12])))
        for v in E[d]:
            print('   r%-5s %-5s +1 %-3s L%s `%s`  IL %s%s' % (
                v['rounds'], v['site'], v['reg'], v['line'], v['src'], v['how'],
                ' [INACTIVE: partner coloured first; counts if %s pops before %s]' % (d, v['partner'])
                if v['inactive'] else ''))
    if show_all:
        for d in sorted(desc):
            if d not in E:
                print('%s  (no preference)' % d)
    return E


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?')
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--variant', nargs=2)
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--keep', action='store_true')
    ap.add_argument('--catalog', action='store_true')
    a = ap.parse_args()
    if a.catalog:
        for row in CATALOG:
            print('%-5s %-4s %-4s %s\n      IL %s; probes %s' % row)
        return
    if a.addr == 'all':           # every // FUNCTION: of the unit, one compile
        unit = tp.resolve_unit(a.unit)[0]
        addrs = [int(m, 16) for m in re.findall(r'//\s*FUNCTION:\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)',
                                                open(unit, encoding='latin-1').read())]
        tmp = compile_logged(unit, a.variant)
        try:
            for addr in addrs:
                u, log, il, raw = run(unit, addr, tmp=tmp)
                report(u, addr, log, il, raw, a.all)
                print()
        finally:
            if not a.keep:
                shutil.rmtree(tmp, ignore_errors=True)
        return
    addr = int(a.addr, 16)
    unit, log, il, raw = run(a.unit, addr, a.variant, a.keep)
    report(unit, addr, log, il, raw, a.all)


if __name__ == '__main__':
    main()
