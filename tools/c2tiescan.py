"""c2tiescan.py (xr21, 2026-12-04) - find register-allocation pops decided by a RANGE-ID TIE, and score flipping them.

  python tools/c2tiescan.py DIR 0xADDR [--max N] [--noforce]
        DIR = a c2replay set (e.g. an ilsolve `sets/<unit>` dir, or _ilout/<w>/set).

Rule (xr21, c2.dll): FUN_10731d21 keeps the colouring priority list sorted by priority (+0x0c, descending) then
+0x40 (unsigned); on a FULL tie the new range goes in FRONT of the equal ones (LIFO). The insertion pass walks the
range hash by id (bucket id & 0x3ff), i.e. in ascending id, so among equal-priority ranges the HIGHEST ID POPS FIRST.
Range ids are recycled LIFO from the free list DAT_107ae038 (FUN_10724a85 pushes, FUN_10723758 pops), so which piece
holds the higher id is decided by symbol count/order upstream (see notes/vc6_register_allocation.md "range-id chain").

For every POP of the function the queue is reconstructed from the ins/pop/FREE log of `c2forcepop.py ids`; a pop is a
TIE when other queued ranges have the same priority and +0x40. Each tie is then forced: the strongest loser (highest
id among the competitors) is re-inserted with priority+1 (c2forcepop force ins:HIT:c=..), and the function is scored.
Output: one line per tie: TIE pop id / pri / competitors / forced score (base score first).
"""
import os, sys, re, subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
FP = os.path.join(HERE, 'c2forcepop.py')


def run(args):
    r = subprocess.run([sys.executable, FP] + args, capture_output=True, text=True)
    return r.stdout


def score(out):
    m = re.search(r'score ([0-9.]+)', out)
    return float(m.group(1)) if m else None


def ties(lines):
    q = {}       # id -> (pri, k40, ins hit)
    out = []
    for l in lines:
        t = l.split()
        if not t:
            continue
        if t[0] == 'ins':
            q[int(t[2], 16)] = (int(t[4]), t[6], int(t[8]))
        elif t[0] == 'pop':
            i, pri, k40 = int(t[2], 16), int(t[4]), t[6]
            q.pop(i, None)
            comp = sorted(j for j, (p, k, h) in q.items() if p == pri and k == k40)
            if comp:
                out.append((int(t[8]), i, pri, k40, [(j, q[j][2]) for j in comp]))
        elif t[0] == 'FREE' and '(edx' not in l:
            q.pop(int(t[2], 16), None)
    return out


def main():
    d, fn = sys.argv[1], sys.argv[2]
    mx = int(sys.argv[sys.argv.index('--max') + 1]) if '--max' in sys.argv else 6
    log = run([d, fn, 'ids']).splitlines()
    tl = ties(log)
    base = None if '--noforce' in sys.argv else score(run([d, fn, 'force']))
    print('%s base %s ties %d' % (fn, base, len(tl)))
    for n, (hit, i, pri, k40, comp) in enumerate(tl):
        byid = all(i > j for j, h in comp)
        s = ''
        if n < mx and base is not None:
            j, h = comp[-1]
            s = ' forced(%x ins:%d c=%x) %s' % (j, h, pri + 1, score(run([d, fn, 'force', 'ins:%d:c=%x' % (h, (pri + 1) & 0xffffffff)])))
        print('TIE pop-hit %d id %x pri %d k40 %s %s competitors %s%s' % (
            hit, i, pri, k40, 'decided-by-id' if byid else 'LIFO-not-id', ' '.join('%x' % j for j, h in comp), s))


main()
