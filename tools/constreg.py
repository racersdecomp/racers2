#!/usr/bin/env python
"""RESULT-JOIN scanner (res3): find non-exact functions whose ORIGINAL keeps a constant in a callee-saved register.

The idiom (b297, 0x4dbab0 75 -> 100): the original loads a constant into a callee-saved register near entry
(`mov edi, 1` / `xor ebx, ebx`) and then uses that register for compares, stores and the return value
(`mov eax, edi` before the epilogue). That happens when the source has ONE variable holding the constant that
reaches one shared exit (`int result = 1; switch (..) { case ..: break; } return result;`) or a shared zero /
one value web (default-then-override, `int x = 0;` used across a loop). Ours, written with per-arm
`return 1;` or literal constants, folds the constant and re-materialises it (`mov eax, 1`, `push 0`, imm stores).

For every function below 100 in build/reccmp.json the tool disassembles the original and our build, finds in each
the constants held in ebx/esi/edi/ebp (loaded by `mov R, imm` / `xor R, R` / `or R, -1` in the first --window
instructions) and counts how the register is used before it is overwritten (stores, compares, pushes, returns).
A hit = the original holds constant C in a callee-saved register with >= --min-uses uses and ours does not hold
C in any callee-saved register (or uses it much less). Ranked by differing bytes = (1 - score) * size.

  python tools/constreg.py                 # ranked table (top 40)
  python tools/constreg.py --top 0 --all   # every hit, including claimed ones
  python tools/constreg.py --fn 0x4167e0   # one function, show both register webs

Needs a current build (tools/cmp.sh). Columns: RET = the original returns the register (`mov eax, R` before an
epilogue); CLAIM = address mentioned in notes/il_targets.md or a worker notes file changed in the last 8 hours.
"""
import argparse
import glob
import json
import os
import re
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import firstdiff as fd  # noqa: E402

CSR = ('ebx', 'esi', 'edi', 'ebp')
SUB = {'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp'}
WRITERS = {'mov', 'lea', 'pop', 'xor', 'add', 'sub', 'inc', 'dec', 'and', 'or', 'shl', 'shr', 'sar', 'imul',
           'neg', 'not', 'movzx', 'movsx', 'sbb', 'adc', 'setne', 'sete', 'xchg'}


def ops_split(ops):
    out, depth, cur = [], 0, ''
    for ch in ops:
        if ch == '[':
            depth += 1
        elif ch == ']':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out


def regs_in(s):
    r = set()
    for m in re.finditer(r'\b(e[abcd]x|e[sd]i|ebp|[bs]l|bh|bx|si|di|bp)\b', s):
        t = m.group(1)
        r.add(SUB.get(t, t))
    return r


def const_load(ins):
    """(reg, value) if ins loads a constant into a callee-saved register."""
    o = ops_split(ins.ops)
    if not o or o[0] not in CSR:
        return None
    if ins.mn == 'xor' and len(o) == 2 and o[0] == o[1]:
        return o[0], 0
    if ins.mn == 'mov' and len(o) == 2 and re.fullmatch(r'-?(0x[0-9a-f]+|\d+)', o[1]):
        v = int(o[1], 0)
        return o[0], v - (1 << 32) if v >= 1 << 31 else v
    if ins.mn == 'or' and len(o) == 2 and o[1] in ('0xffffffff', '-1'):
        return o[0], -1
    return None


def webs(inss, window):
    """Constant webs: list of dicts reg, val, at, uses{kind: n}, ret."""
    res = []
    for i, ins in enumerate(inss[:window]):
        cl = const_load(ins)
        if not cl:
            continue
        reg, val = cl
        uses = {}
        ret = False
        iv = False
        for j in range(i + 1, len(inss)):
            x = inss[j]
            o = ops_split(x.ops)
            src = o[1:] if (x.mn in WRITERS and x.mn not in ('xchg',)) else o
            dst_is = bool(o) and o[0] == reg and x.mn in WRITERS
            if x.mn == 'call':
                pass
            used = any(reg in regs_in(s) for s in src) or (bool(o) and '[' in o[0] and reg in regs_in(o[0]))
            if x.mn in ('cmp', 'test') and any(reg in regs_in(s) for s in o):
                used = True
            if x.mn == 'push' and o and o[0] == reg:
                # the prologue push of the register itself is not a use; a later push is an argument
                used = True
            if used and not (x.mn == 'pop'):
                if x.mn == 'mov' and o and o[0] == 'eax' and len(o) > 1 and o[1] == reg:
                    k = 'ret' if any(y.mn.startswith('ret') for y in inss[j + 1:j + 8]) else 'mov'
                    if k == 'ret':
                        ret = True
                elif x.mn == 'mov' and o and '[' in o[0]:
                    k = 'store'
                elif x.mn in ('cmp', 'test'):
                    k = 'cmp'
                elif x.mn == 'push':
                    k = 'push'
                else:
                    k = 'other'
                uses[k] = uses.get(k, 0) + 1
            if dst_is and not (x.mn in ('cmp', 'test')):
                # a write (not a self-compare) ends the web only on straight-line code; keep going past
                # a jump target is too fancy: stop at the first write
                if not (x.mn == 'mov' and len(o) > 1 and o[1] == reg):
                    # inc / add / dec of the register: a loop counter that starts at the constant, not a join
                    iv = x.mn in ('inc', 'dec', 'add', 'sub')
                    break
        res.append({'reg': reg, 'val': val, 'at': ins.va, 'uses': uses, 'n': sum(uses.values()), 'ret': ret,
                    'iv': iv})
    return res


