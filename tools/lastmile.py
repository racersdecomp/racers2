#!/usr/bin/env python
"""lastmile.py - turn near-misses (>= 95%) into exact matches by a TARGETED, class-driven variant search (worker lm1).

  python tools/lastmile.py run 0xADDR [...] | --list FILE | --band 95 [--limit N]
                           [--jobs 8] [--rounds 3] [--beam 3] [--cap 200] [--time 240] [--unsafe] [--fresh] [--no-review]
  python tools/lastmile.py status                       # every function tried: class, base -> best, status
  python tools/lastmile.py apply [0xADDR ...] [--commit [--trailer-file F]] [--submit BRANCH]
  python tools/lastmile.py selftest [--limit N]         # the lm_ passes over annotated functions + negative cases
Needs a full `tools/cmp.sh` build of the tree (build/), `source tools/env.sh`.

run, per function (no model tokens; ~0.5-4 min):
  1. tools/firstdiff.py --json: the independent divergence clusters and their classes (+ tiepredict for a TIE).
  2. class -> pass families (FAMILY below; permuter passes + tools/permuter/passes_lm.py). Every pass is ENUMERATED over
     its sites (deterministic, no random search), duplicates dropped.
  3. each variant = an edit of that one function; compiled (precompiled headers when they reproduce the base) and scored
     with the fscore scorer (reccmp's comparator, the build's link addresses) in parallel inside the machine CPU budget
     (tools/slots.py, class perm). Beam on (score, operand-level distance); later rounds route on the best variant's own
     diff categories. Stops at 100%, after --rounds, --time, or when a round changes no code.
  4. a 100% variant is recompiled without PCH and every other function of the unit must keep its score -> status WIN
     (state build/lastmile/<addr>.json, diff build/lastmile/<addr>.diff). Otherwise the best variant, classes and score
     are appended to notes/lastmile_review.md (+ notes/lastmile/<addr>.diff when it improved).
apply (the gate): equiv.py verdicts of the base build, WIN edits written to src/, tools/cmp.sh, then every target must
  be 100% in the real build and NO function of the program may be lower than before (offenders reverted, rebuilt),
  then tools/equiv.py on every applied function: kept only when EQUIVALENT, or the verdict/description is unchanged
  from the base build (known artefact). --commit commits src/; --submit runs precheck --quick and tools/queue.sh.
Never auto-applied: --unsafe passes (types/casts), macro-expanded bodies, anything that lowers a neighbour.
"""
import argparse
import difflib
import hashlib
import json
import os
import builddir
import random
import re
import shutil
import subprocess
import sys
import threading
import time
import lr2paths
from concurrent.futures import ThreadPoolExecutor, as_completed

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
VERSION = 3

FAMILY = {
    'TIE': 'lm_double lm_call_temp lm_dup_expr hoist_temp hoist_multi float_temp inline_temp unhoist ref_temp elem_ptr lm_global_local stmt_move '
           'reorder_stmts stmt_move_far sink_decl split_merge_decl fp_commute_same commute compound_assign index_form '
           'ptr_walk unwalk lm_step_perm lm_merge_locals fresh_local reuse_local fold_helper inline_helper',
    'SCHED': 'stmt_move lm_store_perm reorder_stmts stmt_move_far lm_step_perm lm_call_temp lm_dup_expr hoist_temp hoist_multi ref_temp float_temp unhoist '
             'inline_temp sink_decl split_merge_decl temp_sink_move ctor_init_split lm_global_local compound_assign incdec',
    'STACK': 'lm_call_temp lm_merge_locals reuse_local fresh_local lm_param_reuse lm_scope lm_hoist_decl move_decl sink_decl '
             'split_merge_decl inline_temp unhoist hoist_temp float_temp lm_single_exit ternary_form',
    'SAVE': 'lm_single_exit lm_switch_break early_return swap_if_else ternary_form ternary and_chain',
    'STRUCT': 'loop_form unwalk ptr_walk index_form elem_ptr lm_single_exit lm_switch_break early_return swap_if_else '
              'and_chain ternary ternary_form switch_order cond_style flip_compare lm_step_perm incdec fold_helper inline_helper',
    'REG': 'lm_step_perm lm_call_temp lm_dup_expr stmt_move lm_store_perm reorder_stmts lm_global_local hoist_temp hoist_multi unhoist inline_temp sink_decl '
           'split_merge_decl move_decl reuse_local fresh_local ref_temp elem_ptr commute flip_compare ternary_form stmt_move_far',
}
CLASS_FAM = {'OPERAND-ORDER TIE': ['TIE'], 'SCHEDULING': ['SCHED'], 'STRUCTURE': ['STRUCT', 'SAVE'], 'REGISTER': ['REG'],
             'STACK-SLOT': ['STACK'], 'FRAME-SIZE': ['STACK'], 'SPILL/EXTRA-INSTR': ['STACK', 'REG'],
             'unclassified': ['SCHED', 'STRUCT']}
CAT_FAM = {'sched': 'SCHED', 'stack': 'STACK', 'reg': 'REG', 'flow': 'STRUCT', 'shape': 'STRUCT', 'call': 'SCHED'}
REPORT_ONLY = ('CONSTANT/NAMING', 'INLINE', 'JUMP-DISTANCE')
CHECKED = ('stmt_move_far', 'temp_sink_move')        # tagged unsafe in the permuter; allowed here, equiv must say EQUIVALENT


def shared():
    return os.environ.get('LR2_SHARED') or os.path.join(os.path.dirname(os.path.dirname(ROOT)), 'lr2')


def sdir():
    d = os.environ.get('LR2_LM_STATE') or os.path.join(ROOT, 'build', 'lastmile')
    os.makedirs(d, exist_ok=True)
    return d


def log(msg):
    print(time.strftime('%H:%M:%S ') + msg, flush=True)


# ---------------------------------------------------------------------------------------------- enumeration
class EnumRng:
    """Stands in for random.Random inside a pass: answers follow a script, unscripted answers are 0; records arities."""
    RV = (0.2, 0.45, 0.8)

    def __init__(self, script=()):
        self.script, self.i, self.ar = list(script), 0, []

    def _next(self, n):
        k = self.script[self.i] if self.i < len(self.script) else 0
        self.i += 1
        self.ar.append(n)
        return min(k, n - 1)

    def choice(self, items):
        return items[self._next(len(items))]

    def choices(self, pop, weights=None, k=1):
        return [self.choice(pop)]

    def random(self):
        return self.RV[self._next(len(self.RV))]

    def randint(self, a, b):
        return a + self._next(b - a + 1)

    def randrange(self, a, b=None):
        return self._next(a) if b is None else a + self._next(b - a)

    def shuffle(self, x):
        pass

    def sample(self, pop, k):
        return list(pop)[:k]


