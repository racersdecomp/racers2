"""aliaswhy.py UNIT FNNAME [variant.py NAME]: which c2 may-alias queries (FUN_10702e19) answer yes, and why.

FUN_10702771 asks FUN_10702e19(ecx = operand/symbol ref, edx = pointer index) whether a memory operand through
pointer `edx` may touch symbol [ecx+8].  For a 02-flag (address-taken, not escaped) local the answer is yes only
if edx >= DAT_1079d658 and the points-to list [DAT_1079d6b0 + edx*4] names the symbol (10703ffc..10704014).
This prints, per query in FNNAME: index, symbol (sym#, class, flags), the list it walked, and the verdict.
See notes/vc6_scheduling.md section 7.4 (xr27).

Summary / batch mode (xr30):
  aliaswhy.py --summary UNIT FN [FN ...] [--var variant.py NAME]
FN is a substring of the decorated name, or 0xADDR (resolved from the unit's `// FUNCTION: LEGORACERS2 0xADDR`
annotation to the defined function's name; overloads/same-named methods in one unit all match).  One compile per
unit.  Per function, one line per queried symbol (pieces folded into their aggregate): sym#, source name,
param/local/temp, frame offset, flags at query time (06 = escaped), ALIAS / no counts and the pointer indices that
answered ALIAS (idx:count).  `ESC-LOCAL-ALIAS` marks the xr29 rule's candidates for the nested-block SCOPE lever
(state_of_the_art SETTLED xr27/xr28/xr30): an escaped LOCAL (not a parameter) with ALIAS hits.
`miss=IDX:n` (al1, ALIAS-ORIG-SCOPE): pointer indices whose points-to list does NOT hold this escaped local.  The lists
are cumulative snapshots (idx3 = globals, each later index adds the escaped locals whose BLOCK is open when that
pointer is first dereferenced in IL order), so a pointer the original orders against the local (schedwhy ALIAS-ORIG
naming the local and a `[reg]` access) is a miss index here: declare the local in the block that encloses the
pointer's first dereference (0x487e20 sTorForce in the loop body).  Member-side lever (catch-all index #3): access the
member through a named reference / pointer local or an inline MEMBER function (`this`); inline free-function
reference / pointer parameters are substituted (no index).  state_of_the_art SETTLED [ID: ALIAS-ORIG-SCOPE]."""
import os, re, sys, collections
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

SUM_BPS = ('%x esi+0:12 edi+0:16 [edi+0x18]+0:10 esp+0:40\n'
           '%x esi+0:12 edi+0:12 [[edi+0]+0x18]+0:10 esp+0:40\n' % (tp.SYM_MADE, tp.PIECE_MADE))


def sym(s):
    if len(s) < 8: return '?'
    return 'sym%d/c%x/f%02x' % (s[7], s[1] & 0xff, (s[1] >> 8) & 0xff)


def resolve(unit, fn):
    """0xADDR -> function name from the FUNCTION/STUB annotation in UNIT; anything else unchanged."""
    if not fn.lower().startswith('0x'): return fn
    lines = open(unit, encoding='latin-1').read().split('\n')
    a = int(fn, 16)
    for i, l in enumerate(lines):
        m = re.search(r'//\s*(FUNCTION|STUB):\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)', l)
        if m and int(m.group(2), 16) == a:
            for l2 in lines[i + 1:i + 12]:
                if l2.strip().startswith('//') or not l2.strip(): continue
                m2 = re.search(r'([A-Za-z_~][A-Za-z_0-9]*)\s*\(', l2)
                if m2: return m2.group(1)
    return fn


