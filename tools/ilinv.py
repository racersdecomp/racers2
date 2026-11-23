#!/usr/bin/env python
"""ilinv.py - STAGE 2 of the compiler-based discovery: find a SOURCE variant whose front-end output (IL) for one
function equals a target IL (deep1-ilinv, 2026-11-23).

  python tools/ilinv.py 0xADDR [--target DIR] [--src FILE] [--budget N] [--beam B] [--steps S]
                                            [--jobs N] [--no-confirm] [--out DIR]
  python tools/ilinv.py --all [--budget N] ...        every stage-1 target (Part D)
  python tools/ilinv.py --selftest [--jobs N]

--target  a saved c2replay set whose IL for 0xADDR is the goal; default build/work-ilsolve/targets/0xADDR
          (stage 1, sibling deep1-ilb: edit.json there names the IL edits). The set is only READ.
--src     start from this copy of the unit instead of src/<unit> (the self-test uses the pre-commit copies).
Search: the start source is captured and compared with the target (ildiff.distance / explain). Candidate source edits
of the function = every generator of gens.py (own / regscreen_edits / permuter passes / nbsweep / scopesweep), ordered
by (1) the corpus prior P(source kind | IL edit kind) for the IL kinds explain() names (corpus_map.json from
corpus.py; a hand prior until it exists), (2) closeness of the edit to the source lines the IL difference points at.
Each candidate is ONE capture (front end + back end); its distance to the target is measured. Small beam (--beam,
default 3) over up to --steps (3) rounds, --budget compiles in all; stops at distance 0 (canonical IL equal).
Then fscore confirms: `tools/fscore.py 0xADDR --variant SPEC NAME --others [--src FILE]` (100 and no other function of
the unit dropping). Output per function in --out (default tools/inv/0xADDR/): spec.py (fscore
--variant format, LF text), result.json (trajectory, final distance, residual explain, fscore lines), and one line on
stdout. A failure reports the residual explain() = IL edits with no source form found.
"""
import argparse
import json
import os
import re
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-ilinv')
os.makedirs(HERE, exist_ok=True)
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
sys.path.insert(0, TOOLDIR)
os.environ.setdefault('REGSCREEN_WORK', os.path.join(HERE, 'rs'))
import ildiff as D  # noqa: E402
import ilgens as G  # noqa: E402
import ilmeasure as M  # noqa: E402

LOOSE = True     # scope levels ignored in the search distance (--strict sets False)
ILB = os.path.join(os.environ.get('ILSOLVE_WORK') or os.path.join(ROOT, 'build', 'work-ilsolve'), 'targets')
MAPF = os.path.join(TOOLDIR, 'ilcorpus_map.json')
# hand prior (used until corpus_map.json exists, and as a floor afterwards): IL kind -> source kinds, most likely first
HAND = {
    'named-value-inserted': ['nb:callboth', 'nb:callobj', 'nb:callarg', 'pass:lm_call_temp', 're:name', 'nb:merge',
                             'pass:hoist_temp', 'pass:fresh_local', 'nb:accessor'],
    'named-value-removed': ['nb:unname1', 're:unname', 'pass:inline_temp', 'nb:split', 'own:reuse1'],
    'expr-duplicated': ['own:reuse1', 're:unname', 'nb:unname1', 'pass:inline_temp', 'pass:unhoist'],
    'expr-reused': ['own:exprreuse', 're:name', 'pass:lm_dup_expr', 'pass:hoist_temp'],
    'symbol-merge': ['scope:a', 'scope:d', 'pass:reuse_local', 'pass:lm_merge_locals'],
    'symbol-split': ['scope:b', 'scope:unreuse', 'pass:fresh_local', 'pass:param_fresh', 'scope:a'],
    'stmt-moved': ['re:dist', 'pass:temp_sink_move', 'pass:sink_decl', 'scope:c', 'pass:lm_step_perm'],
    'stmt-swapped': ['re:dist', 'own:declswap', 'pass:lm_step_perm', 'pass:temp_sink_move'],
    'operand-swap': ['own:commute', 'pass:swap_if_else'],
    'reorder': ['own:commute', 'pass:lm_step_perm', 're:dist'],
    'type-change': ['re:ltype', 're:cmpw', 'pass:cast_variant'],
    'const-change': ['own:incform', 'own:compound', 'own:notzero'],
    'control-flow': ['pass:loop_form', 'pass:early_return', 'pass:lm_single_exit', 'pass:ternary', 'pass:swap_if_else',
                     'own:notzero'],
    'scope-change': ['scope:a', 'scope:b', 'scope:c', 'scope:e', 'pass:sink_decl'],
    'symbol-attr': ['re:ltype', 'scope:a'],
    'symbol-use': ['nb:ptrwalk', 'pass:ptr_walk', 'pass:unwalk', 'pass:elem_ptr', 'scope:d', 'own:exprreuse'],
    'other': ['nb:ptrwalk', 'pass:ptr_walk', 'pass:unwalk', 'pass:elem_ptr', 'own:incform', 'own:compound'],
    'stmt-inserted': ['nb:callboth', 're:name', 'scope:c', 'pass:lm_call_temp'],
    'stmt-removed': ['re:unname', 'nb:unname1', 'scope:c'],
}


