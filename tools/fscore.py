#!/usr/bin/env python
"""fscore.py - score single functions from a scratch compile, exactly as the full build would (perfB).

  python tools/fscore.py 0xADDR [0xADDR ...] [--src FILE] [--variant SPEC.py [NAME ...]] [--header FILE ...]
                         [--diff] [--others] [--jobs N] [--unit x.cpp] [--build DIR] [--fresh-snapshot]
  python tools/fscore.py --validate [UNIT.cpp ...] [--sample N]     (accuracy check against the build's reccmp.json)

What it does:
  * compiles the function's unit with the build's OWN command line (CMake's build.make + flags.make of the build dir:
    /O2, include order, defines; the INCLUDE of tools/env.sh), in a private scratch directory;
  * "links" the function in place at the full build's address (permuter scorer: relocations resolved through the
    build's .map, own jump tables section-relative, the size from the object's CodeView proc record = the PDB size
    reccmp uses) and scores it with reccmp's own FunctionComparator (orig sizes from tools/orig_sizes.csv as in
    reccmp-project.yml) -> the same number `tools/cmp.sh` / reccmp.json would show;
  * never touches the shared build dir: the exe/pdb/map/objects it needs are snapshotted into <worktree>/build-fscore/
    (refreshed when the build's exe changes; a cmp.sh run during scoring cannot break it).
Inputs:
  --src FILE        score this file instead of src/<unit> (e.g. a copy you are editing; same file name not needed)
  --header FILE     use FILE instead of src/<basename FILE> (repeatable). The whole src/ is mirrored (hard links), so
                    a replaced header is seen by every include path, also from other headers.
  --variant SPEC.py tryv-compatible spec: VARIANTS = {name: [(old, new[, count]), ...]} text replacements on the unit;
                    an entry ('x.h', old, new) edits header src/x.h; optional CHAIN = [names applied to every variant]
                    and COMBOS = [(name, name), ...]. NAMEs after the spec select variants. Variants compile in parallel
                    (--jobs, default 4) inside the machine-wide CPU budget (tools/slots.py, class build).
  --diff            print the instruction diff (orig '-', ours '+') for each scored function
  --others          also report the unit's other functions whose score changed versus the base compile
Output: one line per variant and address: `name 0xaddr score% (base x%, build y%)`; `PERFECT` at 100%.
Needs a successful tools/cmp.sh in the build dir first (LR2_BUILD / --build select another one).
"""
import argparse
import os
import re
import runpy
import shutil
import subprocess
import sys
import threading
import time
import glob
import lr2paths
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
ANN = re.compile(r'//\s*(?:FUNCTION|STUB):\s*LEGORACERS2\s+0x([0-9a-fA-F]+)')
SNAP_FILES = ('LEGORacers2.exe', 'LEGORacers2.pdb', 'LEGORacers2.map', 'reccmp.json')


def ensure_pairing_hook():
    """The build's reccmp.json comes from a reccmp run with tools/pysite's staticpairs hook (tools/env.sh puts it on
    PYTHONPATH). Without it the scorer's own reccmp database pairs fewer function-local statics and the self-check
    refuses units that have them (worldrain, movierenderer, ...; fs2). Install it here when the caller forgot env.sh."""
    import importlib.util
    if any(type(f).__name__ == '_Finder' for f in sys.meta_path):
        return
    p = os.path.join(ROOT, 'tools', 'pysite', 'sitecustomize.py')
    if os.path.exists(p) and not os.environ.get('LR2_NOSTATICPAIRS'):
        spec = importlib.util.spec_from_file_location('lr2_pysite_hook', p)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)


ensure_pairing_hook()


def shared():
    return os.environ.get('LR2_SHARED') or os.path.join(os.path.dirname(os.path.dirname(ROOT)), 'lr2')


def warn_stale(bdir, unit, src_override):
    """Scores are relative to the build's link (callee / data addresses come from its map): sources of OTHER files
    newer than the build make them drift. The unit itself (or --src) may differ - that is the point."""
    try:
        t = os.path.getmtime(os.path.join(bdir, 'LEGORacers2.exe'))
    except OSError:
        return
    srcdir = os.path.join(ROOT, 'src')
    newer = [n for n in lr2paths.src_names(srcdir=srcdir) if n != unit and os.path.getmtime(lr2paths.srcfile(n, srcdir)) > t]
    if newer:
        print('fscore: WARNING %d file(s) in src/ are newer than the build (%s%s): scores can differ from a fresh '
              'build; run tools/cmp.sh first' % (len(newer), ', '.join(newer[:4]), ' ...' if len(newer) > 4 else ''),
              file=sys.stderr)


