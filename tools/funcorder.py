#!/usr/bin/env python
"""funcorder: why is a game function not where the original has it? (lay6, notes/layout_rules.md)

usage (worktree root, after tools/cmp.sh):
  python tools/funcorder.py [--build build] [--fixlist FILE] [--rows FILE] [-v]
  python tools/funcorder.py --verify [--build build]      check the emission / link rules against the build
  python tools/funcorder.py --selftest

The rules it applies (measured with toy objects, notes/layout_rules.md section 1):
  C1  cl /O2 emits one COMDAT per function. An out-of-line extern function ("nodup" selection) is emitted where it
      is DEFINED, in definition order. A file-scope dynamic initialiser ($E group) is emitted where its object is
      defined.
  C2  a DEFERRED function (inline / in-class member / implicit member / compiler helper = "any" selection, or a
      static function defined before its first use) is emitted in the flush that follows the first emitted function
      whose references reach it (directly, through a vtable, or through another deferred function); functions of one
      flush come in definition order. Template instantiations come at the end of the unit.
  L1  LINK lays the objects out in command-line order (library members after them), each object's sections in
      file order; of a pick-any COMDAT it keeps the copy of the FIRST object that has it, at that object's position.
  L2  /OPT:ICF keeps one member of a group of identical COMDATs; which one is not a function of link order or
      name (it changes with the number of members), so a folded function is reported as class F, not judged.

Classification of every paired game function that is out of place (per unit, not by one global longest run):
  i    definition order: an out-of-line function of ours is defined at another place of its own .cpp than the
       original's address order asks for. Fix: move the definition (the fix list names the predecessor).
  i-f  follows: a deferred function that is out of place only because its trigger function is (class i); it moves
       with the trigger. No edit of its own.
  i-h  a deferred function whose trigger is right but whose order inside the flush differs: definition order in
       the header / class body.
  ii   kind or use differs: a deferred function of ours sits where the original's position cannot be a flush
       position of ours (the original defines it out of line there, or the original's first user is a function
       whose copy of ours does not reference it), or the reverse for an out-of-line function of ours.
  iii  another object: the function is kept from an object that is not the unit's own (sub-kinds: out-of-line
       definition in another .cpp; inline first used by an earlier object; own object emits no copy).
  F    folded: the address of ours is an ICF survivor shared with other symbols (position decided by L2).
  iv   none of the above.

Inputs are read at run time (reccmp pairing through equiv.Model, the linker map, the object files, both exes);
nothing here embeds an address-to-name pair. `--fixlist` / `--rows` write tables with addresses and names: keep
them in notes/, never in the repository.
"""
import argparse
import bisect
import os
import re
import struct
import sys
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

SEL = {0: '-', 1: 'nodup', 2: 'any', 3: 'samesize', 4: 'exact', 5: 'assoc', 6: 'largest'}


