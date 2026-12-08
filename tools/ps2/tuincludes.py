"""tuincludes.py - which headers each original translation unit evidently included, against our #include sets (tuinc1).

  python tools/ps2/tuincludes.py                    # summary table, every mapped unit
  python tools/ps2/tuincludes.py hudgraphics.cpp    # one of our units in detail (evidence per header)
  python tools/ps2/tuincludes.py --md FILE          # write the per-unit report (notes/tu_includes.md)
  python tools/ps2/tuincludes.py --dwarf            # the two full-visibility units (DWARF type sets)

WHY: rule G10 ties are decided by the number of symbols a unit has seen before a function, and that depends on which
headers the unit includes (and in what order), not only on what the headers declare.

EVIDENCE (PS2 build, Metrowerks; derived names only, nothing from the disc is written out):
  DEF   the PS2 file defines methods of class C (C's own header, or C is local to the file)
  INL   the PS2 file instantiated an inline of class C (multidef copy in its section listing, or a `.mwcats_` entry
        in "Unreferenced symbols") - C's header was included (the inline body had to be visible)
  CALL  a function of the file calls a method of C / a free function defined in another file - a declaration was
        visible (C's header, or a header that declares the free function)
  VT    the file references C's vtable (C's ctor / dtor inlined or defined there)
  DATA  the file reads a global defined in another file - its extern declaration was visible
  DW    (Font.cpp, Loading Screens.cpp only: the only files built with -g) the MW DWARF lists the types of the unit's
        include closure, not only the ones its code uses (Loading Screens: 53 of 222 named types are unreachable from
        any function, global or local of the unit, e.g. cHUD / sInitLegoRacer). For those two units the type set is a
        near-complete picture of what the unit SAW, so a header of ours whose classes are all absent is a real
        "the original did not include it" signal. For every other unit the evidence is a LOWER bound: no evidence is
        not proof of absence (the original may have included a header it never used).

OUR SIDE: transitive closure of `#include "x.h"` over src/ (in preprocessing order, first appearance), each of our
classes mapped to the header(s) that DEFINE it, PS2 class -> our class from notes/ps2_names.md table (a) (plus equal
names), PS2 file -> our unit from table (b).
"""
import argparse, collections, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import lr2paths
from unref import demangle
import tuinlines

SRC = os.path.join(ROOT, 'src')
NAMES = os.path.join(lr2paths.SHARED, 'notes', 'ps2_names.md')
DB = os.path.join(ROOT, 'build', 'ps1', 'ps2db.json')
INC = re.compile(r'^\s*#\s*include\s+"([^"]+)"')
CLS = re.compile(r'^\s*(?:template\s*<[^>]*>\s*)?(?:class|struct|union|enum)\s+(?:__declspec\(\w+\)\s+)?(\w+)\s*(:[^;{]*)?(\{.*)?$')
TYPEDEF = re.compile(r'^\s*typedef\b.*?\b(\w+)\s*(\[[^\]]*\])?\s*;')


# ------------------------------------------------------------------------------------------- our tree
def read(path):
    return open(path, encoding='latin-1').read()


def direct_includes(path):
    out = []
    for i, l in enumerate(read(path).split('\n')):
        m = INC.match(l)
        if m and os.path.exists(os.path.join(SRC, m.group(1))):
            out.append((m.group(1), i + 1))
    return out


_dcache = {}


def incs(name):
    if name not in _dcache:
        _dcache[name] = [h for h, _ in direct_includes(os.path.join(SRC, name))]
    return _dcache[name]


def closure(name):
    """headers seen by `name` in preprocessing order (include guards: first appearance wins)."""
    order, seen = [], set()

    def walk(n):
        for h in incs(n):
            if h in seen:
                continue
            seen.add(h)
            walk(h)
            order.append(h)  # the header's own declarations come after what it includes
    walk(name)
    return order


def class_homes():
    """our class / struct / enum / typedef name -> headers that define it."""
    homes = collections.defaultdict(set)
    for h in os.listdir(SRC):
        if not h.endswith('.h'):
            continue
        lines = read(os.path.join(SRC, h)).split('\n')
        for i, l in enumerate(lines):
            if l.rstrip().endswith(';') and '{' not in l:
                m = TYPEDEF.match(l)
                if m:
                    homes[m.group(1)].add(h)
                continue
            m = CLS.match(l)
            if not m:
                continue
            nxt = ''.join(lines[i:i + 3])
            if '{' in nxt.split(';')[0]:
                homes[m.group(1)].add(h)
    return homes