def cl_env():
    sh = shared()
    vc = os.path.join(sh, 'tools', os.environ.get('LR2_MSVC', 'msvc600-sp5'))
    if not os.path.isdir(vc):
        vc = os.path.join(sh, 'tools', 'msvc600')
    env = dict(os.environ)
    env['INCLUDE'] = os.path.join(vc, 'VC98', 'Include')     # exactly tools/env.sh
    env['LIB'] = os.path.join(vc, 'VC98', 'Lib')
    env['PATH'] = os.pathsep.join([os.path.join(vc, 'VC98', 'Bin'), os.path.join(vc, 'VC', 'Common', 'MSDev98', 'Bin'),
                                   env.get('PATH', '')])
    return env


# ---------------------------------------------------------------- snapshot of the build
def snapshot(bdir, fresh=False):
    """Private copy of what scoring reads from the build dir; -> snapshot dir. Consistent: retried if the build
    relinks while copying."""
    exe = os.path.join(bdir, 'LEGORacers2.exe')
    if not os.path.exists(exe) or not os.path.exists(os.path.join(bdir, 'reccmp-build.yml')):
        sys.exit('fscore: no build in %s; run tools/cmp.sh first' % bdir)
    base = os.path.join(ROOT, 'build-fscore')
    os.makedirs(base, exist_ok=True)

    def sig():      # reccmp.json included: a snapshot taken between link and reccmp froze a stale one (deep3)
        return '|'.join('%s:%d:%d' % (f, os.path.getsize(os.path.join(bdir, f)), int(os.path.getmtime(os.path.join(bdir, f))))
                        for f in SNAP_FILES if os.path.exists(os.path.join(bdir, f))) + \
            ('|src:%d' % int(os.path.getmtime(os.path.join(bdir, 'srcsnap'))) if os.path.isdir(os.path.join(bdir, 'srcsnap')) else '')
    # One snapshot directory per build signature (snap-<hash>), made under a lock: a concurrent fscore / c2replay
    # run never sees a snapshot being replaced under it (the old single 'snap' dir gave stale / tmp errors).
    lock = os.path.join(base, 'snap.lock')
    t_lock = time.time()
    while True:
        try:
            os.mkdir(lock)
            break
        except FileExistsError:
            try:
                if time.time() - os.path.getmtime(lock) > 300:      # owner died
                    os.rmdir(lock)
                    continue
            except OSError:
                pass
            if time.time() - t_lock > 600:
                sys.exit('fscore: snapshot lock %s held for 10 minutes; remove it if no fscore is running' % lock)
            time.sleep(0.5)
    try:
        return _snapshot_locked(bdir, base, sig, fresh)
    finally:
        try:
            os.rmdir(lock)
        except OSError:
            pass


