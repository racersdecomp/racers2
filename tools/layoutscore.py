#!/usr/bin/env python
"""layoutscore: how far is the LAYOUT of our exe from the original's? (lay4)

usage (worktree root, after tools/cmp.sh):
  python tools/layoutscore.py [--build build] [--units FILE] [--events FILE] [--json OUT.json] [-v]
  python tools/layoutscore.py --selftest

The function headline says "this function's bytes match"; exe_score says "this byte is equal at the same address"
(3.5%, a number that one early shift keeps near zero whatever else is right). This tool measures the things that
DECIDE addresses, each as a count that moves only when that thing is fixed:

  code   every paired function of .text, walked in the ORIGINAL's address order. delta = our address - original
         address. A STEP is a change of delta from one paired function to the next; each step has exactly one cause:
           order     our address goes backwards, or other PAIRED functions of ours lie between the two
           extent    nothing lies between on either side: the slot (start to next start) of the earlier function
                     has another length (the function is not byte-identical, or its padding / tail differs)
           extra     only UNPAIRED functions of ours lie between (code the original does not have there)
           missing   only UNPAIRED original functions lie between (code we do not have there)
           extra+missing  unpaired code on both sides, of different total length
         Reported: functions with step 0 ("at the original distance from the previous original function"), steps by
         cause, functions in the longest run that keeps the original order (the rest are DISPLACED), displaced by
         kind (COMDAT / plain section, own unit or another object), functions whose start address equals the
         original's, units with no step inside, units in original order.
  init   the dynamic-initialiser table (.CRT$XCU): entries in the original vs ours.
  data   per section (.rdata / .data / .bss): paired objects, objects at the ORIGINAL address, objects at the
         original distance from the previous paired object (step 0), section sizes.
  pe     header fields, data directories, section table rows, import list (set and order), Rich header entries,
         bytes after the last section: number of differences.

Inputs are read at run time (reccmp pairing through equiv.Model, the linker map, the object files, the two exes);
nothing here embeds an address-to-name pair. `--units` / `--events` write per-unit / per-step tables with addresses:
keep those files in notes/, never in the repository. `--json` writes counts only.
"""
import argparse
import bisect
import glob
import json
import os
import re
import struct
import sys
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)


# ---------------------------------------------------------------- pure helpers (selftested)
def lis_keep(seq):
    """indices of one longest strictly increasing subsequence of seq"""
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


