#!/usr/bin/env python
"""c2replay_jo.py - show one function's instruction list at EVERY jump-optimiser pass (c2.dll FUN_10735067, run up to
17 times by FUN_10735042) and every cross-jump attempt (FUN_1073d701 / FUN_1073d7fe) with its result (bl3, 2026-12-01).
  python tools/c2replay_jo.py layout DIR --fn NAME|0xADDR [--ops]
  python tools/c2replay_jo.py probe FILE.cpp [--fn NAME] [--ops]
Breakpoints (c2 unpatched, tools/c2replay/c2force.c logger):
  0x10735067  FUN_10735067 entry = start of one pass
  0x1073508e  its instruction walk (esi = instruction record; same record layout as c2replay_blk)
  0x1073d701  cross-jump attempt on the unconditional jump ecx (walks back from the jump and from its target label)
  0x1073d7fe  second attempt (called when FUN_1073d701 returns 0)
  0x107352f9 / 0x10735304  their return values (eax != 0 = changed)
Output per pass: the list (tokens as c2replay_blk: Ln: label, J>Ln jump, C>Ln conditional, RET, '.' runs;
--ops prints every other instruction's opcode as o<hex>), then the cross-jump attempts made in that pass:
  XJ1 Jk>Ln =r   (k = position of the jump in the pass list, r = return value).
"""
import os
import shutil
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import c2replay_blk as B

PASS = 0x10735067
WALK = 0x1073508e
XJ1 = 0x1073d701
XJ2 = 0x1073d7fe
R1 = 0x107352f9
R2 = 0x10735304
XL1 = 0x1073d211
XL2 = 0x1073d2c5
RL1 = 0x10735117
RL2 = 0x10735126
XLC = 0x1073d290   # FUN_1073d211: compare head jump edx with later jump ecx (FUN_1071dfc6) (rm1). Survivor rule: only a copy entered solely by jumps (boundary = jmp/ret) can be deleted; ref list is newest-first, so the survivor is the newest fall-through-entered copy (notes SOTA [ID: XL-SURVIVOR])
XLR = 0x1073d295   # its result (eax != 0 = merged)
XLD = 0x1071e25e   # FUN_1071dfc6 merge: delete the run [ecx .. edx) before jump edx (the LOSING copy) (rm1)
DUMP_ESI = 'esi+0:9 [[esi+0x18]+0x14]+0x32:1'
DUMP_ECX = 'ecx+0:9 [[ecx+0x18]+0x14]+0x32:1'


def run_log(C, d):
    import c2replay_force as F
    d, meta = C.load(d)
    bp = os.path.join(d, 'jo-bp-%d.txt' % os.getpid())
    log = os.path.join(d, 'jo-log-%d.txt' % os.getpid())
    with open(bp, 'w') as f:
        f.write('%x [ecx+0x18]+0:24\n' % B.FN_START)
        f.write('%x\n' % PASS)
        f.write('%x %s\n' % (WALK, DUMP_ESI))
        f.write('%x %s\n' % (XJ1, DUMP_ECX))
        f.write('%x %s\n' % (XJ2, DUMP_ECX))
        f.write('%x\n' % R1)
        f.write('%x\n' % R2)
        f.write('%x ecx+0:9\n' % XL1)
        f.write('%x ecx+0:9\n' % XL2)
        f.write('%x\n' % RL1)
        f.write('%x\n' % RL2)
        f.write('%x\n' % XLC)
        f.write('%x\n' % XLR)
        f.write('%x ecx+0:9 edx+0:9\n' % XLD)
    rc, obj, out, w = C.run(d, wrap=[F.debugger(C), bp], env_extra={'DBG_OUT': log}, tag='jo', timeout=1800)
    ev, _ = F.parse_log(log) if os.path.exists(log) else ([], [])
    same = bool(obj) and C.same_obj(os.path.join(d, 'ref.obj'), obj)
    for p in (bp, log):
        if os.path.exists(p):
            os.remove(p)
    shutil.rmtree(w, ignore_errors=True)
    return rc, same, ev


def per_function(ev):
    """name -> list of passes; pass = {'list': [(esi, rec, tgt)], 'xj': [(kind, esi, tgt, ret)]}"""
    res, cur = {}, None
    for addr, hit, regs, ds in ev:
        if addr == B.FN_START:
            name = b''.join(struct.pack('<I', x) for x in ds[0]).split(b'\0')[0].decode('latin-1')
            cur = res.setdefault(name, [])
        elif cur is None:
            continue
        elif addr == PASS:
            cur.append({'list': [], 'xj': []})
        elif not cur:
            continue
        elif addr == WALK:
            rec = ds[0] if ds else []
            tgt = ds[1][0] if len(ds) > 1 and ds[1] else 0
            cur[-1]['list'].append((regs['esi'], rec, tgt))
        elif addr in (XJ1, XJ2):
            tgt = ds[1][0] if len(ds) > 1 and ds[1] else 0
            cur[-1]['xj'].append(['XJ1' if addr == XJ1 else 'XJ2', regs['ecx'], tgt, None])
        elif addr in (XL1, XL2):
            cur[-1]['xj'].append(['XL1' if addr == XL1 else 'XL2', regs['ecx'], regs['ecx'], None])
        elif addr == XLC and cur[-1]['xj']:
            cur[-1]['xj'][-1].append(('C', regs['ecx'], regs['edx']))
        elif addr == XLD and cur[-1]['xj'] and len(cur[-1]['xj'][-1]) > 4:
            cur[-1]['xj'][-1].append(('D', regs['edx'], ds[0][4] & 0xffff if ds and len(ds[0]) > 4 else 0))
        elif addr == XLR and cur[-1]['xj'] and len(cur[-1]['xj'][-1]) > 4 and cur[-1]['xj'][-1][-1][0] == 'C':
            k, a, b = cur[-1]['xj'][-1][-1]
            cur[-1]['xj'][-1][-1] = (k, a, b, regs['eax'])
        elif addr in (R1, R2, RL1, RL2) and cur[-1]['xj']:
            cur[-1]['xj'][-1][3] = regs['eax']
    return res


