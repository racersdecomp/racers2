#!/usr/bin/env python
"""ildec.py - DECISION DISTANCE of a c2 replay (fx6, 2026-11-29): tools/decdist.py's measure without a source compile.

Used by tools/ilsolve.py `--score decisions`; also a command:

  python tools/ildec.py unit.cpp:0xADDR[@variant.cpp]        # distance of the current source (or a variant file)

One measure = one c2 run of a saved c2replay set (edited IL files allowed) under the reglog breakpoint logger, with
`-FAs -Fa` added so c2 also writes its listing (c2 writes the listing itself: +0 runs). From the log and the listing:

  E  local-pass cursor EVENTS: changes of the (original - ours) rotation offset over the mapped round-robin temps
     (= the forced `cursor K I` decisions tools/localwhatif.py would need)                       [decdist E]
  D  mapped local temps (any path) in another scratch register than the original's               [decdist D]
  G  callee-saved register ASSIGNMENTS that differ: distinct (ours -> original) pairs over ebx esi edi ebp at
     instructions aligned with every register masked (a swapped pair counts 2; `this` in ebx for edi with
     nothing else moved counts 1). The global-pass residue decdist did not count.
  GI aligned instructions holding such a pair (size of the residue, tie-break only)
  U  runs of instructions that do not align at all (structure / scheduling decisions; one run = one decision)
  lost  mapped rr temps fewer than the reference measure (the value left the scratch registers: not comparable)

  dist = E + G + U             (lower = closer; 0 with bytes < 100 = residue outside these passes: slots, constants;
                                `lost` is reported and breaks ties only: at a real fix the mapping often changes too)

The scalar is a count of DECISIONS still wrong, not of bytes: an edit that realises one of two twin events, or that
moves `this` to the original's register while the push pattern still differs, lowers it although the byte score
falls. Limits: as decdist (only temps the listing mapping can pair); G / U are listing based.
"""
import difflib
import json
import os
import re
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

SCR = ['eax', 'ecx', 'edx']
CS = ('ebx', 'esi', 'edi', 'ebp')
PARENT = {'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp',
          'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx',
          'dl': 'edx', 'dh': 'edx', 'dx': 'edx'}
REG = re.compile(r'\b(e[a-d]x|e[sd]i|ebp|[a-d][lhx]|[sd]i|bp)\b')
LISTARGS = ['-FAs', '-Fau.asm']
_mods = {}


def mods():
    if not _mods:
        import reglog as rl
        import regwhy as rw
        import localwhy as lw
        import tiepredict as tp
        _mods.update(rl=rl, rw=rw, lw=lw, tp=tp)
    return _mods


def bp_text():
    m = mods()
    return '%x [ecx+0x18]+0:24\n' % m['tp'].FN_START + m['rl'].bp_lines().replace(';', '\n') + '\n'


def patch_set(d):
    """make the saved set's c2 run write its listing (idempotent)"""
    p = os.path.join(d, 'meta.json')
    meta = json.load(open(p))
    if LISTARGS[1] not in meta['c2args']:
        meta['c2args'] = list(meta['c2args']) + LISTARGS
        json.dump(meta, open(p, 'w'))


def norm3(t):
    """instruction text with EVERY general register masked (alignment key for the callee-saved comparison)"""
    lw = mods()['lw']
    t = t.lower()
    t = re.sub(r'[_$][\w$]*\[esp[^\]]*\]', 'S', t)       # MASM names of stack objects: _p_out$[esp+16], _v$123[esp+28]
    t = re.sub(r'\[esp[^\]]*\]', 'S', t)                 # frame offsets move with the push pattern
    # callee-saved registers BEFORE norm2 (it strips the blanks the word boundaries need); ebp as a frame base stays
    t = re.sub(r'\b(ebx|esi|edi|bl|bh|bx|si|di)\b', 'eax', t)
    t = re.sub(r'(?<!\[)ebp', 'eax', t)
    t = lw.norm2(t)
    # dec1: the original's disassembly prints 32-bit immediates unsigned (4294967295), c2's listing signed (-1)
    t = re.sub(r'(?<![\w-])(\d{10})\b', lambda m: str(int(m.group(1)) - (1 << 32))
               if (1 << 31) <= int(m.group(1)) < (1 << 32) else m.group(1), t)
    return t.replace('[STK]', 'S')


def regs_of(t):
    t = t.lower()
    t = re.sub(r'\[esp[^\]]*\]', '', t)
    return [PARENT.get(r, r) for r in REG.findall(t)]


def global_part(oi, ui):
    a = [norm3(x['text']) for x in oi]
    b = [norm3(x['text']) for x in ui]
    sm = difflib.SequenceMatcher(a=a, b=b, autojunk=False)
    pairs, gi, runs = {}, 0, 0
    for tag, a0, a1, b0, b1 in sm.get_opcodes():
        if tag != 'equal':
            runs += 1
            if os.environ.get('ILDEC_DEBUG'):
                print('  U run: orig %s | ours %s' % ([x for x in a[a0:a1]], [x for x in b[b0:b1]]))
            continue
        for k in range(a1 - a0):
            ro, ru = regs_of(oi[a0 + k]['text']), regs_of(ui[b0 + k]['text'])
            if len(ro) != len(ru):
                continue
            hit = False
            for x, y in zip(ro, ru):
                if x != y and (x in CS or y in CS):
                    pairs[(y, x)] = pairs.get((y, x), 0) + 1
                    hit = True
            gi += hit
    # a pair seen once among many agreeing sites is alignment noise (push / pop order): keep pairs seen twice, or
    # every pair when nothing is seen twice
    strong = {p: n for p, n in pairs.items() if n >= 2} or pairs
    return strong, gi, runs


