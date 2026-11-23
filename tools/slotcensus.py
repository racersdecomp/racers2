"""slotcensus.py (deep1-slot, was census.py): stack-slot census over a list of functions.

usage: python tools/slotcensus.py LIST.tsv [--v] [--only 0xADDR,..]    |    python tools/slotcensus.py --selftest
LIST.tsv: addr <tab> unit.cpp per line (lines starting with # are skipped). Our side comes from the full build
(reccmp.json + our exe; see slotwhy.py), so the units must be the sources the build was made from.
Per function: model == compiler on OUR frame, frame sizes, aligned-line classes (same / slot-only / other),
our-object -> orig-offset mapping (votes from aligned pairs), and the class a/b/c/d plus the
original-count replay (does the model, given the ORIGINAL's per-slot count deltas, put the groups at the
original's offsets?).
"""
import argparse
import collections
import os
import sys

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, TOOLDIR)
import slotlib as sl  # noqa: E402

so = sl.so


def our_exe():
    return os.path.join(sl.builddir.default(), 'LEGORacers2.exe')


def analyse(addr, f, verbose=False):
    ok, why, m = so.check(f)
    rj = sl.reccmp().get(addr)
    res = dict(addr=addr, ok=ok, why=why, score=float(rj['matching']) * 100 if rj else 0)
    if not rj or not rj.get('recomp'):
        res['cls'] = '?'
        return res, m
    rva = int(rj['recomp'], 16)
    oi, oebp, ofr = sl.insn_offsets(addr)
    ri, rebp, rfr = sl.insn_offsets(rva, our_exe())
    res.update(oframe=ofr, rframe=rfr, ebp=oebp)
    oby = dict((a, offs) for a, t, offs in oi)
    rby = dict((a, offs) for a, t, offs in ri)
    pairs, uo, ur = sl.pair_lines(addr)
    nsame = nslot = nother = 0
    votes = collections.defaultdict(collections.Counter)    # our entry-rel off -> orig off
    others = []
    for oa, ra, ot, rt in pairs:
        if ot.split('\t')[0] == rt.split('\t')[0]:
            nsame += 1
            kind = 'same'
        elif sl.norm(ot) == sl.norm(rt):
            nslot += 1
            kind = 'slot'
        else:
            nother += 1
            others.append((ot, rt))
            continue
        a, b = oby.get(oa, []), rby.get(ra, [])
        if len(a) == len(b):
            for (eo, so_), (er, sr) in zip(a, b):
                votes[er][eo] += 1
    # instructions of ours outside the diff hunks are identical in both builds: identity votes
    paired = set(ra for oa, ra, ot, rt in pairs)
    unpaired_r = set()
    for h, blocks in (rj.get('diff') or []):
        for b in blocks:
            for k, v in b.items():
                if k == 'recomp':
                    unpaired_r.update(int(r[0], 16) for r in v if r[0])
    for a_, t, offs in ri:
        if a_ in paired or a_ in unpaired_r:
            continue
        for er, sr in offs:
            votes[er][er] += 1
    res.update(nsame=nsame, nslot=nslot, nother=nother + uo + ur, others=others)
    # our objects: offsets from the model (FPO: entry-relative = group off; ebp: [ebp-n])
    by = so.name_of(f)
    objmap = []
    for gi, g in enumerate(m['groups']):
        if g['param'] and len(g['members']) == 1:
            continue
        for i in g['members']:
            if g['param'] and i == g['members'][0]:
                continue
            off = m['off'].get(i)
            if off is None:
                continue
            o = by[i]
            # final-code offsets: FPO entry-relative == model off; ebp: model off is [ebp+off]
            fo = off
            mapped = collections.Counter()
            for d in range(0, max(o['size'], 1), 4):
                for eo, c in votes.get(fo + d, {}).items():
                    mapped[eo - d] += c
            tgt = mapped.most_common(1)[0][0] if mapped else None
            objmap.append(dict(name=o['name'], size=o['size'], refs=o['refs'], off=fo, orig=tgt,
                               conflict=len(mapped) > 1, group=gi, param=g['param']))
    res['objmap'] = objmap
    moved = [x for x in objmap if x['orig'] is not None and x['orig'] != x['off']]
    unk = [x for x in objmap if x['orig'] is None]
    res['moved'] = moved
    # classify
    if not ok:
        cls = 'd'
    elif ofr != rfr:
        # count used dword slots
        ous = set(e // 4 for a, t, oo in oi for e, s in oo if -ofr <= e < 0)
        rus = set(e // 4 for a, t, oo in ri for e, s in oo if -rfr <= e < 0)
        cls = 'b' if len(ous) != len(rus) else 'c'
        res['nused'] = (len(ous), len(rus))
    elif not moved:
        cls = '-' if nslot == 0 else 'b?'
    else:
        # same frame: a permutation of whole objects?  two of ours onto one orig offset in different groups -> b
        tg = collections.defaultdict(set)
        for x in objmap:
            if x['orig'] is not None:
                tg[x['orig']].add(x['group'])
        clash = [k for k, v in tg.items() if len(v) > 1]
        cls = 'b' if clash else 'a'
    res['cls'] = cls
    return res, m


def orig_count_replay(addr, f, m, res):
    """Give each of our groups the count delta (orig final - ours final) over its dwords at the mapped orig offset,
    replay the model and compare the group offsets with the mapped orig offsets. -> (verdict, text)."""
    rj = sl.reccmp().get(addr)
    oi, _, _ = sl.insn_offsets(addr)
    ri, _, _ = sl.insn_offsets(int(rj['recomp'], 16), our_exe())
    oc = collections.Counter(e for a, t, oo in oi for e, s in oo)
    rc = collections.Counter(e for a, t, oo in ri for e, s in oo)
    by = so.name_of(f)
    om = dict((x['name'], x) for x in res['objmap'])
    seqadd = {}
    want = {}
    for gi, g in enumerate(m['groups']):
        if g['param']:
            continue
        mem = [by[i] for i in g['members']]
        xs = [om.get(o['name']) for o in mem]
        if not xs or xs[0] is None or xs[0]['orig'] is None:
            continue
        o0 = xs[0]
        dr = sum(rc.get(g['off'] + d, 0) for d in range(0, g['size'], 4))
        do = sum(oc.get(o0['orig'] + d, 0) for d in range(0, g['size'], 4))
        top = max(mem, key=lambda o: o['refs'])
        seqadd[top['rec']] = seqadd.get(top['rec'], 0) + (do - dr)
        want[gi] = o0['orig']
    # replay
    seq = [r for r in f['refs'] if r in dict((o['rec'], 1) for o in f['L'])]
    for rec, d in seqadd.items():
        if d > 0:
            seq += [rec] * d
        elif d < 0:
            for _ in range(-d):
                idx = [i for i, r in enumerate(seq) if r == rec]
                if idx:
                    del seq[idx[-1]]
    byrec = dict((o['rec'], o) for o in f['L'])
    L2 = so.build_list(seq, dict((o['rec'], o['size']) for o in f['L']))
    objs = []
    for k, c in L2:
        o = dict(byrec[k])
        o['refs'] = c
        objs.append(o)
    m2 = so.model(objs, f['interf'], f['fpo'], f['flags'], f['cur0'], f['bias'], f['align'])
    # compare: each object's new offset vs its mapped orig offset
    good = bad = 0
    miss = []
    for x in res['objmap']:
        if x['orig'] is None:
            continue
        o = next((o for o in f['L'] if o['name'] == x['name']), None)
        if o is None:
            continue
        nw = m2['off'].get(o['idx'])
        if nw == x['orig']:
            good += 1
        else:
            bad += 1
            miss.append('%s:%s!=%s' % (x['name'], nw, x['orig']))
    deltas = ' '.join('%s%+d' % (byrec[r]['name'], d) for r, d in seqadd.items() if d)
    return ('YES' if bad == 0 else 'NO'), 'deltas[%s] %d/%d %s' % (deltas, good, good + bad, ' '.join(miss[:6]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('list', nargs='?', help='TSV: addr <tab> unit.cpp')
    ap.add_argument('--v', action='store_true')
    ap.add_argument('--only', help='comma list of addresses')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not a.list:
        ap.print_help()
        return 2
    if not os.path.exists(a.list):
        sys.exit('slotcensus: no list %s' % a.list)
    run(a.list, a.v, set(int(x, 16) for x in a.only.split(',')) if a.only else None)
    return 0


def selftest():
    """the census over slotwhy's two self-test rows (written to a run dir): model == compiler on both, classes as
    slotwhy expects; rows whose build score moved are SKIPPED."""
    import io
    import contextlib
    import iltools_selftest as S
    import slotwhy
    why = S.need_orig_exe() or S.need_build()
    if why:
        print('SELFTEST SKIP: ' + why)
        return 3
    rows = []
    for addr, unit, score, cls in slotwhy.SELFTEST:
        rj = sl.reccmp().get(addr)
        if rj and round(float(rj['matching']) * 100, 2) == score:
            rows.append((addr, unit, cls))
    if not rows:
        print('SELFTEST SKIP: no row at its recorded score')
        return 3
    rd = S.run_dir(sl.HERE, 'slotcensus')
    lst = os.path.join(rd, 'list.tsv')
    open(lst, 'w').write(''.join('0x%x\t%s\n' % (a, u) for a, u, _ in rows))
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        run(lst, False, None)
    ok = True
    for a, u, cls in rows:
        line = next((l for l in buf.getvalue().splitlines() if l.startswith('0x%x ' % a)), '')
        good = ('cls=%-2s' % cls) in line and 'model=Y' in line
        ok = ok and good
        print('0x%x %s: %s : %s' % (a, u, ' '.join(line.split()[2:6]), 'OK' if good else 'FAIL'))
    if ok:
        S.done_dir(rd)
    print('SELFTEST', 'PASS' if ok else 'FAIL')
    return 0 if ok else 1


def run(listf, verbose, only):
    rows = [l.split() for l in open(listf) if l.strip() and not l.startswith('#')]
    byunit = collections.OrderedDict()
    for r in rows:
        ad = int(r[0], 16)
        if only and ad not in only:
            continue
        byunit.setdefault(r[1], []).append(ad)
    for unit, addrs in byunit.items():
        path = os.path.join(sl.WT, 'src', unit)
        try:
            fns = sl.compile(path)
        except SystemExit as e:
            for ad in addrs:
                print('0x%x %s COMPILE-FAIL %s' % (ad, unit, str(e)[:100]))
            continue
        for ad in addrs:
            c = sl.find_fn(fns, path, ad)
            if not c:
                print('0x%x %-22s NO-STACK-OBJECTS (or name not found)' % (ad, unit))
                continue
            f = c[0]
            res, m = analyse(ad, f, verbose)
            rep = ''
            if res.get('objmap') and res['cls'] in ('a', 'b', 'c', 'b?'):
                try:
                    v, t = orig_count_replay(ad, f, m, res)
                    rep = 'origreplay=%s %s' % (v, t)
                except Exception as ex:
                    rep = 'origreplay=ERR %s' % ex
            print('0x%x %-20s %5.1f cls=%-2s model=%s frame o/r=0x%x/0x%x %s lines same/slot/other=%d/%d/%d moved=%s %s' % (
                ad, unit, res['score'], res['cls'], 'Y' if res['ok'] else 'N', res.get('oframe', 0), res.get('rframe', 0),
                'ebp' if res.get('ebp') else 'fpo', res.get('nsame', 0), res.get('nslot', 0), res.get('nother', 0),
                ','.join('%s:%d->%d' % (x['name'], x['off'], x['orig']) for x in res.get('moved', [])), rep))
            if len(c) > 1:
                print('   (name filter matched %d functions: %s)' % (len(c), ' '.join(x['name'][:40] for x in c)))
            if verbose:
                if not res['ok']:
                    print('   model: ' + res['why'])
                for x in res.get('objmap', []):
                    print('   obj %-14s size %3d refs %3d off %5d -> orig %s%s' % (
                        x['name'], x['size'], x['refs'], x['off'], x['orig'], ' (conflict)' if x['conflict'] else ''))
                for ot, rt in res.get('others', [])[:8]:
                    print('   other: %-45s | %s' % (ot.split('\t')[0], rt.split('\t')[0]))
            sys.stdout.flush()


if __name__ == '__main__':
    sys.exit(main())
