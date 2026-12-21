"""shape.py - control-flow SHAPE of a function: PS2 (Metrowerks MIPS) vs the PC original vs our build (ps2x1).

  python tools/ps2/shape.py 0xPCADDR [--ours]      (--ours: also our build's function, from build/lr2.map)

For files without PS2 line tables, the PS2 code can still show the source's control-flow skeleton:
  loops   = backward conditional/unconditional branches (target <= branch)
  cond    = forward conditional branches
  jtab    = indirect jumps (`jr` not via $ra on MIPS; `jmp [reg*4+table]` on x86) = switch jump tables
  calls   = direct calls in order (PS2 demangled; PC addresses resolved to our reccmp names when known)
  ret     = return sites
Read it as evidence for the AUTHOR's loop count, switch-vs-if-chain choice and early returns; MW tail
duplicates and does not unroll, VC6 rotates loops (a `for` becomes test + body + bottom test), so compare loop
COUNTS and jump tables, not branch totals. Derived numbers only; the PS2 bytes stay outside the repo.
"""
import argparse, json, os, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import elf32

ELF = os.path.join((os.environ.get('LR2_PS2_EXTRACT') or (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))) + '-ps2-extract'), 'SLUS_200.42')
EXE = os.path.join((os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))), 'iso', 'install', 'LEGO Racers 2.exe')


def mips_shape(elf, lo, size, names):
    st = dict(loops=0, cond=0, jtab=0, calls=[], ret=0)
    for a in range(lo, lo + size, 4):
        w = struct.unpack('<I', elf.read(a, 4))[0]
        op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
        off = struct.unpack('<h', struct.pack('<H', w & 0xffff))[0]
        tgt = a + 4 + off * 4
        isb = op in (4, 5, 6, 7, 20, 21, 22, 23) or (op == 1 and rt in (0, 1, 2, 3, 16, 17, 18, 19)) or \
            (op == 17 and rs == 8)
        if isb:
            uncond = op == 4 and rs == 0 and rt == 0
            if tgt <= a:
                st['loops'] += 1
            elif not uncond:
                st['cond'] += 1
        elif op == 3:
            t = ((a + 4) & 0xf0000000) | ((w & 0x3ffffff) << 2)
            st['calls'].append(names.get(t, '%#x' % t))
        elif op == 0 and (w & 0x3f) == 8:
            if rs == 31:
                st['ret'] += 1
            else:
                st['jtab'] += 1
        elif op == 0 and (w & 0x3f) == 9:
            st['calls'].append('(indirect)')
    return st


def x86_shape(exe, addr, names):
    out = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'x86dis.py'), exe, 'func', '%#x' % addr, '0x4000'],
                         capture_output=True, text=True).stdout
    st = dict(loops=0, cond=0, jtab=0, calls=[], ret=0)
    for ln in out.splitlines():
        m = re.match(r'([0-9a-f]{8})\s+(\w+)\s*(.*)', ln)
        if not m:
            continue
        a, mn, ops = int(m.group(1), 16), m.group(2), m.group(3)
        t = re.match(r'0x([0-9a-f]+)$', ops.strip())
        if mn.startswith('j') and mn != 'jmp' and t:
            if int(t.group(1), 16) <= a:
                st['loops'] += 1
            else:
                st['cond'] += 1
        elif mn == 'jmp':
            if t and int(t.group(1), 16) <= a:
                st['loops'] += 1
            elif '*4' in ops or '* 4' in ops:
                st['jtab'] += 1
        elif mn == 'call':
            st['calls'].append(names.get(int(t.group(1), 16), ops) if t else '(indirect)')
        elif mn == 'ret':
            st['ret'] += 1
    return st


def fmt(tag, st):
    return '%-8s loops %2d  cond %3d  jtab %d  ret %d  calls %d' % (tag, st['loops'], st['cond'], st['jtab'], st['ret'],
                                                                   len(st['calls']))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addr')
    ap.add_argument('--db', default=os.path.join(ROOT, 'build', 'ps1'))
    ap.add_argument('--calls', action='store_true')
    a = ap.parse_args()
    pcaddr = int(a.addr, 16)
    ps2 = json.load(open(os.path.join(a.db, 'ps2db.json')))
    mt = json.load(open(os.path.join(a.db, 'matches.json')))
    pc = json.load(open(os.path.join(a.db, 'pcdb.json')))
    pf = {f['addr']: f for f in ps2['funcs']}
    pnames = {f['addr']: f['name'] for f in ps2['funcs']}
    cnames = {f['addr']: (f.get('name') or f.get('gname')) for f in pc['funcs']}
    prs = [p for p in mt['pairs'] if p['pc'] == pcaddr]
    if not prs:
        sys.exit('no PS2 pair for %#x' % pcaddr)
    p = prs[0]
    f = pf[p['ps2']]
    elf = elf32.Elf32(ELF)
    s2 = mips_shape(elf, f['addr'], f['size'], pnames)
    s1 = x86_shape(EXE, pcaddr, cnames)
    print('%#x <-> PS2 %s (%s, %s) size %d' % (pcaddr, f['name'], f['file'], p['band'], f['size']))
    print(fmt('PS2', s2))
    print(fmt('PC orig', s1))
    rc = os.path.join(ROOT, 'build', 'reccmp.json')
    ours = os.path.join(ROOT, 'build', 'LEGORacers2.exe')
    if os.path.exists(rc) and os.path.exists(ours):
        for e in json.load(open(rc))['data']:
            if int(e['address'], 16) == pcaddr and e.get('recomp'):
                s3 = x86_shape(ours, int(e['recomp'], 16), {})
                print(fmt('ours', s3) + '   (%.1f%%)' % (100 * e.get('matching', 0)))
    if a.calls:
        print('PS2 calls:', ' | '.join(s2['calls']))
        print('PC  calls:', ' | '.join(str(c) for c in s1['calls']))


if __name__ == '__main__':
    main()
