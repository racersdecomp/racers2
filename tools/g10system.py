"""g10system.py (gten1) - the G10 header system: every tie-sensitive function, its allowed residues, and what a header
change does to them. Called as `python tools/g10solve.py --system ...` (or directly).

WHY. A declaration edit reaches an unrelated function only through the front-end symbol number of its freed address
constants, mod 64 (rule G10, notes/vc6_g10.md 1-8). On the current tree that exposure is a short list of functions
(tools/g10_scan.tsv, rebuilt by `g10budget.py --scan`); each has one code CLASS per uniform shift D = 0..63 of the
symbols before it, and each class has a measured score (tools/g10_classes.tsv, rebuilt by `--score`). A header edit
of d symbols shifts every unit that includes the header by d, so the whole tree is one constraint system:
    for every sensitive unit u:   (sum of d_h over the headers h that u sees  +  e_u)  mod 64   in   ALLOWED(u)
e_u = a unit-local edit (declarations in the .cpp before the function, or a header only u sees). ALLOWED(u) = the
residues at which every function of u keeps (or reaches) the class you want.

  python tools/g10solve.py --system                       the table: per function its classes, scores and residues;
                                                         per unit the residues that keep every 100% function and the
                                                         best joint residue; the headers only that unit sees
  python tools/g10solve.py --system --plan "model.h=+4,gameflow.h=+13"
                                                         what that edit does: per function the class / score at its
                                                         new residue (FLIP = code changes), and the unit-local e that
                                                         repair it (or reach the best class)
  python tools/g10solve.py --system --diff [BASE]         the same for the working tree's header edits vs BASE
                                                         (default integration): D is MEASURED per function by two
                                                         logged compiles of each sensitive unit (g10hdr), so header
                                                         position (top-only rows) is exact; ~1 min
  python tools/g10solve.py --system --score               rescore every class (fscore; needs a cmp.sh build) ->
                                                         tools/g10_classes.tsv (~5 min)
Weights to turn an edit into d: accessor 3, setter 4, member function 1 + params, data member 1, static member 2,
class 8 + members, enum 1 + enumerators (vc6_g10.md section 2; `g10predict.py --weights`).
A pad declaration added only for its count is a match-only device: never land one; land REAL declarations (PS2
names, usage) whose total satisfies the table, or accept the listed drops (expected_drops) and repair per unit.
"""
import argparse
import os
import re
import subprocess
import sys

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


def load_scan():
    """-> {(unit, addr): {'name':, 'top': str64, 'after': str64}}"""
    out = {}
    for l in open(SCAN):
        if l.startswith('#') or not l.strip():
            continue
        t = l.rstrip('\n').split('\t')
        if len(t) >= 6:
            r = out.setdefault((t[1], t[2]), {'name': t[5]})
            r[t[0]] = t[4]
    return out


def load_classes():
    """-> {(unit, addr, pos): {class: score}}"""
    out = {}
    if os.path.exists(CLASSES):
        for l in open(CLASSES):
            if l.startswith('#') or not l.strip():
                continue
            u, ad, ps, c, v = l.rstrip('\n').split('\t')[:5]
            out.setdefault((u, ad, ps), {})[c] = float(v)
    return out


def headers_seen():
    inc = {}
    for f in os.listdir(SRC):
        if f.endswith(('.h', '.inl', '.cpp')):
            inc[f] = [os.path.basename(x) for x in INC.findall(open(os.path.join(SRC, f), errors='replace').read())]

    def closure(f):
        seen, st = set(), [f]
        while st:
            for y in inc.get(st.pop(), []):
                if y not in seen:
                    seen.add(y)
                    st.append(y)
        return seen
    return closure


def fn_rows(scan, cls):
    """one row per function: the position string that applies to header edits (after if scanned, else top)."""
    rows = []
    for (u, ad), r in sorted(scan.items()):
        s = r.get('after') or r.get('top')
        ps = 'after' if r.get('after') else 'top'
        sc = cls.get((u, ad, ps), {})
        rows.append(dict(unit=u, addr=ad, name=r['name'], s=s, pos=ps, top_only=not r.get('after'),
                         score={c: sc.get(c) for c in set(s)}))
    return rows


def score_at(r, d):
    return r['score'].get(r['s'][d % 64])


def hard(f):
    """a function at 100% today (or with no score: treated as 100%, the safe side)."""
    v = f['score'].get('A')
    return v is None or v >= 100


