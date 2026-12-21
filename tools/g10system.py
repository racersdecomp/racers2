"""g10system.py (gten1; gtp1 rework) - the G10 header system: every tie-sensitive function, its allowed residues, and
what a header change does to them. Called as `python tools/g10solve.py --system ...` (or directly).

WHY. A declaration edit reaches an unrelated function only through the front-end symbol number of its freed address
constants, mod 64 (rule G10, notes/vc6_g10.md 1-9). On the current tree that exposure is a short list of functions
(tools/g10_scan.tsv, rebuilt by `g10budget.py --scan`); each has one code CLASS per uniform shift 0..63 of the symbols
before it, and each class has a measured score (tools/g10_classes.tsv, rebuilt by `--score`). A header edit of d
symbols shifts every unit that includes the header by d, so the whole tree is one constraint system:
    for every sensitive unit u:   (sum of d_h over the headers h that u sees  +  e_u)  mod 64   in   ALLOWED(u)

WHAT CHANGED (gtp1, 2026-12-08; regression set tools/g10_regress.tsv, `g10regress.py`). The old --plan read the
shift string at index D as if the scanned tree were the current one. Every landing since the scan moves that origin
(and some rows were kept from older scans), so on today's 76 header transitions it was right 52 times (sch2:
0x450e70 "stays 100 at +11", built 99.54). Now:
  - every scan row carries an ANCHOR (number of its highest freed address constant at the scan) and a constants
    FINGERPRINT; one logged compile per unit places the CURRENT tree on the string (position p) and marks a row
    STALE when the function's constants changed (rescan);
  - --plan COMPILES by default: each sensitive unit that sees an edited header is compiled plain twice, as is and with
    d (mod 64) pad declarations at the top of every edited header (= the real position of the edit), and the
    function's code is compared: FLIP / same is measured, not looked up (71/72 right on the regression set; the miss
    is a multi-header edit the regression replays with two pad positions only). The class of the new code is named by
    its hash (scan hashes) and scored from tools/g10_classes.tsv; `new code` = a class the scan never saw (fscore it).
    --fast skips the compile (anchored table only).
  - --diff compares PLAIN compiles (the logged listing is not used for code).

  python tools/g10solve.py --system                       per function: current class, classes and where they are
                                                         RELATIVE TO THE CURRENT TREE (D = symbols you add); per unit
                                                         the D that keep every 100% function; headers only that unit sees
  python tools/g10solve.py --system --plan "model.h=+4,gameflow.h=-13" [--fast]
                                                         compiled: per function same / FLIP, class + score after, and
                                                         the unit-local e (symbols added before the function) that give
                                                         the current class back
  python tools/g10solve.py --system --diff [BASE]         the working tree's header edits vs BASE (default integration):
                                                         D measured per function, code compared plain
  python tools/g10solve.py --system --resolve-pads [--dry-run]
                                                         set every UNIT-COUNT-PAD (src/, tools/header_pads.tsv) to the
                                                         smallest size whose class is 100 for its function (ties: the
                                                         unit's other rows score best); SKIPs a row whose class the
                                                         table places wrongly (rescan it); confirm with
                                                         a full tools/cmp.sh (the table can disagree with the build)
  python tools/g10solve.py --system --score              rescore every class (fscore; needs a cmp.sh build and every
                                                         row placed OK, not STALE; pads = scan shift - p) ->
                                                         tools/g10_classes.tsv keyed by CODE HASH (op119; ~3 min)
S SYSTEM (g10r3): every in-class static DATA member declaration also advances the unit's `$S<n>` counter by 1
(rule D35 / STATIC-MEMBER-SCOUNTER); guard names decide the .bss walk (D10). tools/s10system.py holds that second
table (tools/s10_scan.tsv); --system prints both, --plan "h=+d/+s" plans both (s = static data members added;
d still counts them: static member 2 each), --diff measures both.
Weights to turn an edit into d: accessor 3, setter 4, member function 1 + params, data member 1, static member 2,
class 8 + members, enum 1 + enumerators, an EMPTY header file still counts (tuinc1) (vc6_g10.md section 2;
`g10predict.py --weights`). The compiled --plan takes d as given: get d right, or use --diff on the real edit.
A pad declaration added only for its count is a match-only device: never land one; land REAL declarations (PS2
names, usage) whose total satisfies the table, or accept the listed drops (expected_drops) and repair per unit.
"""
import argparse
import os
import re
import subprocess
import sys
import lr2paths
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC = os.path.join(ROOT, 'src')
SCAN = os.path.join(HERE, 'g10_scan.tsv')
CLASSES = os.path.join(HERE, 'g10_classes.tsv')
sys.path.insert(0, HERE)

INC = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)


def runs(ok):
    out, i = [], 0
    while i < 64:
        if ok[i]:
            j = i
            while j + 1 < 64 and ok[j + 1]:
                j += 1
            out.append('%d' % i if i == j else '%d-%d' % (i, j))
            i = j + 1
        else:
            i += 1
    return ','.join(out) or 'none'


