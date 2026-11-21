#!/usr/bin/env python
"""c2trace.py - find WHERE the VC6 back end (c2.dll) makes a code-generation decision.

Compile two source variants that differ in one decision under a single-step EIP tracer (tools/c2trace/c2trace.c,
built with the VC6 toolchain on first use), align the two c2.dll instruction traces with GNU diff and print the hunks
where they go different ways, first divergence first, with c2.dll VAs, the deciding instruction and the c2 function
it is in. Method: cmp5 (notes/workers/cmp5.md) found the operand-order comparator FUN_1070f6ae this way.

usage:
  python tools/c2trace.py A.cpp B.cpp [--fn NAME] [--start VA[:HIT]] [--stop VA[:HIT]] [--ret] [--range LO:HI]
  python tools/c2trace.py --selftest

  (default)       trace the whole c2 pass (InvokeCompilerPass until it returns; ~0.5-1 M instructions, ~1 min)
  --fn NAME       trace only while c2 compiles the function whose decorated name contains NAME (marker 0x1071b95b,
                  name at [[ecx+0x18]]); stops when the next function starts. --hit N: the N-th matching function
  --start VA[:N]  start at the N-th execution of VA (hex c2 VA); add --ret if VA is a function entry to stop when it
                  returns, or --stop VA[:N]
  --range LO:HI   record only EIPs in [LO,HI) (default: c2.dll's image). Code outside the range still runs (calls
                  out are skipped at full speed), it is just not recorded or compared
  --max N         stop each trace after N recorded instructions
  --hunks N       how many decision hunks to print (default 12); --all also lists insert/delete hunks
  --names         print the decorated names c2 compiles (to pick --fn)

Both variants are compiled with the project's cl flags (build/CMakeFiles/lr2.dir/flags.make; /Z7 dropped, -I of the
main checkout's src remapped to this tree) plus /c /FAs, as <run>/a/u.cpp and <run>/b/u.cpp under build/c2trace/
(same-length paths: an A-vs-A control gives zero hunks). Extra cl flags: --cl "/Ob1 /DFOO".

Reading the output: a DECISION hunk is one where the two traces continue differently right after a conditional or
indirect branch (both sides changed: GNU diff 'c'); "branch" is that instruction, "in" the c2 function containing it
(shadow call stack over the trace). Pure inserts/deletes are usually the same code run a different number of times
(one more local, one more statement) and are only counted unless --all. 'after ret' hunks are the diff realigning
one callee entered from two call sites: look at the next hunk.
Toolchain: LR2_SHARED from tools/env.sh (or the main checkout next to this worktree). Never copies or writes c2.dll.
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
FN_MARK = 0x1071b95b          # per-function compile start in c2 (ecx = function symbol, [ecx+0x18] = decorated name)
SELFTEST_FN = 0x1070f6ae      # operand rank comparator; cmp at 0x1070f6b4, jb at 0x1070f6b6 (cmp5)
SELFTEST_CMP = 0x1070f6b4
POOL_FNS = {0x107019a7, 0x10701a73, 0x10701a7a, 0x107017eb, 0x1070260e}   # record-pool alloc/free, read by tr1


def shared():
    s = os.environ.get('LR2_SHARED') or ROOT
    if not os.path.isdir(os.path.join(s, 'tools', 'msvc600-sp5')):
        main = os.path.join(os.path.dirname(os.path.dirname(ROOT)), 'lr2')
        if os.path.isdir(os.path.join(main, 'tools', 'msvc600-sp5')):
            return main
        sys.exit('toolchain not found under %s: source tools/env.sh first' % s)
    return s


SHARED = shared()
VC = os.path.join(SHARED, 'tools', os.environ.get('LR2_MSVC', 'msvc600-sp5'), 'VC98')
BIN = os.path.join(VC, 'Bin')
C2 = os.path.join(BIN, 'C2.DLL')


def toolenv():
    env = dict(os.environ)
    env['INCLUDE'] = os.path.join(VC, 'Include')
    env['LIB'] = os.path.join(VC, 'Lib')
    env['PATH'] = BIN + os.pathsep + os.path.join(os.path.dirname(VC), 'Common', 'MSDev98', 'Bin') + os.pathsep + \
        env.get('PATH', '')
    return env


def build_tracer():
    out = os.path.join(ROOT, 'build', 'c2trace')
    os.makedirs(out, exist_ok=True)
    exe = os.path.join(out, 'c2trace.exe')
    src = os.path.join(HERE, 'c2trace', 'c2trace.c')
    if not os.path.exists(exe) or os.path.getmtime(exe) < os.path.getmtime(src):
        r = subprocess.run([os.path.join(BIN, 'cl.exe'), '-nologo', '-O2', '-W3', '-Fe' + exe,
                            '-Fo' + os.path.join(out, 'c2trace.obj'), src], capture_output=True, text=True,
                           env=toolenv(), cwd=out, timeout=300)
        if r.returncode or not os.path.exists(exe):
            sys.exit('cannot build %s:\n%s%s' % (exe, r.stdout, r.stderr))
    return exe


def cl_flags():
    for base in (ROOT, SHARED):
        fm = os.path.join(base, 'build', 'CMakeFiles', 'lr2.dir', 'flags.make')
        if os.path.exists(fm):
            break
    else:
        sys.exit('no build/CMakeFiles/lr2.dir/flags.make: run tools/cmp.sh once')
    t = open(fm).read()
    inc = re.search(r'^CXX_INCLUDES = (.*)$', t, re.M).group(1).split()
    fl = [f for f in re.search(r'^CXX_FLAGS = (.*)$', t, re.M).group(1).split() if f != '/Z7']
    ssrc = os.path.normcase(os.path.join(SHARED, 'src'))
    inc = ['-I' + os.path.join(ROOT, 'src') if os.path.normcase(i[2:]) == ssrc else i for i in inc]
    return fl + inc


class C2Image:
    """c2.dll code bytes + cached capstone decode (read-only)."""

    def __init__(self, path=C2):
        import capstone
        import pefile
        self.pe = pefile.PE(path, fast_load=True)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.size = self.pe.OPTIONAL_HEADER.SizeOfImage
        self.img = self.pe.get_memory_mapped_image()
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.cache = {}
        self.pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXPORT']])

    def export(self, name):
        for e in self.pe.DIRECTORY_ENTRY_EXPORT.symbols:
            if e.name and name in e.name.decode():
                return self.base + e.address
        return None

    def ins(self, va):
        r = self.cache.get(va)
        if r is None:
            off = va - self.base
            got = list(self.md.disasm(bytes(self.img[off:off + 16]), va, 1)) if 0 <= off < self.size else []
            if got:
                i = got[0]
                r = (i.size, i.mnemonic, i.op_str)
            else:
                r = (1, '?', '')
            self.cache[va] = r
        return r

    def kind(self, va):
        _, m, ops = self.ins(va)
        if m == 'call':
            return 'call'
        if m.startswith('ret'):
            return 'ret'
        if m == 'jmp':
            return 'jmp' if re.match(r'^0x[0-9a-f]+$', ops) else 'ijmp'
        if m.startswith('j') or m.startswith('loop'):
            return 'jcc'
        return ''

    def text(self, va):
        _, m, ops = self.ins(va)
        return ('%s %s' % (m, ops)).strip()


def functions(trace, img):
    """Shadow call stack: for each trace index the entry VA of the c2 function executing it (calls out of the
    recorded range return to the next instruction and are not pushed)."""
    fn = [0] * len(trace)
    stack = [trace[0] if trace else 0]
    prev = None
    for k, e in enumerate(trace):
        if prev is not None:
            pk = img.kind(prev)
            if pk == 'call' and e != prev + img.ins(prev)[0]:
                stack.append(e)
            elif pk == 'ret':
                if len(stack) > 1:
                    stack.pop()
                else:
                    stack[0] = e
        fn[k] = stack[-1]
        prev = e
    return fn


def pool_test(img, i2, i1):
    """True for `mov r, [abs]` / `mov r, [idx*4 + abs]` ; `test r, r` ; jcc - the free-list head test of c2's record
    pools (FUN_107019a7, 10701a7a, 107017eb, 1070260e, ...). Two variants with a different number of symbols or
    nodes refill a pool at different moments: these branches differ without any code-generation decision."""
    _, m1, o1 = img.ins(i1)
    _, m2, o2 = img.ins(i2)
    t = re.match(r'^(\w+), (\w+)$', o1)
    if m1 != 'test' or not t or t.group(1) != t.group(2):
        return False
    s = re.match(r'^(\w+), dword ptr \[(?:\w+\*4 \+ )?0x([0-9a-f]+)\]$', o2)
    return m2 == 'mov' and bool(s) and s.group(1) == t.group(1) and img.base <= int(s.group(2), 16) < img.base + img.size


def load(p):
    b = open(p, 'rb').read()
    return list(struct.unpack('<%dI' % (len(b) // 4), b))


def find_diff():
    d = shutil.which('diff')
    if d:
        return d
    for c in (r'C:\Program Files\Git\usr\bin\diff.exe',):
        if os.path.exists(c):
            return c
    sys.exit('GNU diff not found (run from Git Bash)')


def hunks(pa, pb, a, b):
    ta, tb = pa[:-4] + '.txt', pb[:-4] + '.txt'
    for t, x in ((ta, a), (tb, b)):
        with open(t, 'w') as f:
            f.write('\n'.join('%x' % v for v in x) + '\n')
    r = subprocess.run([find_diff(), ta, tb], capture_output=True, text=True)
    res = []
    for line in r.stdout.split('\n'):
        m = re.match(r'^(\d+)(?:,(\d+))?([acd])(\d+)(?:,(\d+))?$', line)
        if not m:
            continue
        i1 = int(m.group(1)); i2 = int(m.group(2) or i1); op = m.group(3); j1 = int(m.group(4)); j2 = int(m.group(5) or j1)
        # 0-based half-open ranges of the differing parts; for 'a' a-range is empty after line i1, for 'd' b-range
        if op == 'a':
            res.append((op, i1, i1, j1 - 1, j2))
        elif op == 'd':
            res.append((op, i1 - 1, i2, j1, j1))
        else:
            i1 -= 1; j1 -= 1
            # GNU diff may start a 'c' hunk with a common run: move the boundary to the real divergence
            while i1 < i2 and j1 < j2 and a[i1] == b[j1]:
                i1 += 1; j1 += 1
            while i1 < i2 and j1 < j2 and a[i2 - 1] == b[j2 - 1]:
                i2 -= 1; j2 -= 1
            if i1 == i2 and j1 == j2:
                continue
            res.append(('a' if i1 == i2 else 'd' if j1 == j2 else 'c', i1, i2, j1, j2))
    return res


def trace_one(exe, d, src, ext, extra, topts, cl_extra):
    os.makedirs(d, exist_ok=True)
    u = os.path.join(d, 'u' + ext)
    shutil.copyfile(src, u)
    out = os.path.join(d, 't.bin')
    cmd = [exe, '-o', out] + topts + ['--', os.path.join(BIN, 'cl.exe'), '/nologo', '/c'] + cl_flags() + cl_extra + \
        ['/Fo' + os.path.join(d, 'u.obj'), '/FAs', '/Fa' + os.path.join(d, 'u.asm'), u]
    env = toolenv()
    env['TMP'] = env['TEMP'] = os.path.join(os.path.dirname(d), 'tmp')
    os.makedirs(env['TMP'], exist_ok=True)
    t0 = time.time()
    r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=os.path.dirname(d), timeout=3600)
    info = [l for l in r.stderr.splitlines() if l.startswith('C2TRACE')]
    errs = [l for l in (r.stdout + r.stderr).splitlines() if re.search(r'error|warning C', l)]
    return out, info, errs, r.returncode, time.time() - t0


def asm_body(p, fn):
    if not os.path.exists(p):
        return ''
    t = open(p, encoding='latin-1').read()
    t = re.sub(r';.*', '', t)
    t = re.sub(r'\n\s*\n', '\n', t)
    if fn:
        m = re.search(r'^(\S*%s\S*)\s+PROC NEAR.*?^\1\s+ENDP' % re.escape(fn), t, re.M | re.S)
        return m.group(0) if m else ''
    return t


def run(a_src, b_src, args, quiet=False):
    exe = build_tracer()
    img = C2Image()
    lo, hi = img.base, img.base + img.size
    if args.range:
        lo, hi = (int(x, 16) for x in args.range.split(':'))
    # record [lo,hi) but single-step all of c2 (calls out of c2 run free to a breakpoint at the return address)
    topts = ['-lo', '%x' % lo, '-hi', '%x' % hi, '-base', '%x' % img.base,
             '-mlo', '%x' % img.base, '-mhi', '%x' % (img.base + img.size)]
    if args.max:
        topts += ['-max', str(args.max)]
    if args.fn:
        topts += ['-fnmark', '%x' % FN_MARK, '-fn', args.fn, '-hit', str(args.hit)]
    elif args.start:
        va, _, n = args.start.partition(':')
        topts += ['-start', va, '-hit', n or '1']
        if args.ret:
            topts += ['-ret']
    else:
        topts += ['-start', '%x' % img.export('InvokeCompilerPass'), '-ret']
    if args.stop:
        va, _, n = args.stop.partition(':')
        topts += ['-stop', va, '-stophit', n or '1']
    if args.names:
        topts += ['-names']
    runs = os.path.join(ROOT, 'build', 'c2trace')
    if args.reuse:                            # re-read the traces of an earlier run (no tracing)
        rd = os.path.abspath(args.reuse)
        ra = (os.path.join(rd, 'a', 't.bin'), ['C2TRACE reused'], [], 0, 0)
        rb = (os.path.join(rd, 'b', 't.bin'), ['C2TRACE reused'], [], 0, 0)
    else:
        old = sorted((os.path.join(runs, p) for p in os.listdir(runs) if p.startswith('run-')), key=os.path.getmtime)
        for p in old[:-6]:                    # traces are MBs each: keep the last few runs
            shutil.rmtree(p, ignore_errors=True)
        rd = os.path.join(runs, 'run-%d-%d' % (os.getpid(), run.n))
        run.n += 1
        ext = os.path.splitext(a_src)[1] or '.cpp'
        cl_extra = args.cl.split() if args.cl else []
        with ThreadPoolExecutor(2) as ex:
            fa = ex.submit(trace_one, exe, os.path.join(rd, 'a'), a_src, ext, None, topts, cl_extra)
            fb = ex.submit(trace_one, exe, os.path.join(rd, 'b'), b_src, ext, None, topts, cl_extra)
            ra, rb = fa.result(), fb.result()
    run.rd = rd
    for tag, r in (('A', ra), ('B', rb)):
        out, info, errs, rc, dt = r
        if not quiet or rc:
            print('%s: %s (%.0f s)' % (tag, '; '.join(i[8:] for i in info if not i.startswith('C2TRACE fn')), dt))
        if args.names:
            for i in info:
                if i.startswith('C2TRACE fn'):
                    print('   ', i[11:])
        for e in errs[:5]:
            print('   ', e)
        if rc:
            sys.exit('%s: tracer exit %d (3 = start never reached, 4 = c2.dll not at its preferred base)' % (tag, rc))
    a, b = load(ra[0]), load(rb[0])
    same_asm = asm_body(os.path.join(rd, 'a', 'u.asm'), args.fn) == asm_body(os.path.join(rd, 'b', 'u.asm'), args.fn)
    hs = hunks(ra[0], rb[0], a, b)
    fa_, fb_ = functions(a, img), functions(b, img)
    cnt = {'a': 0, 'd': 0, 'c': 0}
    for h in hs:
        cnt[h[0]] += 1
    decisions = []
    npool = 0
    for h in hs:
        op, i1, i2, j1, j2 = h
        if i1 == 0:
            continue
        br = a[i1 - 1]
        k = img.kind(br)
        if op == 'c' and k == 'jcc' and i1 >= 3 and pool_test(img, a[i1 - 3], a[i1 - 2]):
            npool += 1
            k = 'pool'
        if op == 'c' and k in ('jcc', 'ijmp', 'call', 'ret', 'pool'):
            decisions.append((h, br, k))
    if not quiet:
        print('trace A %d, B %d instructions in c2 range %08x-%08x; asm %s; hunks: %d changed, %d inserted, '
              '%d deleted' % (len(a), len(b), lo, hi, 'IDENTICAL' if same_asm else 'differs', cnt['c'], cnt['a'],
                              cnt['d']))
        print('run dir: %s' % rd)
        if hs:
            op, i1, i2, j1, j2 = hs[0]
            print('first divergence of any kind: %s at A[%d] B[%d] after %08x %s (in FUN_%08x)' % (
                {'a': 'insert', 'd': 'delete', 'c': 'change'}[op], i1, j1, a[i1 - 1] if i1 else 0,
                img.text(a[i1 - 1]) if i1 else '', fa_[i1 - 1] if i1 else 0))
        shown = 0
        real = [d for d in decisions if d[2] in ('jcc', 'ijmp')]
        print('decision hunks (branch went different ways): %d, first first (%d more are free-list-empty tests of c2 '
              'record pools: allocation-count noise, shown with --all):' % (len(real), npool))
        for (op, i1, i2, j1, j2), br, k in (decisions if args.all else real):
            shown += 1
            if shown > args.hunks:
                break
            tag = {'jcc': 'branch', 'ijmp': 'indirect jump', 'call': 'call', 'ret': 'after ret',
                   'pool': 'pool-empty test'}[k]
            print('#%d A[%d:%d] B[%d:%d] %s %08x %s   in FUN_%08x' % (shown, i1, i2, j1, j2, tag, br, img.text(br),
                                                                     fa_[i1 - 1]))
            print('    A: %s' % ' '.join('%x' % x for x in a[i1:min(i2, i1 + 10)]))
            print('    B: %s' % ' '.join('%x' % x for x in b[j1:min(j2, j1 + 10)]))
        pools = {}
        for (op, i1, i2, j1, j2), br, k in decisions:
            if k == 'pool':
                pools.setdefault((br, fa_[i1 - 1]), 0)
                pools[(br, fa_[i1 - 1])] += 1
        if pools:
            print('hidden pool-empty tests (branch in FUN x count; * = not one of the allocators tr1 checked by hand): ' +
                  ', '.join('%08x in %08x x%d%s' % (br, f, n, '' if f in POOL_FNS else '*')
                            for (br, f), n in sorted(pools.items())))
        if args.all:
            for op, i1, i2, j1, j2 in hs:
                if op == 'c':
                    continue
                shown += 1
                if shown > args.hunks * 3:
                    break
                br = a[i1 - 1] if i1 else 0
                side = b[j1:min(j2, j1 + 10)] if op == 'a' else a[i1:min(i2, i1 + 10)]
                print('   %s A[%d:%d] B[%d:%d] after %08x %s (in FUN_%08x): %s' % (
                    'insert' if op == 'a' else 'delete', i1, i2, j1, j2, br, img.text(br) if br else '',
                    fa_[i1 - 1] if i1 else 0, ' '.join('%x' % x for x in side)))
    return a, b, hs, decisions, fa_, same_asm, img


run.n = 0


SELF_SRC = ('struct S { int f[128]; };\nS* G2();\nextern int g_a[64], g_b[64];\n'
            'void T() { %s g_a[0] = g_b[0] + 3; S* p = G2(); p->f[4] = p->f[0] * p->f[4]; }\n')


def first_load(asm):
    t = open(asm, encoding='latin-1').read()
    t = t[t.find('PROC NEAR'):]
    for l in t.split('\n'):
        m = re.match(r'\s*mov\s+\w+, DWORD PTR \[(\w+)\+?(\d*)\]', l)
        if m:
            return 'f[0] first' if not m.group(2) or int(m.group(2)) == 0 else 'f[4] first'
    return '?'


def selftest(args):
    """cmp5's probe: k dead locals + one arithmetic statement + `p->f[4] = p->f[0] * p->f[4]`. k = 6 vs 7 flips
    which load c2 emits first ((id(p) & 7) > 2 * (id(t) & 3)): the first decision hunk must be the comparator."""
    d = os.path.join(ROOT, 'build', 'c2trace', 'selftest')
    os.makedirs(d, exist_ok=True)
    srcs = []
    for k in (6, 7):
        p = os.path.join(d, 'k%d.cpp' % k)
        open(p, 'w').write(SELF_SRC % ' '.join('int d%d = %d;' % (i, i) for i in range(k)))
        srcs.append(p)
    args.fn = args.fn or '?T@@'
    a, b, hs, decisions, fa, same_asm, img = run(srcs[0], srcs[1], args)
    rd = run.rd
    la, lb = first_load(os.path.join(rd, 'a', 'u.asm')), first_load(os.path.join(rd, 'b', 'u.asm'))
    print('selftest: k=6 -> %s, k=7 -> %s' % (la, lb))
    real = [x for x in decisions if x[2] in ('jcc', 'ijmp')]
    ok = la != lb and real and fa[real[0][0][1] - 1] == SELFTEST_FN and real[0][1] == SELFTEST_CMP + 2
    if real:
        h, br, _ = real[0]
        print('selftest: first decision branch %08x in FUN_%08x (expected the jb after cmp %08x in FUN_%08x)' % (
            br, fa[h[1] - 1], SELFTEST_CMP, SELFTEST_FN))
    print('SELFTEST %s' % ('PASS' if ok else 'FAIL'))
    # A-vs-A control: the same source twice must give no hunk at all (no path/heap noise)
    if args.control:
        args.reuse = None
        _, _, hs2, _, _, _, _ = run(srcs[0], srcs[0], args, quiet=True)
        print('CONTROL A-vs-A: %d hunks %s' % (len(hs2), 'PASS' if not hs2 else 'FAIL'))
        ok = ok and not hs2
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('a', nargs='?')
    ap.add_argument('b', nargs='?')
    ap.add_argument('--fn')
    ap.add_argument('--hit', type=int, default=1)
    ap.add_argument('--start')
    ap.add_argument('--stop')
    ap.add_argument('--ret', action='store_true')
    ap.add_argument('--range')
    ap.add_argument('--max', type=int)
    ap.add_argument('--hunks', type=int, default=12)
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--names', action='store_true')
    ap.add_argument('--cl', help='extra cl flags, one string')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--control', action='store_true', help='with --selftest: also run the A-vs-A noise control')
    ap.add_argument('--reuse', metavar='RUNDIR', help='analyse the traces of an earlier run directory again')
    a = ap.parse_args()
    if a.selftest:
        sys.exit(selftest(a))
    if not a.a or not a.b:
        ap.error('two source files (or --selftest)')
    run(os.path.abspath(a.a), os.path.abspath(a.b), a)


if __name__ == '__main__':
    main()
