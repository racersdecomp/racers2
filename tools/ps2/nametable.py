#!/usr/bin/env python
"""nametable.py - the PC <-> PS2 NAME PAIRING TABLE for the naming pass (worker names1, notes/naming_pass.md).

usage: python tools/ps2/nametable.py [--build build] [--out DIR] [--sdk]
  --out   where the table goes (default <LR2_PS2_EXTRACT>/names1, OUTSIDE the repository: a full
          address -> name table counts as a raw PS2 dump; never commit it)
  writes  DIR/nametable.tsv     one row per PC entity (see COLUMNS)
          DIR/collisions.tsv    every collision / invalid name found
          DIR/coverage.txt      counts by kind and tier, per-unit coverage, fully renameable units
          DIR/names_A/, DIR/names_AB/   <unit>.names files (old=new) for `tools/staticorder.py solveall --namesdir`

Inputs (all regenerated locally, git-ignored): build/ps1/{ps2db,pcdb,matches}.json (tools/ps2/ps2db.py, pcdb.py,
ps2match.py), build/ps1/ps2_names_classes.tsv (ps2report.py --md build/ps1/ps2_names.md), build/reccmp.json and the
build's objects (our current names), src/ (annotations, identifiers), the PS2 DWARF (members, through dwarf1.py).

Tiers (the evidence column says which rule gave the tier):
  A  structural proof: unique string anchor (stage S), vtable slot of a paired vtable (V), call-graph position
     between paired neighbours (G) or link-map order inside a paired file<->unit (O), all at ps2match band HIGH with
     no A! (ret N contradicts the PS2 parameter count) and no X! (out of order) flag; a class with HIGH votes; a
     global referenced by >= 2 A/B-paired function pairs and by nothing else on either side (Jaccard >= 0.8);
     a member of a TRUSTED DWARF pairing (>= 90% of offsets agree over >= 3 members) whose class is A
  B  strong but single-source: band MEDIUM with more than one call neighbour or another kind of evidence, or HIGH
     with A!/X!; class MEDIUM; global with one supporting pair or Jaccard >= 0.5; member of an untrusted pairing that
     starts at the same offset
  C  guess: band LOW, MEDIUM resting on one call neighbour (C1 only), weaker globals
Name parts: function/method = the PS2 demangled method name; ctor/dtor/operators are not renamed (the class rename
carries them); virtual slots are renamed as one FAMILY per source token (the base slot name every override shares
in our tree), tier = the strongest tier with a single consistent name.
"""
import argparse
import collections
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, 'tools'))

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import lr2paths
SHARED = os.environ.get('LR2_SHARED') or lr2paths.SHARED
DEFAULT_OUT = os.path.join(lr2paths.EXTRACT, 'names1')
PH = re.compile(r'^(FUN_[0-9a-fA-F]{8}|VTable0x[0-9a-fA-F]+|[cs]Unk\w*|cGmObj\w*|sFeObj\w*|g_unk\w*|s_[0-9a-f]{6}'
                r'|m_unk\w*|\w*0x[0-9a-fA-F]+\w*)$')
IDENT = re.compile(r'^[A-Za-z_]\w*$')
TIERS = 'ABC'
COLUMNS = ['kind', 'pc_addr', 'unit', 'our_qualified', 'old', 'new', 'ps2_full', 'tier', 'evidence', 'placeholder', 'scope']
GM_LO, GM_HI = 0x5543f8, 0x55dfd8          # cGameManager object: never renamed as globals
POOL_LO, POOL_HI = 0x52f2d0, 0x52f408      # shared float pool


def tok_of(name):
    """method token of a reccmp / PS2 name: 'cA::FUN_x(2)' -> ('cA', 'FUN_x')"""
    base = re.sub(r'\(\d+\)$', '', name)
    base = base.split('(')[0]
    cls, _, m = base.rpartition('::')
    return cls, m


def tier_fn(band, ev, stage):
    flags = ('A!' in ev) or ('X!' in ev)
    if band == 'HIGH':
        return ('B', 'HIGH %s %s, flagged' % (stage, ev)) if flags else ('A', 'HIGH %s %s' % (stage, ev))
    if band == 'MEDIUM':
        cs = re.findall(r'C(\d+)', ev)
        other = re.search(r'\b(S\d|K|T\d|V\d)', ev) or stage in ('S', 'V')
        if not other and cs and max(int(c) for c in cs) <= 1:
            return 'C', 'MEDIUM %s %s (C1 only)' % (stage, ev)
        return ('C', 'MEDIUM %s %s, flagged' % (stage, ev)) if flags else ('B', 'MEDIUM %s %s' % (stage, ev))
    return 'C', '%s %s %s' % (band, stage, ev)