def load_scan(path=SCAN):
    """-> {(unit, addr): {'name':, 'top': str64, 'after': str64, 'anchor': {pos: (num, sym)}, 'fp':, 'hashes':
    {pos: {hash: class}}, 'origin': {pos: rev}}}"""
    out = {}
    for ln in open(path):
        if ln.startswith('#') or not ln.strip():
            continue
        t = ln.rstrip('\n').split('\t')
        if len(t) < 6:
            continue
        r = out.setdefault((t[1], t[2]), {'name': t[5], 'anchor': {}, 'hashes': {}, 'origin': {}, 'fp': {}})
        r[t[0]] = t[4]
        if len(t) >= 10:
            num, _, sym = t[6].partition(':')
            if int(num) >= 0:
                r['anchor'][t[0]] = (int(num), sym)
            r['fp'][t[0]] = t[7]
            r['origin'][t[0]] = t[8]
            r['hashes'][t[0]] = {h: c for c, _, h in (x.partition('=') for x in t[9].split(',') if x)}
    return out


def load_classes(path=CLASSES):
    """-> {(unit, addr, pos): {code hash: score}}.
    op119: keyed by the CODE HASH (7th column), never by the class letter. Letters are re-assigned at every rescan
    (A = the tree as scanned), so a letter-keyed table scored on an older scan silently swaps scores after a rescan:
    on 12-15 (scan 1a6afada, scores from 7b75eaab) 0x446790 / 0x4297d0 read inverted against full builds. Rows
    without a hash (pre-op119 tables) are ignored: their score shows as '?' until `--score` rewrites the table."""
    out = {}
    if os.path.exists(path):
        for ln in open(path):
            if ln.startswith('#') or not ln.strip():
                continue
            t = ln.rstrip('\n').split('\t')
            if len(t) < 7 or not t[6] or float(t[4]) < 0:
                continue
            out.setdefault((t[0], t[1], t[2]), {})[t[6]] = float(t[4])
    return out


def headers_seen():
    inc = {}
    for f in lr2paths.src_names():
        if f.endswith(('.h', '.inl', '.cpp')):
            inc[f] = [os.path.basename(x) for x in INC.findall(open(lr2paths.srcfile(f), errors='replace').read())]

    def closure(f):
        seen, st = set(), [f]
        while st:
            for y in inc.get(st.pop(), []):
                if y not in seen:
                    seen.add(y)
                    st.append(y)
        return seen
    return closure


def fn_rows(scan, cls, prefer='after'):
    """one row per function: the position string that applies to header edits (after if scanned, else top); prefer='top'
    = the string for symbols added above the first include (op256: a pad on line 1 of a unit)."""
    rows = []
    for (u, ad), r in sorted(scan.items()):
        ps = 'after' if r.get('after') and (prefer == 'after' or not r.get('top')) else 'top'
        s = r.get(ps)
        sc = cls.get((u, ad, ps), {})
        hc = {c: h for h, c in r['hashes'].get(ps, {}).items()}
        rows.append(dict(unit=u, addr=ad, name=r['name'], s=s, pos=ps, top_only=not r.get('after'),
                         score={c: sc.get(hc.get(c)) for c in s}, anchor=r['anchor'].get(ps), fp=r['fp'].get(ps),
                         hashes=r['hashes'].get(ps, {}), origin=r['origin'].get(ps), p=0, state='UNANCHORED'))
    # gtr1: full-build observations beat fscore (renderstate 0x4e2850: fscore 98.56 for a class that builds 100)
    obs = load_observed()
    for row in rows:
        for h, c in row['hashes'].items():
            if (row['addr'], h) in obs:
                row['score'][c] = obs[(row['addr'], h)]
    return rows


OBSERVED = os.path.join(HERE, 'g10_observed.tsv')


def load_observed():
    """tools/g10_observed.tsv: addr, code hash (scan hashes column), score from a FULL build (reccmp), evidence."""
    out = {}
    if os.path.exists(OBSERVED):
        for ln in open(OBSERVED):
            t = ln.rstrip('\n').split('\t')
            if len(t) >= 3 and not ln.startswith('#'):
                out[(t[0], t[1])] = float(t[2])
    return out


def place(rows, jobs=6):
    """one logged compile per sensitive unit of the CURRENT tree: r['p'] = position on the shift string (symbols
    since the scan, mod 64), r['state'] = OK / STALE (the function's constants changed: rescan) / UNANCHORED (old
    table row: assumes p = 0, which is what made the old --plan wrong) / MISSING."""
    import g10predict as g
    units = sorted(set(r['unit'] for r in rows if r['anchor']))

    def one(u):
        try:
            fns, _ = g.measure(g.src_path(u))
            return u, {f.name: f for f in fns}
        except Exception:  # noqa: BLE001
            return u, None
    with ThreadPoolExecutor(jobs) as ex:
        got = dict(ex.map(one, units))
    for r in rows:
        if not r['anchor']:
            continue
        fns = got.get(r['unit'])
        f = fns.get(r['name']) if fns else None
        if f is None:
            r['state'] = 'MISSING'
            continue
        num0, sym = r['anchor']
        nums = [c['num'] for c in f.consts if c['sym'] == sym and c.get('num') is not None]
        if not nums:
            r['state'] = 'STALE'
            continue
        r['p'] = (nums[0] - num0) % 64
        r['state'] = 'OK' if f.fingerprint() == r['fp'] else 'STALE'
    return rows


