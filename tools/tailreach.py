"""Tail reachability: every game function NOT at 100%, with equiv verdict, runtime-hit status and a reachability class.

  python tools/tailreach.py [--reccmp notes/reccmp.json] [--md notes/tail_reachability.md] [--tsv notes/tail_reachability.tsv]
  python tools/tailreach.py --selftest

Why: some code never runs on PC (network, lobby, PS2-only), so for it byte-exactness is the only proof of correctness.
Inputs (all local, under $LR2_SHARED): reccmp.json (similarity), equiv_census.tsv / equiv_full<N>.json (verdicts),
build-hook/rtcov/*.json (passing scenarios' hook hit counts: runtime), the original exe + ghidra_out*/functions.csv
(call graph, built by a raw byte scan of the exe: E8/E9 rel32 targets and 4-byte absolute values equal to a function
entry or a vtable start, attributed to the Ghidra function that contains the referencing byte).
Classes:
  HIT                 hits > 0 in some passing scenario (our hooked version ran).
  REACHABLE-UNTESTED  not hit, and at least one referrer outside the UNREACHABLE set (code call, vtable slot of a
                      vtable some code installs, function-pointer data).
  UNREACHABLE         no referrer at all (dead), or every referrer is itself UNREACHABLE, or the function is in a
                      subsystem that is never exercised on PC (SUBSYSTEMS below; matched by source unit, or by being
                      reachable only from such a unit). Callers in hit code do not rescue a subsystem seed (they are
                      mode-guarded: the network update is called from the main loop but never runs without a session).
`rt` column: HIT / NOT-HIT (hooked, never ran) / UNHOOKED (no source or not hookable: no runtime evidence either way).
"""
import bisect
import csv
import json
import os
import re
import struct
import sys
import collections

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import progress_common as pc  # noqa: E402

# source unit regex -> subsystem label. These are the subsystems the project has judged not exercised on PC
# (notes/rt_coverage.md "looks specific to"). Edit to taste; reachability below is still computed from the graph.
SUBSYSTEMS = [
    (r'^(network|netsession|gamenet|netqueue)\.cpp$', 'network'),
    (r'^menuunk530460\.cpp$', 'network lobby UI'),
    (r'^laser\.cpp$', 'network-only weapon (laser)'),
    (r'^(commentaryplayer|soundcommentary)\.cpp$', 'PS2 commentary'),
]


def exe_path():
    for ln in open(os.path.join(pc.SHARED, 'reccmp-user.yml')):
        m = re.match(r'\s*path:\s*(.+?)\s*$', ln)
        if m:
            return m.group(1)
    raise SystemExit('no exe path in reccmp-user.yml')