def enumerate_pass(fn, make_ctx, cap):
    """Every distinct result of pass fn (breadth first over its choice tree; evenly thinned beyond cap) -> [toks]"""
    from permuter import source as S
    out, queue, runs = [], [[]], 0
    while queue and len(out) < cap and runs < cap * 3 + 8:
        s = queue.pop(0)
        rng = EnumRng(s)
        runs += 1
        try:
            res = fn(make_ctx(rng))
        except (S.ParseError, IndexError, KeyError, ValueError, RecursionError, AttributeError, TypeError):
            res = None
        for i in range(len(s), len(rng.ar)):
            n = rng.ar[i]
            js = range(1, n) if n - 1 <= cap else sorted({1 + (k * (n - 1)) // cap for k in range(cap)})
            for j in js:
                queue.append(s + [0] * (i - len(s)) + [j])
        if res is not None:
            out.append(res)
    return out


# ---------------------------------------------------------------------------------------------- compile
class Cl:
    def __init__(self, prj, work):
        import fscore
        self.prj, self.work, self.env = prj, work, fscore.cl_env()
        self.n, self.lk, self.pch, self.real = 0, threading.Lock(), None, None
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(work)
        self.flags = getattr(subprocess, 'CREATE_NO_WINDOW', 0) | getattr(subprocess, 'BELOW_NORMAL_PRIORITY_CLASS', 0)

    def set_unit(self, real):
        self.real, self.base, self.pch = real, os.path.basename(real), None

    INC_RE = re.compile(r'\A(?:[ \t]*(?:#include[^\n]*|//[^\n]*)?\r?\n)*')

    def setup_pch(self, text):
        m = self.INC_RE.match(text)
        lines = (m.group(0) if m else '').split('\n')
        last = max([i for i, l in enumerate(lines) if l.lstrip().startswith('#include')], default=-1)
        if last < 0:
            return False
        prefix = '\n'.join(lines[:last + 1]) + '\n'
        with self.lk:
            self.n += 1
            d = os.path.join(self.work, 'pch%d' % self.n)
        os.makedirs(d)
        with open(os.path.join(d, 'pch.h'), 'w', newline='') as fh:
            fh.write('\n'.join(l.rstrip('\r') for l in lines[:last + 1] if l.lstrip().startswith('#include')) + '\n')
        with open(os.path.join(d, 'pchgen.cpp'), 'w') as fh:
            fh.write('#include "pch.h"\n')
        pch = os.path.join(d, 'pch.pch')
        cmd = self.prj.compile_cmd(self.real, os.path.join(d, 'pchgen.cpp'), os.path.join(d, 'pchgen.obj'))
        cmd = cmd[:-3] + ['/Ycpch.h', '/Fp' + pch, '/Fo' + os.path.join(d, 'pchgen.obj'), '-c', 'pchgen.cpp']
        try:
            r = subprocess.run(cmd, cwd=d, capture_output=True, text=True, errors='replace', env=self.env, creationflags=self.flags, timeout=300)
        except (OSError, subprocess.TimeoutExpired):
            return False
        if r.returncode != 0 or not os.path.exists(pch):
            return False
        self.pch = (prefix, '#include "pch.h"' + '\n' * prefix.count('\n'), pch)
        return True

    def compile(self, text, nopch=False):
        """-> (obj path or None, scratch dir, error text)"""
        with self.lk:
            self.n += 1
            d = os.path.join(self.work, 'j%d' % self.n)
        os.makedirs(d)
        src, obj = os.path.join(d, self.base), os.path.join(d, 'cand.obj')
        cmd = self.prj.compile_cmd(self.real, src, obj)
        if self.pch and not nopch and text.startswith(self.pch[0]):
            text = self.pch[1] + text[len(self.pch[0]):]
            cmd = cmd[:-2] + ['/Yupch.h', '/Fp' + self.pch[2], '-c', src]
        with open(src, 'w', encoding='latin-1', newline='') as fh:
            fh.write(text)
        try:
            p = subprocess.run(cmd, cwd=d, capture_output=True, text=True, errors='replace', env=self.env, creationflags=self.flags, timeout=300)
        except (OSError, subprocess.TimeoutExpired) as ex:
            return None, d, repr(ex)
        if p.returncode or not os.path.exists(obj):
            errs = [l for l in (p.stdout + p.stderr).splitlines() if ' error ' in l][:2]
            return None, d, '; '.join(errs)
        return obj, d, ''


def cpu_hold(n):
    if os.environ.get('LR2_NOSLOT'):
        import contextlib
        return contextlib.nullcontext()
    import slots
    return slots.hold(cpu=n, cls=os.environ.get('LR2_CPU_CLASS', 'perm'))


# ---------------------------------------------------------------------------------------------- session
class Session:
    """one reccmp database + type table for a whole run"""

    def __init__(self, args):
        import fscore
        from permuter import project as PJ, typeinfo as TI, source as S, passes as P, passes_lm
        self.args = args
        self.bdir = os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build'))
        t0 = time.time()
        self.snap = fscore.snapshot(self.bdir)
        self.prj = PJ.Project(ROOT, self.snap)
        self.sc = fscore.Scoring(self.snap)
        self.ti = TI.TypeInfo([self.prj.src])
        self.ann = S.annotation_index(self.prj.src)
        self.gtypes = passes_lm.global_types([self.prj.src])
        self.cl = Cl(self.prj, os.path.join(ROOT, 'build-fscore', 'lm%d' % os.getpid()))
        self.passes = {p.name: p for p in list(P.PASSES) + list(passes_lm.LM_PASSES)}
        self.hcache = {}
        log('session: snapshot + reccmp database + types in %.0f s; %d passes' % (time.time() - t0, len(self.passes)))

    def close(self):
        shutil.rmtree(self.cl.work, ignore_errors=True)


def make_shell(ses, addr, loc):
    from permuter.search import Search
    from permuter import helpers as H, source as S

    class Shell(Search):
        def __init__(self):                      # pylint: disable=super-init-not-called
            self.project, self.ti, self.addr, self.loc, self.log = ses.prj, ses.ti, addr, loc, lambda m: None
            self.prefix = loc.toks[:loc.body_lo]
            self.suffix = loc.toks[loc.body_hi + 1:]
            self.body0 = [S.clone(t) for t in loc.toks[loc.body_lo:loc.body_hi + 1]]
            self.body_orig = self.body0
            self.rng = random.Random(1)
            self.params = self._params()
            if loc.path not in ses.hcache:
                ses.hcache[loc.path] = H.collect(ses.prj, loc.path, ses.ti.type_names)
            self.ti.helpers = ses.hcache[loc.path]
            self.ti.cur_class = self._class()
            self.ti.cur_members = {}
            self.init_mode = False
    sh = Shell()
    n0 = len(sh.body0)
    sh.maybe_expand_macros()
    sh.macro = sh.body0 is not sh.body_orig or len(sh.body0) != n0
    sh.body_orig = sh.body0
    sh.split_init()
    # signature: return type and parameter types
    toks = loc.toks
    q = loc.sig_lo
    depth = 0
    while q < loc.body_lo and toks[q].text != '(':
        q += 1
    name_lo = q - 1
    while name_lo - 2 >= loc.sig_lo and toks[name_lo - 1].text == '::':
        name_lo -= 2
    if name_lo > loc.sig_lo and toks[name_lo - 1].text == '~':
        name_lo -= 1
    rt = [t.text for t in toks[loc.sig_lo:name_lo] if t.text not in ('static', 'inline', 'virtual', '__cdecl', '__stdcall',
                                                                    '__fastcall', 'extern')]
    sh.ret_type = ''.join((x if x in ('*', '&') else ' ' + x) for x in rt).strip() or None
    sh.param_types = {}
    if q < loc.body_lo:
        seg = []
        for j in range(q, loc.body_lo):
            x = toks[j].text
            if x == '(':
                depth += 1
                if depth == 1:
                    seg = []
                    continue
            elif x == ')':
                depth -= 1
            if (x == ',' and depth == 1) or (x == ')' and depth == 0):
                if len(seg) >= 2 and seg[-1].kind == 'id' and all(s.text not in ('(', '[', '=') for s in seg):
                    sh.param_types[seg[-1].text] = ''.join((s.text if s.text in ('*', '&') else ' ' + s.text) for s in seg[:-1]).strip()
                seg = []
                if depth == 0:
                    break
                continue
            seg.append(toks[j])
    return sh


def firstdiff(addr):
    """-> dict(clusters=[{cls, causal, knock, detail}], save=bool, frame=bool, tie=[lines], text head)"""
    try:
        p = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'firstdiff.py'), '0x%x' % addr, '--json', '--all'],
                           cwd=ROOT, capture_output=True, text=True, errors='replace', timeout=240)
    except (OSError, subprocess.TimeoutExpired):
        return dict(clusters=[], save=False, frame=False, tie=[])
    out = p.stdout
    res = dict(clusters=[], save=False, frame=False, tie=[])
    lines = out.splitlines()
    for ln in reversed(lines):
        if ln.startswith('{') and '"clusters"' in ln:
            try:
                res['clusters'] = json.loads(ln)['clusters']
            except ValueError:
                pass
            break
    m = re.search(r'frame\s+orig (\S+)\s+ours (\S+)', out)
    if m and m.group(1) != m.group(2):
        res['frame'] = True
    m = re.search(r'saved regs orig (.*)\n\s+ours (.*)', out)
    if m and m.group(1).strip() != m.group(2).strip():
        res['save'] = True
    m = re.search(r'rets (\d+), instructions \d+\n\s*ours\s+blocks \d+, calls \d+, jumps \d+, loops \d+, rets (\d+)', out)
    if m and m.group(1) != m.group(2):
        res['save'] = True
    if '== tiepredict' in out:
        blk = out.split('== tiepredict', 1)[1].splitlines()[1:]
        res['tie'] = [l.strip() for l in blk if l.strip() and not l.startswith('{') and '(full:' not in l][:8]
    return res


