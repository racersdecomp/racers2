"""L19 duplicated-block scan (res13): non-exact functions where tail duplication may be the lever.

  python tools/dupscan.py [--min 2] [--top 60] [--fn 0xADDR] [--reccmp build/reccmp.json]

Two signals per non-exact function (score < 100 in reccmp.json):
  SRC  our source repeats a sequence of >= 2 statements (b310 0x4f19d0: the original's second copy is c2's L19 tail
       duplication; writing it twice changes use counts and register assignment -> write it ONCE / shared exit).
  ODUP the ORIGINAL listing has a duplicated run (>= --min instructions, identical up to register names, ending in
       jmp/ret) that is duplicated FEWER times in ours (reverse: copy the tail into the branch in source, aisupervisor
       0x449750 deep14; or the shared tail costs <= 20 units and the original kept a jump-free arm).
  RDUP the reverse: ours duplicates a run the original has once (we wrote a copy the original did not have, or c2
       copied a tail in ours that the original reached by a jump).
Output: one line per function with the signals, size and unmatched bytes (rank), most unmatched first.
"""
import argparse
import bisect
import csv
import glob
import json
import os
import re
import sys

import capstone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHARED = (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')))
ORIG = os.path.join(SHARED, 'iso', 'install', 'LEGO Racers 2.exe')

REGS = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?[sb]p|st\(\d\)|st)\b')
HEX = re.compile(r'0x[0-9a-f]+')


class PE:
    def __init__(self, path):
        self.d = open(path, 'rb').read()
        d = self.d
        pe = int.from_bytes(d[0x3c:0x40], 'little')
        nsec = int.from_bytes(d[pe + 6:pe + 8], 'little')
        opt = int.from_bytes(d[pe + 20:pe + 22], 'little')
        self.base = int.from_bytes(d[pe + 52:pe + 56], 'little')
        self.secs = []
        s = pe + 24 + opt
        for i in range(nsec):
            o = s + 40 * i
            va = int.from_bytes(d[o + 12:o + 16], 'little')
            vs = int.from_bytes(d[o + 8:o + 12], 'little')
            raw = int.from_bytes(d[o + 20:o + 24], 'little')
            self.secs.append((self.base + va, vs, raw))

    def read(self, va, n):
        for sva, vs, raw in self.secs:
            if sva <= va < sva + vs:
                off = raw + va - sva
                return self.d[off:off + n]
        return b''


MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def norm(ins):
    m = ins.mnemonic
    op = ins.op_str
    if m.startswith('j') or m == 'call':
        return m + ' L'
    op = HEX.sub(lambda x: 'G' if int(x.group(0), 16) >= 0x400000 else x.group(0), op)
    op = re.sub(r'esp \+ 0x[0-9a-f]+', 'esp + S', op)
    if m in ('add', 'sub') and op.startswith('esp,'):
        op = 'esp, S'
    op = REGS.sub('r', op)
    return m + ' ' + op


def listing(pe, va, size):
    return [(i.address, norm(i), i.size, i.mnemonic, i.op_str) for i in MD.disasm(pe.read(va, size), va)]


def dupruns(lst, minlen):
    """Maximal duplicated runs ending in an unconditional transfer: {run tuple: count}."""
    ends = [k for k, x in enumerate(lst) if x[3] in ('jmp', 'ret')]
    runs = {}
    for a in range(len(ends)):
        for b in range(a + 1, len(ends)):
            i, j = ends[a], ends[b]
            k = 0
            while i - k >= 0 and j - k > i and lst[i - k][1] == lst[j - k][1]:
                k += 1
            if k >= minlen:
                key = tuple(x[1] for x in lst[i - k + 1:i + 1])
                byt = sum(x[2] for x in lst[i - k + 1:i + 1])
                cur = runs.get(key)
                runs[key] = (max(2, (cur[0] + 1) if cur else 2), byt)
    # keep maximal keys (drop suffixes of longer keys with the same count)
    out = {}
    for key, v in runs.items():
        if any(len(o) > len(key) and o[-len(key):] == key and runs[o][0] >= v[0] for o in runs):
            continue
        out[key] = v
    return out


EPI = re.compile(r'^(pop r|ret.*|add esp, S|mov r, r|xor r, r|leave |fstp st\(0\))$')


def is_epi(key):
    return all(EPI.match(x) for x in key)


def run_sites(lst, key):
    s = [x[1] for x in lst]
    n = len(key)
    return [i for i in range(len(s) - n + 1) if tuple(s[i:i + n]) == key]