def free_homes(names):
    """free function / global names -> headers that declare them (file-scope text match)."""
    out = collections.defaultdict(set)
    if not names:
        return out
    pat = re.compile(r'\b(%s)\s*[\(\[;=]' % '|'.join(sorted(map(re.escape, names), key=len, reverse=True)))
    for h in os.listdir(SRC):
        if h.endswith('.h'):
            for line in strip_comments(read(os.path.join(SRC, h))).split('\n'):
                # declarations only: an extern, or a prototype line (no body, no use expression)
                if '->' in line or 'return' in line or not line.rstrip().endswith(';'):
                    continue
                if not (line.lstrip().startswith('extern') or re.match(r'^\s*[\w:*&<> ]+?[\s*&]\w+\s*\(', line)):
                    continue
                for m in pat.finditer(line):
                    out[m.group(1)].add(h)
    return out


def strip_comments(t):
    return re.sub(r'//[^\n]*', '', re.sub(r'/\*.*?\*/', '', t, flags=re.S))


def header_idents(h):
    """identifiers a header declares (classes + function-like names) - to test whether our unit uses it."""
    t = strip_comments(read(os.path.join(SRC, h)))
    ids = set(re.findall(r'\b(?:class|struct|union|enum)\s+(\w+)', t))
    ids |= set(re.findall(r'\b([A-Za-z_]\w{3,})\s*\(', t))
    ids |= set(re.findall(r'^\s*#\s*define\s+(\w+)', t, re.M))
    ids |= set(re.findall(r'\bextern\b[^;(]*?\b(\w+)\s*(?:\[[^\]]*\])?\s*;', t))
    ids |= set(re.findall(r'\btypedef\b[^;]*?\b(\w+)\s*;', t))
    return ids - KEYWORDS


# headers whose inclusion is evidenced by the PC unit's own data (per-unit constants / initialisers), not by use:
# maths.h pi pair, speedconv.h triple (hdr12), racestart.h / gamestatics.h statics (header_reconstruction.md 1.1-1.2)
DATA_HEADERS = {'maths.h', 'speedconv.h', 'racestart.h', 'gamestatics.h'}

KEYWORDS = {'if', 'for', 'while', 'switch', 'return', 'sizeof', 'operator', 'defined', 'static_cast', 'reinterpret_cast',
            'const_cast', 'void', 'int', 'float', 'char', 'class', 'struct', 'union', 'enum', 'inline', 'virtual'}


# ------------------------------------------------------------------------------------------- name tables
def table(section):
    rows, on = [], False
    for l in open(NAMES, encoding='utf-8').read().split('\n'):
        if l.startswith('## '):
            on = l.startswith('## ' + section)
            continue
        if on and l.startswith('| ') and not l.startswith('| our') and not l.startswith('|---'):
            rows.append([c.strip() for c in l.strip().strip('|').split('|')])
    return rows


def maps():
    ps2cls = collections.defaultdict(set)   # PS2 class -> our classes
    for r in table('(a)'):
        if len(r) >= 5 and r[4] in ('HIGH', 'MEDIUM'):
            ps2cls[r[1]].add(r[0])
    units = collections.defaultdict(list)    # PS2 file -> [(our unit, conf)]
    for r in table('(b)'):
        if len(r) >= 5:
            units[r[1]].append((r[0], r[4]))
    return ps2cls, units


# ------------------------------------------------------------------------------------------- PS2 evidence
def owner(name):
    head = name.split('(')[0]
    head = re.sub(r'<.*>', '', head)
    return head.rsplit('::', 1)[0] if '::' in head else None


def ps2_evidence():
    """PS2 file -> list of (kind, PS2 class or None, symbol name)."""
    db = json.load(open(DB))
    by_addr = {f['addr']: f for f in db['funcs']}
    objfile = {}
    for o in db['objs']:
        objfile.setdefault(o['name'], o['file'])
    vtfile = {v['addr']: (k, v['file']) for k, v in db['vtables'].items()}
    ev = collections.defaultdict(list)
    for f in db['funcs']:
        F, n = f['file'], f.get('name', '')
        if not F.endswith('.cpp') or '(' not in n:
            continue
        c = owner(n)
        ev[F].append(('INL' if f.get('bind') == 'multidef' else 'DEF', c, n))
        for a in f.get('callees', []):
            g = by_addr.get(a)
            if g and g['file'] != F and g['file'].endswith('.cpp') and '(' in g.get('name', ''):
                ev[F].append(('CALL', owner(g['name']), g['name']))
        for v in f.get('vtables', []):
            k = vtfile.get(v)
            if k:
                ev[F].append(('VT', k[0], k[0] + '::__vt'))
        for dn in f.get('data', []):
            if '@' in dn or '$' in dn or dn.startswith('.'):
                continue
            of = objfile.get(dn)
            if of and of != F and of.endswith('.cpp'):
                d = demangle(dn)
                ev[F].append(('DATA', owner(d + '('), d))
    _, _, cats = tuinlines.load()
    for F, lst in cats.items():
        for n in lst:
            ev[F].append(('INL', owner(n), n))
    return ev