def cls_at(r, d):
    """class at D symbols added to the CURRENT tree."""
    return r['s'][(r['p'] + d) % 64]


def score_of(r, c):
    return r['score'].get(c)


def now_cls(r):
    return cls_at(r, 0)


def order_classes(r):
    """the function's distinct classes, best score first. The class string holds each class once per D, so
    `set()` drops the duplicates - but set iteration order is hash-randomised (PYTHONHASHSEED): an equal
    score must be broken by the class letter, or two runs print the same classes in a different order."""
    return sorted(set(r['s']), key=lambda c: (-(score_of(r, c) or -1), c))


def hard(r):
    """a function at 100% today (or with no score: treated as 100%, the safe side)."""
    v = score_of(r, now_cls(r))
    return v is None or v >= 100


def unit_table(rows):
    units = {}
    for r in rows:
        units.setdefault(r['unit'], []).append(r)
    out = {}
    for u, fl in units.items():
        keep = [all(cls_at(f, d) == now_cls(f) for f in fl if hard(f)) for d in range(64)]
        tot = [sum((score_of(f, cls_at(f, d)) or 0) for f in fl) for d in range(64)]
        best = max(tot[d] for d in range(64) if keep[d]) if any(keep) else max(tot)
        out[u] = dict(fns=fl, keep=keep, tot=tot, best=[keep[d] and abs(tot[d] - best) < 1e-6 for d in range(64)],
                      gain=best - tot[0])
    return out


def fmt(v):
    return '%.2f' % v if v is not None else '?'


def state_note(rows):
    bad = [r for r in rows if r['state'] != 'OK']
    if bad:
        print('WARNING: %d row(s) not placed on the current tree (%s): their table columns are unreliable; '
              '--plan compiles anyway. Rescan: g10budget.py --scan --pos after && --pos top' % (
                  len(bad), ', '.join('%s %s' % (r['addr'], r['state']) for r in bad)))


def cmd_table(rows, closure):
    ut = unit_table(rows)
    sens = sorted(ut)
    sees = {u: closure(u) for u in sens}
    print('G10 system: %d tie-sensitive functions in %d units (scan: %s; scores: %s). D = symbols ADDED to the '
          'current tree.' % (len(rows), len(sens), os.path.relpath(SCAN, ROOT), os.path.relpath(CLASSES, ROOT)
                             if os.path.exists(CLASSES) else 'MISSING - run --score'))
    state_note(rows)
    for u in sens:
        t = ut[u]
        print('\n%s' % u)
        for f in t['fns']:
            c0 = now_cls(f)
            cl = order_classes(f)
            print('  %-9s %-6s now class %s %s  [p=%d %s]%s' % (
                f['addr'], f['pos'] + ('*' if f['top_only'] else ''), c0, fmt(score_of(f, c0)), f['p'], f['state'],
                '   (top only: moves only with edits BEFORE the header that declares its constants)'
                if f['top_only'] else ''))
            for c in cl[:5]:
                print('      class %s %-7s at D = %s' % (c, fmt(score_of(f, c)), runs([cls_at(f, d) == c
                                                                                     for d in range(64)])))
            if len(cl) > 5:
                print('      ... %d more classes' % (len(cl) - 5))
        print('  ALLOWED (every 100%% function keeps its code): D = %s' % runs(t['keep']))
        print('  BEST joint residue (max summed score inside ALLOWED): D = %s  (%+.2f points vs D = 0)' % (
            runs(t['best']), t['gain']))
        others = set().union(*(sees[x] for x in sens if x != u))
        priv = sorted(h for h in sees[u] if h not in others)
        print('  headers only this sensitive unit sees: %s' % (' '.join(priv) or 'none (use the .cpp itself)'))
    return 0


def compile_plan(units, spec, jobs):
    """plain compiles: per unit (hashes as is, hashes with d pads at the top of every edited header)."""
    import g10predict as g
    import g10budget as gb
    hd = {h: g.pad_header_top(g.read(lr2paths.srcfile(h)), [g.PAD.replace('%d', re.sub(r'\W', '_', h) + '_%d') % n
                                                             for n in range(d % 64)]) for h, d in spec.items()}

    def one(u):
        try:
            return u, gb.plain_at(u, 0, 'top', {'__all__': ''}), gb.plain_at(u, 0, 'top', hd), None
        except Exception as e:  # noqa: BLE001
            return u, None, None, ' '.join(str(e).split())[:200]
    with ThreadPoolExecutor(jobs) as ex:
        return {u: (b0, b1, err) for u, b0, b1, err in ex.map(one, units)}


