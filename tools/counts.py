"""One-command match counts of a build, every basis workers have quoted, headline first (b221).

  python tools/counts.py [build/reccmp.json]

HEADLINE  "game functions at 100%": the dashboard / ship ledger figure (tools/ship.py prints it after a land, from
          notes/progress/summary.json functions_matched). The game-function set of tools/progress_common.py (Ghidra
          rows 0x401000-0x519e90, no thunks, not in notes/library_functions.csv), identical = reccmp matching 1.0 and
          not `effective`, plus the paired byte-identical atexit thunks (staticpairs_thunks.txt next to the JSON).
Other bases printed for reference:
  reccmp exact   every type-1 entry with source at 1.0, not effective (library, $CRT initialisers and CRT rows
                 included, thunks not added): "exact N" in precheck / worker notes.
  100%*          reccmp `effective` entries (same instructions, other order); never counted as exact.
  similar lines  what `grep -c "is 100.00% similar"` on the cmp.sh output gives: reccmp exact + 100% vtables.
  Implemented    the cmp.sh summary line "Implemented: (with source / annotated)": not a match count.
Needs tools/env.sh sourced only for LR2_SHARED (equiv verdicts, Ghidra csv); reads nothing else from the main checkout.
"""
import json
import builddir
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import progress_common as pc  # noqa: E402


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(builddir.default(), 'reccmp.json')
    data = json.load(open(path))['data']
    fns = [e for e in data if e.get('type') == 1 and isinstance(e.get('matching'), (int, float)) and not e.get('stub')]
    exact = sum(1 for e in fns if e['matching'] == 1.0 and not e.get('effective'))
    eff = sum(1 for e in fns if e.get('effective'))
    vt = sum(1 for e in data if e.get('type') != 1 and e.get('matching') == 1.0)
    gf = pc.game_functions()
    sc = pc.load_scores(path)
    thunks = 0
    for a, v in pc.thunk_exact(os.path.join(os.path.dirname(path), 'staticpairs_thunks.txt')).items():
        if a not in sc:
            sc[a] = v
            thunks += 1
    verdicts, _ = pc.equiv_verdicts()
    st = pc.classify(gf, sc, verdicts)
    ident = sum(1 for k in st.values() if k == 'identical')
    geff = sum(1 for e in fns if e.get('effective') and int(e['address'], 16) in gf)
    print('HEADLINE game functions at 100%%: %d of %d (incl. %d atexit thunks); 100%%* %d' % (ident, len(gf), thunks, geff))
    print('reccmp exact %d / 100%%* %d (all rows with source: %d)' % (exact, eff, len(fns)))
    print('cmp.sh "100.00%% similar" lines: %d (exact + %d other 100%% rows, mostly vtables)' % (exact + vt, vt))


if __name__ == '__main__':
    main()