def _snapshot_locked(bdir, base, sig, fresh):
    import hashlib
    s0 = sig()
    for attempt in range(5):
        snap = os.path.join(base, 'snap-' + hashlib.md5(s0.encode()).hexdigest()[:10] + ('-f%d' % os.getpid() if fresh else ''))
        stamp = os.path.join(snap, 'STAMP')
        if not fresh and os.path.exists(stamp) and open(stamp).read() == s0:
            return snap
        tmp = snap + '.tmp%d' % os.getpid()
        shutil.rmtree(tmp, ignore_errors=True)
        os.makedirs(os.path.join(tmp, 'CMakeFiles', 'lr2.dir', 'src'))
        for f in SNAP_FILES:
            if os.path.exists(os.path.join(bdir, f)):
                shutil.copy2(os.path.join(bdir, f), os.path.join(tmp, f))
        for f in ('flags.make', 'build.make'):
            shutil.copy2(os.path.join(bdir, 'CMakeFiles', 'lr2.dir', f), os.path.join(tmp, 'CMakeFiles', 'lr2.dir', f))
        od = os.path.join(bdir, 'CMakeFiles', 'lr2.dir', 'src')
        for o in glob.glob(os.path.join(glob.escape(od), '**', '*.obj'), recursive=True):
            if True:   # data + mtime only: a restored object may be a read-only link of a cache file
                d = os.path.join(tmp, os.path.relpath(o, bdir))
                os.makedirs(os.path.dirname(d), exist_ok=True)
                shutil.copyfile(o, d)
                st = os.stat(o)
                os.utime(d, (st.st_atime, st.st_mtime))
        y = open(os.path.join(bdir, 'reccmp-build.yml')).read()
        wb, wt = os.path.normpath(bdir), os.path.normpath(tmp)
        y = y.replace(wb + '\\LEGORacers2', os.path.normpath(snap) + '\\LEGORacers2')
        ss = os.path.join(bdir, 'srcsnap')
        if os.path.isdir(ss):
            # reccmp pairs functions by the annotations' line numbers against the PDB: read the sources as they were
            # when the build compiled (tools/cmp.sh srcsnap/), not the live src/ (edited since: unpaired / mispaired)
            vw = os.path.join(tmp, 'view')
            shutil.copytree(ss, vw)
            os.makedirs(os.path.join(vw, 'tools'), exist_ok=True)
            for f, d in (('reccmp-project.yml', ''), ('tools/orig_sizes.csv', 'tools'), ('reccmp-user.yml', '')):
                for srcroot in (ROOT, shared()):
                    if os.path.exists(os.path.join(srcroot, f)):
                        shutil.copy2(os.path.join(srcroot, f), os.path.join(vw, d, os.path.basename(f)))
                        break
            vfinal = os.path.join(snap, 'view')
            y = re.sub(r'^project:.*$', lambda m: 'project: ' + vfinal, y, count=1, flags=re.M)
        open(os.path.join(tmp, 'reccmp-build.yml'), 'w').write(y)
        if sig() != s0:          # relinked while we copied: try again
            s0 = sig()
            time.sleep(2)
            continue
        open(os.path.join(tmp, 'STAMP'), 'w').write(s0)
        shutil.rmtree(snap, ignore_errors=True)
        os.replace(tmp, snap)
        if fresh:                           # a --fresh-snapshot copy is private to this run: remove it at exit
            import atexit
            atexit.register(shutil.rmtree, snap, True)
        for n in os.listdir(base):          # prune snapshots of older builds (not in use for six hours)
            q = os.path.join(base, n)
            if n.startswith('snap') and q != snap and os.path.isdir(q) and n != 'snap.lock':
                try:
                    if time.time() - os.path.getmtime(q) > 6 * 3600:
                        shutil.rmtree(q, ignore_errors=True)
                except OSError:
                    pass
        return snap
    sys.exit('fscore: the build dir kept changing while it was copied; try again when tools/cmp.sh has finished')


# ---------------------------------------------------------------- sources
def find_unit(addr, srcdir):
    hits = []
    for n in lr2paths.src_names('.cpp', '.c', srcdir=srcdir):
        t = open(lr2paths.srcfile(n, srcdir), errors='replace').read()
        if any(int(m, 16) == addr for m in ANN.findall(t)):
            hits.append(n)
    return hits


def read_text(path):
    """source text with LF line ends (variant texts are written with \\n; line numbers and code are unchanged)"""
    return open(path, 'rb').read().decode('latin-1').replace('\r\n', '\n')


def unit_funcs(text):
    return [int(m, 16) for m in ANN.findall(text)]


def apply_reps(text, reps, hdr_texts, srcdir):
    """tryv semantics; -> (text, {header: text}) or raises ValueError"""
    hdrs = dict(hdr_texts)
    for rep in reps:
        if len(rep) == 3 and isinstance(rep[0], str) and rep[0].endswith('.h') and os.path.exists(lr2paths.srcfile(rep[0], srcdir)):
            h = os.path.basename(lr2paths.srcfile(rep[0], srcdir))
            ht = hdrs.get(h)
            if ht is None:
                ht = read_text(lr2paths.srcfile(h, srcdir))
            if ht.count(rep[1]) != 1:
                raise ValueError('header %s: %d occurrences of %r' % (h, ht.count(rep[1]), rep[1][:60]))
            hdrs[h] = ht.replace(rep[1], rep[2])
            continue
        old, new = rep[0], rep[1]
        cnt = rep[2] if len(rep) > 2 else 1
        if text.count(old) != cnt:
            raise ValueError('%d occurrences (want %d) of %r' % (text.count(old), cnt, old[:60]))
        text = text.replace(old, new)
    return text, hdrs


