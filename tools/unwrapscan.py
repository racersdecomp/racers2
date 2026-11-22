#!/usr/bin/env python
"""unwrapscan.py - call the forwarded function directly instead of through a one-line forwarding inline (cx22).

  python tools/unwrapscan.py 0xADDR [0xADDR ...] | --list FILE  [--out F.tsv] [--jobs N] [--keep DIR]

A header inline of the form  `RET NAME(PARAMS) { [return] ((T*) this)->NAME2(ARGS); }`  gives every argument a NAME
(the inline's parameter). c2 treats a named value and an expression temporary differently (rule G73), so a call
through the wrapper and the same call written directly can differ in registers only. For each function this tool
rewrites each call site `RECV->NAME(` of such a wrapper to `((T*) RECV)->NAME2(` (one site at a time, then all
sites together), compiles the variant with tools/fscore.py --src and prints the score against the original.
The rewrite is semantically the identity (the wrapper only forwards), so no legality screen is needed; a variant
that does not compile (the receiver is of another class with a member of the same name) prints `nocompile`.
Only wrappers whose ARGS are exactly their parameter names in order are used. Lines: addr unit base site score what.
--list FILE: first 0x... token of each line. Variants are written to --keep DIR (default build/unwrapscan).
"""
import argparse
import concurrent.futures
import glob
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)

WRAP = re.compile(r'^\s*(?:inline\s+)?[\w:\*&\s]+?[\s\*&](\w+)\(([^()]*)\)\s*(?:const\s*)?\{\s*(?:return\s+)?'
                  r'\(\((\w+)\s*\*\)\s*this\)->(\w+)\(([^()]*)\);\s*\}\s*$')


def wrappers():
    w = {}
    for h in glob.glob(os.path.join(ROOT, 'src', '*.h')):
        for line in open(h, errors='replace'):
            m = WRAP.match(line)
            if not m:
                continue
            name, params, cls, real, args = m.groups()
            pn = [p.strip().split(' ')[-1].lstrip('*&') for p in params.split(',') if p.strip() and p.strip() != 'void']
            an = [x.strip() for x in args.split(',') if x.strip()]
            if pn != an:
                continue
            w.setdefault(name, set()).add((cls, real, os.path.basename(h)))
    return w


def fn_span(src, addr):
    m = re.search(r'// FUNCTION: LEGORACERS2 0x%x\b' % addr, src)
    if not m:
        return None
    n = re.search(r'// (FUNCTION|STUB|GLOBAL|SYNTHETIC|LIBRARY): ', src[m.end():])
    return m.start(), (m.end() + n.start()) if n else len(src)


def receiver(text, end):
    """start of the postfix expression that ends at `end` (just before -> or .)"""
    i = end
    while i > 0:
        c = text[i - 1]
        if c in ')]':
            close, opn = c, '(' if c == ')' else '['
            depth, i = 1, i - 1
            while i > 0 and depth:
                i -= 1
                if text[i] == close:
                    depth += 1
                elif text[i] == opn:
                    depth -= 1
            if depth:
                return None
        elif c.isalnum() or c == '_':
            while i > 0 and (text[i - 1].isalnum() or text[i - 1] == '_'):
                i -= 1
        elif c == '>' and i > 1 and text[i - 2] == '-':
            i -= 2
        elif c == '.':
            i -= 1
        elif c == ':' and i > 1 and text[i - 2] == ':':
            i -= 2
        else:
            break
    return i if i < end else None


def sites(body, w):
    out = []
    for m in re.finditer(r'(->|\.)(\w+)\(', body):
        name = m.group(2)
        if name not in w:
            continue
        r0 = receiver(body, m.start())
        if r0 is None:
            continue
        recv = body[r0:m.start()]
        if m.group(1) == '.':
            recv = '&' + recv
        for cls, real, hdr in sorted(w[name]):
            out.append((r0, m.end(), '((%s*) %s)->%s(' % (cls, recv, real), '%s -> %s::%s (%s)' % (name, cls, real, hdr)))
    return out


def score(addr, path):
    p = subprocess.run([sys.executable, os.path.join(HERE, 'fscore.py'), '0x%x' % addr, '--src', path],
                       capture_output=True, text=True, cwd=ROOT)
    m = re.search(r'0x%x\s+([\d.]+)%%.*?\(build ([\d.]+)%%\)' % addr, p.stdout)
    return (float(m.group(1)), float(m.group(2))) if m else (None, None)


def one(addr, w, keep):
    import fscore
    unit = fscore.find_unit(addr, os.path.join(ROOT, 'src'))
    if not unit:
        return ['0x%x\t?\t\t\t\tno unit' % addr]
    ub = os.path.basename(unit[0])
    path = os.path.join(ROOT, 'src', ub)
    src = open(path, newline='').read()
    sp = fn_span(src, addr)
    if not sp:
        return ['0x%x\t%s\t\t\t\tno marker' % (addr, ub)]
    body = src[sp[0]:sp[1]]
    st = sites(body, w)
    if not st:
        return ['0x%x\t%s\t\t0 sites\t\t' % (addr, ub)]
    variants = [([s], 's%d' % k) for k, s in enumerate(st)]
    starts = {}
    for s in st:
        starts.setdefault(s[0], s)
    if len(starts) > 1:
        variants.append((sorted(starts.values()), 'all'))
    lines = []
    for edits, tag in variants:
        b = body
        for r0, e, new, _ in sorted(edits, reverse=True):
            nm = re.search(r'(->|\.)\w+\($', b[r0:e])
            b = b[:r0] + new + b[e:]
        p = os.path.join(keep, '%s_%x_%s.cpp' % (ub[:-4], addr, tag))
        open(p, 'w', newline='').write(src[:sp[0]] + b + src[sp[1]:])
        sc, base = score(addr, p)
        lines.append('0x%x\t%s\t%s\t%s\t%s\t%s' % (addr, ub, '' if base is None else '%.2f' % base, tag,
                                                  'nocompile' if sc is None else '%.2f' % sc,
                                                  '; '.join(x[3] for x in edits)))
    return lines


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--list')
    ap.add_argument('--out')
    ap.add_argument('--jobs', type=int, default=6)
    ap.add_argument('--keep', default=os.path.join(ROOT, 'build', 'unwrapscan'))
    a = ap.parse_args()
    addrs = [int(x, 16) for x in a.addrs]
    if a.list:
        for line in open(a.list):
            m = re.search(r'0x[0-9a-fA-F]+', line)
            if m:
                addrs.append(int(m.group(0), 16))
    os.makedirs(a.keep, exist_ok=True)
    w = wrappers()
    print('# %d forwarding wrappers in src/*.h' % sum(len(v) for v in w.values()), flush=True)
    out = open(a.out, 'w') if a.out else None
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        for lines in ex.map(lambda ad: one(ad, w, a.keep), addrs):
            for l in lines:
                print(l, flush=True)
                if out:
                    out.write(l + '\n')
                    out.flush()
    return 0


if __name__ == '__main__':
    sys.exit(main())
