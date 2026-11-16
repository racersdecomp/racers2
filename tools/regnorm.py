#!/usr/bin/env python
"""regnorm.py - is the rest of a function's diff ONLY register choice / stack-slot choice / order?

usage: python tools/regnorm.py 0xADDR [0xADDR ...] [-s] [-v]   # runs tools/diff.sh itself (last build, no rebuild)
       python tools/regnorm.py diff.txt [-s] [-v]               # a saved tools/diff.sh / cmp.sh 0xADDR output
       tools/diff.sh 0xADDR | python tools/regnorm.py - [-s] [-v]
  -s   also normalise [reg +- 0xN] / [esp + 0xN] displacements (stack slots / frame offsets; also member offsets)
  -v   print every non-equal block of the normalised sequences (orig | ours)

Rebuilds the original's and our instruction lists from the reccmp diff ('-' = orig only, '+' = ours only, rest
both), replaces every register name by R (and, with -s, displacements of register-relative operands by S), drops
jump/call targets, then compares as MULTISETS and as SEQUENCES.
Reading: "multiset: orig-only 0, ours-only 0" = only register choice (with -s: and slot choice) and instruction order
are left -> the function's residue is register assignment, record it for reg1 and stop (big_brief batch mode).
Non-zero counts list the instructions that are really different (shape / expression / constant differences).
(from agent L1's scr/regnorm.py; packaged by L1b)
"""
import difflib
import os
import re
import subprocess
import sys
from collections import Counter

R = re.compile(r'\b(eax|ebx|ecx|edx|esi|edi|ebp|al|bl|cl|dl|ah|ch|dh|bh|ax|cx|dx|bx|si|di)\b')


def parse(lines):
    orig, ours = [], []
    for line in lines:
        m = re.match(r'^(0x[0-9a-f]+|\s*) : ([-+]?)(.*)$', line.rstrip('\r\n'))
        if not m:
            continue
        kind, ins = m.group(2), m.group(3).split('\t')[0].strip()
        if not ins or ins.startswith('Jump table') or ins.startswith('start +') or ins.startswith('-start'):
            continue
        if kind != '+':
            orig.append(ins)
        if kind != '-':
            ours.append(ins)
    return orig, ours


def norm(s, slots):
    s = R.sub('R', s)
    if slots:
        s = re.sub(r'\[(R|esp) ([-+]) (0x[0-9a-f]+|\d+)\]', r'[\1 \2 S]', s)
    s = re.sub(r'(j[a-z]+|jmp|call) -?0x[0-9a-f]+', r'\1 X', s)
    return s


def report(title, lines, slots, verbose):
    orig, ours = parse(lines)
    if not orig and not ours:
        print('%s: no diff lines (100%% match, or nothing printed - try DIFF_ALL=1)' % title)
        return
    a = [norm(x, slots) for x in orig]
    b = [norm(x, slots) for x in ours]
    print('%s: orig %d ours %d instructions' % (title, len(a), len(b)))
    ca, cb = Counter(a), Counter(b)
    print('multiset: orig-only %d, ours-only %d' % (sum((ca - cb).values()), sum((cb - ca).values())))
    for k, v in sorted((ca - cb).items()):
        print('  - %dx %s' % (v, k))
    for k, v in sorted((cb - ca).items()):
        print('  + %dx %s' % (v, k))
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    print('sequence ratio after normalisation: %.3f' % sm.ratio())
    if verbose:
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            if op != 'equal':
                print(op, a[i1:i2], '|', b[j1:j2])


def main():
    args = [x for x in sys.argv[1:] if not x.startswith('-') or x == '-']
    slots, verbose = '-s' in sys.argv, '-v' in sys.argv
    if not args:
        print(__doc__.strip().split('\n\n')[0])
        sys.exit(2)
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    for a in args:
        if a == '-':
            report('stdin', sys.stdin.read().splitlines(), slots, verbose)
        elif re.match(r'^(0x)?[0-9a-fA-F]+$', a) and not os.path.exists(a):
            out = subprocess.run(['bash', os.path.join(root, 'tools', 'diff.sh'), a], capture_output=True,
                                 text=True, errors='replace').stdout
            report(a, out.splitlines(), slots, verbose)
        else:
            report(a, open(a, errors='replace').read().splitlines(), slots, verbose)


if __name__ == '__main__':
    main()
