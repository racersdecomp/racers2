"""regpicks.py - print the PICK-SCORE TERMS of c2's global register colouring, pop by pop (ral1)

usage:
  python tools/regpicks.py src/unit.cpp --fn 0xADDR [--variant SPEC NAME] [--round N] [--all] [--keep DIR]

For every popped range of a colouring round (default: round 1) it prints
  - priority, benefit, references, the available set at insertion and at the pick,
  - its own preference list at insertion and at the pick (register: count; these are SUBTRACTED from the score),
  - every still-uncoloured interfering neighbour (FUN_10732f7c third argument): benefit, registers it can still
    take in the replay, its preference list, and what it adds to the score (preference counts on registers it can
    still take; 100 x benefit on its ONLY remaining register),
  - the logged score array, the replayed one, and the register committed.
A line 'RESIDUAL' names the registers where the replayed score differs from c2's logged score.

Same measurement as regwhatif.py (one compile of the unit under the breakpoint logger); nothing is written to src/.
"""
import argparse
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import regwhatif as rw      # noqa: E402

REG = rw.REG
TABLE = rw.TABLE


def rn(r):
    return REG.get(r, '-' if r is None else 'r%d' % r)


def rset(s):
    return '{' + ' '.join(rn(r) for r in TABLE if r in s) + ''.join(' r%d' % r for r in sorted(s) if r not in TABLE) + '}'


def plist(p):
    return ' '.join('%s:%d' % (rn(r), c) for r, c in p) or '-'


def sarr(sc):
    return ' '.join('%s=%d' % (rn(r), sc[r]) for r in TABLE if sc[r]) or 'all 0'


def dump(unit, addr, variant=None, rounds=(0,), keep=None, brief=False):
    tmp = rw.compile_unit(unit, variant)
    try:
        filt = rw.fn_match(unit, addr)[0]
        log = rw.parse_log(tmp, filt)
        segs = rw.build_rounds(log)
    finally:
        if keep:
            shutil.rmtree(keep, ignore_errors=True)
            shutil.copytree(tmp, keep)
        shutil.rmtree(tmp, ignore_errors=True)
    base = rw.brace_line(unit, addr)
    for s in segs:
        if rounds and s['r'] not in rounds:
            continue
        c = rw.check_round(s)
        nb, av0 = c['nb'], c['av0']
        nodes = rw.allnodes(s)
        rnd = log['rounds'][s['r']]
        print('# round %d: %d pops; commits %s; scores %s' % (s['r'] + 1, len(s['order']),
              'OK' if not c['bad'] else 'MISMATCH %d' % len(c['bad']), 'OK' if not c['sbad'] else 'MISMATCH %d' % len(c['sbad'])))
        if s.get('bp'):
            print('#   BP-1 byte-register pressure: block(s) %s; created by %s; ranges restricted to {esi edi ebp} at their own pick: %s' % (
                sorted(s.get('bp_blocks', ())), ' '.join(nodes[k].desc for k in s.get('bp_trig', ())) or '?',
                ' '.join(nodes[k].desc for k in s['order'] if k in s['bp'])))
        if s.get('inferred'):
            print('#   inferred ghost preferences: ' + ', '.join('%s %s:%d' % (nodes[g].desc, rn(r), d) for g, r, d in s['inferred']))
        gh = [(k, g) for k, g in s.get('ghosts', {}).items() if g.ben > 0]
        if gh:
            print('#   not popped in this round (round ended at a starving commit, or coloured later; a range here with ONE')
            print('#   register left adds 100 x ben to that register in every interfering pick = it reserves the register):')
            for k, g in sorted(gh, key=lambda t: -t[1].pri):
                gl = sorted({base + x['line'] - 1 for x in rnd['refs'].get(k, [])})
                print('#     %-10s pri %4d ben %3d refs %2d avail %-30s lines %s' % (g.desc, g.pri, g.ben, g.refs, rset(g.avail),
                      ','.join(str(x) for x in gl[:16])))
        # step the replay, printing the state in front of each pick
        asg, sc = rw.replay(s, nb, av0, s['order'])
        av = {k: set(v) for k, v in av0.items()}
        done = {}
        ids = rw.idmap(s)
        for k in s['order']:
            n = nodes[k]
            lines = sorted({base + x['line'] - 1 for x in rnd['refs'].get(k, [])})
            print('%-10s pri %4d ben %3d refs %2d tie %3x  lines %s' % (n.desc, n.pri, n.ben, n.refs, n.tie,
                  ','.join(str(x) for x in lines[:12])))
            if n.reg is None and not n.rescued:
                print('     not coloured in this pop (benefit test / no register / split)')
                done[k] = None
                continue
            pk = n.pick
            if k in s.get('bp', ()):
                print('     BP-1: live across the byte-pressure block -> pick limited to {esi edi ebp} if one is left')
            print('     avail at insertion %s  at pick %s  own prefs: insertion %s, pick %s%s' % (
                rset(n.avail), rset(pk[0]) if pk else '?', plist(n.prefs), plist(pk[3]) if pk and len(pk) > 3 else '?',
                '  RESCUED' if n.rescued else ''))
            if pk:
                logged = {ids[i] for i in pk[1] if i in ids}
                unk = [i for i in pk[1] if i not in ids]
                for j in sorted(logged, key=lambda j: -nodes[j].ben):
                    m = nodes[j]
                    if brief and not (m.ben > 0 and (len(av.get(j, ())) == 1 or any(r in av.get(j, ()) for r, _ in m.prefs))):
                        continue
                    a = av.get(j, set())
                    add = []
                    if m.ben > 0:
                        for r, cnt in m.prefs:
                            if r in a:
                                add.append('%s+%d' % (rn(r), cnt))
                        if len(a) == 1:
                            add.append('%s+%d (ONE LEFT)' % (rn(next(iter(a))), 100 * m.ben))
                    print('       nbr %-10s ben %3d can take %-22s prefs %-14s -> %s%s' % (
                        m.desc, m.ben, rset(a), plist(m.prefs), ', '.join(add) or '0',
                        '  (ghost)' if j in s.get('ghosts', {}) else ''))
                if unk:
                    print('       nbr ids without a record: ' + ' '.join('%x' % i for i in unk))
            if n.score:
                print('     score logged   %s' % sarr(n.score))
            if k in sc:
                print('     score replayed %s' % sarr(sc[k]))
                if n.score and any(n.score[r] != sc[k][r] for r in TABLE):
                    print('     RESIDUAL (logged - replayed): ' + ' '.join(
                        '%s%+d' % (rn(r), n.score[r] - sc[k][r]) for r in TABLE if n.score[r] != sc[k][r]))
            print('     -> %s%s' % (rn(n.reg), '' if asg.get(k) == n.reg else '   (replay: %s)' % rn(asg.get(k))))
            done[k] = n.reg
            if n.reg is not None:
                for j in nb[k]:
                    if j in av:
                        av[j].discard(n.reg)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('--fn', required=True)
    ap.add_argument('--variant', nargs=2, metavar=('SPEC', 'NAME'))
    ap.add_argument('--round', type=int, action='append')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--keep', help='copy the logger directory (log.txt, u.asm) here')
    ap.add_argument('--brief', action='store_true', help='list only the neighbours that add to the score')
    a = ap.parse_args()
    rounds = () if a.all else tuple(r - 1 for r in (a.round or [1]))
    dump(a.unit, int(a.fn, 16), tuple(a.variant) if a.variant else None, rounds, a.keep, a.brief)


if __name__ == '__main__':
    main()
