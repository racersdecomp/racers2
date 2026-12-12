#!/usr/bin/env python
"""preevscan.py [0xADDR ...] [--top N] [--min-lost B] [--json OUT] [--build DIR] [--selftest [--after-build DIR]]

Rule INLINE-ARG-PREEVAL (c2tr1, TRACKS INLINE-ARG-PREEVAL): a call reached THROUGH an inline function gets the
inline's parameters assigned (right to left) before the push sequence, so 2-3 argument values sit in eax/ecx/edx
BEFORE the first push of the call. A plain direct call loads each argument just before its own push.

For every call in the ORIGINAL and in OURS this counts the PRE-EVALUATED argument values: pushes of eax/ecx/edx that
come after the call's first push but whose value was written before that first push (window = since the previous
call / block leader). Calls are aligned per function (difflib over the push-count sequence). Rows where the original
has more pre-evaluated arguments than ours at some call = a missing inline layer (a file-local helper doing real
work around that call, HELPER POLICY). Ranked by lost bytes (size * (1 - similarity), build/reccmp.json).

  preevscan.py                 all non-100% functions, ranked
  preevscan.py 0x4c3540 -v     one function, every call listed (orig / ours counts and the call addresses)
  preevscan.py --selftest      0x4c3540 before c2tr1 (flagged: missing > 0) and after (../c2tr1/build: 4 calls
                               with 2+ pre-evaluated args on both sides)
"""
import argparse
import difflib
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import firstdiff as fd  # noqa: E402

SCR = ('eax', 'ecx', 'edx')
SUB = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'eax': 'eax', 'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx', 'ecx': 'ecx',
       'dl': 'edx', 'dh': 'edx', 'dx': 'edx', 'edx': 'edx', 'bl': 'ebx', 'bx': 'ebx', 'ebx': 'ebx', 'si': 'esi',
       'esi': 'esi', 'di': 'edi', 'edi': 'edi'}
NOWRITE = {'push', 'cmp', 'test', 'call', 'fstp', 'fst', 'fistp', 'fist', 'fnstsw', 'fcomp', 'fcom'}


def dest_reg(ins):
    """Scratch register written by ins (first operand), or None. Handles xchg / cdq / div side effects loosely."""
    mn = ins.mn
    if mn in NOWRITE or mn.startswith('j') or mn.startswith('ret'):
        return ()
    if mn == 'cdq':
        return ('edx',)
    if mn == 'rep stosd' or mn.startswith('rep'):
        return ('ecx',)
    if mn == 'fnstsw':
        return ('eax',)
    parts = [p.strip() for p in ins.ops.split(',')]
    if not parts or not parts[0]:
        return ()
    out = []
    r = SUB.get(parts[0])
    if r:
        out.append(r)
    if mn == 'xchg' and len(parts) > 1 and SUB.get(parts[1]):
        out.append(SUB[parts[1]])
    if mn in ('div', 'idiv', 'mul'):
        out += ['eax', 'edx']
    return tuple(out)


FRESH = {'mov', 'movzx', 'movsx', 'lea', 'pop', 'cdq', 'setne', 'sete', 'setl', 'setg', 'setle', 'setge', 'seta',
         'setb', 'setae', 'setbe', 'fnstsw'}


def is_fresh(ins, r):
    """True when ins starts a new value in r (does not read r itself): the start of the argument's def chain.
    Read-modify-write ops on r (and/dec/add/imul r,...) continue the chain and are skipped by the caller."""
    if ins.mn == 'xor' and ins.ops.replace(' ', '') in ('%s,%s' % (r, r),):
        return True
    if ins.mn not in FRESH:
        return False
    if ins.mn == 'cdq':
        return True
    src = ins.ops.split(',', 1)[1] if ',' in ins.ops else ''
    # mov ecx, [ecx+4] reads r: still a fresh value (pointer chase), counts as a fresh def
    return True


def prologue_len(ins):
    k = 0
    while k < len(ins) and k < 8:
        i = ins[k]
        if i.mn == 'push' and i.ops in ('ebp', 'ebx', 'esi', 'edi', 'ecx'):
            k += 1
        elif (i.mn == 'mov' and i.ops == 'ebp, esp') or (i.mn == 'sub' and i.ops.startswith('esp, ')):
            k += 1
        else:
            break
    return k