def unit_table(rows):
    units = {}
    for r in rows:
        units.setdefault(r['unit'], []).append(r)
    out = {}
    for u, fl in units.items():
        keep = [all(f['s'][d] == 'A' for f in fl if hard(f)) for d in range(64)]
        tot = [sum((score_at(f, d) or 0) for f in fl) for d in range(64)]
        best = max(tot[d] for d in range(64) if keep[d]) if any(keep) else max(tot)
        out[u] = dict(fns=fl, keep=keep, tot=tot, best=[keep[d] and abs(tot[d] - best) < 1e-6 for d in range(64)],
                      gain=best - tot[0])
    return out


def cmd_table(rows, closure):
    ut = unit_table(rows)
    sens = sorted(ut)
    sees = {u: closure(u) for u in sens}
    print('G10 system: %d tie-sensitive functions in %d units (scan: %s; scores: %s)' % (
        len(rows), len(sens), os.path.relpath(SCAN, ROOT), os.path.relpath(CLASSES, ROOT)
        if os.path.exists(CLASSES) else 'MISSING - run --score'))
    for u in sens:
        t = ut[u]
        print('\n%s' % u)
        for f in t['fns']:
            cl = sorted(set(f['s']), key=lambda c: -(f['score'].get(c) or -1))
            print('  %-9s %-6s now %s%s' % (f['addr'], f['pos'] + ('*' if f['top_only'] else ''),
                                           '%.2f' % f['score']['A'] if f['score'].get('A') is not None else '?',
                                           '   (top only: moves only with edits BEFORE the header that declares its '
                                           'constants)' if f['top_only'] else ''))
            for c in cl[:5]:
                print('      class %s %-7s at D = %s' % (c, '%.2f' % f['score'][c] if f['score'].get(c) is not None
                                                        else '?', runs([x == c for x in f['s']])))
            if len(cl) > 5:
                print('      ... %d more classes' % (len(cl) - 5))
        print('  ALLOWED (every 100%% function keeps its code): D = %s' % runs(t['keep']))
        print('  BEST joint residue (max summed score inside ALLOWED): D = %s  (%+.2f points vs D = 0)' % (
            runs(t['best']), t['gain']))
        others = set().union(*(sees[x] for x in sens if x != u))
        priv = sorted(h for h in sees[u] if h not in others)
        print('  headers only this sensitive unit sees: %s' % (' '.join(priv) or 'none (use the .cpp itself)'))
    return 0


def cmd_plan(rows, closure, plan):
    spec = {}
    for part in plan.split(','):
        h, _, v = part.partition('=')
        spec[h.strip()] = int(v)
    bad = 0
    for h in spec:
        if not os.path.exists(os.path.join(SRC, h)):
            sys.exit('no src/%s' % h)
    ut = unit_table(rows)
    print('%-17s %-9s %-4s %-24s %s' % ('unit', 'addr', 'D', 'class / score', 'repair: unit-local e back to ALLOWED '
                                                                        '(best first)'))
    for u in sorted(ut):
        seen = closure(u)
        d = sum(v for h, v in spec.items() if h in seen)
        for f in ut[u]['fns']:
            c = f['s'][d % 64]
            v = f['score'].get(c)
            flip = c != 'A'
            bad += flip and hard(f)
            rp = ''
            if flip or not ut[u]['keep'][d % 64]:
                es = [e for e in range(-31, 33) if ut[u]['keep'][(d + e) % 64]]
                es.sort(key=lambda e: (-ut[u]['tot'][(d + e) % 64], abs(e)))
                rp = ' '.join('%+d' % e for e in es[:6]) or 'none'
            print('%-17s %-9s %-4s %-24s %s' % (u, f['addr'], '%+d' % d, '%s %s%s' % (
                c, '%.2f' % v if v is not None else '?', '  FLIP' if flip else ''), rp))
    if any(r['top_only'] for r in rows):
        print('top-only rows (*) move only with edits BEFORE the header that declares their constants; --diff measures it')
    print('%d function(s) at 100%% would change code' % bad)
    return 1 if bad else 0


