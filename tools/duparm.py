#!/usr/bin/env python3
"""duparm.py - DUP-ARM variants: write the else arm of `if (A && B) {T} else {E}` twice (worker fr4, 2026-12-05).

  python tools/duparm.py src/unit.cpp 0xADDR [0xADDR ...] [--spec OUT.py] [--run] [--jobs N]
  python tools/duparm.py --sweep LIST [--out DIR] [--jobs N]      LIST: lines `0xADDR` (non-100 functions)

Why (notes/vc6_register_allocation.md "fr4 additions", rule DUP-ARM): c2 ranks the global register priorities and
counts frame references BEFORE it cross-jumps identical arms. An arm written twice

    if (A) { if (B) { T } else { E } } else { E }        instead of      if (A && B) { T } else { E }

compiles to the SAME instructions (the two E blocks are merged afterwards), but while the registers are chosen
there is one more block: every value referenced in E gains references (priority +N_b x 2^depth x cost each), every
range that lives through the extra block loses N_b x 2^depth, and every memory-resident local referenced in E gains
frame-time references (stack slot order). 0x4c46e0: `this` 102 -> 86 (below the p_x0 load, which then is coloured
before x and does not inherit x's copy preference), mip 188 -> 220 (above z), prevMip 4 -> 5 frame references:
79.37 -> 100.
Signs in a diff: slotorder --solve asks for `X+1` / `X+2` on a local whose FINAL reference count already equals the
original's; regwhatif wants a long-lived value (this) a few points lower with every instruction equal.

Variants generated per if / else found inside the function (text between its FUNCTION marker and the next one):
  and<line>_<k>   `if (a1 && .. && an) T else E`   ->  `if (a1..ak) { if (ak+1..an) T else E } else E`   (E twice)
  or<line>_<k>    `if (a1 || .. || an) T else E`   ->  `if (a1..ak) T else if (ak+1..an) T else E`       (T twice)
  tail<line>      `if (c) T else E  S; return r;`  ->  `if (c) { T S; return r; } else { E S; return r; }`   (DUP-TAIL:
                  the statements after the if / else, when they leave the function, at the end of BOTH arms).
                  0x507910 scList32::Add: the key's priority 10 -> >= 27 (it must be popped before the hoisted
                  m_end temporary at 26; measured with regsplit --force), 88.12 -> 100.
  h_<inline>_...  the same variants inside the body of every header inline the function calls (one level): the
                  inline's blocks are the caller's blocks when the registers are chosen.
--run scores them with tools/fscore.py and prints the variants that differ from base, best first. --sweep does this
for every address of LIST (grouped per unit) and writes DIR/<unit>.txt + DIR/summary.txt.
Only the text is rewritten: every variant has the same statements in the same order, so behaviour is unchanged."""
import argparse
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
MARK = re.compile(r'^// (?:FUNCTION|STUB): LEGORACERS2 (0x[0-9a-fA-F]+)', re.M)


def match_close(s, i, op, cl):
    """s[i] == op; index of the matching cl, skipping string / char literals and comments; -1 if none."""
    depth = 0
    n = len(s)
    while i < n:
        c = s[i]
        if c == '"' or c == "'":
            q = c
            i += 1
            while i < n and s[i] != q:
                if s[i] == '\\':
                    i += 1
                i += 1
        elif s.startswith('//', i):
            j = s.find('\n', i)
            i = n if j < 0 else j
        elif s.startswith('/*', i):
            j = s.find('*/', i)
            i = n if j < 0 else j + 1
        elif c == op:
            depth += 1
        elif c == cl:
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return -1


def skip_ws(s, i):
    n = len(s)
    while i < n:
        if s[i].isspace():
            i += 1
        elif s.startswith('//', i):
            j = s.find('\n', i)
            i = n if j < 0 else j + 1
        elif s.startswith('/*', i):
            j = s.find('*/', i)
            i = n if j < 0 else j + 2
        else:
            break
    return i


def split_top(cond):
    """(operator, [operands]) of the top-level && / || chain of cond, or (None, [cond])."""
    depth = 0
    cuts = {'&&': [], '||': []}
    i = 0
    n = len(cond)
    while i < n:
        c = cond[i]
        if c in '"\'':
            q = c
            i += 1
            while i < n and cond[i] != q:
                if cond[i] == '\\':
                    i += 1
                i += 1
        elif c in '([':
            depth += 1
        elif c in ')]':
            depth -= 1
        elif depth == 0 and cond.startswith('&&', i):
            cuts['&&'].append(i)
            i += 1
        elif depth == 0 and cond.startswith('||', i):
            cuts['||'].append(i)
            i += 1
        elif depth == 0 and c in '?':
            return None, [cond]
        i += 1
    op = '||' if cuts['||'] else ('&&' if cuts['&&'] else None)
    if op is None:
        return None, [cond]
    parts = []
    last = 0
    for p in cuts[op]:
        parts.append(cond[last:p].strip())
        last = p + 2
    parts.append(cond[last:].strip())
    return op, parts