def call_sites(f):
    """[(call_ins, npush, npre, detail)] for every call with >= 1 push in its window."""
    ins = f.ins
    leaders = set(f.leaders)
    start = prologue_len(ins)
    out = []
    lo = start
    for idx in range(start, len(ins)):
        i = ins[idx]
        if i.va in leaders and idx > lo:
            # a block leader resets the window only if no push is pending since lo
            if not any(x.mn == 'push' for x in ins[lo:idx]):
                lo = idx
        if i.mn != 'call':
            continue
        win = ins[lo:idx]
        lo = idx + 1
        pushes = [k for k, x in enumerate(win) if x.mn == 'push']
        if not pushes:
            out.append((i, 0, 0, ''))
            continue
        fp = pushes[0]
        npre = 0
        regs = []
        for k in pushes[1:]:
            r = SUB.get(win[k].ops)
            if r not in SCR:
                continue
            last = None
            for j in range(k - 1, -1, -1):
                if r in dest_reg(win[j]) and is_fresh(win[j], r):
                    last = j
                    break
            if last is not None and last < fp:
                npre += 1
                regs.append(r)
        out.append((i, len(pushes), npre, ','.join(regs)))
    return out


def load_json():
    jp = os.path.join(fd.BUILD, 'reccmp.json')
    return json.load(open(jp))['data']


def target_name(ins, names):
    if ins.tgt is None:
        return ins.ops
    return names.get(ins.tgt, hex(ins.tgt))


def scan(ent, pe_o, d_o, pe_r, d_r, verbose=False, rstart=None):
    addr = int(ent['address'], 16)
    osz = fd.load_sizes(addr)
    if not osz:
        return None
    if rstart is None:
        rstart = int(ent['recomp'], 16)
    rend = fd.our_end(rstart)
    fo = fd.analyse(pe_o, d_o, addr, addr + osz)
    fr = fd.analyse(pe_r, d_r, rstart, rend)
    co = [c for c in call_sites(fo) if c[1] > 0]
    cr = [c for c in call_sites(fr) if c[1] > 0]
    so = [c[1] for c in co]
    sr = [c[1] for c in cr]
    sm = difflib.SequenceMatcher(a=so, b=sr, autojunk=False)
    rows = []
    miss = 0
    for tag, a0, a1, b0, b1 in sm.get_opcodes():
        if tag == 'equal' or (a1 - a0) == (b1 - b0):
            for k in range(a1 - a0):
                o, r = co[a0 + k], cr[b0 + k]
                d = o[2] - r[2]
                if d > 0:
                    miss += d
                rows.append((o, r, d))
        else:
            for k in range(a0, a1):
                rows.append((co[k], None, None))
            for k in range(b0, b1):
                rows.append((None, cr[k], None))
    return {'addr': addr, 'name': ent.get('name', ''), 'sim': ent.get('matching', 0), 'size': osz,
            'lost': osz * (1 - ent.get('matching', 0)), 'miss': miss,
            'orig_pre': sum(c[2] for c in co), 'ours_pre': sum(c[2] for c in cr),
            'calls': rows}