def kind_family(k):
    """'scope:a:hoist' style kinds of scopesweep come as scope:<kind>; keep the first two fields"""
    return ':'.join(k.split(':')[:2])


def load_prior():
    pr = {}
    if os.path.exists(MAPF):
        m = json.load(open(MAPF))
        for ilk, srcs in m.get('il_to_src', {}).items():
            tot = float(sum(srcs.values())) or 1.0
            pr[ilk] = {s: n / tot for s, n in srcs.items()}
    for ilk, srcs in HAND.items():
        d = pr.setdefault(ilk, {})
        for i, s in enumerate(srcs):
            d[s] = max(d.get(s, 0.0), 0.3 / (1 + i))
    return pr


def var_line(text, v):
    old = v.hunks[0][0]
    p = text.find(old)
    if p < 0:
        return 0
    lead = len(old) - len(old.lstrip())
    return text.count('\n', 0, p + lead) + 1


def rank(vars_, text, ex, prior):
    ilkinds = [e['kind'] for e in ex if e['kind'] != 'keyres'] or ['other']
    lines = [e.get('line_a') for e in ex if e.get('line_a')]
    out = []
    for v in vars_:
        k = kind_family(v.kind)
        p = max([prior.get(ik, {}).get(k, 0.0) for ik in ilkinds] + [0.0])
        ln = var_line(text, v)
        near = min([abs(ln - l) for l in lines] or [50])
        s = p * 10 + 3.0 / (1 + near) - (1.0 if v.unsafe else 0.0)
        out.append((s, v))
    out.sort(key=lambda x: -x[0])
    return [v for _, v in out]


def unit_of(addr, src=None):
    if src:
        # the unit is the file name; the copy must keep it
        return os.path.basename(src)
    import fscore
    return os.path.basename(fscore.find_unit(addr, os.path.join(ROOT, 'src'))[0])


def mangled_for(addr, unit, target):
    u = D.unit(target)
    return D.mangled_name(u.meta, addr)


def spec_text(addr, unit, name, start, final):
    hs = G.hunks_of(start.replace('\r\n', '\n'), final.replace('\r\n', '\n'))
    s = '# ilinv variant for 0x%x (%s)\nVARIANTS = {\n    %r: [\n' % (addr, unit, name)
    for o, n in hs:
        s += '        (%r,\n         %r),\n' % (o, n)
    return s + '    ],\n}\n'


SCORE = re.compile(r'^(\S+)\s+0x([0-9a-f]+)\s+([\d.]+)%')


def fscore_confirm(addr, spec, name, src=None):
    cmd = [sys.executable, os.path.join(ROOT, 'tools', 'fscore.py'), '0x%x' % addr, '--variant', spec, '--names', name, '--others', '--force',
           '--jobs', '2']
    if src:
        cmd += ['--src', src]
    try:
        p = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=1200)
    except subprocess.TimeoutExpired:
        return None, None, ['timeout']
    lines = [l for l in p.stdout.splitlines() if l.strip()]
    base = score = None
    others = []
    for l in lines:
        m = SCORE.match(l)
        if m and m.group(1) == 'base':
            base = float(m.group(3))
        elif m and m.group(1) == name:
            score = float(m.group(3))
        elif 'others' in l.lower() or 'COMPILE FAILED' in l:
            others.append(l.strip())
    return base, score, others or lines[-6:]


