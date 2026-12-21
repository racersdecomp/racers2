"""x87why.py - ONE verdict per x87 residue site: which settled rule explains it and what the lever is (x87t1, 2026-12-05).

  python tools/x87why.py 0xADDR [0xADDR ...] [--deep]     per function: every x87 hunk -> rule id + lever
  python tools/x87why.py --all [--tsv OUT] [--rows FILE]   every x87-tagged row of notes/residue_tally.tsv (or FILE:
                                                           first column = address) -> per-site TSV + rule summary

Reads the LAST build (tools/cmp.sh -> build/reccmp.json) through the existing detectors; it adds no new theory:
  - tools/x87census.py hunks (mechanism per hunk: SLOT / MOVE / BLOCK / LOADORDER / ORDER / OPERAND / EXPR / DUP /
    SPILL / STORE / CONST / ADDR / COMPARE)
  - tools/deadfst.py (original-only dead `fst` = X61 after fsqrt/fsin/.., X62 after an in-place Vector op)
  - the operand kinds of each swapped pair (frame local / global DATA / literal FLOAT / [reg+d] pointer)
and maps each hunk to the state_of_the_art / matching_rules rule whose SIGNATURE it shows:
  FX-N3     swapped operands, one a global/static DATA operand: symbol pool (fxorder.py 0xADDR)
  FX-N3a    literal vs named constant (a float literal never loads before a variable)
  FX-N1     swapped operands, both frame locals / pieces of local aggregates: first-reference numbering
  X16-TIE   swapped [reg+d] operands through different pointers: user-id mod 8 / temp-id mod 4 hash tie
            (tieshift.py), when every local respelling is flat -> X31 absolute temp id (poolsweep.py)
  ANC       same instruction, other base register / displacement inside a struct walk: induction anchor (ivanchor.py)
  FP-A1     `fld st(k); fop [m]` vs `fld [m]; fop st(k)` / `fop [m]` vs `fld [m]; fop st(1)`: resident-vs-memory
            operand = where the scalar is DEFINED relative to its first use
  XR2       `fld [x]; fcomp st(1)` vs `fcomp [x]` / `fcom` vs `fcomp`: assignment inside the condition or not
  XR1       an `fstp st(0)` on one side only: a value kept on the stack across blocks = re-evaluated pure expression
  X59       orig `fstp [s] .. fld [s]` vs ours `fst [s]` (or the reverse): named accumulator `float t = A; t += rest;`
  FP-P1     orig `fst [s]; fop` vs ours `fstp [s]; fld [s]`: embedded op-assign `(r.z += s.z) * n.z`
  X61 / X62 original-only dead fst (deadfst.py)
  X57/FX-R1 a float stored to the frame on one side only, otherwise the same code: residency (fpres.py / fpforce.py)
  X58       `fld a; fstp b` copy on one side only: float VALUE vs plain l-value copy (integer mov on the other side)
  CSE       `fld st(k)` vs a memory reload of the same value: c2 CSE ended or not (fx10 CSE-1 kills, recompute.py)
  FRAME     SLOT hunk: only the frame displacement differs (not x87: FR rules / slotorder)
  STMT      BLOCK / MOVE hunk: statement / block placement (not x87: schedwhy / cfgcmp)
  UNKNOWN   none of the signatures: the real research (c2replay / ilsolve)
--deep (one function): also runs fxorder.py 0xADDR (operand compares and their symbol ids) and tieshift.py.
"""
import argparse
import os
import re
import subprocess
import sys
from collections import Counter, defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAIN = (os.environ.get('LR2_SHARED') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')))

LEVER = {
    'FX-N3': 'symbol pool: own symbols 0x01-0x1f, globals from 0x20, later own symbols above; larger id loads first. '
             'Lever: count of own symbols before the local (case / block order, counters, named locals, inline members); '
             'run fxorder.py 0xADDR --probe',
    'FX-N3a': 'a float LITERAL never loads before a variable: original local-first vs our named const = write the literal '
              '(check the constant\'s other users)',
    'FX-N1': 'first-reference numbering (later referenced = larger id = loaded first). Levers: plain component statements '
             '<-> inline members, scalar defined inside its first use, single-use float local hoisted before the statement '
             '(fxorder.py LEVERS L-HOIST/L-EMBED/L-MEMBER/L-DECL/L-ORDER; tiepredict.py --ids)',
    'X16-TIE': 'hash tie on base ids ([sym+d]: id mod 8, [tmp+d]: id mod 4): tieshift.py 0xADDR names the shift plan; '
               'if every local respelling is flat run poolsweep.py unit 0xADDR (X31 absolute temp id mod 1024)',
    'ANC': 'loop induction anchor (ANC1/IVM): the stepped field = first float field after the int fields in LAST-USE '
           'order; move a field\'s last use (ivanchor.py). ANC3: in-pair order / a += b vs b + a compile identically',
    'FP-A1': 'a float defined INSIDE its first use (`a = t.x * (s = m);`) gives `fld st(0); fmul [m]` there; defined '
             'before = `fld [m]; fmul st(1)`. FP-A2: `x = A; x *= B;` evaluates A first',
    'XR2': '`if ((x = e) > c) y = x;` -> `fld st(0); fcomp [c]`; `x = e; if (x > c)` -> `fcom [c]`',
    'XR1': 'orig keeps the value (fst + later fop with no load + `fstp st(0)` on side exits) = the source evaluated the '
           'same pure expression again at that read; re-evaluate at that one read only (reverse: ours keeps it)',
    'X59': 'orig `fstp [s]; fld [A]; fop [s]` vs ours `fst [s]; fop [A]` -> `float t = A; t += rest;` (X60 full chain '
           '`t = len; t /= w; t *= s; t += age;`)',
    'FP-P1': 'orig `fst [m]; fop` = value used in st0 unrounded: embedded op-assign `(r.z += s.z) * n.z`; ours '
             'fstp+reload',
    'X61': '(float) cast of a double INSIDE a larger expression stores the rounded value (dead `fst [tmp]`)',
    'X62': '`Vector v = src; v -= b; float sq = v.LengthSqZyx();` keeps the store of the last piece',
    'X57/FX-R1': 'residency: equal-weight candidates by earliest LAST definition (X57); weights = defs + uses x '
                 '2^depth (FX-R1). fpres.py unit --fn 0xADDR, confirm with fpforce.py --each; lever = order of the '
                 'assignments / last uses, or a named float local (X6 rounding point)',
    'X58': 'float copy: `mov` when src is a plain memory l-value, `fld; fstp` when src is a float VALUE (named float '
           'local, inline getter, expression); NOFWD: one statement per member from an inline float accessor',
    'CSE': 'stack copy vs memory reload: c2 CSE across statements unless something between can write it (fx10 CSE-1); '
           'recompute.py 0xADDR; OPS-MEMBER: inline Vector op on a member keeps each store and reloads',
    'X63': 'named length: `float len = v.LengthSq(); len = (float) sqrt(len);` keeps the pieces resident',
    'FRAME': 'not x87: frame slot only (slotorder.py --orig / framescan.py)',
    'STMT': 'not x87: statement / block placement (schedwhy.py --mixed, cfgcmp.py)',
    'UNKNOWN': 'no settled signature: decode with c2replay / ilsolve.py and write the rule',
}

RE_MEM = re.compile(r'\[([^\]]+)\]')


def opkind(op):
    """frame | data | lit | ptr | st"""
    if op.startswith('st'):
        return 'st'
    m = RE_MEM.search(op)
    if not m:
        return 'reg'
    s = m.group(1)
    if '(FLOAT)' in s or '(DOUBLE)' in s:
        return 'lit'
    if '(DATA)' in s or '(OFFSET)' in s:
        return 'data'
    if s.startswith('esp') or s.startswith('ebp -'):
        return 'frame'
    return 'ptr'


def ins(text):
    return [t.strip() for t in text.split(';') if t.strip()]


def operands(seq):
    out = []
    for i in seq:
        parts = i.split(None, 1)
        if len(parts) == 2 and parts[0].startswith('f'):
            for o in parts[1].split(','):
                o = o.strip().replace('dword ptr ', '').replace('qword ptr ', '')
                out.append(o)
    return out


def base(op):
    m = RE_MEM.search(op)
    if not m:
        return None
    return re.split(r'\s*[+-]\s*', m.group(1))[0]


def classify(mech, orig, ours):
    O, R = ins(orig), ins(ours)
    jo, jr = ' ; '.join(O), ' ; '.join(R)
    if mech == 'SLOT':
        return 'FRAME'
    if mech in ('BLOCK', 'MOVE'):
        return 'STMT'
    # literal vs named const
    if ('(FLOAT)' in jo) != ('(FLOAT)' in jr) and (('(DATA)' in jo) or ('(DATA)' in jr)):
        return 'FX-N3a'
    if mech == 'CONST':
        return 'FX-N3a' if ('(FLOAT)' in jo + jr) else 'UNKNOWN'
    # compare forms
    if re.search(r'fcomp? st\(1\)', jo + jr) and ('fcomp dword' in jo + jr or 'fcom dword' in jo + jr):
        return 'XR2'
    if mech == 'COMPARE' or (('fcom ' in jo) != ('fcom ' in jr)):
        return 'XR2'
    # accumulator / embedded op-assign
    so = re.search(r'fstp dword ptr \[(esp [^\]]+)\]', jo)
    if so and 'fst dword ptr [%s]' % so.group(1) in jr:
        return 'X59'
    sr = re.search(r'fstp dword ptr \[(esp [^\]]+)\]', jr)
    if sr and 'fst dword ptr [%s]' % sr.group(1) in jo:
        return 'FP-P1'
    if mech == 'STORE':
        if ('fst ' in jo) != ('fst ' in jr):
            return 'FP-P1' if 'fst ' in jo else 'X59'
    # one-sided fstp st(0)
    if O == ['fstp st(0)'] or R == ['fstp st(0)'] or (('fstp st(0)' in jo) != ('fstp st(0)' in jr) and mech == 'DUP'):
        return 'XR1'
    # resident vs memory operand
    ko = [opkind(x) for x in operands(O)]
    kr = [opkind(x) for x in operands(R)]
    if ('st' in ko) != ('st' in kr) or re.search(r'fld st\(\d\) ; f(mul|add|sub|div)r? dword', jo + ' | ' + jr):
        if mech in ('DUP',) and re.match(r'fld st\(\d\)$', jo or 'x') and not jr:
            return 'CSE'
        if any(re.match(r'f(mul|add|sub|div)r?p? st', x) for x in O + R) or 'fld st(' in jo + jr:
            # same memory operand on both sides, one side via st(k)
            mo = set(o for o in operands(O) if opkind(o) != 'st')
            mr = set(o for o in operands(R) if opkind(o) != 'st')
            if mo & mr or not mo or not mr:
                return 'FP-A1'
    if mech == 'DUP':
        return 'CSE'
    if mech == 'SPILL':
        # pure copy one side
        if re.fullmatch(r'fld dword ptr \[[^\]]+\] ; fstp dword ptr \[[^\]]+\]', jo or jr) and not (jo and jr):
            return 'X58'
        return 'X57/FX-R1'
    if mech == 'ADDR':
        return 'ANC'
    if mech in ('LOADORDER', 'OPERAND', 'ORDER', 'EXPR'):
        mo, mr = operands(O), operands(R)
        kinds = set(opkind(o) for o in mo + mr)
        if 'data' in kinds and ('frame' in kinds or 'ptr' in kinds):
            return 'FX-N3'
        if 'lit' in kinds and kinds & {'frame', 'ptr'}:
            return 'FX-N3a'
        if sorted(mo) == sorted(mr) and mo:
            ks = set(opkind(o) for o in mo)
            if ks <= {'frame', 'st'}:
                return 'FX-N1'
            bases = set(base(o) for o in mo if opkind(o) == 'ptr')
            return 'X16-TIE' if len(bases) > 1 else 'ANC'
        if mech == 'OPERAND':
            bo = set(base(o) for o in mo if base(o))
            br = set(base(o) for o in mr if base(o))
            if bo == br:
                return 'ANC'  # same base, other displacement: sum-term / anchor
            return 'ANC'
        if (not mo) != (not mr):
            # x87 code on one side only: residency or a moved sub-expression
            if any(x.startswith('fstp dword ptr [esp') for x in O + R):
                return 'X57/FX-R1'
            return 'STMT'
        if kinds <= {'frame', 'st'}:
            return 'FX-N1'
        if 'ptr' in kinds:
            return 'X16-TIE'
    return 'UNKNOWN'


def run(cmd, timeout=900):
    p = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=timeout)
    return p.stdout + p.stderr