def cmd_plan(rows, closure, plan, fast, jobs):
    spec, sspec = {}, {}
    for part in plan.split(','):
        h, _, v = part.partition('=')
        d, _, s = v.partition('/')       # "h=+d/+s": d G10 symbols, s in-class static DATA members (S system)
        spec[h.strip()] = int(d)
        if s:
            sspec[h.strip()] = int(s)
    for h in spec:
        if not os.path.exists(lr2paths.srcfile(h)):
            sys.exit('no src/%s' % h)
    ut = unit_table(rows)
    shift = {u: sum(v for h, v in spec.items() if h in closure(u)) for u in ut}
    meas = {}
    if not fast:
        meas = compile_plan([u for u in ut if shift[u] % 64], spec, jobs)
    state_note(rows)
    print('%-17s %-9s %-4s %-30s %-26s %s' % ('unit', 'addr', 'D', 'table (anchored): now -> after', 'COMPILED',
                                              'repair e (best first)'))
    bad = 0
    for u in sorted(ut):
        d = shift[u]
        for f in ut[u]['fns']:
            c0, c1 = now_cls(f), cls_at(f, d)
            tab = '%s %s -> %s %s%s' % (c0, fmt(score_of(f, c0)), c1, fmt(score_of(f, c1)),
                                        '' if f['state'] == 'OK' else ' ' + f['state'])
            m = ''
            flip = c1 != c0
            if u in meas:
                b0, b1, err = meas[u]
                if err:
                    m = 'COMPILE FAILED'
                else:
                    h0, h1 = b0.get(f['name']), b1.get(f['name'])
                    flip = h0 != h1
                    if flip:
                        c = f['hashes'].get(h1)
                        m = 'FLIP -> %s' % ('%s %s' % (c, fmt(score_of(f, c))) if c else 'new code (fscore)')
                    else:
                        m = 'same code'
                    if (c1 != c0) != flip and f['state'] == 'OK':
                        m += '  (table disagrees)'
            elif d % 64 == 0:
                m = 'unit not shifted'
            elif fast:
                m = 'FLIP (table)' if flip else 'same (table)'
            bad += flip and hard(f)
            rp = ''
            after = f['hashes'].get(b1.get(f['name'])) if u in meas and not meas[u][2] else c1
            worse = (score_of(f, after) or 0) < (score_of(f, c0) or 0) or after is None
            if flip and worse:
                es = [e for e in range(-31, 33) if ut[u]['keep'][(d + e) % 64]]
                es.sort(key=lambda e: (-ut[u]['tot'][(d + e) % 64], abs(e)))
                rp = ' '.join('%+d' % e for e in es[:6]) or 'none'
            print('%-17s %-9s %-4s %-30s %-26s %s' % (u, f['addr'], '%+d' % d, tab, m, rp))
    if any(r['top_only'] for r in rows):
        print('top-only rows (*): the compile places the pads at the top of each edited header = the real position')
    print('%d function(s) at 100%% would change code' % bad)
    import s10system as s10
    if sspec:
        bad += s10.print_plan(s10.plan_rows(sspec, closure, jobs))
    else:
        print('S system: no static data members in the plan (write "h=+d/+s" when the edit adds or removes in-class '
              'static data members; s10system.py --count h)')
    return 1 if bad else 0


def cmd_diff(rows, base, jobs):
    import g10hdr as gh
    import g10predict as g
    import g10budget as gb
    units = sorted(set(r['unit'] for r in rows))
    hdrs = gh.changed_headers(base)
    if not hdrs:
        print('no header differs from %s' % base)
        return 0
    bt = {}
    for h in hdrs:
        t = subprocess.run(['git', 'show', lr2paths.src_rev(base, h)], cwd=ROOT, capture_output=True, text=True,
                           errors='replace')
        bt[h] = t.stdout.replace('\r\n', '\n') if t.returncode == 0 else ''

    def one(u):
        try:
            return u, (gh.measure(u, bt), gh.measure(u, {'__all_headers__': ''}),
                       gb.plain_at(u, 0, 'top', bt), gb.plain_at(u, 0, 'top', {'__all__': ''})), None
        except Exception as e:  # noqa: BLE001
            return u, None, ' '.join(str(e).split())[:200]
    bad = 0
    with ThreadPoolExecutor(jobs) as ex:
        res = {u: (m, err) for u, m, err in ex.map(one, units)}
    print('headers changed vs %s: %s' % (base, ' '.join(hdrs)))
    for r in rows:
        m, err = res[r['unit']]
        if err:
            print('%-17s %-9s COMPILE FAILED %s' % (r['unit'], r['addr'], err))
            continue
        fb, fh, pb, ph = m
        f1, f0 = fh.get(r['name']), fb.get(r['name'])
        if not f1 or not f0:
            print('%-17s %-9s not found in the listing' % (r['unit'], r['addr']))
            continue
        d = gh.delta(f0, f1) or 0
        code = pb.get(r['name']) != ph.get(r['name'])
        c = r['hashes'].get(ph.get(r['name']))
        bad += code and hard(r)
        print('%-17s %-9s D=%+d  %-10s  class now %s' % (r['unit'], r['addr'], d, 'CODE MOVES' if code else 'same code',
                                                        '%s %s' % (c, fmt(score_of(r, c))) if c else '? (not a '
                                                        'scanned class)'))
    return 1 if bad else 0


