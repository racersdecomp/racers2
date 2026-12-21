#!/usr/bin/env python
"""localwhatif.py - which LOCAL-pass (scratch round robin) events give the original's registers? (res6, 2026-11-29)

  python tools/localwhatif.py src/unit.cpp 0xADDR [--src FILE] [--set DIR] [--no-verify]

The local pass (notes/vc6_register_allocation.md Q1 (a)) gives each block-local temporary the first free,
non-conflicting register of {eax, ecx, edx} at or after ONE per-function cursor, in IL order; hinted and precoloured
temps do not move the cursor. So a scratch-register residue is a sequence of cursor OFFSETS: for every round-robin temp
whose original register is known (tools/localwhy.py maps them), offset = orig - ours (mod 3). Wherever the offset
changes, the original had a different number of rotation steps in the window before that temp.

This tool:
 1. runs localwhy on the function (its table: IL order, path rr/hint/pre, ours, orig, our cursor);
 2. computes the offset per rr temp and the EVENTS (offset changes): window = source lines since the previous pinned
    temp, and what the event asks for (+1 = one more one-use temp / one value fewer named; +2 = one step fewer);
 3. writes the minimal decision file for c2 (tools/c2replay_force.py: `cursor K I` = before the K-th definition pick
    the cursor is entry I) that sets the cursor at each event to ours + offset, and
 4. (unless --no-verify) captures the unit and runs c2 with those decisions: score 100 = the residue is EXACTLY these
    local-pass events (a source lever must produce them); below 100 = there is more (skip/conflict differences,
    post-pass, scheduler) - the score after the forced events says how much of the residue they explain.
A single forced cursor (c2replay force --search cursor) cannot find residues with two or more events; this can.
--shift (rr1): also run the CURSOR-SHIFT trial `tools/knot.py shift UNIT:ADDR` (it needs no pairing of our temps
with the original listing: it forces the cursor one step forward / back at a definition, keeps the best, and prints
the source window where a round-robin step has to be added or removed). It runs by itself, with a hint printed
otherwise, when localwhy maps nothing (NOT-LOCAL / UNMAPPED verdicts can still be a rotation: 0x41dec0 was reported
NOT-LOCAL until the function-name match in reglog was fixed) or when A / B / C stop below 100.
If A (the cursor events) does not reach 100 it also tries B (assign every differing mapped temp its original
register; c2 may fail when that register is busy) and C (each event moved one pick earlier, all three cursor values:
the first differing temp can owe its register to a busy skip, the real event is the temp before it).
Cost: one localwhy + one reglog + one capture, then ~30-50 s per forced run (A, B, 3 per event for C; stops at 100).
Validated (res6, 2026-11-29): 0x403bf0 A = `cursor 1 1; cursor 5 1` -> 100; 0x491220 C = `cursor 28 2; cursor 30 0`
-> 100 (single-decision searches had found neither). 0x4d7460: A 84.62 (no change), so not (only) the cursor.
Levers per event direction (measured; notes/workers/deep1-local.md L1-L3, res6.md):
  +1 (orig one MORE step): a one-use temp in the window in the original: store a value directly instead of through a
     reassigned local, an exit block placed in the window (guard exit, L1), a value read twice instead of cached,
     a live named value that makes the round robin skip a register (busy) at the event.
  +2 (orig one FEWER step): a value of the window named in a local (struct-typed for a struct copy), one call site for
     a duplicated tail (L2), an inline parameter not used at once.
"""
import argparse
import os
import re
import subprocess
import sys
import lr2paths

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SCR = ['eax', 'ecx', 'edx']
CURK = {}   # K -> our cursor before that definition pick (from reglog)
ROW = re.compile(r'^([!* ]?)\s*(\d+)\s+(\d+)\s+(.*?)\s+(rr|hint|pre|other)\s+(\S+)\s+(\S+)(?:\s+(eax|ecx|edx|\?|-))?'
                 r'(?:\s+(eax|ecx|edx|\?|-))?\s*(.*)$')


def run_localwhy(addr, src):
    cmd = [sys.executable, os.path.join(HERE, 'localwhy.py'), addr] + (['--src', src] if src else [])
    out = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, encoding='latin-1').stdout
    rows = []
    for line in out.splitlines():
        if line.startswith('#') or line.startswith('EVENT') or line.startswith('VERDICT') or line.startswith('   '):
            continue
        m = ROW.match(line)
        if m:
            rows.append(dict(mark=m.group(1), n=int(m.group(2)), line=int(m.group(3)), il=m.group(4).strip(),
                             path=m.group(5), ours=m.group(6), orig=m.group(7), cur=m.group(8) or '',
                             notes=m.group(10)))
    verdict = [l for l in out.splitlines() if l.startswith('VERDICT')]
    return rows, (verdict[0] if verdict else 'VERDICT ?'), out


def kmap(unit, addr, src):
    """defined temp name (tNNN) -> K (1-based count of NON-precoloured definitions,
    the numbering of c2replay force `cursor K`); localwhy prints only part of the table, so count from reglog"""
    cmd = [sys.executable, os.path.join(HERE, 'reglog.py'), src or unit, '--fn', addr, '--defs']
    out = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, encoding='latin-1').stdout
    km, k, n = {}, 0, 0
    for line in out.splitlines():
        m = re.search(r':= \S+ (rr|hint|pre|other)', line)
        if not m:
            continue
        if m.group(1) != 'pre':
            k += 1
            km[re.search(r"(t\d+) :=", line).group(1)] = k
            c = re.search(r'cur=(eax|ecx|edx)', line)
            CURK[k] = c.group(1) if c else None
        n += 1
    return km


