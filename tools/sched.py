#!/usr/bin/env python
"""sched.py - one entry point for the scheduler family (plan_1214 2.4, tools lane sco36).

    python tools/sched.py log  [schedlog args]   # measure c2's scheduler for one function: events, edges, priorities
    python tools/sched.py why  [schedwhy args]   # explain an order difference: which edge / tie put it there
    python tools/sched.py il   [ilsched args]    # IL edit -> scheduler input -> issue order, pair by pair

schedsim.py and schedinv.py are libraries used by these (replay and inverse replay); they have no command line.
The old command names still work and stay for one week (tools/schedlog.py, schedwhy.py, ilsched.py; each is also
accepted as a subcommand alias here, e.g. `sched schedwhy ...`).
"""
import importlib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

SPECS = {
    'log': ('schedlog', []),
    'why': ('schedwhy', []),
    'il': ('ilsched', []),
}
ALIASES = {'schedlog': 'log', 'schedwhy': 'why', 'ilsched': 'il'}


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0] in ('-h', '--help', 'help'):
        print(__doc__.strip())
        return 0
    name, args = argv[0], argv[1:]
    name = ALIASES.get(name, name)
    if name not in SPECS:
        sys.stderr.write('sched: unknown subcommand %r (try --help)\n' % argv[0])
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