def plan_families(fd):
    fams = []
    ind = [c for c in fd['clusters'] if not c.get('knock')]
    if fd.get('save'):
        fams.append('SAVE')
    if fd.get('frame'):
        fams.append('STACK')
    for c in ind:
        for f in CLASS_FAM.get(c['cls'], []):
            if f not in fams:
                fams.append(f)
    return fams, [c['cls'] for c in ind]


def pass_order(ses, fams, tie_lines, unsafe):
    names = []
    for f in fams:
        lst = FAMILY[f].split()
        if f == 'TIE' and tie_lines:
            txt = ' '.join(tie_lines)
            ntmp, nsym = txt.count('tmp#'), txt.count('sym#')
            value = ['lm_double', 'hoist_temp', 'hoist_multi', 'float_temp', 'inline_temp', 'unhoist', 'ptr_walk', 'unwalk',
                     'index_form', 'elem_ptr', 'compound_assign', 'fold_helper', 'inline_helper']
            if nsym > ntmp:       # user-symbol ids decide: first-reference order and the number of named locals first
                lst = [x for x in lst if x not in value] + [x for x in lst if x in value]
            else:                 # optimizer temps decide: value-count levers first
                lst = [x for x in lst if x in value] + [x for x in lst if x not in value]
        for n in lst:
            if n not in names and n in ses.passes:
                names.append(n)
    if unsafe:
        names += [n for n, p in ses.passes.items() if not p.preserving and n not in names]
    return names


def all_passes(ses, first):
    """the routed passes first, then every other value-preserving pass (the classes are heuristics; compiles are cheap)"""
    rest = [n for n, p in ses.passes.items() if n not in first and (p.preserving or n in CHECKED)]
    lm = [n for n in rest if n.startswith('lm_')]
    return list(first) + lm + [n for n in rest if n not in lm]


def func_hash(sh):
    return hashlib.sha1((' '.join(t.text for t in sh.prefix[sh.loc.sig_lo:]) + ' ' + ' '.join(t.text for t in sh.body0)).encode('latin-1', 'replace')).hexdigest()[:16]


def chunk(old, new):
    """minimal (old piece, new piece) of two file texts, widened to whole lines and until the old piece is unique"""
    a = 0
    n = min(len(old), len(new))
    while a < n and old[a] == new[a]:
        a += 1
    b = 0
    while b < n - a and old[len(old) - 1 - b] == new[len(new) - 1 - b]:
        b += 1
    lo = old.rfind('\n', 0, a) + 1
    hi_o = old.find('\n', len(old) - b)
    hi_o = len(old) if hi_o < 0 else hi_o + 1
    tail = len(old) - hi_o
    while True:
        o, nw = old[lo:hi_o], new[lo:len(new) - tail]
        if (o and old.count(o) == 1) or lo == 0:
            return o, nw
        lo = old.rfind('\n', 0, max(lo - 1, 0)) + 1