def cmd_score(jobs):
    """score one representative shift per class of every function with fscore (pads; measuring only)."""
    import g10predict as g
    scan = load_scan()
    # op119: the current tree sits at position p of the scan string (symbols added since the scan); a class first
    # seen at scan shift d is reached with (d - p) % 64 pads, so a moved tree no longer needs a rescan to score.
    # Each position string is placed by its own anchor.
    rows = [dict(unit=u, addr=ad, name=r['name'], pos=ps, anchor=r['anchor'].get(ps), fp=r['fp'].get(ps), p=0,
                 state='UNANCHORED') for (u, ad), r in sorted(scan.items()) for ps in ('top', 'after') if r.get(ps)]
    place(rows, jobs)
    drift = [r for r in rows if r['state'] != 'OK']
    if drift:
        sys.exit('--score needs every scan row placed on the current tree (rows %s are stale / unanchored): rescan '
                 'first' % ', '.join('%s %s %s' % (r['addr'], r['pos'], r['state']) for r in drift))
    pl = {(r['unit'], r['addr'], r['pos']): r['p'] for r in rows}
    out = ['# g10system --score: score of each G10 code class (fscore, pads at the scan position). Key = code hash '
           '(7th column; letters change at every rescan, op119).',
           '# unit\taddr\tpos\tclass\tscore\tpads added to the scored tree\tcode hash']
    by = {}
    for (u, ad), r in scan.items():
        for ps in ('top', 'after'):
            if r.get(ps):
                by.setdefault((u, ps), []).append((ad, r[ps], pl[(u, ad, ps)],
                                                   {c: h for h, c in r['hashes'].get(ps, {}).items()}))
    for (u, ps), fl in sorted(by.items()):
        text = g.read(g.src_path(u))
        lines = text.split('\n')
        if ps == 'after':
            # the last #include before the first function (a later one, e.g. renderstate.cpp's second display.h,
            # would pad behind the function); the whole prefix keeps the replacement unique
            first = next((i for i, ln in enumerate(lines) if ln.startswith('// FUNCTION:')), len(lines))
            last = max(i for i, ln in enumerate(lines[:first]) if re.match(r'\s*#\s*include', ln))
            anchor = '\n'.join(lines[:last + 1])
        else:
            anchor = lines[0]
        reps = {}
        for ad, s, p, _ in fl:
            for k in range(64):                      # fewest pads first
                reps.setdefault((ad, s[(p + k) % 64]), k)
        ks = sorted(set(reps.values()) - {0})
        spec = os.path.join(ROOT, 'build', 'g10system_%s_%s.py' % (u.replace('.cpp', ''), ps))
        os.makedirs(os.path.dirname(spec), exist_ok=True)
        with open(spec, 'w', newline='\n') as fo:
            fo.write('VARIANTS = {\n')
            for k in ks:
                pads = '\n'.join(g.PAD % i for i in range(k))
                new = (anchor + '\n' + pads) if ps == 'after' else (pads + '\n' + anchor)
                fo.write('    %r: [(%r, %r, 1)],\n' % ('P%d' % k, anchor, new))
            fo.write('}\n')
        addrs = sorted(set(f[0] for f in fl))
        cmd = [sys.executable, os.path.join(HERE, 'fscore.py')] + addrs + ['--unit', u, '--variant', spec,
                                                                          '--jobs', str(jobs)]
        r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)
        sc, base = {}, {}
        for ln in r.stdout.splitlines():
            m = re.match(r'\s*(\S+)\s+(0x[0-9a-f]+)\s+(PERFECT|[0-9.]+%)(?:.*base ([0-9.]+)%)?', ln)
            if m:
                v = 100.0 if m.group(3) == 'PERFECT' else float(m.group(3).rstrip('%'))
                sc[(m.group(1), m.group(2))] = v
                if m.group(4):
                    base[m.group(2)] = float(m.group(4))
        if not sc and ks:
            print('fscore gave nothing for %s %s: %s' % (u, ps, (r.stdout + r.stderr)[-300:]))
        for ad, s, p, hc in fl:
            for c in sorted(set(s)):
                k = reps[(ad, c)]
                v = (base.get(ad) or sc.get(('base', ad))) if k == 0 else sc.get(('P%d' % k, ad))
                out.append('%s\t%s\t%s\t%s\t%s\t%d\t%s' % (u, ad, ps, c, '%.2f' % v if v is not None else '-1', k,
                                                           hc.get(c, '')))
        print('scored %s %s: %d functions, %d variants' % (u, ps, len(fl), len(ks)), flush=True)
    open(CLASSES, 'w', newline='\n').write('\n'.join(out) + '\n')
    print('wrote %s' % os.path.relpath(CLASSES, ROOT))
    return 0


PADS_TSV = os.path.join(HERE, 'header_pads.tsv')
PAD_HEAD = re.compile(r'^(//\s*(?:UNIT-COUNT-PAD|TEMP-HEADER-PAD):\s*)(\d+)( symbols?)')
PAD_EXTERN = re.compile(r'^extern int (g_\w*?)0\b')


def smallest_pad(n, allowed):
    """smallest pad size s >= 0 whose shift against the current size n (D = s - n, mod 64) is in `allowed`."""
    for s in range(64):
        if (s - n) % 64 in allowed:
            return s
    return None


HISTORY = '// resolve-pads (g10solve'     # per-re-solve comment lines written before son212; never written again


