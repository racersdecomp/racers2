#!/usr/bin/env python
"""reorder_unit: put the function definitions of one .cpp into the original's address order, and prove that the
reordering changed nothing but the order (lay6, notes/layout_rules.md section 4).

  python tools/reorder_unit.py sort SRC.cpp OUT.cpp     write a reordered copy (never edits SRC)
  python tools/reorder_unit.py check A.obj B.obj        compare the object of SRC with the object of OUT
  python tools/reorder_unit.py --selftest

sort: the file is cut at every top-level `// FUNCTION:` / `// STUB:` annotation. A chunk is the annotated definition
plus the top-level text that PRECEDES it (helper structs, constants, inline helpers are written just before their
first user, so they travel with it). Chunks are sorted by annotated address; the text before the first annotation
and after the last definition stays. Because cl /O2 emits an out-of-line function where it is defined (rule C1),
the object then has them in the original's order.

check (exit status 1 when a line marked FAIL is printed):
  - every function has the same bytes (relocation fields masked) and the same relocation targets      FAIL if not
  - the set of functions and of data COMDATs (strings, floats, vtables) is the same                    FAIL if not
  - the names of the $E / $S initialiser symbols are the same (static_layout D35-D38)                  FAIL if not
  - symbols and offsets of the plain .data / .bss / .rdata sections are the same                       FAIL if not
  - order of the data COMDATs: reported (CHANGED is expected when a moved function is the first user of a string or
    float; whether the new order is the original's is judged by the DATA lines of tools/layoutscore.py)
What it cannot see: a definition that does not compile at its new place (a table or helper defined later in the file);
the compiler says so, and that unit needs a hand edit.
"""
import re
import struct
import sys

ANN = re.compile(r'//\s*(FUNCTION|STUB):\s*LEGORACERS2\s+0x([0-9a-fA-F]+)')
BS = chr(92)
STR = re.compile('"(' + BS + BS + '.|[^"' + BS + BS + '])*"')
CHR = re.compile("'(" + BS + BS + ".|[^'" + BS + BS + "])'")


def _code(ln):
    c = re.sub(r'//.*', '', ln)
    return CHR.sub("' '", STR.sub('""', c))


def sort_source(text):
    """-> (new text, number of functions, number that changed position)"""
    src = text.split('\n')
    depth, dep = 0, []
    for ln in src:
        dep.append(depth)
        c = _code(ln)
        depth += c.count('{') - c.count('}')
    segs, cur, i, n = [], [], 0, len(src)
    while i < n:
        m = ANN.search(src[i])
        if m and dep[i] == 0:
            lead = []
            while cur and cur[-1].lstrip().startswith('//') and not ANN.search(cur[-1]):
                lead.insert(0, cur.pop())
            if cur:
                segs.append(('x', None, cur))
                cur = []
            j, opened, d = i, False, 0
            while j < n:
                c = _code(src[j])
                d += c.count('{') - c.count('}')
                opened = opened or '{' in c
                j += 1
                if (opened and d == 0) or (not opened and c.strip().endswith(';')):
                    break
            segs.append(('f', int(m.group(2), 16), lead + src[i:j]))
            i = j
        else:
            cur.append(src[i])
            i += 1
    if cur:
        segs.append(('x', None, cur))
    head, chunks, pend = None, [], []
    for kind, addr, lines in segs:
        if kind == 'x':
            pend += lines
        else:
            if head is None:
                head, pend = pend, []
            chunks.append((addr, len(chunks), pend + lines))
            pend = []
    new = sorted(chunks)
    moved = sum(1 for a, b in zip(chunks, new) if a[1] != b[1])
    out = (head or []) + [l for c in new for l in c[2]] + pend
    return '\n'.join(out), len(chunks), moved


def load_obj(path):
    d = open(path, 'rb').read()
    nsect = struct.unpack_from('<H', d, 2)[0]
    sp, ns = struct.unpack_from('<II', d, 8)
    st = sp + ns * 18

    def nm(raw):
        if raw[:4] == b'\0\0\0\0':
            o = struct.unpack_from('<I', raw, 4)[0]
            return d[st + o:d.index(b'\0', st + o)].decode('latin-1')
        return raw.rstrip(b'\0').decode('latin-1')

    secs = []
    for k in range(nsect):
        o = 20 + k * 40
        size, raw, rel = struct.unpack_from('<III', d, o + 16)
        nrel = struct.unpack_from('<H', d, o + 32)[0]
        fl = struct.unpack_from('<I', d, o + 36)[0]
        secs.append(dict(i=k + 1, name=nm(d[o:o + 8]), size=size, raw=raw, rel=rel, nrel=nrel, fl=fl, syms=[]))
    symn, i = {}, 0
    while i < ns:
        o = sp + i * 18
        v, sec, _t, c, a = struct.unpack_from('<IhHBB', d, o + 8)
        n = nm(d[o:o + 8])
        symn[i] = n
        if 0 < sec <= nsect and c in (2, 3) and n != secs[sec - 1]['name']:
            secs[sec - 1]['syms'].append((v, n))
        i += 1 + a
    num = re.compile(r'^(\$SG|\$L|\$T|__ehfuncinfo\$|__unwindtable\$|__ehhandler\$|__unwindfunclet\$|__catch\$)\d*')

    def norm(n):            # compiler-numbered local labels: the number follows the order of emission
        return n if n.startswith('?') else num.sub(lambda m: m.group(1) + '#', n)

    funcs, order, data, plain = {}, [], [], {}
    for s in secs:
        if s['name'].startswith('.debug') or not s['syms']:
            continue
        zero = [n for v, n in s['syms'] if v == 0]
        key = zero[0] if zero else s['syms'][0][1]
        if s['fl'] & 0x20:
            b = bytearray(d[s['raw']:s['raw'] + s['size']]) if s['raw'] else bytearray()
            rl = []
            for k in range(s['nrel']):
                va, si, ty = struct.unpack_from('<IIH', d, s['rel'] + k * 10)
                b[va:va + 4] = b'\0\0\0\0'
                rl.append((va, ty, norm(symn.get(si, '?'))))
            funcs[norm(key) if s['fl'] & 0x1000 else '%s<plain %d>' % (key, s['i'])] = (bytes(b), tuple(rl))
            order.append(key)
        elif s['fl'] & 0x1000:
            data.append(key)
        else:
            plain.setdefault(s['name'], []).extend(sorted((v, norm(n)) for v, n in s['syms']))
    return dict(funcs=funcs, order=order, data=data, plain=plain)


