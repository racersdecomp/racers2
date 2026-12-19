#!/usr/bin/env python3
"""poolsweep.py - is a function's operand-order residue an ABSOLUTE-ID tie?  (worker tb1, 2026-11-30, rule X31)

  python tools/poolsweep.py src/unit.cpp 0xADDR [--src FILE] [--var NAME] [--max 32] [--only 1,2,3] [--jobs 4]
  python tools/poolsweep.py src/unit.cpp 0xADDR --measure [--src FILE]

Background (notes/vc6_numbering.md section 11).  c2 numbers every symbol record from ONE counter, 32 ids per pool
(FUN_107079c3); pools are taken on demand by three classes while the function's IL is read: user symbols, the
reader's transient expression records ("k3", one per expression node of the function's own text, recycled only inside
inline expansions) and four fixed ones.  The optimizer's temps come afterwards, so
    temp id = 32 * (pools taken while reading the IL) + ordinal of the value.
The operand-order sort key (rule X16) hashes a temp LEAF as (id << 6) & 0xffff = id mod 1024, a user symbol leaf as
id mod 2048.  Two loads through different optimizer temps (strength-reduced pointers, value temps) are therefore
ordered by their ids mod 1024: when a multiple of 1024 falls between the two ids the order is REVERSED.  Where that
boundary falls depends on the size of the whole function (expression nodes and symbols anywhere in it).

What this tool does: it appends an unreachable block of n statements after a final `return` of the function; each
statement is 32 expression nodes = exactly one more pool = every optimizer temp id + 32, with no other change (same
symbols, same values, same code).  It scores n = 1 .. --max (fscore) and prints which shifts change the function.
  * a shift that RAISES the score: the residue is an absolute-id tie; the original function was that much "larger" or
    (32 - n pools) "smaller" than ours.  Source levers: anything that adds / removes expression nodes or symbols and
    keeps the code (a member spelled out at each use vs through a pointer local = 3 nodes per use, a named local
    that c2 folds = 1 user symbol, ...).  See the rule text for measured costs.
  * no shift changes the score: the residue is not an absolute-id tie (look at ids mod 8 / mod 4, rule X16 / X17).
--measure prints the pool counts of the function as it is (user / k3 / fixed, fill of the last k3 pool).
--measure --variant SPEC [--names ..] (op55): the same for the base and each variant of an fscore-style spec, i.e. the
k3 cost of candidate source forms (which ones move the pool count without changing code: score them with fscore).
Caveat (op55): the shift n of the sweep is NOT always n pools (the front end folds the constant products; 0x46dcd0:
n = 1, 2, 3 gave +0, +2, +33 records), so confirm a hit with --measure on `--emit n` output.
--var NAME: an int variable or parameter that the function already references BEFORE the block (default: its first
int parameter; with none the block declares its own local = one extra user symbol, numbered last).  The block is a
search device only: never land it.
"""
import argparse
import os
import re
import subprocess
import sys
import tempfile
import shutil

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

POOL_MADE = 0x107079c3      # FUN_107079c3: a 32-record pool is numbered (counter DAT_1079bc4c)
K3_TAKEN = 0x10702aff       # return address inside FUN_10702af5: a reader transient record was taken (eax, id at +0x1c)
VN_TEMP = 0x10707ec6        # first pool whose chain holds this = the optimizer's first temp pool
PRIMES = (3, 5, 7, 9, 11, 13, 17, 19, 23, 29, 31)
OWN = 'poolsweepLocal'


def find_function(text, addr):
    """(start, end) character span of the function body's closing brace line for the annotated address."""
    m = re.search(r'^// FUNCTION: LEGORACERS2 0x0*%x\s*$' % addr, text, re.M | re.I)
    if not m:
        sys.exit('no // FUNCTION: annotation for %#x' % addr)
    o = re.compile(r'^\{\s*$', re.M).search(text, m.end())
    c = re.compile(r'^\}\s*$', re.M).search(text, o.end())
    return m.start(), o.start(), c.start()


def dead_block(var, n, has_return):
    out = '' if has_return else '\treturn;\n'
    if var == OWN:
        out += '\tint %s;\n' % OWN
    for k in range(n):
        out +='\t%s = %s;\n' % (var, ' + '.join('%s * %d * %d' % (var, k + 2, p) for p in PRIMES))
    return out