def function_span(src, addr):
    want = int(addr, 16)
    marks = [(m.start(), int(m.group(1), 16)) for m in MARK.finditer(src)]
    for k, (pos, a) in enumerate(marks):
        if a == want:
            end = marks[k + 1][0] if k + 1 < len(marks) else len(src)
            return pos, end
    return None


def body_span(src, lo, hi):
    """(index of the body's `{`, index of its `}`) of the first function definition at / after lo, or None."""
    b0 = src.find('{', lo, hi)
    if b0 < 0:
        return None
    b1 = match_close(src, b0, '{', '}')
    if b1 < 0:
        return None
    return b0, b1


def block_end(src, i, limit):
    """index of the `}` that closes the block containing position i (scan forward), or -1."""
    depth = 0
    n = min(len(src), limit + 1)
    while i < n:
        c = src[i]
        if c == '"' or c == "'":
            q = c
            i += 1
            while i < n and src[i] != q:
                if src[i] == '\\':
                    i += 1
                i += 1
        elif src.startswith('//', i):
            j = src.find('\n', i)
            i = n if j < 0 else j
        elif src.startswith('/*', i):
            j = src.find('*/', i)
            i = n if j < 0 else j + 1
        elif c == '{':
            depth += 1
        elif c == '}':
            if depth == 0:
                return i
            depth -= 1
        i += 1
    return -1


