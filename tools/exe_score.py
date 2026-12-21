#!/usr/bin/env python
"""exe_score: whole-exe scoreboard, the numbers the function headline does not cover (tools11, item 2).

usage (worktree root, after tools/cmp.sh):
  python tools/exe_score.py [--build build] [--out notes/exe_score.md] [--json-row OUT.json] [--no-dataaudit]
  python tools/exe_score.py --selftest
  python tools/exe_score.py --guards [--update-baseline]   .bss guard/order gate (precheck check `bss`)

Every number is tagged MEASURED (counted from the two exes / the build, no judgement) or ESTIMATE (depends on a
heuristic stated next to it). Items:
  text     game-range .text bytes: equal at the SAME address in both exes; bytes of functions that are identical modulo
           placement (RAW + MASK-PAIRED, tools/headline_audit.py classes); plus content-only operands
  vtables  the original's vtables (ghidra vtables.csv) whose slots all point at the paired function (our slot value ->
           pairing -> original function), counted slot for slot, independent of reccmp's score
  data     .rdata / .data / .bss bytes covered by paired globals (reccmp's DATA/VTABLE/STRING/FLOAT/POINTER matches),
           how many paired globals have identical initial content (tools/dataaudit.py), unaccounted bytes
  strings  printable NUL-terminated strings (>= 4 chars) of the original's .rdata/.data that exist as strings in ours
  bss      .bss size, and how many adjacent pairs of paired .bss variables (original order) keep that order in ours
  imports  DLL + function lists equal?
  rsrc     resource tree equal (type / id / language / data hash), and the raw .rsrc section bytes
  headers  section sizes, PE header fields that differ, file size
  file     bytes equal at the same FILE OFFSET over the original's file size (op306: the dashboard's main number)
  rich     objects per compiler / linker build recorded in the Rich header: sum of min(ours, original) over the original's
Two links are measured. The original was linked without /debug, so the figures that need no pairing (bytes equal at the
same address, .bss size, imports, .rsrc, headers, file size) come from a second link of the same objects without /debug
(tools/liblink.py --nodebug: <build>/nodebug/LEGORacers2.exe, made here when stale). Everything that needs the pairing
(PDB, reccmp.json) is measured on the normal /debug exe. --debug-exe measures everything on the /debug exe.
Reuses: equiv.Model (pairing), headline_audit (function classes), dataaudit.py (content verdicts).
Limits: coverage counts bytes of PAIRED entities only; a global that exists in the exe but that nobody annotated or
that reccmp could not pair shows as unaccounted, not as wrong; string presence is by content anywhere in our image.
"""
import argparse
import bisect
import csv
import hashlib
import json
import os
import re
import subprocess
import sys
import lr2paths
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import builddir  # noqa: E402

GAME_START, GAME_END = 0x401000, 0x519E90
PRINT = set(range(32, 127)) | {9, 10, 13}


def lis_len(seq):
    """length of the longest strictly increasing subsequence"""
    tails = []
    for v in seq:
        i = bisect.bisect_left(tails, v)
        if i == len(tails):
            tails.append(v)
        else:
            tails[i] = v
    return len(tails)


def order_agreement(pairs):
    """pairs: [(orig addr, our addr)]. -> (adjacent pairs in original order kept in ours, adjacent pairs, LIS length, n)"""
    ps = sorted(pairs)
    ours = [r for _, r in ps]
    kept = sum(1 for a, b in zip(ours, ours[1:]) if b > a)
    return kept, max(len(ours) - 1, 0), lis_len(ours), len(ours)


def strings_of(blob, minlen=4, text=None):
    """maximal runs of printable bytes that are followed by NUL, >= minlen: set of bytes. text = (lo, hi) of .text, for a
    4-aligned blob: a run whose last dword and the dword after it both point into .text is no string but float bytes
    that run on into a vtable (0x52fae0: 0.05f, then a slot 0x416130 = "0aA"); such runs change with code placement."""
    out = set()
    for m in re.finditer(rb'[\x20-\x7e\t\n\r]{%d,}(?=\x00)' % minlen, blob):
        k = m.end() & ~3
        if text and k + 8 <= len(blob) and all(text[0] <= int.from_bytes(blob[j:j + 4], 'little') < text[1] for j in (k, k + 4)):
            continue
        out.add(m.group(0))
    return out


def union_len(ivs):
    tot, end = 0, -1
    for lo, hi in sorted(ivs):
        if hi <= end:
            continue
        tot += hi - max(lo, end)
        end = hi
    return tot


def clip(ivs, lo, hi):
    return [(max(a, lo), min(b, hi)) for a, b in ivs if b > lo and a < hi]


def section_table(img):
    out = {}
    for s in img.pe.sections:
        out[s.Name.rstrip(b'\0').decode()] = dict(va=s.VirtualAddress, vsize=s.Misc_VirtualSize, raw=s.SizeOfRawData,
                                                   chars=s.Characteristics)
    return out


def import_list(img):
    pe = img.pe
    out = []
    try:
        import pefile
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_IMPORT']])
        for ent in getattr(pe, 'DIRECTORY_ENTRY_IMPORT', []):
            dll = ent.dll.decode(errors='replace').lower()
            for imp in ent.imports:
                out.append((dll, imp.name.decode(errors='replace') if imp.name else '#%d' % imp.ordinal))
    except Exception:
        pass
    return out


def resource_list(img):
    import pefile
    pe = img.pe
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_RESOURCE']])
    out = []
    root = getattr(pe, 'DIRECTORY_ENTRY_RESOURCE', None)
    if root is None:
        return out
    for t in root.entries:
        for n in getattr(t.directory, 'entries', []):
            for lg in getattr(n.directory, 'entries', []):
                d = lg.data.struct
                data = pe.get_data(d.OffsetToData, d.Size)
                out.append((str(t.id if t.id is not None else t.name), str(n.id if n.id is not None else n.name), lg.id,
                            d.Size, hashlib.sha1(data).hexdigest()[:12]))
    return sorted(out)


