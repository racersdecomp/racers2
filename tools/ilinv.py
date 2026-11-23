#!/usr/bin/env python
"""ilinv.py - STAGE 2 of the compiler-based discovery: find a SOURCE variant whose front-end output (IL) for one
function equals a target IL (deep1-ilinv, 2026-11-23).

  python tools/ilinv.py 0xADDR [--target DIR] [--src FILE] [--budget N] [--beam B] [--steps S]
                                            [--jobs N] [--no-confirm] [--out DIR]
  python tools/ilinv.py --all [--budget N] ...        every stage-1 target (Part D)
  python tools/ilinv.py 0xADDR --score [--steps 2] [--beam 4] [--budget N]   no IL target: the same generators with the
          score against the original bytes as the gradient (beam, depth 2; 2 x --budget compiles)
  python tools/ilinv.py --selftest [--selftest-all] [--jobs N]   (start = pre-fix source rebuilt from git, target =
          a capture of src/; default 0x445a80 only, ~6 compiles, 25 s)
Work files go to $LR2_WORK (default build/work-ilinv); captures / candidate copies are keyed by pid, so several runs
may share one LR2_WORK; resumable over targets with --all (result.json per target).

--target  a saved c2replay set whose IL for 0xADDR is the goal; default build/work-ilsolve/targets/0xADDR
          (stage 1, sibling deep1-ilb: edit.json there names the IL edits). The set is only READ.
--src     start from this copy of the unit instead of src/<unit> (the self-test uses the pre-commit copies).
Search: the start source is captured and compared with the target (ildiff.distance / explain). Candidate source edits
of the function = every generator of ilgens.py (own / regscreen_edits / permuter passes / nbsweep / scopesweep), ordered
by (1) the corpus prior P(source kind | IL edit kind) for the IL kinds explain() names (tools/ilcorpus_map.json from
ilcorpus.py; the HAND table below is a floor), (2) closeness of the edit to the source lines the IL difference points at.
Each candidate is ONE capture (front end + back end); its distance to the target is measured. Small beam (--beam,
default 3) over up to --steps (3) rounds, --budget compiles in all; stops at distance 0 (canonical IL equal).
Then fscore confirms: `tools/fscore.py 0xADDR --variant SPEC NAME --others [--src FILE]` (100 and no other function of
the unit dropping). Output per function in --out (default $LR2_WORK/inv/0xADDR/, LR2_WORK default build/work-ilinv): spec.py (fscore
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
    # deep2-inv: nameglob / rmw / callobj first (closures 0x47a8e0 0x4761e0 0x4cfc00 0x4fe440 0x501230 0x45e9e0)
    'named-value-inserted': ['own:nameglob', 'nb:rmw', 'nb:callobj', 'nb:callboth', 'nb:nameglob', 'nb:callarg',
                             'pass:lm_call_temp', 'name', 'nb:accessor', 'nb:merge', 'pass:hoist_temp',
                             'pass:fresh_local'],
    'named-value-removed': ['own:callunname', 'nb:unname1', 'unname', 'pass:inline_temp', 'nb:split', 'own:reuse1'],
    'expr-duplicated': ['own:reuse1', 'unname', 'nb:unname1', 'pass:inline_temp', 'pass:unhoist'],
    'expr-reused': ['own:exprreuse', 'name', 'pass:lm_dup_expr', 'pass:hoist_temp'],
    'symbol-merge': ['scope:a', 'scope:d', 'pass:reuse_local', 'pass:lm_merge_locals'],
    'symbol-split': ['scope:b', 'scope:unreuse', 'pass:fresh_local', 'pass:param_fresh', 'scope:a'],
    'stmt-moved': ['own:stmtswap', 'dist', 'pass:temp_sink_move', 'pass:sink_decl', 'scope:c', 'pass:lm_step_perm'],
    'stmt-swapped': ['own:stmtswap', 'dist', 'own:declswap', 'pass:lm_step_perm', 'pass:temp_sink_move'],
    'operand-swap': ['own:commute', 'pass:swap_if_else'],
    'reorder': ['own:commute', 'pass:lm_step_perm', 'dist'],
    'type-change': ['ltype', 'cmpw', 'pass:cast_variant'],
    'const-change': ['own:incform', 'own:compound', 'own:notzero'],
    'op-form': ['own:opsplit', 'own:compound', 'own:incform', 'own:notzero'],
    'opsplit': ['own:opsplit'],
    'opsplit*': ['own:opsplit'],
    'callunname': ['own:callunname'],
    'control-flow': ['pass:loop_form', 'pass:early_return', 'pass:lm_single_exit', 'pass:ternary', 'pass:swap_if_else',
                     'own:notzero'],
    'scope-change': ['scope:a', 'scope:b', 'scope:c', 'scope:e', 'pass:sink_decl'],
    'symbol-attr': ['ltype', 'scope:a'],
    'symbol-use': ['nb:ptrwalk', 'pass:ptr_walk', 'pass:unwalk', 'pass:elem_ptr', 'scope:d', 'own:exprreuse'],
    'other': ['nb:ptrwalk', 'pass:ptr_walk', 'pass:unwalk', 'pass:elem_ptr', 'own:incform', 'own:compound'],
    'stmt-inserted': ['nb:callboth', 'name', 'scope:c', 'pass:lm_call_temp'],
    'stmt-removed': ['unname', 'nb:unname1', 'scope:c'],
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
    cmd = [sys.executable, os.path.join(ROOT, 'tools', 'fscore.py'), '0x%x' % addr, '--variant', spec, '--names', name, '--others',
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
        import ilcorpus as corpus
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


# (unit, addr, commit whose change to the unit is reverted to get the start source); the target is the current src/
SELF = [('legocar', 0x445a80, 'b7d6c1d2'), ('worldrain', 0x46d3c0, 'b7d6c1d2'), ('displaytexture', 0x4d8950, 'b7d6c1d2'),
        ('hulltriangle', 0x50bea0, 'b7d6c1d2')]


def selftest(a):
    """start = the unit with the fixing commit's hunks reverted (rebuilt from git: ilgens.write_prefix), target = a
    capture of the current src/ unit; the search must reach distance 0. Default: 0x445a80 only (about 4 compiles);
    --selftest-all: all four (0x46d3c0 0x445a80 0x4d8950 required, 0x50bea0 informative)."""
    rows = []
    sel = SELF if a.selftest_all else SELF[:1]
    for u, ad, commit in sel:
        cur = os.path.join(HERE, 'sets', u + '.cur')
        srcp = os.path.join(ROOT, 'src', u + '.cpp')
        mj = os.path.join(cur, 'meta.json')
        if not os.path.exists(mj) or os.path.getmtime(mj) < os.path.getmtime(srcp):
            subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'c2replay.py'), 'capture', u + '.cpp', '--out',
                            cur], cwd=ROOT, check=True, capture_output=True)
        pre, ok, bad = G.write_prefix(commit, u + '.cpp', os.path.join(HERE, 'pre', '%x' % ad), near='LEGORACERS2 0x%x' % ad)
        if not ok or bad:
            print('SELFTEST 0x%x: reverting %s on %s.cpp applied %d hunks, %d failed' % (ad, commit, u, ok, bad))
        r = search(ad, cur, src=pre, budget=a.budget, beam=a.beam, steps=a.steps, jobs=a.jobs, confirm=not a.no_confirm,
                   out=os.path.join(HERE, 'inv', 'self_0x%x' % ad))
        r['revert_ok'] = bool(ok) and not bad
        rows.append(r)
    ok = sum(1 for r in rows if r.get('distance') == 0)
    need = {0x46d3c0, 0x445a80, 0x4d8950}
    # not vacuous: the revert applied and the start was NOT already at the target
    good = all(r.get('distance') == 0 and r['revert_ok'] and (r.get('start_distance') or 0) > 0
               for r in rows if int(r['addr'], 16) in need)
    print('SELFTEST: %d of %d rediscovered at distance 0 (required: %s)' % (
        ok, len(rows), ' '.join('0x%x' % x for _, x, _ in sel if x in need)))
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


# order of the score search (and of HAND below): gain / 100 rates per family over the deep2-inv sweeps of 447 rows
# (notes/workers/deep2-inv.md, famstats): rmw, nameglob, callobj, accessor first; scope next; re-types last.
SCORE_PRI = ['nb:rmw', 'own:nameglob', 'nb:nameglob', 'nb:callobj', 'nb:accessor', 'nb:callboth', 'nb:callarg',
             'own:reuse1', 'own:callunname', 'own:opsplit', 'own:stmtswap', 'nb:unname1', 'nb:split', 'nb:merge', 'nb:ptrwalk', 'scope:a', 'scope:d', 'scope:e',
             'scope:b', 'own:exprreuse', 'unname', 'name', 'pass:', 'own:', 'dist', 'scope:c', 'ltype', 'cmpw']


def score_prior(kind):
    for i, p in enumerate(SCORE_PRI):
        if kind.startswith(p) or kind_family(kind).startswith(p):
            return i
    return len(SCORE_PRI)


def score_search(addr, src=None, budget=300, beam=4, steps=2, jobs=3, families=None, out=None, confirm=True,
                 log=print):
    """no IL target: every ilgens edit of the function scored against the ORIGINAL bytes (regscreen._measure, one
    c2replay compile each); beam over --steps rounds (depth 2 by default), ranked by score, distinct code only.
    The search gradient is the score; a 100 is confirmed with fscore --variant --others."""
    import shutil
    from concurrent.futures import ProcessPoolExecutor
    import regscreen as RS
    import c2replay as C
    import c2replay_il as IL
    t0 = time.time()
    unit = unit_of(addr, src)
    start_path = src or os.path.join(ROOT, 'src', unit)
    start = open(start_path, newline='', errors='replace').read()
    out = out or os.path.join(HERE, 'inv', 'score_0x%x' % addr)
    os.makedirs(out, exist_ok=True)
    os.makedirs(RS.WORK, exist_ok=True)
    bd = C.capture(unit, src=start_path if src else None, out=os.path.join(RS.WORK, 'sbase-%d-%s' % (os.getpid(), unit)),
                   quiet=True)
    mangled = IL.decorated(json.load(open(os.path.join(bd, 'meta.json'))), addr)
    shutil.rmtree(bd, ignore_errors=True)
    one = {addr: mangled}
    rows = []
    with ProcessPoolExecutor(jobs, initializer=RS._winit, initargs=('orig',)) as ex:
        b0 = ex.submit(RS._measure, unit, start, 'sb_%x' % addr, one, addr, None, None).result()
        if b0['cf'] or b0.get('score') is None:
            return {'addr': '0x%x' % addr, 'status': 'BASE-FAILED', 'log': b0.get('log')}
        base = b0['score']
        seen_code = {RS.digest(b0['fns'][addr])} if addr in b0['fns'] else set()
        log('0x%x %s base %.2f' % (addr, unit, base))
        frontier = [(base, start, [])]
        best = (base, start, [])
        used = 0
        seen = {hash(start)}
        for step in range(1, steps + 1):
            cands = []
            for sc0, ftext, fed in frontier:
                p = os.path.join(HERE, 'w', 'scur_%x_%d' % (addr, os.getpid()), unit)
                os.makedirs(os.path.dirname(p), exist_ok=True)
                open(p, 'w', newline='').write(ftext)
                errs = []
                for v in G.all_vars(p, addr, families, file_text=ftext, errors=errs):
                    nt = G.apply(ftext, v.hunks)
                    if nt is None or hash(nt) in seen:
                        continue
                    seen.add(hash(nt))
                    cands.append((nt, fed + [(v.kind, v.desc, v.unsafe)]))
            # family prior (deep2-inv sweep statistics): cheapest / best-yield kinds first, type hypotheses last;
            # step 1 may use at most 60% of the budget when a second step follows
            cands.sort(key=lambda c: score_prior(c[1][-1][0]) + (10 if c[1][-1][2] else 0))
            cap = budget - used if step == steps else max(1, int(budget * 0.6)) - used
            cands = cands[:max(0, cap)]
            futs = [(ex.submit(RS._measure, unit, nt, 's%d_%x_%d' % (step, addr, i), one, addr, None, None), nt, ed)
                    for i, (nt, ed) in enumerate(cands)]
            res = []
            for fu, nt, ed in futs:
                try:
                    r = fu.result()
                except Exception:  # pylint: disable=broad-except
                    continue
                used += 1
                if r['cf'] or r.get('score') is None:
                    rows.append({'step': step, 'edits': [e[1] for e in ed], 'score': None})
                    continue
                dg = RS.digest(r['fns'][addr]) if addr in r['fns'] else None
                rows.append({'step': step, 'edits': [e[0] + ': ' + e[1] for e in ed], 'score': r['score'],
                             'unsafe': sum(1 for e in ed if e[2])})
                if dg is None or dg in seen_code:
                    continue               # identical code to something already kept
                seen_code.add(dg)
                res.append((r['score'], nt, ed))
            res.sort(key=lambda x: -x[0])
            log('   step %d: %d compiles, best %s' % (step, len(futs), ' '.join('%.2f' % x[0] for x in res[:6])))
            if res and res[0][0] > best[0]:
                best = res[0]
            frontier = [x for x in res[:beam] if x[0] > base + 0.005] or res[:1]
            if best[0] >= 99.995 or used >= budget or not frontier:
                break
    sc, text, edits = best
    r = {'addr': '0x%x' % addr, 'unit': unit, 'mode': 'score', 'base': base, 'best': sc, 'compiles': used,
         'edits': [list(e) for e in edits], 'seconds': round(time.time() - t0)}
    rows.sort(key=lambda x: -(x['score'] or 0))
    r['top'] = rows[:25]
    if edits:
        name = 'score_%x' % addr
        spec = os.path.join(out, 'spec.py')
        open(spec, 'w', newline='').write(spec_text(addr, unit, name, start, text))
        r['spec'] = os.path.relpath(spec, ROOT)
        if confirm and sc >= 99.995:
            b, s, oth = fscore_confirm(addr, spec, name, src)
            r.update(fscore_base=b, fscore=s, fscore_lines=oth)
    r['status'] = 'HIT-100' if sc >= 99.995 else ('GAIN' if sc > base + 0.005 else 'NO-GAIN')
    json.dump(r, open(os.path.join(out, 'result.json'), 'w'), indent=1, default=str)
    log('0x%x %s: %s %.2f -> %.2f in %d compiles; edits: %s' % (addr, unit, r['status'], base, sc, used,
        ' + '.join('%s [%s]' % (e[0], e[1][:70]) for e in edits) or '-'))
    return r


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
    ap.add_argument('--selftest', action='store_true', help='re-derive 0x445a80 from its pre-fix source (git)')
    ap.add_argument('--selftest-all', action='store_true', help='with --selftest: all four closures')
    ap.add_argument('--strict', action='store_true')
    ap.add_argument('--score', action='store_true', help='no IL target: score-gradient beam search over every '
                    'ilgens edit (depth --steps, default 2 here), result in $LR2_WORK/inv/score_0xADDR/')
    a = ap.parse_args()
    global LOOSE
    LOOSE = not a.strict
    import slots
    with slots.hold(cpu=a.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        if a.selftest or a.selftest_all:
            return selftest(a)
        if a.all:
            return run_all(a)
        if not a.addr:
            ap.print_help()
            return 2
        addr = int(a.addr, 16)
        if a.score:
            r = score_search(addr, src=a.src, budget=a.budget * 2, beam=max(a.beam, 4), steps=min(a.steps, 2),
                             jobs=a.jobs, families=a.families.split(',') if a.families else None, out=a.out,
                             confirm=not a.no_confirm)
            return 0 if r.get('status') == 'HIT-100' else 1
        target = a.target or os.path.join(ILB, '0x%x' % addr)
        r = search(addr, target, src=a.src, budget=a.budget, beam=a.beam, steps=a.steps, jobs=a.jobs,
                   confirm=not a.no_confirm, out=a.out, families=a.families.split(',') if a.families else None)
        return 0 if r.get('distance') == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