def run_function(ses, addr):
    from permuter import source as S, passes as P, coff, guide as G, valuecheck as VC
    from permuter.search import norm_hash
    from permuter.score import diff_text
    a = ses.args
    t0 = time.time()
    key = '0x%x' % addr
    st = dict(addr=key, version=VERSION, status='ERROR', when=time.strftime('%Y-%m-%d %H:%M'))
    spath = os.path.join(sdir(), key + '.json')

    def done(status, **kw):
        st.update(status=status, secs=round(time.time() - t0, 1), **kw)
        json.dump(st, open(spath, 'w'), indent=1)
        return st
    if addr not in ses.ann:
        return done('NO-SOURCE')
    path, kind = ses.ann[addr]
    unit = os.path.basename(path)
    st.update(unit=unit)
    be = ses.sc.build.get(addr)
    if kind != 'FUNCTION' or not be or be.get('matching') is None:
        return done('NOT-COMPARED')
    st.update(name=be.get('name', ''), build=round(100 * be['matching'], 2))
    try:
        loc = S.find_function(path, addr)
        sh = make_shell(ses, addr, loc)
    except (S.ParseError, IndexError, KeyError, ValueError, RecursionError) as ex:
        return done('UNPARSED', note=repr(ex)[:120])
    st.update(hash=func_hash(sh), macro=bool(sh.macro))
    if not a.fresh and os.path.exists(spath):
        try:
            old = json.load(open(spath))
            if old.get('hash') == st['hash'] and old.get('version') == VERSION and old.get('status') not in ('ERROR',):
                log('%s: cached %s' % (key, old.get('status')))
                return old
        except ValueError:
            pass

    def mkctx(toks, rng):
        ctx = P.Ctx(toks, ses.ti, rng, sh.params, True, a.unsafe)
        ctx.ret_type, ctx.param_types, ctx.gtypes = sh.ret_type, sh.param_types, ses.gtypes
        return ctx
    try:
        mkctx(sh.body0, EnumRng())
    except (S.ParseError, IndexError, KeyError, ValueError, RecursionError) as ex:
        return done('UNPARSED', note=repr(ex)[:120])
    orig_text = open(path, encoding='latin-1', newline='').read()
    base_text = sh.text_of(sh.body0)
    if not sh.macro and base_text != orig_text:
        return done('UNPARSED', note='render round trip differs')
    funcs = [x for x in sorted(set(int(m, 16) for m in re.findall(r'//\s*FUNCTION:\s*LEGORACERS2\s+0x([0-9a-fA-F]+)', orig_text)))]
    cl = ses.cl
    if cl.real != path:
        cl.set_unit(path)
        ses.unit_base = None

    def score(obj_path, all_funcs=False):
        try:
            o = coff.Obj(obj_path)
        except (OSError, ValueError):
            return None, {}
        r = ses.sc.score(addr, unit, obj_path, o)
        others = {}
        if all_funcs:
            for f in funcs:
                if f != addr:
                    x = ses.sc.score(f, unit, obj_path, o)
                    others[f] = x['ratio'] if x else None
        return r, others

    def fine_of(r):
        try:
            cats, fine = G.classify_and_distance(r['result'])
        except Exception:      # pylint: disable=broad-except
            cats, fine = {}, 0.0
        return cats, fine

    # ---- base (no PCH), then the PCH fast path if it reproduces the base for every function of the unit
    obj, d, err = cl.compile(base_text, nopch=True)
    if obj is None:
        return done('ERROR', note='base does not compile: ' + err[:200])
    r0, others0 = score(obj, True)
    shutil.rmtree(d, ignore_errors=True)
    if r0 is None or r0['ratio'] < 0:
        return done('NOT-COMPARED', note='not scorable')
    st.update(base=round(100 * r0['ratio'], 2))
    if not sh.macro and abs(r0['ratio'] - be['matching']) > 0.005:
        return done('BASE-MISMATCH', note='scratch %.2f vs build %.2f' % (100 * r0['ratio'], 100 * be['matching']))
    if r0['ratio'] == 1.0:
        return done('ALREADY')
    if cl.pch is None and not a.no_pch:
        if cl.setup_pch(base_text):
            obj, d, err = cl.compile(base_text)
            ok = False
            if obj:
                r1, others1 = score(obj, True)
                ok = r1 is not None and abs(r1['ratio'] - r0['ratio']) < 1e-9 and others1 == others0
            shutil.rmtree(d, ignore_errors=True)
            if not ok:
                cl.pch = False
    # ---- class and plan
    fd = firstdiff(addr)
    fams, classes = plan_families(fd)
    st.update(classes=classes, families=fams, tie=fd.get('tie', []), clusters=[dict(cls=c['cls'], causal=c.get('causal'), detail=(c.get('detail') or '')[:140])
                                                                              for c in fd['clusters'] if not c.get('knock')][:5])
    cats0, fine0 = fine_of(r0)
    if classes and all(c in REPORT_ONLY for c in classes) and not fd.get('save') and not fd.get('frame'):
        if 'INLINE' in classes:
            st['inline'] = inlprobe(ses, sh, path)
        return done('SKIP-CLASS', best=st['base'])
    if not fams:
        fams = [CAT_FAM[c] for c in sorted(cats0, key=lambda c: -cats0[c]) if c in CAT_FAM][:2] or ['SCHED', 'STRUCT']
        st['families'] = fams
    if 'INLINE' in classes:
        st['inline'] = inlprobe(ses, sh, path)
    seen = {norm_hash(sh.body0)}
    sig0 = hashlib.sha1(diff_text(r0['result']).encode('latin-1', 'replace')).hexdigest()
    base = dict(toks=sh.body0, ratio=r0['ratio'], fine=fine0, sig=sig0, lineage=[], cats=cats0)
    best = base
    pool, expanded = [], {sig0}
    parents = [base]
    nvar = ncomp = nfail = nreject = 0
    stats = {}
    stale = 0
    win = None
    for rnd in range(1, a.rounds + 1):
        if time.time() - t0 > a.time:
            break
        cands = []
        per_parent = max(20, a.cap // len(parents))
        for par in parents:
            pf = list(fams)
            for c in sorted(par['cats'], key=lambda c: -par['cats'][c]):
                f = CAT_FAM.get(c)
                if f and f not in pf and rnd > 1:
                    pf.append(f)
            names = pass_order(ses, pf, fd.get('tie'), a.unsafe)
            if not a.routed_only:
                names = all_passes(ses, names)
            per_pass = max(4, (per_parent * 2) // max(len(names), 1))
            got = []
            for n in names:
                p = ses.passes[n]
                if not p.preserving and not a.unsafe and n not in CHECKED:
                    continue
                vs = enumerate_pass(p.fn, lambda rng, tk=par['toks']: mkctx(tk, rng), per_pass)
                k = 0
                for v in vs:
                    if not VC.guard(n, par['toks'], v):          # lm3: value-changing variants are never emitted
                        nreject += 1
                        continue
                    h = norm_hash(v)
                    if h in seen:
                        continue
                    seen.add(h)
                    got.append((v, n))
                    k += 1
                stats.setdefault(n, [0, 0, 0])[0] += k
            # round-robin over the passes up to the per-parent cap
            by = {}
            for v, n in got:
                by.setdefault(n, []).append(v)
            order = []
            while by and len(order) < per_parent:
                for n in list(by):
                    order.append((by[n].pop(0), n))
                    if not by[n]:
                        del by[n]
            for v, n in order[:per_parent]:
                cands.append((v, n, par))
        if not cands:
            break
        nvar += len(cands)
        results = []
        with cpu_hold(min(a.jobs, len(cands))):
            with ThreadPoolExecutor(a.jobs) as ex:
                futs = {ex.submit(cl.compile, sh.text_of(v)): (v, n, par) for v, n, par in cands}
                for f in as_completed(futs):
                    v, n, par = futs[f]
                    obj, d, err = f.result()
                    if obj is None:
                        nfail += 1
                        stats[n][2] += 1
                        shutil.rmtree(d, ignore_errors=True)
                        continue
                    r, _ = score(obj)
                    shutil.rmtree(d, ignore_errors=True)
                    ncomp += 1
                    if r is None or r['ratio'] < 0:
                        continue
                    cats, fine = fine_of(r)
                    sig = hashlib.sha1(diff_text(r['result']).encode('latin-1', 'replace')).hexdigest() if r['ratio'] < 1.0 else 'PERFECT'
                    results.append(dict(toks=v, ratio=r['ratio'], fine=fine, sig=sig, lineage=par['lineage'] + [n], cats=cats, psig=par['sig']))
        results.sort(key=lambda c: (-c['ratio'], c['fine']))
        changed = [c for c in results if c['sig'] != c['psig']]
        for c in changed:
            if c['ratio'] > base['ratio'] + 1e-9:
                stats[c['lineage'][-1]][1] += 1
        log('%s round %d: %d variants, %d compiled, %d changed code, best %.2f%% (was %.2f%%)' % (
            key, rnd, len(cands), len(results), len(changed), 100 * (results[0]['ratio'] if results else 0), 100 * best['ratio']))
        # perfect candidates: confirm without PCH + neighbours
        for c in [c for c in results if c['ratio'] == 1.0][:4]:
            obj, d, err = cl.compile(sh.text_of(c['toks']), nopch=True)
            if obj is None:
                continue
            r, others = score(obj, True)
            shutil.rmtree(d, ignore_errors=True)
            drops = ['0x%x %.2f>%.2f' % (f, 100 * others0[f], 100 * (others[f] or 0)) for f in others0
                     if others0[f] is not None and (others.get(f) is None or others[f] < others0[f] - 1e-9)]
            if r and r['ratio'] == 1.0 and not drops:
                win = c
                break
            c['drops'] = drops
            c['ratio'] = r['ratio'] if r else 0.0
            if drops:
                st['neighbour_drops'] = drops[:6]
        if win:
            best = win
            break
        improved = False
        for c in changed:
            if (c['ratio'], -c['fine']) > (best['ratio'], -best['fine']) and not c.get('drops'):
                improved = improved or c['ratio'] > best['ratio'] + 1e-9
                best = c
        stale = 0 if improved else stale + 1
        if stale >= 2:
            break
        pool += [c for c in changed if c['sig'] not in expanded]
        pool.sort(key=lambda c: (-c['ratio'], c['fine']))
        parents = []
        for c in pool:
            if c['sig'] in expanded or c['ratio'] < best['ratio'] - a.slack:
                continue
            expanded.add(c['sig'])
            parents.append(c)
            if len(parents) >= a.beam:
                break
        pool = [c for c in pool if c['sig'] not in expanded]
        if not parents:
            break
    st.update(variants=nvar, compiled=ncomp, compile_failed=nfail, value_rejected=nreject, best=round(100 * best['ratio'], 2), lineage=best['lineage'],
              pass_stats={n: v for n, v in stats.items() if v[0]}, pch=bool(cl.pch))
    if best is not base:
        new_text = sh.text_of(best['toks'])
        o, nw = chunk(base_text, new_text)
        st.update(old=o, new=nw)
        diff = ''.join(difflib.unified_diff(base_text.splitlines(True), new_text.splitlines(True), 'a/src/' + unit, 'b/src/' + unit, n=3))
        open(os.path.join(sdir(), key + '.diff'), 'w', encoding='latin-1', newline='').write(diff)
        st['unsafe'] = sorted({n for n in best['lineage'] if not ses.passes[n].preserving and n not in CHECKED})
    if win is not None:
        if sh.macro or st.get('unsafe'):
            return done('WIN-REVIEW', note='macro-expanded body' if sh.macro else 'unsafe passes: not auto-applied')
        return done('WIN')
    return done('IMPROVED' if best['ratio'] > base['ratio'] + 1e-9 else 'NOGAIN')


def inlprobe(ses, sh, path):
    """INLINE class: report the caller's remaining inline budget at the top of the function (tools/inlprobe.py)"""
    from permuter import source as S
    d = os.path.join(ses.cl.work, 'inl')
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    body = list(sh.body0)
    mark = S.new_toks('INLPROBE;')
    mark[0].ws = '\n\t'
    text = sh.text_of(body[:1] + mark + body[1:])
    open(os.path.join(d, os.path.basename(path)), 'w', encoding='latin-1', newline='').write(text)
    try:
        p = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'inlprobe.py'), os.path.basename(path), '--mode', 'budget', '--src', d],
                           cwd=ROOT, capture_output=True, text=True, errors='replace', timeout=300)
        return [l for l in p.stdout.splitlines() if l.strip()][-3:]
    except (OSError, subprocess.TimeoutExpired) as ex:
        return [repr(ex)]