def pad_index(lines):
    """unit source lines -> (index of the UNIT-COUNT-PAD tag line, index of its extern line); None where absent."""
    i = next((k for k, ln in enumerate(lines) if PAD_HEAD.match(ln)), None)
    if i is None:
        return None, None
    for j in range(i + 1, len(lines)):
        if PAD_EXTERN.match(lines[j]):
            return i, j
        if not lines[j].startswith('//'):
            break
    return i, None


def pad_lines(text):
    """the two lines the queue runner owns (tag line with the count, extern line), line endings stripped; None: no pad"""
    lines = text.splitlines()
    i, j = pad_index(lines)
    return None if i is None else (lines[i].rstrip(), lines[j].rstrip() if j is not None else '')


def restore_pad(ours, theirs):
    """`theirs` with the pad's tag and extern lines replaced by those of `ours` and no history lines; unchanged when
    either side has no pad (adding or removing a whole pad is not a pad-line edit)."""
    a, b = ours.splitlines(True), theirs.splitlines(True)
    (i, j), (k, m) = pad_index(a), pad_index(b)
    if None in (i, j, k, m):
        return theirs
    b[k], b[m] = a[i], a[j]
    return ''.join(ln for ln in b if not ln.startswith(HISTORY))


def restore_pad_rows(ours, theirs):
    """header_pads.tsv: the rows the re-solve writes (symbols_added says resolve-pads) come from `ours`, one per
    (address, unit); every other row stays as in `theirs`."""
    def key(ln):
        c = ln.split('\t')
        return (c[0], c[1]) if len(c) > 3 and c[0].startswith('0x') else None
    own = {}
    for ln in ours.splitlines(True):
        if key(ln) and 'resolve-pads' in ln.split('\t')[3]:
            own.setdefault(key(ln), ln)
    out, done = [], set()
    for ln in theirs.splitlines(True):
        k = key(ln)
        if k in own:
            if k not in done:
                out.append(own[k])
                done.add(k)
        else:
            out.append(ln)
    return ''.join(out)


def rewrite_pad(lines, new):
    """unit source lines -> (new lines, old size, extern name prefix): the UNIT-COUNT-PAD count and its one
    `extern int <pre>0, <pre>1, ...;` line are set to `new` (>= 1); old history comment lines are removed."""
    out = [ln for ln in lines if not ln.startswith(HISTORY)]
    i, j = pad_index(out)
    if i is None or j is None:
        return lines, None, None
    m = PAD_HEAD.match(out[i])
    old, pre = int(m.group(2)), PAD_EXTERN.match(out[j]).group(1)
    eol = out[j][len(out[j].rstrip('\r\n')):]
    out[i] = out[i][:m.start(2)] + str(new) + out[i][m.end(2):]
    out[j] = 'extern int %s;%s' % (', '.join('%s%d' % (pre, k) for k in range(new)), eol)
    return out, old, pre


def pad_above_includes(lines):
    """True when the unit's pad tag stands before its first #include (the `top` scan position)."""
    i, _ = pad_index(lines)
    k = next((k for k, ln in enumerate(lines) if INC.match(ln)), None)
    return i is not None and k is not None and i < k


def best_sizes(allowed, tot):
    """the exact shifts where the unit's functions score best together (op256: 0x428650 shares gameflow's pad)."""
    top = max((tot[d] for d in allowed), default=0)
    return {d for d in allowed if abs(tot[d] - top) < 1e-6}


def code_now(u):
    """{function name: code hash} of the unit as it stands, one plain compile."""
    import g10budget as gb
    return gb.plain_at(u, 0, 'top', {'__all__': ''})


