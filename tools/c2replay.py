#!/usr/bin/env python
"""c2replay.py - run the VC6 back end (c2.dll) on its own, on saved front-end output (notes/c2replay.md).

  python tools/c2replay.py capture UNIT.cpp [--src FILE] [--out DIR]   save the intermediate files of one unit
  python tools/c2replay.py run DIR [--obj OUT.obj] [--score] [--fn 0xADDR]
  python tools/c2replay.py verify UNIT.cpp [UNIT.cpp ...]              capture + run + compare, one line per unit
  python tools/c2replay.py dump DIR [--fn 0xADDR|NAME] [--syms] [--raw]   readable listing of a saved set
  python tools/c2replay.py ilhash UNIT.cpp|DIR --fn 0xADDR [--src FILE]   hash of one function's back-end input
  python tools/c2replay.py mutate DIR --fn 0xADDR --kind K [--arg N] [--out DIR2] [--score]
  python tools/c2replay.py force DIR --fn 0xADDR --decisions FILE [--score]

How it works. cl.exe is only a driver: it loads c1xx.dll (front end) and c2.dll (back end) and calls each one's
exported _InvokeCompilerPass@12(argc, argv, x) with the argument lists `cl -Bd` prints. The front end writes the
intermediate files <prefix>gl (global symbols), <prefix>sy (per-function local symbols), <prefix>ex (IL of the
function bodies), <prefix>in (initialised data) and, with /Z7, <prefix>db (debug types); the back end reads them
(`-il <prefix>`). cl.exe deletes them afterwards; the passes do not. tools/c2replay/c2drv.c calls one pass DLL with a
given argument list, so `capture` runs the front end with our own prefix and `run` runs the back end on a saved set.

A saved set is DIR/il{gl,sy,ex,in,db}, DIR/meta.json (the two argument lists, the pass DLLs, the unit) and
DIR/ref.obj (the object of a normal cl.exe compile made at capture time with the same arguments). `run` copies the
set to a private work directory first (the saved set is never touched) and compares its object with ref.obj with the
COFF TimeDateStamp (bytes 4-7) masked: "identical" always means identical apart from that stamp.

Saved sets are build artefacts: they live under build/c2replay/ and are never committed. They are caches keyed by
the unit's source, headers and flags (ensure() / fresh(); `c2replay.py cachetest` checks that).
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import lr2paths

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
OUT = os.path.join(ROOT, 'build', 'c2replay')
SUFFIXES = ('gl', 'sy', 'ex', 'in', 'db')
NOWIN = getattr(subprocess, 'CREATE_NO_WINDOW', 0)


def cl_env():
    import fscore
    return fscore.cl_env()


def cl_exe(env):
    """Absolute path of the VC6 cl.exe on env['PATH']. Windows CreateProcess looks a bare name up on the PARENT's
    PATH, not on the env= given to subprocess, so 'cl.exe' fails (WinError 2) wherever the toolchain is not on the
    caller's own PATH, e.g. a fresh worktree whose build/c2replay has no c2drv.exe yet."""
    exe = shutil.which('cl.exe', path=env.get('PATH', ''))
    if not exe:
        sys.exit('c2replay: no cl.exe on the toolchain PATH (fscore.cl_env)')
    return exe


def project():
    from permuter import project as PJ
    return PJ.Project(ROOT, os.path.join(ROOT, 'build'))


def driver(env=None):
    """build/c2replay/c2drv.exe, built once with the VC6 cl."""
    exe = os.path.join(OUT, 'c2drv.exe')
    src = os.path.join(HERE, 'c2replay', 'c2drv.c')
    if not os.path.exists(exe) or os.path.getmtime(exe) < os.path.getmtime(src):
        os.makedirs(OUT, exist_ok=True)
        env = env or cl_env()
        r = subprocess.run([cl_exe(env), '-nologo', '-Fe' + exe, '-Fo' + os.path.join(OUT, 'c2drv.obj'), src], cwd=OUT,
                           capture_output=True, text=True, env=env, creationflags=NOWIN)
        if r.returncode or not os.path.exists(exe):
            sys.exit('c2replay: cannot build c2drv.exe\n' + r.stdout + r.stderr)
    return exe


