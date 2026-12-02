#!/usr/bin/env python
"""ivanchor.py - show which induction pointer c2 keeps in each loop of a function (rule IVM, ivb1 2026-12-02).

  python tools/ivanchor.py SRC.cpp --fn NAME [--against OTHER.cpp]

c2's IV-merge pass FUN_10746a2f (c2.dll) walks the loop's derived induction variables (one per strength-reduced
address `p + K`, plus the pointer itself) and merges every pair with a constant difference: it pops the first IV P
of its list and scans the rest; for each compatible Q, if uses(Q) < uses(P) then Q is rewritten as P + d, else P is
rewritten as Q - d and P is dropped (so on a TIE the LATER one survives). The survivor absorbs the uses and wins
the remaining merges. Uses = length of the IV symbol's list at +0x50 (FUN_10748e8b): the loads through that field
address + 1. The list order is the order of the IV increment tuples in the loop body = the order of each field's
LAST use in the loop body (IL order, after operand canonicalisation).

Output per loop (c2 loop record): every merge `elim = kept + d` in order, with the use counts of the pair at the
time, so `d` says where the eliminated field sits relative to the kept one. The final survivor is the anchor:
the field the loop's stepped register points at (`lea r,[p+K]` before the loop).
Logged with tools/c2hits.py (breakpoint logger, no single-stepping, ~5 s per compile).

ivf1 2026-12-02 additions - the ANCHOR as emitted, original vs ours, from the two executables:
  python tools/ivanchor.py [SRC.cpp] --fn NAME [--orig 0xADDR] [--struct CLASS] [--no-merges]
  python tools/ivanchor.py --batch FILE [--no-merges]     FILE lines: `0xADDR unit.cpp Name [Struct]` (# comments ok)
The function is found by its `// FUNCTION: LEGORACERS2 0xADDR` annotation (SRC + --fn) or --orig. Both listings (the
original exe; our build/LEGORacers2.exe, address from build/reccmp.json - run tools/cmp.sh first, so "ours" is the
LAST BUILD, not SRC if SRC is an unbuilt variant) are disassembled and every back-edge loop is analysed.
A STEPPED REGISTER is a register that is both a memory base `[r+K]` in the loop and changed by add/sub/inc/dec there.
Per register: step, the anchor `lea r,[base+OFF]` found before the loop (OFF = the anchor field offset; "-" if r is
loaded another way) and the offsets K of every access `[r+K]` (K may be negative); accessed fields = OFF+K.
With --struct CLASS (a class/struct from src/*.h; simple parser: base, vptr, scalars, nested structs, arrays) offsets
are named `m_x@+0x8` (taken modulo the struct size). Loops are paired by order; verdict per loop:
  MATCH   same anchor OFF, step and K set       ANCHOR  same accessed fields, other anchor OFF (the IVM question)
  FIELDS  different accessed fields / anchors unknown     SHAPE  different number of loops or stepped registers
Only stepped-register loops are listed (loops that index with `[r+idx*4]` or count only, have none). The merge list
(`[uses(P)/uses(Q)] d`, needs the c2 logger) is printed unless --no-merges.
"""
import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import c2hits  # noqa: E402
import firstdiff as fd  # noqa: E402

BPS = ['10746ad7 edi+0:1',      # P popped; eax = uses(P)
       '10746b5b esi+0:1',      # Q scanned; eax = uses(Q)
       '10754627 [esp+8]+0x18:1']  # merge: ecx = loop, edx = eliminated, [esp+4] = kept, diff = elim - kept


def merges(src, fn):
    _, lines, _ = c2hits.run(src, [], BPS, fn)
    out, p, q = {}, None, None
    for l in lines:
        m = re.match(r'BP ([0-9a-f]+) \d+ eax=([0-9a-f]+) .*?ecx=([0-9a-f]+) edx=([0-9a-f]+)', l)
        if not m:
            continue
        a, eax, ecx, edx = m.group(1), int(m.group(2), 16), m.group(3), m.group(4)
        if a == '10746ad7':
            p, q = eax, None
        elif a == '10746b5b':
            q = eax
        else:
            d = int(l.rsplit(' ', 1)[1], 16)
            d = d - (1 << 32) if d >= 1 << 31 else d
            out.setdefault(ecx, []).append((p, q, d))
    return list(out.values())