def lines_in(lines, lo, hi):
    """source lines with a PDB line record in [lo, hi)"""
    i = bisect.bisect_left(lines, (lo,))
    out = set()
    while i < len(lines) and lines[i][0] < hi:
        out.add(lines[i][2])
        i += 1
    return out


def count_run(lst, key):
    s = [x[1] for x in lst]
    n = len(key)
    return sum(1 for i in range(len(s) - n + 1) if tuple(s[i:i + n]) == key)


STMT_SKIP = re.compile(r'^(break|continue|return\b.*|else|\w+\+\+|\+\+\w+|\w+--|i = 0|\{|\})$')


LOOPKW = re.compile(r'^(for|while|do|switch|case|default)\b')


def src_functions():
    out = {}
    for f in glob.glob(os.path.join(ROOT, 'src', '*.cpp')):
        txt = open(f, encoding='latin-1').read()
        for m in re.finditer(r'// FUNCTION: LEGORACERS2 (0x[0-9a-f]+)', txt):
            p = txt.find('{', m.end())
            semi = txt.find(';', m.end())
            if p < 0 or (0 <= semi < p and txt[m.end():semi].count('(') == 0):
                continue
            depth, q = 0, p
            while q < len(txt):
                if txt[q] == '{':
                    depth += 1
                elif txt[q] == '}':
                    depth -= 1
                    if depth == 0:
                        break
                q += 1
            out[int(m.group(1), 16)] = (os.path.basename(f), txt[p:q + 1], txt.count('\n', 0, p) + 1)
    return out


def stmts(body):
    body = re.sub(r'//[^\n]*', '', body)
    body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
    toks = re.split(r'(;|\{|\})', body)
    out = []
    for t in toks:
        t = ' '.join(t.split())
        if t and t not in (';',):
            out.append(t)
    return [s for s in out if s not in ('{', '}')]


TAILNEXT = re.compile(r'^(\}|return\b.*|break|continue|goto \w+)$')


def src_tail_repeats(body, minw=1):
    """identical statement runs that END an arm (followed by `}` / return / break / goto) at two places: b310 shape"""
    body = re.sub(r'//[^\n]*', '', body)
    body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
    s = [' '.join(t.split()) for t in re.split(r'(;|\{|\})', body)]
    s = [t for t in s if t and t != ';']
    out = []
    for w in range(5, minw - 1, -1):
        for i in range(len(s) - w):
            win = tuple(s[i:i + w])
            if any(x in ('{', '}') or LOOPKW.match(x) or x.startswith('if ') or x.startswith('if(') or x == 'else'
                   for x in win):
                continue
            if all(STMT_SKIP.match(x) for x in win) or sum(len(x) for x in win) < 18:
                continue
            if i == 0 or s[i - 1] not in ('{', '}', 'else') and not s[i - 1].startswith(('if', 'else')):
                pass
            if not TAILNEXT.match(s[i + w]):
                continue
            for j in range(i + w + 1, len(s) - w):
                if tuple(s[j:j + w]) == win and TAILNEXT.match(s[j + w]):
                    if not any(set(win) <= set(b) for b in out):
                        out.append(win)
                    break
    return out