def unit_path(unit):
    for p in (unit, lr2paths.srcfile(unit), os.path.join(ROOT, unit)):
        if os.path.isfile(p):
            return os.path.abspath(p)
    sys.exit('c2replay: no such unit ' + unit)


def set_dir(unit, tag=None):
    return os.path.join(OUT, os.path.basename(unit) + ('.' + tag if tag else ''))


def masked(path):
    b = bytearray(open(path, 'rb').read())
    b[4:8] = b'\0\0\0\0'
    return bytes(b)


def same_obj(a, b):
    return masked(a) == masked(b)


def pass_lines(text, argv=()):
    """the two `dll args' lines of cl -Bd -> [(dll, [args])]; cl prints them without quotes, so the blanks of the values
    known from the cl command (argv: source path, object name) are protected before the split"""
    out = []
    vals = {v for a in argv if ' ' in a for v in (a, a[2:], a[3:]) if ' ' in v}
    vals |= {v.replace('/', '\\') for v in vals}
    for m in re.finditer(r"^`(.*)'\s*$", text, re.M):
        line = m.group(1)
        for v in sorted(vals, key=len, reverse=True):
            line = line.replace(v, v.replace(' ', '\0'))
        parts = [x.replace('\0', ' ') for x in line.split(' ')]
        out.append((parts[0], parts[1:]))
    return out


def set_arg(args, key, val):
    """replace the value of `-il X` (separate) or `-FoX` (joined)"""
    args = list(args)
    for i, a in enumerate(args):
        if key == '-il' and a == '-il':
            args[i + 1] = val
            return args
        if key != '-il' and a.startswith(key):
            args[i] = key + val
            return args
    raise ValueError('no %s in pass arguments' % key)


def shim(env=None):
    """build/c2replay/c2shim.dll: a stand-in back end that copies cl's intermediate files, then calls the real one."""
    dll = os.path.join(OUT, 'c2shim.dll')
    src = os.path.join(HERE, 'c2replay', 'c2shim.c')
    if not os.path.exists(dll) or os.path.getmtime(dll) < os.path.getmtime(src):
        os.makedirs(OUT, exist_ok=True)
        env = env or cl_env()
        r = subprocess.run([cl_exe(env), '-nologo', '-LD', '-Fe' + dll, '-Fo' + os.path.join(OUT, 'c2shim.obj'), src],
                           cwd=OUT, capture_output=True, text=True, env=env, creationflags=NOWIN)
        if r.returncode or not os.path.exists(dll):
            sys.exit('c2replay: cannot build c2shim.dll\n' + r.stdout + r.stderr)
    return dll


# ---------------------------------------------------------------- cache validity of saved sets (tl3)
# A saved set is a cache of (unit source, its headers, compile flags). meta['inputs'] holds a hash of the three; every
# tool that REUSES a set goes through ensure() (or checks fresh()), so an edit under src/ recaptures it.

INCLUDE = re.compile(rb'^[ \t]*#[ \t]*include[ \t]*(["<])([^">\r\n]+)[">]', re.M)
PIN = 'LR2_C2R_PIN'


def _within(path, top):
    p, t = os.path.normcase(os.path.abspath(path)), os.path.normcase(os.path.abspath(top))
    return p == t or p.startswith(t + os.sep)


def inputs(unit, src=None, extra=()):
    """hash of what a capture of (unit, src) reads: the source, every project header it includes (transitively; the
    SDK under tools/ is left out; #if is ignored, so the list is a superset) and the compile flags. Independent of
    where the worktree is."""
    real = unit_path(unit)
    flags = list(project().compile_cmd(real, '<src>', '<obj>'))[1:] + list(extra)
    incdirs, k = [], 0
    while k < len(flags):
        m = re.match(r'^[-/]I\s*(.*)$', flags[k])
        if m:
            if not m.group(1) and k + 1 < len(flags):
                k += 1
                incdirs.append(flags[k])
            else:
                incdirs.append(m.group(1))
        k += 1
    incdirs = [os.path.join(ROOT, 'build', p.strip('"')) for p in incdirs]
    first = os.path.abspath(src or real)
    h = hashlib.sha1()
    root = ROOT.replace('\\', '/')
    for a in flags:
        a = re.sub(re.escape(root), '<root>', a.replace('\\', '/'), flags=re.I)
        h.update(a.encode('utf-8', 'replace') + b'\0')
    seen, todo = set(), [(first, os.path.basename(real))]
    while todo:
        path, label = todo.pop()
        key = os.path.normcase(path)
        if key in seen:
            continue
        seen.add(key)
        data = open(path, 'rb').read()
        h.update(label.lower().encode('utf-8', 'replace') + b'\0' + hashlib.sha1(data).digest())
        for m in INCLUDE.finditer(data):
            name = m.group(2).decode('latin-1').strip()
            dirs = list(incdirs)
            if m.group(1) == b'"':
                # a variant source sees the headers beside it first (capture copies them next to its scratch copy)
                near = [os.path.dirname(first)] if src else []
                dirs = near + [os.path.dirname(path), os.path.dirname(real)] + dirs
            for dd in dirs:
                p = os.path.abspath(os.path.join(dd, name))
                if os.path.isfile(p):
                    if not _within(p, os.path.join(ROOT, 'tools')):
                        todo.append((p, name.replace('\\', '/')))
                    break
    return h.hexdigest()