def search(addr, target, src=None, budget=150, beam=3, steps=3, jobs=3, confirm=True, out=None, log=print,
           families=None):
    t0 = time.time()
    unit = unit_of(addr, src)
    start_path = src or os.path.join(ROOT, 'src', unit)
    start = open(start_path, newline='', errors='replace').read()
    mangled = mangled_for(addr, unit, target)
    T = M.ref_fn(target, mangled)
    out = out or os.path.join(HERE, 'inv', '0x%x' % addr)
    os.makedirs(out, exist_ok=True)
    tagbase = 'inv%x_%d' % (addr, os.getpid())
    r0 = M.measure(unit, start, tagbase + '_s', [(mangled, T)], explain=False)
    if r0['cf']:
        return {'addr': '0x%x' % addr, 'status': 'START-COMPILE-FAILED', 'log': r0['log']}
    d0 = r0['fns'][mangled]['loose' if LOOSE else 'distance']
    # explain ours -> target needs the start's FnIL
    sd, _ = M.capture(unit, start, tagbase + '_s2')
    S0 = D.FnIL(sd, mangled)
    ex0 = D.explain(S0, T)
    M.release(sd)
    ej = os.path.join(target, 'edit.json')
    if os.path.exists(ej):
        import corpus
        for e in json.load(open(ej)).get('edits', []):
            ex0 = ex0 + [{'kind': corpus.S1MAP.get(e.get('kind'), e.get('kind')), 'human': 'stage 1: ' + str(e.get('human')),
                          'stage1': True}]
    log('0x%x %s start distance %.2f: %s' % (addr, unit, d0, '; '.join(e['kind'] for e in ex0)))
    prior = load_prior()
    traj = [{'step': 0, 'distance': d0, 'edits': []}]
    frontier = [(d0, start, [], ex0)]
    best = (d0, start, [], ex0)
    used = 0
    seen = {hash(start)}
    k = 0
    for step in range(1, steps + 1):
        if best[0] == 0 or used >= budget:
            break
        lists = []
        for fd, ftext, fedits, fex in frontier:
            cands = []
            lists.append(cands)
            p = os.path.join(HERE, 'w', 'cur_%x_%d' % (addr, os.getpid()), unit)
            os.makedirs(os.path.dirname(p), exist_ok=True)
            open(p, 'w', newline='').write(ftext)
            errs = []
            vs = G.all_vars(p, addr, families, file_text=ftext, errors=errs)
            for e in errs:
                log('   generator error %s' % e)
            for v in rank(vs, ftext, fex, prior):
                nt = G.apply(ftext, v.hunks)
                if nt is None or hash(nt) in seen:
                    continue
                seen.add(hash(nt))
                cands.append((ftext, fedits, v, nt))
        per = max(1, (budget - used) // max(1, steps - step + 1))
        # interleave frontier members' lists so each beam member gets a share
        # interleave the frontier members' ranked lists so every beam member gets a share
        cands = [l[i] for i in range(max([len(l) for l in lists] or [0])) for l in lists if i < len(l)][:per]
        res = []

        def one(c):
            ftext, fedits, v, nt = c
            tag = '%s_%d_%d' % (tagbase, step, cands.index(c))
            r = M.measure(unit, nt, tag, [(mangled, T)], explain=False)
            if r['cf']:
                return None
            return (r['fns'][mangled].get('loose' if LOOSE else 'distance'), nt, fedits + [(v.kind, v.desc, v.unsafe)])
        with ThreadPoolExecutor(jobs) as exe:
            chunk = max(jobs * 2, 4)
            for c0 in range(0, len(cands), chunk):
                for r in exe.map(one, cands[c0:c0 + chunk]):
                    used += 1
                    if r and r[0] is not None:
                        res.append(r)
                if any(r[0] == 0 for r in res):
                    break           # distance 0 found: stop this round early
        res.sort(key=lambda r: r[0])
        if not res:
            break
        log('   step %d: %d compiles, best distances %s' % (step, len(cands), ' '.join('%.2f' % r[0] for r in res[:6])))
        nf = []
        for dd, nt, ed in res[:beam]:
            if dd < best[0] or (dd == best[0] and len(ed) < len(best[2])):
                pass
            sd, _ = M.capture(unit, nt, '%s_x%d' % (tagbase, len(nf)))
            F = D.FnIL(sd, mangled)
            ex = D.explain(F, T)
            M.release(sd)
            nf.append((dd, nt, ed, ex))
        if nf[0][0] < best[0]:
            best = nf[0]
        traj.append({'step': step, 'distance': nf[0][0], 'edits': [e[1] for e in nf[0][2]]})
        frontier = [x for x in nf if x[0] <= best[0] + 2.0]
        if best[0] == 0:
            break
    dist, text, edits, ex = best
    res = {'addr': '0x%x' % addr, 'unit': unit, 'target': os.path.relpath(target, ROOT), 'start_distance': d0,
           'distance': dist, 'edits': edits, 'trajectory': traj, 'compiles': used,
           'residual': [] if dist == 0 else [{'kind': e['kind'], 'human': e['human']} for e in ex],
           'start_explain': [{'kind': e['kind'], 'human': e['human']} for e in ex0], 'seconds': round(time.time() - t0)}
    if edits:
        name = 'ilinv_%x' % addr
        spec = os.path.join(out, 'spec.py')
        open(spec, 'w', newline='').write(spec_text(addr, unit, name, start, text))
        res['spec'] = os.path.relpath(spec, ROOT)
        if confirm and dist <= 1.5:   # small residuals (a conv type, a level) are often not c2 inputs: let the bytes decide
            b, s, oth = fscore_confirm(addr, spec, name, src)
            res.update(fscore_base=b, fscore=s, fscore_lines=oth)
            if s is not None and s < 99.995:
                res['note'] = ('canonical IL equal to the target but bytes not 100: key residues mod 64 of address '
                               'constants (G10) %s' % ('differ' if ex and ex[0]['kind'] == 'keyres' else 'are equal (UNEXPLAINED)'))
    elif dist == 0:
        res['note'] = 'start already at distance 0'
    res['unsafe_edits'] = sum(1 for e in edits if e[2])
    res['status'] = 'CLOSED' if dist == 0 else ('IMPROVED' if dist < d0 else 'NOT-CLOSED')
    if dist > 0 and (res.get('fscore') or 0) >= 99.995:
        res['status'] = 'CLOSED-BYTES'
    if d0 == 0 and not edits:
        res['status'] = 'IL-EQUAL-AT-START'
        res['residual'] = [{'kind': e['kind'], 'human': e['human']} for e in ex0]
    json.dump(res, open(os.path.join(out, 'result.json'), 'w'), indent=1, default=str)
    log('0x%x %s: %s distance %.2f -> %.2f in %d compiles%s; edits: %s' % (
        addr, unit, res['status'], d0, dist, used,
        '' if 'fscore' not in res else ' fscore %s -> %s' % (res.get('fscore_base'), res.get('fscore')),
        ' + '.join('%s [%s]' % (e[0], e[1][:70]) for e in edits) or '-'))
    for e in res['residual'][:6]:
        log('    residual %-20s %s' % (e['kind'], e['human'][:160]))
    return res


SELF = [('worldrain', 0x46d3c0), ('legocar', 0x445a80), ('displaytexture', 0x4d8950), ('hulltriangle', 0x50bea0)]


def selftest(a):
    ok = 0
    rows = []
    for u, ad in SELF:
        cur = os.path.join(HERE, 'sets', u + '.cur')
        pre = os.path.join(HERE, 'pre', u + '.cpp')
        if not os.path.exists(os.path.join(cur, 'meta.json')):
            subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'c2replay.py'), 'capture', u + '.cpp', '--out',
                            cur], cwd=ROOT, check=True, capture_output=True)
        r = search(ad, cur, src=pre, budget=a.budget, beam=a.beam, steps=a.steps, jobs=a.jobs, confirm=not a.no_confirm,
                   out=os.path.join(HERE, 'inv', 'self_0x%x' % ad))
        rows.append(r)
        ok += r.get('distance') == 0
    print('SELFTEST: %d of %d rediscovered at distance 0 (required: 0x46d3c0 0x445a80 0x4d8950)' % (ok, len(SELF)))
    need = {0x46d3c0, 0x445a80, 0x4d8950}
    good = all(r.get('distance') == 0 for r in rows if int(r['addr'], 16) in need)
    print('SELFTEST', 'PASS' if good else 'FAIL')
    return 0 if good else 1


