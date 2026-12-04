"""c2forcepop.py (fsl1, 2026-12-02) - global-colouring what-ifs on a c2replay set (e.g. an ilsolve `sets/<unit>` dir).

  python tools/c2forcepop.py DIR 0xADDR log
        every priority-list INSERTION (FUN_10731d21, ecx = range) and POP (0x1072fdff, esi = range) of the function:
        per-breakpoint hit number, range id (+0x1c), priority (+0x0c), benefit (+0x3c), refs (+0x24), symbol kind
        (4 user variable, 3 optimizer temp, 5 parameter, d constant). Same ids as tools/regprio.py.
  python tools/c2forcepop.py DIR 0xADDR force SITE:HIT:OFF=HEX [...] [--keep]
        SITE ins|pop: at that hit write the 32-bit HEX into the range record at +OFF (c = priority -> list order,
        3c = benefit; negative values as two's complement, e.g. ffffff38 = -200), then score the function against
        the original. --log also prints the insert/pop log of the forced run. --keep copies the object to ./forced.obj (disassemble a function of it with capstone).
  python tools/c2forcepop.py DIR 0xADDR ids [--all]
        (xr21) the RANGE-ID ALLOCATOR of the function in event order: FREE (FUN_10724a85 entry: record pushed on the LIFO
        free list DAT_107ae038, always; edx != 0 first unlinks it from 0x1079d864; caller), REUSE (0x107237ef: FUN_10723758 pops the newest free record and
        keeps its id), NEW (0x10723771: fresh id from DAT_1079d74c), DONE (0x107237e3: the range made, caller), (xr22) for free-walk FREEs (caller 1072f5e5, FUN_1072f55d)
        the constant-hash bucket (ebx - 0x1079d750)/4 and the operand kind byte, plus the
        priority-list INS/POP lines. Each with id, symbol kind/number and the constant value. Shows which piece of a split
        took a recycled id and which a fresh one. --all: every function of the unit (default: only 0xADDR).
Use: test "what would the frame / registers be if range X lost (or won) its register in round 1" without a source
form. A forced record is not checked by c2 (the code stays valid: only the allocator's choice changes).
"""
import os, sys, struct, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import c2replay as C
import c2replay_mut as M
import c2replay_force as F
import c2replay_il as IL

POP = 0x1072fdff
INS = 0x10731d21
FREE = 0x10724a85      # ecx = range record, always pushed on the LIFO free list (edx != 0: unlinked from 0x1079d864 first); [esp] = caller
REUSE = 0x107237ef     # esi = record popped from the free list (old id kept); edi = symbol
NEW = 0x10723771       # free list empty: a fresh record + id follows
DONE = 0x107237e3      # esi = the new range; [esp+8] = caller of FUN_10723758
SYMD = lambda r: '%s+0x1c:1 [%s+0]+4:1 [%s+0]+0x1c:1 [[%s+0]+0x28]+0x18:1 %s+0x28:2' % (r, r, r, r, r)
d, fn, mode = sys.argv[1], sys.argv[2], sys.argv[3]
u = IL.Unit(d)
name = F.fn_name(u, fn)
d2, meta = C.load(d)
bp = os.path.join(d2, 'fp-bp-%d.txt' % os.getpid())
log = os.path.join(d2, 'fp-log-%d.txt' % os.getpid())
with open(bp, 'w') as f:
    f.write('%x [ecx+0x18]+0:24\n' % F.FN_START)
    if mode == 'ids':
        f.write('%x %s esp+0:1 [[ecx+0]+0x28]+8:1\n' % (FREE, SYMD('ecx')))
        f.write('%x %s esp+0:1\n' % (REUSE, SYMD('esi')))
        f.write('%x\n' % NEW)
        f.write('%x %s esp+8:1\n' % (DONE, SYMD('esi')))
        f.write('%x esi+0x1c:1 esi+0xc:1 esi+0x40:1\n' % POP)
        f.write('%x ecx+0x1c:1 ecx+0xc:1 ecx+0x40:1\n' % INS)
    elif mode == 'log':
        f.write('%x esi+0x1c:1 esi+0xc:1 esi+0x3c:1 esi+0x24:1 [esi+0]+4:1 esi+0x28:2\n' % POP)
        f.write('%x ecx+0x1c:1 ecx+0xc:1 ecx+0x3c:1 ecx+0x24:1 [ecx+0]+4:1 ecx+0x28:2\n' % INS)
    else:
        ws = []
        for spec in sys.argv[4:]:
            if spec.startswith('--'):
                continue
            site, hit, rest = spec.split(':')
            off, val = rest.split('=')
            a = POP if site == 'pop' else INS
            ws.append((a, 'w%s:%s+%s=%s' % (hit, 'msi' if a == POP else 'mcx', off, val)))
        lg = {POP: 'esi+0x1c:1 esi+0xc:1 esi+0x3c:1 esi+0x24:1 [esi+0]+4:1 esi+0x28:2',
              INS: 'ecx+0x1c:1 ecx+0xc:1 ecx+0x3c:1 ecx+0x24:1 [ecx+0]+4:1 ecx+0x28:2'}
        for a in (POP, INS):
            items = ([lg[a]] if '--log' in sys.argv else []) + [t for x, t in ws if x == a]
            if items:
                f.write('%x %s\n' % (a, ' '.join(items)))