def show(src, fn):
    print('== %s' % src)
    for i, ms in enumerate(merges(src, fn)):
        print('  loop %d: %s' % (i, '  '.join('[%s/%s] %+d' % (pp, qq, d) for pp, qq, d in ms)))


# ------------------------------------------------------------------ anchors from the executables
MEM = re.compile(r'\[([^\]]*)\]')


def parse_mem(ops):
    """memory operands without index -> [(basereg, K)]"""
    out = []
    for m in MEM.finditer(ops):
        t = m.group(1).replace(' ', '')
        mm = re.fullmatch(r'(e[a-z]{2})(?:([+-])(0x[0-9a-f]+|\d+))?', t)
        if mm:
            k = int(mm.group(3), 0) if mm.group(3) else 0
            out.append((mm.group(1), -k if mm.group(2) == '-' else k))
    return out


def loops_of(ins):
    """back-edge loops -> sorted [(head_index, tail_index)]"""
    idx = {i.va: n for n, i in enumerate(ins)}
    out = {}
    for n, i in enumerate(ins):
        if i.tgt is not None and i.mn.startswith('j') and i.tgt <= i.va and i.tgt in idx:
            h = idx[i.tgt]
            out[h] = max(out.get(h, 0), n)
    ls = sorted(out.items())
    # innermost loops only: an enclosing loop would repeat the inner loop's registers
    return [(h, t) for h, t in ls if not any(h2 != h and h <= h2 and t2 <= t for h2, t2 in ls)]


def analyse_loop(ins, h, t):
    body = ins[h:t + 1]
    steps, bases = {}, {}
    for i in body:
        if i.mn != 'lea':
            for r, k in parse_mem(i.ops):
                bases.setdefault(r, set()).add(k)
        m = re.fullmatch(r'(e[a-z]{2}), (0x[0-9a-f]+|\d+)', i.ops)
        if i.mn in ('add', 'sub') and m:
            v = int(m.group(2), 0)
            steps[m.group(1)] = steps.get(m.group(1), 0) + (v if i.mn == 'add' else -v)
        elif i.mn in ('inc', 'dec') and re.fullmatch(r'e[a-z]{2}', i.ops):
            steps[i.ops] = steps.get(i.ops, 0) + (1 if i.mn == 'inc' else -1)
    res = []
    for r, ks in bases.items():
        if r in steps and r not in ('esp', 'ebp'):
            anchor, abase = None, None
            for j in range(h - 1, max(h - 80, -1), -1):
                if ins[j].ops.split(',')[0] == r and ins[j].mn in ('lea', 'mov', 'xor', 'pop', 'movzx', 'movsx'):
                    m = re.fullmatch(r'%s, \[(e[a-z]{2}) ([+-]) (0x[0-9a-f]+|\d+)\]' % r, ins[j].ops) \
                        if ins[j].mn == 'lea' else None
                    if m:
                        anchor = int(m.group(3), 0) * (-1 if m.group(2) == '-' else 1)
                        abase = m.group(1)
                    break
            res.append({'reg': r, 'step': steps[r], 'anchor': anchor, 'abase': abase, 'ks': sorted(ks)})
    res.sort(key=lambda d: (d['step'], d['anchor'] is None, d['anchor'] or 0, d['ks']))
    return res


# ------------------------------------------------------------------ struct field names (best-effort header parser)
SCALAR = {'int': 4, 'unsigned': 4, 'float': 4, 'long': 4, 'short': 2, 'char': 1, 'bool': 1, 'double': 8,
          'DWORD': 4, 'WORD': 2, 'BYTE': 1, 'size_t': 4}
_CLS = {}


def _classes():
    if _CLS:
        return _CLS
    for f in sorted(os.listdir(os.path.join(fd.ROOT, 'src'))):
        if not f.endswith('.h'):
            continue
        txt = open(os.path.join(fd.ROOT, 'src', f), encoding='latin-1').read()
        txt = re.sub(r'/\*.*?\*/', '', re.sub(r'//[^\n]*', '', txt), flags=re.S)
        for m in re.finditer(r'\b(?:class|struct)\s+(\w+)\s*(?::\s*(?:public\s+)?(\w+))?\s*\{', txt):
            d, k = 1, m.end()
            while d and k < len(txt):
                d += (txt[k] == '{') - (txt[k] == '}')
                k += 1
            _CLS.setdefault(m.group(1), (m.group(2), txt[m.end():k - 1]))
    return _CLS