def run_all(a):
    if not os.path.isdir(ILB):
        print('no stage-1 targets yet (%s)' % ILB)
        return 1
    rows = []
    pri = [x.lower() for x in (a.first or '').split(',') if x]
    skip = {x.lower() for x in (a.skip or '').split(',') if x}
    names = sorted(os.listdir(ILB), key=lambda n: (pri.index(n.lower()) if n.lower() in pri else len(pri), n))
    for name in names:
        if name.lower() in skip:
            continue
        if not re.match(r'^0x[0-9a-f]+$', name):
            continue
        tdir = os.path.join(ILB, name)
        if not os.path.exists(os.path.join(tdir, 'meta.json')):
            continue
        try:
            ej = json.load(open(os.path.join(tdir, 'edit.json')))
        except (OSError, ValueError):
            ej = {}
        if (ej.get('base_score') or 0) >= 99.995:
            print('%s: already 100 before the IL edit (base_score %s): skipped' % (name, ej.get('base_score')))
            continue
        # work on a private copy: never run anything inside stage 1's directory
        import shutil
        cp = os.path.join(HERE, 'sets', 'ilb', name)
        if not os.path.exists(os.path.join(cp, 'meta.json')) or \
                os.path.getmtime(os.path.join(cp, 'meta.json')) < os.path.getmtime(os.path.join(tdir, 'meta.json')):
            shutil.rmtree(cp, ignore_errors=True)
            shutil.copytree(tdir, cp)
        tdir = cp
        outd = os.path.join(HERE, 'inv', name)
        if os.path.exists(os.path.join(outd, 'result.json')) and not a.redo:
            rows.append(json.load(open(os.path.join(outd, 'result.json'))))
            continue
        try:
            rows.append(search(int(name, 16), tdir, budget=a.budget, beam=a.beam, steps=a.steps, jobs=a.jobs,
                               confirm=not a.no_confirm, out=outd))
        except Exception as e:  # pylint: disable=broad-except
            print('%s: ERROR %r' % (name, e))
    print('%d targets: %d closed' % (len(rows), sum(1 for r in rows if r.get('status') == 'CLOSED')))
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--target')
    ap.add_argument('--src')
    ap.add_argument('--budget', type=int, default=150)
    ap.add_argument('--beam', type=int, default=3)
    ap.add_argument('--steps', type=int, default=3)
    ap.add_argument('--jobs', type=int, default=3)
    ap.add_argument('--no-confirm', action='store_true')
    ap.add_argument('--out')
    ap.add_argument('--families')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--redo', action='store_true')
    ap.add_argument('--first', help='comma list of 0xADDR run first (--all)')
    ap.add_argument('--skip', help='comma list of 0xADDR not run (--all)')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--strict', action='store_true')
    a = ap.parse_args()
    global LOOSE
    LOOSE = not a.strict
    import slots
    with slots.hold(cpu=a.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        if a.selftest:
            return selftest(a)
        if a.all:
            return run_all(a)
        if not a.addr:
            ap.print_help()
            return 2
        addr = int(a.addr, 16)
        target = a.target or os.path.join(ILB, '0x%x' % addr)
        r = search(addr, target, src=a.src, budget=a.budget, beam=a.beam, steps=a.steps, jobs=a.jobs,
                   confirm=not a.no_confirm, out=a.out, families=a.families.split(',') if a.families else None)
        return 0 if r.get('distance') == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
