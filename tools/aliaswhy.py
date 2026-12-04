"""aliaswhy.py UNIT FNNAME [variant.py NAME]: which c2 may-alias queries (FUN_10702e19) answer yes, and why.

FUN_10702771 asks FUN_10702e19(ecx = operand/symbol ref, edx = pointer index) whether a memory operand through
pointer `edx` may touch symbol [ecx+8].  For a 02-flag (address-taken, not escaped) local the answer is yes only
if edx >= DAT_1079d658 and the points-to list [DAT_1079d6b0 + edx*4] names the symbol (10703ffc..10704014).
This prints, per query in FNNAME: index, symbol (sym#, class, flags), the list it walked, and the verdict.
See notes/vc6_scheduling.md section 7.4 (xr27)."""
import os, sys, collections
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__))))
import schedlog as sl, tiepredict as tp

BPS = ('10702e19 20000 [ecx+8]+0:32 abs+0x1079d658:4 abs+0x1079d670:4\n'
       '10704011 20000 [eax+4]+0:32\n'
       '10703fd2 20000 [edx+4]+0:32\n'
       '10703fe1 20000 [eax+4]+0:32\n'
       '10704042 20000\n'
       '10703fbc 20000\n'
       '10703ff2 20000\n'
       '1070401c 20000\n')


def sym(s):
    if len(s) < 8: return '?'
    return 'sym%d/c%x/f%02x' % (s[7], s[1] & 0xff, (s[1] >> 8) & 0xff)


def main():
    unit, fn = sys.argv[1], sys.argv[2]
    var = (sys.argv[3], sys.argv[4]) if len(sys.argv) > 4 else None
    tmp = sl.compile_unit(unit, var, BPS)
    print('log', tmp)
    cur = None; q = None; out = collections.Counter(); lim = None
    def flush(v):
        nonlocal q
        if q:
            out[(q[0], q[1], tuple(q[2]), v, q[3])] += 1
        q = None
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        if not line.startswith('BP '): continue
        parts = line.rstrip('\n').split(' |'); h = parts[0].split()
        a = int(h[1], 16); regs = dict(x.split('=') for x in h[3:] if '=' in x)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if a == tp.FN_START:
            cur = tp.dstr(ds[0]) if ds else '?'; continue
        if cur is None or fn not in cur: continue
        if a == 0x10702e19:
            flush('?')
            idx = int(regs['edx'], 16)
            lim = (ds[1][0] if len(ds) > 1 and ds[1] else 0, ds[2][0] if len(ds) > 2 and ds[2] else 0)
            q = [idx, sym(ds[0]) if ds else '?', [], lim]
        elif a in (0x10704011, 0x10703fd2) and q:
            q[2].append(sym(ds[0]) if ds else '?')
        elif a == 0x10703fe1 and q:
            q[2].append('c:' + (sym(ds[0]) if ds else '?'))
        elif a == 0x10704042:
            flush('ALIAS')
        elif a in (0x10703fbc, 0x10703ff2, 0x1070401c):
            flush('no')
    flush('?')
    for (idx, s, lst, v, lim), n in sorted(out.items()):
        if v == 'no' and not lst: continue   # quiet: trivially disjoint
        print('idx=%-4d %-18s %-5s x%-3d d658=%d d670=%d list=[%s]' % (idx, s, v, n, lim[0], lim[1], ' '.join(lst)))


if __name__ == '__main__':
    main()