def check(a, b):
    """-> (lines, failed)"""
    out, bad = [], False
    fa, fb = a['funcs'], b['funcs']
    diff = [k for k in fa if k in fb and fa[k] != fb[k]]
    only = sorted(set(fa) ^ set(fb))
    out.append('functions %d vs %d: identical %d, different %d, on one side only %d%s' % (
        len(fa), len(fb), sum(1 for k in fa if k in fb and fa[k] == fb[k]), len(diff), len(only),
        '  FAIL' if diff or only else ''))
    for k in diff:
        out.append('  differs (%s): %s' % ('bytes' if fa[k][0] != fb[k][0] else 'relocation targets', k))
    for k in only:
        out.append('  one side only: %s' % k)
    bad = bad or bool(diff or only)
    out.append('code section order: %s' % ('same' if a['order'] == b['order'] else 'changed'))
    if sorted(a['data']) != sorted(b['data']):
        out.append('data COMDAT set differs  FAIL')
        bad = True
    elif a['data'] != b['data']:
        k = next(i for i, (x, y) in enumerate(zip(a['data'], b['data'])) if x != y)
        out.append('data COMDAT order CHANGED from index %d of %d (judge with layoutscore DATA lines)' % (k, len(a['data'])))
    else:
        out.append('data COMDAT order: same (%d)' % len(a['data']))
    ea = [x for x in a['order'] if x.startswith('_$E')]
    eb = [x for x in b['order'] if x.startswith('_$E')]
    if sorted(ea) != sorted(eb):
        out.append('$E initialiser names differ  FAIL')
        bad = True
    else:
        out.append('$E initialiser names: same set (%d), order %s' % (len(ea), 'same' if ea == eb else 'changed'))
    for n in sorted(set(a['plain']) | set(b['plain'])):
        if a['plain'].get(n) != b['plain'].get(n):
            out.append('plain section %s: symbols or offsets differ  FAIL' % n)
            bad = True
    return out, bad


def selftest():
    src = '\n'.join([
        '#include "x.h"', '',
        '// FUNCTION: LEGORACERS2 0x402000', 'void B()', '{', '\tif (g) { g = \'}\'; }', '}', '',
        'struct sHelper { int a; };', '',
        '// comment of A', '// FUNCTION: LEGORACERS2 0x401000', 'void A()', '{', '\tsHelper h; Use("}{");', '}', '',
        '// STUB: LEGORACERS2 0x401800', 'void C();', '', 'int g_tail;'])
    new, n, moved = sort_source(src)
    assert n == 3 and moved == 3, (n, moved)
    order = [m.group(2) for m in ANN.finditer(new)]
    assert order == ['401000', '401800', '402000'], order
    assert new.index('struct sHelper') < new.index('void A()') < new.index('void C();') < new.index('void B()')
    assert new.startswith('#include "x.h"') and new.rstrip().endswith('int g_tail;')
    assert sorted(new.split('\n')) == sorted(src.split('\n'))
    x = dict(funcs={'f': (b'\x90', ()), 'g': (b'\xc3', ())}, order=['f', 'g'], data=['s1', 's2'], plain={})
    y = dict(funcs={'f': (b'\x90', ()), 'g': (b'\xc3', ())}, order=['g', 'f'], data=['s2', 's1'], plain={})
    lines, bad = check(x, y)
    assert not bad and any('CHANGED' in l for l in lines)
    y['funcs']['g'] = (b'\xcc', ())
    assert check(x, y)[1]
    print('reorder_unit selftest OK')


def main():
    a = sys.argv[1:]
    if a == ['--selftest']:
        selftest()
    elif len(a) == 3 and a[0] == 'sort':
        new, n, moved = sort_source(open(a[1]).read())
        open(a[2], 'w').write(new)
        print('%s: %d annotated definitions, %d at a new position -> %s' % (a[1], n, moved, a[2]))
    elif len(a) == 3 and a[0] == 'check':
        lines, bad = check(load_obj(a[1]), load_obj(a[2]))
        print('\n'.join(lines))
        sys.exit(1 if bad else 0)
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