def dwarf_types():
    """the two -g units: PS2 file name -> set of named class / struct / union / enum types."""
    import dwarf1
    dw = dwarf1.Dwarf()
    per = collections.defaultdict(set)
    for d in dw.order:
        if d.tag in (0x02, 0x13, 0x17, 0x04) and d.cu is not None and d.name and 'Game Code' in d.cu.name:
            per[d.cu.name.rsplit('\\', 1)[-1]].add(d.name)
    return per


# ------------------------------------------------------------------------------------------- analysis
class Ctx:
    def __init__(self):
        self.ps2cls, self.units = maps()
        self.homes = class_homes()
        self.ev = ps2_evidence()
        free = {n.split('(')[0] for lst in self.ev.values() for k, c, n in lst if c is None}
        free = {x for x in free if re.match(r'^\w+$', x)}
        self.fhomes = free_homes(free)
        self.dw = None

    def our_classes(self, c):
        out = set(self.ps2cls.get(c, ()))
        if c in self.homes:
            out.add(c)
        return out

    def headers_for(self, kind, c, n):
        if c is not None:
            hs = set()
            for oc in self.our_classes(c.split('::')[0]):
                hs |= self.homes.get(oc, set())
            return hs, (c.split('::')[0])
        key = n.split('(')[0]
        return set(self.fhomes.get(key, ())), key


def unit_report(ctx, unit, F, conf, detail=False):
    cpp = os.path.join(SRC, unit)
    order = closure(unit)
    seen = set(order)
    direct = direct_includes(cpp)
    own = unit[:-4] + '.h'
    hev = collections.defaultdict(lambda: collections.defaultdict(set))   # header -> kind -> names
    unmapped = collections.Counter()
    for kind, c, n in ctx.ev.get(F, []):
        hs, key = ctx.headers_for(kind, c, n)
        if not hs:
            unmapped[(kind, key)] += 1
            continue
        if hs & seen or (kind in ('DEF',) and os.path.exists(cpp) and key and re.search(r'\b(class|struct)\s+%s\b' % re.escape(key), read(cpp))):
            for h in (hs & seen) or hs:
                hev[h][kind].add(key)
        else:
            for h in hs:
                hev[h][kind].add(key)
    # headers the original evidently saw that we do not (any of the class's homes would do)
    missing = collections.defaultdict(lambda: collections.defaultdict(set))
    for kind, c, n in ctx.ev.get(F, []):
        hs, key = ctx.headers_for(kind, c, n)
        if hs and not (hs & seen) and hs != {unit}:
            if kind == 'DEF' and re.search(r'\b(class|struct)\s+%s\b' % re.escape(key or '@'), read(cpp)):
                continue
            missing[tuple(sorted(hs))][kind].add(n.split('(')[0] if c is not None else key)
    text = strip_comments(read(cpp))
    words = set(re.findall(r'\w+', text))
    # direct includes with no PS2 sign: neither the header nor anything it alone brings in is evidenced
    nosign = []
    for h, line in direct:
        sub = set([h] + closure(h))
        others = set()
        for h2, _ in direct:
            if h2 != h:
                others |= set([h2] + closure(h2))
        brought = sub - others
        evid = [x for x in brought if x in hev]
        if h == own or h in DATA_HEADERS:
            continue
        ids = header_idents(h)
        used = sorted(ids & words)
        if not used:
            # a header of the closure that does not include h itself but names h's identifiers relies on this include
            for h2 in order:
                if h2 != h and h2 not in sub and h not in closure(h2) and h2 not in ('stubs.h',):
                    hit = ids & set(re.findall(r'\w+', strip_comments(read(os.path.join(SRC, h2)))))
                    if hit:
                        used = ['(via %s: %s)' % (h2, ','.join(sorted(hit)[:3]))]
                        break
        nosign.append((h, line, evid, used, len(brought)))
    dws = None
    if F in ('Font.cpp', 'Loading Screens.cpp'):
        if ctx.dw is None:
            ctx.dw = dwarf_types()
        dws = ctx.dw.get(F, set())
    return dict(unit=unit, F=F, conf=conf, order=order, direct=direct, hev=hev, missing=missing, nosign=nosign,
                unmapped=unmapped, dws=dws)