def layout(name):
    """-> (size, [(offset, member, size)]); best effort (4-byte alignment, no bitfields)"""
    cl = _classes()
    if name not in cl:
        return SCALAR.get(name, 4), []
    base, body = cl[name]
    fields, off = [], 0
    if base and base in cl:
        off, bf = layout(base)
        fields += bf
    elif re.search(r'\bvirtual\b', body):
        off = 4
    flat, d = '', 0
    for ch in body:
        if ch == '{':
            d += 1
        elif ch == '}':
            d -= 1
        elif d == 0:
            flat += ch
    for st in flat.split(';'):
        st = re.sub(r'\b(public|private|protected)\s*:', '', st).strip()
        if not st or '(' in st or st.startswith(('typedef', 'friend', 'static', 'enum', 'virtual', 'using')):
            continue
        st = re.sub(r'\b(const|unsigned|signed|struct|class)\b', '', st).strip()
        m = re.match(r'(\w+)\s*(\*?)\s*(.*)$', st)
        if not m:
            continue
        ty, ptr, names = m.groups()
        for nm in names.split(','):
            mm = re.fullmatch(r'(\**)\s*(\w+)\s*(?:\[(\w+)\])?', nm.strip())
            if not mm:
                continue
            star = ptr or mm.group(1)
            sz = 4 if star else (layout(ty)[0] if ty in cl else SCALAR.get(ty, 4))
            n = int(mm.group(3)) if mm.group(3) and mm.group(3).isdigit() else 1
            if sz >= 4:
                off = (off + 3) & ~3
            fields.append((off, mm.group(2), sz))
            off += sz * n
    return (off + 3) & ~3, fields


def field_name(struct, o):
    if not struct:
        return '+0x%x' % o
    size, fs = layout(struct)
    if size:
        o %= size
    best = None
    for off, nm, sz in fs:
        if off <= o:
            best = (off, nm, sz)
    if best is None:
        return '+0x%x' % o
    return '%s@+0x%x' % (best[1], o) if best[0] == o else '%s+%d@+0x%x' % (best[1], o - best[0], o)


def hexs(v):
    return '-0x%x' % -v if v < 0 else '+0x%x' % v


def sig(r):
    return (r['step'], r['anchor'], tuple(r['ks']))


def fmt_reg(r, struct):
    a = '-' if r['anchor'] is None else '%s%s' % (r['abase'], hexs(r['anchor']))
    fa = '' if r['anchor'] is None or not struct else ' (%s)' % field_name(struct, r['anchor'])
    if r['anchor'] is None or not struct:
        ks = ' '.join(hexs(k) for k in r['ks'])
    else:
        ks = ' '.join('%s=%s' % (hexs(k), field_name(struct, r['anchor'] + k)) for k in r['ks'])
    return '%s step %+d anchor %s%s K[%s]' % (r['reg'], r['step'], a, fa, ks)


def compare_loops(lo, lr):
    rows = []
    for n in range(max(len(lo), len(lr))):
        o = lo[n] if n < len(lo) else None
        r = lr[n] if n < len(lr) else None
        if o is None or r is None or len(o) != len(r):
            v = 'SHAPE'
        elif [sig(x) for x in o] == [sig(x) for x in r]:
            v = 'MATCH'
        else:
            fo = sorted(set((x['anchor'] or 0) + k for x in o for k in x['ks']))
            fr = sorted(set((x['anchor'] or 0) + k for x in r for k in x['ks']))
            known = all(x['anchor'] is not None for x in o + r)
            v = 'ANCHOR' if fo == fr and known else 'FIELDS'
        rows.append((n, o, r, v))
    return rows