def listing(pe, data, start, end):
    return fd.disasm_func(pe, data, start, end)


def claimed():
    s = set()
    notes = os.path.join(fd.SHARED, 'notes')
    pat = re.compile(r'0x4[0-9a-f]{5}')
    try:
        for m in pat.finditer(open(os.path.join(notes, 'il_targets.md'), errors='replace').read()):
            s.add(int(m.group(0), 16))
    except OSError:
        pass
    now = time.time()
    for p in glob.glob(os.path.join(notes, 'workers', '*.md')):
        if os.path.basename(p).startswith('res3') or now - os.path.getmtime(p) > 8 * 3600:
            continue
        for ln in open(p, errors='replace'):
            if ln.startswith('FN '):
                m = pat.search(ln)
                if m:
                    s.add(int(m.group(0), 16))
    return s


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--fn', help='one function address')
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--window', type=int, default=24, help='instructions from entry where the load may sit')
    ap.add_argument('--min-uses', type=int, default=2)
    ap.add_argument('--all', action='store_true', help='include claimed functions')
    ap.add_argument('--counters', action='store_true', help='keep webs that end in inc/add (loop counters)')
    ap.add_argument('--reverse', action='store_true', help='ours holds the constant, the original does not')
    a = ap.parse_args()

    rj = json.load(open(os.path.join(fd.BUILD, 'reccmp.json')))['data']
    po, do = fd.load_pe(fd.ORIG_EXE)
    pr, dr = fd.load_pe(os.path.join(fd.BUILD, 'LEGORacers2.exe'))
    cl = claimed()
    rows = []
    want = int(a.fn, 16) if a.fn else None
    for e in rj:
        if not e.get('recomp') or e.get('matching', 1) >= 1:
            continue
        addr = int(e['address'], 16)
        if want is not None and addr != want:
            continue
        size = fd.load_sizes(addr)
        if not size:
            continue
        rec = int(e['recomp'], 16)
        try:
            lo = listing(po, do, addr, addr + size)
            lr = listing(pr, dr, rec, fd.our_end(rec))
        except Exception as ex:  # noqa
            if want:
                print('disasm failed', ex)
            continue
        wo, wr = webs(lo, a.window), webs(lr, a.window)
        if a.reverse and want is None:
            wo, wr = wr, wo
        if want is not None:
            print('%s %s score %.2f size %d' % (e['address'], e['name'], 100 * e['matching'], size))
            for t, w in (('orig', wo), ('ours', wr)):
                for x in w:
                    print('  %-4s %s=%d at 0x%x uses %s%s%s' % (t, x['reg'], x['val'], x['at'], x['uses'],
                                                            ' RET' if x['ret'] else '', ' COUNTER' if x['iv'] else ''))
            return
        ours_by_val = {}
        for x in wr:
            ours_by_val[x['val']] = max(ours_by_val.get(x['val'], 0), x['n'])
        for x in wo:
            if x['n'] < a.min_uses or abs(x['val']) > 0xffff or (x['iv'] and not a.counters):
                continue
            mine = ours_by_val.get(x['val'], 0)
            if mine >= x['n'] - 1 and not (x['ret'] and mine == 0):
                continue
            c = addr in cl
            if c and not a.all:
                continue
            rows.append(((1 - e['matching']) * size, addr, e['name'], 100 * e['matching'], size, x, mine, c))
            break
    rows.sort(key=lambda r: -r[0])
    print('%-9s %6s %5s %5s  %-10s %4s %4s %3s %-5s %s' % ('addr', 'score', 'size', 'dbyt', 'const', 'uses', 'ours',
                                                          'RET', 'CLAIM', 'name'))
    for r in rows[:a.top or None]:
        db, addr, name, sc, size, x, mine, c = r
        print('0x%06x %6.2f %5d %5d  %-10s %4d %4d %3s %-5s %s' % (addr, sc, size, db, '%s=%d' % (x['reg'], x['val']),
                                                                 x['n'], mine, 'R' if x['ret'] else '',
                                                                 'C' if c else '', name[:50]))
    print('%d hits' % len(rows))


if __name__ == '__main__':
    main()