class Dec:
    """decision distance for one function; `ref` = the first measure (mapped-temp count for `lost`)"""

    def __init__(self, addr, decorated, src_text):
        m = mods()
        self.addr, self.dec = addr, decorated
        self.oi = m['rw'].parse_orig(addr)
        self.line0 = m['lw'].header_end(src_text, addr)
        self.ref_mapped = None
        self.dbg = m['tp'].build_dbg()

    def body(self, asm):
        a = open(asm, errors='replace').read()
        m = re.search(r'^%s\s+PROC NEAR.*?$(.*?)^%s\s+ENDP' % (re.escape(self.dec), re.escape(self.dec)), a,
                      re.M | re.S)
        return m.group(1) if m else None

    def measure(self, logdir, asm):
        """logdir holds log.txt of the run, asm = the listing c2 wrote -> dict or None"""
        m = mods()
        rl, rw, lw = m['rl'], m['rw'], m['lw']
        body = self.body(asm)
        if body is None or not os.path.exists(os.path.join(logdir, 'log.txt')):
            return None
        fns = rl.parse(logdir, (self.dec, None))
        if not fns:
            return None
        fn = fns[0]
        ui = rw.parse_ours(body)
        ud, u2o, full = lw.pair_listings(self.oi, ui)
        defs = lw.local_defs(fn)
        lw.map_defs(defs, ui, ud, u2o, self.line0)
        rr = [x for x in defs if x['path'] == 'rr']
        mapped = [x for x in rr if x['orig'] in SCR and x['reg'] in SCR]
        events, prev = 0, 0
        for x in mapped:
            o = (SCR.index(x['orig']) - SCR.index(x['reg'])) % 3
            events += o != prev
            prev = o
        diff = sum(1 for x in defs if x['orig'] in SCR and x['reg'] in SCR and x['orig'] != x['reg'])
        pairs, gi, runs = global_part(self.oi, ui)
        if self.ref_mapped is None:
            self.ref_mapped = len(mapped)
        lost = max(0, self.ref_mapped - len(mapped))
        r = dict(E=events, D=diff, G=len(pairs), GI=gi, U=runs, lost=lost, rr=len(rr), mapped=len(mapped),
                 pairs=' '.join('%s>%s' % p for p in sorted(pairs)))
        r['dist'] = events + len(pairs) + runs
        return r

    def run(self, d, files=None, tag='dec'):
        """one logged c2 run of saved set d (patched by patch_set) -> (rc, obj path or None, measure or None,
        work dir: the caller removes it)"""
        import c2replay as C
        lg = os.path.join(d, 'lg-%s-%d' % (tag, os.getpid()))
        shutil.rmtree(lg, ignore_errors=True)
        os.makedirs(lg)
        bp = os.path.join(lg, 'bp.txt')
        open(bp, 'w').write(bp_text())
        asm = os.path.join(d, 'u.asm')
        if os.path.exists(asm):
            os.remove(asm)
        rc, obj, out, wd = C.run(d, files=files, tag=tag, wrap=[self.dbg, bp],
                                 env_extra={'DBG_OUT': os.path.join(lg, 'log.txt')}, timeout=300)
        res = None
        try:
            if rc == 0 and obj and os.path.exists(asm):
                try:
                    res = self.measure(lg, asm)
                except Exception as e:  # pylint: disable=broad-except
                    res = None
                    self.last_err = repr(e)
        finally:
            shutil.rmtree(lg, ignore_errors=True)
        return rc, obj, res, wd


def fmt(r):
    if not r:
        return 'dec=?'
    return 'dec=%d (E%d D%d G%d[%s] GI%d U%d%s)' % (r['dist'], r['E'], r['D'], r['G'], r['pairs'], r['GI'], r['U'],
                                                   ' LOST%d' % r['lost'] if r['lost'] else '')


def main():
    import argparse
    import tempfile
    import c2replay as C
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('specs', nargs='*', help='unit.cpp:0xADDR[@variant.cpp]')
    ap.add_argument('--selftest', action='store_true',
                    help='measure 0x44c4f0 and 0x4be5e0 (ilsolve --score decisions once failed on both: "function not '
                         'in the log / listing"); exit 1 if either measure is None')
    a = ap.parse_args()
    if a.selftest:
        a.specs = ['src/legowheel.cpp:0x44c4f0', 'src/rendergroupcache.cpp:0x4be5e0']
    if not a.specs:
        ap.error('give a spec or --selftest')
    bad = 0
    for spec in a.specs:
        m = re.match(r'^([^:]+):(0x[0-9a-fA-F]+)(?:@(.+))?$', spec)
        unit, fnaddr, src = m.group(1), m.group(2), m.group(3)
        base = os.path.join(os.path.dirname(HERE), 'build', 'ildec')
        os.makedirs(base, exist_ok=True)
        d = tempfile.mkdtemp(prefix='d-', dir=base)
        try:
            C.capture(unit, src, out=d, quiet=True)
            patch_set(d)
            import c2replay_mut as M
            u = M.Full(d).u
            frec = u.find(fnaddr)
            text = open(src or u.meta['real'], errors='replace').read()
            dc = Dec(int(fnaddr, 16), frec.f['name'], text)
            rc, obj, r, _ = dc.run(d)
            print('%s %s rc=%s %s' % (fnaddr, frec.f['name'], rc, fmt(r)))
            if r is None:
                print('FAIL: decision measure failed (%s)' % getattr(dc, 'last_err', 'function not in the log / listing'))
                bad += 1
        finally:
            shutil.rmtree(d, ignore_errors=True)
    return 1 if bad else 0


if __name__ == '__main__':
    import sys
    sys.exit(main())
