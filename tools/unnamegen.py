#!/usr/bin/env python
"""unnamegen.py - variant generator for rule LP4: un-name (or name) block-local values (fx2, 2026-11-29)

  python tools/unnamegen.py src/unit.cpp 0xADDR --out SPEC.py [--max-uses N]
  then: python tools/decdist.py 0xADDR --variant SPEC.py      (local-pass decision distance)
        python tools/fscore.py 0xADDR --variant SPEC.py       (bytes)

Rule LP4 (0x403bf0 92.86 -> 100): a NAMED local that is defined once by a pure expression and read two or more times
(`sModelGroup* group = &model->m_groups[i];` + `group->a`, `group->b`) is a variable of c2's GLOBAL register pass; its
defining temporary coalesces with it and takes NO round-robin step in the local pass. Spelled out at every use
(`model->m_groups[i].a`, `model->m_groups[i].b`) c2's CSE makes ONE block-local temporary for the shared address,
which IS a round-robin step (and, where a global value is live in the cursor's register, a busy skip = two steps).
Bytes of the code itself are the same; only the scratch rotation after that point moves. ilsolve's E4 `unname`
handles only single-read locals and E7 `dupread` leaves the local named, so neither reaches this.

Generated variants (fscore variant spec, whole function replaced):
  u_<name>_<line>   one declaration `T name = EXPR;` removed, every read in its block replaced by EXPR
                    (`&a[i]` + `name->m` becomes `a[i].m`)
  U_<name>          every declaration with the same name AND expression text at once (twin loops: 0x403bf0 needs
                    both; each alone scores BELOW the base in bytes, only the decision distance shows the progress)
  ALL               all of them
A declaration qualifies when: one declarator with an initialiser, no call in the initialiser, the name is never
written again / address-taken / passed by reference syntax (`&name`), and it is read at least once in its block.
Textual tool: it does not prove legality (a store between two reads that changes EXPR's inputs changes meaning);
check `equiv` on anything that lands.
"""
import argparse
import os
import re
import sys

DECL = re.compile(r'^(\s*)((?:const\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_]\w*(?:\s*[\*&]+\s*|\s+))([A-Za-z_]\w*)\s*=\s*(.+);\s*$')
NOTTYPE = {'return', 'delete', 'else', 'goto', 'case', 'new', 'throw'}


def func_text(path, addr):
    s = open(path, encoding='latin-1', newline='').read().replace('\r\n', '\n')
    a = s.index('// FUNCTION: LEGORACERS2 %s' % addr)
    b = s.index('\n}\n', a) + 3
    return s[a:b]


def block_end(lines, i):
    """index of the line that closes the block holding line i"""
    depth = 0
    for j in range(i + 1, len(lines)):
        for ch in lines[j]:
            if ch == '{':
                depth += 1
            elif ch == '}':
                depth -= 1
                if depth < 0:
                    return j
    return len(lines)


def candidates(lines, max_uses):
    out = []
    for i, ln in enumerate(lines):
        m = DECL.match(ln)
        if not m:
            continue
        typ, name, expr = m.group(2).strip(), m.group(3), m.group(4).strip()
        if typ.split()[0] in NOTTYPE or re.search(r'[A-Za-z_]\w*\s*\(', expr) or '?' in expr or ',' in expr:
            continue
        end = block_end(lines, i)
        body = '\n'.join(lines[i + 1:end])
        w = re.escape(name)
        if re.search(r'\b%s\b\s*(=(?!=)|\+=|-=|\*=|/=|\|=|&=|\^=|<<=|>>=|\+\+|--)' % w, body):
            continue
        if re.search(r'(\+\+|--|&)\s*%s\b' % w, body):
            continue
        uses = len(re.findall(r'(?<![\.>\w])%s\b' % w, body))
        if uses < 1 or uses > max_uses:
            continue
        out.append(dict(i=i, end=end, name=name, expr=expr, uses=uses, isref='&' in m.group(2)))
    return out


def subst(lines, c):
    name, expr = c['name'], c['expr']
    simple = re.match(r'^[\w\.\[\]]+(?:->[\w\.\[\]]+)*$', expr) is not None
    par = expr if simple else '(' + expr + ')'
    res = list(lines)
    for j in range(c['i'] + 1, c['end']):
        t = res[j]
        if t is None:
            continue
        if expr.startswith('&') and not c['isref']:
            t = re.sub(r'(?<![\.>\w])%s->' % re.escape(name), lambda _m: expr[1:].strip() + '.', t)
        if c['isref']:
            t = re.sub(r'(?<![\.>\w])%s\b' % re.escape(name), lambda _m: par, t)
        else:
            t = re.sub(r'(?<![\.>\w])%s\b' % re.escape(name), lambda _m: par, t)
        res[j] = t
    res[c['i']] = None
    return res


def apply(lines, cs):
    res = list(lines)
    for c in sorted(cs, key=lambda c: -c['i']):     # inner / later first so line indexes stay valid
        res = subst(res, c)
    return '\n'.join(x for x in res if x is not None)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('addr')
    ap.add_argument('--out', required=True)
    ap.add_argument('--max-uses', type=int, default=6)
    a = ap.parse_args()
    full = func_text(a.unit, a.addr)
    lines = full.split('\n')
    cs = candidates(lines, a.max_uses)
    var = {}
    for c in cs:
        var['u_%s_%d' % (c['name'], c['i'])] = apply(lines, [c])
    groups = {}
    for c in cs:
        groups.setdefault((c['name'], c['expr']), []).append(c)
    for (name, _), g in groups.items():
        if len(g) > 1:
            var['U_%s' % name] = apply(lines, g)
    if len(cs) > 1:
        var['ALL'] = apply(lines, cs)
    with open(a.out, 'w', encoding='latin-1', newline='\n') as f:
        f.write('# generated by tools/unnamegen.py %s %s\n' % (a.unit, a.addr))
        f.write('FULL = %r\n' % full)
        f.write('VARIANTS = {\n')
        for k, v in var.items():
            if v != full:
                f.write('    %r: [(FULL, %r)],\n' % (k, v))
        f.write('}\n')
    print('%s: %d candidates, %d variants -> %s' % (a.addr, len(cs), len(var), a.out))
    for c in cs:
        print('  line +%d  %s = %s  (%d reads)' % (c['i'], c['name'], c['expr'], c['uses']))
    return 0


if __name__ == '__main__':
    sys.exit(main())