# ---------------------------------------------------------------------------------------------- review file
def review_entry(st):
    key = st['addr']
    head = '## %s %s (%s) %s: %.2f -> %.2f  class %s' % (key, st.get('name', ''), st.get('unit', ''), st['status'], st.get('base', 0),
                                                         st.get('best', st.get('base', 0)), ', '.join(st.get('classes') or ['?']))
    out = [head]
    for c in st.get('clusters', [])[:3]:
        out.append('- %s [%s] %s' % (c['cls'], c.get('causal') or '', c.get('detail') or ''))
    if st.get('lineage'):
        out.append('- best variant: %s (diff: notes/lastmile/%s.diff)%s' % (' + '.join(st['lineage']), key,
                                                                          ' UNSAFE passes ' + ','.join(st['unsafe']) if st.get('unsafe') else ''))
    out.append('- tried %d variants (%d compiled) of families %s in %s s' % (st.get('variants', 0), st.get('compiled', 0),
                                                                           '/'.join(st.get('families') or []), st.get('secs')))
    for l in (st.get('tie') or [])[:4]:
        out.append('  - tie: ' + l[:170])
    for l in st.get('inline') or []:
        out.append('  - inlprobe: ' + l[:170])
    if st.get('neighbour_drops'):
        out.append('- a 100%% variant lowered neighbours: %s' % ', '.join(st['neighbour_drops']))
    if st.get('note'):
        out.append('- note: ' + st['note'])
    return '\n'.join(out) + '\n'


def append_review(st):
    nd = os.path.join(shared(), 'notes')
    if st['status'] in ('WIN', 'ALREADY', 'NO-SOURCE', 'NOT-COMPARED') or not os.path.isdir(nd):
        return
    rp = os.path.join(nd, 'lastmile_review.md')
    if not os.path.exists(rp):
        open(rp, 'w').write('# lastmile review list (tools/lastmile.py; newest entries at the end)\n'
                            'Functions the automatic last-mile search did not finish: class of the first divergences, best variant, score.\n'
                            'A worker picking one up: read the diff file named in the entry, then tools/firstdiff.py 0xADDR.\n\n')
    if st.get('lineage') and st['status'] in ('IMPROVED', 'WIN-REVIEW'):
        os.makedirs(os.path.join(nd, 'lastmile'), exist_ok=True)
        src = os.path.join(sdir(), st['addr'] + '.diff')
        if os.path.exists(src):
            shutil.copy2(src, os.path.join(nd, 'lastmile', st['addr'] + '.diff'))
    with open(rp, 'a', encoding='utf-8') as fh:
        fh.write(review_entry(st) + '\n')


