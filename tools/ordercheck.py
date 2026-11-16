#!/usr/bin/env python
"""Order check: did a statement move carry a memory load/store across a call in a different direction than the original?

  python tools/ordercheck.py [--json reccmp.json] [--addr 0xADDR ...] [--all] [--base-json OLD.json] [-v]

Why: automated statement moves (hill-climb, stmtswap, lsearch) raise the reccmp score even when the new order
contradicts the original (a field loaded before a call the original makes first, a store moved ahead of a call that
reads it).  tools/equiv.py cannot see this because it mocks the callees.  This tool reads the ALIGNED diff that
reccmp already stores in its JSON (build/precheck_cur.json, or `reccmp-reccmp --target LEGORACERS2 --json F`) and
compares, for every function below 100%, the position of each memory access relative to the calls both sides
make (the `both` call lines of the diff are the anchors):

  * an access is a (kind, operand) pair: kind load/store, operand with its base register removed
    ("[ebx + 0x60]" -> "+0x60", "[g_x+120 (OFFSET)]" -> "g_x+120"); stack operands ([esp..], [ebp..]) and
    operands without displacement/symbol are ignored (too ambiguous);
  * the n-th access of an operand in the original is paired with the n-th in ours (only when both sides have the
    same number of them); if the number of anchor calls between the function start and the access differs, the
    access moved across a call -> WARN with the recompiled source line and the direction.

Without --all/--addr only functions the branch changed (score differs from --base-json, or absent there) are
checked; precheck.py passes the cached base JSON.  Output: one `WARN 0xADDR name line N: ...` per crossing and a
summary.  Exit status is always 0 (the check is advisory: a hit means "read the original disassembly").
"""
import argparse
import json
import os
import re
import sys

MIN_SCORE = 60.0     # below this the aligned diff is mostly structural and the check is unreliable
MEM = re.compile(r'\[([^\]]*)\]')
ANNOT = re.compile(r'\(([\w./\\-]+\.(?:cpp|h|c)):(\d+)\)')
REG = re.compile(r'\b(e?[abcd]x|e?[sd]i|e?[sb]p|[abcd][lh])\b')
STORE_OPS = {'mov', 'fstp', 'fst', 'fist', 'fistp', 'fnstcw', 'fnstsw', 'movss', 'movsd', 'movaps', 'movups', 'movq',
             'movd', 'fstcw', 'fbstp'}
RMW_OPS = {'add', 'sub', 'and', 'or', 'xor', 'inc', 'dec', 'neg', 'not', 'shl', 'shr', 'sar', 'adc', 'sbb', 'rol', 'ror',
           'xchg', 'fiadd'}
SKIP_OPS = {'lea', 'nop', 'jmp', 'call'}


def norm_operand(inner):
    """Operand key without the base register; None when the operand is not interesting."""
    t = inner.strip()
    if re.match(r'^(esp|ebp)\b', t):
        return None
    t = re.sub(r'\s*\((?:OFFSET|DATA|FLOAT|DOUBLE|STRING)[^)]*\)', '', t)
    sym = re.match(r'^([A-Za-z_?@$][\w?@$:.<>~-]*)', t)
    if sym and not REG.fullmatch(sym.group(1)):
        return re.sub(r'\s+', '', t)             # global symbol (with +disp)
    t2 = re.sub(r'\s+', '', t)
    scale = re.findall(r'\*\d', t2)
    disp = re.findall(r'[+-]0x[0-9a-f]+|[+-]\d+', t2)
    if not disp and not scale:
        return None                              # plain [reg]
    if not disp:
        return None
    return ''.join(scale) + ''.join(disp)


def classify(text):
    """-> ('call', None) | ('mem', [(kind, key)...]) | None"""
    t = text.split('\t')[0].strip()
    if not t:
        return None
    op = t.split()[0]
    if op == 'call':
        return ('call', None)
    if op in SKIP_OPS or op.startswith('j') or op.startswith('rep'):
        return None
    m = MEM.search(t)
    if not m:
        return None
    key = norm_operand(m.group(1))
    if key is None:
        return None
    # destination = first operand
    first = t[len(op):].strip().split(',')[0]
    dest = '[' in first
    if dest and op in STORE_OPS:
        return ('mem', [('S', key)])
    if dest and op in RMW_OPS:
        return ('mem', [('L', key), ('S', key)])
    if op in STORE_OPS and not dest:
        return ('mem', [('L', key)])
    return ('mem', [('L', key)])