def load_pe(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    secs = []
    off = pe + 24 + opt
    for i in range(nsec):
        name, vsize, va, rsize, raw = struct.unpack_from('<8sIIII', d, off + 40 * i)[:5]
        flags = struct.unpack_from('<I', d, off + 40 * i + 36)[0]
        secs.append((name.rstrip(b'\0').decode(), base + va, min(vsize, rsize) or rsize, raw, flags))
    return d, secs


def build_graph(fns, vtabs, exe):
    """{callee_or_vtable: set(referrer fn addr or None for data)} via the raw scan; returns (refs, vt_refs)"""
    d, secs = load_pe(exe)
    starts = sorted(fns)
    ends = {a: a + fns[a] for a in starts}

    def owner(va):
        i = bisect.bisect_right(starts, va) - 1
        if i >= 0 and va < ends[starts[i]] + 0x40:   # Ghidra size counts addresses; allow small tail padding
            return starts[i]
        return None
    fset = set(fns)
    vt_ranges = sorted((a, a + 4 * len(s)) for a, s in vtabs.items())
    vt_starts = [a for a, _ in vt_ranges]

    def in_vtable(va):
        i = bisect.bisect_right(vt_starts, va) - 1
        return i >= 0 and va < vt_ranges[i][1]
    refs = collections.defaultdict(set)      # target fn -> referrers (fn addr, or 0 for data)
    vrefs = collections.defaultdict(set)     # vtable start -> referrers
    for name, va, size, raw, flags in secs:
        code = bool(flags & 0x20)
        blob = d[raw:raw + size]
        n = len(blob)
        if code:
            for i in range(n - 4):
                b = blob[i]
                if b in (0xE8, 0xE9):
                    t = (va + i + 5 + struct.unpack_from('<i', blob, i + 1)[0]) & 0xffffffff
                    if t in fset:
                        refs[t].add(owner(va + i) or 0)
        # absolute 4-byte values, any alignment in code, aligned in data
        step = 1 if code else 4
        for i in range(0, n - 3, step):
            v = struct.unpack_from('<I', blob, i)[0]
            if not code and in_vtable(va + i):
                continue                      # a vtable slot: handled through the vtable's installers
            if v in fset:
                refs[v].add(owner(va + i) or 0 if code else 0)
            elif v in vtabs:
                vrefs[v].add(owner(va + i) or 0 if code else 0)
    return refs, vrefs


def load_vtables():
    out = {}
    for fn in ('vtables.csv', 'functables.csv'):
        for d in ('ghidra_out3', 'ghidra_out2'):
            p = os.path.join(pc.SHARED, d, fn)
            if os.path.exists(p):
                for r in csv.DictReader(open(p)):
                    out[int(r['address'], 16)] = [int(x, 16) for x in r['functions'].split(';') if x]
                break
    return out


def load_hits():
    """({addr: total hits}, set of hooked addrs, scenarios used)"""
    hits, hooked, scen = collections.Counter(), set(), []
    dd = os.path.join(pc.SHARED, 'build-hook', 'rtcov')
    if os.path.isdir(dd):
        for f in sorted(os.listdir(dd)):
            if not f.endswith('.json'):
                continue
            j = json.load(open(os.path.join(dd, f)))
            if j.get('verdict') != 'pass':
                continue
            scen.append(f[:-5])
            for a, v in j.get('hits', {}).items():
                hooked.add(int(a, 16))
                hits[int(a, 16)] += v
    return hits, hooked, scen


def load_census():
    p = os.path.join(pc.SHARED, 'notes', 'equiv_census.tsv')
    out = {}
    if os.path.exists(p):
        for r in csv.DictReader(open(p), delimiter='\t'):
            out[int(r['address'], 16)] = r
    return out


def unit_ranges():
    """[(start, end, 'u_start')] from notes/units.txt (original unit extents)"""
    out = []
    p = os.path.join(pc.SHARED, 'notes', 'units.txt')
    if os.path.exists(p):
        for ln in open(p):
            m = re.match(r'([0-9a-f]+)-([0-9a-f]+)', ln)
            if m:
                out.append((int(m.group(1), 16), int(m.group(2), 16)))
    return out


def subsystem_of(unit):
    for rx, lab in SUBSYSTEMS:
        if unit and re.match(rx, unit):
            return lab
    return None


def classify(rows, fns, refs, vrefs, vtabs, hits):
    """rows: {addr: dict}; sets row['class'], row['why'] for non-100% rows. Graph over ALL game functions."""
    pred = collections.defaultdict(set)    # fn -> set(referrer fn); 0 = data/unknown referrer
    for t, rs in refs.items():
        pred[t] |= rs
    for vt, slots in vtabs.items():
        rs = vrefs.get(vt, set())
        for s in slots:
            if s in fns:
                pred[s] |= (rs if rs else set())
                if not rs:
                    pred[s].add(-1)       # vtable nothing installs: marker (counts as no referrer)
    unit = {a: r['unit'] for a, r in rows.items()}
    hit = {a for a in fns if hits.get(a, 0) > 0}
    seed = {a: subsystem_of(unit.get(a)) for a in fns}
    # unreach fixpoint (greatest fixpoint): start with candidates = seeds + functions with no real referrer
    unreach = set()
    why = {}
    for a in fns:
        real = {p for p in pred.get(a, set()) if p > 0 and p != a}
        if a in hit:
            continue
        if not real and 0 not in pred.get(a, set()):
            unreach.add(a)
            why[a] = 'no referrer (dead code?)'
        elif seed.get(a):
            unreach.add(a)
            why[a] = seed[a]
    changed = True
    while changed:
        changed = False
        for a in fns:
            if a in unreach or a in hit:
                continue
            ps = pred.get(a, set())
            if not ps or 0 in ps:
                continue
            real = {p for p in ps if p > 0 and p != a}
            if real and all(p in unreach for p in real):
                unreach.add(a)
                labs = collections.Counter(why.get(p, '?') for p in real)
                why[a] = 'only via ' + labs.most_common(1)[0][0].replace('only via ', '')
                changed = True
    return hit, unreach, why


def main(argv):
    if '--selftest' in argv:
        return selftest()
    arg = lambda k, d: argv[argv.index(k) + 1] if k in argv else d
    rj = arg('--reccmp', os.path.join(pc.SHARED, 'notes', 'reccmp.json'))
    md = arg('--md', os.path.join(pc.SHARED, 'notes', 'tail_reachability.md'))
    tsv = arg('--tsv', os.path.join(pc.SHARED, 'notes', 'tail_reachability.tsv'))
    fns = pc.game_functions()
    gh = {int(r['address'], 16): r['name'] for r in csv.DictReader(open(pc.ghidra_csv()))}
    data = json.load(open(rj))['data']
    scores = pc.scores_from_entries(data)
    for a, v in pc.thunk_exact(os.path.join(os.path.dirname(rj), 'reccmp_thunks.txt')).items():
        scores.setdefault(a, v)
    eff = {int(e['address'], 16) for e in data if e.get('effective')}
    names = {int(e['address'], 16): e.get('name') for e in data}
    census = load_census()
    ev, _ = pc.equiv_verdicts()
    fx = {}
    try:
        fx = {int(f['addr'], 16): f.get('unit') for f in json.load(open(os.path.join(pc.OUT, 'fnindex.json')))['functions']}
    except Exception:
        pass
    urs = unit_ranges()
    hits, hooked, scen = load_hits()
    rows = {}
    for a, size in fns.items():
        s = scores.get(a)
        if s is not None and s >= 1.0 and a not in eff:
            continue
        c = census.get(a)
        unit = (c or {}).get('unit') or fx.get(a)
        if not unit or unit == '?':
            unit = None
            for lo, hi in urs:
                if lo <= a < hi:
                    unit = 'orig:%x-%x' % (lo, hi)
        if a in eff:
            verdict = 'REORDER(100%*)'
        elif a not in scores:
            verdict = 'NOSOURCE'
        else:
            verdict = (c or {}).get('verdict') or ev.get(a) or 'UNJUDGED'
        rows[a] = dict(addr=a, size=size, name=names.get(a) or (c or {}).get('name') or gh.get(a, ''), unit=unit or '?',
                       sim=None if a not in scores else round(100 * scores[a], 2), verdict=verdict)
    vtabs = load_vtables()
    refs, vrefs = build_graph(fns, vtabs, exe_path())
    hit, unreach, why = classify(rows, fns, refs, vrefs, vtabs, hits)
    for a, r in rows.items():
        r['rt'] = 'HIT' if a in hit else ('NOT-HIT' if a in hooked else 'UNHOOKED')
        r['hits'] = hits.get(a, 0)
        if a in hit:
            r['class'], r['why'] = 'HIT', ''
        elif a in unreach:
            r['class'], r['why'] = 'UNREACHABLE', why.get(a, '')
        else:
            r['class'], r['why'] = 'REACHABLE-UNTESTED', ''
    write(rows, md, tsv, scen, len(fns))
    return 0


def write(rows, md, tsv, scen, ngame):
    order = sorted(rows.values(), key=lambda r: (r['class'], r['unit'], r['addr']))
    with open(tsv, 'w', encoding='utf-8', newline='') as f:
        w = csv.writer(f, delimiter='\t')
        w.writerow(['address', 'name', 'unit', 'size', 'similarity', 'equiv_verdict', 'runtime', 'hits', 'class', 'why'])
        for r in order:
            w.writerow(['0x%x' % r['addr'], r['name'], r['unit'], r['size'], '' if r['sim'] is None else r['sim'],
                        r['verdict'], r['rt'], r['hits'], r['class'], r['why']])
    cnt = collections.Counter(r['class'] for r in rows.values())
    byt = collections.Counter()
    for r in rows.values():
        byt[r['class']] += r['size']
    out = ['# Tail reachability: game functions not at 100% (tools/tailreach.py)', '',
           '%d of %d game functions are below 100%% (incl. no-source and 100%%* reorders). Runtime = union of %d passing '
           'rtcov scenarios (%s). Per-function data: notes/tail_reachability.tsv. Class definitions: docstring of '
           'tools/tailreach.py.' % (len(rows), ngame, len(scen), ', '.join(scen)), '',
           'Caveats: the call graph is a raw byte scan of the original exe (E8/E9 targets, absolute pointers, vtable '
           'installs), so indirect calls through data tables not in vtables.csv/functables.csv and computed jumps are '
           'missed (they show as dead = UNREACHABLE; spot-check the "no referrer" rows). UNHOOKED rows have no runtime '
           'evidence (no source / not hookable). The SUBSYSTEMS list is a judgement.', '',
           '## Counts by class', '', '| class | functions | bytes |', '|---|---|---|']
    for k in ('HIT', 'REACHABLE-UNTESTED', 'UNREACHABLE'):
        out.append('| %s | %d | %d |' % (k, cnt[k], byt[k]))
    out += ['', '## By class x verdict', '', '| verdict | HIT | REACHABLE-UNTESTED | UNREACHABLE |', '|---|---|---|---|']
    vc = collections.defaultdict(collections.Counter)
    for r in rows.values():
        vc[r['verdict']][r['class']] += 1
    for v in sorted(vc):
        out.append('| %s | %d | %d | %d |' % (v, vc[v]['HIT'], vc[v]['REACHABLE-UNTESTED'], vc[v]['UNREACHABLE']))
    out += ['', '## UNREACHABLE and non-exact: by reason (the only evidence is byte-exactness for these)', '',
            '| reason | functions | bytes | of which below 100% with source and not EQUIVALENT |', '|---|---|---|---|']
    g = collections.defaultdict(lambda: [0, 0, 0])
    for r in rows.values():
        if r['class'] == 'UNREACHABLE':
            k = r['why'] or '?'
            g[k][0] += 1
            g[k][1] += r['size']
            if r['verdict'] not in ('NOSOURCE', 'EQUIVALENT'):
                g[k][2] += 1
    for k, v in sorted(g.items(), key=lambda kv: -kv[1][1]):
        out.append('| %s | %d | %d | %d |' % (k, v[0], v[1], v[2]))
    out += ['', '## UNREACHABLE and non-exact: by unit (top 25 by bytes)', '', '| unit | functions | bytes | with source |',
            '|---|---|---|---|']
    u = collections.defaultdict(lambda: [0, 0, 0])
    for r in rows.values():
        if r['class'] == 'UNREACHABLE':
            u[r['unit']][0] += 1
            u[r['unit']][1] += r['size']
            u[r['unit']][2] += r['verdict'] != 'NOSOURCE'
    for k, v in sorted(u.items(), key=lambda kv: -kv[1][1])[:25]:
        out.append('| %s | %d | %d | %d |' % (k, v[0], v[1], v[2]))
    out += ['', '## UNREACHABLE rows that have source and are not EQUIVALENT (worth byte-matching)', '',
            '| address | name | unit | sim% | verdict | why |', '|---|---|---|---|---|---|']
    for r in order:
        if r['class'] == 'UNREACHABLE' and r['verdict'] not in ('NOSOURCE', 'EQUIVALENT'):
            out.append('| 0x%x | %s | %s | %s | %s | %s |' % (r['addr'], r['name'], r['unit'], r['sim'], r['verdict'], r['why']))
    open(md, 'w', encoding='utf-8').write('\n'.join(out) + '\n')
    print('\n'.join(out[:30]))


def selftest():
    fns = {0x401000: 16, 0x401010: 16, 0x401020: 16, 0x401030: 16}
    pred_refs = {0x401010: {0x401000}, 0x401020: {0x401010}}
    rows = {a: {'unit': 'x.cpp'} for a in fns}
    rows[0x401020]['unit'] = 'netsession.cpp'
    hit, unreach, why = classify(rows, fns, pred_refs, {}, {}, {0x401000: 5})
    assert 0x401000 in hit and 0x401010 not in unreach, (hit, unreach)
    assert 0x401020 in unreach and why[0x401020] == 'network'
    assert 0x401030 in unreach and 'no referrer' in why[0x401030]
    # exe scan: a call and an absolute pointer
    print('selftest ok')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