def cmd_diff(rows, base, jobs):
    import g10hdr as gh
    import g10predict as g
    from concurrent.futures import ThreadPoolExecutor
    units = sorted(set(r['unit'] for r in rows))
    hdrs = gh.changed_headers(base)
    if not hdrs:
        print('no header differs from %s' % base)
        return 0
    bt = {}
    for h in hdrs:
        t = subprocess.run(['git', 'show', '%s:src/%s' % (base, h)], cwd=ROOT, capture_output=True, text=True,
                           errors='replace')
        bt[h] = t.stdout.replace('\r\n', '\n') if t.returncode == 0 else ''
    g.in_slot()

    def one(u):
        try:
            return u, gh.measure(u, bt), gh.measure(u, {'__all_headers__': ''}), None
        except Exception as e:  # noqa: BLE001
            return u, None, None, ' '.join(str(e).split())[:200]
    bad = 0
    with ThreadPoolExecutor(jobs) as ex:
        res = {u: (fb, fh, err) for u, fb, fh, err in ex.map(one, units)}
    print('headers changed vs %s: %s' % (base, ' '.join(hdrs)))
    for r in rows:
        fb, fh, err = res[r['unit']]
        if err:
            print('%-17s %-9s COMPILE FAILED %s' % (r['unit'], r['addr'], err))
            continue
        f1, f0 = fh.get(r['name']), fb.get(r['name'])
        if not f1 or not f0:
            print('%-17s %-9s not found in the listing' % (r['unit'], r['addr']))
            continue
        d = gh.delta(f0, f1) or 0
        code = f0.asm != f1.asm
        c = r['s'][d % 64]
        v = r['score'].get(c)
        bad += code and hard(r)
        print('%-17s %-9s D=%+d  %s  table class %s %s' % (r['unit'], r['addr'], d, 'CODE MOVES' if code else 'same code',
                                                          c, '%.2f' % v if v is not None else '?'))
    return 1 if bad else 0


def cmd_score(jobs):
    """score one representative shift per class of every function with fscore (pads; measuring only)."""
    import g10predict as g
    scan = load_scan()
    out = ['# g10system --score: score of each G10 code class (fscore, pads at the scan position). A = tree as scanned.',
           '# unit\taddr\tpos\tclass\tscore\trepresentative shift']
    by = {}
    for (u, ad), r in scan.items():
        for ps in ('top', 'after'):
            if r.get(ps):
                by.setdefault((u, ps), []).append((ad, r[ps]))
    for (u, ps), fl in sorted(by.items()):
        text = g.read(g.src_path(u))
        lines = text.split('\n')
        if ps == 'after':
            # the last #include before the first function (a later one, e.g. renderstate.cpp's second display.h,
            # would pad behind the function); the whole prefix keeps the replacement unique
            first = next((i for i, l in enumerate(lines) if l.startswith('// FUNCTION:')), len(lines))
            last = max(i for i, l in enumerate(lines[:first]) if re.match(r'\s*#\s*include', l))
            anchor = '\n'.join(lines[:last + 1])
        else:
            anchor = lines[0]
        reps = {}
        for ad, s in fl:
            for d, c in enumerate(s):
                reps.setdefault((ad, c), d)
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
        addrs = sorted(set(a for a, s in fl))
        cmd = [sys.executable, os.path.join(HERE, 'fscore.py')] + addrs + ['--unit', u, '--variant', spec,
                                                                          '--jobs', str(jobs)]
        r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)
        sc, base = {}, {}
        for l in r.stdout.splitlines():
            m = re.match(r'\s*(\S+)\s+(0x[0-9a-f]+)\s+(PERFECT|[0-9.]+%)(?:.*base ([0-9.]+)%)?', l)
            if m:
                v = 100.0 if m.group(3) == 'PERFECT' else float(m.group(3).rstrip('%'))
                sc[(m.group(1), m.group(2))] = v
                if m.group(4):
                    base[m.group(2)] = float(m.group(4))
        if not sc and ks:
            print('fscore gave nothing for %s %s: %s' % (u, ps, (r.stdout + r.stderr)[-300:]))
        for ad, s in fl:
            for c in sorted(set(s)):
                v = base.get(ad) if c == 'A' else sc.get(('P%d' % reps[(ad, c)], ad))
                if c == 'A' and v is None:
                    v = 100.0 if any(k[1] == ad for k in sc) or not ks else None
                out.append('%s\t%s\t%s\t%s\t%s\t%d' % (u, ad, ps, c, '%.2f' % v if v is not None else '-1', reps[(ad, c)]))
        print('scored %s %s: %d functions, %d variants' % (u, ps, len(fl), len(ks)), flush=True)
    open(CLASSES, 'w', newline='\n').write('\n'.join(out) + '\n')
    print('wrote %s' % os.path.relpath(CLASSES, ROOT))
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--system', action='store_true')
    ap.add_argument('--plan')
    ap.add_argument('--diff', nargs='?', const='integration')
    ap.add_argument('--score', action='store_true')
    ap.add_argument('--jobs', type=int, default=6)
    a = ap.parse_args(argv)
    if a.score:
        return cmd_score(a.jobs)
    rows = fn_rows(load_scan(), load_classes())
    if a.diff:
        return cmd_diff(rows, a.diff, a.jobs)
    closure = headers_seen()
    if a.plan:
        return cmd_plan(rows, closure, a.plan)
    return cmd_table(rows, closure)


if __name__ == '__main__':
    sys.exit(main())