# ---------------------------------------------------------------------------------------------- targets
def active_claims():
    p = os.path.join(shared(), 'notes', 'big_claims.md')
    last = {}
    try:
        for ln in open(p, errors='replace'):
            for m in re.finditer(r'0x[0-9a-fA-F]{6}', ln.split('(')[0]):
                last[int(m.group(0), 16)] = ln
    except OSError:
        return set()
    return {a for a, ln in last.items() if not re.search(r'\b(done|released|free|looked|tried|pilot|now)\b', ln)}


def band_targets(ses, lo, hi=100.0):
    tm = {}
    try:
        for e in json.load(open(os.path.join(shared(), 'notes', 'progress', 'treemap.json'))):
            if e.get('score') is not None:
                tm[int(e['addr'], 16)] = e
    except (OSError, ValueError):
        pass
    claims = active_claims()
    out = []
    for ad, e in ses.sc.build.items():
        m = e.get('matching')
        if m is None or not e.get('recomp') or not (lo / 100.0 <= m < min(hi / 100.0, 1.0)) or ad not in ses.ann:
            continue
        if ses.ann[ad][1] != 'FUNCTION' or ad in claims:
            continue
        if tm and ad not in tm:
            continue
        out.append((1 if e.get('effective') else 0, tm.get(ad, {}).get('size', 0), ad))
    out.sort()
    return [ad for _, _, ad in out], len(claims)


def cmd_run(a):
    ses = Session(a)
    if a.band is not None:
        addrs, nclaim = band_targets(ses, a.band, a.max)
        log('band %.0f-%.2f%%: %d functions (%d addresses skipped as claimed in big_claims.md)' % (a.band, a.max, len(addrs), nclaim))
    else:
        addrs = [int(x, 16) for x in a.addr]
        if a.list:
            addrs += [int(l.split()[0], 16) for l in open(a.list) if l.strip() and not l.startswith('#')]
    if a.limit:
        addrs = addrs[:a.limit]
    tally = {}
    t0 = time.time()
    try:
        for i, ad in enumerate(addrs):
            if a.total_time and time.time() - t0 > a.total_time:
                log('total time budget reached after %d of %d functions; rerun the same command to continue' % (i, len(addrs)))
                break
            try:
                st = run_function(ses, ad)
            except Exception as ex:        # pylint: disable=broad-except
                import traceback
                traceback.print_exc()
                st = dict(addr='0x%x' % ad, status='ERROR', note=repr(ex)[:200])
            fresh = st.get('secs') is not None and st.get('when', '') >= time.strftime('%Y-%m-%d %H:%M', time.localtime(t0))
            tally[st['status']] = tally.get(st['status'], 0) + 1
            log('[%d/%d] %s %-13s %s -> %s  %s  %s s  %s' % (i + 1, len(addrs), st['addr'], st['status'], st.get('base'), st.get('best'),
                                                         ','.join(st.get('classes') or []), st.get('secs'), '+'.join(st.get('lineage') or [])))
            if fresh and not a.no_review:
                append_review(st)
    finally:
        ses.close()
    log('done: %s in %.0f s' % (', '.join('%s %d' % kv for kv in sorted(tally.items())), time.time() - t0))
    return 0


def states():
    out = []
    for fn in sorted(os.listdir(sdir())):
        if re.match(r'^0x[0-9a-f]+\.json$', fn):
            try:
                out.append(json.load(open(os.path.join(sdir(), fn))))
            except ValueError:
                pass
    return out


