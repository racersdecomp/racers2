#!/usr/bin/env python
"""regtrace.py - one entry point for the register-allocation family (plan_1214 2.4, tools lane sco36).

    python tools/regtrace.py prio   [regprio args]    # the GLOBAL allocator's decisions for one function
    python tools/regtrace.py log    [reglog args]     # c2's register allocation: the LOCAL pass and split / spill events
    python tools/regtrace.py split  [regsplit args]   # where and why c2 splits live ranges, by source line
    python tools/regtrace.py whatif [regwhatif args]  # what change in the allocator's inputs gives the original's registers

M1 (register priority research) reads these; the modules and their output are unchanged, this only adds the common
entry point. The old command names still work and stay for one week (tools/regprio.py, reglog.py, regsplit.py,
regwhatif.py; each is also accepted as a subcommand alias here, e.g. `regtrace regsplit ...`).
"""
import importlib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

SPECS = {
    'prio': ('regprio', []),
    'log': ('reglog', []),
    'split': ('regsplit', []),
    'whatif': ('regwhatif', []),
}
ALIASES = {'regprio': 'prio', 'reglog': 'log', 'regsplit': 'split', 'regwhatif': 'whatif'}


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0] in ('-h', '--help', 'help'):
        print(__doc__.strip())
        return 0
    name, args = argv[0], argv[1:]
    name = ALIASES.get(name, name)
    if name not in SPECS:
        sys.stderr.write('regtrace: unknown subcommand %r (try --help)\n' % argv[0])
        return 2
    modname, fixed = SPECS[name]
    mod = importlib.import_module(modname)
    old = sys.argv
    sys.argv = [modname + '.py'] + fixed + args
    try:
        return mod.main()
    finally:
        sys.argv = old


if __name__ == '__main__':
    sys.exit(main())