def fresh(d, unit, src=None, extra=(), fe_only=False):
    """is the saved set d a capture of the CURRENT unit / variant text, headers and flags?"""
    try:
        meta = json.load(open(os.path.join(d, 'meta.json')))
    except (OSError, ValueError):
        return False
    if not fe_only and not os.path.exists(os.path.join(d, 'ref.obj')):
        return False
    return meta.get('inputs') == inputs(unit, src, extra)


def pinned(d):
    return os.path.abspath(d) in os.environ.get(PIN, '').split(os.pathsep)


def ensure(unit, src=None, out=None, quiet=True, extra=(), fe_only=False, pin=False):
    """the cached form of capture(): reuse the set only while its inputs are unchanged. pin=True: this process and its
    children (worker pools) keep using this set even if the source is edited while they run - a search must not change
    its subject half way, nor recapture the directory under its other workers."""
    d = os.path.abspath(out or set_dir(os.path.basename(unit_path(unit))))
    if pinned(d) and os.path.exists(os.path.join(d, 'meta.json')):
        return d
    if not fresh(d, unit, src, extra, fe_only):
        if os.path.exists(os.path.join(d, 'meta.json')):
            print('c2replay: saved set %s is stale (source, header or flags changed): capturing again'
                  % os.path.relpath(d, ROOT), file=sys.stderr)
        capture(unit, src=src, out=d, quiet=quiet, extra=extra, fe_only=fe_only)
    if pin and not pinned(d):
        os.environ[PIN] = os.pathsep.join([p for p in os.environ.get(PIN, '').split(os.pathsep) if p] + [d])
    return d


def refresh(d):
    """a set named on the command line. The default set of a unit (build/c2replay/UNIT) is a cache: recapture it when
    stale. Any other directory (variant, edited IL, --out) is the caller's data: only warn."""
    if not os.path.exists(os.path.join(d, 'meta.json')):
        d = set_dir(os.path.basename(d))
    d = os.path.abspath(d)
    try:
        meta = json.load(open(os.path.join(d, 'meta.json')))
        unit = meta['unit']
        if pinned(d) or meta.get('variant'):
            return
        if os.path.normcase(d) == os.path.normcase(set_dir(unit)):
            ensure(unit, out=d, fe_only=not os.path.exists(os.path.join(d, 'ref.obj')))
        elif meta.get('inputs') and meta['inputs'] != inputs(unit):
            print('c2replay: WARNING: %s was captured from an older %s (source, header or flags changed since)'
                  % (os.path.relpath(d, ROOT), unit), file=sys.stderr)
    except (OSError, ValueError, KeyError, LookupError):
        return      # no set / not a unit of this build: the command reports it


