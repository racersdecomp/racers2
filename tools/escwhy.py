"""escwhy.py UNIT FNNAME [variant.py NAME]: why does an address-taken local escape in c2?

Logs the c2 points-to fixpoint (FUN_1071a1c6) for one function and prints, per escaping symbol,
the points-to entry that gave it 04 (02 -> 06 at 1071a37f) and which symbol's use marked that entry
used (FUN_1071ad76, 1071adc2/1071addf).  Symbols past the front end's key range are c2/inliner temps.
See notes/vc6_scheduling.md section 7 (xr25/xr26)."""
import os, sys, collections
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__))))
import schedlog as sl, tiepredict as tp

BPS = ('1071a37f 1000000 edx+0:8 edi+0:64 [edx+0]+0:16\n'
       '1071adc2 1000000 eax+0:32 [eax+0]+0:16\n'
       '1071addf 1000000\n')

def symdesc(s, rec):
    d = 'sym%d cls=%x flags=%02x' % (s[7], s[1] & 0xff, (s[1] >> 8) & 0xff)
    if rec: d += ' rec=%s' % ' '.join('%x' % w for w in rec[:4])
    return d

def main():
    unit, fn = sys.argv[1], sys.argv[2]
    var = (sys.argv[3], sys.argv[4]) if len(sys.argv) > 4 else None
    tmp = sl.compile_unit(unit, var, BPS)
    import aliaswhy; aliaswhy.capcheck(tmp, BPS)
    print('log', tmp)
    seen = 0; cur = None; last = None; marks = collections.defaultdict(set); esc = []
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        if not line.startswith('BP '): continue
        parts = line.rstrip('\n').split(' |'); h = parts[0].split()
        a = int(h[1], 16); regs = dict(x.split('=') for x in h[3:] if '=' in x)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if a == tp.FN_START:
            cur = tp.dstr(ds[0]) if ds else "?"; seen += fn in cur; continue
        if cur is None or fn not in cur: continue
        if a == 0x1071adc2:
            last = symdesc(ds[0], ds[1] if len(ds) > 1 else None)
        elif a == 0x1071addf:
            marks[int(regs['edx'], 16) // 5].add(last)
        elif a == 0x1071a37f:
            i = int(regs['esi'], 16) // 0x14
            esc.append((symdesc(ds[0], ds[2] if len(ds) > 2 else None), i))
    print("function hits: %d" % seen)
    if not esc: print("no escapes in", fn, "set by the c2 fixpoint (1071a37f); a local whose address is passed to an out-of-line call is 06 from the argument path - see aliaswhy --summary flags")
    for s, i in esc:
        print('ESCAPE %s via entry %d marked by: %s' % (s, i, '; '.join(sorted(x or '?' for x in marks.get(i, ()))) or 'none logged'))

if __name__ == '__main__':
    main()