def unit_position(addrs):
    """where a unit lies in our image: the median address of its functions (robust against a few displaced ones)"""
    s = sorted(addrs)
    return s[len(s) // 2]


def classify_steps(ostarts, rstarts, pair, nonexact=()):
    """ostarts / rstarts: sorted function starts of the original / ours; pair: orig -> ours (injective).
    -> list of (orig addr, step, cause, previous paired orig addr). Only non-zero steps are listed."""
    rindex = {a: i for i, a in enumerate(rstarts)}
    rpaired = set(pair.values())
    out = []
    prev = None
    for f in ostarts:
        if f not in pair:
            continue
        if prev is None:
            prev = f
            continue
        p, prev = prev, f
        step = (pair[f] - pair[p]) - (f - p)
        if step == 0:
            continue
        rp, rf = pair[p], pair[f]
        missing = bisect.bisect_left(ostarts, f) - bisect.bisect_right(ostarts, p)
        if rf <= rp:
            cause = 'order'
        else:
            between = rstarts[rindex[rp] + 1:rindex[rf]]
            if any(x in rpaired for x in between):
                cause = 'order'
            elif between and missing:
                cause = 'extra+missing'
            elif between:
                cause = 'extra'
            elif missing:
                cause = 'missing'
            else:
                cause = 'extent'
        out.append((f, step, cause, p))
    return out


def parse_map(path):
    """-> [(address, name, object, is_function, section number)] of a LINK 6 map file"""
    syms = []
    rx = re.compile(r'\s*(\d{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8}) (f| ) (i| ) (\S+)')
    for ln in open(path, errors='replace'):
        mm = rx.match(ln)
        if mm:
            syms.append((int(mm.group(4), 16), mm.group(3), mm.group(7), mm.group(5) == 'f', int(mm.group(1))))
    return syms


def coff_comdat(path):
    """symbol name -> True when the symbol is defined in a COMDAT section of this object"""
    data = open(path, 'rb').read()
    machine, nsect, _ts, symptr, nsym, optsize, _ch = struct.unpack_from('<HHIIIHH', data, 0)
    if machine != 0x14c:
        return {}
    strtab = symptr + nsym * 18
    flags = [struct.unpack_from('<I', data, 20 + optsize + k * 40 + 36)[0] for k in range(nsect)]
    out = {}
    i = 0
    while i < nsym:
        o = symptr + i * 18
        raw = data[o:o + 8]
        _value, secnum, _typ, sclass, naux = struct.unpack_from('<IhHBB', data, o + 8)
        if sclass in (2, 3) and 0 < secnum <= nsect:
            if raw[:4] == b'\0\0\0\0':
                off = struct.unpack_from('<I', raw, 4)[0]
                n = data[strtab + off:data.index(b'\0', strtab + off)].decode('latin-1')
            else:
                n = raw.rstrip(b'\0').decode('latin-1')
            out[n] = bool(flags[secnum - 1] & 0x1000)
        i += 1 + naux
    return out


def rich_header(raw):
    """-> [(product id, build, count)] of the Rich header, [] when there is none"""
    e = struct.unpack_from('<I', raw, 0x3c)[0]
    i = raw.find(b'Rich', 0x40, e)
    if i < 0:
        return []
    key = struct.unpack_from('<I', raw, i + 4)[0]
    out = []
    j = i - 8
    while j >= 0x40:
        a, b = struct.unpack_from('<II', raw, j)
        a ^= key
        b ^= key
        if a == 0x536e6144:
            break
        out.append((a >> 16, a & 0xffff, b))
        j -= 8
    return [x for x in out[::-1] if x != (0, 0, 0)]


# ---------------------------------------------------------------- code layout
def code_layout(m, bdir, shared, pairs=None):
    import progress_common as pc
    syms = parse_map(os.path.join(bdir, 'LEGORacers2.map'))
    tlo, thi = m.ours.secs['.text']
    ourf = defaultdict(list)
    for a, n, o, f, s in syms:
        if s == 1 and tlo <= a < thi:
            ourf[a].append((n, o))
    if pairs is None:
        pair = dict(m.o2r)
        for o_, (r_, _sz) in m.label_pairs.items():
            pair.setdefault(o_, r_)
    else:
        pair = dict(pairs)
    for r_ in pair.values():
        ourf.setdefault(r_, [])
    rstarts = sorted(ourf)
    allf = pc.all_functions()
    otlo, othi = m.orig.secs['.text']
    pair = {o: r for o, r in pair.items() if otlo <= o < othi and tlo <= r < thi}
    seen = {}
    for o in sorted(pair):           # injective: the lowest original address keeps a shared address of ours
        seen.setdefault(pair[o], o)
    pair = {o: r for r, o in seen.items()}
    ostarts = sorted(set(a for a in allf if otlo <= a < othi) | set(pair))
    onext = {a: (ostarts[i + 1] if i + 1 < len(ostarts) else othi) for i, a in enumerate(ostarts)}
    r2o = {r: o for o, r in pair.items()}
    lib = pc.library_addrs()
    gf = pc.game_functions()
    if not os.path.exists(os.path.join(shared, 'notes', 'unit_starts.txt')): raise SystemExit('layoutscore.py: needs ' + os.path.join(shared, 'notes', 'unit_starts.txt') + ' (local notes data, not in the repo)')
    units = sorted(int(l.split()[0], 16) for l in open(os.path.join(shared, 'notes', 'unit_starts.txt'))
                   if l.strip() and not l.startswith('#'))

    def ounit(a):
        i = bisect.bisect_right(units, a) - 1
        return units[i] if i >= 0 else 0

    def robj(r):
        for _n, o in ourf.get(r, []):
            return o
        return '?'

    comdat = {}
    for p in glob.glob(os.path.join(bdir, 'CMakeFiles', 'lr2.dir', '**', '*.obj'), recursive=True):
        try:
            comdat[os.path.basename(p)] = coff_comdat(p)
        except (OSError, struct.error, ValueError):
            pass

    def iscomdat(r):
        for n, o in ourf.get(r, []):
            c = comdat.get(o, {}).get(n)
            if c is not None:
                return c
        return None

    events = classify_steps(ostarts, rstarts, pair)
    ev_cause = Counter(e[2] for e in events)
    ev_bytes = Counter()
    for e in events:
        ev_bytes[e[2]] += abs(e[1])
    # order: longest run in original order
    seq = [(r, r2o[r]) for r in rstarts if r in r2o]
    keep_i = lis_keep([o for _r, o in seq])
    keep = {seq[i][1] for i in keep_i}
    maj = defaultdict(Counter)
    for r, o in seq:
        if o in keep:
            maj[ounit(o)][robj(r)] += 1
    umaj = {u: c.most_common(1)[0][0] for u, c in maj.items()}
    disp = Counter()
    disp_bytes = Counter()
    disp_rows = []
    for r, o in seq:
        if o in keep:
            continue
        ob = robj(r)
        c = iscomdat(r)
        sect = 'COMDAT' if c else ('plain' if c is False else 'unknown')
        where = 'own unit' if ob == umaj.get(ounit(o)) else 'another object'
        area = 'library' if (o in lib or o >= pc.GAME_END) else 'game'
        k = '%s, %s, %s' % (area, where, sect)
        disp[k] += 1
        disp_bytes[k] += onext[o] - o
        disp_rows.append((o, r, ob, k))
    # units
    ev_in = Counter(ounit(e[0]) for e in events if ounit(e[0]) == ounit(e[3]))
    disp_in = Counter(ounit(o) for o, _r, _ob, _k in disp_rows)
    rows = []
    firsts = []
    for i, u in enumerate(units):
        hi = units[i + 1] if i + 1 < len(units) else pc.GAME_END
        allu = [o for o in ostarts if u <= o < hi and o in pair]
        fs = [o for o in allu if o in keep]
        if allu:                     # position of the unit in ours: median over ALL its paired functions (not the run)
            firsts.append(unit_position([pair[o] for o in allu]))
        if not fs:
            rows.append((u, None, None, None, 0, 0, len(allu), '?'))
            continue
        rows.append((u, pair[fs[0]], pair[fs[0]] - fs[0], pair[fs[-1]] - fs[-1], ev_in[u], disp_in[u], len(allu), umaj.get(u, '?')))
    unit_order = len(lis_keep(firsts))
    inplace = [o for o in pair if pair[o] == o]
    game_pairs = [o for o in pair if o in gf]
    nonzero = {e[0] for e in events}
    res = dict(
        original_functions=len(ostarts), our_functions=len(rstarts), paired=len(pair),
        game_functions=len(gf), game_paired=len(game_pairs),
        start_equal=len(inplace), start_equal_game=sum(1 for o in inplace if o in gf),
        start_equal_game_bytes=sum(gf[o] for o in inplace if o in gf), game_bytes=sum(gf.values()),
        step0=len(pair) - len(events) - 1, steps=len(events), steps_by_cause=dict(ev_cause), step_bytes_by_cause=dict(ev_bytes),
        step0_game=sum(1 for o in game_pairs if o not in nonzero),
        in_original_order=len(keep), displaced=len(seq) - len(keep), displaced_by_kind=dict(disp),
        displaced_bytes_by_kind=dict(disp_bytes),
        units=len(units), units_without_step=sum(1 for r in rows if r[1] is not None and r[4] == 0),
        units_in_order=unit_order, units_first_paired=len(firsts),
        text_size_original=othi - otlo, text_size_ours=thi - tlo,
        first_step=('%#x' % events[0][0], events[0][1], events[0][2]) if events else None)
    return res, rows, events, dict(pair=pair, ostarts=ostarts, rstarts=rstarts, ourf=ourf, onext=onext)


def init_table(m, shared, bdir):
    """entries of the dynamic-initialiser table: original (ghidra functables.csv, the largest table) vs ours (map)"""
    import csv
    best = 0
    p = os.path.join(shared, 'ghidra_out2', 'functables.csv')
    if os.path.exists(p):
        for row in csv.DictReader(open(p, newline='')):
            best = max(best, int(row['slots']))
    ours = 0
    for ln in open(os.path.join(bdir, 'LEGORacers2.map'), errors='replace'):
        mm = re.match(r'\s*\d{4}:[0-9a-f]{8} ([0-9a-f]{8})H \.CRT\$XCU', ln)
        if mm:
            ours = int(mm.group(1), 16) // 4
            break
    return dict(original_initialisers=best, our_initialisers=ours)


# ---------------------------------------------------------------- data layout
def data_layout(m):
    out = {}
    secs = {}
    for k in ('.rdata', '.data'):
        lo, hi = m.orig.secs[k]
        init_hi = hi
        for blo, bhi in m.orig.bss:
            if lo <= blo and bhi <= hi:
                init_hi = blo
        secs[k] = (lo, init_hi)
    secs['.bss'] = (min(a for a, _b in m.orig.bss), max(b for _a, b in m.orig.bss)) if m.orig.bss else (0, 0)
    osz = {k: v[1] - v[0] for k, v in secs.items()}
    rsec = {}
    for k in ('.rdata', '.data'):
        lo, hi = m.ours.secs[k]
        init_hi = hi
        for blo, bhi in m.ours.bss:
            if lo <= blo and bhi <= hi:
                init_hi = blo
        rsec[k] = init_hi - lo
    rsec['.bss'] = sum(b - a for a, b in m.ours.bss)
    for k, (lo, hi) in secs.items():
        ps = sorted({(o, rlo - m.dshift if getattr(m, 'dshift', 0) and rlo >= m.sh_lo else rlo)
                     for rlo, rhi, o, name in m.ranges if lo <= o < hi and '.dll::' not in name.lower()})
        o2 = {}
        for o, r in ps:
            o2.setdefault(o, r)
        ps = sorted(o2.items())
        same = sum(1 for o, r in ps if o == r)
        step0 = sum(1 for (o1, r1), (o2_, r2) in zip(ps, ps[1:]) if (r2 - r1) == (o2_ - o1))
        keep = len(lis_keep([r for _o, r in ps])) if ps else 0
        out[k] = dict(paired_objects=len(ps), at_original_address=same, step0=step0, in_original_order=keep,
                      size_original=osz[k], size_ours=rsec[k])
    return out


# ---------------------------------------------------------------- PE
def _imports(img):
    import pefile
    out = []
    try:
        img.pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_IMPORT']])
        for ent in getattr(img.pe, 'DIRECTORY_ENTRY_IMPORT', []):
            dll = ent.dll.decode(errors='replace').lower()
            for imp in ent.imports:
                out.append((dll, imp.name.decode(errors='replace') if imp.name else '#%d' % imp.ordinal))
    except Exception:  # pylint: disable=broad-except
        pass
    return out


def pe_layout(m):
    a, b = m.orig, m.ours
    fields = []
    for hdr in ('DOS_HEADER', 'FILE_HEADER', 'OPTIONAL_HEADER'):
        da, db = getattr(a.pe, hdr).dump_dict(), getattr(b.pe, hdr).dump_dict()
        for k in da:
            if k == 'Structure':
                continue
            if da[k]['Value'] != db.get(k, {}).get('Value'):
                fields.append('%s.%s' % (hdr.split('_')[0], k))
    dirs = []
    for x, y in zip(a.pe.OPTIONAL_HEADER.DATA_DIRECTORY, b.pe.OPTIONAL_HEADER.DATA_DIRECTORY):
        if (x.VirtualAddress, x.Size) != (y.VirtualAddress, y.Size):
            dirs.append(x.name.replace('IMAGE_DIRECTORY_ENTRY_', ''))
    sa = [(s.Name, s.VirtualAddress, s.Misc_VirtualSize, s.SizeOfRawData, s.PointerToRawData, s.Characteristics) for s in a.pe.sections]
    sb = [(s.Name, s.VirtualAddress, s.Misc_VirtualSize, s.SizeOfRawData, s.PointerToRawData, s.Characteristics) for s in b.pe.sections]
    sec_rows = sum(1 for x, y in zip(sa, sb) if x != y) + abs(len(sa) - len(sb))
    ia, ib = _imports(a), _imports(b)
    common = set(ia) & set(ib)
    ra, rb = rich_header(a.raw), rich_header(b.raw)
    ea = max(s.PointerToRawData + s.SizeOfRawData for s in a.pe.sections)
    eb = max(s.PointerToRawData + s.SizeOfRawData for s in b.pe.sections)
    stub_a = a.raw[0x40:struct.unpack_from('<I', a.raw, 0x3c)[0]]
    stub_b = b.raw[0x40:struct.unpack_from('<I', b.raw, 0x3c)[0]]
    return dict(header_fields_differing=fields, data_directories_differing=dirs, section_rows_differing=sec_rows,
                imports_original=len(ia), imports_ours=len(ib), imports_only_original=len(set(ia) - set(ib)),
                imports_only_ours=len(set(ib) - set(ia)),
                import_dll_order_equal=[d for i, (d, _n) in enumerate(ia) if i == 0 or ia[i - 1][0] != d]
                == [d for i, (d, _n) in enumerate(ib) if i == 0 or ib[i - 1][0] != d],
                import_common_order_equal=[x for x in ia if x in common] == [x for x in ib if x in common],
                rich_entries_original=len(ra), rich_entries_ours=len(rb), rich_entries_common=len(set(ra) & set(rb)),
                rich_equal=ra == rb, dos_stub_and_rich_len=(len(stub_a), len(stub_b)),
                trailing_bytes=(len(a.raw) - ea, len(b.raw) - eb), file_size=(len(a.raw), len(b.raw)),
                debug_directory=(a.pe.OPTIONAL_HEADER.DATA_DIRECTORY[6].Size, b.pe.OPTIONAL_HEADER.DATA_DIRECTORY[6].Size))


# ---------------------------------------------------------------- report
def pct(a, b):
    return '%.1f%%' % (100.0 * a / b) if b else 'n/a'


def render(R):
    c, i, d, p = R['code'], R['init'], R['data'], R['pe']
    L = ['layoutscore (counts; see tools/layoutscore.py for the definitions)', '',
         'CODE  paired functions %d (original %d, ours %d)' % (c['paired'], c['original_functions'], c['our_functions']),
         '  start address equal to the original     %5d / %d   (game: %d functions, %d / %d bytes = %s)' % (
             c['start_equal'], c['paired'], c['start_equal_game'], c['start_equal_game_bytes'], c['game_bytes'],
             pct(c['start_equal_game_bytes'], c['game_bytes'])),
         '  original distance from previous (step 0) %5d / %d   (%s)' % (c['step0'], c['paired'] - 1, pct(c['step0'], c['paired'] - 1)),
         '  in original order (longest run)          %5d / %d   (%s), displaced %d' % (c['in_original_order'], c['paired'],
                                                                                    pct(c['in_original_order'], c['paired']), c['displaced']),
         '  steps by cause: ' + ', '.join('%s %d' % kv for kv in sorted(c['steps_by_cause'].items(), key=lambda kv: -kv[1])),
         '  displaced by kind: ' + '; '.join('%s %d' % kv for kv in sorted(c['displaced_by_kind'].items(), key=lambda kv: -kv[1])),
         '  units with no step inside                %5d / %d   units in original order (median position) %d / %d' % (
             c['units_without_step'], c['units'], c['units_in_order'], c['units_first_paired']),
         '  .text size original %#x ours %#x (%+d)   first step: %s' % (c['text_size_original'], c['text_size_ours'],
                                                                      c['text_size_ours'] - c['text_size_original'], c['first_step']),
         'INIT  dynamic initialisers: original %d, ours %d (%+d)' % (i['original_initialisers'], i['our_initialisers'],
                                                                    i['our_initialisers'] - i['original_initialisers']),
         'DATA']
    for k in ('.rdata', '.data', '.bss'):
        x = d[k]
        L.append('  %-6s paired %5d  at original address %5d (%s)  step 0 %5d (%s)  in order %5d  size orig %#x ours %#x (%+d)' % (
            k, x['paired_objects'], x['at_original_address'], pct(x['at_original_address'], x['paired_objects']), x['step0'],
            pct(x['step0'], max(x['paired_objects'] - 1, 1)), x['in_original_order'], x['size_original'], x['size_ours'],
            x['size_ours'] - x['size_original']))
    L += ['PE    header fields differing %d: %s' % (len(p['header_fields_differing']), ', '.join(p['header_fields_differing'])),
          '  data directories differing %d: %s' % (len(p['data_directories_differing']), ', '.join(p['data_directories_differing'])),
          '  section rows differing %d; imports original %d ours %d (only original %d, only ours %d; DLL order equal %s; common order equal %s)' % (
              p['section_rows_differing'], p['imports_original'], p['imports_ours'], p['imports_only_original'], p['imports_only_ours'],
              p['import_dll_order_equal'], p['import_common_order_equal']),
          '  Rich header entries original %d ours %d common %d equal %s; file size %d vs %d; bytes after last section %d vs %d; debug directory %d vs %d' % (
              p['rich_entries_original'], p['rich_entries_ours'], p['rich_entries_common'], p['rich_equal'], p['file_size'][0], p['file_size'][1],
              p['trailing_bytes'][0], p['trailing_bytes'][1], p['debug_directory'][0], p['debug_directory'][1])]
    return L


def selftest():
    assert lis_keep([1, 5, 2, 3, 9, 4]) == {0, 2, 3, 5}
    assert lis_keep([]) == set()
    # three units, the second and third swapped in ours, one stray function far away: 2 of 3 in order
    pos = [unit_position(x) for x in ([0x10, 0x20, 0x9000], [0x300, 0x310], [0x100, 0x110, 0x120])]
    assert pos == [0x20, 0x310, 0x110] and len(lis_keep(pos)) == 2, pos
    # original: f at 0x10,0x20,0x30,0x40,0x50; ours: same, then one slot longer, then an extra function, then swapped
    o = [0x10, 0x20, 0x30, 0x40, 0x50, 0x60]
    pr = {0x10: 0x10, 0x20: 0x20, 0x30: 0x40, 0x40: 0x60, 0x50: 0x80, 0x60: 0x70}
    r = sorted(set(pr.values()) | {0x50})
    ev = classify_steps(o, r, pr)
    assert [(e[0], e[1], e[2]) for e in ev] == [(0x30, 0x10, 'extent'), (0x40, 0x10, 'extra'), (0x50, 0x10, 'order'), (0x60, -0x20, 'order')], ev
    # missing original function between two paired ones
    ev = classify_steps([0x10, 0x20, 0x30], [0x10, 0x20], {0x10: 0x10, 0x30: 0x20})
    assert [(e[1], e[2]) for e in ev] == [(-0x10, 'missing')], ev
    ev = classify_steps([0x10, 0x20, 0x30], [0x10, 0x20, 0x40], {0x10: 0x10, 0x30: 0x40})
    assert [(e[1], e[2]) for e in ev] == [(0x10, 'extra+missing')], ev
    assert classify_steps([0x10, 0x20], [0x110, 0x120], {0x10: 0x110, 0x20: 0x120}) == []
    raw = bytearray(0x200)
    struct.pack_into('<I', raw, 0x3c, 0x100)
    key = 0x11223344
    struct.pack_into('<4I', raw, 0x80, 0x536e6144 ^ key, key, key, key)
    struct.pack_into('<II', raw, 0x90, ((11 << 16) | 8966) ^ key, 281 ^ key)
    raw[0x98:0x9c] = b'Rich'
    struct.pack_into('<I', raw, 0x9c, key)
    assert rich_header(bytes(raw)) == [(11, 8966, 281)], rich_header(bytes(raw))
    print('layoutscore selftest OK')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', default=None)
    ap.add_argument('--units', help='write the per-unit table (addresses: notes only)')
    ap.add_argument('--events', help='write every step event (addresses: notes only)')
    ap.add_argument('--json', help='write the counts as JSON')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        selftest()
        return
    import builddir
    import equiv
    import progress_common as pc
    bdir = os.path.abspath(a.build or builddir.default())
    builddir.say(bdir)
    m = equiv.Model(bdir)
    code, rows, events, _ctx = code_layout(m, bdir, pc.SHARED)
    R = dict(code=code, init=init_table(m, pc.SHARED, bdir), data=data_layout(m), pe=pe_layout(m))
    print('\n'.join(render(R)))
    if a.units:
        with open(a.units, 'w') as fh:
            fh.write('# unit start (original), our start, delta at the first / last function, steps inside, displaced, paired functions, our object\n')
            for u, rs, d0, d1, ne, nd, n, ob in rows:
                if rs is None:
                    fh.write('%08x  -        (no paired function in order)  fns %d\n' % (u, n))
                else:
                    fh.write('%08x %08x %+8d %+8d  steps %3d  displaced %3d  fns %4d  %s\n' % (u, rs, d0, d1, ne, nd, n, ob))
    if a.events:
        with open(a.events, 'w') as fh:
            for f, step, cause, p in events:
                fh.write('%08x %+9d %-13s after %08x\n' % (f, step, cause, p))
    if a.json:
        json.dump(R, open(a.json, 'w'), indent=1, sort_keys=True)


if __name__ == '__main__':
    main()
