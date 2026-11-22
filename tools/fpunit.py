"""fpunit.py unit.cpp [0xADDR ...] [--src DIR] [--all]: compile one unit (scratch, exact build flags, ~2 s), then for
each of its functions (or the ones given) report reccmp score (build vs scratch, permuter scorer) and the x87
expression differences against the original (tools/fporder.py). The loop for float-order fixes (rt5):
edit src/unit.cpp -> fpunit.py unit.cpp -> no fporder lines left and score not lower.
Needs a full build in build/ (tools/cmp.sh) for the scorer and the base objects. By default only functions that
are not 100% in the build are shown; --all shows every one (catches a 100% function that the edit broke).
"""
import os
import builddir, re, subprocess, sys, argparse, json
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import fporder
from permuter import score as pscore

def compile_unit(unit, srcdir, outdir):
    shared = os.environ.get('LR2_SHARED') or os.path.join(os.path.dirname(os.path.dirname(ROOT)), 'lr2')
    cl = os.path.join(shared, 'tools', 'msvc600-sp5', 'VC98', 'Bin', 'CL.EXE')
    vc = os.path.join(shared, 'tools', 'msvc600-sp5', 'VC98')
    env = dict(os.environ)
    env['INCLUDE'] = os.path.join(vc, 'Include') + ';' + os.path.join(vc, 'MFC', 'Include') + ';' + os.path.join(vc, 'ATL', 'Include')
    env['PATH'] = os.path.join(vc, 'Bin') + ';' + os.path.join(shared, 'tools', 'msvc600-sp5', 'Common', 'MSDev98', 'Bin') + ';' + env.get('PATH', '')
    obj = os.path.join(outdir, os.path.splitext(unit)[0] + '.obj')
    cmd = [cl, '/nologo', '/TP', '-I' + os.path.join(ROOT, 'src'), '-I' + os.path.join(shared, 'tools', 'dx8sdk', 'include'),
           '/W3', '/DWIN32', '/D_WINDOWS', '/O2', '/Z7', '/DNDEBUG', '-MT', '/Fo' + obj, '-c', os.path.join(srcdir, unit)]
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    errs = [l for l in r.stdout.splitlines() if ' error ' in l]
    if r.returncode or errs:
        print('\n'.join(errs or r.stdout.splitlines()[-20:]))
        sys.exit('compile failed')
    return obj


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit')
    ap.add_argument('addr', nargs='*')
    ap.add_argument('--src', default=os.path.join(ROOT, 'src'))
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--full', action='store_true')
    a = ap.parse_args()
    fporder.FULL = a.full
    bdir = builddir.default()
    out = os.path.join(bdir, 'fpunit')
    os.makedirs(out, exist_ok=True)
    obj = compile_unit(a.unit, a.src, out)
    text = open(os.path.join(ROOT, 'src', a.unit), errors='replace').read()
    addrs = [int(x, 16) for x in a.addr] or [int(m, 16) for m in re.findall(r'// FUNCTION: LEGORACERS2 (0x[0-9a-f]+)', text)]
    data = {int(e['address'], 16): e for e in json.load(open(os.path.join(bdir, 'reccmp.json')))['data']}
    sc = pscore.Scorer(bdir)
    base_obj = os.path.join(bdir, 'CMakeFiles', 'lr2.dir', 'src', a.unit + '.obj')
    oimg = fporder.ObjImage(obj)
    orig = fporder.Image(os.path.join(os.environ.get('LR2_SHARED') or os.path.join(os.path.dirname(os.path.dirname(ROOT)), 'lr2'),
                                      'iso', 'install', 'LEGO Racers 2.exe'))
    tot = [0, 0]
    for ad in addrs:
        e = data.get(ad)
        if not e or not e.get('recomp'):
            continue
        try:
            t = sc.target_for(ad, base_obj)
        except LookupError as ex:
            t = None
        r = None
        if t is not None:
            try:
                r = sc.score_obj(t, obj)
            except Exception as ex:
                r = None
            mangled = t.mangled
        else:  # the scorer's database does not pair it: fporder only, name from the map
            cands = sc.addr2sym.get(int(e['recomp'], 16), [])
            if not cands:
                print('%#x: no symbol' % ad)
                continue
            mangled = cands[0][0]
        new = r['ratio'] if r else -1
        old = e.get('matching', 0)
        if t is not None and old < 1.0 and os.path.exists(base_obj):  # same scorer on the build's object (scratch paths shift it a bit)
            try:
                old = sc.score_obj(t, base_obj)['ratio']
            except Exception:
                pass
        f = oimg.find(mangled)
        res = None
        if f:
            res = fporder.analyse(orig, None, e, obj=(oimg, f[0], f[1]))
        nd = (len(res['only_orig']) + len(res['only_ours'])) if res else 0
        if old == 1.0 and new == 1.0 and (nd == 0 or not a.all):
            continue
        flag = ' LOST 100%' if old == 1.0 and new < 1.0 else ''
        print('%#x %s: %.2f%% -> %.2f%%%s%s, fp diffs %d' % (ad, e.get('name'), 100 * old, 100 * new,
              ' effective' if r and r['effective'] else '', flag, nd))
        if res:
            for k, v, n, ad2 in res['only_orig']:
                print('   orig %08x %s %s' % (ad2 or 0, k, fporder.short(v, 200)))
            for k, v, n, ad2 in res['only_ours']:
                print('   ours %08x %s %s' % (ad2 or 0, k, fporder.short(v, 200)))


if __name__ == '__main__':
    main()