def lookup(src, fn, orig):
    """-> (orig address, our start address or None)"""
    addr = int(orig, 0) if orig else None
    if addr is None and src:
        last = None
        want = re.compile(r'(?:::|\b)%s\s*\(' % re.escape(fn.split('::')[-1]))
        for ln in open(src, encoding='latin-1').read().split('\n'):
            m = re.search(r'//\s*(?:FUNCTION|STUB):\s*LEGORACERS2\s+(0x[0-9a-f]+)', ln, re.I)
            if m:
                last = m.group(1)
            elif last and want.search(ln):
                addr = int(last, 0)
                break
            elif last and ln.strip() and not ln.strip().startswith('//'):
                last = None
    if addr is None:
        sys.exit('no FUNCTION annotation for %s in %s; pass --orig 0xADDR' % (fn, src))
    data = json.load(open(os.path.join(fd.BUILD, 'reccmp.json')))['data']
    ent = next((e for e in data if e.get('type') == 1 and e['address'] == '0x%x' % addr), None)
    return addr, (int(ent['recomp'], 16) if ent and ent.get('recomp') else None)


_PE = {}


def listing(path, start, end):
    if path not in _PE:
        _PE[path] = fd.load_pe(path)
    pe, d = _PE[path]
    return fd.disasm_func(pe, d, start, end)


def anchors(addr, ours):
    osz = fd.load_sizes(addr) or 0x1000
    io = listing(fd.ORIG_EXE, addr, addr + osz)
    lo = [x for x in (analyse_loop(io, h, t) for h, t in loops_of(io)) if x]
    lr = []
    if ours:
        ir = listing(os.path.join(fd.BUILD, 'LEGORacers2.exe'), ours, fd.our_end(ours))
        lr = [x for x in (analyse_loop(ir, h, t) for h, t in loops_of(ir)) if x]
    return compare_loops(lo, lr)


def report(addr, ours, struct):
    print('== orig 0x%x  ours %s  struct %s' % (addr, '0x%x' % ours if ours else '(not built)', struct or '-'))
    rows = anchors(addr, ours)
    if not rows:
        print('  no pointer-walking loop (no stepped base register) in either listing')
    for n, o, r, v in rows:
        print('  loop %d: %s' % (n, v))
        for tag, side in (('orig', o), ('ours', r)):
            for x in side or []:
                print('    %s %s' % (tag, fmt_reg(x, struct)))


def merges_cells(src, fn):
    try:
        return [' '.join('[%s/%s]%+d' % m for m in ms) for ms in merges(src, fn.split('::')[-1])]
    except Exception as e:  # logger unavailable / compile failed
        return ['(merge log failed: %s)' % e]


def batch(path, nomerges):
    print('| addr | unit | fn | loop | orig (stepped reg: step, anchor lea, K offsets) | ours | verdict | our c2 merges (c2 loop order, all loops; first row only) |')
    print('|---|---|---|---|---|---|---|---|')
    for ln in open(path):
        ln = ln.split('#')[0].strip()
        if not ln:
            continue
        w = ln.split()
        addr, unit, name = int(w[0], 0), w[1], w[2]
        struct = w[3] if len(w) > 3 else None
        try:
            _, ours = lookup(None, name, w[0])
            rows = anchors(addr, ours)
        except Exception as e:
            print('| 0x%x | %s | %s | - | error: %s | | | |' % (addr, unit, name, str(e)[:60]))
            continue
        mg = [] if nomerges or not rows else merges_cells(os.path.join(fd.ROOT, 'src', unit), name)
        if not rows:
            print('| 0x%x | %s | %s | - | - | - | no IV loop | |' % (addr, unit, name))
        for n, o, r, v in rows:
            def cell(side):
                return '<br>'.join(fmt_reg(x, struct) for x in side or []) or '-'
            print('| 0x%x | %s | %s | %d | %s | %s | %s | %s |' % (
                addr, unit, name, n, cell(o), cell(r), v, ' ; '.join('c2 loop %d: %s' % (i, m) for i, m in enumerate(mg)) if n == 0 else ''))
        sys.stdout.flush()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('src', nargs='?')
    ap.add_argument('--fn')
    ap.add_argument('--against')
    ap.add_argument('--orig')
    ap.add_argument('--struct')
    ap.add_argument('--batch')
    ap.add_argument('--no-merges', action='store_true')
    o = ap.parse_args()
    if o.batch:
        return batch(o.batch, o.no_merges)
    if not o.fn and not o.orig:
        ap.error('--fn or --orig required')
    if o.src and o.fn and not o.no_merges:
        show(o.src, o.fn.split('::')[-1])
        if o.against:
            show(o.against, o.fn.split('::')[-1])
    addr, ours = lookup(o.src, o.fn or '', o.orig)
    report(addr, ours, o.struct)


if __name__ == '__main__':
    main()
