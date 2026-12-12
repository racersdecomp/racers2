#!/usr/bin/env python
"""gyscan: decide per unit whether the ORIGINAL object was compiled with /Gy (function-level COMDATs) or without.

    python tools/gyscan.py [--build build] [--out FILE] [--unit name.cpp] [-v]

What separates the two in a linked image (toy-measured with cl 12 / LINK 6, notes/workers/fx8.md):
  no /Gy  every out-of-line extern function, static function and $E initialiser of the unit is in ONE plain .text
          section, in emission order; the pick-any COMDATs of the object (inline functions, in-class bodies, ??_G /
          ??_E / ??_H helpers, adjustor thunks) come AFTER that section, so none sits between two extern functions;
          nothing in the plain section is dropped by /OPT:REF or folded by /OPT:ICF (neither as survivor nor as
          the discarded copy).
  /Gy     pick-any COMDATs are flushed right after the first function that references them (layout_rules C2), so
          they sit BETWEEN the extern functions; identical extern bodies fold.

Evidence columns (per unit, original addresses through the reccmp pairing of the current build):
  GY-ORD   pick-any functions of the object that the original has strictly between two extern functions of the unit
  NG-ORD   pick-any functions that OUR /Gy object emits before some extern function of the unit, but that the original
           has after the unit's last extern function (and before the next unit)
  TRAIL    pick-any functions after the last extern in both (no information, shown for context)
  GY-FOLD  extern functions of the unit that our link folds with another function AND whose body the original does
           not have as a separate copy inside the unit's span (the original folded it too: needs a COMDAT)
  (GY-ORD! / NG-ORD! = the same for compiler-generated helpers (??_G ??_E ??_H ??_I, adjustor thunks), which are
           pick-any whatever the source says; the plain rows depend on our inline / extern kind being right)
  NG-APART extern functions of the unit whose original body is byte-identical (calls normalised) to another original
           function that is also extern-kind in our build: the pair was not folded, so at least one side was not a
           COMDAT
Verdict: GY (any GY-ORD or GY-FOLD and no NG evidence), NOGY (NG-ORD or NG-APART and no GY evidence), CONFLICT (both:
look at the rows), UNDECIDED (no evidence: the unit has no out-of-line pick-any function and no fold candidate).
"""
import argparse
import collections
import csv
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import funcorder as fo  # noqa: E402


def shared_dir():
    s = os.environ.get('LR2_SHARED')
    if s:
        return s
    return os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def orig_exe(shared):
    p = os.environ.get('LR2_ORIG_EXE')
    if p and os.path.exists(p):
        return p
    return os.path.join(shared, 'iso', 'install', 'LEGO Racers 2.exe')


class Image:
    def __init__(self, path):
        self.d = d = open(path, 'rb').read()
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        nsec = struct.unpack_from('<H', d, pe + 6)[0]
        self.base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
        so = pe + 24 + struct.unpack_from('<H', d, pe + 20)[0]
        self.secs = []
        for k in range(nsec):
            o = so + k * 40
            vs, va, rs, rp = struct.unpack_from('<IIII', d, o + 8)
            self.secs.append((self.base + va, max(vs, rs), rp, rs))
        self.lo = self.base
        self.hi = max(a + s for a, s, _p, _r in self.secs)

    def read(self, va, n):
        for a, s, rp, rs in self.secs:
            if a <= va < a + s:
                off = va - a
                return self.d[rp + off:rp + min(off + n, rs)]
        return b''


