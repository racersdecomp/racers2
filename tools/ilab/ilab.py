"""ilab (worker inv1): compile a standalone test file with the project's cl.exe arguments (front end + back end),
keep the IL, and print per function the front end's inline SIZE field (what the inliner charges, vc6_inlining.md),
the K / parameter fields, symbol records and expression tokens, with deltas against a function named c_base.
The assembly listing goes to build/ilab/TEST.asm: tools/ilab/asmsum.py lists instructions and calls per function
(the candidate-site test in t2_sites.cpp reads the remaining call of I from it).
usage (from the worktree root, after one tools/cmp.sh): python tools/ilab/ilab.py tools/ilab/t1_size.cpp [--all] [--raw FN]
then: python tools/ilab/asmsum.py build/ilab/t2_sites.asm s_"""
import os, sys, re, collections
ROOT = os.getcwd()
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import c2replay as C
import c2replay_il as IL
args = sys.argv[1:]
test = os.path.abspath(args[0])
unit = args[args.index('--unit') + 1] if '--unit' in args else 'random.cpp'
tag = os.path.splitext(os.path.basename(test))[0]
OUT = os.path.join(ROOT, 'build', 'ilab'); os.makedirs(OUT, exist_ok=True)
out = os.path.join(OUT, 'il_' + tag)
asm = os.path.join(OUT, tag + '.asm')
# the capture copies every header beside the source: keep the test alone in a directory
stage = os.path.join(OUT, 'stage_' + tag)
os.makedirs(stage, exist_ok=True)
for f in os.listdir(stage): os.remove(os.path.join(stage, f))
import shutil
shutil.copyfile(test, os.path.join(stage, unit))
d = C.capture(unit, os.path.join(stage, unit), out=out, quiet=True, extra=('/FAs', '/Fa' + asm))
u = IL.Unit(d)
if '--raw' in args:
    fn = args[args.index('--raw') + 1]
    f = u.find(fn)
    print(f.f)
    for a in dir(f):
        if not a.startswith('_'): print('  attr', a, str(getattr(f, a))[:300])
    sys.exit()
base = None
txt = open(asm, errors='replace').read() if os.path.exists(asm) else ''
emitted = set(re.findall(r'^(\S+)\s+PROC NEAR', txt, re.M))
print('%-22s %5s %5s %4s %4s %5s %5s  %s' % ('function', 'SIZE', 'dSIZE', 'K', 'np', 'syms', 'toks', 'calls(ex) / dtoks'))
for f in u.funcs:
    name = f.f['name']
    short = re.sub(r'^\?+([A-Za-z0-9_]+)@.*', r'\1', name)
    p = f.prims
    size, k, n = p[-3][2], p[-2][2], p[-1][2]
    try:
        toks, syms = u.body(f)
    except Exception as e:
        toks, syms = [], []
    ncall = 0
    for t in toks:
        s = str(getattr(t, 'op', t))
        if getattr(t, 'op', None) in (0x33, 0x34, 0x35, 0x36): ncall += 1
    if short == 'c_base': base = (size, len(toks), len(syms))
    d = '' if not base else '%+d' % (size - base[0])
    dt = '' if not base else '%+d toks %+d syms' % (len(toks) - base[1], len(syms) - base[2])
    if '--all' in args or short.startswith(('c_', 'user', 'f_')):
        print('%-22s %5d %5s %4d %4d %5d %5d  %s' % (short[:22], size, d, k, n, len(syms), len(toks), dt))