def gen(src, lo, hi, prefix='', hdr=None):
    """variants for every if / else inside src[lo:hi] (hi = index of the function's closing brace)."""
    out = {}

    def add(name, old, new):
        if src.count(old) != 1:
            return
        out[prefix + name] = [(hdr, old, new) if hdr else (old, new)]

    for m in re.finditer(r'\bif\s*\(', src[lo:hi]):
        i0 = lo + m.start()
        p0 = lo + m.end() - 1
        p1 = match_close(src, p0, '(', ')')
        if p1 < 0:
            continue
        b0 = skip_ws(src, p1 + 1)
        if b0 >= len(src) or src[b0] != '{':
            continue
        b1 = match_close(src, b0, '{', '}')
        e0 = skip_ws(src, b1 + 1)
        if b1 < 0:
            continue
        if not src.startswith('else', e0) or (src[e0 + 4].isalnum() or src[e0 + 4] == '_'):
            # tailn: an if WITHOUT else whose arm falls into the following statements S (which leave the function):
            # `if (c) { T } S; return r;` -> `if (c) { T S; return r; } S; return r;`  (the arm repeats the tail)
            e = block_end(src, b1 + 1, hi)
            Tn = src[b0:b1 + 1]
            if e > 0 and not re.search(r'\b(?:return|break|continue|goto)\b[^;{}]*;\s*\}$', Tn):
                S = src[b1 + 1:e].strip()
                if (S and '{' not in S and len(S) <= 400 and S.count(';') <= 5 and 'case ' not in S
                        and (re.search(r'\breturn\b[^;]*;\s*$', S) or e == hi)):
                    ln = src.count('\n', 0, i0) + 1
                    stop = '' if re.search(r'\breturn\b[^;]*;\s*$', S) else '\nreturn;'
                    add('tailn%d' % ln, src[i0:e], 'if (%s) {%s\n%s%s\n}\n%s\n' % (src[p0 + 1:p1], Tn[1:-1].rstrip(),
                                                                                   S, stop, S))
            continue
        c0 = skip_ws(src, e0 + 4)
        if src[c0] != '{':
            continue        # else if chain: leave it
        c1 = match_close(src, c0, '{', '}')
        if c1 < 0 or c1 >= hi:
            continue
        cond = src[p0 + 1:p1]
        T = src[b0:b1 + 1]
        E = src[c0:c1 + 1]
        line = src.count('\n', 0, i0) + 1
        # DUP-TAIL: the statements after the if / else, up to the end of the block, written at the end of BOTH arms.
        # Only when that tail leaves the function (ends in `return`, or the block is the function body) and is a
        # few plain statements. 0x507910: key priority 10 -> >= 27, 88.12 -> 100.
        e = block_end(src, c1 + 1, hi)
        if e > 0:
            S = src[c1 + 1:e].strip()
            plain = S and '{' not in S and len(S) <= 600 and S.count(';') <= 6 and 'case ' not in S
            leaves = re.search(r'\breturn\b[^;]*;\s*$', S) or e == hi
            if plain:
                # `tail` = the tail leaves the function; `tailb` = it runs on to the end of an inner block (the two
                # copies are still cross-jumped: both arms end with the same instructions and the same successor).
                new = 'if (%s) {%s\n%s\n} else {%s\n%s\n}\n' % (cond, T[1:-1].rstrip(), S, E[1:-1].rstrip(), S)
                add(('tail%d' if leaves else 'tailb%d') % line, src[i0:e], new)
                # partial tails: only the first k statements of S go into the arms
                cuts = [j for j, ch in enumerate(S) if ch == ';' and S.count('(', 0, j) == S.count(')', 0, j)]
                for k in range(1, min(len(cuts), 3)):
                    head, rest = S[:cuts[k - 1] + 1], S[cuts[k - 1] + 1:]
                    if re.match(r'\s*(?:return|break|continue|goto)\b', head.split(';')[-2] if ';' in head else head):
                        break
                    new = 'if (%s) {%s\n%s\n} else {%s\n%s\n}\n%s\n' % (cond, T[1:-1].rstrip(), head, E[1:-1].rstrip(),
                                                                       head, rest)
                    add('tail%dp%d' % (line, k), src[i0:e], new)
        # undup: the INVERSE. Both arms end with the same plain statements in our source: write them once after the
        # if / else (slotorder --solve `X-N`, or a value that needs a LOWER priority).
        tl = [x for x in T[1:-1].split('\n') if x.strip()]
        el = [x for x in E[1:-1].split('\n') if x.strip()]
        k = 0
        while (k < min(len(tl), len(el)) and tl[-1 - k].strip() == el[-1 - k].strip()
               and tl[-1 - k].strip().endswith(';') and '{' not in tl[-1 - k] and '}' not in tl[-1 - k]):
            k += 1
        if 0 < k < min(len(tl), len(el)):
            common = '\n'.join(tl[len(tl) - k:])
            add('undup%d' % line, src[i0:c1 + 1], 'if (%s) {\n%s\n} else {\n%s\n}\n%s\n' % (
                cond, '\n'.join(tl[:len(tl) - k]), '\n'.join(el[:len(el) - k]), common))
        op, parts = split_top(cond)
        if op is None or len(parts) < 2:
            continue
        old = src[i0:c1 + 1]
        for k in range(1, len(parts)):
            a = (' %s ' % op).join(parts[:k])
            b = (' %s ' % op).join(parts[k:])
            if op == '&&':
                add('and%d_%d' % (line, k), old, 'if (%s) { if (%s) %s else %s } else %s' % (a, b, T, E, E))
            else:
                add('or%d_%d' % (line, k), old, 'if (%s) %s else if (%s) %s else %s' % (a, T, b, T, E))
    return out


def header_inlines(cache={}):
    """{function name: (header file name, header text, body `{` index, body `}` index)} for bodies in src/*.h"""
    if not cache:
        d = os.path.join(ROOT, 'src')
        for fn in sorted(os.listdir(d)):
            if not fn.endswith('.h'):
                continue
            try:
                s = open(os.path.join(d, fn), errors='replace').read()      # text mode, as fscore reads it
            except OSError:
                continue
            for m in re.finditer(r'\b([A-Za-z_]\w*)\s*\(', s):
                name = m.group(1)
                if name in ('if', 'while', 'for', 'switch', 'return', 'sizeof', 'defined') or name in cache:
                    continue
                p1 = match_close(s, m.end() - 1, '(', ')')
                if p1 < 0:
                    continue
                b0 = skip_ws(s, p1 + 1)
                if s.startswith('const', b0):
                    b0 = skip_ws(s, b0 + 5)
                if b0 < len(s) and s[b0] == '{':
                    b1 = match_close(s, b0, '{', '}')
                    if b1 > 0 and 'else' in s[b0:b1]:
                        cache[name] = (fn, s, b0, b1)
        cache.setdefault('', None)
    return cache


def variants_for(src, addr, inlines=True):
    span = function_span(src, addr)
    if not span:
        return {}
    lo, hi = span
    bs = body_span(src, lo, hi)
    if not bs:
        return {}
    out = gen(src, bs[0] + 1, bs[1])
    if inlines:
        # bodies in headers that this function calls (one level): the inline's blocks are this function's blocks
        hi_map = header_inlines()
        for name in sorted(set(re.findall(r'\b([A-Za-z_]\w*)\s*\(', src[bs[0]:bs[1]]))):
            h = hi_map.get(name)
            if h:
                out.update(gen(h[1], h[2] + 1, h[3], prefix='h_%s_' % name, hdr=h[0]))
    return out