def census(addrs, scratch):
    lst = os.path.join(scratch, 'x87why_list.txt')
    tsv = os.path.join(scratch, 'x87why_census.tsv')
    with open(lst, 'w') as f:
        f.write('\n'.join(addrs) + '\n')
    run([sys.executable, 'tools/x87census.py', '--list', lst, '--tsv', tsv])
    rows = []
    for line in open(tsv, encoding='utf8'):
        c = line.rstrip('\n').split('\t')
        if len(c) >= 7 and c[0].startswith('0x'):
            rows.append(c)
    return rows


def deadfst(scratch):
    out = run([sys.executable, 'tools/deadfst.py', '--all'])
    res = {}
    for line in out.splitlines():
        m = re.match(r'(0x[0-9a-f]+)\s+([\d.]+)\s+.*orig (\d+) ours (\d+)\s*(.*)', line)
        if m and int(m.group(3)) > int(m.group(4)):
            tail = m.group(5)
            res[m.group(1)] = ('X61' if re.search(r'\((fsqrt|fsin|fcos|fpatan)\)', tail) else 'X62',
                               int(m.group(3)) - int(m.group(4)))
    return res


def scores():
    import json
    p = os.path.join(ROOT, 'build', 'reccmp.json')
    s = {}
    try:
        data = json.load(open(p, encoding='utf8'))
        for e in data.get('data', data if isinstance(data, list) else []):
            a = e.get('address') or e.get('orig_addr')
            if a:
                s[a.lower() if isinstance(a, str) else hex(a)] = e.get('matching', e.get('score'))
    except Exception:
        pass
    return s


