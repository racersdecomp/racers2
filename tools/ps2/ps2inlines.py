"""ps2inlines.py - which header inline functions one original source file instantiated (hl9).

  python tools/ps2/ps2inlines.py Sea.cpp                 # one TU (substring of the PS2 file name)
  python tools/ps2/ps2inlines.py Clouds.cpp --ctors      # only constructors (member / element / local ctor sites)
  python tools/ps2/ps2inlines.py --helper cTextureBlends # reverse: every TU that instantiated a matching helper
  python tools/ps2/ps2inlines.py --files                 # TU list with counts
  python tools/ps2/ps2inlines.py --fn cClouds::cClouds   # direct PS2 calls of a function, inline helpers marked

Two sources in the PS2 link map, both per translation unit:
  KEPT     `(func,multidef)` / `(object,multidef)` entries: an inline (in-class / header) function whose out-of-line
           copy the linker KEPT from this TU (MW emits a copy in every TU that could not inline it; one survives,
           the others are dropped). So the TU used the helper out of line at least once.
  DROPPED  `.mwcats_<fn>` entries of "Unreferenced symbols" (tools/ps2/tuinlines.py): the inline functions the TU
           emitted and the linker then dropped (another TU's copy was kept, or nothing called it).
A helper in either list is an inline function the TU really used: on PC (VC6) each such call is an inline
candidate site of the inliner (notes/vc6_inlining.md, INLINER-BUDGET), even an empty `T() {}` ctor.
NOT listed: inlines MW expanded at every site in this TU (no copy emitted) - the lists are a lower bound.
Derived names only (no addresses or bytes from the PS2 files).
"""
import argparse, collections, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from unref import MAP, demangle
import tuinlines

KEPT_RE = re.compile(r'^\s*\d+\]\s+(\S+)\s+\((func|object),multidef\)\s+found in (.+?)\s*$')


def load_kept(path=MAP):
    kept = collections.defaultdict(set)
    for l in open(path, encoding='latin-1'):
        m = KEPT_RE.match(l)
        if m:
            sym, kind, f = m.groups()
            if kind == 'object':        # vtables: `__vt__<class>`
                d = 'vtable ' + re.sub(r'^__vt__\d+', '', sym)
            else:
                d = demangle(sym)
            kept[f].add(d)
    return kept


def load_all(path=MAP):
    kept = load_kept(path)
    _, _, cats = tuinlines.load(path)
    dropped = {f: set(v) for f, v in cats.items()}
    return kept, dropped


def is_ctor(d):
    m = re.match(r'(?:.*::)?(\w+)::(\w+)\(', d)
    return bool(m) and m.group(1) == m.group(2)


def show(files, kept, dropped, ctors_only, noise):
    for f in files:
        print('==', f)
        for label, src in (('KEPT (out-of-line copy kept from this TU)', kept), ('DROPPED (.mwcats)', dropped)):
            items = sorted(src.get(f, ()))
            if ctors_only:
                items = [d for d in items if is_ctor(d)]
            if not noise:
                items = [d for d in items if not tuinlines.NOISE.match(d)]
            print(' %s (%d)' % (label, len(items)))
            for d in items:
                print('   ' + d)


def fn_calls(name, kept, dropped):
    import subprocess
    out = subprocess.run([sys.executable, os.path.join(HERE, 'ps2dis.py'), name], capture_output=True, text=True).stdout
    inl = set().union(*kept.values(), *dropped.values())
    for l in out.splitlines():
        if l.startswith('=='):
            print(l)
        m = re.search(r"jal +0x[0-9a-f]+ +(\S.*?)\s*$", l)
        if m:
            print('   %-6s %s' % ('INLINE' if m.group(1) in inl else '', m.group(1)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('tu', nargs='?', help='substring of the PS2 source file name')
    ap.add_argument('--helper', help='reverse query: substring of a helper name')
    ap.add_argument('--ctors', action='store_true', help='constructors only')
    ap.add_argument('--all', action='store_true', help='include the cObject in-class virtual defaults')
    ap.add_argument('--files', action='store_true')
    ap.add_argument('--fn', help='PS2 function name substring: its direct calls, header-inline callees marked INLINE')
    ap.add_argument('--map', default=MAP)
    a = ap.parse_args()
    kept, dropped = load_all(a.map)
    names = sorted(set(kept) | set(dropped))
    if a.files:
        for f in names:
            print('%-40s kept %3d  dropped %3d' % (f, len(kept.get(f, ())), len(dropped.get(f, ()))))
        return
    if a.fn:
        fn_calls(a.fn, kept, dropped)
        return
    if a.helper:
        for f in names:
            hits = sorted(d for d in kept.get(f, set()) | dropped.get(f, set()) if a.helper in d)
            if a.ctors:
                hits = [d for d in hits if is_ctor(d)]
            for d in hits:
                print('%-40s %s %s' % (f, 'KEPT   ' if d in kept.get(f, ()) else 'DROPPED', d))
        return
    if not a.tu:
        ap.error('give a TU substring, --helper or --files')
    files = [f for f in names if a.tu.lower() in f.lower()]
    if not files:
        sys.exit('no PS2 file matches %r' % a.tu)
    show(files, kept, dropped, a.ctors, a.all)


if __name__ == '__main__':
    main()
