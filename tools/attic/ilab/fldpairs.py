"""fldpairs.py ASM [prefix]: per function in a cl listing, the `fld A; fmul|fadd B` pairs with registers mapped to param names (x16r1, lab t61)."""
import re, sys
txt = open(sys.argv[1], errors='replace').read()
pre = sys.argv[2] if len(sys.argv) > 2 else ''
for m in re.finditer(r'^(\?(\w+)@@\S*) PROC NEAR(.*?)ENDP', txt, re.M | re.S):
    name, body = m.group(2), m.group(3)
    if not name.startswith(pre):
        continue
    regs = {}
    for r, p in re.findall(r'mov\s+(e\w\w), DWORD PTR _(\w+)\$', body):
        regs[r] = p.replace('p_', '')
    lines = [l.strip() for l in body.splitlines() if l.strip() and not l.strip().startswith(';')]
    out = []
    def nm(op):
        mm = re.search(r'\[(e\w\w)([+-]\d+)?\]', op)
        if not mm:
            return op.replace('DWORD PTR ', '')
        r = regs.get(mm.group(1), mm.group(1))
        d = int(mm.group(2) or 0)
        return '%s.%s' % (r, 'xyz'[d // 4] if d in (0, 4, 8) else str(d))
    for i, l in enumerate(lines[:-1]):
        n = lines[i + 1]
        if l.startswith('fld') and re.match(r'f(mul|add)\s', n):
            out.append('%s*%s' % (nm(l), nm(n)))
    print('%-10s %s' % (name, ' '.join(out)))