def render(p, labels, ops=False):
    def lab(x):
        if x not in labels:
            labels[x] = len(labels) + 1
        return 'L%d' % labels[x]
    out, run, pos, last = [], 0, {}, None
    for i, (esi, rec, tgt) in enumerate(p['list']):
        pos[esi] = i
        if len(rec) < 9:
            continue
        kind, op = rec[2] & 0xff, rec[1]
        tok = None
        if kind == 0x1a:
            tok = lab(esi) + ':'
        elif kind == 0x11:
            tok = ('J>' if rec[8] == 0 and op != 0x18b else 'C>') + (lab(tgt) if tgt else '?')
        elif kind == 0x0f:
            tok = 'RET'
        elif ops:
            tok = 'o%x' % op
        if tok is None:
            run += 1
            continue
        if run:
            out.append('.x%d' % run if run > 1 else '.')
            run = 0
        out.append('%d:%s' % (i, tok) if kind == 0x11 else tok)
        line = rec[4] & 0xffff
        if line and line != last and kind != 0x1a:
            out[-1] += '@%d' % line
            last = line
    if run:
        out.append('.x%d' % run)
    lines = {esi: rec[4] & 0xffff for esi, rec, tgt in p['list'] if len(rec) >= 9}

    def refs(extra):
        o = []
        for x in extra:
            if x[0] == 'C':
                o.append('%s@%s~%s@%s=%s' % (pos.get(x[2], '?'), lines.get(x[2], '?'), pos.get(x[1], '?'),
                                            lines.get(x[1], '?'), x[3] if len(x) > 3 else '?'))
            elif x[0] == 'D':
                o.append('(del %s@%s)' % (pos.get(x[1], '?'), x[2]))
        return (' [head~other: ' + ' '.join(o) + ']') if o else ''
    xs = ['%s %s>%s =%s' % (x[0], pos.get(x[1], '?'), lab(x[2]) if x[2] else '?', x[3]) if x[0].startswith('XJ') else
          '%s at %s =%s%s' % (x[0], lab(x[1]), x[3], refs(x[4:])) for x in p['xj']]
    return ' '.join(out), xs


def cmd_layout(d, fn, ops=False):
    import c2replay as C
    import c2replay_il as IL
    u = IL.Unit(d)
    name = u.find(fn).f['name'] if fn and fn.lower().startswith('0x') else fn
    rc, same, ev = run_log(C, d)
    if rc:
        print('c2 failed rc', rc)
        return 1
    if not same:
        print('WARNING: the logging run did not give the reference object')
    pf = per_function(ev)
    hit = [n for n in pf if (name is None or name in n or (len(n) >= 90 and name.startswith(n)))]
    if not hit:
        print('function not found; compiled:', ' '.join(pf))
        return 1
    for n in hit:
        labels = {}
        print('%s: %d jump-optimiser passes' % (n, len(pf[n])))
        prev = None
        for k, p in enumerate(pf[n]):
            lst, xs = render(p, labels, ops)
            print(' pass %d: %s' % (k + 1, lst if lst != prev else '(same list)'))
            prev = lst
            for x in xs:
                print('    ' + x)
    return 0


def cmd_probe(src, fn=None, ops=False):
    import c2replay as C
    root = os.path.abspath(os.path.join(HERE, '..'))
    out = os.path.join(root, 'build', 'c2replay-jo', os.path.splitext(os.path.basename(src))[0] + '.cpp')
    if os.path.exists(out):
        shutil.rmtree(out)
    r = subprocess.run([sys.executable, os.path.join(HERE, 'c2replay.py'), 'capture', 'random.cpp', '--src',
                        os.path.abspath(src), '--out', out], capture_output=True, text=True)
    if r.returncode:
        print(r.stdout + r.stderr)
        return 1
    return cmd_layout(out, fn, ops)


def main(argv):
    if not argv or argv[0] in ('-h', '--help'):
        print(__doc__)
        return 0
    import argparse
    p = argparse.ArgumentParser()
    p.add_argument('cmd', choices=['layout', 'probe'])
    p.add_argument('target')
    p.add_argument('--fn')
    p.add_argument('--ops', action='store_true')
    a = p.parse_args(argv)
    if a.cmd == 'layout':
        return cmd_layout(a.target, a.fn, a.ops)
    return cmd_probe(a.target, a.fn, a.ops)


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