def fmt_call(c):
    if c is None:
        return '-'
    return '%s push%d pre%d%s' % (hex(c[0].va), c[1], c[2], (' [' + c[3] + ']') if c[3] else '')


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--min-lost', type=float, default=0)
    ap.add_argument('--all', action='store_true', help='include 100%% functions')
    ap.add_argument('-v', '--verbose', action='store_true')
    ap.add_argument('--json')
    ap.add_argument('--all-regs', action='store_true', help='count ebx/esi/edi argument values too (default eax/ecx/edx)')
    ap.add_argument('--build', help='use another build dir (its exe, map and reccmp.json), e.g. a worker worktree build')
    ap.add_argument('--selftest', action='store_true',
                    help='0x4c3540 before (this build, integration without c2tr1) / after (--after-build) c2tr1')
    ap.add_argument('--after-build', default=os.path.join(os.path.dirname(fd.ROOT), 'c2tr1', 'build'))
    a = ap.parse_args()
    global SCR
    if a.all_regs:
        SCR = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi')
    if a.build:
        fd.BUILD = os.path.abspath(a.build)
    pe_o, d_o = fd.load_pe(fd.ORIG_EXE)

    def load_build(bdir):
        fd.BUILD = bdir
        ents = {int(e['address'], 16): e for e in load_json() if e.get('type') == 1}
        pe, d = fd.load_pe(os.path.join(bdir, 'LEGORacers2.exe'))
        return ents, pe, d

    if a.selftest:
        got = []
        for label, bdir in (('before', fd.BUILD), ('after', os.path.abspath(a.after_build))):
            ents, pe_r, d_r = load_build(bdir)
            res = scan(ents[0x4c3540], pe_o, d_o, pe_r, d_r)
            big_o = sum(1 for r in res['calls'] if r[0] and r[0][2] >= 2)
            big_r = sum(1 for r in res['calls'] if r[1] and r[1][2] >= 2)
            got.append((res['miss'], big_r, big_o))
            print('%-6s 0x4c3540 sim %.2f: calls with >=2 pre-evaluated args orig %d ours %d, missing %d (%s)'
                  % (label, res['sim'] * 100, big_o, big_r, res['miss'], bdir))
        (mb, rb, ob), (ma, ra, oa) = got
        # before c2tr1 the scan must flag the row; the c2tr1 helpers must lower the missing count and add sites
        ok = ob >= 4 and mb > 0 and ma < mb and ra > rb
        print('SELFTEST', 'PASS' if ok else 'FAIL')
        return 0 if ok else 1

    ents, pe_r, d_r = load_build(fd.BUILD)
    if a.addrs:
        todo = [int(x, 16) for x in a.addrs]
    else:
        todo = [k for k, e in ents.items() if e.get('recomp') and (a.all or e.get('matching', 0) < 1.0)]
    out = []
    for k in sorted(todo):
        e = ents.get(k)
        if not e or not e.get('recomp'):
            continue
        try:
            res = scan(e, pe_o, d_o, pe_r, d_r, )
        except Exception as ex:  # noqa: BLE001
            print('  %s: %s' % (hex(k), ex), file=sys.stderr)
            continue
        if res is None:
            continue
        out.append(res)
        if a.addrs:
            print('%s %s sim %.2f size %d lost %.0f  orig_pre %d ours_pre %d missing %d' % (
                hex(res['addr']), res['name'], res['sim'] * 100, res['size'], res['lost'], res['orig_pre'],
                res['ours_pre'], res['miss']))
            for o, r, d in res['calls']:
                if a.verbose or (d and d != 0) or d is None:
                    print('   orig %-34s ours %-34s %s' % (fmt_call(o), fmt_call(r), '' if d is None else '%+d' % (-d)))
    if not a.addrs:
        hits = [r for r in out if r['miss'] > 0 and r['lost'] >= a.min_lost]
        hits.sort(key=lambda r: -r['lost'])
        print('preevscan: %d functions scanned, %d with orig > ours pre-evaluated call arguments' % (len(out), len(hits)))
        print('%-10s %-40s %6s %5s %6s %5s %5s %4s  first sites (orig call addr: orig/ours)' % (
            'addr', 'name', 'sim', 'size', 'lost', 'o_pre', 'r_pre', 'miss'))
        for r in hits[:a.top]:
            sites = ['%s:%d/%d' % (hex(o[0].va), o[2], rr[2]) for o, rr, d in r['calls'] if d and d > 0][:3]
            print('%-10s %-40.40s %6.2f %5d %6.0f %5d %5d %4d  %s' % (
                hex(r['addr']), r['name'], r['sim'] * 100, r['size'], r['lost'], r['orig_pre'], r['ours_pre'],
                r['miss'], ' '.join(sites)))
    if a.json:
        json.dump([{k: v for k, v in r.items() if k != 'calls'} for r in out], open(a.json, 'w'), indent=1)
    return 0


if __name__ == '__main__':
    sys.exit(main())
