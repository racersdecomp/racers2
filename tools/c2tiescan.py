"""c2tiescan.py (xr21, 2026-12-04) - find register-allocation pops decided by a RANGE-ID TIE, and score flipping them.

  python tools/c2tiescan.py DIR 0xADDR [--max N] [--skip K] [--noforce]
        forces ties K .. K+N-1 (default 0..5); about 20 s per forced tie on a 2-10 KB function.
        DIR = a c2replay set (e.g. an ilsolve `sets/<unit>` dir, or _ilout/<w>/set).

Rule (xr21, c2.dll): FUN_10731d21 keeps the colouring priority list sorted by priority (+0x0c, descending) then
+0x40 (unsigned); on a FULL tie the new range goes in FRONT of the equal ones (LIFO). The insertion pass walks the
range hash by id (bucket id & 0x3ff), i.e. in ascending id, so among equal-priority ranges the HIGHEST ID POPS FIRST.
Range ids are recycled LIFO from the free list DAT_107ae038 (FUN_10724a85 pushes, FUN_10723758 pops), so which piece
holds the higher id is decided by symbol count/order upstream (see notes/vc6_register_allocation.md "range-id chain").

For every POP of the function the queue is reconstructed from the ins/pop/FREE log of `c2forcepop.py ids`; a pop is a
TIE when other queued ranges have the same priority and +0x40; it is labelled decided-by-id (popped range has the
highest id and was inserted last), LIFO-reinsert (inserted last, e.g. re-inserted after a split, but not the highest id)
or VIOLATION (neither: the rule does not hold). Each tie is then forced: the strongest loser (highest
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
            if i not in q:      # the pop breakpoint fires again for the same range: not a new pop
                continue
            me = q.pop(i)
            comp = sorted(j for j, (p, k, h) in q.items() if p == pri and k == k40)
            if comp:
                out.append((int(t[8]), i, pri, k40, [(j, q[j][2]) for j in comp], me[2]))
        elif t[0] == 'FREE':
            q.pop(int(t[2], 16), None)
    return out


def main():
    d, fn = sys.argv[1], sys.argv[2]
    mx = int(sys.argv[sys.argv.index('--max') + 1]) if '--max' in sys.argv else 6
    sk = int(sys.argv[sys.argv.index('--skip') + 1]) if '--skip' in sys.argv else 0
    log = run([d, fn, 'ids']).splitlines()
    tl = ties(log)
    base = None if '--noforce' in sys.argv else score(run([d, fn, 'force']))
    print('%s base %s ties %d' % (fn, base, len(tl)))
    for n, (hit, i, pri, k40, comp, mh) in enumerate(tl):
        byid = all(i > j for j, h in comp)
        last = all(mh > h for j, h in comp)
        how = 'decided-by-id' if byid and last else 'LIFO-reinsert' if last else 'VIOLATION'
        s = ''
        if sk <= n < sk + mx and base is not None:
            j, h = comp[-1]
            s = ' forced(%x ins:%d c=%x) %s' % (j, h, pri + 1, score(run([d, fn, 'force', 'ins:%d:c=%x' % (h, (pri + 1) & 0xffffffff)])))
        print('TIE pop-hit %d id %x pri %d k40 %s %s competitors %s%s' % (
            hit, i, pri, k40, how, ' '.join('%x' % j for j, h in comp), s))


main()