def events(rows, km):
    """-> list of (K, row, offset, prev pinned row) where the offset changes; K = 1-based definition pick number"""
    off, prev, ev = 0, None, []
    for r in rows:
        if r['path'] == 'pre':
            continue
        tm = re.search(r't\d+', r['il'])
        k = km.get(tm.group(0)) if tm else None
        if k is None:
            continue
        r['K'] = k
        if r['path'] != 'rr' or r['orig'] not in SCR or r['ours'] not in SCR or r['cur'] not in SCR:
            continue
        o = (SCR.index(r['orig']) - SCR.index(r['ours'])) % 3
        if o != off:
            ev.append((k, r, o, prev))
            off = o
        prev = r
    return ev


def shift_trial(a, why):
    """the pairing-free trial: tools/knot.py shift (forced cursor steps, coarse-to-fine)"""
    cmd = [sys.executable, os.path.join(HERE, 'knot.py'), 'shift', '%s:%s' % (os.path.basename(a.unit), a.addr)]
    if a.src:
        cmd += ['--variant', a.src]
    if not a.shift:
        print('NEXT (%s): the cursor-shift trial needs no temp mapping: python tools/knot.py shift %s'
              % (why, ' '.join(cmd[3:])))
        return 0
    print('SHIFT TRIAL (%s): %s' % (why, ' '.join(cmd[1:])), flush=True)
    out = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, encoding='latin-1').stdout
    keep = [l for l in out.splitlines() if re.match(r'(EVENT|WINDOW|SHIFT|   |     K)', l)]
    print(os.linesep.join(keep) if keep else out[-1500:])
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit')
    ap.add_argument('addr')
    ap.add_argument('--src')
    ap.add_argument('--set', help='saved c2replay set to reuse (default build/work-localwhatif/<unit>)')
    ap.add_argument('--no-verify', action='store_true')
    ap.add_argument('--shift', action='store_true', help='also run the cursor-shift trial (tools/knot.py shift)')
    a = ap.parse_args()
    rows, verdict, raw = run_localwhy(a.addr, a.src)
    print(verdict)
    if not rows:
        print(raw[-2000:])
        shift_trial(a, 'localwhy mapped nothing')
        return 1
    ev = events(rows, kmap(a.unit, a.addr, a.src))
    if not ev:
        print('no offset change among the mapped rr temps: nothing for the local pass to explain')
        return shift_trial(a, 'no mapped event')
    dec = []
    for k, r, o, prev in ev:
        i = (SCR.index(r['cur']) + o) % 3
        dec.append('cursor %d %d' % (k, i))
        lo = prev['line'] if prev else min(x['line'] for x in rows)
        need = {1: 'ONE MORE step (or two fewer)', 2: 'ONE FEWER step (or two more)', 0: 'back in step'}[o]
        win = [x for x in rows if prev is None or x['n'] > prev['n']]
        win = [x for x in win if x['n'] < r['n']]
        print('EVENT K=%d (#%d line %d `%s`): original cursor %s, ours %s -> the original has %s in lines %d..%d'
              % (k, r['n'], r['line'], r['il'][:40], SCR[i], r['cur'], need, lo, r['line']))
        for x in win:
            print('     window #%d L%d %-5s %s -> %s  %s' % (x['n'], x['line'], x['path'], x['il'][:50], x['ours'],
                                                          '(step)' if x['path'] == 'rr' else '(no step)'))
    unit = os.path.basename(a.unit)
    work = os.path.join(ROOT, 'build', 'work-localwhatif')
    os.makedirs(work, exist_ok=True)
    df = os.path.join(work, '%s_%s.dec' % (unit, a.addr))
    open(df, 'w').write('\n'.join(dec) + '\n')
    print('decisions (%s): %s' % (df, '; '.join(dec)))
    if a.no_verify:
        return 0
    # alternatives when the cursor events alone do not reach 100 (a busy / conflicting register decides the pick):
    # B = force every differing mapped rr temp's register (assign); C = each event one rr step EARLIER (K-1)
    alt = {'A-cursor': dec}
    alt['B-assign'] = ['assign %d %s' % (r['K'], r['orig']) for r in rows
                       if r.get('K') and r['path'] == 'rr' and r['orig'] in SCR and r['orig'] != r['ours']]
    # C: the first differing pinned temp can owe its register to a BUSY skip, so the real event is one pick earlier
    # (0x491220: the setcc zero temp before the renderer load): move each event to K-1 with every cursor value,
    # keeping the other events as in A
    for j, (k, r, o, prev) in enumerate(ev):
        if k > 1:
            for i in range(3):
                d = list(dec)
                d[j] = 'cursor %d %d' % (k - 1, i)
                alt['C-earlier%d/%s' % (j + 1, SCR[i])] = d
    sd = a.set or os.path.join(work, 'set_' + os.path.splitext(unit)[0])
    cap = [sys.executable, os.path.join(HERE, 'c2replay.py'), 'capture', lr2paths.srcrel(unit), '--out', sd]
    if a.src:
        cap += ['--src', a.src]
    if not a.set:
        subprocess.run(cap, cwd=ROOT, capture_output=True, text=True)
    for name, d in alt.items():
        if not d:
            continue
        open(df, 'w').write('\n'.join(d) + '\n')
        out = subprocess.run([sys.executable, os.path.join(HERE, 'c2replay.py'), 'force', sd, '--fn', a.addr,
                              '--decisions', df], cwd=ROOT, capture_output=True, text=True, encoding='latin-1').stdout
        res = [l for l in out.splitlines() if 'decisions' in l and 'score' in l]
        print('VERIFY %s [%s]: %s' % (name, '; '.join(d), res[-1] if res else out[-800:]))
        if res and 'score 100.00' in res[-1]:
            break
    else:
        return shift_trial(a, 'A / B / C below 100')
    return 0


if __name__ == '__main__':
    sys.exit(main())