def scan_src(src):
    """annotations and identifiers of our tree"""
    ann = re.compile(r'^//\s*(FUNCTION|STUB|SYNTHETIC|LIBRARY|GLOBAL|VTABLE):\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)')
    fn_unit, globals_, idents, defines, classes = {}, {}, collections.Counter(), set(), set()
    for fn in sorted(os.listdir(src)):
        if not fn.endswith(('.cpp', '.h')):
            continue
        lines = open(os.path.join(src, fn), encoding='latin-1').read().split('\n')
        for i, ln in enumerate(lines):
            m = ann.match(ln)
            if m:
                ad = int(m.group(2), 16)
                if m.group(1) == 'GLOBAL':
                    j = i + 1
                    while j < len(lines) and not lines[j].strip():
                        j += 1
                    decl = lines[j] if j < len(lines) else ''
                    head = re.split(r'[=;\[(]', decl.split('//')[0], 1)[0]
                    ids = re.findall(r'[A-Za-z_]\w*', head)
                    if ids and not decl.lstrip().startswith(('//', '#')):
                        globals_[ad] = (ids[-1], fn, decl.strip())
                elif m.group(1) in ('FUNCTION', 'STUB'):
                    fn_unit.setdefault(ad, fn)
            d = re.match(r'^\s*#\s*define\s+([A-Za-z_]\w*)', ln)
            if d:
                defines.add(d.group(1))
            c = re.match(r'^\s*(?:class|struct|union|enum)\s+([A-Za-z_]\w*)', ln)
            if c:
                classes.add(c.group(1))
        for t in re.findall(r'[A-Za-z_]\w*', '\n'.join(l for l in lines if not l.lstrip().startswith('//'))):
            idents[t] += 1
    return fn_unit, globals_, idents, defines, classes


def sdk_identifiers():
    """(macros, other names): macros of the compiler's headers (Windows, CRT, DirectX) and their typedefs, struct
    tags and API functions. A macro rewrites the identifier before decoration (PlaySound -> PlaySoundA), so a macro
    clash changes the decorated name and its hash bucket; a plain API name only shadows."""
    out, mac = set(), set()
    dirs = (os.environ.get('INCLUDE') or '').split(';') + [os.path.join(SHARED, 'tools', 'dx8sdk', 'include')]
    for d in dirs:
        if not d or not os.path.isdir(d):
            continue
        for root, _, files in os.walk(d):
            for f in files:
                if not f.lower().endswith(('.h', '.hpp', '.inl')):
                    continue
                try:
                    t = open(os.path.join(root, f), encoding='latin-1').read()
                except OSError:
                    continue
                mac.update(re.findall(r'^\s*#\s*define\s+([A-Za-z_]\w*)', t, re.M))
                out.update(re.findall(r'\btypedef\b[^;{]*?\b([A-Za-z_]\w*)\s*;', t))
                out.update(re.findall(r'\b(?:struct|class|union|interface)\s+([A-Za-z_]\w*)', t))
                out.update(re.findall(r'(?:WINAPI|APIENTRY|__cdecl|_CRTIMP|STDAPI\w*)\s+\**\s*([A-Za-z_]\w*)\s*\(', t))
    return mac, out - mac


def class_bases(src):
    """our class -> first base class, from `class X : public Y` in src"""
    out = {}
    for fn in os.listdir(src):
        if fn.endswith(('.h', '.cpp')):
            t = open(os.path.join(src, fn), encoding='latin-1').read()
            for m in re.finditer(r'\b(?:class|struct)\s+([A-Za-z_]\w*)\s*:\s*(?:public|protected|private)?\s*([A-Za-z_]\w*)', t):
                out.setdefault(m.group(1), m.group(2))
    return out


