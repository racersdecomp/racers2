#!/usr/bin/env python
"""measure.py - compile one unit text through the c2replay capture (front end + real back end, ~1-3 s) and read the
IL + code bytes of chosen functions (deep1-ilinv; library for corpus.py and ilinv.py).

measure(unit, text, tag, items) -> {mangled: row} where items = [(mangled, ref)] and ref = a saved set dir (or an
FnIL) to compare against: row = {canon, distance, kinds, explain, digest, keyres_same, nstmts}. The capture lands in
tools/w/<tag> and is deleted afterwards unless keep=DIR (then moved there).
"""
import hashlib
import os
import shutil
import sys
import threading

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

WORK = os.path.join(HERE, 'w')
_INIT = []
_LOCK = threading.Lock()
_REF = {}


def _init():
    with _LOCK:
        if _INIT:
            return
        import c2replay as C
        prj = C.project()
        env = C.cl_env()
        C.project = lambda: prj
        C.cl_env = lambda: dict(env)
        C.driver(env)
        C.shim(env)
        _INIT.append(C)


def ref_fn(ref, mangled):
    if not isinstance(ref, str):
        return ref
    k = (os.path.abspath(ref), mangled)
    with _LOCK:
        if k not in _REF:
            _REF[k] = D.FnIL(ref, mangled)
        return _REF[k]


def fn_digest(objpath, mangled, cache={}):
    from permuter import coff
    import regscreen as RS
    o = cache.get(objpath)
    if o is None:
        o = coff.Obj(objpath)
        cache.clear()
        cache[objpath] = o
    fb = RS.fn_bytes(o, mangled)
    return None if fb is None else RS.digest(fb)


def capture(unit, text, tag):
    """-> set dir or (None, log)"""
    _init()
    C = _INIT[0]
    d = os.path.join(WORK, tag)
    os.makedirs(WORK, exist_ok=True)
    srcf = d + '.src.cpp'
    open(srcf, 'w', newline='').write(text)
    try:
        C.capture(unit, src=srcf, out=d, quiet=True)
        return d, ''
    except SystemExit as e:
        shutil.rmtree(d, ignore_errors=True)
        return None, str(e)[-800:]
    finally:
        try:
            os.remove(srcf)
        except OSError:
            pass


def release(d):
    D._UNITS.pop(os.path.abspath(d), None)
    shutil.rmtree(d, ignore_errors=True)


def measure(unit, text, tag, items, keep=None, explain=True, save=False):
    d, log = capture(unit, text, tag)
    if d is None:
        return {'cf': True, 'log': log}
    out = {'cf': False, 'fns': {}}
    try:
        from permuter import coff
        o = coff.Obj(os.path.join(d, 'ref.obj'))
        import regscreen as RS
        for mangled, ref in items:
            try:
                F = D.FnIL(d, mangled)
            except Exception as e:  # pylint: disable=broad-except
                out['fns'][mangled] = {'err': repr(e)[:200]}
                continue
            R = ref_fn(ref, mangled) if ref is not None else None
            fb = RS.fn_bytes(o, mangled)
            row = {'canon': F.chash(), 'digest': None if fb is None else RS.digest(fb), 'nstmts': len(F.stmts),
                   'nlocals': len(F.locals), 'keyres': F.residues()}
            if save:
                row['il'] = F.light()
            if R is not None:
                row['distance'] = D.distance(R, F)
                row['loose'] = D.distance(R, F, levels=False)
                row['keyres_same'] = R.residues() == F.residues()
                if explain:
                    ex = D.explain(R, F) if row['distance'] else []
                    row['explain'] = ex
                    row['kinds'] = sorted({e['kind'] for e in ex if e['kind'] != 'keyres'})
            out['fns'][mangled] = row
        if keep:
            shutil.rmtree(keep, ignore_errors=True)
            D._UNITS.pop(os.path.abspath(d), None)
            shutil.move(d, keep)
            d = None
    finally:
        if d:
            release(d)
    return out