def cmd_cachetest(_a):
    """self-test of the cache key on a scratch variant of random.cpp: reuse while unchanged, recapture after an edit
    of the source or of an included header"""
    import tempfile
    os.makedirs(OUT, exist_ok=True)
    t = tempfile.mkdtemp(prefix='cachetest-', dir=OUT)
    bad = []
    try:
        src, hdr, d = os.path.join(t, 'v.cpp'), os.path.join(t, 'tl3_probe.h'), os.path.join(t, 'set')

        def put(p, text):
            with open(p, 'w') as f:
                f.write(text)

        body = '#include "tl3_probe.h"\nint Probe(int a) { return a %s TL3_PROBE; }\n'
        put(hdr, '#define TL3_PROBE 1\n')
        put(src, body % '+')
        marker = os.path.join(d, 'marker')

        def step(what, want_new):
            ensure('random.cpp', src=src, out=d)
            new = not os.path.exists(marker)
            put(marker, '')
            sha = json.load(open(os.path.join(d, 'meta.json')))['sha']['ex']
            print('  %-16s %s %s' % (what, 'captured' if new else 'reused', 'ok' if new == want_new else 'WRONG'))
            if new != want_new:
                bad.append(what)
            return sha

        a = step('first use', True)
        step('unchanged', False)
        put(src, body % '*')
        b = step('source edited', True)
        put(hdr, '#define TL3_PROBE 1234567\n')
        c = step('header edited', True)
        step('unchanged', False)
        if len({a, b, c}) != 3:
            bad.append('the captured IL did not follow the edits')
        if inputs('random.cpp', src) == inputs('random.cpp', src, extra=('/Od',)):
            bad.append('flags are not in the key')
        import knot
        if not (knot.state_stale({'inputs': 'x'}, 'y') and not knot.state_stale({'inputs': 'x'}, 'x')
                and knot.state_stale({'base': 50.0}, 'y', 51.0) and not knot.state_stale({'base': 50.0}, 'y', 50.0)):
            bad.append('knot state staleness')
    finally:
        shutil.rmtree(t, ignore_errors=True)
    print('cachetest', 'FAIL: ' + '; '.join(bad) if bad else 'PASS')
    return 1 if bad else 0


def capture(unit, src=None, out=None, quiet=False, extra=(), fe_only=False):
    """-> saved-set directory. ONE normal cl.exe compile with the build's arguments; a stand-in back end
    (/B2 c2shim.dll) copies the intermediate files cl's own front end wrote and then runs the real back end, whose
    object becomes ref.obj. src = a variant source file compiled in place of the unit; extra = more cl options.
    (Running c1xx.dll through c2drv.exe also works, but its `in` file differs from cl's in the 4-byte keys of
    vtable initialisers on some units and c2 then orders a few external symbols differently: measured on
    display.cpp. So the capture always goes through cl.exe.)
    fe_only=True: the shim copies the IL and returns without running c2 (no ref.obj; tools/ilmap.py)."""
    real = unit_path(unit)
    name = os.path.basename(real)
    d = os.path.abspath(out or set_dir(name))
    key = inputs(real, src, extra)      # before the compile: an edit made while it runs leaves the set stale
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    env = cl_env()
    driver(env)
    scratch = real
    if src:
        os.makedirs(os.path.join(d, 'src'))
        scratch = os.path.join(d, 'src', name)
        shutil.copyfile(src, scratch)
        for root, _, files in os.walk(os.path.dirname(os.path.abspath(src))):  # pinned headers beside the pinned unit
            for f in files:
                if f.lower().endswith(('.h', '.inc')):
                    t = os.path.join(os.path.dirname(scratch), os.path.relpath(os.path.join(root, f), os.path.dirname(os.path.abspath(src))))
                    os.makedirs(os.path.dirname(t), exist_ok=True)
                    shutil.copyfile(os.path.join(root, f), t)
    objname = name + '.obj'
    argv = project().compile_cmd(real, scratch, objname)
    argv = [a for a in argv if not a.startswith('/LR2_CL')]
    b2 = [a for a in argv if a.startswith('/B2')]
    argv = [a for a in argv if not a.startswith('/B2')]
    i = next(k for k, a in enumerate(argv) if a.startswith('/Fo'))
    argv = argv[:i] + list(extra) + ['-Bd', '/B2' + shim(env)] + argv[i:]
    bindir = os.path.dirname(argv[0]) if os.path.dirname(argv[0]) else env['PATH'].split(os.pathsep)[0]
    env2 = dict(env)
    env2['C2SHIM_OUT'] = d
    env2['C2SHIM_REAL'] = b2[-1][3:] if b2 else os.path.join(bindir, 'c2.dll')
    if fe_only:
        env2['C2SHIM_NOBACKEND'] = '1'
    r = subprocess.run(argv, cwd=d, capture_output=True, text=True, errors='replace', env=env2, creationflags=NOWIN,
                       timeout=900)
    log = r.stdout + r.stderr
    passes = pass_lines(log, argv)
    files = [s for s in SUFFIXES if os.path.exists(os.path.join(d, 'il' + s))]
    if fe_only:
        if len(passes) != 2 or 'ex' not in files or ': error C' in log:
            sys.exit('c2replay: capture compile failed\n' + log[-3000:])
    elif r.returncode or len(passes) != 2 or not os.path.exists(os.path.join(d, objname)) or 'ex' not in files:
        sys.exit('c2replay: capture compile failed\n' + log[-3000:])
    else:
        os.replace(os.path.join(d, objname), os.path.join(d, 'ref.obj'))
    (c1dll, c1args), (_, c2args) = passes
    c1args = [a for a in c1args if a != '-Bd']
    c2args = [a for a in c2args if a != '-Bd']
    meta = {'unit': name, 'real': real, 'variant': bool(src), 'inputs': key, 'c1dll': c1dll, 'c1args': c1args,
            'c2dll': env2['C2SHIM_REAL'], 'c2args': c2args, 'obj': objname, 'files': files,
            'sha': {s: hashlib.sha1(open(os.path.join(d, 'il' + s), 'rb').read()).hexdigest() for s in files}}
    json.dump(meta, open(os.path.join(d, 'meta.json'), 'w'), indent=1)
    if not quiet:
        print('captured %s -> %s (%s)' % (name, os.path.relpath(d, ROOT), ' '.join(
            '%s %d' % (s, os.path.getsize(os.path.join(d, 'il' + s))) for s in files)))
    return d


