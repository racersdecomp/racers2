#!/usr/bin/env python
"""ilmeasure.py - compile one unit text through the c2replay capture (front end + real back end, ~1-3 s) and read the
IL + code bytes of chosen functions (deep1-ilinv; library for ilcorpus.py and ilinv.py, was measure.py).

  python tools/ilmeasure.py UNIT.cpp 0xADDR [0xADDR ...] [--src FILE] [--ref SETDIR] [--keep DIR]
  python tools/ilmeasure.py --selftest

measure(unit, text, tag, items) -> {mangled: row} where items = [(mangled, ref)] and ref = a saved set dir (or an
FnIL) to compare against: row = {canon, distance, kinds, explain, digest, keyres_same, nstmts}. The capture lands in
<work>/w/<tag> (work = build/work-ilinv, LR2_WORK overrides) and is deleted afterwards unless keep=DIR (then moved
there). CLI: one capture of src/UNIT (or --src FILE), one line per function (canonical IL hash, code digest,
statements, locals); with --ref also the IL distance and edit kinds against that saved set.
"""
import argparse
import hashlib
import os
import shutil
import sys
import threading
import lr2paths

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-ilinv')
os.makedirs(HERE, exist_ok=True)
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


def capture(unit, text, tag, hdr=None):
    """-> set dir or (None, log)"""
    _init()
    C = _INIT[0]
    d = os.path.join(WORK, tag)
    os.makedirs(WORK, exist_ok=True)
    srcf = d + '.src.cpp'
    hd = None
    if hdr:  # pinned headers (selftest): c2replay copies the headers beside --src into its scratch dir
        hd = d + '.hdr'
        shutil.rmtree(hd, ignore_errors=True)
        shutil.copytree(hdr, hd, ignore=shutil.ignore_patterns('*.cpp', '*.obj'))
        srcf = os.path.join(hd, 'src.cpp')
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
            if hd:
                shutil.rmtree(hd, ignore_errors=True)
        except OSError:
            pass


def release(d):
    D._UNITS.pop(os.path.abspath(d), None)
    shutil.rmtree(d, ignore_errors=True)


def measure(unit, text, tag, items, keep=None, explain=True, save=False, hdr=None):
    d, log = capture(unit, text, tag, hdr)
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


def _read_text(p):
    return open(p, 'rb').read().decode('latin-1')


def _mangled(ref_or_set, addr):
    try:
        return D.mangled_name(D.unit(ref_or_set).meta, addr)
    except LookupError as e:
        sys.exit('ilmeasure: 0x%x: %s (the decorated name comes from the build\'s reccmp pairing)' % (addr, e))


def cli(a):
    unit = os.path.basename(a.unit)
    src = a.src or lr2paths.srcfile(unit)
    if not os.path.exists(src):
        sys.exit('ilmeasure: no source %s' % src)
    if a.ref and not os.path.exists(os.path.join(a.ref, 'meta.json')):
        sys.exit('ilmeasure: --ref %s is not a saved c2replay set (no meta.json)' % a.ref)
    addrs = [int(x, 16) for x in a.addr]
    # names: from the ref set, else from a first capture of the text itself
    tag = 'cli_%d' % os.getpid()
    if a.ref:
        items = [(_mangled(a.ref, x), a.ref) for x in addrs]
        r = measure(unit, _read_text(src), tag, items, keep=a.keep)
    else:
        d, log = capture(unit, _read_text(src), tag)
        if d is None:
            sys.exit('ilmeasure: compile failed\n' + log)
        try:
            items = [(_mangled(d, x), None) for x in addrs]
        finally:
            release(d)
        r = measure(unit, _read_text(src), tag, items, keep=a.keep)
    if r['cf']:
        sys.exit('ilmeasure: compile failed\n' + r['log'])
    for (mg, _), x in zip(items, addrs):
        row = r['fns'].get(mg, {})
        if 'err' in row:
            print('0x%x %s: %s' % (x, mg, row['err']))
            continue
        print('0x%x %s canon %s digest %s stmts %d locals %d%s' % (
            x, mg, row['canon'], row['digest'], row['nstmts'], row['nlocals'],
            ('  distance %.2f kinds %s keyres_same %s' % (row['distance'], ','.join(row.get('kinds', [])) or '-',
                                                          row['keyres_same'])) if 'distance' in row else ''))
    return 0


def selftest():
    """worldrain 0x46d3c0, both sides of the fix pinned from git: measuring the post text against a capture of the
    post text gives distance 0 and the same code digest; the pre text gives distance > 0, kinds include
    named-value-removed (ref = post, so the direction is post -> pre), and another code digest."""
    import iltools_selftest as S
    rd = S.run_dir(HERE, 'ilmeasure')
    pre_src, post_src = S.pin(S.PIN_SLOT_PICK, 'worldrain.cpp', os.path.join(rd, 'src'), near='0x46d3c0')
    ref = D.capture_side(post_src,os.path.join(rd, 'post'))
    mg = _mangled(ref, 0x46d3c0)
    from permuter import coff
    import regscreen as RS
    ref_dig = RS.digest(RS.fn_bytes(coff.Obj(os.path.join(ref, 'ref.obj')), mg))
    rp = measure('worldrain.cpp', _read_text(post_src), 'st_post_%d' % os.getpid(), [(mg, ref)],
                hdr=os.path.dirname(post_src))
    rq = measure('worldrain.cpp', _read_text(pre_src), 'st_pre_%d' % os.getpid(), [(mg, ref)],
                hdr=os.path.dirname(pre_src))
    p, q = rp['fns'].get(mg, {}), rq['fns'].get(mg, {})
    ok1 = not rp['cf'] and p.get('distance') == 0 and p.get('digest') == ref_dig
    ok2 = (not rq['cf'] and (q.get('distance') or 0) > 0 and 'named-value-removed' in q.get('kinds', [])
           and q.get('digest') != ref_dig)
    print('post vs post capture: distance %s digest %s : %s' % (p.get('distance'), 'same' if p.get('digest') == ref_dig
                                                                 else 'DIFFERENT', 'OK' if ok1 else 'FAIL'))
    print('pre vs post capture: distance %s kinds %s digest %s : %s' % (
        q.get('distance'), q.get('kinds'), 'same' if q.get('digest') == ref_dig else 'different', 'OK' if ok2 else 'FAIL'))
    ok = ok1 and ok2
    if ok:
        S.done_dir(rd)
    print('SELFTEST', 'PASS' if ok else 'FAIL (kept %s)' % rd)
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?')
    ap.add_argument('addr', nargs='*')
    ap.add_argument('--src', help='compile this file in place of src/UNIT')
    ap.add_argument('--ref', help='saved c2replay set to compare against (distance / kinds)')
    ap.add_argument('--keep', help='move the capture to this directory')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not (a.unit and a.addr):
        ap.print_help()
        return 2
    return cli(a)


if __name__ == '__main__':
    sys.exit(main())