def root_of(c, bases):
    seen = set()
    while c in bases and c not in seen:
        seen.add(c)
        c = bases[c]
    return c


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--build', default='build')
    ap.add_argument('--out', default=DEFAULT_OUT)
    ap.add_argument('--no-sdk', action='store_true')
    ap.add_argument('--no-members', action='store_true')
    a = ap.parse_args(argv)
    db = os.path.join(a.build, 'ps1')
    P = {f['addr']: f for f in json.load(open(os.path.join(db, 'ps2db.json')))['funcs']}
    X = json.load(open(os.path.join(db, 'pcdb.json')))
    XF = {f['addr']: f for f in X['funcs']}
    M = json.load(open(os.path.join(db, 'matches.json')))
    ours = {}
    for e in json.load(open(os.path.join(a.build, 'reccmp.json')))['data']:
        if e.get('type') == 1:
            ours[int(e['address'], 16)] = e['name']
    fn_unit, globals_, idents, defines, src_classes = scan_src(os.path.join(ROOT, 'src'))
    sdkmac, sdk = (set(), set()) if a.no_sdk else sdk_identifiers()
    bases = class_bases(os.path.join(ROOT, 'src'))
    vslots = set()
    for v in X['vtables'].values():
        vslots.update(v['slots'])
    rows, coll = [], []

    def collide(kind, what, why):
        coll.append((kind, what, why))

    # ---------------- functions -----------------------------------------------------------------------------
    pc2 = {}
    for r in M['pairs']:
        pc2[r['pc']] = r
    tokprop = collections.defaultdict(list)   # token -> [(tier, newname, pcaddr, ourcls, ps2cls)]
    fnrows = {}
    pre_pairs = len(M['pairs'])
    for pc, r in pc2.items():
        f = P[r['ps2']]
        t, ev = tier_fn(r['band'], r['ev'], r['stage'])
        nm = ours.get(pc) or XF.get(pc, {}).get('name') or ''
        ocls, otok = tok_of(nm)
        pcls, ptok = tok_of(f['name'])
        kind = 'vfunc' if pc in vslots else 'func'
        if f['name'].startswith('@') or 'operator' in f['name'] or ptok.startswith('__') or ptok in ('__ct', '__dt'):
            new = ''
            ev += '; ctor/dtor/operator/thunk: not renamed'
        elif ptok == pcls.split('::')[-1] or ptok == '~' + pcls.split('::')[-1] or ptok.startswith('~'):
            new = ''
            ev += '; ctor/dtor: carried by the class rename'
        elif not IDENT.match(ptok or '-'):
            new = ''
            collide('func', '0x%x %s' % (pc, f['name']), 'INVALID name part %r' % ptok)
        else:
            new = ptok
        fnrows[pc] = dict(kind=kind, pc_addr='0x%x' % pc, unit=fn_unit.get(pc, ''), our_qualified=nm, old=otok,
                          new=new, ps2_full=f['name'], tier=t, evidence=ev,
                          placeholder='yes' if PH.match(otok or '') else 'no', scope='token', ps2cls=pcls)
        if new and otok and otok != new and pc in fn_unit:
            tokprop[otok].append((t, new, pc, ocls, pcls))
    # unpaired annotated functions: rows with no name
    for pc, u in fn_unit.items():
        if pc not in fnrows and pc in ours:
            ocls, otok = tok_of(ours[pc])
            fnrows[pc] = dict(kind='vfunc' if pc in vslots else 'func', pc_addr='0x%x' % pc, unit=u, our_qualified=ours[pc],
                              old=otok, new='', ps2_full='', tier='-', evidence='no PS2 pair',
                              placeholder='yes' if PH.match(otok or '') else 'no', scope='token', ps2cls='')
    # token decisions (a token is renamed tree-wide: every class using it must agree)
    tokdec = {}
    our_by_tok = collections.defaultdict(set)
    for pc, nm in ours.items():
        c, t = tok_of(nm)
        if t:
            our_by_tok[t].add(pc)
    for tok, props in tokprop.items():
        best = None
        for ti, T in enumerate(TIERS):
            names = sorted({p[1] for p in props if TIERS.index(p[0]) <= ti})
            if names and best is None:
                if len(names) > 1:
                    collide('func', tok, 'FAMILY SPLIT at tier %s: %s' % (T, ', '.join(names)))
                    best = ('X', None)
                else:
                    best = (T, names[0])
            elif best and best[1] and len(names) > 1:
                collide('func', tok, 'family disagreement below tier %s (kept %s; also %s)' % (best[0], best[1], ', '.join(n for n in names if n != best[1])))
                break
        if not best or not best[1]:
            if best and best[0] == 'X':
                # split family: does each hierarchy (root class) agree on its own? then it is a hierarchy-scoped rename
                byroot = collections.defaultdict(set)
                for p in props:
                    byroot[root_of(p[3].split('::')[-1], bases)].add((p[0], p[1]))
                ok = sum(1 for v in byroot.values() if len({n for t_, n in v if t_ == min(v)[0]}) == 1)
                collide('func', tok, 'HIERARCHY-SCOPED: %d hierarchies use the token, %d of them consistent on their own '
                        '(needs a class-aware rename, not a token rename)' % (len(byroot), ok))
            continue
        T, new = best
        # every hierarchy using the token must have a proposal (else an unrelated family is renamed with it)
        roots_used = {root_of(tok_of(ours[pc])[0].split('::')[-1], bases) for pc in our_by_tok[tok]}
        roots_prop = {root_of(p[3].split('::')[-1], bases) for p in props}
        if len(roots_used) > 1 and roots_used - roots_prop:
            collide('func', tok, 'HIERARCHY-SCOPED: token also used in %d hierarchies with no PS2 pair (e.g. %s)' % (
                len(roots_used - roots_prop), sorted(roots_used - roots_prop)[0]))
            continue
        # a non-placeholder token used by functions that are not all paired the same way: unsafe tree-wide
        if not PH.match(tok):
            unp = [pc for pc in our_by_tok[tok] if pc not in pc2 or tok_of(P[pc2[pc]['ps2']]['name'])[1] != new]
            if unp:
                collide('func', tok, 'SCOPE: real-looking token also used by %d functions not paired to %s (e.g. %s): not renamed tree-wide' % (
                    len(unp), new, ours.get(unp[0], hex(unp[0]))))
                continue
        tokdec[tok] = (T, new)
    # collisions of the new method names
    meth_by_cls = collections.defaultdict(set)
    for pc, nm in ours.items():
        c, t = tok_of(nm)
        meth_by_cls[c].add(t)
    for tok, (T, new) in list(tokdec.items()):
        why = []
        clss = {tok_of(ours[pc])[0] for pc in our_by_tok[tok] if pc in ours}
        for c in clss:
            if new in meth_by_cls.get(c, ()) and new not in tokdec:
                why.append('%s::%s already exists (overload/hiding)' % (c, new))
        if new in src_classes or new in defines:
            why.append('%s is already a class/macro in src' % new)
        if new in sdkmac:
            why.append('%s is a Windows/CRT/DirectX MACRO (rewrites the decorated name)' % new)
        elif new in sdk:
            why.append('%s is also a Windows/CRT/DirectX name (shadowed only; kept)' % new)
        if why:
            collide('func', '%s -> %s' % (tok, new), 'CLASH: ' + '; '.join(why[:3]))
            if any('MACRO' in w or 'class/macro' in w or 'overload' in w for w in why):
                del tokdec[tok]
    for pc, r in fnrows.items():
        d = tokdec.get(r['old'])
        r['decided'] = d[1] if d else ''
        r['dtier'] = d[0] if d else '-'
        rows.append(r)

    # ---------------- classes --------------------------------------------------------------------------------
    cls_rows = {}
    by_target = collections.defaultdict(list)
    ctsv = os.path.join(db, 'ps2_names_classes.tsv')
    for ln in open(ctsv, encoding='utf-8').read().splitlines()[1:]:
        c = ln.split('\t')
        if len(c) < 6:
            continue
        oc, pcn, votes, nm, vt, conf = c[:6]
        T = {'HIGH': 'A', 'MEDIUM': 'B', 'LOW': 'C'}.get(conf, '-')
        if oc == pcn:
            continue
        valid = IDENT.match(pcn) is not None
        if not valid:
            collide('class', '%s -> %s' % (oc, pcn), 'INVALID class name (template / nested)')
        cls_rows[oc] = dict(kind='class', pc_addr='', unit='', our_qualified=oc, old=oc, new=pcn if valid else '',
                            ps2_full=pcn, tier=T, evidence='%s votes %s/%s vtable %s' % (conf, votes, nm, vt or '-'),
                            placeholder='yes' if PH.match(oc) else 'no', scope='token', decided='', dtier='-')
        by_target[pcn].append((TIERS.index(T) if T in TIERS else 9, -int(votes or 0), oc))
    # class names used by our functions but with no class pairing
    for pc, nm in ours.items():
        c = tok_of(nm)[0].split('::')[-1]
        if c and c not in cls_rows and c in src_classes:
            cls_rows[c] = dict(kind='class', pc_addr='', unit='', our_qualified=c, old=c, new='', ps2_full='', tier='-',
                               evidence='no PS2 class pairing', placeholder='yes' if PH.match(c) else 'no', scope='token',
                               decided='', dtier='-')
    renamed_away = {oc for oc, r in cls_rows.items() if r['new']}
    for tgt, lst in by_target.items():
        lst.sort()
        if len(lst) > 1:
            collide('class', tgt, 'TWO CLAIMS: %s (kept %s)' % (', '.join(x[2] for x in lst), lst[0][2]))
        for i, (ti, v, oc) in enumerate(lst):
            r = cls_rows[oc]
            if not r['new'] or i > 0:
                continue
            why = []
            if tgt in src_classes and tgt not in renamed_away:
                why.append('%s is an existing different class/struct in src' % tgt)
            if tgt in defines:
                why.append('%s is a macro in src' % tgt)
            if tgt in sdkmac:
                why.append('%s is a Windows/CRT/DirectX MACRO' % tgt)
            elif tgt in sdk:
                why.append('%s is a Windows/CRT/DirectX identifier' % tgt)
            if why:
                collide('class', '%s -> %s' % (oc, tgt), 'CLASH: ' + '; '.join(why))
                if (tgt in src_classes and tgt not in renamed_away) or tgt in sdk or tgt in sdkmac or tgt in defines:
                    continue
            r['decided'], r['dtier'] = tgt, r['tier']
    rows.extend(cls_rows.values())

    # ---------------- globals (data references of paired functions) -------------------------------------------
    gstarts = sorted(globals_)
    import bisect

    def gl_of(v):
        if GM_LO <= v < GM_HI or POOL_LO <= v < POOL_HI:
            return None
        i = bisect.bisect_right(gstarts, v) - 1
        if i < 0:
            return None
        g = gstarts[i]
        if v - g > 0x800:
            return None
        return g
    sup = collections.defaultdict(collections.Counter)
    refpc, refps = collections.Counter(), collections.Counter()
    refset = collections.defaultdict(set)      # names2: PC functions referencing each global (twin check)
    for pc, r in pc2.items():
        t, _ = tier_fn(r['band'], r['ev'], r['stage'])
        if t == 'C' or pc not in XF:
            continue
        gp = {gl_of(v) for v in XF[pc].get('data', [])} - {None}
        dn = {d for d in P[r['ps2']].get('data') or [] if not d.startswith(('@', 'init$')) and '$' not in d and d != 'init'
              and not d.startswith('__')}
        for g in gp:
            refpc[g] += 1
            refset[g].add(pc)
        for n in dn:
            refps[n] += 1
        for g in gp:
            for n in dn:
                sup[g][n] += 1
    best_g = {}
    for g, cnt in sup.items():
        sc = sorted(((s / float(refpc[g] + refps[n] - s), s, n) for n, s in cnt.items()), reverse=True)
        best_g[g] = sc
    best_n = collections.defaultdict(list)
    for g, sc in best_g.items():
        for j, s, n in sc:
            best_n[n].append((j, s, g))
    claims = collections.defaultdict(list)
    for g in gstarts:
        ident, unit, decl = globals_[g]
        sc = best_g.get(g)
        new, T, ev, full = '', '-', 'no supporting pair', ''
        if sc:
            j, s, n = sc[0]
            second = sc[1][0] if len(sc) > 1 else 0.0
            mutual = max(best_n[n])[2] == g
            ev = 'jaccard %.2f support %d (pc refs %d, ps2 refs %d)%s%s' % (j, s, refpc[g], refps[n], '' if mutual else ', not mutual',
                                                                        ', tie' if second >= j else '')
            if second >= j:
                T = 'C'
            elif mutual and s >= 2 and j >= 0.8:
                T = 'A'
            elif mutual and j >= 0.5:
                T = 'B'
            else:
                T = 'C'
            full = n
            new = n.split('::')[-1]
            # names2: two variables of one unit whose reference sets are equal or nested (adjacent arrays used by the
            # same functions, the g_keyMapsTable / AxisLookupTable case) cannot be told apart by references: A -> B
            if T == 'A':
                tw = [h for h in gstarts if h != g and globals_[h][1] == unit and refset.get(h)
                      and (refset[h] <= refset[g] or refset[g] <= refset[h])]
                if tw:
                    T = 'B'
                    ev += ', twin reference set with %s: demoted to B' % ', '.join(globals_[h][0] for h in tw[:3])
            claims[n].append((TIERS.index(T), g))
        kind = 'cstatic' if '::' in full else 'global'
        rows.append(dict(kind=kind, pc_addr='0x%x' % g, unit=unit, our_qualified=ident, old=ident,
                         new=new if (new and IDENT.match(new)) else '', ps2_full=full, tier=T,
                         evidence=ev + ('; PS2 has it as a CLASS STATIC: a declaration change, not a rename' if kind == 'cstatic' else ''),
                         placeholder='yes' if PH.match(ident) else 'no', scope='token', decided='', dtier='-'))
    gl_rows = [r for r in rows if r['kind'] in ('global', 'cstatic')]
    owner = {n: sorted(v)[0][1] for n, v in claims.items()}
    for n, v in claims.items():
        if len(v) > 1:
            collide('global', n, 'TWO CLAIMS: %s' % ', '.join(globals_[g][0] for t, g in sorted(v)))
    gl_tok = collections.Counter(r['old'] for r in gl_rows)
    for r in gl_rows:
        if not r['new'] or r['kind'] != 'global':
            continue
        if owner.get(r['ps2_full']) != int(r['pc_addr'], 16):
            continue
        why = []
        if gl_tok[r['old']] > 1:
            why.append('our identifier %s names %d annotated globals (file statics): token rename unsafe' % (r['old'], gl_tok[r['old']]))
        if idents.get(r['new']) and r['new'] != r['old']:
            why.append('%s already an identifier in src (%d uses)' % (r['new'], idents[r['new']]))
        if r['new'] in sdk or r['new'] in sdkmac:
            why.append('%s is a Windows/CRT/DirectX identifier' % r['new'])
        if why:
            collide('global', '%s -> %s' % (r['old'], r['new']), 'CLASH: ' + '; '.join(why))
            continue
        if r['old'] != r['new']:
            r['decided'], r['dtier'] = r['new'], r['tier']

    # ---------------- function-local statics (staticnames.py logic) ------------------------------------------
    import staticorder
    import staticnames
    fnmap = {}
    for r in fnrows.values():
        if r['ps2_full'] and r['tier'] in TIERS:
            fnmap[r['our_qualified'].split('(')[0]] = (int(r['pc_addr'], 16), r['ps2_full'], r['tier'])
    clsmap = {oc: (r['decided'], r['dtier']) for oc, r in cls_rows.items() if r['decided']}
    ps2db = json.load(open(os.path.join(db, 'ps2db.json')))
    lstatic_units = {}
    for objp in staticorder.find_objs(a.build):
        unit, subs, notes, unresolved = staticnames.unit_names(objp, clsmap, fnmap, ps2db)
        syms = [s for s in staticorder.obj_symbols(objp) if s[0] == '.bss']
        lstatic_units[unit] = dict(n=len(syms), subs=subs, unresolved=unresolved)
        for sec, off, key, name, fpart in syms:
            if name.startswith('$S'):
                continue
            fn = fpart.split('@')[0]
            ocls = fpart.split('@')[1] if '@' in fpart else ''
            qual = (ocls + '::' if ocls else '') + fn
            fr = fnmap.get(qual)
            new = subs.get(name, '')
            ok = fr is not None and any(u.startswith('STATIC %s' % qual) for u in unresolved) is False
            rows.append(dict(kind='lstatic', pc_addr='0x%x' % fr[0] if fr else '', unit=unit, our_qualified='%s::%s' % (qual, name),
                             old=name, new=new if ok else '', ps2_full=new, tier=fr[2] if (fr and ok and new) else ('-' if not new else 'C'),
                             evidence='PS2 Name$id references in declaration order' if ok else 'unresolved', placeholder='yes' if PH.match(name) else 'no',
                             scope='function', decided=new if (ok and new and new != name) else '', dtier=fr[2] if (fr and ok and new) else '-'))

    # ---------------- members (PS2 DWARF, two game files' visible types) ---------------------------------------
    if not a.no_members:
        try:
            import dwarf1
            mrows = member_rows(dwarf1, a.build, ctsv, cls_rows)
            rows.extend(mrows)
        except Exception as ex:  # noqa: BLE001
            print('members skipped: %s' % ex, file=sys.stderr)
    mtok = collections.Counter()
    for t in re.findall(r'\b(m_\w+)\s*(?:\[[^\]]*\])?\s*;', ''.join(open(os.path.join(ROOT, 'src', f), encoding='latin-1').read()
                                                                  for f in os.listdir(os.path.join(ROOT, 'src')) if f.endswith('.h'))):
        mtok[t] += 1
    for r in rows:
        if r['kind'] != 'member' or not r['new']:
            continue
        if mtok[r['old']] != 1:
            collide('member', '%s -> %s' % (r['our_qualified'], r['new']), 'SCOPE: member token %s declared %d times in headers: class-scoped rename needed' % (r['old'], mtok[r['old']]))
            continue
        if idents.get(r['new']) or r['new'] in sdk or r['new'] in sdkmac:
            collide('member', '%s -> %s' % (r['our_qualified'], r['new']), 'CLASH: %s already an identifier' % r['new'])
            continue
        r['decided'], r['dtier'] = r['new'], r['tier']

    # ---------------- write -------------------------------------------------------------------------------
    os.makedirs(a.out, exist_ok=True)
    cols = COLUMNS + ['decided', 'dtier']
    with open(os.path.join(a.out, 'nametable.tsv'), 'w', encoding='utf-8') as fo:
        fo.write('\t'.join(cols) + '\n')
        for r in rows:
            fo.write('\t'.join(str(r.get(c, '')) for c in cols) + '\n')
    with open(os.path.join(a.out, 'collisions.tsv'), 'w', encoding='utf-8') as fo:
        fo.write('kind\twhat\twhy\n')
        for c in coll:
            fo.write('\t'.join(c) + '\n')
    write_names_dirs(a, rows, lstatic_units, cls_rows, fnmap)
    cov = coverage(rows, coll, lstatic_units, pre_pairs)
    open(os.path.join(a.out, 'coverage.txt'), 'w', encoding='utf-8').write(cov)
    print(cov[:4000])
    return 0