def load(d):
    d = os.path.abspath(d)
    if not os.path.exists(os.path.join(d, 'meta.json')):
        alt = set_dir(os.path.basename(d))
        if os.path.exists(os.path.join(alt, 'meta.json')):
            d = alt
        else:
            sys.exit('c2replay: %s is not a saved set (run capture first)' % d)
    return d, json.load(open(os.path.join(d, 'meta.json')))


def run(d, obj=None, files=None, wrap=None, tag='run', timeout=900, env_extra=None, objname=None):
    d, meta = load(d)
    env = cl_env()
    if env_extra:
        env.update(env_extra)
    drv = driver(env)
    w = os.path.join(d, 'w-%s-%d' % (tag, os.getpid()))
    shutil.rmtree(w, ignore_errors=True)
    os.makedirs(w)
    for s in meta['files']:
        if files and s in files:
            open(os.path.join(w, 'il' + s), 'wb').write(files[s])
        else:
            shutil.copyfile(os.path.join(d, 'il' + s), os.path.join(w, 'il' + s))
    # cwd = the saved set's directory and -Fo = the same relative text as the reference compile: the object records
    # its own full path (/Z7), so any other cwd or name gives a different object. Only the IL prefix is private.
    # Consequence: two runs of ONE saved set must not overlap unless objname is given (then the object differs from
    # ref.obj in that path record only; scoring is not affected).
    args = set_arg(meta['c2args'], '-il', os.path.join(os.path.basename(w), 'il'))
    oname = objname or meta['obj']
    if objname:
        args = set_arg(args, '-Fo', objname)
    cmd = (wrap or []) + [drv, meta['c2dll']] + args
    made = os.path.join(d, oname)
    if os.path.exists(made):
        os.remove(made)
    pr = subprocess.Popen(cmd, cwd=d, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, errors='replace',
                          env=env, creationflags=NOWIN)
    try:
        so, se = pr.communicate(timeout=timeout)
        rc, log = pr.returncode, so + se
    except subprocess.TimeoutExpired:
        # kill the whole tree: under wrap (c2force) a hung c2drv grandchild survives and keeps the object locked (son231)
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(pr.pid)], capture_output=True, creationflags=NOWIN)
        pr.communicate()
        rc, log = -999, 'timeout'
    res = None
    if os.path.exists(made) and os.path.getsize(made):
        res = os.path.abspath(obj) if obj else os.path.join(w, 'out.obj')
        os.replace(made, res)
    return rc, res, log, w