class Compiler:
    def __init__(self, snap):
        from permuter import project as PJ
        self.prj = PJ.Project(ROOT, snap)
        self.env = cl_env()
        self.work = os.path.join(ROOT, 'build-fscore', 'w%d' % os.getpid())
        os.makedirs(self.work, exist_ok=True)
        self.srcdir = os.path.join(ROOT, 'src')
        self.n = 0
        self.lk = threading.Lock()

    def compile(self, unit, text, headers=None):
        """-> (obj path or None, log). text = unit source (latin-1 str), headers = {name: text}."""
        with self.lk:
            self.n += 1
            d = os.path.join(self.work, 'j%d' % self.n)
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d)
        real = lr2paths.srcfile(unit, self.srcdir)
        unit = os.path.basename(real)
        argv = None
        if headers:
            # mirror src/ (hard links; copies where links fail) so the replaced header wins on every include path
            md = os.path.join(d, 'src')
            os.makedirs(md)
            for p in lr2paths.src_files('.h', '.inl', srcdir=self.srcdir):
                n = os.path.basename(p)
                q = os.path.join(md, os.path.relpath(p, self.srcdir))
                os.makedirs(os.path.dirname(q), exist_ok=True)
                if n in headers:
                    open(q, 'wb').write(headers[n].encode('latin-1'))
                    continue
                try:
                    os.link(p, q)
                except OSError:
                    shutil.copy2(p, q)
            scratch = os.path.join(md, unit)
        else:
            scratch = os.path.join(d, unit)
        open(scratch, 'wb').write(text.encode('latin-1'))
        obj = os.path.join(d, unit + '.obj')
        argv = self.prj.compile_cmd(real, scratch, obj)
        if headers:
            src_norm = os.path.normcase(os.path.normpath(self.srcdir))
            argv = [('-I' + os.path.join(d, 'src')) if a.startswith('-I') and os.path.normcase(os.path.normpath(a[2:])) == src_norm
                    else a for a in argv]
        p = subprocess.run(argv, cwd=d, capture_output=True, text=True, errors='replace', env=self.env,
                           creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0), timeout=600)
        log = p.stdout + p.stderr
        if p.returncode or not os.path.exists(obj):
            return None, log
        return obj, log

    def cleanup(self):
        shutil.rmtree(self.work, ignore_errors=True)


class Scoring:
    def __init__(self, snap):
        from permuter.score import Scorer
        self.snap = snap
        self.sc = Scorer(snap)
        import json
        self.build = {}
        try:
            for e in json.load(open(os.path.join(snap, 'reccmp.json')))['data']:
                if e.get('type', 1) == 1:
                    self.build[int(e['address'], 16)] = e
        except (OSError, ValueError, KeyError):
            pass

    def base_obj(self, unit):
        return lr2paths.objfile(self.snap, unit)

    def score(self, addr, unit, objpath, obj=None):
        """-> dict(ratio, effective, result) or None (not paired / missing in the object)"""
        try:
            t = self.sc.target_for(addr, self.base_obj(unit))
        except LookupError:
            return None
        from permuter import coff
        try:
            return self.sc.score_obj(t, obj=obj or coff.Obj(objpath))
        except Exception as ex:   # pylint: disable=broad-except
            return {'ratio': -1.0, 'effective': False, 'result': None, 'error': repr(ex)}