def tally_rows(path):
    out = []
    for line in open(path, encoding='utf8'):
        c = line.rstrip('\n').split('\t')
        if c and c[0].startswith('0x') and (len(c) < 4 or 'x87' in line):
            out.append(c[0])
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--rows', default=os.path.join(MAIN, 'notes', 'residue_tally.tsv'))
    ap.add_argument('--tsv')
    ap.add_argument('--deep', action='store_true')
    ap.add_argument('--skip-frame', action='store_true', help='hide FRAME / STMT hunks in the per-site listing')
    a = ap.parse_args()
    addrs = [x.lower() for x in a.addrs]
    if a.all:
        addrs += tally_rows(a.rows)
    if not addrs:
        ap.error('give 0xADDR or --all')
    scratch = os.path.join(ROOT, 'build', 'scratch-x87why')
    os.makedirs(scratch, exist_ok=True)
    rows = census(addrs, scratch)
    dead = deadfst(scratch)
    per = defaultdict(list)
    for c in rows:
        fn, unit, mech, nbytes, at, orig, ours = c[:7]
        rule = classify(mech, orig, ours)
        per[fn].append((at, mech, rule, float(nbytes), orig, ours, unit))
    for fn, (rule, n) in dead.items():
        if fn in addrs:
            per[fn].append(('-', 'DEADFST', rule, float(n * 6), 'orig-only dead fst x%d' % n, '', ''))
    tsv = open(a.tsv, 'w', encoding='utf8') if a.tsv else None
    if tsv:
        tsv.write('fn\tunit\tsite\tmech\trule\tbytes\torig\tours\tlever\n')
    summ = Counter()
    fnrule = {}
    for fn in addrs:
        sites = per.get(fn, [])
        x87 = [s for s in sites if s[2] not in ('FRAME', 'STMT')]
        byrule = Counter()
        for s in sites:
            byrule[s[2]] += s[3]
        fnrule[fn] = byrule
        if not a.all or not a.tsv:
            print('== %s  %s  sites %d (x87 %d)  %s' % (fn, sites[0][6] if sites else '?', len(sites), len(x87),
                  ', '.join('%s %.0f' % kv for kv in byrule.most_common())))
            for at, mech, rule, nb, orig, ours, unit in sites:
                if a.skip_frame and rule in ('FRAME', 'STMT'):
                    continue
                print('  %-9s %-9s %-10s %3.0fB  orig: %s' % (at, mech, rule, nb, orig[:110]))
                print('  %-41s ours: %s' % ('', ours[:110]))
            for r in sorted(set(s[2] for s in sites)):
                print('  LEVER %-9s %s' % (r, LEVER[r]))
        for at, mech, rule, nb, orig, ours, unit in sites:
            summ[rule] += nb
            if tsv:
                tsv.write('\t'.join([fn, unit, at, mech, rule, '%.0f' % nb, orig, ours, LEVER[rule]]) + '\n')
    if tsv:
        tsv.close()
    print('\n| rule | bytes | fns | lever |')
    print('|---|---|---|---|')
    for r, b in summ.most_common():
        nf = sum(1 for fn in fnrule if fnrule[fn].get(r))
        print('| %s | %.0f | %d | %s |' % (r, b, nf, LEVER[r][:90]))
    if a.deep and len(addrs) == 1:
        print('\n-- fxorder.py %s' % addrs[0])
        print(run([sys.executable, 'tools/fxorder.py', addrs[0]])[-4000:])
        print('\n-- tieshift.py %s' % addrs[0])
        print(run([sys.executable, 'tools/tieshift.py', addrs[0]])[-3000:])


if __name__ == '__main__':
    main()