class Score:
    """the normal comparison (permuter scorer, as fscore / symsens) for objects made by run"""

    def __init__(self):
        import fscore
        fscore.ensure_pairing_hook()
        self.snap = fscore.snapshot(os.path.join(ROOT, 'build'))
        self.sc = fscore.Scoring(self.snap)

    def score(self, addr, unit, obj):
        r = self.sc.score(addr, unit, obj)
        return None if r is None else r['ratio'] * 100.0

    def unit_scores(self, unit, obj, addrs):
        from permuter import coff
        o = coff.Obj(obj)
        out = {}
        for a in addrs:
            r = self.sc.score(a, unit, obj, obj=o)
            if r is not None:
                out[a] = r['ratio'] * 100.0
        return out


ANN = re.compile(r'//\s*FUNCTION:\s*LEGORACERS2\s+0x([0-9a-fA-F]+)')


def unit_addrs(meta):
    return [int(m.group(1), 16) for m in ANN.finditer(open(meta['real'], errors='replace').read())]


def cmd_capture(a):
    capture(a.unit, a.src, a.out)


def cmd_run(a):
    d, meta = load(a.dir)
    before = {s: hashlib.sha1(open(os.path.join(d, 'il' + s), 'rb').read()).hexdigest() for s in meta['files']}
    rc, obj, log, w = run(d, a.obj)
    if rc or not obj:
        print(log[-2000:])
        sys.exit('c2replay: back end failed (rc %d)' % rc)
    ident = same_obj(obj, os.path.join(d, 'ref.obj'))
    print('%s: c2 rc 0, object %s, %s the normal build (TimeDateStamp masked); saved set %s' % (
        meta['unit'], os.path.relpath(obj, ROOT), 'IDENTICAL to' if ident else 'DIFFERENT from',
        'unchanged' if before == meta['sha'] else 'CHANGED'))
    if a.score:
        sc = Score()
        addrs = [int(a.fn, 16)] if a.fn else unit_addrs(meta)
        for ad, v in sorted(sc.unit_scores(meta['unit'], obj, addrs).items()):
            print('  0x%x %.2f' % (ad, v))
    if not a.obj:
        shutil.rmtree(w, ignore_errors=True)
    return 0 if ident else 1


def cmd_verify(a):
    bad = 0
    for u in a.units:
        d = capture(u, quiet=True)
        _, meta = load(d)
        rc1, o1, log, w1 = run(d, tag='v1')
        rc2, o2, _, w2 = run(d, tag='v2')
        after = {s: hashlib.sha1(open(os.path.join(d, 'il' + s), 'rb').read()).hexdigest() for s in meta['files']}
        ok = bool(o1 and o2) and same_obj(o1, os.path.join(d, 'ref.obj')) and same_obj(o1, o2) and after == meta['sha']
        bad += not ok
        print('%-28s %s  il bytes %d  obj %d  %s' % (
            meta['unit'], 'IDENTICAL' if ok else 'DIFFERENT (rc %d %d)' % (rc1, rc2),
            sum(os.path.getsize(os.path.join(d, 'il' + s)) for s in meta['files']),
            os.path.getsize(os.path.join(d, 'ref.obj')), os.path.basename(meta['c2dll'])))
        if not ok and log:
            print(log[-800:])
        shutil.rmtree(w1, ignore_errors=True)
        shutil.rmtree(w2, ignore_errors=True)
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd')
    p = sub.add_parser('capture')
    p.add_argument('unit')
    p.add_argument('--src')
    p.add_argument('--out')
    p.set_defaults(f=cmd_capture)
    p = sub.add_parser('run')
    p.add_argument('dir')
    p.add_argument('--obj')
    p.add_argument('--score', action='store_true')
    p.add_argument('--fn')
    p.set_defaults(f=cmd_run)
    p = sub.add_parser('verify')
    p.add_argument('units', nargs='+')
    p.set_defaults(f=cmd_verify)
    p = sub.add_parser('cachetest', help='self-test: an edit of a source / header invalidates its saved set')
    p.set_defaults(f=cmd_cachetest)
    try:
        import c2replay_il
        c2replay_il.add_commands(sub, sys.modules[__name__])
    except ImportError:
        pass
    a = ap.parse_args()
    if not a.cmd:
        ap.print_help()
        return 2
    if isinstance(getattr(a, 'dir', None), str):
        refresh(a.dir)
    return a.f(a) or 0


if __name__ == '__main__':
    sys.exit(main())