def baseline_check(sc, unit, addrs):
    """Self-check before any score is printed: the build's OWN object of the unit, scored by this scorer, must give
    the full build's reccmp.json number for every requested function (and the JSON must come from that link).
    -> list of problems (empty = trustworthy)."""
    from permuter import coff
    bad = []
    if not hasattr(coff.Obj, 'proc_lengths'):
        return ['tools/permuter next to this fscore.py is older than fscore (no shared-.text support): %s' % coff.__file__]
    snap = sc.snap
    try:
        if os.path.getmtime(os.path.join(snap, 'reccmp.json')) < os.path.getmtime(os.path.join(snap, 'LEGORacers2.exe')) - 1:
            bad.append('reccmp.json of the build is older than its exe (the summary reccmp of the last cmp.sh did not run)')
    except OSError:
        bad.append('the build has no reccmp.json (run tools/cmp.sh)')
        return bad
    try:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import stalecheck
        bad += ['stale reccmp.json: rerun tools/cmp.sh (%s)' % x for x in stalecheck.check(snap)]
    except ImportError:
        pass
    bo = sc.base_obj(unit)
    if not os.path.exists(bo):
        return bad + ['the build has no object for %s (%s)' % (unit, bo)]
    o = coff.Obj(bo)
    for ad in addrs:
        e = sc.build.get(ad)
        if not e or e.get('matching') is None or not e.get('recomp'):
            bad.append('0x%x is not compared in the build\'s reccmp.json (stub / not paired)' % ad)
            continue
        r = sc.score(ad, unit, bo, o)
        if r is None or r['ratio'] < 0 or abs(r['ratio'] - e['matching']) > 0.005:
            bad.append('0x%x: build object scores %s here, the build says %.2f%%' % (ad, pct(r), 100 * e['matching']))
    return bad


def pct(r):
    return 'n/a' if r is None else ('%.2f%%' % (100 * r['ratio']) if r['ratio'] >= 0 else 'ERR')


def cpu_hold(n):
    if os.environ.get('LR2_NOSLOT'):
        import contextlib
        return contextlib.nullcontext()
    import slots
    return slots.hold(cpu=n, cls=os.environ.get('LR2_CPU_CLASS', 'build'))