def cmd_resolve_pads(rows, dry):
    """plan_1216 2.4: for every UNIT-COUNT-PAD in src/, take the unit's exact residues from this table (the pad's function
    at 100, every other 100% function of the unit keeping its code), set the pad to the smallest exact size among those
    where the unit's rows score best together, and rewrite the source and tools/header_pads.tsv. op256: the class the
    table gives for the current tree is checked against a compile first. One anchor cannot place a string whose constants
    moved against each other (op245's header split: the table said 0x4297d0 exact at pad 1, the build gave 99.85). --dry-run prints old -> new only. The table can disagree with the build
    (op126 renderstate): confirm with a full tools/cmp.sh."""
    ut = unit_table(rows)
    scan, cls = load_scan(), load_classes()
    tsv = open(PADS_TSV, encoding='utf-8', newline='').read().split('\n')
    changed = 0
    for fn in sorted(lr2paths.src_names()):
        if not fn.endswith('.cpp'):
            continue
        path = lr2paths.srcfile(fn)
        lines = open(path, encoding='utf-8', errors='surrogateescape', newline='').read().splitlines(True)
        head = next((l for l in lines if PAD_HEAD.match(l)), None)
        if not head:
            continue
        trow = [i for i, l in enumerate(tsv) if l.startswith('0x') and l.split('\t')[1:2] == [fn]
                and re.match(r'\d', (l.split('\t') + ['', '', '', ''])[3])]
        if not trow or fn not in ut:
            print('%-18s SKIP: no tsv pad row or no sensitive function in the unit' % fn)
            continue
        cols = tsv[trow[0]].split('\t')
        addr = cols[0]
        if pad_above_includes(lines):
            ut[fn] = unit_table(place(fn_rows({k: v for k, v in scan.items() if k[0] == fn}, cls, 'top')))[fn]
        tgt = [f for f in ut[fn]['fns'] if f['addr'] == addr]
        if not tgt or tgt[0]['state'] != 'OK':
            print('%-18s %s SKIP: target not placed OK (rescan: g10budget.py --scan)' % (fn, addr))
            continue
        f, t = tgt[0], ut[fn]
        real = f['hashes'].get(code_now(fn).get(f['name']))
        if real != now_cls(f):
            print('%-18s %s SKIP: the table says class %s, the compile gives %s (rescan: g10budget.py --scan --units %s)'
                  % (fn, addr, now_cls(f), real or 'a new class', fn))
            continue
        allowed = {d for d in range(64) if t['keep'][d] and (score_of(f, cls_at(f, d)) or 0) >= 100}
        old = int(PAD_HEAD.match(head).group(2))
        new = smallest_pad(old, best_sizes(allowed, t['tot']))
        if new is None:
            print('%-18s %s SKIP: no exact D in the table' % (fn, addr))
            continue
        new = new or 64      # same residue; a pad of 0 would lose the extern line that names it
        ds = runs([d in allowed for d in range(64)])
        print('%-18s %s pad %d -> %d   (exact D = %s; now class %s %s)' % (
            fn, addr, old, new, ds, now_cls(f), fmt(score_of(f, now_cls(f)))))
        if new == old or dry:
            continue
        nl, had, _ = rewrite_pad(lines, new)
        if had is None:
            print('%-18s %s SKIP: no extern line under the UNIT-COUNT-PAD tag' % (fn, addr))
            continue
        if head.endswith('\r\n'):    # keep the file's CRLF: a LF-only pad line leaves the integrator dirty after a land
            nl = [l[:-1].rstrip('\r') + '\r\n' if l.endswith('\n') else l for l in nl]
        open(path, 'w', encoding='utf-8', errors='surrogateescape', newline='').write(''.join(nl))
        cols[3] = '%d symbols (resolve-pads; was %d)' % (new, old)
        tsv[trow[0]] = '\t'.join(cols)
        changed += 1
    if changed:
        open(PADS_TSV, 'w', encoding='utf-8', newline='').write('\n'.join(tsv))
    print('%d pad(s) rewritten%s. Confirm with a full tools/cmp.sh.' % (changed, ' (dry run)' if dry else ''))
    return 0