# ---------------------------------------------------------------- COFF
def coff(path):
    """-> list of sections (file order): dict(i, name, size, flags, comdat, sel, syms=[(value, name, static)],
    refs=set of section indices / external names referenced by its relocations)"""
    d = open(path, 'rb').read()
    machine, nsect, _ts, symptr, nsym, optsize, _ch = struct.unpack_from('<HHIIIHH', d, 0)
    if machine != 0x14c:
        raise ValueError('not i386 COFF')
    strtab = symptr + nsym * 18

    def nm(raw):
        if raw[:4] == b'\0\0\0\0':
            off = struct.unpack_from('<I', raw, 4)[0]
            return d[strtab + off:d.index(b'\0', strtab + off)].decode('latin-1')
        return raw.rstrip(b'\0').decode('latin-1')

    secs = []
    for k in range(nsect):
        o = 20 + optsize + k * 40
        name = d[o:o + 8].rstrip(b'\0').decode('latin-1')
        size, _raw, relptr = struct.unpack_from('<III', d, o + 16)
        nrel, = struct.unpack_from('<H', d, o + 32)
        flags, = struct.unpack_from('<I', d, o + 36)
        secs.append(dict(i=k + 1, name=name, size=size, flags=flags, comdat=bool(flags & 0x1000), sel=0, syms=[],
                         relptr=relptr, nrel=nrel, refs=set()))
    symsec, weak = {}, {}
    i = 0
    while i < nsym:
        o = symptr + i * 18
        raw = d[o:o + 8]
        value, secnum, _typ, sclass, naux = struct.unpack_from('<IhHBB', d, o + 8)
        n = nm(raw)
        if 0 < secnum <= nsect:
            s = secs[secnum - 1]
            symsec[i] = secnum
            if sclass == 3 and naux and n == s['name']:
                s['sel'] = d[o + 18 + 14]
            elif sclass in (2, 3):
                s['syms'].append((value, n, sclass == 3))
        elif sclass == 105 and naux:        # weak external (??_E -> ??_G): resolve to its default symbol
            weak[i] = struct.unpack_from('<I', d, o + 18)[0]
        elif sclass == 2:
            symsec[i] = n
        i += 1 + naux
    defined = {}
    for s in secs:
        for _v, n, st in s['syms']:
            if not st:
                defined[n] = s['i']
    for i, t in list(symsec.items()):       # an undefined-external record of a symbol the object defines later
        if not isinstance(t, int) and t in defined:
            symsec[i] = defined[t]
    for i, tag in weak.items():
        if tag in symsec:
            symsec[i] = symsec[tag]
    for s in secs:
        for k in range(s['nrel']):
            _va, si, _ty = struct.unpack_from('<IIH', d, s['relptr'] + k * 10)
            t = symsec.get(si)
            if t is not None:
                s['refs'].add(t)
    return secs


def is_code(s):
    return bool(s['flags'] & 0x20) and s['name'].startswith('.text') and not s['name'].startswith('.text$x')


def fn_kind(s):
    """kind of a code section: 'plain' (non-COMDAT .text), 'init' ($E function), 'deferred' (pick-any or a static
    function), 'fixed' (out-of-line extern)"""
    if not s['comdat']:
        return 'plain'
    names = [n for _v, n, _st in s['syms']]
    if any(n.startswith('_$E') for n in names):
        return 'init'
    if s['sel'] == 2:
        return 'deferred'
    if s['syms'] and all(st for _v, _n, st in s['syms']):
        return 'deferred'
    return 'fixed'


def closure(secs, start, stop_fixed=True):
    """indices of deferred code sections reachable from section index `start` through relocations: through COMDAT
    data sections (vtables) and deferred functions, not through out-of-line functions or plain data sections"""
    byi = {s['i']: s for s in secs}
    seen, out, todo = {start}, set(), [start]
    while todo:
        s = byi[todo.pop()]
        for t in s['refs']:
            if not isinstance(t, int) or t in seen:
                continue
            seen.add(t)
            ts = byi[t]
            if is_code(ts):
                k = fn_kind(ts)
                if k == 'deferred':
                    out.add(t)
                    todo.append(t)
                elif k == 'init':        # an atexit thunk of a local static: emitted with the flush
                    out.add(t)
                    todo.append(t)
                elif not stop_fixed:
                    todo.append(t)
            elif ts['comdat'] and not ts['name'].startswith('.debug'):
                todo.append(t)
    return out