def canon(img, va, size, md):
    """body with pc-relative call / jump targets outside the function made absolute; trailing padding stripped"""
    b = img.read(va, size)
    out = []
    reloc = False
    for ins in md.disasm(b, va):
        raw = bytes(ins.bytes)
        if raw[0] in (0xe8, 0xe9) and len(raw) == 5:
            t = (ins.address + 5 + struct.unpack('<i', raw[1:])[0]) & 0xffffffff
            if not (va <= t < va + size):
                out.append(b'%c@%08x' % (raw[0], t))
                reloc = True
                continue
        if len(raw) >= 5:
            for k in range(1, len(raw) - 3):
                v = struct.unpack_from('<I', raw, k)[0]
                if img.lo + 0x1000 <= v < img.hi:
                    reloc = True
        out.append(raw)
    c = b''.join(out)
    return c.rstrip(b'\x90\xcc'), reloc


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--build', default='build')
    ap.add_argument('--out')
    ap.add_argument('--unit')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    shared = shared_dir()
    bd = a.build
    order, objs = fo.load_objects(bd)
    msyms = fo.parse_map(os.path.join(bd, 'LEGORacers2.map'))
    name2 = {}
    at = collections.defaultdict(list)
    for addr, n, ob in msyms:
        name2.setdefault(n, (addr, ob))
        at[addr].append(n)
    rc = json.load(open(os.path.join(bd, 'reccmp.json')))['data']
    r2o = {}
    for r in rc:
        if r.get('recomp') and r.get('address'):
            r2o[int(r['recomp'], 16)] = (int(r['address'], 16), r.get('matching') or 0.0)

    # original function table + canonical bodies
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    img = Image(orig_exe(shared))
    ofn = {}
    for row in list(csv.reader(open(os.path.join(shared, 'ghidra_out2', 'functions.csv'))))[1:]:
        try:
            ofn[int(row[0], 16)] = int(row[1])
        except ValueError:
            pass
    body = {}
    groups = collections.defaultdict(list)
    for va, sz in ofn.items():
        if 0 < sz <= 4096:
            c, rel = canon(img, va, sz, md)
            if c:
                body[va] = (c, rel)
                groups[c].append(va)

    # per object: functions in emission order
    units = []
    owner = {}          # orig addr -> (unit, name, kind)
    for b in order:
        if '.dir/src/' not in '/'.join(p for p in fo.link_order(bd) if os.path.basename(p) == b)[:400].replace('\\', '/') \
                and not b.lower().endswith('.cpp.obj'):
            continue
        fns = []
        for s in objs[b]:
            if not fo.is_code(s):
                continue
            k = fo.fn_kind(s)
            if k == 'plain':
                for v, n, st in sorted(s['syms']):
                    fns.append((n, 'init' if n.startswith('_$E') else ('static' if st else 'extern')))
                continue
            if not s['syms']:
                continue
            n = s['syms'][0][1]
            if k == 'fixed':
                kk = 'extern'
            elif k == 'init':
                kk = 'init'
            elif s['sel'] == 2:
                kk = 'pick'
            else:
                kk = 'static'
            fns.append((n, kk))
        units.append((b, fns))

    rows = []
    for b, fns in units:
        u = dict(obj=b, n=len(fns), ext=[], pick=[], fold=[])
        for idx, (n, k) in enumerate(fns):
            m = name2.get(n)
            if not m:
                continue
            addr, ob = m
            shared_addr = len([x for x in at[addr] if not x.startswith('??_E')]) > 1
            o = r2o.get(addr)
            if k in ('extern', 'init', 'static'):
                if shared_addr and k == 'extern':
                    u['fold'].append((idx, n, addr, o[0] if o else None))
                elif o and k in ('extern', 'init'):
                    u['ext'].append((idx, n, o[0]))
                    owner[o[0]] = (b, n, k)
            elif k == 'pick':
                if o and not shared_addr and ob == b:
                    u['pick'].append((idx, n, o[0]))
                    owner.setdefault(o[0], (b, n, k))
        rows.append(u)
    # unit spans in the original, from the extern functions (trim outliers: a function paired far away)
    for u in rows:
        ads = sorted(x[2] for x in u['ext'])
        cl, best = [], []
        for x in ads:
            if cl and x - cl[-1] > 0x3000:
                cl = []
            cl.append(x)
            if len(cl) > len(best):
                best = cl
        ads = best
        u['lo'] = ads[0] if ads else None
        u['hi'] = ads[-1] if ads else None
    spans = sorted((u['lo'], u['obj']) for u in rows if u['lo'])

    def next_lo(hi, obj):
        for lo, ob in spans:
            if lo > hi and ob != obj:
                return lo
        return 0xffffffff

    out = []
    for u in rows:
        ev = collections.defaultdict(list)
        if u['lo']:
            nl = next_lo(u['hi'], u['obj'])
            ext = [x for x in u['ext'] if u['lo'] <= x[2] <= u['hi']]
            for idx, n, o in u['pick']:
                helper = n.startswith(('??_G', '??_E', '??_H', '??_I')) or '@@W' in n
                if u['lo'] < o < u['hi']:
                    ev['GY-ORD!' if helper else 'GY-ORD'].append('%s@%x' % (n, o))
                elif u['hi'] < o < nl:
                    before = [e for e in ext if e[0] > idx]
                    if before:
                        ev['NG-ORD!' if helper else 'NG-ORD'].append('%s@%x(ours before %d externs)' % (n, o, len(before)))
                    else:
                        ev['TRAIL'].append('%s@%x' % (n, o))
            for idx, n, addr, o in u['fold']:
                # does the original keep a separate copy of this body inside the unit span?
                if o is None or o not in body:
                    continue
                c = body[o][0]
                po = max([e[2] for e in ext if e[0] < idx] or [u['lo'] - 1])
                no = min([e[2] for e in ext if e[0] > idx and e[2] > po] or [nl])
                inside = [x for x in groups[c] if po < x < no and x != o and x not in owner]
                if u['lo'] <= o <= u['hi']:
                    # survivor inside the unit: fold evidence only if another extern of this unit shares it
                    mates = [m for m in u['fold'] if m[2] == addr and m[1] != n]
                    if mates and not inside:
                        ev['GY-FOLD'].append('%s@%x(with %s)' % (n, o, mates[0][1]))
                elif not inside:
                    ev['GY-FOLD'].append('%s->%x' % (n, o))
                else:
                    ev['NG-APART?'].append('%s folded in ours to %x; identical body in span at %s' % (
                        n, o, ','.join('%x' % x for x in inside)))
            for idx, n, o in ext:
                if o not in body:
                    continue
                c, rel = body[o]
                tw = [x for x in groups[c] if x != o]
                for t in tw:
                    w = owner.get(t)
                    if w and w[2] == 'extern' and owner.get(o, ('', '', ''))[2] == 'extern':
                        if not rel:
                            u.setdefault('twins', set()).add(w[0])
                        ev['NG-APART' if not rel else 'APART-REL'].append('%s@%x == %s@%x(%s)%s' % (n, o, w[1], t, w[0].replace('.cpp.obj', ''),
                                                                 ' reloc' if rel else ''))
                    elif w is None:
                        ev['APART-UNK'].append('%s@%x == unpaired %x' % (n, o, t))
        u['gy'] = len(ev['GY-ORD!']) * 10 + len(ev['GY-ORD']) + len(ev['GY-FOLD'])
        u['ng'] = len(ev['NG-ORD!']) * 10 + len(ev['NG-ORD']) + len(ev['NG-APART?'])
        out.append((u, None, ev))
    byobj = dict((u['obj'], u) for u, _v, _e in out)
    res = []
    for u, _v, ev in out:
        # a kept-apart pair needs only ONE non-COMDAT side: it counts for this unit unless the unit itself shows /Gy
        # evidence and the twin's unit does not
        ap = len(ev['NG-APART'])
        tw = [byobj[t] for t in u.get('twins', ()) if t in byobj and t != u['obj']]
        if ap and u['gy'] and tw and all(not t['gy'] for t in tw):
            ap = 0
            ev['NOTE'].append('kept-apart pair attributed to the twin unit (this unit has /Gy evidence)')
        elif ap and not u['gy'] and tw and all(not t['gy'] for t in tw):
            ev['NOTE'].append('kept-apart pair: either this unit or the twin unit (%s) is non-COMDAT' % ','.join(
                t['obj'].replace('.cpp.obj', '') for t in tw))
        gy, ng = u['gy'], u['ng'] + ap
        verdict = 'CONFLICT' if gy and ng else 'GY' if gy else 'NOGY' if ng else 'UNDECIDED'
        res.append((u, verdict, ev))
    out = res

    lines = []
    cnt = collections.Counter(v for _u, v, _e in out)
    lines.append('# gyscan: %s' % ', '.join('%s %d' % kv for kv in sorted(cnt.items())))
    lines.append('# unit span externs | GY-ORD GY-FOLD | NG-ORD NG-APART NG-APART? | TRAIL APART-UNK | verdict')
    for u, verdict, ev in sorted(out, key=lambda x: x[0]['lo'] or 0):
        nm = u['obj'].replace('.cpp.obj', '.cpp')
        if a.unit and a.unit != nm:
            continue
        lines.append('%-26s %s-%s ext=%-3d | %2d %2d | %2d %2d %2d | %2d %2d | %s' % (
            nm, '%x' % u['lo'] if u['lo'] else '-', '%x' % u['hi'] if u['hi'] else '-', len(u['ext']),
            len(ev['GY-ORD']) + len(ev['GY-ORD!']), len(ev['GY-FOLD']), len(ev['NG-ORD']) + len(ev['NG-ORD!']),
            len(ev['NG-APART']), len(ev['NG-APART?']),
            len(ev['TRAIL']), len(ev['APART-UNK']), verdict))
        if a.v or a.unit or verdict in ('NOGY', 'CONFLICT'):
            for k in ('GY-ORD!', 'GY-ORD', 'GY-FOLD', 'NG-ORD!', 'NG-ORD', 'NG-APART', 'NG-APART?', 'APART-REL', 'NOTE') + (('TRAIL',) if a.v or a.unit else ()):
                for e in ev[k][:12 if not (a.v or a.unit) else 999]:
                    lines.append('    %-9s %s' % (k, e))
    # every identical-body group the ORIGINAL keeps apart (no relocations, 2+ copies, at least one game function)
    lines.append('')
    lines.append('# identical bodies the original keeps apart (body without relocations): address kind unit name')
    libs = {}
    for addr, n, ob in msyms:
        o = r2o.get(addr)
        if o:
            libs.setdefault(o[0], (ob, n))
    for c, mem in sorted(groups.items(), key=lambda kv: min(kv[1])):
        if len(mem) < 2 or body[mem[0]][1]:
            continue
        own = [owner.get(x) for x in mem]
        if not any(w and w[2] in ('extern', 'pick') for w in own):
            continue
        lines.append('  body %s (%d bytes) x%d' % (c[:12].hex(), len(c), len(mem)))
        for x, w in sorted(zip(mem, own), key=lambda t: t[0]):
            if w:
                gyv = byobj.get(w[0], {})
                lines.append('    %x %-6s %-22s %s%s' % (x, w[2], w[0].replace('.cpp.obj', ''), w[1][:60],
                                                   '  [unit has /Gy evidence]' if gyv.get('gy') else ''))
            else:
                lb = libs.get(x)
                lines.append('    %x %-6s %s' % (x, '?', ('%s %s' % lb)[:90] if lb else 'unpaired'))
    txt = '\n'.join(lines) + '\n'
    if a.out:
        open(a.out, 'w', encoding='utf-8').write(txt)
        print(lines[0])
    else:
        sys.stdout.write(txt)


if __name__ == '__main__':
    main()
