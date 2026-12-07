"""tuinlines.py - what one original source file compiled but did not keep (arc1, source archaeology).

  python tools/ps2/tuinlines.py "Weapon ThunderBall"        # substring of the PS2 file name
  python tools/ps2/tuinlines.py "Text Box" --class cTextBox  # only names of one class
  python tools/ps2/tuinlines.py --files                      # file names with counts

The PS2 link map's "Unreferenced symbols" has three kinds of entry per source file:
  DEAD DATA    static data nothing reads: the class-static / file-scope constants of the file. On PC the same
               constants are the unreferenced scalars at the head of the unit's .rdata (tools/orphans.py).
  DEAD FUNCS   functions defined in the file whose out-of-line copy nothing calls: inlined at every site, or
               never called (unref.py pairs the ones that are alive on PC).
  INLINES      `.mwcats_<fn>` entries: one per function the file emitted in its own section and the linker then
               dropped, i.e. the inline / in-class functions that translation unit instantiated. This is the list
               of header inlines the file's code really used (by name and signature) - the inline candidate sites
               of the PC build.
Derived names only (no addresses or bytes from the PS2 files).
"""
import argparse, collections, re, sys, os

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import mwdemangle
from unref import MAP, demangle

# in-class virtual defaults every cObject unit emits; hidden unless --all
NOISE = re.compile(r'^cObject::(YouveBeen|ReInitialisable|Update|PreparePhysics|PreRenderFunc|RenderDirectly|GetSpecialType|'
                   r'ProcessMessage|GetCameraMode|SpecialCameraControl|RelinkToOcclusion)')


def load(path=MAP):
    lines = open(path, encoding='latin-1').read().split('\n')
    a = next(i for i, l in enumerate(lines) if l.startswith('# Unreferenced symbols'))
    data, funcs, cats = (collections.defaultdict(list) for _ in range(3))
    for l in lines[a + 1:]:
        if l.startswith('#'):
            break
        m = re.match(r'\s+(\S.*?)\t\((.*?)\s*\)\s*$', l)
        if not m:
            continue
        s, f = m.group(1), m.group(2)
        if s.startswith('.mwcats_'):
            cats[f].append(demangle(s[8:]))
        elif s.startswith(('.', '@')) or '$' in s:
            continue
        else:
            d = demangle(s)
            (funcs if '(' in d else data)[f].append(d)
    return data, funcs, cats


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('file', nargs='?')
    ap.add_argument('--class', dest='cls')
    ap.add_argument('--files', action='store_true')
    ap.add_argument('--all', action='store_true', help='keep the cObject in-class virtual defaults')
    a = ap.parse_args()
    data, funcs, cats = load()
    names = sorted(set(data) | set(funcs) | set(cats))
    if a.files or not a.file:
        for f in names:
            print('%-40s data %3d  funcs %3d  inlines %3d' % (f, len(data[f]), len(funcs[f]), len(cats[f])))
        return
    for f in names:
        if a.file.lower() not in f.lower():
            continue
        print('== %s' % f)
        for title, d in (('DEAD DATA', data), ('DEAD FUNCS', funcs), ('INLINES', cats)):
            v = [x for x in d[f] if a.all or not NOISE.match(x)]
            if a.cls:
                v = [x for x in v if x.startswith(a.cls + '::') or ('::' not in x.split('(')[0] and a.cls == '-')]
            print(' %s (%d)' % (title, len(v)))
            by = collections.defaultdict(list)
            for x in v:
                head = x.split('(')[0]
                by[head.rsplit('::', 1)[0] if '::' in head else '(free)'].append(x.split('::', 1)[1] if '::' in head else x)
            for c in sorted(by):
                print('   %-28s %s' % (c, '; '.join(by[c])))


if __name__ == "__main__":
    main()