def variant_text(text, addr, var, n):
    s, o, c = find_function(text, addr)
    body = text[o:c]
    last = [l.strip() for l in body.splitlines() if l.strip()][-1]
    sig = text[s:o]
    has_return = last.startswith('return')
    ctor = re.search(r'(\w+)::~?\1\s*\(', sig)   # constructors / destructors return nothing either (g10x)
    if not has_return and not ctor and not re.search(r'^\s*(?:inline\s+|static\s+)*void\s', sig.split('\n', 1)[1] if '\n' in sig else sig, re.M):
        sys.exit('function does not end in a return statement and is not void: cannot append an unreachable block')
    if var is None:
        pm = re.search(r'\(\s*(?:const\s+)?(?:unsigned\s+)?int\s+(\w+)|,\s*(?:unsigned\s+)?int\s+(\w+)', sig)
        var = (pm.group(1) or pm.group(2)) if pm else OWN   # OWN: one extra user symbol, declared last
    return text[s:c], text[s:c] + dead_block(var, n, has_return), var


def measure(unit, addr):
    import tiepredict as tp
    name, cls = tp.fn_filter(os.path.abspath(unit), '%#x' % addr)
    dbg = tp.build_dbg()
    os.makedirs(os.path.join(ROOT, 'build', 'tiepredict'), exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='poolsweep-', dir=os.path.join(ROOT, 'build', 'tiepredict'))
    open(os.path.join(tmp, 'bp.txt'), 'w').write('%x [ecx+0x18]+0:24\n%x abs+0x1079bc4c:1 esp+0:48\n%x eax+0x1c:1\n'
                                                 % (tp.FN_START, POOL_MADE, K3_TAKEN))
    log = os.path.join(tmp, 'log.txt')
    env = dict(os.environ)
    env['DBG_OUT'] = log
    env['INCLUDE'] = os.path.join(tp.SHARED, 'tools', 'msvc600-sp5', 'VC98', 'Include')
    env['PATH'] = tp.BIN + os.pathsep + env.get('PATH', '')
    cmd = [dbg, os.path.join(tmp, 'bp.txt'), os.path.join(tp.BIN, 'cl.exe'), '/nologo', '/c'] + tp.flags() + \
        ['/I' + os.path.join(ROOT, 'src'), '/Fo' + os.path.join(tmp, 'u.obj'), os.path.abspath(unit)]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=900)
    if not os.path.exists(log):
        sys.exit('no log: %s %s' % (r.stdout, r.stderr))
    cur, inside, res = '?', False, None
    cnt = {'user': 0, 'k3': 0, 'fixed': 0}
    ids = set()
    for line in open(log, encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        a = int(head[1], 16)
        ds = [tp.words(p.partition(':')[2]) for p in parts[1:]]
        if a == tp.FN_START:
            cur = tp.dstr(ds[0]) if ds else '?'
            inside = tp.fn_match((name, cls), cur)
            continue
        if not inside or res:
            continue
        if a == POOL_MADE:
            chain = [w for w in (ds[1] if len(ds) > 1 else []) if 0x10700000 <= w < 0x107b0000]
            if VN_TEMP in chain:
                last = max(i // 32 for i in ids) * 32 if ids else 0
                res = (ds[0][0], dict(cnt), len(ids), len([i for i in ids if i >= last]))
                continue
            cnt['k3' if 0x10701850 in chain[:1] else 'user' if 0x107018bb in chain[:1] else 'fixed'] += 1
        elif a == K3_TAKEN and ds and ds[0]:
            ids.add(ds[0][0])
    shutil.rmtree(tmp, ignore_errors=True)
    if not res:
        sys.exit('function not found in the compile log (annotation / name filter?)')
    base, cnt, n, fill = res
    return ('first optimizer temp id %#x = 32 * %d pools (user %d, k3 %d, fixed %d); k3 records high-water %d, '
            '%d of 32 used in the last k3 pool (+%d nodes = one more pool, -%d = one fewer)'
            % (base, base // 32, cnt['user'], cnt['k3'], cnt['fixed'], n, fill, 33 - fill, fill))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('addr')
    ap.add_argument('--src', help='score this copy of the unit instead of src/<unit>')
    ap.add_argument('--var', help='int lvalue already referenced by the function (default: first int parameter)')
    ap.add_argument('--max', type=int, default=32, help='largest shift in pools (ids mod 1024 repeat after 32)')
    ap.add_argument('--only', help='comma list of shifts instead of 1..max')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--measure', action='store_true', help='print the pool counts of the function and stop')
    ap.add_argument('--emit', type=int, help='write the variant with this shift to stdout and stop')
    ap.add_argument('--variant', help='with --measure: fscore-style spec (VARIANTS = {name: [(old, new[, count])]}); '
                    'measure the base and every variant (or --names) = the k3 cost of each source form (op55)')
    ap.add_argument('--names', nargs='*', help='with --variant: only these variants')
    a = ap.parse_args()
    addr = int(a.addr, 16)
    src = a.src or a.unit
    if a.measure and a.variant:
        import runpy
        V = runpy.run_path(a.variant)['VARIANTS']
        text = open(src, 'rb').read().decode('latin-1').replace('\r\n', '\n')
        scratch = os.path.join(ROOT, 'build', 'poolsweep')
        os.makedirs(scratch, exist_ok=True)
        for nm in ['base'] + (a.names or list(V)):
            t = text
            for e in (V[nm] if nm != 'base' else []):
                cnt = e[2] if len(e) == 3 else 1
                if t.count(e[0]) < 1:
                    sys.exit('%s: text not found: %r' % (nm, e[0][:60]))
                t = t.replace(e[0], e[1], cnt if cnt else -1)
            p = os.path.join(scratch, 'measure_%s_%s' % (nm, os.path.basename(src)))
            open(p, 'w', encoding='latin-1', newline='\n').write(t)
            print('%-16s %s' % (nm, measure(p, addr)), flush=True)
            os.remove(p)
        return
    if a.measure:
        print(measure(src, addr))
        return
    text = open(src, 'rb').read().decode('latin-1').replace('\r\n', '\n')
    if a.emit:
        old, new, var = variant_text(text, addr, a.var, a.emit)
        sys.stdout.write(text.replace(old, new, 1))
        return
    ks = [int(x) for x in a.only.split(',')] if a.only else list(range(1, a.max + 1))
    scratch = os.path.join(ROOT, 'build', 'poolsweep')
    os.makedirs(scratch, exist_ok=True)
    spec = os.path.join(scratch, 'spec_%x.py' % addr)
    var = None
    with open(spec, 'w', encoding='latin-1', newline='\n') as f:
        f.write('VARIANTS = {}\n')
        for k in ks:
            old, new, var = variant_text(text, addr, a.var, k)
            f.write('VARIANTS[%r] = [(%r, %r)]\n' % ('k%02d' % k, old, new))
    cmd = [sys.executable, os.path.join(ROOT, 'tools', 'fscore.py'), '%#x' % addr, '--variant', spec, '--jobs', str(a.jobs)]
    if a.src:
        cmd += ['--src', a.src]
    else:
        cmd += ['--unit', os.path.basename(a.unit)]
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)
    rows = {}
    base = None
    for line in (r.stdout or '').splitlines():
        m = re.match(r'\s*(k\d+)\s+0x[0-9a-f]+\s+([0-9.]+)%.*?base\s+([0-9.]+)%', line)
        if m:
            rows[int(m.group(1)[1:])] = float(m.group(2))
            base = float(m.group(3))
        elif re.match(r'\s*(k\d+)\s+0x[0-9a-f]+\s+PERFECT', line) or 'PERFECT' in line and re.match(r'\s*k\d+', line):
            rows[int(re.match(r'\s*k(\d+)', line).group(1))] = 100.0
    if not rows:
        sys.exit('no scores parsed from fscore:\n%s\n%s' % (r.stdout[-2000:], r.stderr[-2000:]))
    print('%s %#x: block assigns `%s`; base %s' % (os.path.basename(src), addr, var, base))
    run = []
    for k in sorted(rows):
        run.append('%+d:%s' % (k, ('%.2f' % rows[k]) + ('*' if base is not None and rows[k] > base else '')))
    for i in range(0, len(run), 8):
        print('  ' + '  '.join(run[i:i + 8]))
    if base is not None:
        up = [k for k in sorted(rows) if rows[k] > base]
        chg = [k for k in sorted(rows) if rows[k] != base]
        if up:
            best = max(rows.values())
            print('ABSOLUTE-ID TIE: pool shifts %s raise the score (best %.2f at %s); every optimizer temp id +32 per pool.'
                  % (','.join('%+d' % k for k in up), best, ','.join('%+d' % k for k in up if rows[k] == best)))
            print('  temp-leaf keys repeat every 32 pools (ids mod 1024); user-symbol leaves every 64 (mod 2048).')
        elif chg:
            print('pool shifts change the code but none raises the score (changed at %s).' % ','.join('%+d' % k for k in chg))
        else:
            print('NOT an absolute-id tie: no pool shift changes the function.')
            print('  (op232: not a proof. The shift moves ids 32 at a time; two keys a few ids apart can skip the 0x10000 wrap at'
                  ' every step, 0x4d9b70. Check the [hash] compares of tiepredict --temps.)')


if __name__ == '__main__':
    main()
