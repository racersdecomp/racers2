#!/usr/bin/env python
"""c2replay_table.py - the mutation table of notes/c2replay.md: every mutation kind of tools/c2replay_mut.py on a list
of functions, one line per run and a summary per (function, kind).

  python tools/c2replay_table.py OUT.tsv [UNIT:0xADDR ...]      (default list = FUNCS below)

Needs the saved sets (python tools/c2replay.py capture UNIT.cpp). One process, runs in sequence (two runs of one saved
set must not overlap). About 3 s a run.
"""
import sys
import os

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import c2replay as C  # noqa: E402
import c2replay_mut as M  # noqa: E402

# rule G10's examples (notes/vc6_g10.md) and register-only rows of notes/regwhatif_table.md
FUNCS = ['minifig.cpp:0x450e70', 'mech.cpp:0x446790', 'gmworld.cpp:0x49ae80', 'hudgraphics.cpp:0x434ed0',
         'hudgraphics.cpp:0x4360d0', 'gameflow.cpp:0x428650', 'controller.cpp:0x4b85a0', 'objectlist.cpp:0x4a3840',
         'textparse.cpp:0x45de20', 'display.cpp:0x4ab820']
SHIFTS = [1, 2, 3, 4, 5, 6, 7, 8, 16, 24, 32, 40, 48, 56, 63]
PLAN = [('null', [(0, 0, 'own')]), ('move', [(0, 0, 'own')]), ('shift', [(0, 0, 'own')]),
        ('keyshift', [(64, 0, 'own')] + [(n, 0, 'own') for n in SHIFTS]),
        ('keyshift-all', [(64, 0, 'all'), (1, 0, 'all'), (2, 0, 'all'), (32, 0, 'all')]),
        ('localkeys', [(64, 0, 'own'), (1, 0, 'own'), (2, 0, 'own'), (32, 0, 'own')]),
        ('pad', [(1, 0, 'own'), (2, 0, 'own'), (7, 0, 'own'), (64, 0, 'own')]),
        ('gpad', [(1, 0, 'own'), (7, 0, 'own'), (64, 0, 'own')]),
        ('reorder', [(0, i, 'own') for i in range(6)]),
        ('swapstmt', [(0, i, 'own') for i in range(3)]),
        ('flag', [(8, i, 'own') for i in range(3)] + [(13, i, 'own') for i in range(3)]),
        ('unname', [(0, i, 'own') for i in range(3)]),
        ('lines', [(1, 0, 'own'), (1000, 0, 'own')])]


def main():
    out = open(sys.argv[1], 'w')
    funcs = sys.argv[2:] or FUNCS
    sc = C.Score()
    for uf in funcs:
        unit, fn = uf.split(':')
        C.refresh(C.set_dir(unit))
        for kind, runs in PLAN:
            tally = {'same': 0, 'changed': 0, 'failed': 0, 'na': 0, 'others': 0}
            scores = set()
            for n, at, which in runs:
                res = M.run_mut(C, unit, fn, kind.split('-')[0], n, at, which, sc)
                if res['rc'] is None:
                    st = 'na'
                elif res['rc'] != 0 or 'changed' not in res:
                    st = 'failed'
                else:
                    st = 'changed' if res['changed'] else 'same'
                    tally['others'] += 1 if res['others'] else 0
                    if res.get('after') is not None:
                        scores.add('%.2f' % res['after'])
                tally[st] += 1
                out.write('\t'.join([unit, fn, kind, str(n), str(at), st, str(res.get('others', '')),
                                     '%.2f' % res['before'] if res.get('before') is not None else '',
                                     '%.2f' % res['after'] if res.get('after') is not None else '',
                                     M.show(res)]) + '\n')
                out.flush()
            print('%-18s %-10s %-13s same %2d changed %2d failed %d n/a %d  runs moving other functions %d  scores %s' % (
                unit, fn, kind, tally['same'], tally['changed'], tally['failed'], tally['na'], tally['others'],
                ' '.join(sorted(scores))), flush=True)
    return 0


if __name__ == '__main__':
    sys.exit(main())