def dwarf_check(ctx, r):
    """per header in our closure: its PS2-known classes, and how many the original unit's DWARF lists."""
    out = []
    ours_to_ps2 = collections.defaultdict(set)
    for p, os_ in ctx.ps2cls.items():
        for o in os_:
            ours_to_ps2[o].add(p)
    for h in r['order']:
        defs = [c for c, hs in ctx.homes.items() if h in hs]
        known = []
        for c in defs:
            ps = ours_to_ps2.get(c, set()) | ({c} if c in r['dws'] else set())
            if ps:
                known.append((c, any(p in r['dws'] for p in ps)))
        if known:
            out.append((h, sum(1 for _, y in known if y), len(known), [c for c, y in known if not y][:6]))
    return out


def fmt(ctx, r, detail):
    L = []
    L.append('### %s  <-  %s (%s)' % (r['unit'], r['F'], r['conf']))
    L.append('direct includes: ' + ', '.join('%s@%d' % (h, l) for h, l in r['direct']))
    L.append('closure (%d): %s' % (len(r['order']), ' '.join(r['order'])))
    if r['missing']:
        L.append('MISSING (original evidently saw a declaration we take from none of our seen headers):')
        for hs, kinds in sorted(r['missing'].items()):
            L.append('  %-34s %s' % ('/'.join(hs), '; '.join('%s %s' % (k, ','.join(sorted(v))) for k, v in sorted(kinds.items()))))
    L.append('direct includes, PS2 sign (headers only this include brings in that carry evidence) / our use:')
    for h, line, evid, used, nb in r['nosign']:
        tag = 'EVIDENCED' if evid else ('NO-SIGN, used here' if used else 'NO-SIGN, UNUSED')
        L.append('  %-24s %-20s brings %2d, evidenced %-30s uses %s' % (h, tag, nb, ','.join(sorted(evid))[:30],
                                                                        ','.join(used[:6])))
    if detail:
        L.append('evidence per header:')
        for h in r['order'] + sorted(set(r['hev']) - set(r['order'])):
            if h in r['hev']:
                L.append('  %-24s %s %s' % (h, '' if h in r['order'] else '(NOT SEEN)',
                                            '; '.join('%s %s' % (k, ','.join(sorted(v))[:120]) for k, v in sorted(r['hev'][h].items()))))
        if r['unmapped']:
            L.append('unmapped evidence: ' + ', '.join('%s %s x%d' % (k, n, c) for (k, n), c in r['unmapped'].most_common(25)))
    if r['dws'] is not None:
        L.append('DWARF full-visibility check (header: PS2-known classes listed by the original unit / PS2-known classes):')
        for h, y, n, absent in dwarf_check(ctx, r):
            flag = 'ABSENT' if y == 0 else ('partial' if y < n else 'seen')
            L.append('  %-24s %d/%d %-7s %s' % (h, y, n, flag, ','.join(absent)))
    return '\n'.join(L)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?')
    ap.add_argument('--md')
    ap.add_argument('--dwarf', action='store_true')
    a = ap.parse_args()
    ctx = Ctx()
    pairs = []
    for F, lst in sorted(ctx.units.items()):
        for u, conf in lst:
            if os.path.exists(os.path.join(SRC, u)):
                pairs.append((u, F, conf))
    if a.unit:
        for u, F, conf in pairs:
            if u == a.unit or F == a.unit:
                print(fmt(ctx, unit_report(ctx, u, F, conf), True))
        return
    if a.dwarf:
        for u, F, conf in pairs:
            if F in ('Font.cpp', 'Loading Screens.cpp'):
                print(fmt(ctx, unit_report(ctx, u, F, conf), False))
        return
    rows, blocks = [], []
    for u, F, conf in sorted(pairs):
        r = unit_report(ctx, u, F, conf)
        nmiss = len(r['missing'])
        unused = [h for h, l, e, used, nb in r['nosign'] if not e and not used]
        rows.append('| %s | %s | %s | %d | %d | %s | %s |' % (u, F, conf, len(r['order']), nmiss,
                                                              ', '.join('/'.join(k) for k in sorted(r['missing']))[:90],
                                                              ', '.join(unused)))
        blocks.append(fmt(ctx, r, False))
    head = '| unit | PS2 file | conf | closure | missing | missing headers | unused direct includes (no PS2 sign, no use) |\n|---|---|---|---|---|---|---|'
    if a.md:
        with open(a.md, 'w', encoding='utf-8') as f:
            f.write(head + '\n' + '\n'.join(rows) + '\n\n' + '\n\n'.join(blocks) + '\n')
    else:
        print(head)
        print('\n'.join(rows))


if __name__ == '__main__':
    main()