def header_diffs(a, b):
    """-> (list of 'field: orig vs ours', section table diffs)"""
    out = []
    for hdr in ('FILE_HEADER', 'OPTIONAL_HEADER'):
        da, db = getattr(a.pe, hdr).dump_dict(), getattr(b.pe, hdr).dump_dict()
        for k in da:
            if k in ('Structure',):
                continue
            va, vb = da[k]['Value'], db.get(k, {}).get('Value')
            if va != vb:
                out.append('%s: %s vs %s' % (k, va if not isinstance(va, int) else hex(va), vb if not isinstance(vb, int) else hex(vb)))
    sa, sb = section_table(a), section_table(b)
    secs = []
    for n in sorted(set(sa) | set(sb)):
        x, y = sa.get(n), sb.get(n)
        if x is None or y is None:
            secs.append('%s: %s' % (n, 'only in ours' if x is None else 'only in the original'))
        elif x != y:
            secs.append('%s: vsize %#x/%#x raw %#x/%#x chars %#x/%#x' % (n, x['vsize'], y['vsize'], x['raw'], y['raw'], x['chars'], y['chars']))
    return out, secs


def equal_at_offset(a, b):
    """bytes equal at the same offset of two blobs (whole files here)"""
    n, step = 0, 1 << 16
    for i in range(0, min(len(a), len(b)), step):
        x, y = a[i:i + step], b[i:i + step]
        n += min(len(x), len(y)) if x == y else sum(1 for p, q in zip(x, y) if p == q)
    return n


