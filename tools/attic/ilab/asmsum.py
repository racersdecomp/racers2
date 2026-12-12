"""asm summary per function: instruction count, calls. usage: python asmsum.py FILE.asm [PREFIX] [--full NAME]"""
import re, sys
txt = open(sys.argv[1], errors='replace').read()
pre = sys.argv[2] if len(sys.argv) > 2 and not sys.argv[2].startswith('--') else ''
full = sys.argv[sys.argv.index('--full') + 1] if '--full' in sys.argv else None
for m in re.finditer(r'^(\S+)\s+PROC NEAR.*?$(.*?)^\1\s+ENDP', txt, re.M | re.S):
    name = m.group(1)
    short = re.sub(r'^\?+([A-Za-z0-9_]+)@.*', r'\1', name)
    if pre and not short.startswith(pre): continue
    ins = [l.strip() for l in m.group(2).splitlines() if l.startswith('\t') and not l.strip().startswith(';') and l.strip()]
    ins = [re.sub(r'\s*;.*', '', i) for i in ins if not i.startswith('npad')]
    calls = [re.sub(r'^\?+([A-Za-z0-9_]+)@.*', r'\1', i.split()[-1]) for i in ins if i.startswith('call')]
    print('%-18s %3d ins  calls: %s' % (short, len(ins), ' '.join(calls) or '-'))
    if full and short == full:
        for i in ins: print('      ' + i)
