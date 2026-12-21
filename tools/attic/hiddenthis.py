"""LP1 "hidden this" scan (res10, after res8's lever LP1).

Finds callees that the ORIGINAL enters with ecx freshly loaded (ecx written shortly before the call and not
read again before it, i.e. the value is live only into the call) while OUR tree declares the callee as a
non-thiscall function (free / static / cdecl / stdcall).  Such a callee is usually a member that never reads
`this` (PS2 name Class::Method): declaring it a non-static member and calling it through the object
reproduces the precoloured ecx load (res8: 0x491220 95.72 -> 100).

usage: python tools/hiddenthis.py [--exe ORIG] [--json build/reccmp.json] [--map build/LEGORacers2.map]
                                  [--all] [--callee 0xADDR]
Output: one row per candidate callee, ranked by the unmatched bytes of the callers that load ecx:
  callee  our-name  conv  callee-ecx  n_ecx/n_calls  caller-loss  ps2-name   + caller list
callee-ecx: IGNORES = the callee writes ecx before reading it on its entry path (the LP1 trigger),
            READS = the callee reads ecx first (it really takes ecx: fastcall / a real this), ? = unclear.
"""
import sys, os, re, json, csv, argparse
import capstone
from capstone import x86

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SHARED = (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')))
BASE = 0x400000

ECX = {x86.X86_REG_ECX, x86.X86_REG_CX, x86.X86_REG_CL, x86.X86_REG_CH}

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True


def acc(ins):
    try:
        r, w = ins.regs_access()
    except capstone.CsError:
        return set(), set()
    return set(r), set(w)


def conv_of(mangled):
    """free / static / thiscall / other from an MSVC mangled (or C) name."""
    if not mangled.startswith('?'):
        return 'free-c'
    m = re.search(r'@@([A-Z])([A-Z]?)([A-Z]?)', mangled)
    if not m:
        return 'other'
    k, q, c = m.groups()
    if k == 'Y':
        return 'free'
    if k in 'SKCT':
        return 'static'
    if q in 'AB' and c == 'E':
        return 'thiscall'
    return 'member-' + {'G': 'stdcall', 'A': 'cdecl', 'I': 'fastcall'}.get(c, k + q + c)


def callee_ecx(d, va):
    """IGNORES if ecx is written before read along the entry path (fall-through), READS if read first."""
    o = va - BASE
    n = 0
    for ins in md.disasm(d[o:o + 0x400], va):
        n += 1
        if n > 80:
            return '?'
        r, w = acc(ins)
        if ins.mnemonic.startswith('rep') or ins.mnemonic in ('loop', 'jecxz'):
            r |= {x86.X86_REG_ECX}
        if ins.mnemonic == 'push' and ins.op_str == 'ecx' and n <= 3:
            continue                               # prologue `push ecx` = a 4-byte frame slot, not a read
        if r & ECX:
            # `xor ecx, ecx` / `sub ecx, ecx` reads formally but is a write
            if ins.mnemonic in ('xor', 'sub') and ins.op_str in ('ecx, ecx',):
                return 'IGNORES'
            return 'READS'
        if w & ECX:
            # partial writes (mov cl, ..) keep the rest live
            if ins.mnemonic in ('mov', 'lea', 'movzx', 'movsx', 'pop', 'xor', 'or') and ins.op_str.startswith('ecx'):
                return 'IGNORES'
            return '?'
        if ins.mnemonic in ('ret', 'retn'):
            return 'IGNORES'
        if ins.mnemonic in ('call', 'jmp'):
            return '?'
    return '?'


def ecx_at(d, fva, site, maxback=40):
    """What ecx holds at a call site in the original: the last write before it on the straight-line code
    (jumps are walked over, a call clobbers ecx -> 'dead'). Returns text and whether ecx is read after it."""
    o = fva - BASE
    insns = [i for i in md.disasm(d[o:site - BASE], fva)]
    readafter = False
    for prev in reversed(insns[-maxback:]):
        r, w = acc(prev)
        if prev.mnemonic == 'call':
            return 'dead(after call %s)' % prev.op_str, readafter
        if w & ECX:
            return f'{prev.mnemonic} {prev.op_str}', readafter
        if r & ECX:
            readafter = True
    return '?', readafter


def ps2_member_mode(a, d, funcs, rec, ours, ps2, sites):
    """Functions we declare non-thiscall whose PS2 name is Class::Method (not ctor/dtor), with the
    ecx state at every original call site."""
    sizes = dict(funcs)
    rows = []
    for t, e in rec.items():
        if not (0x401000 <= t < 0x51a000) or not e.get('recomp'):
            continue
        mangled = ours.get(int(e['recomp'], 16), '')
        if not mangled:
            continue
        conv = conv_of(mangled)
        if conv == 'thiscall':
            continue
        p = ps2.get(t)
        if not p or '::' not in p[0]:
            continue
        cls, meth = p[0].split('(')[0].rsplit('::', 1)
        if meth == cls.split('::')[-1] or meth.startswith('~'):
            continue
        ss = sites.get(t, [])
        loss, lines, seen = 0.0, [], set()
        for c, site, _, _ in ss:
            ce_ = rec.get(c)
            m = ce_['matching'] if ce_ else 0.0
            if c not in seen:
                loss += (1 - m) * sizes.get(c, 0)
                seen.add(c)
            st, ra = ecx_at(d, c, site)
            lines.append(f'{c:#x}@{site:#x}({m*100:.2f}%) ecx={st}{" (read after)" if ra else ""}')
        rows.append((loss, t, e['name'], conv, callee_ecx(d, t), e['matching'], p, lines))
    rows.sort(key=lambda r: -r[0])
    for loss, t, name, conv, ce, m, p, lines in rows:
        print(f'{t:#x} {name} ({m*100:.2f}%) conv={conv} callee-ecx={ce} calls={len(lines)} caller-loss={loss:.0f}B ps2={p[0]} [{p[1]}]')
        for l in lines[:10]:
            print('    ' + l)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--exe', default=os.path.join(SHARED, 'iso', 'install', 'LEGO Racers 2.exe'))
    ap.add_argument('--json', default=os.path.join(ROOT, 'build', 'reccmp.json'))
    ap.add_argument('--map', default=os.path.join(ROOT, 'build', 'LEGORacers2.map'))
    ap.add_argument('--funcs', default=os.path.join(SHARED, 'ghidra_out2', 'functions.csv'))
    ap.add_argument('--ps2', default=os.path.join(SHARED, 'notes', 'ps2_names.md'))
    ap.add_argument('--all', action='store_true', help='also list callees already thiscall / READS')
    ap.add_argument('--callee', help='only this callee')
    ap.add_argument('--window', type=int, default=8)
    ap.add_argument('--loose', action='store_true', help='non-thiscall callees entered with ecx loaded across jumps')
    ap.add_argument('--reverse', action='store_true',
                    help='fake members: our thiscall callees the original calls without loading ecx')
    ap.add_argument('--ps2members', action='store_true',
                    help='list our non-thiscall functions with a PS2 Class::Method name + ecx at each call')
    a = ap.parse_args()

    d = open(a.exe, 'rb').read()
    funcs = []
    for row in csv.DictReader(open(a.funcs)):
        if row.get('thunk') == 'true':
            continue
        funcs.append((int(row['address'], 16), int(row['size'])))
    funcs.sort()
    rec = {int(e['address'], 16): e for e in json.load(open(a.json))['data']}
    ours = {}
    for line in open(a.map, errors='replace'):
        p = line.split()
        if len(p) >= 4 and re.fullmatch(r'[0-9a-f]{8}', p[2]):
            ours.setdefault(int(p[2], 16), p[1])
    ps2 = {}
    if os.path.exists(a.ps2):
        for line in open(a.ps2, encoding='utf-8', errors='replace'):
            m = re.match(r'\|\s*0x([0-9a-f]+)\s*\|[^|]*\|\s*([^|]+?)\s*\|[^|]*\|\s*(\w+)', line)
            if m:
                ps2[int(m.group(1), 16)] = (m.group(2), m.group(3))

    sites = {}   # callee -> list of (caller, site, ecx_loaded, setter text)
    for fva, size in funcs:
        if size <= 0:
            continue
        o = fva - BASE
        window = []
        for ins in md.disasm(d[o:o + size], fva):
            if ins.mnemonic == 'call' and ins.op_str.startswith('0x'):
                t = int(ins.op_str, 16)
                loaded, setter = False, ''
                for prev in reversed(window):
                    r, w = acc(prev)
                    if r & ECX and not (w & ECX and prev.op_str.startswith('ecx') and prev.mnemonic in ('mov', 'lea')):
                        break                      # ecx read after its last write: an argument temp, not this
                    if w & ECX:
                        loaded, setter = True, f'{prev.mnemonic} {prev.op_str}'
                        break
                    if prev.mnemonic.startswith('j') or prev.mnemonic in ('call', 'ret'):
                        break
                sites.setdefault(t, []).append((fva, ins.address, loaded, setter))
                window = []
                continue
            window.append(ins)
            if len(window) > a.window:
                window.pop(0)
            if ins.mnemonic.startswith('j') or ins.mnemonic == 'ret':
                window = []

    if a.ps2members:
        ps2_member_mode(a, d, funcs, rec, ours, ps2, sites)
        return
    if a.loose:
        # every non-thiscall callee whose original call sites have ecx loaded (across jumps) and unread
        sizes = dict(funcs)
        for t, ss in sorted(sites.items()):
            e = rec.get(t)
            if not e or not e.get('recomp') or not (0x401000 <= t < 0x51a000):
                continue
            conv = conv_of(ours.get(int(e['recomp'], 16), ''))
            if conv == 'thiscall' or callee_ecx(d, t) == 'READS':
                continue
            for c, site, _, _ in ss:
                st, ra = ecx_at(d, c, site)
                if st.startswith('dead') or st == '?' or ra:
                    continue
                m = rec[c]['matching'] * 100 if c in rec else 0
                print(f'{t:#x} {e["name"]} conv={conv} <- {c:#x}@{site:#x}({m:.2f}%) ecx={st} ps2={ps2.get(t, ("", ""))[0]}')
        return
    if a.reverse:
        # fake members: we declare thiscall, the original callee ignores ecx and its callers never load it
        sizes = dict(funcs)
        rows = []
        for t, ss in sites.items():
            e = rec.get(t)
            if not e or not e.get('recomp') or not (0x401000 <= t < 0x51a000):
                continue
            if conv_of(ours.get(int(e['recomp'], 16), '')) != 'thiscall':
                continue
            if callee_ecx(d, t) != 'IGNORES':
                continue
            states = [(c, site, ecx_at(d, c, site)) for c, site, _, _ in ss]
            fresh = [s for s in states if not s[2][0].startswith('dead') and not s[2][1]]
            if len(fresh) * 2 > len(states):
                continue
            loss = sum((1 - rec[c]['matching']) * sizes.get(c, 0) for c in {s[0] for s in states} if c in rec)
            rows.append((loss, t, e['name'], e['matching'], len(fresh), len(states), ps2.get(t, ('', ''))[0], states))
        rows.sort(key=lambda r: -r[0])
        for loss, t, name, m, nf, ns, p, states in rows:
            print(f'{t:#x} {name} ({m*100:.2f}%) fresh-ecx {nf}/{ns} caller-loss={loss:.0f}B ps2={p}')
            for c, site, (st, ra) in states[:6]:
                print(f'    {c:#x}@{site:#x}({rec[c]["matching"]*100 if c in rec else 0:.2f}%) ecx={st}{" (read after)" if ra else ""}')
        return
    rows = []
    for t, ss in sites.items():
        if a.callee and t != int(a.callee, 16):
            continue
        e = rec.get(t)
        mangled = ours.get(int(e['recomp'], 16), '') if e and e.get('recomp') else ''
        conv = conv_of(mangled) if mangled else 'unpaired'
        loads = [s for s in ss if s[2]]
        if not loads:
            continue
        if conv == 'thiscall' and not a.all:
            continue
        ce = callee_ecx(d, t)
        if ce == 'READS' and not a.all:
            continue
        loss = 0.0
        callers = []
        seen = set()
        for c, site, _, setter in loads:
            ce_ = rec.get(c)
            m = ce_['matching'] if ce_ else 0.0
            sz = next((s for f, s in funcs if f == c), 0)
            if c not in seen:
                loss += (1 - m) * sz
                seen.add(c)
            callers.append(f'{c:#x}@{site:#x}({m*100:.2f}%,{setter})')
        p = ps2.get(t, ('', ''))
        rows.append((loss, t, e['name'] if e else '?', conv, ce, len(loads), len(ss), p, callers))
    rows.sort(key=lambda r: -r[0])
    for loss, t, name, conv, ce, nl, ns, p, callers in rows:
        print(f'{t:#x} {name} conv={conv} callee-ecx={ce} ecx-loaded {nl}/{ns} loss={loss:.0f}B ps2={p[0]} [{p[1]}]')
        for c in callers[:12]:
            print('    ' + c)


if __name__ == '__main__':
    main()
