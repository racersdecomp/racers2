"""hdrsyms.py - which SDK / CRT headers each game unit sees, and what each one adds to the front-end symbol count.

Why: rule G10 (notes/vc6_g10.md) makes some register ties depend on (symbols declared before the function) mod 64,
and a system header of another revision would move that count in every unit that includes it
(notes/library_versions.md).  This tool gives the two numbers needed to reason about that:

  python tools/hdrsyms.py --units              per system header: resolved file, number of game units that reach it
                                               (transitively, #if ignored = upper bound), and the system-header SET
                                               of each unit recorded in tools/g10_tables.tsv
  python tools/hdrsyms.py --count h1 h2 ...    front-end symbols added by `#include <h>` (measured with g10predict's
                                               probe under the c2 logger; "a+b" = b's increment after a, e.g.
                                               windows.h+d3d8.h).  Needs one finished tools/cmp.sh.
  LR2_HDRSYMS_VC=msvc600  ... --count          use another toolchain directory's Include (g10predict hardcodes sp5)

Reads the local, git-ignored toolchain copies; stores nothing from them.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SHARED = os.environ.get('LR2_SHARED') or ROOT
SRC = os.path.join(ROOT, 'src')
VCDIR = os.environ.get('LR2_HDRSYMS_VC', 'msvc600-sp5')
DX = os.path.join(SHARED, 'tools', 'dx8sdk')
DIRS = [SRC, os.path.join(DX, 'include'), os.path.join(DX, 'samples', 'multimedia', 'directshow', 'baseclasses'),
        os.path.join(ROOT, 'third_party', 'xiph', 'vorbis', 'include'), os.path.join(ROOT, 'third_party', 'xiph', 'ogg', 'include'),
        os.path.join(SHARED, 'tools', VCDIR, 'VC98', 'Include')]
INC = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]', re.M)
_ls = {}


def find(name, here=None):
    for d in ([here] if here else []) + DIRS:
        if d not in _ls:
            _ls[d] = {}
            for r, _, fs in os.walk(d):
                for f in fs:
                    _ls[d][os.path.relpath(os.path.join(r, f), d).replace('\\', '/').lower()] = os.path.join(r, f)
        p = _ls[d].get(name.replace('\\', '/').lower())
        if p:
            return p
    return None


_memo = {}


def closure(path):
    """all files reached from path (every #include followed, conditionals ignored)."""
    if path in _memo:
        return _memo[path]
    _memo[path] = out = set()
    try:
        text = open(path, encoding='latin1').read()
    except OSError:
        return out
    for q, name in INC.findall(text):
        p = find(name, os.path.dirname(path) if q == '"' else None)
        if p:
            out.add(p)
            out |= closure(p)
    return out


def is_sys(p):
    return not os.path.abspath(p).lower().startswith(os.path.abspath(SRC).lower())


def cmd_units():
    units = sorted(f for f in os.listdir(SRC) if f.endswith('.cpp'))
    reach = {u: {p for p in closure(os.path.join(SRC, u)) if is_sys(p)} for u in units}
    count = {}
    for u in units:
        for p in reach[u]:
            count[p] = count.get(p, 0) + 1
    print('%d units; %d with no system header at all' % (len(units), sum(1 for u in units if not reach[u])))
    print('units  header (resolved under)')
    for p, n in sorted(count.items(), key=lambda kv: (-kv[1], kv[0])):
        if n >= 3 or os.path.basename(p).lower() in ('windows.h', 'd3d8.h', 'dinput.h', 'dsound.h', 'streams.h', 'oleauto.h'):
            where = 'dx8sdk' if 'dx8sdk' in p else ('xiph' if 'xiph' in p else VCDIR)
            print('%5d  %-18s %s' % (n, os.path.basename(p).lower(), where))
    key = ('windows.h', 'd3d8.h', 'dsound.h', 'dinput.h', 'streams.h', 'math.h', 'string.h', 'stdio.h', 'stdlib.h', 'new')
    sets = {}
    for u in units:
        names = {os.path.basename(p).lower() for p in reach[u]}
        sets.setdefault(tuple(k for k in key if k in names), []).append(u)
    print('\nheader sets (of %s):' % ', '.join(key))
    for s, us in sorted(sets.items(), key=lambda kv: -len(kv[1])):
        print('%5d  %s' % (len(us), ' + '.join(s) or '(none)'))
    tb = os.path.join(HERE, 'g10_tables.tsv')
    if os.path.exists(tb):
        print('\nunits with recorded G10 tables:')
        for u in sorted({l.split('\t')[0] for l in open(tb) if l.strip() and not l.startswith('#')}):
            names = {os.path.basename(p).lower() for p in reach.get(u, ())}
            print('  %-20s %s' % (u, ' '.join(sorted(names)) or '(none)'))


def cmd_count(specs):
    sys.path.insert(0, HERE)
    import g10predict as g
    if VCDIR != 'msvc600-sp5':
        real = g.os.path.join

        class _P:   # redirect g10predict's hardcoded include directory
            def __getattr__(self, k):
                return getattr(os.path, k)

            def join(self, *a):
                return real(*[VCDIR if x == 'msvc600-sp5' else x for x in a])
        g.os = type('o', (), {k: getattr(os, k) for k in dir(os)})
        g.os.path = _P()
    base, _ = g.probe_num('')
    for spec in specs:
        hs = spec.split('+')
        pre = '\n'.join('#include <%s>' % h for h in hs)
        n, _ = g.probe_num(pre)
        if len(hs) > 1:
            b, _ = g.probe_num('\n'.join('#include <%s>' % h for h in hs[:-1]))
        else:
            b = base
        print('%-34s %s' % (spec, 'FAILED' if n is None or b is None else '%+6d  (mod 64 = %d)' % (n - b, (n - b) % 64)), flush=True)


if __name__ == '__main__':
    if len(sys.argv) > 1 and sys.argv[1] == '--units':
        cmd_units()
    elif len(sys.argv) > 2 and sys.argv[1] == '--count':
        cmd_count(sys.argv[2:])
    else:
        print(__doc__)
