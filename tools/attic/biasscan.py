#!/usr/bin/env python
"""Find the 'constant offset bias' signature tree-wide: functions whose reccmp diff consists of paired
instructions (same mnemonic) where every differing displacement operand differs from ours by ONE constant
(the struct / array base is expressed 8 bytes off, say). That is a struct-layout / accessor-base problem, not a
codegen one (see notes/workers/lay1.md).
usage (from a worktree root, after tools/cmp.sh, with tools/env.sh sourced):
  python tools/biasscan.py [--min 0.3] [--jobs 6] [--out biasscan.txt]
Reads build/reccmp.json via `reccmp-reccmp --json`, runs `reccmp-reccmp --verbose ADDR` for every non-library
function below 100%, and prints  addr  name  score  delta  pairs  (delta = original - ours, hex)."""
import argparse, json, os, re, subprocess, sys, tempfile
import builddir
from concurrent.futures import ThreadPoolExecutor

ANSI = re.compile(r'\x1b\[[0-9;]*m')
DISP = re.compile(r'([+-]) (0x[0-9a-f]+)\b')   # [reg + 0x1c] / [reg - 0x4]
LINE = re.compile(r'^(?:0x[0-9a-f]+)?\s*:\s*([-+])(.*)$')


def parse(text):
    """-> list of (orig_line, ours_line) mismatch groups, in order"""
    orig, ours, groups = [], [], []
    for raw in text.splitlines():
        m = LINE.match(raw)
        if not m:
            if orig or ours:
                groups.append((orig, ours)); orig, ours = [], []
            continue
        ins = re.sub(r'\t\(.*$', '', m.group(2)).strip()
        (orig if m.group(1) == '-' else ours).append(ins)
    if orig or ours:
        groups.append((orig, ours))
    return groups


def disps(ins):
    out = []
    for sign, v in DISP.findall(ins):
        n = int(v, 16)
        out.append(-n if sign == '-' else n)
    return out


def analyse(text):
    deltas, pairs, other = [], 0, 0
    for orig, ours in parse(text):
        if len(orig) != len(ours):
            other += max(len(orig), len(ours)); continue
        for o, u in zip(orig, ours):
            if o.split()[:1] != u.split()[:1]:
                other += 1; continue
            if o.split()[0].startswith('j') or o.split()[0] in ('call',):
                continue
            do, du = disps(o), disps(u)
            if len(do) == len(du) and do and do != du:
                ds = {a - b for a, b in zip(do, du) if a != b}
                if len(ds) == 1:
                    deltas.append(ds.pop()); pairs += 1
                else:
                    other += 1
            elif do != du:
                other += 1
            elif o != u:
                other += 1
    return deltas, pairs, other


def run(addr, build):
    p = subprocess.run(['reccmp-reccmp', '--target', 'LEGORACERS2', '--verbose', addr], cwd=build,
                       capture_output=True, text=True, errors='replace')
    return addr, ANSI.sub('', p.stdout)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--min', type=float, default=0.3)
    ap.add_argument('--jobs', type=int, default=6)
    ap.add_argument('--build', default=builddir.default())
    ap.add_argument('--out')
    a = ap.parse_args()
    js = os.path.join(tempfile.gettempdir(), 'biasscan.json')
    subprocess.run(['reccmp-reccmp', '--target', 'LEGORACERS2', '--json', js], cwd=a.build, capture_output=True)
    ents = [e for e in json.load(open(js))['data']
            if str(e.get('library')) != 'True' and a.min <= float(e['matching']) < 1.0]
    names = {e['address']: (e['name'], float(e['matching'])) for e in ents}
    res = []
    with ThreadPoolExecutor(a.jobs) as ex:
        for addr, text in ex.map(lambda x: run(x, a.build), names):
            deltas, pairs, other = analyse(text)
            if pairs >= 2 and len(set(deltas)) == 1 and other <= 2:
                res.append((addr, names[addr][0], names[addr][1], deltas[0], pairs, other))
    lines = ['%s  %-40s %.1f%%  delta=%s  pairs=%d other=%d' % (r[0], r[1], r[2] * 100, hex(r[3]), r[4], r[5]) for r in res]
    print('\n'.join(lines))
    if a.out:
        open(a.out, 'w').write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    main()