rc, obj, out, w = C.run(d2, wrap=[F.debugger(C), bp], env_extra={'DBG_OUT': log}, tag='fp', timeout=1800)
ev, wr = F.parse_log(log) if os.path.exists(log) else ([], [])
if mode == 'log' or '--log' in sys.argv:
    cur = None
    for addr, hit, regs, ds in ev:
        if addr == F.FN_START:
            cur = b''.join(struct.pack('<I', x) for x in ds[0]).split(b'\0')[0].decode('latin-1')
        elif addr in (POP, INS) and cur == name:
            r = regs['esi'] if addr == POP else regs['ecx']
            sv = lambda x: x - (1 << 32) if x >> 31 else x
            print(('pop' if addr == POP else 'ins') + ' hit %5d rec %x id %x pri %d ben %d refs %d kind %x blk %x..%x' % (
                hit, r, ds[0][0], sv(ds[1][0]), sv(ds[2][0]), ds[3][0], ds[4][0] & 0xff, ds[5][0], ds[5][1]) + (' avail %x' % ds[6][0] if len(ds) > 6 else ''))
if mode == 'ids':
    cur = None
    allf = '--all' in sys.argv
    sv = lambda x: x - (1 << 32) if x >> 31 else x
    def sd(ds, i):
        idv, kind, num, cval, blk = ds[i][0], ds[i + 1][0] & 0xff, ds[i + 2][0], ds[i + 3][0], ds[i + 4]
        d = ('const %08x' % cval) if kind == 0xd else 'k%x#%x' % (kind, num)
        return 'id %3x %-16s blk %x..%x' % (idv, d, blk[0], blk[1])
    for addr, hit, regs, ds in ev:
        if addr == F.FN_START:
            cur = b''.join(struct.pack('<I', x) for x in ds[0]).split(b'\0')[0].decode('latin-1')
            if allf:
                print('== ' + cur)
            continue
        if cur != name and not allf:
            continue
        if addr == FREE:
            wk = (' bkt %2d opk %x' % ((regs['ebx'] - 0x1079d750) // 4, ds[6][0] & 0xff)) if ds[5][0] == 0x1072f5e5 else ''
            print('FREE  %s caller %x%s%s' % (sd(ds, 0), ds[5][0], wk, '' if regs['edx'] == 0 else ' (edx=%x: unlinked from 0x1079d864 first)' % regs['edx']))
        elif addr == REUSE:
            print('REUSE %s' % sd(ds, 0))
        elif addr == NEW:
            print('NEW')
        elif addr == DONE:
            print('DONE  %s caller %x' % (sd(ds, 0), ds[5][0]))
        elif addr in (POP, INS):
            print('%s   id %3x pri %d k40 %x hit %d' % ('pop' if addr == POP else 'ins', ds[0][0], sv(ds[1][0]), ds[2][0], hit))
if mode not in ('log', 'ids'):
    print('writes', len(wr), 'rc', rc)
    if not rc and obj:
        sc = C.Score()
        ch, others, score = F.judge(C, M, u, name, obj, int(fn, 16), sc)
        print('changed', ch, 'others', others, 'score', score)
        if '--keep' in sys.argv:
            keepo = os.path.abspath('forced.obj')
            shutil.copy(obj, keepo)
            print('kept', keepo)
shutil.rmtree(w, ignore_errors=True)
for p in (bp, log):
    if os.path.exists(p):
        os.remove(p)