def cmd_status(a):
    tally = {}
    moved = []
    for st in states():
        tally[st['status']] = tally.get(st['status'], 0) + 1
        if (st.get('best') or 0) > (st.get('base') or 0) + 1e-9:
            moved.append(st)
        if a.site_moving:
            continue
        if a.all or st['status'] in ('WIN', 'WIN-REVIEW', 'IMPROVED', 'APPLIED', 'REJECTED'):
            print('%s %-11s %6s -> %6s %5ss %-22s %s %s' % (st['addr'], st['status'], st.get('base'), st.get('best'), st.get('secs'),
                                                        st.get('unit', ''), ','.join(st.get('classes') or []), '+'.join(st.get('lineage') or [])))
    if a.site_moving:
        # The mining view: a variant that moved the target site (best > base) even when it was
        # rejected or only partially improved - the source edit may still be worth repairing.
        moved.sort(key=lambda st: -(st['best'] - st['base']))
        for st in moved:
            drops = st.get('neighbour_drops') or []
            has_diff = os.path.exists(os.path.join(sdir(), st['addr'] + '.diff'))
            print('%s %-11s %6.2f -> %6.2f (+%.2f) %-22s %-28s%s%s%s' % (
                st['addr'], st['status'], st.get('base') or 0, st.get('best') or 0, st['best'] - st['base'],
                st.get('unit', ''), '+'.join(st.get('lineage') or []),
                '  drops: ' + ', '.join(drops[:4]) if drops else '',
                '  diff' if has_diff else '', '  ' + st['note'][:80] if st.get('note') else ''))
        print('%d site-moving states (best > base)' % len(moved))
    secs = [st['secs'] for st in states() if st.get('variants')]
    print(', '.join('%s %d' % kv for kv in sorted(tally.items())))
    if secs:
        print('searched %d functions, mean %.0f s, median %.0f s per function' % (len(secs), sum(secs) / len(secs), sorted(secs)[len(secs) // 2]))
    return 0


# ---------------------------------------------------------------------------------------------- apply
def bash():
    from permuter.main import bash as b
    return b()


def sh_run(cmd, logf, timeout=5400):
    with open(logf, 'a') as fh:
        fh.write('$ %s\n' % cmd)
        fh.flush()
        return subprocess.run([bash(), '-c', 'source tools/env.sh >/dev/null 2>&1; ' + cmd], cwd=ROOT, stdout=fh, stderr=subprocess.STDOUT,
                              timeout=timeout).returncode


def reccmp_map(path):
    return {e['address']: e.get('matching') for e in json.load(open(path))['data'] if e.get('type', 1) == 1 and e.get('matching') is not None}


def equiv(addrs, tag, logf):
    if not addrs:
        return {}
    out = os.path.join(sdir(), 'equiv_%s.json' % tag)
    if os.path.exists(out):
        os.remove(out)
    sh_run('timeout 1800 python tools/equiv.py --build build --json build/lastmile/equiv_%s.json %s' % (tag, ' '.join(addrs)), logf, 2000)
    try:
        return {r['address']: (r.get('verdict'), r.get('description') or r.get('reason') or '') for r in json.load(open(out)).get('results', [])}
    except (OSError, ValueError):
        return {}


def cmd_apply(a):
    logf = os.path.join(sdir(), 'apply.log')
    wins = [st for st in states() if st['status'] == 'WIN' and (not a.addr or st['addr'] in a.addr)]
    if not wins:
        print('nothing to apply (no WIN state)')
        return 0
    dirty = subprocess.run(['git', '-C', ROOT, 'status', '--porcelain', '--', 'src'], capture_output=True, text=True).stdout
    dirty = [l for l in dirty.splitlines() if 'stubs_auto.cpp' not in l]
    if dirty:
        print('src/ has uncommitted changes; commit or restore them first:\n' + '\n'.join(dirty[:10]))
        return 1
    base_json = os.path.join(sdir(), 'apply_base_reccmp.json')
    shutil.copy2(os.path.join(builddir.default(), 'reccmp.json'), base_json)
    before = reccmp_map(base_json)
    eq0 = equiv([w['addr'] for w in wins], 'before', logf)

    def edit(st, undo=False):
        p = lr2paths.srcfile(st['unit'])
        text = open(p, encoding='latin-1', newline='').read()
        crlf = text.count('\r\n') > text.count('\n') // 2
        new = st['new']
        if crlf:
            new = re.sub(r'(?<!\r)\n', '\r\n', new)
        old = st['old']
        src, dst = (new, old) if undo else (old, new)
        if text.count(src) != 1:
            return False
        open(p, 'w', encoding='latin-1', newline='').write(text.replace(src, dst))
        return True
    applied = []
    for st in wins:
        if edit(st):
            applied.append(st)
        else:
            print('%s: edit does not apply to src/%s (source moved) - rerun lastmile on it' % (st['addr'], st['unit']))
    rejected = {}
    for attempt in range(4):
        if not applied:
            break
        if sh_run('timeout 5400 tools/cmp.sh > build/lastmile/cmp.log 2>&1', logf) != 0:
            print('BUILD FAILED (build/lastmile/cmp.log); reverting everything')
            for st in applied:
                edit(st, undo=True)
            applied = []
            sh_run('timeout 5400 tools/cmp.sh > build/lastmile/cmp.log 2>&1', logf)
            return 1
        after = reccmp_map(os.path.join(builddir.default(), 'reccmp.json'))
        drops = {k for k, v in before.items() if after.get(k, 0) < v - 1e-9}
        bad = []
        for st in applied:
            if after.get(st['addr'], 0) < 1.0:
                bad.append((st, 'not 100%% in the full build (%.2f)' % (100 * after.get(st['addr'], 0))))
        if drops and not bad:
            # attribute drops to the units they are in; any other drop rejects the whole batch
            ann = {}
            from permuter import source as S
            for ad, (p, _k) in S.annotation_index(os.path.join(ROOT, 'src')).items():
                ann['0x%x' % ad] = os.path.basename(p)
            units = {ann.get(k) for k in drops}
            hit = [st for st in applied if st['unit'] in units]
            bad = [(st, 'a function of the unit dropped: %s' % ', '.join(sorted(k for k in drops if ann.get(k) == st['unit'])[:4])) for st in (hit or applied)]
        if not bad:
            eq1 = equiv([st['addr'] for st in applied], 'after', logf)
            for st in applied:
                v1, d1 = eq1.get(st['addr'], ('?', ''))
                v0, d0 = eq0.get(st['addr'], ('?', ''))
                st['equiv'] = v1
                st['equiv_before'] = v0
                need_strict = any(n in CHECKED for n in st.get('lineage', []))
                if v1 == 'EQUIVALENT' or (not need_strict and v1 == v0 and d1 == d0 and v1 != '?'):
                    continue
                bad.append((st, 'equiv %s (before %s): %s' % (v1, v0, d1[:120])))
        if not bad:
            break
        for st, why in bad:
            edit(st, undo=True)
            applied.remove(st)
            rejected[st['addr']] = why
            print('REJECTED %s: %s' % (st['addr'], why))
    else:
        print('gave up after 4 rounds; reverting the rest')
        for st in applied:
            edit(st, undo=True)
        applied = []
        sh_run('timeout 5400 tools/cmp.sh > build/lastmile/cmp.log 2>&1', logf)
    for st in wins:
        if st['addr'] in rejected:
            st.update(status='REJECTED', note=rejected[st['addr']])
            append_review(st)
        elif st in applied:
            st['status'] = 'APPLIED'
        json.dump(st, open(os.path.join(sdir(), st['addr'] + '.json'), 'w'), indent=1)
    after = reccmp_map(os.path.join(builddir.default(), 'reccmp.json'))
    n0, n1 = sum(1 for v in before.values() if v == 1.0), sum(1 for v in after.values() if v == 1.0)
    print('applied %d, rejected %d; functions at 100%%: %d -> %d' % (len(applied), len(rejected), n0, n1))
    for st in applied:
        print('  %s %-24s %.2f -> 100  equiv %s (before %s)  %s' % (st['addr'], st['unit'], st['base'], st.get('equiv'), st.get('equiv_before'), '+'.join(st['lineage'])))
    if applied and a.commit:
        files = sorted({lr2paths.srcrel(st['unit']) for st in applied})
        msg = 'lastmile: %d near-misses to 100%% (%s)\n\n%s\n' % (len(applied), ', '.join(st['addr'] for st in applied),
                                                              '\n'.join('%s %s: %s' % (st['addr'], st['unit'], ' + '.join(st['lineage'])) for st in applied))
        if a.trailer_file:
            msg += '\n' + open(a.trailer_file).read()
        mf = os.path.join(sdir(), 'commit_msg.txt')
        open(mf, 'w').write(msg)
        subprocess.run(['git', '-C', ROOT, 'add'] + files, check=True)
        subprocess.run(['git', '-C', ROOT, 'commit', '-q', '-F', mf], check=True)
        print('committed: ' + subprocess.run(['git', '-C', ROOT, 'log', '--oneline', '-1'], capture_output=True, text=True).stdout.strip())
        if a.submit:
            rc = sh_run('timeout 3000 tools/precheck.sh --quick > build/lastmile/precheck.log 2>&1', logf)
            tail = open(os.path.join(sdir(), 'precheck.log'), errors='replace').read().splitlines()[-6:]
            print('precheck --quick exit %d\n  %s' % (rc, '\n  '.join(tail)))
            if rc == 0:
                cur = subprocess.run(['git', '-C', ROOT, 'rev-parse', '--abbrev-ref', 'HEAD'], capture_output=True, text=True).stdout.strip()
                if cur != a.submit:   # `branch -f` refuses the checked-out branch (it already is HEAD)
                    subprocess.run(['git', '-C', ROOT, 'branch', '-f', a.submit, 'HEAD'], check=True)
                note = 'lastmile batch: %d functions to 100%% (%s); precheck --quick PASS, equiv checked' % (len(applied), ' '.join(st['addr'] for st in applied))
                sh_run('tools/queue.sh submit %s --note "%s" > build/lastmile/queue.log 2>&1' % (a.submit, note), logf)
                print(open(os.path.join(sdir(), 'queue.log'), errors='replace').read().strip())
    return 0


# ---------------------------------------------------------------------------------------------- selftest
def _numeval(expr, seed):
    """numeric value of a pure arithmetic C expression (None when not translatable); calls are opaque functions"""
    e = re.sub(r'\((float|int|double)\)', '', expr).replace('->', '__').replace('.', '__')
    rnd = random.Random(seed)
    env = {}
    for nm in sorted(set(re.findall(r'[A-Za-z_]\w*', e))):
        env[nm] = rnd.randint(2, 97)
    for nm in re.findall(r'([A-Za-z_]\w*)\s*\(', e):
        env[nm] = (lambda k: (lambda *a: (sum((i + 3) * v * v for i, v in enumerate(a)) * 7 + k) % 100003))(len(nm))
    if re.search(r'\[|\]|\+\+|--', e):
        return None
    try:
        return eval(e, {'__builtins__': {}}, env)
    except Exception:                      # pylint: disable=broad-except
        return None


def selftest_values(mk, passes_lm, S, P):
    """every preserving pass over passes_lm.VAL_CASES: no variant may change the value; the guard must also reject
    known wrong rewrites. Returns the number of violations."""
    from permuter import valuecheck as VC
    bad = 0
    wrong = [("(z*z + y*y) + x*x", "(y + z*z*y) + x*x"), ("a*b + c*d", "(a*b + c)*d"), ("a - b", "b - a"),
             ("a*(b + c)", "a*b + c"), ("-a*b", "a*b"), ("f(a, b)", "f(b, a)")]
    for o, n in wrong:
        ok, why = VC.value_ok(S.tokenize('{ x = %s; }' % o)[0], S.tokenize('{ x = %s; }' % n)[0])
        if ok:
            bad += 1
            print('GUARD ACCEPTED A WRONG REWRITE: %s -> %s' % (o, n))
    nv = 0
    for src in passes_lm.VAL_CASES:
        toks, _ = S.tokenize(src)
        m0 = re.match(r'^\{ x = (.*); \}$', src)
        for p in list(P.PASSES) + list(passes_lm.LM_PASSES):
            if not p.preserving and p.name not in CHECKED:
                continue
            for v in enumerate_pass(p.fn, lambda rng: mk(toks, rng, {}, 'int', {}), 40):
                nv += 1
                text = S.render(v)
                ok, why = VC.value_ok(toks, v)
                if not ok and p.name not in VC.EXEMPT:
                    bad += 1
                    print('VALUE CHANGED by %s: %s' % (p.name, why))
                m1 = re.match(r'^\{ x = (.*); \}$', text.strip())
                if m0 and m1:
                    a0 = [_numeval(m0.group(1), s) for s in range(4)]
                    a1 = [_numeval(m1.group(1), s) for s in range(4)]
                    if None not in a0 and a0 != a1:
                        bad += 1
                        print('NUMERIC MISMATCH by %s: %s -> %s' % (p.name, m0.group(1), m1.group(1)))
    print('value cases: %d inputs, %d variants checked, violations %d' % (len(passes_lm.VAL_CASES), nv, bad))
    return bad


def cmd_selftest(a):
    from permuter import source as S, passes as P, passes_lm, typeinfo as TI
    ti = TI.TypeInfo([os.path.join(ROOT, 'src')])
    ti.helpers = None
    ti.cur_class, ti.cur_members = None, {}
    gt = dict(passes_lm.global_types([os.path.join(ROOT, 'src')]))
    gt['g_lmtest'] = 'cTest*'

    def mk(toks, rng, params=None, rt='int', pt=None):
        ctx = P.Ctx(toks, ti, rng, params or {}, True, False)
        ctx.ret_type, ctx.param_types, ctx.gtypes = rt, pt or {}, gt
        return ctx
    bad = 0
    for name, body, why in passes_lm.NEG:
        toks, _ = S.tokenize(body)
        fn = [p for p in passes_lm.LM_PASSES if p.name == name][0].fn
        vs = enumerate_pass(fn, lambda rng: mk(toks, rng, {'p_x': 'int', 'i': 'int', 'n': 'int'}, 'int', {'p_x': 'int'}), 20)
        if vs:
            bad += 1
            print('NEGATIVE CASE VIOLATED %s (%s): %s' % (name, why, S.render(vs[0])))
    print('negative cases: %d, violations %d' % (len(passes_lm.NEG), bad))
    bad += selftest_values(mk, passes_lm, S, P)
    ann = S.annotation_index(os.path.join(ROOT, 'src'))
    addrs = sorted(a_ for a_, (p, k) in ann.items() if k == 'FUNCTION')
    random.Random(5).shuffle(addrs)
    stats = {p.name: [0, 0, 0] for p in passes_lm.LM_PASSES}
    nf = 0
    for ad in addrs[:a.limit]:
        try:
            loc = S.find_function(ann[ad][0], ad)
            body = [S.clone(t) for t in loc.toks[loc.body_lo:loc.body_hi + 1]]
            mk(body, EnumRng())
        except (S.ParseError, IndexError, KeyError, ValueError, RecursionError):
            continue
        nf += 1
        for p in passes_lm.LM_PASSES:
            vs = enumerate_pass(p.fn, lambda rng: mk(body, rng, {}, 'int', {}), 6)
            stats[p.name][0] += len(vs)
            stats[p.name][1] += 1 if vs else 0
            for v in vs:
                try:
                    mk(v, EnumRng())
                except (S.ParseError, IndexError, KeyError, ValueError, RecursionError):
                    stats[p.name][2] += 1
                    bad += 1
    print('%d functions parsed' % nf)
    for n, (v, f, e) in stats.items():
        print('  %-16s %5d variants in %4d functions, %d do not reparse' % (n, v, f, e))
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    r = sub.add_parser('run')
    r.add_argument('addr', nargs='*')
    r.add_argument('--list')
    r.add_argument('--band', type=float)
    r.add_argument('--max', type=float, default=100.0)
    r.add_argument('--limit', type=int, default=0)
    r.add_argument('--jobs', type=int, default=8)
    r.add_argument('--rounds', type=int, default=3)
    r.add_argument('--beam', type=int, default=3)
    r.add_argument('--cap', type=int, default=300, help='variants per round')
    r.add_argument('--slack', type=float, default=0.01, help='how far below the best a beam parent may score (ratio)')
    r.add_argument('--time', type=float, default=240, help='seconds per function (checked between rounds)')
    r.add_argument('--total-time', type=float, default=0, help='stop starting new functions after this many seconds')
    r.add_argument('--unsafe', action='store_true')
    r.add_argument('--routed-only', action='store_true', help='only the passes of the diff classes (default: those first, then the rest)')
    r.add_argument('--fresh', action='store_true')
    r.add_argument('--no-pch', action='store_true')
    r.add_argument('--no-review', action='store_true')
    s = sub.add_parser('status')
    s.add_argument('--all', action='store_true')
    s.add_argument('--site-moving', action='store_true', help='only functions whose best variant moved the target site (best > base), with drops / diff / note')
    p = sub.add_parser('apply')
    p.add_argument('addr', nargs='*')
    p.add_argument('--commit', action='store_true')
    p.add_argument('--trailer-file')
    p.add_argument('--submit', metavar='BRANCH')
    t = sub.add_parser('selftest')
    t.add_argument('--limit', type=int, default=300)
    a = ap.parse_args()
    return dict(run=cmd_run, status=cmd_status, apply=cmd_apply, selftest=cmd_selftest)[a.cmd](a)


if __name__ == '__main__':
    sys.exit(main())