def selftest():
    """determinism: the printed class order must not depend on set iteration order (sav7)."""
    fails = 0
    row = dict(s='ABCDEFGH', score={'A': 99.0, 'B': 100.0, 'C': 99.0, 'D': 98.0, 'E': 99.0,
                                    'F': 97.0, 'G': 98.0, 'H': 100.0})
    want = 'BHACEDGF'                            # score desc, ties by class letter
    got = ''.join(order_classes(row))
    if got != want:
        print('selftest FAIL order: %s != %s' % (got, want))
        fails += 1
    # the real bug was ACROSS processes: run the same row under several hash seeds and compare
    script = ('import sys; sys.path.insert(0, %r); import g10system as g; '
              'r = {"s": %r, "score": %r}; print("".join(g.order_classes(r)))') % (HERE, row['s'], row['score'])
    outs = []
    for seed in (0, 1, 2, 3):
        env = dict(os.environ, PYTHONHASHSEED=str(seed))
        p = subprocess.run([sys.executable, '-c', script], capture_output=True, text=True, env=env)
        outs.append(p.stdout.strip() if p.returncode == 0 else 'ERROR ' + p.stderr.strip()[-100:])
    if len(set(outs)) != 1 or outs[0] != want:
        print('selftest FAIL hash-seed order: %s' % outs)
        fails += 1
    # op119: scores follow the CODE HASH across a rescan that re-letters the classes. Real case: 0x446790 scored on
    # scan 7b75eaab (A=34c6c2fdf4 100.00, B=0848b4df2b 99.05); scan 1a6afada re-lettered A=0848b4df2b, B=34c6c2fdf4.
    # The old letter join printed `now class B 99.05` on a tree whose full build is 100.00 (and A 100 where the
    # build is 99.05). A pre-op119 table without hashes must give no score at all, never a letter join.
    import tempfile
    with tempfile.TemporaryDirectory() as td:
        scan_p, cls_p, old_p = (os.path.join(td, x) for x in ('scan.tsv', 'classes.tsv', 'old.tsv'))
        s = 'A' * 5 + 'B' * 59
        with open(scan_p, 'w') as fo:
            fo.write('after\tx.cpp\t0xdead0\t2\t%s\t?F@@QAEXXZ\t5:_$E1\tfp\t0+dirty\tA=0848b4df2b,B=34c6c2fdf4\n' % s)
        with open(cls_p, 'w') as fo:      # scored on the older scan: letters the other way round
            fo.write('x.cpp\t0xdead0\tafter\tA\t100.00\t0\t34c6c2fdf4\nx.cpp\t0xdead0\tafter\tB\t99.05\t1\t0848b4df2b\n')
        with open(old_p, 'w') as fo:      # pre-op119 letter-only table
            fo.write('x.cpp\t0xdead0\tafter\tA\t100.00\t0\nx.cpp\t0xdead0\tafter\tB\t99.05\t1\n')
        r = fn_rows(load_scan(scan_p), load_classes(cls_p))[0]
        if (score_of(r, 'A'), score_of(r, 'B')) != (99.05, 100.0):
            print('selftest FAIL rescan re-lettering: A=%s B=%s (want A=99.05 B=100.00, by hash)' % (
                score_of(r, 'A'), score_of(r, 'B')))
            fails += 1
        r = fn_rows(load_scan(scan_p), load_classes(old_p))[0]
        if (score_of(r, 'A'), score_of(r, 'B')) != (None, None):
            print('selftest FAIL letter-only table joined by letter: A=%s B=%s' % (score_of(r, 'A'), score_of(r, 'B')))
            fails += 1
    # son116: --resolve-pads helpers
    if smallest_pad(16, {50, 56}) != 2 or smallest_pad(30, {0, 36}) != 2 or smallest_pad(5, {0}) != 5:
        print('selftest FAIL smallest_pad')
        fails += 1
    if best_sizes({1, 2, 5}, [0, 198, 199, 0, 0, 199]) != {2, 5} or best_sizes(set(), [0]) != set():
        print('selftest FAIL best_sizes')
        fails += 1
    if not pad_above_includes(['// UNIT-COUNT-PAD: 1 symbols; x\n', 'extern int g_aPad0;\n', '#include "a.h"\n']) \
            or pad_above_includes(['#include "a.h"\n', '// UNIT-COUNT-PAD: 1 symbols; x\n', 'extern int g_aPad0;\n']):
        print('selftest FAIL pad_above_includes')
        fails += 1
    src = ['// UNIT-COUNT-PAD: 3 symbols; x\n', HISTORY + ' --resolve-pads): was 2\n',
           'extern int g_aPad0, g_aPad1, g_aPad2;\n', 'int y;\n']
    nl, o, pre = rewrite_pad(src, 1)
    if o != 3 or pre != 'g_aPad' or nl != ['// UNIT-COUNT-PAD: 1 symbols; x\n', 'extern int g_aPad0;\n', 'int y;\n']:
        print('selftest FAIL rewrite_pad: %r' % nl)
        fails += 1
    # son212: a branch's pad edit is replaced by integration's lines, the rest of the branch file is kept
    ours, theirs = ''.join(nl), ''.join(src).replace('int y;', 'int z;')
    if restore_pad(ours, theirs) != ours.replace('int y;', 'int z;') or pad_lines(ours) == pad_lines(theirs) \
            or restore_pad(ours, 'int z;\n') != 'int z;\n' or pad_lines('int y;\n') is not None:
        print('selftest FAIL restore_pad: %r' % restore_pad(ours, theirs))
        fails += 1
    row = '0x1\tx.cpp\tf\t%s symbols (resolve-pads; was 1)\tc\n'
    got = restore_pad_rows(row % 2, '# h\n' + row % 3 + row % 4 + '0x2\ty.cpp\tf\t0 (removed)\tc\n')
    if got != '# h\n' + row % 2 + '0x2\ty.cpp\tf\t0 (removed)\tc\n':
        print('selftest FAIL restore_pad_rows: %r' % got)
        fails += 1
    print('g10system selftest %s' % ('PASS' if not fails else 'FAIL (%d)' % fails))
    return fails


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--system', action='store_true')
    ap.add_argument('--plan')
    ap.add_argument('--fast', action='store_true', help='--plan from the anchored table only (no compile)')
    ap.add_argument('--diff', nargs='?', const='integration')
    ap.add_argument('--score', action='store_true')
    ap.add_argument('--selftest', action='store_true', help='determinism of the class order (no compile)')
    ap.add_argument('--resolve-pads', action='store_true',
                    help='set every UNIT-COUNT-PAD to its smallest exact size (src + tools/header_pads.tsv)')
    ap.add_argument('--dry-run', action='store_true', help='--resolve-pads: print old -> new only')
    ap.add_argument('--jobs', type=int, default=6)
    a = ap.parse_args(argv)
    if a.selftest:
        return selftest()
    if a.score:
        return cmd_score(a.jobs)
    import g10predict as g
    g.in_slot()                      # placing the rows compiles (logged) every sensitive unit
    rows = fn_rows(load_scan(), load_classes())
    if a.diff:
        place(rows, a.jobs)
        rc = cmd_diff(rows, a.diff, a.jobs)
        import s10system as s10
        return rc | s10.cmd_diff(a.diff, a.jobs)
    closure = headers_seen()
    place(rows, a.jobs)
    if a.resolve_pads:
        return cmd_resolve_pads(rows, a.dry_run)
    if a.plan:
        return cmd_plan(rows, closure, a.plan, a.fast, a.jobs)
    rc = cmd_table(rows, closure)
    import s10system as s10
    s10.cmd_table(a.jobs)
    return rc


if __name__ == '__main__':
    sys.exit(main())
