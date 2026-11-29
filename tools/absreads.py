"""absreads.py (cse1): absolute-operand (global / static) read counts, original vs ours, for non-exact functions.
The original reads a global more often = it re-evaluated a global load where ours reused a register (CSE-1 kill
or CSE-2 other spelling); fewer = the reverse. Addresses differ between images, so operands are compared by count
per (mnemonic class) and, where possible, by the original address mapped through the reccmp pairs.

  python tools/absreads.py      (needs a current tools/cmp.sh build; companion of tools/recompute.py, which skips
                                 absolute operands). CLAIM as in tools/constreg.py. First use: 0x4637f0 (75.76 -> 100):
                                 the original loaded a folded 0.0 once and stored it twice (axis * scalar with a
                                 constant axis), ours stored two immediates."""
import collections, json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import firstdiff as fd
import constreg

REG = re.compile(r'\be(?:[abcd]x|[sd]i|bp|sp)\b')
ABS = re.compile(r'\[(0x[0-9a-f]+)\]')
STORE_X87 = ('fst', 'fstp', 'fist', 'fistp', 'fnstsw', 'fnstcw', 'fstcw')


def absreads(inss):
    c = collections.Counter()
    for ins in inss:
        mn = ins.mn
        if mn.startswith(('lea', 'pop', 'set', 'push')) or mn in STORE_X87:
            continue
        o = constreg.ops_split(ins.ops)
        for i, op in enumerate(o):
            if '[' not in op or REG.search(op):
                continue
            if i == 0 and len(o) == 2 and mn in ('mov', 'movsx', 'movzx'):
                continue
            m = ABS.search(op)
            if m:
                v = int(m.group(1), 16)
                c[v] += 1
    return c


def main():
    rj = json.load(open(os.path.join(fd.BUILD, 'reccmp.json')))['data']
    # address map ours -> orig from paired entries (globals are not in reccmp.json data; use counts only)
    po, do = fd.load_pe(fd.ORIG_EXE)
    pr, dr = fd.load_pe(os.path.join(fd.BUILD, 'LEGORacers2.exe'))
    cl = constreg.claimed()
    rows = []
    for e in rj:
        if not e.get('recomp') or e.get('matching', 1) >= 1:
            continue
        addr = int(e['address'], 16)
        size = fd.load_sizes(addr)
        if not size:
            continue
        rec = int(e['recomp'], 16)
        try:
            lo = fd.disasm_func(po, do, addr, addr + size)
            lr = fd.disasm_func(pr, dr, rec, fd.our_end(rec))
        except Exception:
            continue
        if abs(len(lo) - len(lr)) > 12:
            continue
        co, cr = absreads(lo), absreads(lr)
        # compare the multisets of per-address counts (sorted), address-free
        so = sorted(co.values(), reverse=True)
        sr = sorted(cr.values(), reverse=True)
        to, tr = sum(so), sum(sr)
        if to == tr and so == sr:
            continue
        rows.append(((1 - e['matching']) * size, addr, e['name'][:50], 100 * e['matching'], size, to, tr,
                     len(co), len(cr), addr in cl))
    rows.sort(key=lambda r: -r[0])
    print('addr      score  size  orig_reads ours_reads orig_addrs ours_addrs CLAIM name')
    for r in rows:
        print('0x%06x %6.2f %5d %5d %5d %4d %4d %s %s' % (r[1], r[3], r[4], r[5], r[6], r[7], r[8],
                                                       'C' if r[9] else '-', r[2]))


main()
