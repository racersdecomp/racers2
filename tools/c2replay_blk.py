#!/usr/bin/env python
"""c2replay_blk.py - show the back end's instruction/block order of one function at the tail-duplication pass
(c2.dll FUN_1073663c) of a saved c2replay set, and which `jmp L` that pass MOVES or COPIES (notes/workers/deep5-c.md).

  python tools/c2replay_blk.py layout DIR --fn NAME|0xADDR [--loop 1|2] [--raw]
  python tools/c2replay_blk.py probe FILE.cpp [--fn NAME] [--loop 1|2]   capture a probe source, then layout
  python tools/c2replay_blk.py --selftest

c2 runs unpatched under tools/c2replay/c2force.c (breakpoint logger, no write). Breakpoints:
  0x10736661  loop 1 of FUN_1073663c, once per instruction (esi = instruction record), the list as the pass sees it
  0x10736698  loop 2 (the move / copy loop), once per instruction visited (moves show as skips)
Loop 1 (region push) [R]: for an unconditional `jmp L` followed by a label, L later and not reached by fall-through,
the region between is moved after L's run; the scan resumes at the region's head, so L's run is not visited.
Instruction record [R]: +0 next, +0xc prev, +8 kind byte (0x11 jump, 0x1a label, 0x0f return), +4 opcode,
+0x10 line offset (short), +0x20 = 0 for an unconditional jump, +0x18 operand -> [+0x14] symbol -> [+0x32] the
label's instruction record. Output, one token per instruction in list order:
  Ln:   label n (numbered in first-seen order)      J>Ln  unconditional jump       C>Ln conditional jump
  RET   return                                       .     any other instruction (runs collapsed as .xN)
  @line on the first instruction of each source line change.
The pass reading [R] (FUN_1073663c loop 2): for every unconditional `jmp L`: find the run from L to the first jump /
return; if the run holds no other label AND the instruction before L is an unconditional jump elsewhere (L is not
reached by fall-through), the run is MOVED to the jump's place; otherwise, if the run costs <= 20 units (/O2), it
is COPIED there and L stays. So which epilogue copy is the 'real' one is decided by whether the return label is
reached by fall-through when the first `jmp L` to it is visited.
"""
import os
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

FN_START = 0x1071b95b
LOOP1 = 0x10736661
LOOP2 = 0x10736698
DUMPS = 'esi+0:9 [[esi+0x18]+0x14]+0x32:1'


def run_log(C, d, loop):
    import c2replay_force as F
    d, meta = C.load(d)
    bp = os.path.join(d, 'blk-bp-%d.txt' % os.getpid())
    log = os.path.join(d, 'blk-log-%d.txt' % os.getpid())
    with open(bp, 'w') as f:
        f.write('%x [ecx+0x18]+0:24\n' % FN_START)
        f.write('%x %s\n' % (LOOP1 if loop == 1 else LOOP2, DUMPS))
    rc, obj, out, w = C.run(d, wrap=[F.debugger(C), bp], env_extra={'DBG_OUT': log}, tag='blk', timeout=1800)
    ev, _ = F.parse_log(log) if os.path.exists(log) else ([], [])
    same = bool(obj) and C.same_obj(os.path.join(d, 'ref.obj'), obj)
    for p in (bp, log):
        if os.path.exists(p):
            os.remove(p)
    shutil.rmtree(w, ignore_errors=True)
    return rc, same, ev


def per_function(ev):
    res, cur = {}, None
    for addr, hit, regs, ds in ev:
        if addr == FN_START:
            name = b''.join(struct.pack('<I', x) for x in ds[0]).split(b'\0')[0].decode('latin-1')
            cur = res.setdefault(name, [])
        elif cur is not None:
            rec = ds[0] if ds else []
            tgt = ds[1][0] if len(ds) > 1 and ds[1] else 0
            cur.append((regs['esi'], rec, tgt))
    return res


def render(rows, raw=False):
    seen = {}
    labels = {}
    out = []
    first_pass = []
    for esi, rec, tgt in rows:          # loop 1 visits each instruction once; keep the first pass only
        if esi in seen:
            break
        seen[esi] = 1
        first_pass.append((esi, rec, tgt))
    for esi, rec, tgt in first_pass:
        if len(rec) > 2 and (rec[2] & 0xff) == 0x1a:
            labels.setdefault(esi, len(labels) + 1)

    def lab(p):
        if p not in labels:
            labels[p] = len(labels) + 1
        return 'L%d' % labels[p]
    run = 0
    lastline = None
    for esi, rec, tgt in first_pass:
        if len(rec) < 9:
            continue
        kind = rec[2] & 0xff
        op = rec[1]
        line = rec[4] & 0xffff
        tok = None
        if kind == 0x1a:
            tok = lab(esi) + ':'
        elif kind == 0x11:
            uncond = rec[8] == 0 and op != 0x18b
            tok = ('J>' if uncond else 'C>') + (lab(tgt) if tgt else '?')
        elif kind == 0x0f:
            tok = 'RET'
        if raw:
            out.append('%08x kind %02x op %03x line %d next %08x%s' % (esi, kind, op, line, rec[0],
                                                                    ' -> ' + lab(tgt) if kind == 0x11 else ''))
            continue
        if tok is None:
            run += 1
            continue
        if run:
            out.append('.x%d' % run if run > 1 else '.')
            run = 0
        if line and line != lastline and kind != 0x1a:
            tok += '@%d' % line
            lastline = line
        out.append(tok)
    if run:
        out.append('.x%d' % run)
    return ('\n' if raw else ' ').join(out)