# ---------------------------------------------------------------- main modes
def run_score(a):
    bdir = os.path.abspath(a.build or os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build')))
    addrs = [int(x, 16) for x in a.addr]
    srcdir = os.path.join(ROOT, 'src')
    unit = a.unit
    if not unit:
        units = set()
        for ad in addrs:
            u = find_unit(ad, srcdir)
            if not u:
                sys.exit('fscore: no `// FUNCTION: LEGORACERS2 0x%x` in src/*.cpp (header-inline function? give --unit)' % ad)
            units.add(u[0])
        if len(units) > 1:
            sys.exit('fscore: addresses are in different units (%s); score one unit at a time' % ', '.join(sorted(units)))
        unit = units.pop()
    t0 = time.time()
    warn_stale(bdir, unit, a.src)
    snap = snapshot(bdir, a.fresh_snapshot)
    base_text = read_text(a.src or lr2paths.srcfile(unit, srcdir))
    hdr0 = {}
    for h in a.header or []:
        hdr0[lr2paths.unit_name(os.path.basename(h))] = read_text(h)
    jobs = [('base', base_text, hdr0)]
    if a.variant:
        g = runpy.run_path(a.variant)
        V = g.get('VARIANTS', {})
        chain = [r for c in g.get('CHAIN', []) for r in V[c]]
        sel = a.names
        todo = [(n, reps) for n, reps in V.items() if (not sel or n in sel) and n not in g.get('CHAIN', [])]
        todo += [('+'.join(c), [r for x in c for r in V[x]]) for c in g.get('COMBOS', []) if not sel or '+'.join(c) in sel]
        if chain:
            jobs = [('base+chain',) + apply_reps(base_text, chain, hdr0, srcdir)]
        for n, reps in todo:
            try:
                jobs.append((n,) + apply_reps(base_text, chain + list(reps), hdr0, srcdir))
            except ValueError as ex:
                print('%-20s SKIPPED: %s' % (n, ex))
    comp = Compiler(snap)
    scoring_box = {}

    def load_scorer():
        scoring_box['s'] = Scoring(snap)
    lt = threading.Thread(target=load_scorer)
    lt.start()                                   # reccmp's database loads while the compiles run
    nj = max(1, min(a.jobs, len(jobs)))
    t_snap = time.time()
    with cpu_hold(nj):
        t_wait = time.time()
        with ThreadPoolExecutor(nj) as ex:
            objs = list(ex.map(lambda j: comp.compile(unit, j[1], j[2] or None), jobs))
        t_comp = time.time()
    lt.join()
    sc = scoring_box['s']
    tc = time.time()
    print('[fscore] snapshot %.1f s, cpu-budget wait %.1f s, compile %.1f s, reccmp db load (overlapped) +%.1f s' % (
        t_snap - t0, t_wait - t_snap, t_comp - t_wait, tc - t_comp), file=sys.stderr)
    from permuter import coff
    from permuter.score import diff_text
    bad = baseline_check(sc, unit, addrs)
    if bad and not a.force:
        print('fscore: REFUSING to score - the scorer does not reproduce the last full build on the build\'s own object:')
        for line in bad:
            print('    ' + line)
        print('    (stale/partial build dir, a reccmp.json from another link, or an old tools/permuter next to this fscore.py;'
              ' run tools/cmp.sh in %s, use the fscore.py of an up-to-date integration tree, or --force)' % ROOT)
        return 3
    base_scores = None
    allf = unit_funcs(base_text)
    for (name, text, _h), (obj, log) in zip(jobs, objs):
        if obj is None:
            errs = [l for l in log.splitlines() if ' error ' in l or 'fatal error' in l][:8]
            print('%-20s COMPILE FAILED\n    %s' % (name, '\n    '.join(errs or log.splitlines()[-8:])))
            continue
        o = coff.Obj(obj)
        res = {ad: sc.score(ad, unit, obj, o) for ad in addrs}
        if a.others or name.split('+')[0] == 'base':
            others = {ad: sc.score(ad, unit, obj, o) for ad in allf if ad not in addrs} if a.others else {}
        for ad in addrs:
            r = res[ad]
            b = sc.build.get(ad, {}).get('matching')
            bs = base_scores[ad] if base_scores and base_scores.get(ad) else None
            extra = []
            if name.split('+')[0] != 'base' and bs:
                extra.append('base %s' % pct(bs))
            if b is not None:
                extra.append('build %.2f%%' % (100 * b))
            flag = ' PERFECT' if r and r['ratio'] == 1.0 else (' effective' if r and r.get('effective') else '')
            print('%-20s 0x%x %s%s  (%s)' % (name, ad, pct(r), flag, ', '.join(extra)))
            if r and r.get('error'):
                print('    error: %s' % r['error'])
            if a.diff and r and r.get('result') is not None and r['ratio'] < 1.0:
                print('    ' + diff_text(r['result']).replace('\n', '\n    '))
        if a.others:
            if name.split('+')[0] == 'base':
                base_others = others
            else:
                ch = ['%x:%s>%s' % (ad, pct(base_others.get(ad)), pct(r)) for ad, r in others.items()
                      if r and base_others.get(ad) and abs(r['ratio'] - base_others[ad]['ratio']) > 1e-9]
                if ch:
                    print('    others changed: ' + ' '.join(ch))
        if name.split('+')[0] == 'base':
            base_scores = res
            if not a.src and not a.header:
                off = ['0x%x' % ad for ad in addrs if res.get(ad) and sc.build.get(ad, {}).get('matching') is not None
                       and abs(res[ad]['ratio'] - sc.build[ad]['matching']) > 0.005]
                if off:
                    print('fscore: WARNING the unchanged source does not reproduce the build for %s: src/ (or a header) '
                          'changed since the last tools/cmp.sh; deltas are relative to "base", not to the build' % ', '.join(off))
    if not a.keep:
        comp.cleanup()
    return 0
    print('[fscore] %d compile(s) in %.1f s, scoring %.1f s, total %.1f s' % (len(jobs), tc - t0, time.time() - tc, time.time() - t0),
          file=sys.stderr)


def run_validate(a):
    """Compile units unchanged and compare every annotated function's score with the build's reccmp.json."""
    bdir = os.path.abspath(a.build or os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build')))
    snap = snapshot(bdir, a.fresh_snapshot)
    srcdir = os.path.join(ROOT, 'src')
    units = a.addr or []
    if not units:
        import random
        allu = [n for n in lr2paths.src_names('.cpp', srcdir=srcdir) if n != 'stubs_auto.cpp']
        random.seed(1)
        units = random.sample(allu, min(a.sample, len(allu)))
    comp = Compiler(snap)
    with cpu_hold(min(a.jobs, len(units))):
        with ThreadPoolExecutor(min(a.jobs, len(units))) as ex:
            objs = list(ex.map(lambda u: comp.compile(u, read_text(lr2paths.srcfile(u, srcdir))), units))
    sc = Scoring(snap)
    from permuter import coff
    n = exact = within = 0
    worst = []
    for u, (obj, log) in zip(units, objs):
        if obj is None:
            print('%s: COMPILE FAILED' % u)
            continue
        o = coff.Obj(obj)
        text = read_text(lr2paths.srcfile(u, srcdir))
        un = ue = 0
        for ad in unit_funcs(text):
            e = sc.build.get(ad)
            if not e or e.get('stub') or e.get('matching') is None or not e.get('recomp'):
                continue
            r = sc.score(ad, u, obj, o)
            if r is None or r['ratio'] < 0:
                worst.append((1.0, ad, u, e['matching'], None))
                n += 1
                un += 1
                continue
            d = abs(r['ratio'] - e['matching'])
            n += 1
            un += 1
            if d < 1e-9:
                exact += 1
                ue += 1
            if d <= 0.005:
                within += 1
            if d > 1e-9:
                worst.append((d, ad, u, e['matching'], r['ratio']))
        print('%-28s %3d functions, %3d exact' % (u, un, ue), flush=True)
    worst.sort(reverse=True)
    print('validate: %d functions in %d units: %d exact (%.1f%%), %d within 0.5 points' % (n, len(units), exact, 100.0 * exact / max(n, 1), within))
    for d, ad, u, b, r in worst[:25]:
        print('  0x%x %-24s build %.2f%%  fscore %s' % (ad, u, 100 * b, 'n/a' if r is None else '%.2f%%' % (100 * r)))
    if not a.keep:
        comp.cleanup()
    return 0 if within == n else 1


def obj_score(obj, unit, addrs, diff=False):
    """[(addr, ratio or None, build ratio or None, diff text)] for an EXISTING object file (was objscore.py)."""
    bdir = os.path.abspath(os.path.join(ROOT, os.environ.get('LR2_BUILD', 'build')))
    ensure_pairing_hook()
    sc = Scoring(snapshot(bdir))
    out = []
    for ad in addrs:
        r = sc.score(ad, os.path.basename(unit), obj)
        b = sc.build.get(ad)
        txt = ''
        if diff and r and r.get('result') is not None:
            from permuter.score import diff_text
            txt = diff_text(r['result'])
        out.append((ad, None if not r or r['ratio'] < 0 else r['ratio'], b['matching'] if b else None, txt))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr', nargs='*')
    ap.add_argument('--src')
    ap.add_argument('--unit')
    ap.add_argument('--header', action='append')
    ap.add_argument('--variant')
    ap.add_argument('--names', nargs='*', default=[])
    ap.add_argument('--diff', action='store_true')
    ap.add_argument('--others', action='store_true')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--build')
    ap.add_argument('--fresh-snapshot', action='store_true')
    ap.add_argument('--keep', action='store_true', help='keep the scratch objects (build-fscore/w<pid>)')
    ap.add_argument('--force', action='store_true', help='score even when the baseline self-check fails')
    ap.add_argument('--validate', action='store_true')
    ap.add_argument('--sample', type=int, default=30)
    ap.add_argument('--obj', help='score functions of an EXISTING object file (objscore.py; needs --unit)')
    a = ap.parse_args()
    if a.obj:
        if not a.unit or not a.addr:
            ap.error('--obj needs --unit UNIT.cpp and at least one 0xADDR')
        for ad, r, b, txt in obj_score(a.obj, a.unit, [int(x, 16) for x in a.addr], a.diff):
            print('0x%x %s (build %s)' % (ad, 'n/a' if r is None else '%.2f%%' % (100 * r),
                                          'n/a' if b is None else '%.2f%%' % (100 * b)))
            if txt:
                print(txt)
        return 0
    if a.validate:
        return run_validate(a)
    if a.variant:   # positional words after the spec that are not addresses are variant names
        a.names = a.names + [x for x in a.addr if not re.match(r'^0x[0-9a-fA-F]+$', x)]
        a.addr = [x for x in a.addr if re.match(r'^0x[0-9a-fA-F]+$', x)]
    if not a.addr:
        ap.error('give at least one 0xADDR')
    return run_score(a)
    return 0


if __name__ == '__main__':
    sys.exit(main())