def summary(argv):
    var = None
    if '--var' in argv:
        k = argv.index('--var'); var = (argv[k + 1], argv[k + 2]); argv = argv[:k] + argv[k + 3:]
    unit, fns = argv[0], argv[1:]
    names = [(f, resolve(unit, f)) for f in fns]
    tmp = sl.compile_unit(unit, var, BPS + SUM_BPS)
    print('log', tmp)

    def nm(ws):
        t = tp.dstr(ws) if ws else ''
        return t if t and all(32 < ord(c) < 127 for c in t) else '?'
    per = {}
    st = None; q = None

    def flush(v):
        nonlocal q
        if q and st is not None:
            base = st['parent'].get(q[0], q[0])
            r = st['q'].setdefault(base, {'ALIAS': 0, 'no': 0, '?': 0, 'idx': collections.Counter(), 'f': q[2],
                                          'pieces': set(), 'miss': collections.Counter()})
            r[v] += 1
            if v == 'ALIAS': r['idx'][q[1]] += 1
            if v == 'no': r['miss'][q[1]] += 1
            if q[0] != base: r['pieces'].add(st['name'].get(q[0], '?'))
        q = None
    for line in open(os.path.join(tmp, 'log.txt'), encoding='latin-1'):
        if not line.startswith('BP '): continue
        parts = line.rstrip('\n').split(' |'); h = parts[0].split()
        a = int(h[1], 16); regs = dict(x.split('=') for x in h[3:] if '=' in x)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if a == tp.FN_START:
            flush('?')
            cur = tp.dstr(ds[0]) if ds else '?'
            hit = [f for f, n in names if n in cur]
            st = per.setdefault(cur, {'q': {}, 'name': {}, 'parent': {}, 'site': {}, 'frame': {}, 'arg': hit}) \
                if hit else None
            continue
        if st is None: continue
        if a == tp.SYM_MADE and len(ds) > 3 and len(ds[0]) > 7:
            rec, ent = ds[0], ds[1]
            chain = [w for w in ds[3] if 0x10700000 <= w < 0x107b0000]
            st['site'][rec[7]] = next((tp.IL_SITES[w] for w in chain if w in tp.IL_SITES), 'temp')
            off = ent[3] if len(ent) > 3 else 0
            st['frame'][rec[7]] = off - (1 << 32) if off & 0x80000000 else off
            st['name'][rec[7]] = nm(ds[2]).lstrip('_')
        elif a == tp.PIECE_MADE and len(ds) > 1 and len(ds[0]) > 9 and len(ds[1]) > 7:
            st['parent'][ds[0][7]] = ds[1][7]; st['name'][ds[0][7]] = '+%d' % ds[0][9]
        elif a == 0x10702e19:
            flush('?')
            s = ds[0] if ds else []
            q = [s[7] if len(s) > 7 else -1, int(regs['edx'], 16), (s[1] >> 8) & 0xff if len(s) > 1 else 0]
        elif a == 0x10704042:
            flush('ALIAS')
        elif a in (0x10703fbc, 0x10703ff2, 0x1070401c):
            flush('no')
    flush('?')
    for f, n in names:
        got = [(c, v) for c, v in per.items() if f in v['arg']]
        if not got:
            print('FN %s (%s): no compiled function matched' % (f, n)); continue
        for c, v in got:
            nesc = sum(1 for sid, r in v['q'].items() if (r['f'] & 4) and r['ALIAS']
                       and v['site'].get(sid, 'temp') == 'local')
            print('FN %s %s esc-local-alias=%d' % (f, c, nesc))
            for sid, r in sorted(v['q'].items(), key=lambda kv: (-kv[1]['ALIAS'], kv[0])):
                if r['ALIAS'] == 0 and r['no'] == 0: continue
                site = v['site'].get(sid, 'temp'); kind = 'param' if site.startswith('param') else site
                if v['name'].get(sid, '').startswith('?'): kind = 'global'
                tag = ' ESC-LOCAL-ALIAS' if (r['f'] & 4) and kind == 'local' and r['ALIAS'] else ''
                miss = ''
                if (r['f'] & 4) and kind == 'local' and r['miss']:
                    miss = ' miss=' + ','.join('%d:%d' % kv for kv in sorted(r['miss'].items()))
                print('  sym#%-4d %-18s %-6s frame%+-6d f%02x ALIAS=%-4d no=%-4d idx=%s%s%s%s' % (
                    sid, v['name'].get(sid, '?')[:18], kind, v['frame'].get(sid, 0), r['f'], r['ALIAS'], r['no'],
                    ','.join('%d:%d' % kv for kv in sorted(r['idx'].items())) or '-',
                    ' pieces=' + ','.join(sorted(r['pieces'])) if r['pieces'] else '', tag, miss))


def main():
    if sys.argv[1] == '--summary':
        return summary(sys.argv[2:])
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