def member_rows(dwarf1, build, ctsv, cls_rows):
    """agreeing / shape-differing members of DWARF-paired classes (dwarf1.diff run with a member hook)"""
    dw = dwarf1.Dwarf(dwarf1.ELF)
    dwarf1.MEMBER_HOOK = []
    scratch = os.path.join(build, 'ps1', 'ps2_types_diff_names1.md')
    rows_, detail, unmapped = dwarf1.diff(dw, build, None, ctsv, scratch)
    trusted = {(r[0], r[1]) for r in rows_ if dwarf1.trust(r[3], r[5]) == 'TRUSTED'}
    out = []
    for pname, oc, conf, off, pmem, status, ourm in dwarf1.MEMBER_HOOK:
        if status not in ('start', 'shape') or not ourm or ourm.startswith(('<', '(')):
            continue
        cr = cls_rows.get(oc)
        ct = cr['tier'] if cr else ('A' if conf == 'NAME' else '-')
        T = 'A' if ((pname, oc) in trusted and ct == 'A') else ('B' if ct in 'AB' else 'C')
        valid = IDENT.match(pmem or '-') is not None
        out.append(dict(kind='member', pc_addr='+0x%x' % off, unit='', our_qualified='%s::%s' % (oc, ourm), old=ourm,
                        new=pmem if (valid and pmem != ourm) else '', ps2_full='%s::%s' % (pname, pmem), tier=T if pmem != ourm else '=',
                        evidence='DWARF %s offset %s %s%s' % (status, hex(off), 'TRUSTED' if (pname, oc) in trusted else 'untrusted', ', class ' + ct),
                        placeholder='yes' if PH.match(ourm) else 'no', scope='class', decided='', dtier='-'))
    return out


