#!/usr/bin/env python
"""benpredict.py - which source sites can bring a split piece's BENEFIT to a wanted value (rben1, 2026-12-07).

usage:
  python tools/benpredict.py src/unit.cpp --fn 0xADDR --who 'k4#f6' [--want 0] [--variant SPEC NAME]
  python tools/benpredict.py --ledger FILE --who 'k4#f6' --unit src/unit.cpp     # reuse a saved `regsplit --ben` output

The model (read in c2 FUN_10724b25 + FUN_1072200a, measured exact with `regsplit --ben` on 0x4c3540 / 0x4fe700 / probes;
notes/vc6_register_allocation.md "rben1 additions"):
  benefit(piece) = sum over its counted references of cost x 2^depth            (cost 2 for a variable under /O2;
                   a read-modify-write def such as `r += x` counts its def 0)
                 - sum of its ENTRY pseudo-copies (cost x 2^depth, always)
                 - sum of its EXIT pseudo-copies  (cost x 2^depth; in a loop block only when the symbol is in the
                   loop's set, else free)
  benefit < 1 at its pop -> DEFER, then cut at the entry copy / left to the local pass = the original's "store at the def,
  reload at the use" shape. Pieces are made by the cut scan: a cut goes before a reference reached with NO free register
  (a call removes eax/ecx/edx; a coloured range's definition removes its register; the piece's own def restarts the
  set), and at a call that empties the set.
For the coloured piece it prints the ledger and the candidate events that reach --want (default 0):
  DROP-REF   remove one counted reference (same compare width - c2 narrows field tests to bytes);
  CUT        a cut between two consecutive references: both halves get a copy (-cost x 2^depth each); listed when
             BOTH halves end at <= want (then both are DEFERred: def stored, use reloaded). Source event that makes the
             cut: a call between them while every callee-saved register is held by a coloured range, or a coloured
             range defined between them taking the last free register.
  EXTRA-COPY another edge into / out of the piece region (a second exit to a block where the value is still live, or
             a second re-entry after a hole): -cost x 2^depth of that block.
"""
import argparse
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
LED = re.compile(r'blk(\d+)\(d(\d+)\) L(\d+|\?) (.+?) ([+-]\d+)$')


def run_regsplit(a):
    cmd = [sys.executable, os.path.join(HERE, 'regsplit.py'), a.unit, '--fn', a.fn, '--who', a.who, '--ben', '--no-blocks']
    if a.variant:
        cmd += ['--variant'] + a.variant
    return subprocess.run(cmd, capture_output=True, text=True, encoding='latin-1').stdout


def pieces(text, who):
    out = []
    lines = text.splitlines()
    for i, l in enumerate(lines):
        m = re.match(r'\s*#(\d+) id=(\w+) (\S+)\s+(\(.*?\))?\s*(R\d+ blk \d+\.\.\d+ pri -?\d+ ben (-?\d+) refs \d+)?.*->\s*(.*)$', l)
        if not m or who not in m.group(3):
            continue
        led = []
        if i + 1 < len(lines) and 'BEN LEDGER' in lines[i + 1]:
            body = lines[i + 1].split('):', 1)[1]
            for e in body.split(';'):
                mm = LED.search(e.strip())
                if mm:
                    led.append(dict(blk=int(mm.group(1)), d=int(mm.group(2)),
                                    line=int(mm.group(3)) if mm.group(3) != '?' else 0,
                                    kind=mm.group(4), ch=int(mm.group(5))))
        out.append(dict(n=int(m.group(1)), how=m.group(4) or '', ben=int(m.group(6)) if m.group(6) else None,
                        fate=m.group(7).strip(), led=led, head=l.strip()))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('--fn')
    ap.add_argument('--who', required=True)
    ap.add_argument('--want', type=int, default=0)
    ap.add_argument('--variant', nargs=2)
    ap.add_argument('--ledger', help='saved regsplit --ben output instead of a compile')
    a = ap.parse_args()
    text = open(a.ledger, encoding='latin-1').read() if a.ledger else run_regsplit(a)
    src = open(a.unit, encoding='latin-1').read().splitlines()
    ps = pieces(text, a.who)
    if not ps:
        sys.exit('benpredict: no piece of %s in the trace' % a.who)
    regs = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp')
    for p in ps:
        if p['fate'].split()[0] not in regs or p['ben'] is None:
            continue
        led = p['led']
        refs = [e for e in led if e['kind'] in ('def', 'use')]
        need = p['ben'] - a.want
        print('PIECE %s' % p['head'])
        print('  ledger: %s' % '; '.join('L%d %s %+d' % (e['line'], e['kind'], e['ch']) for e in led))
        print('  benefit %d, want <= %d: need -%d' % (p['ben'], a.want, need))
        if need <= 0:
            print('  already at or below the wanted benefit')
            continue
        for e in refs:
            if e['ch'] >= need:
                print('  DROP-REF  L%d %s (%+d) -> ben %d   | %s' % (e['line'], e['kind'], e['ch'], p['ben'] - e['ch'],
                                                                 src[e['line'] - 1].strip() if 0 < e['line'] <= len(src) else ''))
        # cuts between consecutive references (ledger order = block order, which is the walk order)
        for i in range(len(led) - 1):
            if led[i]['kind'] not in ('def', 'use') or not any(x['kind'] in ('def', 'use') for x in led[i + 1:]):
                continue
            nxt = next(j for j in range(i + 1, len(led)) if led[j]['kind'] in ('def', 'use'))
            hole = any('ENTRY' in led[j]['kind'] for j in range(i + 1, nxt))   # the region already re-enters here
            w = 0 if hole else 2 * (1 << led[nxt]['d'])                       # a new cut adds one copy to each half
            mid = led[i + 1:nxt]
            h1 = sum(e['ch'] for e in led[:i + 1]) - w + sum(e['ch'] for e in mid if 'EXIT' in e['kind'])
            h2 = sum(e['ch'] for e in led[nxt:]) - w + sum(e['ch'] for e in mid if 'ENTRY' in e['kind'])
            if h1 <= a.want or h2 <= a.want:
                l0, l1 = led[i]['line'], led[nxt]['line']
                what = ('both DEFER: store at def, reload at use' if h1 <= a.want and h2 <= a.want else
                        'the %s half DEFERs (reloaded at its use / stored at its def), the other keeps a register' %
                        ('late' if h2 <= a.want else 'early'))
                print('  CUT       between L%d and L%d -> halves ben %d / %d (%s)' % (l0, l1, h1, h2, what))
                for ln in range(l0, l1 + 1):
                    if 0 < ln <= len(src):
                        print('              %5d | %s' % (ln, src[ln - 1].rstrip()))
                print('            event: a call evaluated after L%d\'s reference and before L%d\'s while every '
                      'callee-saved register is held, or a range coloured in the last free register defined there' % (l0, l1))
        ws = sorted({2 * (1 << e['d']) for e in refs})
        if any(w >= need for w in ws):
            print('  EXTRA-COPY one more charged exit / entry edge of a block at depth with 2x2^d >= %d (a second exit to a '
                  'block where the value is still live, a second re-entry after the hole)' % need)


if __name__ == '__main__':
    main()
