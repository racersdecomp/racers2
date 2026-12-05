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
  ret<line>_<k>   `if (a1 && .. && an) T` followed by nothing but `return ..;` / the end is NOT touched (no arm).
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


def variants_for(src, addr):
    span = function_span(src, addr)
    if not span:
        return {}
    lo, hi = span
    out = {}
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
        if b1 < 0 or not src.startswith('else', e0) or (src[e0 + 4].isalnum() or src[e0 + 4] == '_'):
            continue
        c0 = skip_ws(src, e0 + 4)
        if src[c0] != '{':
            continue        # else if chain: leave it
        c1 = match_close(src, c0, '{', '}')
        if c1 < 0 or c1 >= hi:
            continue
        cond = src[p0 + 1:p1]
        op, parts = split_top(cond)
        if op is None or len(parts) < 2:
            continue
        T = src[b0:b1 + 1]
        E = src[c0:c1 + 1]
        old = src[i0:c1 + 1]
        if src.count(old) != 1:
            continue
        line = src.count('\n', 0, i0) + 1
        for k in range(1, len(parts)):
            a = (' %s ' % op).join(parts[:k])
            b = (' %s ' % op).join(parts[k:])
            if op == '&&':
                new = 'if (%s) { if (%s) %s else %s } else %s' % (a, b, T, E, E)
                out['and%d_%d' % (line, k)] = [(old, new)]
            else:
                new = 'if (%s) %s else if (%s) %s else %s' % (a, T, b, T, E)
                out['or%d_%d' % (line, k)] = [(old, new)]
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