def emission_points(secs):
    """-> (points, group): `points` = ordered list of (point id, [member section indices]) for the functions that are
    emitted at a place of their own: an out-of-line function, or the group of $E functions of one file-scope object
    (id = its last section). `group` maps every member to its point id. $E functions that the initialiser table
    does not reach (atexit thunks of function-local statics) are not points; they come with a flush."""
    byi = {s['i']: s for s in secs}
    roots = set()
    for s in secs:
        if not s['comdat'] and not is_code(s):
            for t in s['refs']:
                if isinstance(t, int) and is_code(byi[t]) and fn_kind(byi[t]) == 'init':
                    roots.add(t)
    grp = {}
    for r in sorted(roots):
        todo = [r]
        while todo:
            x = todo.pop()
            if x in grp:
                continue
            grp[x] = r
            for t in byi[x]['refs']:
                if isinstance(t, int) and is_code(byi[t]) and fn_kind(byi[t]) == 'init' and t not in grp:
                    todo.append(t)
    members = defaultdict(list)
    for x, r in grp.items():
        members[r].append(x)
    points, group, seen = [], {}, set()
    for s in secs:
        if not is_code(s):
            continue
        k = fn_kind(s)
        if k in ('fixed', 'plain'):
            points.append((s['i'], [s['i']]))
            group[s['i']] = s['i']
        elif k == 'init' and s['i'] in grp and grp[s['i']] not in seen:
            r = grp[s['i']]
            seen.add(r)
            pid = max(members[r])
            points.append((pid, sorted(members[r])))
            for x in members[r]:
                group[x] = pid
    return points, group


def predict_triggers(secs):
    """rule C2 applied to one object: {deferred section index: id of the emission point whose flush should hold it}"""
    points, group = emission_points(secs)
    pred, done = {}, set()
    for pid, mem in points:
        reach = set()
        for x in mem:
            reach |= closure(secs, x)
        for t in sorted(reach):
            if t not in done and t not in group:
                done.add(t)
                pred[t] = pid
    return pred


def actual_triggers(secs):
    """{deferred section index: id of the nearest preceding emission point in file order}"""
    _points, group = emission_points(secs)
    out, cur = {}, None
    for s in secs:
        if not is_code(s):
            continue
        if s['i'] in group:
            cur = group[s['i']]
        else:
            out[s['i']] = cur
    return out


def lis_keep(seq):
    tails, tidx, prev = [], [], [None] * len(seq)
    for i, v in enumerate(seq):
        j = bisect.bisect_left(tails, v)
        if j == len(tails):
            tails.append(v)
            tidx.append(i)
        else:
            tails[j] = v
            tidx[j] = i
        prev[i] = tidx[j - 1] if j else None
    keep = set()
    k = tidx[-1] if tidx else None
    while k is not None:
        keep.add(k)
        k = prev[k]
    return keep


# ---------------------------------------------------------------- build inputs
def link_order(bdir):
    rsp = os.path.join(bdir, 'CMakeFiles', 'lr2.dir', 'objects1.rsp')
    return [p for p in open(rsp).read().split() if p.lower().endswith('.obj')]


def load_objects(bdir):
    """-> ([basename in link order], {basename: sections})"""
    order, objs = [], {}
    for p in link_order(bdir):
        b = os.path.basename(p)
        try:
            objs[b] = coff(os.path.join(bdir, p))
            order.append(b)
        except (OSError, ValueError, struct.error):
            pass
    return order, objs


def parse_map(path):
    syms = []
    rx = re.compile(r'\s*(\d{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8}) (f| ) (i| ) (\S+)')
    for ln in open(path, errors='replace'):
        mm = rx.match(ln)
        if mm and int(mm.group(1)) == 1:
            syms.append((int(mm.group(4), 16), mm.group(3), mm.group(7)))
    return syms