def write_names_dirs(a, rows, lstatic_units, cls_rows, fnmap):
    """per-unit old=new files for staticorder solveall: function, class and type renames that appear in the
    decorated keys (at the selected tiers), static names of A/B functions"""
    for sel in ('A', 'AB'):
        d = os.path.join(a.out, 'names_' + sel)
        os.makedirs(d, exist_ok=True)
        glob = {}
        for r in rows:
            if r['kind'] in ('func', 'vfunc', 'class') and r.get('decided') and r['dtier'] in sel:
                glob[r['old']] = r['decided']
        for unit, info in lstatic_units.items():
            subs = dict(glob)
            for r in rows:
                if r['kind'] == 'lstatic' and r['unit'] == unit and r.get('decided') and r['dtier'] in sel:
                    subs[r['old']] = r['decided']
            # keep only names that matter in this unit's keys (smaller files)
            with open(os.path.join(d, unit.split('.')[0] + '.names'), 'w', encoding='utf-8') as fo:
                fo.write('# %s tier %s (tools/ps2/nametable.py)\n' % (unit, sel))
                for k, v in sorted(subs.items()):
                    fo.write('%s=%s\n' % (k, v))


def coverage(rows, coll, lstatic_units, pre_pairs):
    L = []
    by = collections.defaultdict(collections.Counter)
    dec = collections.defaultdict(collections.Counter)
    for r in rows:
        by[r['kind']][r['tier'] if r['tier'] in TIERS else ('same' if r['tier'] == '=' else 'none')] += 1
        if r.get('decided'):
            dec[r['kind']][r['dtier']] += 1
    L.append('pre-existing function pairings (ps2match, notes/ps2_names.md): %d' % pre_pairs)
    L.append('%-8s %6s %6s %6s %6s %6s | rename decided A / B / C' % ('kind', 'A', 'B', 'C', 'none', 'same'))
    for k in ('func', 'vfunc', 'class', 'global', 'cstatic', 'lstatic', 'member'):
        c = by[k]
        L.append('%-8s %6d %6d %6d %6d %6d | %d / %d / %d' % (k, c['A'], c['B'], c['C'], c['none'], c['same'], dec[k]['A'], dec[k]['B'], dec[k]['C']))
    ck = collections.Counter(c[0] + ':' + c[2].split(':')[0].split(' ')[0] for c in coll)
    L.append('collisions: ' + ', '.join('%s %d' % kv for kv in sorted(ck.items())))
    # per unit
    L.append('')
    L.append('per unit: functions annotated / with A or B pair / placeholders left after AB / local statics unresolved / FULL')
    units = collections.defaultdict(list)
    for r in rows:
        if r['kind'] in ('func', 'vfunc') and r['unit']:
            units[r['unit']].append(r)
    full, nophs = [], []
    L.append('per unit columns: functions, A/B paired (share), placeholders left, local-static parts unresolved, '
             'functions whose every name part is real')
    decided_cls = {r['old'] for r in rows if r['kind'] == 'class' and r.get('decided') and r['dtier'] in 'AB'}
    for u in sorted(units):
        fs = units[u]
        ab = sum(1 for r in fs if r['tier'] in 'AB')
        left = 0
        for r in fs:
            ocls = r['our_qualified'].split('(')[0].rpartition('::')[0].split('::')[-1]
            fn_ok = (not r['placeholder'] == 'yes') or (r.get('decided') and r['dtier'] in 'AB')
            cls_ok = (not ocls) or not PH.match(ocls) or ocls in decided_cls
            if not (fn_ok and cls_ok):
                left += 1
        ls = lstatic_units.get(u + '.obj') or lstatic_units.get(u) or {}
        unres = len(ls.get('unresolved', []))
        # FULL = every function's name parts are REAL at A/B: paired, its token rename decided or not needed, its
        # class decided or already the PS2 name; and no local static name part missing
        real = 0
        for r in fs:
            ocls = r['our_qualified'].split('(')[0].rpartition('::')[0].split('::')[-1]
            fn_real = r['tier'] in ('A', 'B') and (r.get('decided') or not r['new'] or r['new'] == r['old'])
            cls_real = (not ocls) or ocls in decided_cls or ocls == r.get('ps2cls', '').split('::')[-1]
            real += 1 if (fn_real and cls_real) else 0
        isfull = real == len(fs) and unres == 0
        noph = left == 0 and unres == 0
        if isfull:
            full.append(u)
        elif noph:
            nophs.append(u)
        L.append('  %-24s %4d %4d (%3.0f%%) %4d %3d %4d %s' % (u, len(fs), ab, 100.0 * ab / len(fs), left, unres, real,
                                                          'FULL' if isfull else ('no-placeholder' if noph else '')))
    L.append('units fully renameable at A+B (every function and class name part a decided PS2 name, every local '
             'static name part known): %d of %d' % (len(full), len(units)))
    L.append('  ' + ' '.join(full))
    L.append('units with no placeholder left after A+B but some invented (non-PS2) names kept: %d' % len(nophs))
    L.append('  ' + ' '.join(nophs))
    return '\n'.join(L) + '\n'


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