def write_spec(path, variants):
    with open(path, 'w', newline='\n') as f:
        f.write('# generated by tools/duparm.py\nVARIANTS = {\n')
        for name, edits in variants.items():
            f.write(' %r: %r,\n' % (name, edits))
        f.write('}\n')


def run_fscore(unit, addrs, spec, jobs):
    cmd = [sys.executable, os.path.join(HERE, 'fscore.py')] + addrs + ['--unit', os.path.basename(unit), '--variant', spec,
                                                                      '--jobs', str(jobs)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    rows = {}
    for ln in (r.stdout + r.stderr).splitlines():
        m = re.match(r'^(\S+)\s+(0x[0-9a-f]+)\s+([\d.]+)%', ln)
        if m:
            rows.setdefault(m.group(2), {})[m.group(1)] = float(m.group(3))
    return rows


def report(rows, out=sys.stdout):
    gains = []
    for addr, d in sorted(rows.items()):
        base = d.get('base')
        if base is None:
            continue
        diff = sorted(((v, k) for k, v in d.items() if k != 'base' and v != base), reverse=True)
        best = diff[0] if diff else None
        out.write('%s base %.2f  variants %d  moved %d%s\n' % (addr, base, len(d) - 1, len(diff),
                  ('  best %s %.2f' % (best[1], best[0])) if best else ''))
        for v, k in diff[:6]:
            out.write('    %-16s %.2f (%+.2f)\n' % (k, v, v - base))
        if best and best[0] > base:
            gains.append((addr, base, best[0], best[1]))
    return gains


def unit_of(addr, cache={}):
    if not cache:
        d = os.path.join(ROOT, 'src')
        for fn in os.listdir(d):
            if fn.endswith('.cpp'):
                try:
                    s = open(os.path.join(d, fn), errors='replace').read()
                except OSError:
                    continue
                for m in MARK.finditer(s):
                    cache[int(m.group(1), 16)] = os.path.join(d, fn)
    return cache.get(int(addr, 16))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?')
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--spec')
    ap.add_argument('--run', action='store_true')
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--sweep')
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'duparm'))
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    if a.sweep:
        per = {}
        for ln in open(a.sweep):
            t = ln.split()
            if t and t[0].startswith('0x'):
                u = unit_of(t[0])
                if u:
                    per.setdefault(u, []).append(t[0])
        summary = open(os.path.join(a.out, 'summary.txt'), 'a')
        for u, addrs in sorted(per.items()):
            name = os.path.basename(u)[:-4]
            if os.path.exists(os.path.join(a.out, name + '.txt')):
                continue                      # resumable
            src = open(u, errors='replace').read()
            allv = {}
            per_addr = {}
            for ad in addrs:
                v = variants_for(src, ad)
                per_addr[ad] = set(v)
                allv.update(v)
            if not allv:
                open(os.path.join(a.out, name + '.txt'), 'w').write('no if/else with a && / || condition\n')
                continue
            spec = os.path.join(a.out, name + '_spec.py')
            write_spec(spec, allv)
            rows = run_fscore(u, addrs, spec, a.jobs)
            # a variant only counts for the function it edits
            rows = {ad: {k: v for k, v in d.items() if k == 'base' or k in per_addr.get(ad, ())}
                    for ad, d in rows.items()}
            with open(os.path.join(a.out, name + '.tmp'), 'w') as f:      # renamed when complete (resumable)
                gains = report(rows, f)
            os.replace(os.path.join(a.out, name + '.tmp'), os.path.join(a.out, name + '.txt'))
            for g in gains:
                summary.write('%s %s %.2f -> %.2f %s\n' % (name, g[0], g[1], g[2], g[3]))
                summary.flush()
                print('GAIN %s %s %.2f -> %.2f %s' % (name, g[0], g[1], g[2], g[3]), flush=True)
        return
    if not a.unit or not a.addrs:
        ap.error('unit and address needed')
    src = open(a.unit, errors='replace').read()
    allv = {}
    for ad in a.addrs:
        allv.update(variants_for(src, ad))
    spec = a.spec or os.path.join(a.out, os.path.basename(a.unit)[:-4] + '_spec.py')
    write_spec(spec, allv)
    print('# %d variant(s) -> %s' % (len(allv), spec))
    if a.run and allv:
        report(run_fscore(a.unit, a.addrs, spec, a.jobs))


if __name__ == '__main__':
    main()