def sequences(diff):
    """Aligned diff -> (orig_ops, recomp_ops, orig_calls, recomp_calls).
    op = (anchor, kind, key, srcline, text, jumps); call = (ordinal, jumps).  anchor/ordinal count the calls of that side
    when both sides make the same number of calls, else only the `both` (aligned) calls.  jumps = number of jmp/jcc
    before the instruction (a pair of instructions with a jump between them is not straight-line code: skipped)."""
    ops = {'orig': [], 'recomp': []}
    calls = {'orig': [], 'recomp': []}      # (all-call ordinal, both-ordinal or None, jumps)
    cnt = {'orig': 0, 'recomp': 0}
    jmp = {'orig': 0, 'recomp': 0}
    nboth = 0
    line = None
    for hunk in diff:
        for seg in hunk[1]:
            for side in ('both', 'orig', 'recomp'):
                for ins in seg.get(side, []):
                    text = ins[1]
                    a = ANNOT.search(text)
                    if a and side != 'orig':
                        line = '%s:%s' % (a.group(1), a.group(2))
                    sides = ('orig', 'recomp') if side == 'both' else (side,)
                    op0 = text.split('\t')[0].strip().split(' ')[0]
                    if op0.startswith('j') and op0 != 'jecxz':
                        for s_ in sides:
                            jmp[s_] += 1
                        continue
                    c = classify(text)
                    if c is None:
                        continue
                    if c[0] == 'call':
                        for s_ in sides:
                            calls[s_].append((cnt[s_], nboth if side == 'both' else None, jmp[s_]))
                            cnt[s_] += 1
                        if side == 'both':
                            nboth += 1
                        continue
                    for kind, key in c[1]:
                        for s_ in sides:
                            ops[s_].append([cnt[s_], nboth, kind, key, line, text.split('\t')[0].strip(), jmp[s_]])
    same = cnt['orig'] == cnt['recomp']
    res = []
    for s_ in ('orig', 'recomp'):
        res.append([(x[0] if same else x[1], x[2], x[3], x[4], x[5], x[6]) for x in ops[s_]])
    for s_ in ('orig', 'recomp'):
        res.append({(c[0] if same else c[1]): c[2] for c in calls[s_] if same or c[1] is not None})
    return res[0], res[1], res[2], res[3]


def check_entry(e):
    """-> list of warning strings for one reccmp JSON entry"""
    if e.get('matching', 1.0) >= 1.0 or not e.get('diff') or isinstance(e['diff'], str):
        return []
    o, r, co, cr = sequences(e['diff'])
    by_o, by_r = {}, {}
    for x in o:
        by_o.setdefault((x[1], x[2]), []).append(x)
    for x in r:
        by_r.setdefault((x[1], x[2]), []).append(x)
    out = []
    for k, lo in by_o.items():
        lr = by_r.get(k)
        if not lr or len(lr) != len(lo):
            continue
        for a, b in zip(lo, lr):
            if a[0] == b[0]:
                continue
            lo_, hi_ = sorted((a[0], b[0]))
            # straight-line only: no jump between the access and any call it crossed, on either side
            if any(co.get(i) != a[5] or cr.get(i) != b[5] for i in range(lo_, hi_)):
                continue
            what = 'load' if k[0] == 'L' else 'store'
            ncross = hi_ - lo_
            if b[0] < a[0]:
                d = 'ours does it %d call(s) EARLIER than the original' % ncross
            else:
                d = 'ours does it %d call(s) LATER than the original' % ncross
            out.append('%s of [%s] (%s) at %s: %s' % (what, k[1], b[4], b[3] or '?', d))
    # a load the original repeats after an intervening store that ours merged into one read (a store through another
    # pointer may alias it): only the single-reload case, in functions that are otherwise close
    if e.get('matching', 0.0) >= 0.7:
        for k, lo in by_o.items():
            if k[0] != 'L':
                continue
            lr = by_r.get(k, [])
            if len(lr) != len(lo) - 1 or len(lo) < 2:
                continue
            pos = [i for i, x in enumerate(o) if (x[1], x[2]) == k and x[4].startswith('mov ')]
            for i, j in zip(pos, pos[1:]):
                if o[i][5] == o[j][5] and any(x[1] == 'S' and x[2] != k[1] and x[0] == o[i][0] for x in o[i + 1:j]):
                    out.append('reload of [%s] (orig re-reads it at %s after a store, ours reads it %d time(s) instead of %d)' % (
                        k[1], o[j][3] or '?', len(lr), len(lo)))
                    break
    # one hit may be reported by several pairs (same line); keep unique
    seen, uniq = set(), []
    for w in out:
        if w not in seen:
            seen.add(w)
            uniq.append(w)
    return uniq


def _bodies(text):
    """addr -> normalised body of every // FUNCTION: / // STUB: in a source text"""
    if 'LEGORACERS2' not in text:
        return {}
    import lr2ann
    code = lr2ann.strip_code(text)
    lines = text.split('\n')
    offs = [0]
    for ln in lines:
        offs.append(offs[-1] + len(ln) + 1)
    out = {}
    for n, ln in enumerate(lines, 1):
        m = lr2ann.ANN.match(ln)
        if not m or m.group(1) not in ('FUNCTION', 'STUB'):
            continue
        i = offs[n]
        j = code.find('{', i)
        k = code.find(';', i)
        if j < 0 or (0 <= k < j):
            continue
        depth, q = 0, j
        while q < len(code):
            c = code[q]
            if c == '{':
                depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0:
                    break
            q += 1
        out[int(m.group(2), 16)] = re.sub(r'\s+', ' ', code[i:q + 1]).strip()
    return out