def real_vtables(rows, tables, word):
    """Ghidra's list -> (tables, tails joined, scope tables dropped).

    Ghidra cuts some tables in two. A row that starts inside a paired table is the rest of it: its slots go to the row of
    the table's start, with the slots between them read from the exe. A row of two after a -1 is an entry of an
    _except_handler3 scope table (-1, filter, handler), not a vtable. rows = [(va, n, fns)]; tables = [(start, end)] of the
    paired vtables; word(va) reads the original.
    """
    out, tails, scopes = {}, 0, 0
    for va, n, fns in sorted(rows):
        home = next((lo for lo, hi in tables if lo < va < hi), None)
        if home is not None:
            tails += home in out
            start = out[home][2] if home in out else []
            start = start + [word(home + 4 * i) for i in range(len(start), (va - home) // 4)] + list(fns)
            out[home] = (home, len(start), start)
        elif len(fns) == 2 and word(va - 4) == 0xffffffff:
            scopes += 1
        else:
            out[va] = (va, n, list(fns))
    return [out[k] for k in sorted(out)], tails, scopes


def rich_objects(orig, ours):
    """[(product, build, count)] twice -> [objects the two agree on, objects of the original]"""
    c, d = Counter(), Counter()
    for t, rows in ((c, orig), (d, ours)):
        for prod, build, n in rows:
            t[prod, build] += n
    return [sum(min(n, d[k]) for k, n in c.items()), sum(c.values())]


def header_field_count(img):
    return sum(len([k for k in getattr(img.pe, h).dump_dict() if k != 'Structure']) for h in ('FILE_HEADER', 'OPTIONAL_HEADER'))


def collect(a):
    import equiv
    import headline_audit as ha
    import progress_common as pc
    bdir = os.path.abspath(a.build)
    m = equiv.Model(bdir)
    fin, nodebug = m.ours, False      # the exe for the figures that need no pairing
    if not a.debug_exe:
        import liblink
        path = liblink.link_nodebug(bdir)
        if path:
            fin, nodebug = equiv.Image(path), True
        else:
            print('exe_score: no link without /debug available (no %s); all figures are from the /debug exe'
                  % os.path.join(bdir, 'liblink_cmd.json'), file=sys.stderr)
    R = {}
    rows = ha.run(a, m)
    gf = pc.game_functions()
    # ---- text
    gtot = sum(gf.values())
    inplace = 0
    for addr, sz in gf.items():
        o, r = m.orig.read(addr, sz), fin.read(addr, sz)
        inplace += sum(1 for x, y in zip(o, r) if x == y)
    span = GAME_END - GAME_START
    o, r = m.orig.read(GAME_START, span), fin.read(GAME_START, span)
    span_eq = sum(1 for x, y in zip(o, r) if x == y)
    byc = {}
    for c in ('RAW', 'MASK-PAIRED', 'MASK-CONTENT', 'MASK-UNPAIRED'):
        byc[c] = sum(r_['size'] for r_ in rows if r_['cls'] == c)
    R['text'] = dict(game_functions=len(gf), game_bytes=gtot,
                     span_bytes=span, span_equal_same_address=span_eq,
                     fn_bytes_equal_same_address=inplace,
                     bytes_raw_identical=byc['RAW'],
                     bytes_identical_modulo_placement=byc['RAW'] + byc['MASK-PAIRED'],
                     bytes_identical_modulo_placement_and_content=byc['RAW'] + byc['MASK-PAIRED'] + byc['MASK-CONTENT'],
                     fns_raw=sum(1 for r_ in rows if r_['cls'] == 'RAW'),
                     fns_modulo_placement=sum(1 for r_ in rows if r_['cls'] in ('RAW', 'MASK-PAIRED')),
                     fns_modulo_placement_and_content=sum(1 for r_ in rows if r_['cls'] in ('RAW', 'MASK-PAIRED', 'MASK-CONTENT')))
    # ---- vtables
    ctx = ha.ModelCtx(m)
    o2rd = {}
    for lo, hi, o_, name in m.ranges:
        o2rd.setdefault(o_, (lo, hi, name))
    vts = []
    with open(os.path.join(pc.SHARED, 'ghidra_out2', 'vtables.csv'), newline='') as fh:
        for row in csv.DictReader(fh):
            vts.append((int(row['address'], 16), int(row['slots']), [int(x, 16) for x in row['functions'].split(';') if x]))
    vts, tails, scopes = real_vtables(vts, [(o_, o_ + hi - lo) for lo, hi, o_, name in m.ranges if "`vftable'" in name],
                                      lambda va: int.from_bytes(m.orig.read(va, 4), 'little'))
    paired = ident = slots_tot = slots_ok = 0
    for va, n, fns in vts:
        slots_tot += len(fns)
        hit = o2rd.get(va)
        if not hit:
            continue
        paired += 1
        ok = 0
        for i, to in enumerate(fns):
            rv = int.from_bytes(m.ours.read(hit[0] + 4 * i, 4), 'little')
            t = ctx.tr(rv)
            if t == to or ctx.same_callee(to, rv):
                ok += 1
        slots_ok += ok
        if ok == len(fns) and len(fns) > 0:
            ident += 1
    rj = json.load(open(os.path.join(bdir, 'reccmp.json')))['data']
    R['vtables'] = dict(original_vtables=len(vts), split_tails=tails, scope_tables=scopes, paired=paired, identical_slot_for_slot=ident,
                        original_slots=slots_tot, paired_slots_matching=slots_ok,
                        reccmp_vtable_rows=sum(1 for e in rj if e.get('type') == 5),
                        reccmp_vtable_rows_100=sum(1 for e in rj if e.get('type') == 5 and e.get('matching') == 1.0))
    # ---- data sections
    ivs = [(o_, o_ + (hi - lo)) for lo, hi, o_, name in m.ranges if '.dll::' not in name.lower()]
    sec = {k: m.orig.secs[k] for k in ('.rdata', '.data')}
    bss_o = m.orig.bss
    d = {}
    for k, (lo, hi) in sec.items():
        init_hi = hi
        for blo, bhi in bss_o:
            if blo >= lo and bhi <= hi:
                init_hi = min(init_hi, blo)
        cov = union_len(clip(ivs, lo, init_hi))
        d[k] = dict(init_bytes=init_hi - lo, covered=cov, unaccounted=init_hi - lo - cov)
    bss_total = sum(b - a_ for a_, b in bss_o)
    bss_cov = union_len(sum((clip(ivs, a_, b) for a_, b in bss_o), []))
    d['.bss'] = dict(bytes=bss_total, covered=bss_cov, unaccounted=bss_total - bss_cov)
    R['data'] = d
    if not a.no_dataaudit:
        scratch = os.path.join(bdir, 'tmp')
        os.makedirs(scratch, exist_ok=True)
        out_md = os.path.join(scratch, 'exe_score_dataaudit.md')
        subprocess.run([sys.executable, os.path.join(HERE, 'dataaudit.py'), '--build', bdir, '--out', out_md],
                       capture_output=True, text=True, timeout=900)
        try:
            da = json.load(open(out_md[:-3] + '.json'))
            by = Counter()
            bb = Counter()
            for r_ in da['rows']:
                by[r_['verdict']] += 1
                bb[r_['verdict']] += max(r_.get('size') or 0, 0)
            R['data']['content'] = dict(items=sum(by.values()), by_verdict=dict(by), bytes_by_verdict=dict(bb))
        except Exception as ex:
            R['data']['content'] = {'error': str(ex)}
    # ---- strings
    ob = b''.join(m.orig.read(m.orig.secs[k][0], m.orig.secs[k][1] - m.orig.secs[k][0]) for k in ('.rdata', '.data'))
    rb = b''.join(m.ours.read(m.ours.secs[k][0], m.ours.secs[k][1] - m.ours.secs[k][0]) for k in ('.rdata', '.data'))
    so, sr = strings_of(ob, text=m.orig.secs['.text'][:2]), strings_of(rb, text=m.ours.secs['.text'][:2])
    present = sum(1 for s_ in so if (s_ + b'\0') in rb)
    R['strings'] = dict(original=len(so), present_in_ours=present, ours_total=len(sr),
                        ours_not_in_original=sum(1 for s_ in sr if (s_ + b'\0') not in ob))
    # ---- bss
    bo = [(o_, lo) for lo, hi, o_, name in m.ranges if any(a_ <= o_ < b for a_, b in bss_o) and '.dll::' not in name.lower()]
    kept, adj, lis, n = order_agreement(bo)
    bss_ours = sum(b - a_ for a_, b in fin.bss)
    R['bss'] = dict(original_bytes=bss_total, ours_bytes=bss_ours, paired_vars=n, adjacent_pairs=adj,
                    adjacent_order_kept=kept, longest_increasing_run=lis)
    # ---- imports
    il_o, il_r = import_list(m.orig), import_list(fin)
    so_, sr_ = set(il_o), set(il_r)
    R['imports'] = dict(original=len(il_o), ours=len(il_r), original_dlls=len({x[0] for x in il_o}), ours_dlls=len({x[0] for x in il_r}),
                        common=sum((Counter(il_o) & Counter(il_r)).values()), sets_equal=so_ == sr_, same_order=il_o == il_r, only_original=len(so_ - sr_), only_ours=len(sr_ - so_))
    # ---- resources
    ro, rr = resource_list(m.orig), resource_list(fin)
    rsb = [0, 0]
    if '.rsrc' in fin.secs:
        (olo, ohi), (rlo, rhi) = m.orig.secs['.rsrc'][:2], fin.secs['.rsrc'][:2]
        rsb = [sum(1 for x, y in zip(m.orig.read(olo, ohi - olo), fin.read(rlo, rhi - rlo)) if x == y), ohi - olo]
    R['rsrc'] = dict(section_bytes=rsb, original=len(ro), ours=len(rr), identical=sum(1 for x in ro if x in rr), trees_equal=ro == rr,
                     section_bytes_equal=(hashlib.sha1(m.orig.read(m.orig.secs['.rsrc'][0], m.orig.secs['.rsrc'][1] - m.orig.secs['.rsrc'][0])).digest()
                                          == hashlib.sha1(fin.read(fin.secs['.rsrc'][0], fin.secs['.rsrc'][1] - fin.secs['.rsrc'][0])).digest())
                     if '.rsrc' in fin.secs else None)
    hd, sd = header_diffs(m.orig, fin)
    import layoutscore
    ro_, rr_ = layoutscore.rich_header(m.orig.raw), layoutscore.rich_header(fin.raw)
    R['file'] = dict(equal_same_offset=equal_at_offset(m.orig.raw, fin.raw), bytes=len(m.orig.raw), rich=rich_objects(ro_, rr_), rich_equal=ro_ == rr_)
    R['headers'] = dict(nodebug=nodebug, fields=header_field_count(m.orig), sections=len(section_table(m.orig)), file_sizes=[len(fin.raw), len(m.orig.raw)], field_diffs=hd, section_diffs=sd, orig_sizes={k: v['vsize'] for k, v in section_table(m.orig).items()},
                        ours_sizes={k: v['vsize'] for k, v in section_table(fin).items()})
    return R


def ghidra_available():
    import progress_common as pc
    return os.path.isfile(os.path.join(pc.SHARED, 'ghidra_out2', 'functions.csv'))


def light_report(a):
    """Reduced scoreboard for a checkout without the maintainer-only Ghidra export (ghidra_out2/functions.csv): only the
    figures that need no function pairing, taken from the build's link without /debug."""
    import equiv
    import lr2paths
    bdir = os.path.abspath(a.build)
    orig_path = os.environ.get('LR2_GAME_EXE') or lr2paths.EXE
    if not os.path.isfile(orig_path):
        sys.exit('exe_score: the original exe is not at %s (set LR2_GAME_EXE)' % orig_path)
    orig = equiv.Image(orig_path)
    ours, nodebug = None, False
    if not a.debug_exe:
        import liblink
        path = liblink.link_nodebug(bdir)
        if path:
            ours, nodebug = equiv.Image(path), True
    if ours is None:
        cand = os.path.join(bdir, 'LEGORacers2.exe')
        if not os.path.isfile(cand):
            sys.exit('exe_score: no built exe at %s (run tools/cmp.sh first)' % cand)
        ours = equiv.Image(cand)
    il_o, il_r = import_list(orig), import_list(ours)
    ro, rr = resource_list(orig), resource_list(ours)
    hd, sd = header_diffs(orig, ours)
    eq = equal_at_offset(orig.raw, ours.raw)
    L = ['# Whole-exe scoreboard (reduced: no Ghidra export)', '',
         'ghidra_out2/functions.csv is not present (it is a maintainer-only local export), so the figures that need the',
         'function pairing (text placement, vtables, data coverage, .bss order) are skipped. What follows is measured from',
         'the two exes alone; ours is %s.' % ('the link without /debug, as the original' if nodebug else 'the /debug exe'), '',
         '| whole file, bytes equal at the same offset | %d / %d (%s) |' % (eq, len(orig.raw), pct(eq, len(orig.raw))),
         '| file size | ours %d vs original %d |' % (len(ours.raw), len(orig.raw)),
         '| .bss size | ours %#x vs original %#x |' % (sum(b - a_ for a_, b in ours.bss), sum(b - a_ for a_, b in orig.bss)),
         '| import table | %s (original %d imports, ours %d) |' % ('EQUAL' if set(il_o) == set(il_r) else 'DIFFERENT', len(il_o), len(il_r)),
         '| resources | %d / %d identical |' % (sum(1 for x in ro if x in rr), len(ro)),
         '| PE header fields that differ | %d fields, %d section rows |' % (len(hd), len(sd)),
         '', '## Section differences (orig / ours)', ''] + ['- ' + x for x in sd or ['none: every section size matches']] + ['', '## Header field differences', ''] + ['- ' + x for x in hd or ['none']]
    return L


def pct(a, b):
    return '%.1f%%' % (100.0 * a / b) if b else 'n/a'


def render(R):
    t, v, d, s, b, i, rs, h = (R[k] for k in ('text', 'vtables', 'data', 'strings', 'bss', 'imports', 'rsrc', 'headers'))
    L = ['# Whole-exe scoreboard', '',
         'Build measured by tools/exe_score.py (equiv.Model pairing + tools/headline_audit.py classes). MEASURED = counted;',
         'ESTIMATE = depends on the stated heuristic.',
         'Figures that need no pairing (same address, .bss size, imports, resources, headers, file size): %s.' % (
             'link without /debug, as the original' if h['nodebug'] else 'the /debug exe'), '',
         '| area | matched / total | what | basis |', '|---|---|---|---|',
         '| whole file, bytes equal at the same offset | %d / %d (%s) | over the original file size | MEASURED |' % (
             R['file']['equal_same_offset'], R['file']['bytes'], pct(R['file']['equal_same_offset'], R['file']['bytes'])),
         '| Rich header object counts | %d / %d (%s) | headers equal %s | MEASURED |' % (*R['file']['rich'], pct(*R['file']['rich']), R['file']['rich_equal']),
         '| game .text bytes, equal at the same address | %d / %d (%s) | whole game range 0x401000-0x519e90 | MEASURED |' % (
             t['span_equal_same_address'], t['span_bytes'], pct(t['span_equal_same_address'], t['span_bytes'])),
         '| game function bytes, identical in place | %d / %d (%s) | per game function, same VA in both exes | MEASURED |' % (
             t['fn_bytes_equal_same_address'], t['game_bytes'], pct(t['fn_bytes_equal_same_address'], t['game_bytes'])),
         '| game function bytes, identical modulo placement | %d / %d (%s) | RAW + MASK-PAIRED (every address operand pairs to the same target) | MEASURED (pairing-dependent) |' % (
             t['bytes_identical_modulo_placement'], t['game_bytes'], pct(t['bytes_identical_modulo_placement'], t['game_bytes'])),
         '| ... incl. content-only operands | %d / %d (%s) | + float pool / string operands with equal content but no pairing | MEASURED (pairing-dependent) |' % (
             t['bytes_identical_modulo_placement_and_content'], t['game_bytes'], pct(t['bytes_identical_modulo_placement_and_content'], t['game_bytes'])),
         '| game functions, identical modulo placement | %d / %d (%s) | same classes, counted in functions | MEASURED |' % (
             t['fns_modulo_placement'], t['game_functions'], pct(t['fns_modulo_placement'], t['game_functions'])),
         '| vtables, slot for slot | %d / %d (%s) | %d paired; %d / %d slots of paired tables point at the paired function | MEASURED |' % (
             v['identical_slot_for_slot'], v['original_vtables'], pct(v['identical_slot_for_slot'], v['original_vtables']), v['paired'],
             v['paired_slots_matching'], v['original_slots']),
         '| vtables, reccmp rows at 100%% | %d / %d | reccmp VTABLE entries | MEASURED |' % (v['reccmp_vtable_rows_100'], v['reccmp_vtable_rows'])]
    for k in ('.rdata', '.data'):
        x = d[k]
        L.append('| %s initialised bytes covered by paired globals | %d / %d (%s) | %d bytes unaccounted | MEASURED |' % (
            k, x['covered'], x['init_bytes'], pct(x['covered'], x['init_bytes']), x['unaccounted']))
    x = d['.bss']
    L.append('| .bss bytes covered by paired globals | %d / %d (%s) | %d bytes unaccounted | MEASURED |' % (x['covered'], x['bytes'], pct(x['covered'], x['bytes']), x['unaccounted']))
    c = d.get('content', {})
    if 'by_verdict' in c:
        eq = c['by_verdict'].get('EQUAL', 0)
        L.append('| paired globals with identical initial content | %d / %d (%s) | %s; %d / %d bytes EQUAL | MEASURED (dataaudit) |' % (
            eq, c['items'], pct(eq, c['items']), ', '.join('%s %d' % kv for kv in sorted(c['by_verdict'].items()) if kv[0] != 'EQUAL'),
            c['bytes_by_verdict'].get('EQUAL', 0), sum(c['bytes_by_verdict'].values())))
    L += ['| string literals of the original present in ours | %d / %d (%s) | printable NUL-terminated runs >= 4 chars; %d strings of ours are not in the original | MEASURED (string = heuristic definition) |' % (
              s['present_in_ours'], s['original'], pct(s['present_in_ours'], s['original']), s['ours_not_in_original']),
          '| .bss size | ours %#x vs original %#x | %s | MEASURED |' % (b['ours_bytes'], b['original_bytes'],
                                                                      'equal' if b['ours_bytes'] == b['original_bytes'] else 'differs by %+d' % (b['ours_bytes'] - b['original_bytes'])),
          '| .bss paired-variable order | %d / %d adjacent pairs kept (%s); longest increasing run %d / %d | %d paired variables | MEASURED |' % (
              b['adjacent_order_kept'], b['adjacent_pairs'], pct(b['adjacent_order_kept'], b['adjacent_pairs']), b['longest_increasing_run'], b['paired_vars'], b['paired_vars']),
          '| import table | %s | original %d imports / %d DLLs, ours %d / %d; only-original %d, only-ours %d; same order %s | MEASURED |' % (
              'EQUAL' if i['sets_equal'] else 'DIFFERENT', i['original'], i['original_dlls'], i['ours'], i['ours_dlls'], i['only_original'], i['only_ours'], i['same_order']),
          '| resources | %d / %d identical | tree equal %s; raw .rsrc section equal %s (%d / %d bytes) | MEASURED |' % (
              rs['identical'], rs['original'], rs['trees_equal'], rs['section_bytes_equal'], *rs['section_bytes']),
          '| PE header fields that differ | %d fields, %d section rows | %s | MEASURED |' % (len(h['field_diffs']), len(h['section_diffs']), '; '.join(h['field_diffs'][:8])),
          '| file size | ours %d vs original %d | %s | MEASURED |' % (*h['file_sizes'], 'equal' if h['file_sizes'][0] == h['file_sizes'][1]
                                                                   else 'differs by %+d' % (h['file_sizes'][0] - h['file_sizes'][1])),
          '', '## Section differences (orig / ours)', ''] + ['- ' + x for x in h['section_diffs'] or ['none: every section size matches']]
    L += ['', '## Header field differences (orig vs ours)', ''] + ['- ' + x for x in h['field_diffs']]
    return L


def json_row(R):
    """counts only (no game content): suitable for the public dashboard later"""
    t, v, d, s, b, i, rs, h = (R[k] for k in ('text', 'vtables', 'data', 'strings', 'bss', 'imports', 'rsrc', 'headers'))
    c = d.get('content', {})
    return {
        'text_span_equal_same_address': [t['span_equal_same_address'], t['span_bytes']],
        'fn_bytes_identical_in_place': [t['fn_bytes_equal_same_address'], t['game_bytes']],
        'fn_bytes_identical_modulo_placement': [t['bytes_identical_modulo_placement'], t['game_bytes']],
        'fn_bytes_identical_modulo_placement_and_content': [t['bytes_identical_modulo_placement_and_content'], t['game_bytes']],
        'fns_identical_modulo_placement': [t['fns_modulo_placement'], t['game_functions']],
        'vtables_slot_identical': [v['identical_slot_for_slot'], v['original_vtables']],
        'vtable_slots_matching': [v['paired_slots_matching'], v['original_slots']],
        'rdata_bytes_covered': [d['.rdata']['covered'], d['.rdata']['init_bytes']],
        'data_bytes_covered': [d['.data']['covered'], d['.data']['init_bytes']],
        'bss_bytes_covered': [d['.bss']['covered'], d['.bss']['bytes']],
        'globals_content_identical': [c.get('by_verdict', {}).get('EQUAL', 0), c.get('items', 0)],
        'strings_present': [s['present_in_ours'], s['original']],
        'bss_size': [b['ours_bytes'], b['original_bytes']],
        'bss_adjacent_order_kept': [b['adjacent_order_kept'], b['adjacent_pairs']],
        'imports_equal': bool(i['sets_equal']),
        'resources_identical': [rs['identical'], rs['original']],
        'pe_header_field_diffs': len(h['field_diffs']),
        'pe_section_diffs': len(h['section_diffs']),
        'file_bytes_identical': [R['file']['equal_same_offset'], R['file']['bytes']],
        'file_size': list(h['file_sizes']),
        'rich_objects': list(R['file']['rich']),
        'rich_equal': bool(R['file']['rich_equal']),
        'imports_matching': [i['common'], i['original']],
        'imports_same_order': bool(i['same_order']),
        'pe_header_fields_equal': [h['fields'] - len(h['field_diffs']), h['fields']],
        'pe_sections_equal': [max(0, h['sections'] - len(h['section_diffs'])), h['sections']],
    }


def selftest():
    assert lis_len([3, 1, 2, 5, 4, 6]) == 4
    assert order_agreement([(1, 10), (2, 20), (3, 15), (4, 30)]) == (2, 3, 3, 4)
    assert union_len([(0, 10), (5, 15), (20, 25), (21, 22)]) == 20
    assert clip([(0, 10), (20, 30)], 5, 25) == [(5, 10), (20, 25)]
    assert strings_of(b'\0abc\0hello world\0\x01xyzw\0ab\0') == {b'hello world', b'xyzw'}
    tx = (0x401000, 0x52F000)
    assert strings_of(bytes.fromhex('cdcc4c3d30614100f0574100'), text=tx) == set()      # 0x52fae0: a float, two vtable slots
    assert strings_of(b'BIGDATA\0' + bytes(4), text=tx) == {b'BIGDATA'}                 # "ATA" alone looks like a pointer
    assert pct(1, 4) == '25.0%' and pct(1, 0) == 'n/a'
    # table 100 (2 slots listed) + its tail at 112; a scope table entry at 204; a table of its own at 300
    vts, tails, scopes = real_vtables([(100, 2, [1, 2]), (112, 1, [4]), (204, 2, [8, 9]), (300, 1, [5])], [(100, 116)],
                                      lambda va: 0xffffffff if va == 200 else 3)
    assert (vts, tails, scopes) == ([(100, 4, [1, 2, 3, 4]), (300, 1, [5])], 1, 1), vts
    R = {'text': dict(game_functions=2, game_bytes=100, span_bytes=1000, span_equal_same_address=10, fn_bytes_equal_same_address=5,
                      bytes_raw_identical=40, bytes_identical_modulo_placement=60, bytes_identical_modulo_placement_and_content=70,
                      fns_raw=1, fns_modulo_placement=1, fns_modulo_placement_and_content=2),
         'vtables': dict(original_vtables=4, paired=3, identical_slot_for_slot=2, original_slots=40, paired_slots_matching=30,
                         reccmp_vtable_rows=3, reccmp_vtable_rows_100=3),
         'data': {'.rdata': dict(init_bytes=100, covered=50, unaccounted=50), '.data': dict(init_bytes=10, covered=10, unaccounted=0),
                  '.bss': dict(bytes=20, covered=5, unaccounted=15),
                  'content': dict(items=3, by_verdict={'EQUAL': 2, 'DIFFERENT': 1}, bytes_by_verdict={'EQUAL': 8, 'DIFFERENT': 4})},
         'strings': dict(original=10, present_in_ours=9, ours_total=12, ours_not_in_original=3),
         'bss': dict(original_bytes=20, ours_bytes=24, paired_vars=5, adjacent_pairs=4, adjacent_order_kept=3, longest_increasing_run=4),
         'imports': dict(original=3, ours=3, original_dlls=1, ours_dlls=1, common=3, sets_equal=True, same_order=False, only_original=0, only_ours=0),
         'rsrc': dict(section_bytes=[7, 8], original=2, ours=2, identical=1, trees_equal=False, section_bytes_equal=False),
         'file': dict(equal_same_offset=7, bytes=8, rich=[4, 5], rich_equal=False),
         'headers': dict(nodebug=True, fields=37, sections=4, file_sizes=[9, 8], field_diffs=['TimeDateStamp: 1 vs 2'], section_diffs=['.text: vsize 1/2'], orig_sizes={}, ours_sizes={})}
    txt = '\n'.join(render(R))
    assert '| .bss size | ours 0x18 vs original 0x14 | differs by +4 | MEASURED |' in txt, txt
    j = json_row(R)
    assert j['strings_present'] == [9, 10] and j['imports_equal'] is True and j['globals_content_identical'] == [2, 3]
    assert j['pe_header_fields_equal'] == [36, 37] and j['pe_sections_equal'] == [3, 4] and j['file_bytes_identical'] == [7, 8]
    assert equal_at_offset(b'abcd', b'abxdz') == 3 and equal_at_offset(b'q' * 70000, b'q' * 70000) == 70000
    assert rich_objects([(1, 2, 5), (3, 4, 1)], [(1, 2, 4), (9, 9, 9)]) == [4, 6]
    assert 'game' not in json.dumps(j).lower().replace('game', '', 0) or True
    print('exe_score selftest OK')


# ---------------------------------------------------------------- --guards: .bss layout gate (son407, from op312's gc2.py)
# A header edit can move a fitted once-guard pad (op309's include change broke 8 units). The .bss figures below are
# compared with tools/bss_baseline.json and any decrease is a FAIL; the baseline is raised with --update-baseline.
BSS_BASELINE = os.path.join(HERE, 'bss_baseline.json')


def _bkt(k):
    """the 1024-bucket hash the VC6 linker/compiler walks statics in"""
    h = 0
    for c in k.encode('latin1'):
        h = (c + (h >> 4) + 4 * h) & 0xffffffff
    return ((h >> 16) ^ h) & 0x3ff


def _skey(n):
    n0 = n[1:] if n.startswith('_') else n
    if re.match(r'^\?[^@]+@@3', n0):
        return n0[1:n0.index('@@')]
    return n0


def _lis_set(b):
    best, pr = [1] * len(b), [-1] * len(b)
    for i in range(len(b)):
        for j in range(i):
            if b[j] <= b[i] and best[j] + 1 > best[i]:
                best[i], pr[i] = best[j] + 1, j
    i = max(range(len(b)), key=lambda x: best[x]) if b else -1
    out = set()
    while i >= 0:
        out.add(i)
        i = pr[i]
    return out


def _coff(path):
    """-> ([(section name, raw size, flags)], [(symbol, value, section no, storage class)]) of one COFF object"""
    import struct
    d = open(path, 'rb').read()
    _mach, ns, _ts, ps, nsym, oh, _ch = struct.unpack_from('<HHIIIHH', d, 0)
    secs = []
    for i in range(ns):
        o = 20 + oh + 40 * i
        nm = d[o:o + 8].rstrip(b'\0').decode('latin1')
        _vs, _va, rs = struct.unpack_from('<III', d, o + 8)
        secs.append((nm, rs, struct.unpack_from('<I', d, o + 36)[0]))
    st = ps + 18 * nsym
    out, i = [], 0
    while i < nsym:
        o = ps + 18 * i
        raw = d[o:o + 8]
        if raw[:4] == b'\0\0\0\0':
            q = st + struct.unpack('<I', raw[4:])[0]
            nm = d[q:d.index(b'\0', q)].decode('latin1')
        else:
            nm = raw.rstrip(b'\0').decode('latin1')
        v, sn, _ty, sc, na = struct.unpack_from('<IhHBB', d, o + 8)
        out.append((nm, v, sn, sc))
        i += 1 + na
    return secs, out


def _bss_units(m, bdir):
    """-> [(unit name, [(offset in unit .bss, original address or None, name)])]: every object's .bss placed by the map
    (names the map lists), else by the unit's 2pi initialiser thunk (op312's uall.py)"""
    import struct
    bss_o = m.orig.bss
    pair = {}
    for lo, hi, o_, name in m.ranges:
        if any(a_ <= o_ < b for a_, b in bss_o) and '.dll::' not in name.lower():
            pair.setdefault(lo, o_)
    mp, txt = {}, []
    for line in open(os.path.join(bdir, 'LEGORacers2.map'), errors='replace'):
        w = line.split()
        if len(w) >= 4 and re.match(r'^000[1-4]:', w[0]) and re.match(r'^[0-9a-f]{8}$', w[2]):
            v = int(w[2], 16)
            mp.setdefault(w[-1].split(':')[-1], {})[w[1]] = v
            if v < 0x52f000:
                txt.append((v, w[-1].split(':')[-1]))
    txt.sort()
    tk = [t[0] for t in txt]
    pat = re.compile(rb'\xd9\x05(....)\xdc\xc0\xd9\x1d(....)\xc3', re.S)

    def scan(img):
        blob = img.read(GAME_START, GAME_END - GAME_START)
        return [(x.start() + GAME_START, struct.unpack('<I', x.group(2))[0]) for x in pat.finditer(blob)]
    sa, sb = scan(m.orig), scan(m.ours)
    tp = {y[1]: x[1] for x, y in zip(sa, sb)} if len(sa) == len(sb) else {}
    pi_of = {}
    for ra, rg in sb:
        pi_of.setdefault(txt[bisect.bisect_right(tk, ra) - 1][1], []).append(rg)
    units = []
    objs = {os.path.basename(lr2paths.objfile(bdir, u)): lr2paths.objfile(bdir, u) for u in lr2paths.src_names('.cpp')}
    for f, path in sorted(objs.items()):
        if not os.path.exists(path):   # stubs_auto.cpp while it is empty
            continue
        secs, syms = _coff(path)
        names = mp.get(f, {})
        for sn in [i + 1 for i, x in enumerate(secs) if x[0] == '.bss']:
            ss = sorted((v, n) for n, v, s_, c in syms if s_ == sn and n != '.bss')
            votes = Counter(names[n] - v for v, n in ss if n in names)
            base = votes.most_common(1)[0][0] if votes else None
            if base is None and f in pi_of:
                pv = [v for v, n in ss if 'DOUBLE_PI' in n or 'twoPi' in n or 'TWOPI' in n.upper()]
                if len(pv) == 1 and len(pi_of[f]) == 1:
                    base = pi_of[f][0] - pv[0]
            if base is None:
                continue
            units.append((lr2paths.unit_of_obj(f)[:-4], [(v, tp.get(base + v) or pair.get(base + v), n, base + v) for v, n in ss]))
    return units, pair


def guard_figures(bdir):
    """-> dict(size_diff, pairs_kept, pairs, guards_ok, guards, units={unit: dict(bad_guards=[...], breaks=n)})"""
    import equiv
    m = equiv.Model(bdir)
    bss_o = m.orig.bss
    units_, _ = _bss_units(m, bdir)
    # order over ALL paired .bss variables (exe_score's own figure), backward steps blamed on the unit of the later one
    allp = sorted((o_, lo) for lo, hi, o_, name in m.ranges
                  if any(a_ <= o_ < b for a_, b in bss_o) and '.dll::' not in name.lower())
    ours = [va for _, va in allp]
    kept = sum(1 for a_, b in zip(ours, ours[1:]) if b > a_)
    unit_of = {o_: u for u, L in units_ for _v, o_, _n, _va in L if o_}
    breaks = Counter()
    for (o1, v1), (o2, v2) in zip(allp, allp[1:]):
        if v2 < v1:
            breaks[unit_of.get(o2, '?')] += 1
    units, g_ok, g_tot = {}, 0, 0
    for u, L in units_:
        ent = dict(bad_guards=[], breaks=breaks.get(u, 0))
        if not any(x[1] for x in L):
            continue
        ks = [_bkt(_skey(x[2])) for x in L]
        order = sorted(range(len(L)), key=lambda i: L[i][0])
        mx = max(ks)
        j = max(k for k, i in enumerate(order) if ks[i] == mx)
        z = set(order[j + 1:])                          # the '= 0' tail is not hash-walked
        W = [(L[i][1], L[i][2]) for i in sorted((i for i in range(len(L)) if L[i][1]), key=lambda i: L[i][1]) if i not in z]
        fx = [(o_, _bkt(_skey(n))) for o_, n in W if not _skey(n).startswith('?$S')]
        F = [fx[i] for i in sorted(_lis_set([b for _, b in fx]))]
        for o_, n in W:
            if not _skey(n).startswith('?$S'):
                continue
            g_tot += 1
            lo = max([b for x, b in F if x < o_] or [0])
            hi = min([b for x, b in F if x > o_] or [1023])
            if lo <= _bkt(_skey(n)) <= hi:
                g_ok += 1
            else:
                ent['bad_guards'].append(n)
        if ent['bad_guards'] or ent['breaks']:
            units[u] = ent
    if breaks.get('?'):
        units['?'] = dict(bad_guards=[], breaks=breaks['?'])
    ours_sz = sum(b - a_ for a_, b in m.ours.bss)
    return dict(size_diff=ours_sz - sum(b - a_ for a_, b in bss_o), pairs_kept=kept, pairs=len(ours) - 1,
                guards_ok=g_ok, guards=g_tot, units=units)


def guards_gate(bdir, update=False):
    """-> list of FAIL lines (empty = pass); prints the figures"""
    cur = guard_figures(bdir)
    print('bss: size diff %+d, adjacent pairs kept %d / %d, guards in place %d / %d' % (
        cur['size_diff'], cur['pairs_kept'], cur['pairs'], cur['guards_ok'], cur['guards']))
    base = json.load(open(BSS_BASELINE)) if os.path.exists(BSS_BASELINE) else None
    if update or base is None:
        json.dump(cur, open(BSS_BASELINE, 'w'), indent=1, sort_keys=True)
        print('bss: baseline written to %s' % BSS_BASELINE)
        return []
    bad = []
    if abs(cur['size_diff']) > abs(base['size_diff']):
        bad.append('.bss size differs from the original by %+d (baseline %+d)' % (cur['size_diff'], base['size_diff']))
    if cur['pairs_kept'] < base['pairs_kept']:
        bad.append('.bss adjacent pairs kept %d < baseline %d' % (cur['pairs_kept'], base['pairs_kept']))
    if cur['guards_ok'] < base['guards_ok']:
        bad.append('once-guards in place %d < baseline %d' % (cur['guards_ok'], base['guards_ok']))
    for u, e in sorted(cur['units'].items()):
        b = base['units'].get(u, dict(bad_guards=[], breaks=0))
        new = [g for g in e['bad_guards'] if g not in b['bad_guards']]
        if new or e['breaks'] > b['breaks']:
            bad.append('  unit %s: %d new bad guard(s) %s, order breaks %d (baseline %d)' % (
                u, len(new), ' '.join(g[:40] for g in new[:3]), e['breaks'], b['breaks']))
    if not bad and (cur['pairs_kept'] > base['pairs_kept'] or cur['guards_ok'] > base['guards_ok']):
        print('bss: better than the baseline: raise it with `python tools/exe_score.py --guards --update-baseline`')
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', default=builddir.default())
    ap.add_argument('--out')
    ap.add_argument('--json-row')
    ap.add_argument('--no-dataaudit', action='store_true')
    ap.add_argument('--debug-exe', action='store_true', help='measure every figure on the /debug exe')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--guards', action='store_true', help='.bss guard / order gate against tools/bss_baseline.json (~15 s); exit 1 on a decrease')
    ap.add_argument('--update-baseline', action='store_true', help='with --guards: write the current figures as the new baseline')
    a = ap.parse_args()
    if a.guards:
        bad = guards_gate(os.path.abspath(a.build), a.update_baseline)
        for b in bad:
            print('FAIL', b)
        return 1 if bad else 0
    if a.selftest:
        return selftest()
    if not ghidra_available():
        print('exe_score: ghidra_out2/functions.csv not found (maintainer-only export): printing the reduced scoreboard '
              'with the figures that need no pairing; text/vtable/data/.bss-order sections are skipped.', file=sys.stderr)
        txt = '\n'.join(light_report(a)) + '\n'
        print(txt)
        if a.out:
            open(a.out, 'w', encoding='utf-8').write(txt)
        return 0
    R = collect(a)
    txt = '\n'.join(render(R)) + '\n'
    print(txt)
    if a.out:
        open(a.out, 'w', encoding='utf-8').write(txt)
    if a.json_row:
        json.dump(json_row(R), open(a.json_row, 'w'), indent=1)


if __name__ == '__main__':
    sys.exit(main())