def src_repeats(body, minw=2):
    s = stmts(body)
    best = []
    seen = set()
    for w in range(6, minw - 1, -1):
        for i in range(len(s) - w + 1):
            win = tuple(s[i:i + w])
            if win in seen or all(STMT_SKIP.match(x) for x in win) or any(LOOPKW.match(x) for x in win):
                continue
            if sum(len(x) for x in win) < 20:
                continue
            for j in range(i + w, len(s) - w + 1):
                if tuple(s[j:j + w]) == win:
                    if not any(set(win) <= set(b) for b in best):
                        best.append(win)
                    seen.add(win)
                    break
    return best


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--reccmp', default=os.path.join(ROOT, 'build', 'reccmp.json'))
    ap.add_argument('--min', type=int, default=3)
    ap.add_argument('--top', type=int, default=80)
    ap.add_argument('--fn')
    ap.add_argument('--show', action='store_true')
    a = ap.parse_args()
    data = json.load(open(a.reccmp))['data']
    sizes = {}
    with open(os.path.join(SHARED, 'ghidra_out2', 'functions.csv')) as f:
        for r in csv.DictReader(f):
            sizes[int(r['address'], 16)] = int(r['size'])
    starts = []
    for line in open(os.path.join(ROOT, 'build', 'LEGORacers2.map'), encoding='latin-1'):
        m = re.match(r'\s*0001:[0-9a-f]+\s+\S+\s+([0-9a-f]{8})', line)
        if m:
            starts.append(int(m.group(1), 16))
    starts = sorted(set(starts))
    orig = PE(ORIG)
    ours = PE(os.path.join(ROOT, 'build', 'LEGORacers2.exe'))
    srcs = src_functions()
    try:
        sys.path.insert(0, os.path.join(ROOT, 'tools'))
        import sibidiom
        sibidiom.BUILD = os.path.join(ROOT, 'build')
        lines = sibidiom.pdb_lines()
    except Exception as ex:  # noqa
        print('dupscan: no PDB lines (%s): L19F off' % ex, file=sys.stderr)
        lines = []
    rows = []
    for e in data:
        sc = e.get('matching', 1)
        if sc >= 1 or not e.get('recomp'):
            continue
        va = int(e['address'], 16)
        if a.fn and va != int(a.fn, 16):
            continue
        rva = int(e['recomp'], 16)
        osz = sizes.get(va)
        if not osz:
            continue
        k = bisect.bisect_right(starts, rva)
        rsz = (starts[k] - rva) if k < len(starts) else osz
        lo, lr = listing(orig, va, osz), listing(ours, rva, min(rsz, osz * 3))
        sig = []
        od = dupruns(lo, a.min)
        for key, (n, byt) in od.items():
            n = count_run(lo, key)
            nr = count_run(lr, key)
            if nr < n:
                sig.append('ODUP %dx%dB ours %d: %s' % (n, byt, nr, ' | '.join(key[-3:])))
        rd = dupruns(lr, a.min)
        for key, (n, byt) in rd.items():
            n = count_run(lr, key)
            no = count_run(lo, key)
            if no < n:
                sig.append('RDUP %dx%dB orig %d: %s' % (n, byt, no, ' | '.join(key[-3:])))
            if is_epi(key) or no < 2 or not lines:
                continue
            # forward (b310): ours has copies from DIFFERENT source lines and the original has the copies too
            sets = []
            tails = set()
            for i in run_sites(lr, key):
                last = lr[i + len(key) - 1]
                sets.append(lines_in(lines, lr[i][0], last[0] + last[2]))
                tails.add(last[4] if last[3] == 'jmp' else last[3])
            src2 = [s for s in sets if s]
            if len(src2) >= 2 and all(not (src2[0] & s) for s in src2[1:]):
                tag = 'L19F*' if len(tails) == 1 and len(key) >= 3 else 'L19F'
                sig.insert(0, tag + ' %dx%dB orig %d lines %s: %s' % (
                    n, byt, no, ' / '.join(','.join(map(str, sorted(s))) for s in src2), ' | '.join(key[-4:])))
        for key, (n, byt) in od.items():
            if is_epi(key):
                continue
            nr = count_run(lr, key)
            if nr < count_run(lo, key):
                # mnemonic-only recount: operand-only differences (x87 order, registers) are not a missing copy
                mk = tuple(x.split(' ')[0] for x in key)
                mlo = [(0, x[3]) for x in lo]
                mlr = [(0, x[3]) for x in lr]
                mo, mr = count_run(mlo, mk), count_run(mlr, mk)
                if mr < mo:
                    sig.insert(0, 'L19R %dx%dB ours %d (mnemonics %d/%d): %s' % (
                        count_run(lo, key), byt, nr, mo, mr, ' | '.join(key[-4:])))
        if va in srcs:
            for win in src_tail_repeats(srcs[va][1]):
                sig.insert(0, 'SRCT %d stmts: %s' % (len(win), ' ; '.join(win)[:160]))
            for win in src_repeats(srcs[va][1]):
                sig.append('SRC %d stmts: %s' % (len(win), ' ; '.join(win)[:150]))
        if sig:
            unit = srcs.get(va, ('?',))[0]
            rows.append((osz * (1 - sc), va, sc * 100, osz, unit, e.get('name', ''), sig))
    rows.sort(reverse=True)
    for un, va, sc, osz, unit, name, sig in rows[:a.top]:
        print('0x%x %6.2f %5dB unm %5.0f %s %s' % (va, sc, osz, un, unit, name))
        for s in sig[:6 if not a.show else 99]:
            print('    ' + s)
    print('%d functions with a signal' % len(rows), file=sys.stderr)


if __name__ == '__main__':
    main()