def source_changed(base_ref):
    """addresses of functions whose source body differs from base_ref (HEAD + working tree vs base_ref)"""
    import subprocess
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

    def git(*a):
        return subprocess.run(['git'] + list(a), capture_output=True, text=True, errors='replace').stdout

    names = [n for n in git('diff', '--name-only', base_ref).splitlines() if n.endswith('.cpp') and n.startswith(('src/', 'third_party/'))]
    ch = set()
    for n in names:
        old = _bodies(git('show', '%s:%s' % (base_ref, n)))
        try:
            new = _bodies(open(n, encoding='latin-1').read())
        except OSError:
            continue
        ch |= {a for a, b in new.items() if old.get(a) != b}
    return ch


def trace(e, keys=None):
    """-> (orig_lines, recomp_lines): calls and memory accesses of one function in order, for reading by hand.
    keys: restrict memory accesses to these operand keys (None: all)"""
    out = {'orig': [], 'recomp': []}
    for hunk in e['diff']:
        for seg in hunk[1]:
            for side in ('both', 'orig', 'recomp'):
                for ins in seg.get(side, []):
                    text = ins[1].split('	')[0].strip()
                    c = classify(text)
                    if c is None:
                        continue
                    if c[0] == 'mem' and keys is not None and not any(k in keys for _, k in c[1]):
                        continue
                    tag = '=' if side == 'both' else ('-' if side == 'orig' else '+')
                    for s_ in (('orig', 'recomp') if side == 'both' else (side,)):
                        m = ANNOT.search(ins[1])
                        out[s_].append('%s %s%s' % (tag, text, ('   @%s' % m.group(2)) if m else ''))
    return out['orig'], out['recomp']


def load(path):
    import reccmp_noise
    return reccmp_noise.normalize(json.load(open(path))['data'])


def changed_set(cur, base):
    """addresses whose score differs from the base JSON or that are new there"""
    b = {e['address']: e.get('matching', 0.0) for e in base if e.get('type') == 1}
    return {e['address'] for e in cur if e.get('type') == 1 and abs(b.get(e['address'], -1.0) - e.get('matching', 0.0)) > 1e-9}


def run(cur_json, base_json=None, addrs=None, scope=None, show=print):
    """-> (n_functions_checked, [(addr, name, score, [warnings])]).  scope: iterable of int addresses (changed set)."""
    cur = load(cur_json)
    sel = None
    if addrs:
        sel = {a.lower() for a in addrs}
    elif scope is not None:
        sel = {'0x%x' % a for a in scope}
    elif base_json:
        sel = changed_set(cur, load(base_json))
    res, n = [], 0
    for e in cur:
        if e.get('type') != 1 or e.get('stub') or e.get('library'):
            continue
        if sel is not None and e['address'].lower() not in sel:
            continue
        if e.get('matching', 0.0) >= 1.0:
            continue
        n += 1
        w = check_entry(e)
        if w:
            res.append((e['address'], e.get('name', ''), e.get('matching', 0.0), w))
    return n, res


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--json', default=os.path.join('build', 'precheck_cur.json'))
    ap.add_argument('--base-json')
    ap.add_argument('--addr', action='append')
    ap.add_argument('--trace', action='store_true', help='print the call / memory-access order of both sides for each WARN function')
    ap.add_argument('--min-score', type=float, default=MIN_SCORE, help='ignore functions below this percentage (alignment unreliable)')
    ap.add_argument('--all', action='store_true', help='every function below 100%%')
    a = ap.parse_args()
    if not os.path.exists(a.json):
        sys.exit('ordercheck: %s not found (reccmp-reccmp --target LEGORACERS2 --json FILE --silent in build/)' % a.json)
    n, res = run(a.json, None if a.all else a.base_json, a.addr)
    data = {e['address']: e for e in load(a.json)} if a.trace else {}
    res = [r for r in res if r[2] * 100 >= a.min_score]
    for addr, name, sc, ws in res:
        for w in ws:
            print('WARN %s %s (%.1f%%): %s' % (addr, name, sc * 100, w))
        if a.trace:
            keys = set(re.findall(r'of \[([^\]]*)\]', ' '.join(ws)))
            o, r = trace(data[addr], keys)
            print('  ORIGINAL order:')
            print('\n'.join('    ' + x for x in o))
            print('  OURS order:')
            print('\n'.join('    ' + x for x in r))
    print('ordercheck: %d function(s) checked, %d WARN in %d function(s)' % (n, sum(len(r[3]) for r in res), len(res)))


if __name__ == '__main__':
    main()