def cmd_layout(d, fn, loop=1, raw=False):
    import c2replay as C
    import c2replay_il as IL
    u = IL.Unit(d)
    name = u.find(fn).f['name'] if fn and fn.lower().startswith('0x') else fn
    rc, same, ev = run_log(C, d, loop)
    if rc:
        print('c2 failed rc', rc)
        return 1
    if not same:
        print('WARNING: the logging run did not give the reference object')
    pf = per_function(ev)
    hit = [n for n in pf if (name is None or name in n)]
    if not hit:
        print('function not found; compiled:', ' '.join(pf))
        return 1
    for n in hit:
        print('%s (loop %d):\n  %s' % (n, loop, render(pf[n], raw)))
    return 0


def cmd_probe(src, fn=None, loop=1):
    import c2replay as C
    root = os.path.abspath(os.path.join(HERE, '..'))
    out = os.path.join(root, 'build', 'c2replay-blk', os.path.splitext(os.path.basename(src))[0] + '.cpp')
    if os.path.exists(out):
        shutil.rmtree(out)
    r = subprocess.run([sys.executable, os.path.join(HERE, 'c2replay.py'), 'capture', 'random.cpp', '--src', os.path.abspath(src), '--out', out], capture_output=True, text=True)
    if r.returncode:
        print(r.stdout + r.stderr)
        return 1
    return cmd_layout(out, fn, loop)


PROBE = r'''struct M { int s; float t; int f; int a; int b; };
extern int g(float); extern void up();
struct V { virtual void a(); virtual void b(); };
extern V* snd[8];
#define ELSE5 else { m->t = t + m->t; if (m->t > 5.0f || (pressed & 1)) { result = 1; m->f = 3; m->a = m->b; } }
#define F(name, ARM1) int name(M* m, float t, int pressed, int axes) { int result = 0; \
  if (m->s != 5) { if (g(t)) { int idx = -1; if (axes & 1) { ARM1 } else if (pressed & 0x202) { idx = 2; \
  if (m->a != 0) { up(); } } if (idx != -1) { V* s = snd[idx]; if (s) s->b(); } } } ELSE5 return result; }
F(blkA, idx = 3;)
F(blkB, idx = m->b;)
'''


def selftest():
    """probe pair: blkA keeps the return block after the then-arm (L reached only by jumps when visited: MOVE),
    blkB has it at the end (the fall-through from the else arm: COPY)."""
    tmp = tempfile.mkdtemp(prefix='blk')
    src = os.path.join(tmp, 'blkprobe.cpp')
    open(src, 'w').write(PROBE)
    import io
    import contextlib
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        rc = cmd_probe(src, 'blk', 2)
    text = buf.getvalue()
    shutil.rmtree(tmp, ignore_errors=True)
    print(text)
    def toks(n):
        lines = text.split('\n')
        for i, line in enumerate(lines):
            if n in line and i + 1 < len(lines):
                return lines[i + 1].split()
        return []
    a, b = toks('blkA'), toks('blkB')
    # blkA: the return run sits in the middle (a label follows the first RET); blkB: the only RET is at the end
    a_mid = 'RET' in a and a.index('RET') + 1 < len(a) and a[a.index('RET') + 1].endswith(':')
    b_end = b.count('RET') == 1 and all(t.startswith('.') for t in b[b.index('RET') + 1:])
    print('blkA return in the middle: %s, blkB return at the end: %s' % (a_mid, b_end))
    ok = rc == 0 and a_mid and b_end
    print('selftest', 'PASS' if ok else 'FAIL')
    return 0 if ok else 1


def main(argv):
    if not argv or argv[0] in ('-h', '--help'):
        print(__doc__)
        return 0
    if argv[0] == '--selftest':
        return selftest()
    import argparse
    p = argparse.ArgumentParser()
    p.add_argument('cmd', choices=['layout', 'probe'])
    p.add_argument('target')
    p.add_argument('--fn')
    p.add_argument('--loop', type=int, default=1)
    p.add_argument('--raw', action='store_true')
    a = p.parse_args(argv)
    if a.cmd == 'layout':
        return cmd_layout(a.target, a.fn, a.loop, a.raw)
    return cmd_probe(a.target, a.fn, a.loop)


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
