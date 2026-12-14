#!/usr/bin/env python
"""g10.py - one entry point for the header-count / G10 family (plan_1214 2.4, tools lane sco36).

    python tools/g10.py solve  [g10solve args]        # per-gap symbol numbers, edit search
    python tools/g10.py plan   SPEC [--fast] ...      # g10system --plan: what a header change does (compiled, exact)
    python tools/g10.py scan   UNIT.cpp [...]         # g10predict --scan: file-context ties of one unit
    python tools/g10.py hdr    [g10hdr args]          # header change -> the functions it disturbs
    python tools/g10.py s      [s10system args]       # the $S counter system
    python tools/g10.py budget [g10budget args]       # free / risky symbol-count changes before a header edit

The old command names still work and stay for one week: tools/g10solve.py, g10system.py, g10predict.py,
g10hdr.py, s10system.py, g10budget.py (each is also accepted as a subcommand alias here, e.g. `g10 g10solve ...`).
"""
import importlib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

# subcommand -> (module, fixed leading args, does the module's main() take argv?)
SPECS = {
    'solve': ('g10solve', [], False),
    'plan': ('g10system', ['--plan'], True),     # SPEC becomes the --plan value (see main)
    'scan': ('g10predict', ['--scan'], False),
    'hdr': ('g10hdr', [], False),
    's': ('s10system', [], True),
    'budget': ('g10budget', [], False),
}
ALIASES = {'g10solve': 'solve', 'g10system': 'plan', 'g10predict': 'scan', 'g10hdr': 'hdr',
           's10system': 's', 'g10budget': 'budget'}


def usage():
    print(__doc__.strip())


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0] in ('-h', '--help', 'help'):
        usage()
        return 0
    name, args = argv[0], argv[1:]
    name = ALIASES.get(name, name)
    if name not in SPECS:
        sys.stderr.write('g10: unknown subcommand %r (try --help)\n' % argv[0])
        return 2
    modname, fixed, takes_argv = SPECS[name]
    if name == 'plan':
        # g10 plan SPEC [flags] -> g10system --plan SPEC [flags]; flags after SPEC stay flags
        if not args or args[0].startswith('-'):
            sys.stderr.write('g10 plan: SPEC required (e.g. "src/model.h=+2")\n')
            return 2
        full = ['--plan', args[0]] + args[1:]
    else:
        full = fixed + args
    mod = importlib.import_module(modname)
    if takes_argv:
        return mod.main(full)
    old = sys.argv
    sys.argv = [modname + '.py'] + full
    try:
        return mod.main()
    finally:
        sys.argv = old


if __name__ == '__main__':
    sys.exit(main())