def verify(bdir):
    """rules L1 and C2 against the real build: counts of agreements and residuals"""
    order, objs = load_objects(bdir)
    syms = parse_map(os.path.join(bdir, 'LEGORacers2.map'))
    first_obj = {}
    secof = {}
    for b in order:
        for s in objs[b]:
            if is_code(s):
                for _v, n, st in s['syms']:
                    secof[(b, n)] = s
                    if not st and s['comdat'] and s['sel'] == 2:
                        first_obj.setdefault(n, b)
    by_addr = defaultdict(list)
    for a, n, o in syms:
        by_addr[a].append((n, o))
    # L1a: inside an object, addresses follow the file order of the sections
    per = defaultdict(list)
    folded = notin = 0
    for a, n, o in syms:
        if o not in objs:
            continue
        s = secof.get((o, n))
        if s is None:
            notin += 1          # the symbol's address is another object's copy (ICF) or a non-code symbol
            continue
        per[o].append((a, s['i'], n))
    mono_ok = mono_bad = 0
    bad_rows = []
    for o, rows in per.items():
        rows.sort()
        prev = None
        for a, i, n in rows:
            if prev is not None and i < prev[1] and a != prev[0]:
                mono_bad += 1
                bad_rows.append((o, n))
            else:
                mono_ok += 1
            prev = (a, i, n)
    # L1b: objects in command-line order (median address of each object's symbols)
    med = []
    for b in order:
        r = sorted(a for a, _i, _n in per.get(b, []))
        if r:
            med.append(r[len(r) // 2])
    obj_in_order = len(lis_keep(med))
    # L1c: a pick-any symbol is kept from the first object that has it
    any_ok = any_bad = any_fold = 0
    any_rows = []
    for a, n, o in syms:
        fo = first_obj.get(n)
        if fo is None or o not in objs:
            continue
        if o == fo:
            any_ok += 1
        elif len(by_addr[a]) > 1:
            any_fold += 1
        else:
            any_bad += 1
            any_rows.append((n, o, fo))
    # C2: deferred functions sit in the flush of the first emitted function that reaches them
    c_ok = c_bad = c_none = 0
    c_rows = []
    tmpl_tail = thunk_tail = 0
    helper = Counter()
    first_point = {}
    for b in order:
        secs = objs[b]
        pred, act = predict_triggers(secs), actual_triggers(secs)
        byi = {s['i']: s for s in secs}
        code = [s['i'] for s in secs if is_code(s)]
        last_fixed = max([i for i in code if fn_kind(byi[i]) in ('fixed', 'plain')] or [0])
        pts = emission_points(secs)[0]
        first_point[b] = pts[0][0] if pts else None
        for i, a in act.items():
            p = pred.get(i)
            nm_ = byi[i]['syms'][0][1] if byi[i]['syms'] else '?'
            if nm_.startswith('??_H@') or nm_.startswith('??_I@'):
                helper[a == first_point.get(b)] += 1
            elif '@@W' in nm_ and i > last_fixed:
                thunk_tail += 1
            elif p is None:
                c_none += 1
                c_rows.append((b, nm_, 'unreached'))
            elif p == a:
                c_ok += 1
            elif i > last_fixed and '?$' in nm_:
                tmpl_tail += 1
            else:
                c_bad += 1
                c_rows.append((b, nm_, 'flush of section %s, predicted %s' % (a, p)))
    return dict(objects=len(order), l1_mono_ok=mono_ok, l1_mono_bad=mono_bad, l1_bad_rows=bad_rows,
                l1_objects_in_order=obj_in_order, l1_objects=len(med), symbols_from_other_object=notin,
                any_first_ok=any_ok, any_first_bad=any_bad, any_first_folded=any_fold, any_rows=any_rows,
                c2_ok=c_ok, c2_bad=c_bad, c2_unreached=c_none, c2_template_tail=tmpl_tail, c2_thunk_tail=thunk_tail, c2_helper_first=helper[True], c2_helper_other=helper[False], c2_rows=c_rows)


# ---------------------------------------------------------------- the original's references
def orig_refs(m, starts):
    """{function start: set of function starts it references} in the original: call / jmp targets, immediates that
    are function starts, and the code pointers of a table in .rdata whose address is an operand (vtables)"""
    import capstone
    from capstone import x86 as X
    img = m.orig
    tlo, thi = img.secs['.text']
    rlo, rhi = img.secs['.rdata']
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    sset = set(starts)
    out = {}

    def table(a):
        r = set()
        while rlo <= a < rhi - 3:
            v = struct.unpack('<I', img.read(a, 4))[0]
            if v not in sset:
                break
            r.add(v)
            a += 4
        return r

    for i, s in enumerate(starts):
        e = starts[i + 1] if i + 1 < len(starts) else thi
        refs = set()
        for ins in md.disasm(img.read(s, e - s), s):
            for op in ins.operands:
                v = None
                if op.type == X.X86_OP_IMM:
                    v = op.imm & 0xffffffff
                elif op.type == X.X86_OP_MEM:
                    v = op.mem.disp & 0xffffffff
                if v is None:
                    continue
                if v in sset and v != s:
                    refs.add(v)
                elif rlo <= v < rhi:
                    refs |= table(v)
        out[s] = refs
    return out


def orig_closure(refs, g, deferred, limit=400):
    """original functions reachable from g through functions that are deferred in OUR build (and g itself)"""
    seen, todo = {g}, [g]
    while todo and len(seen) < limit:
        for t in refs.get(todo.pop(), ()):
            if t not in seen:
                seen.add(t)
                if t in deferred:
                    todo.append(t)
    return seen


# ---------------------------------------------------------------- classification
def classify(m, bdir, shared, verbose=False):
    import layoutscore as ls
    import progress_common as pc
    _code, _rows, _events, ctx = ls.code_layout(m, bdir, shared)
    pair, ourf, ostarts, onext = ctx['pair'], ctx['ourf'], ctx['ostarts'], ctx['onext']
    order, objs = load_objects(bdir)
    opos = {b: k for k, b in enumerate(order)}
    gf = pc.game_functions()
    units = sorted(int(l.split()[0], 16) for l in open(os.path.join(shared, 'notes', 'unit_starts.txt'))
                   if l.strip() and not l.startswith('#'))

    def ounit(a):
        i = bisect.bisect_right(units, a) - 1
        return units[i] if i >= 0 else 0

    secof = {}
    for b in order:
        for s in objs[b]:
            if is_code(s):
                for _v, n, _st in s['syms']:
                    secof[(b, n)] = s
    # our function -> (object, section, name); a symbol whose object does not define it is a fold survivor's alias
    info = {}
    for o, r in pair.items():
        if o not in gf:
            continue
        cands = ourf.get(r, [])
        hit = None
        for n, ob in cands:
            s = secof.get((ob, n))
            if s is not None:
                hit = (ob, s, n)
                break
        shared_addr = len({n for n, _ob in cands}) > 1
        info[o] = dict(r=r, obj=hit[0] if hit else (cands[0][1] if cands else '?'), sec=hit[1] if hit else None,
                       name=hit[2] if hit else (cands[0][0] if cands else '?'), shared=shared_addr,
                       names=[n for n, _ob in cands])
    # the unit's own object: majority object of its paired game functions
    maj = defaultdict(Counter)
    for o, d in info.items():
        maj[ounit(o)][d['obj']] += 1
    umaj = {u: c.most_common(1)[0][0] for u, c in maj.items()}
    obj_unit = {}
    for u, b in umaj.items():
        obj_unit.setdefault(b, u)
    deferred_orig = {o for o, d in info.items() if d['sec'] is not None and fn_kind(d['sec']) == 'deferred'}
    refs = orig_refs(m, ostarts)
    trig_cache, pred_cache, clos_cache = {}, {}, {}

    def obj_tables(b):
        if b not in trig_cache:
            trig_cache[b] = actual_triggers(objs[b])
            pred_cache[b] = predict_triggers(objs[b])
        return trig_cache[b], pred_cache[b]

    def our_closure(b, i):
        if (b, i) not in clos_cache:
            clos_cache[(b, i)] = closure(objs[b], i)
        return clos_cache[(b, i)]

    rows = []
    for u in units:
        own = umaj.get(u)
        members = sorted(o for o in info if ounit(o) == u)
        if not members or own is None:
            continue
        inown = [o for o in members if info[o]['obj'] == own and info[o]['sec'] is not None]
        # order inside the unit: our file order of the sections (ties: address), against the original's addresses
        seq = sorted(inown, key=lambda o: (info[o]['sec']['i'], info[o]['r']))
        keep = lis_keep(seq)
        inorder = {seq[k] for k in keep}
        sec2orig = {info[o]['sec']['i']: o for o in inown}
        act, _pred = obj_tables(own)
        fixed_orig = sorted(o for o in inown if fn_kind(info[o]['sec']) in ('fixed', 'init', 'plain'))
        for o in members:
            d = info[o]
            prev = [x for x in members if x < o]
            after = prev[-1] if prev else None
            base = dict(orig=o, unit=u, own=own, obj=d['obj'], name=d['name'], after=after, size=onext[o] - o)
            if d['shared'] and d['obj'] != own:
                rows.append(dict(base, cls='F', why='address shared with %d other symbols (ICF survivor in %s)' % (len(d['names']) - 1, d['obj'])))
                continue
            if d['obj'] != own:
                kind = fn_kind(d['sec']) if d['sec'] is not None else '?'
                if kind == 'fixed' or kind == 'init' or kind == 'plain':
                    why = 'out-of-line definition lives in %s; the original has it in the unit of %s' % (d['obj'], own)
                    sub = 'iii-def'
                elif kind == 'deferred':
                    has_own = (own, d['name']) in secof
                    if opos.get(d['obj'], 0) < opos.get(own, 0):
                        sub = 'iii-early'
                        why = 'inline copy kept from the earlier object %s (first user there); the original has no copy before %s' % (d['obj'], own)
                    elif has_own:
                        sub = 'iii-?'
                        why = 'own object has a copy but the kept one is in %s' % d['obj']
                    else:
                        sub = 'iii-nocopy'
                        why = '%s emits no copy (no out-of-line use there); kept from the later object %s' % (own, d['obj'])
                else:
                    sub, why = 'iii-?', 'symbol not found in its object'
                rows.append(dict(base, cls='iii', sub=sub, why=why, kind=kind))
                continue
            if d['sec'] is None:
                rows.append(dict(base, cls='iv', why='no section for the symbol'))
                continue
            if o in inorder:
                continue
            kind = fn_kind(d['sec'])
            if d['shared']:
                rows.append(dict(base, cls='F', kind=kind, why='address shared with %d other symbols (ICF survivor position)' % (len(d['names']) - 1)))
                continue
            if kind in ('fixed', 'plain', 'init'):
                # would the original's position be a flush position? (evidence for "inline in the original")
                g = None
                for x in reversed(prev):
                    if x in info and info[x]['sec'] is not None and info[x]['obj'] == own and fn_kind(info[x]['sec']) in ('fixed', 'init', 'plain') and x in inorder:
                        g = x
                        break
                flushlike = g is not None and o in orig_closure(refs, g, deferred_orig) and g != after
                if kind == 'init':
                    rows.append(dict(base, cls='i', sub='i-init', kind=kind, why='dynamic initialiser: the global is defined at another place of the unit'))
                else:
                    rows.append(dict(base, cls='i', sub='i', kind=kind, flushlike=flushlike,
                                     why='out-of-line definition at another place of the .cpp' + (' (the original position is also a flush position of %#x)' % g if flushlike else '')))
                continue
            # deferred function of ours, in its own object, out of the unit's order
            my_trig = act.get(d['sec']['i'])
            my_trig_o = sec2orig.get(my_trig)
            g_orig = None
            for x in reversed(fixed_orig):
                if x < o:
                    g_orig = x
                    break
            # trigger predicted for the original's function order: first (by original address) emitted function of
            # ours whose references reach the function
            g_pred = None
            for x in fixed_orig:
                if d['sec']['i'] in our_closure(own, info[x]['sec']['i']):
                    g_pred = x
                    break
            if g_orig is not None and g_pred == g_orig:
                if my_trig_o == g_orig:
                    rows.append(dict(base, cls='i', sub='i-h', kind=kind, trig=g_orig, why='right flush (after %#x), other order inside it: definition order in the header / class body' % g_orig))
                else:
                    rows.append(dict(base, cls='i', sub='i-f', kind=kind, trig=g_orig, why='follows its trigger %#x once that is in the original order' % g_orig))
                continue
            oc = orig_closure(refs, g_orig, deferred_orig) if g_orig is not None else set()
            if g_orig is not None and o in oc:
                rows.append(dict(base, cls='ii', sub='ii-use', kind=kind, trig=g_orig,
                                 why='the original %#x reaches it, our copy of that function does not (call inlined or missing in ours)%s' % (g_orig, '' if g_pred is None else '; ours first reaches it from %#x' % g_pred)))
            elif g_pred is not None and g_orig is not None and g_pred < g_orig:
                rows.append(dict(base, cls='ii', sub='ii-kind', kind=kind, trig=g_orig,
                                 why='ours is deferred and first reached from %#x, the original places it after %#x which does not reach it: out of line in the original (or inlined into %#x there)' % (g_pred, g_orig, g_pred)))
            elif g_pred is None:
                rows.append(dict(base, cls='iv', kind=kind, why='deferred function not reached from any paired emitted function of the unit'))
            else:
                rows.append(dict(base, cls='ii', sub='ii-kind', kind=kind, trig=g_orig,
                                 why='the original places it after %s, before our first user %#x: out of line in the original' % ('%#x' % g_orig if g_orig else 'the unit start', g_pred)))
    return rows, info, umaj


def render(rows):
    out = []
    c = Counter(r['cls'] for r in rows)
    b = Counter()
    for r in rows:
        b[r['cls']] += r['size']
    sub = Counter(r.get('sub', r['cls']) for r in rows)
    out.append('funcorder: paired game functions out of place, by cause (per unit)')
    for k, label in (('i', 'i   definition order'), ('ii', 'ii  kind / use differs'), ('iii', 'iii another object'),
                     ('F', 'F   ICF survivor position'), ('iv', 'iv  unexplained')):
        out.append('  %-28s %4d functions %7d bytes' % (label, c[k], b[k]))
    out.append('  sub-kinds: ' + ', '.join('%s %d' % kv for kv in sorted(sub.items())))
    out.append('  units touched: %d; units needing a definition move (i): %d' % (
        len({r['unit'] for r in rows}), len({r['unit'] for r in rows if r.get('sub') == 'i'})))
    return out


def selftest():
    def S(i, name, sel, syms, refs=(), flags=0x60501020, comdat=True):
        return dict(i=i, name=name, size=16, flags=flags | (0x1000 if comdat else 0), comdat=comdat, sel=sel,
                    syms=[(0, n, st) for n, st in syms], refs=set(refs))
    rd = 0x40301040
    secs = [
        S(1, '.text', 1, [('f1', False)], [3]),            # f1 -> inl_b
        S(2, '.text', 2, [('inl_a', False)]),
        S(3, '.text', 2, [('inl_b', False)], [2]),         # inl_b -> inl_a (transitive)
        S(4, '.text', 1, [('f2', False)], [5, 2]),         # f2 -> vtable -> virt ; f2 -> inl_a (already emitted)
        S(5, '.rdata', 2, [('vt', False)], [6], flags=rd),
        S(6, '.text', 2, [('virt', False)]),
        S(7, '.text', 1, [('stat', True)]),                # static, reached from f2? no: from f3
        S(8, '.text', 1, [('f3', False)], [7]),
    ]
    assert fn_kind(secs[0]) == 'fixed' and fn_kind(secs[1]) == 'deferred' and fn_kind(secs[6]) == 'deferred'
    assert closure(secs, 1) == {2, 3}, closure(secs, 1)
    p = predict_triggers(secs)
    assert p == {2: 1, 3: 1, 6: 4, 7: 8}, p
    a = actual_triggers(secs)
    assert a == {2: 1, 3: 1, 6: 4, 7: 4}, a           # the static sits in f2's flush: a residual against C2
    assert lis_keep([1, 5, 2, 3, 4]) == {0, 2, 3, 4}
    e = S(9, '.text', 1, [('_$E1', True)])
    assert fn_kind(e) == 'init'
    print('funcorder selftest OK')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', default=None)
    ap.add_argument('--verify', action='store_true')
    ap.add_argument('--fixlist', help='write the per-unit fix list (names and addresses: notes only)')
    ap.add_argument('--rows', help='write every classified function (names and addresses: notes only)')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        selftest()
        return
    import builddir
    bdir = os.path.abspath(a.build or builddir.default())
    builddir.say(bdir)
    if a.verify:
        v = verify(bdir)
        print('funcorder --verify (%d objects of the link line)' % v['objects'])
        print('  L1 section order inside an object: %d symbols in file order, %d not' % (v['l1_mono_ok'], v['l1_mono_bad']))
        print('  L1 objects in command-line order: %d / %d' % (v['l1_objects_in_order'], v['l1_objects']))
        print('  L1 pick-any kept from the first object that has it: %d yes, %d no, %d folded into another address' % (
            v['any_first_ok'], v['any_first_bad'], v['any_first_folded']))
        print('  map symbols whose address is not their own object\'s section (ICF aliases, data): %d' % v['symbols_from_other_object'])
        print('  C2 deferred functions in the predicted flush: %d yes, %d no, %d unreached, %d template instantiations at the unit end' % (
            v['c2_ok'], v['c2_bad'], v['c2_unreached'], v['c2_template_tail']))
        print('  C3 vector ctor/dtor iterators in the first flush of the unit: %d yes, %d no; adjustor thunks at the unit end: %d' % (
            v['c2_helper_first'], v['c2_helper_other'], v['c2_thunk_tail']))
        if a.v:
            for r in v['l1_bad_rows'][:40]:
                print('    L1 order:', r)
            for r in v['any_rows'][:40]:
                print('    pick-any:', r)
            for r in v['c2_rows']:
                print('    C2:', r)
        return
    import equiv
    import progress_common as pc
    m = equiv.Model(bdir)
    rows, info, umaj = classify(m, bdir, pc.SHARED, a.v)
    print('\n'.join(render(rows)))
    if a.rows:
        with open(a.rows, 'w') as fh:
            fh.write('# original address, class, sub-kind, our kind, unit start, our object, name, reason\n')
            for r in sorted(rows, key=lambda r: r['orig']):
                fh.write('%08x %-3s %-10s %-8s unit %08x %-28s %s | %s\n' % (r['orig'], r['cls'], r.get('sub', ''), r.get('kind', ''), r['unit'], r['obj'], r['name'], r['why']))
    if a.fixlist:
        byu = defaultdict(list)
        for r in rows:
            byu[r['unit']].append(r)
        with open(a.fixlist, 'w') as fh:
            fh.write('# per-unit fix list (tools/funcorder.py). MOVE = move the definition in the unit\'s .cpp so that it follows the\n'
                     '# named function (the original\'s predecessor); other lines say what kind of change is needed.\n')
            for u in sorted(byu):
                rs = sorted(byu[u], key=lambda r: r['orig'])
                fh.write('\nunit %08x  %s  (%d)\n' % (u, umaj.get(u, '?'), len(rs)))
                for r in rs:
                    aft = info.get(r['after'], {}).get('name', 'unit start') if r['after'] else 'unit start'
                    verb = {'i': 'MOVE', 'i-init': 'MOVE-GLOBAL', 'i-f': 'follows', 'i-h': 'HEADER-ORDER'}.get(r.get('sub'), r['cls'].upper())
                    fh.write('  %-12s %08x %s\n      after %s%s\n      %s\n' % (verb, r['orig'], r['name'], '%08x ' % r['after'] if r['after'] else '', aft, r['why']))


if __name__ == '__main__':
    main()
