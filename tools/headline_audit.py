#!/usr/bin/env python
"""headline_audit: recount "game functions byte-identical" WITHOUT reccmp's scoring (tools11, item 1).

The headline (tools/counts.py) is reccmp's per-function similarity == 1.0 over the game-function set of
tools/progress_common.py (Ghidra rows 0x401000-0x519e90, no thunks, not library) plus the paired atexit thunks.
This tool takes the same set and re-judges every function from the BYTES of the original exe and of our exe.
reccmp / equiv.Model is used only for WHERE (orig address -> our address and size, and the symbol pairing used to
translate an absolute operand of ours into the original's address); the verdict is ours.

Classes (per function, original bytes vs our bytes):
  RAW             same length, identical bytes
  MASK-PAIRED     identical after masking absolute addresses / rel32 targets whose ours-target translates (through the
                  pairing) to exactly the original's target (same symbol, same offset); also intra-function jump-table
                  words and rel32 targets inside the function (compared as offsets from the function start)
  MASK-CONTENT    like MASK-PAIRED, but at least one masked operand has no pairing on our side while the initialised
                  bytes it points at (float pool constant, string literal) equal the original's (what reccmp compares
                  for FLOAT / string entities). Not a pointing error, but nothing pairs the two objects
  MASK-UNPAIRED   identical after masking, but at least one masked operand does NOT pair to the same target: the blind
                  spot (scored 100 although the operand points at other data / another function, or at something the
                  pairing knows nothing about). Sub-kinds on each field: unpaired (ours address has no pairing),
                  elsewhere (ours address pairs to a different original address), offset (same symbol, other offset)
  DIFFERENT       the instruction streams differ (length, opcode, register, immediate, ...)
  NO-PAIR         no counterpart in our exe (reccmp: nosource)

usage (worktree root, after tools/cmp.sh):
  python tools/headline_audit.py [--build build] [--out notes/headline_audit.md] [--json OUT.json] [--max-list N]
  python tools/headline_audit.py --selftest

Limits (also printed): the verdict is only as good as the pairing it translates operands with (the same reccmp pairing,
plus staticpairs): a wrong pairing that is consistent on both sides is invisible; operands that are address-like
constants (value inside the image) are treated as addresses; code is decoded linearly (jump tables and data inside a
function are cut at the first in-function table reference); function size is orig size from Ghidra on one side and
reccmp's recompiled size on ours; calls to import thunks / link-folded bodies are matched by name / fold table;
identical code is NOT proof of identical behaviour when the same address means different data (that is exactly what
MASK-UNPAIRED lists), and nothing here proves the PAIRED targets themselves are right (see tools/exe_score.py).
"""
import argparse
import bisect
import json
import os
import re
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import builddir  # noqa: E402

from capstone import x86 as cx  # noqa: E402

CALLISH = ('call', 'jmp', 'jcc')


# ---------------------------------------------------------------- pure comparison (selftest-able)
def u32(v):
    return v & 0xFFFFFFFF


class Ctx:
    """what cmp_fn needs from the world; equiv.Model supplies it (ModelCtx), the selftest fakes it"""
    def oread(self, a, n): raise NotImplementedError
    def rread(self, a, n): raise NotImplementedError
    def decode(self, side, code, base): raise NotImplementedError      # -> [equiv.Ins]
    def oimg(self, v): raise NotImplementedError                       # v inside the original image
    def rimg(self, v): raise NotImplementedError                       # v inside our image
    def tr(self, v): raise NotImplementedError                         # our absolute value -> original value / None
    def same_callee(self, ov, rv): return False                        # fold / import-thunk equivalence
    def content_equal(self, ov, rv, width, is_imm): return False       # initialised bytes at both targets equal


PAD = re.compile(r'^(nop|int3|lea (\w+), \[\2( \+ 0)?\]|mov (\w+), \4|xchg ax, ax)$')


def is_padding(ctx, base, tail):
    if not tail:
        return True
    ins = ctx.decode('ours', tail, base)
    return bool(ins) and sum(i.size for i in ins) == len(tail) and all(PAD.match(i.text) for i in ins)


def cand(v):
    return 0x400000 <= v < 0x1000000


def op_fields(ins):
    """address-candidate dword fields of a non-branch instruction, operand order: (value, byte offset, width, is_imm)"""
    out = []
    for o in ins.ops:
        if o.type == cx.X86_OP_MEM and ins.disp_size == 4 and not any(f[3] is False for f in out):
            out.append((u32(o.mem.disp), ins.disp_offset, max(o.size, 1), False))
        elif o.type == cx.X86_OP_IMM and ins.imm_size == 4:
            out.append((u32(o.imm), ins.imm_offset, 4, True))
    return out


def table_start(ins, lo, n):
    """first address inside [lo, lo+n) that code reads through a memory operand: a jump / byte table that sits in the
    function body (the decoder must not run into it)"""
    ts = lo + n
    for i in ins:
        if i.kind in CALLISH:
            continue
        for v, _off, _w, is_imm in op_fields(i):
            if not is_imm and lo < v < ts:
                ts = v
    return ts


def cut(ins, ts):
    return [i for i in ins if i.addr < ts]


def field_kind(ctx, ov, rv, width=4, is_imm=False):
    """('ok'|'content'|'unpaired'|'elsewhere'|'offset'|'bad', note) for one absolute operand pair"""
    if not (ctx.oimg(ov) and ctx.rimg(rv)):
        return 'bad', 'not both image addresses (%#x vs %#x)' % (ov, rv)
    t = ctx.tr(rv)
    if t == ov or ctx.same_callee(ov, rv):
        return 'ok', ''
    if t is None:
        if ctx.content_equal(ov, rv, width, is_imm):
            return 'content', 'ours %#x unpaired, but the bytes there equal the original %#x' % (rv, ov)
        return 'unpaired', 'ours %#x has no pairing (orig %#x)' % (rv, ov)
    if abs(t - ov) < 0x100:
        return 'offset', 'ours %#x pairs to orig %#x, original reads %#x' % (rv, t, ov)
    return 'elsewhere', 'ours %#x pairs to orig %#x, original reads %#x' % (rv, t, ov)


def cmp_fn(ctx, oa, osz, ra, rsz):
    """-> (class, detail dict). See the module docstring. RAW functions are still walked: their operands must pair
    (detail 'unpaired' lists the ones that do not: identical bytes that name other things in the two images)."""
    if osz > rsz and is_padding(ctx, oa + rsz, ctx.oread(oa + rsz, osz - rsz)):
        osz = rsz                                # the original's recorded extent runs on into alignment padding
    ob0, rb0 = ctx.oread(oa, osz), ctx.rread(ra, min(rsz, osz))
    cls, d = _judge(ctx, oa, osz, ra, rsz)
    if ob0 == rb0 and len(ctx.rread(ra, rsz)) == rsz:
        if rsz == osz or is_padding(ctx, ra + osz, ctx.rread(ra + osz, rsz - osz)):
            fl = d.get('fields', []) if cls in ('MASK-UNPAIRED', 'MASK-CONTENT') else []
            return 'RAW', ({'fields': fl} if fl else {})
    return cls, d


def _judge(ctx, oa, osz, ra, rsz):
    ob, rb = ctx.oread(oa, osz), ctx.rread(ra, rsz)
    ext = ''
    if rsz > osz:
        if is_padding(ctx, ra + osz, rb[osz:]):
            rb, rsz = rb[:osz], osz                  # alignment padding after our function
        else:
            osz, ob, ext = rsz, ctx.oread(oa, rsz), 'extended'   # our extent is longer (jump table the Ghidra size omits)
    oi, ri = ctx.decode('orig', ob, oa), ctx.decode('ours', rb, ra)
    ots, rts = table_start(oi, oa, osz), table_start(ri, ra, rsz)
    oc, rc = cut(oi, ots), cut(ri, rts)
    if (ots - oa) != (rts - ra) or len(oc) != len(rc):
        k = min(len(oc), len(rc))
        j = next((x for x in range(k) if oc[x].raw != rc[x].raw and oc[x].shape() != rc[x].shape()), k)
        return 'DIFFERENT', {'why': 'code extent / instruction count (orig %d ins %#x bytes, ours %d ins %#x bytes)' % (
            len(oc), ots - oa, len(rc), rts - ra), 'first': _pairtxt(oc, rc, j)}
    bad = []
    masked = 0
    for x, (o, r) in enumerate(zip(oc, rc)):
        if o.raw == r.raw and not (o.kind in CALLISH or any(cand(f[0]) for f in op_fields(o))):
            continue
        if o.size != r.size or o.mn != r.mn:
            return 'DIFFERENT', {'why': 'instruction', 'first': _pairtxt(oc, rc, x)}
        mb, rbm = bytearray(o.raw), bytearray(r.raw)
        fields = []        # (offset, size, ov, rv, width, is_imm)
        if o.kind in CALLISH and o.target is not None and r.target is not None:
            if o.imm_size != r.imm_size or not o.imm_size:
                return 'DIFFERENT', {'why': 'branch encoding', 'first': _pairtxt(oc, rc, x)}
            if oa <= o.target < oa + osz and ra <= r.target < ra + rsz:
                if o.target - oa != r.target - ra:
                    return 'DIFFERENT', {'why': 'in-function branch target', 'first': _pairtxt(oc, rc, x)}
                fields.append((o.imm_offset, o.imm_size, None, None, 0, False))
            else:
                fields.append((o.imm_offset, o.imm_size, o.target, r.target, 0, False))
        else:
            of, rf = op_fields(o), op_fields(r)
            if len(of) != len(rf):
                return 'DIFFERENT', {'why': 'operand shape', 'first': _pairtxt(oc, rc, x)}
            for (ov, oo, ow, oim), (rv, ro, _rw, rim) in zip(of, rf):
                if oo != ro or oim != rim:
                    return 'DIFFERENT', {'why': 'operand kind', 'first': _pairtxt(oc, rc, x)}
                if not (cand(ov) and cand(rv)):
                    continue                     # a plain constant / offset: must be byte-equal (checked below)
                if ov == rv and (oim or not ctx.oimg(ov)):
                    continue                     # an equal immediate is a constant, not a relocated address
                if oa <= ov < oa + osz and ra <= rv < ra + rsz:
                    if ov - oa != rv - ra:
                        return 'DIFFERENT', {'why': 'in-function table / label reference', 'first': _pairtxt(oc, rc, x)}
                    fields.append((oo, 4, None, None, 0, False))
                    continue
                fields.append((oo, 4, ov, rv, ow, oim))
        for off, sz, ov, rv, width, is_imm in fields:
            for t in range(off, off + sz):
                mb[t] = 0
                rbm[t] = 0
            masked += 1
            if ov is None:
                continue
            fk, note = field_kind(ctx, ov, rv, width, is_imm)
            if fk == 'bad':
                return 'DIFFERENT', {'why': 'immediate / displacement differs: ' + note, 'first': _pairtxt(oc, rc, x)}
            if fk != 'ok':
                bad.append({'at': '%#x' % o.addr, 'kind': fk, 'note': note, 'orig': o.text, 'ours': r.text})
        if bytes(mb) != bytes(rbm):
            return 'DIFFERENT', {'why': 'instruction (outside the masked field)', 'first': _pairtxt(oc, rc, x)}
    # table / data tail: bytes raw, or dwords that are in-function addresses with the same offset, or paired targets
    ot, rt = ob[ots - oa:], rb[rts - ra:]
    if len(ot) != len(rt):
        return 'DIFFERENT', {'why': 'table tail length %d vs %d' % (len(ot), len(rt)), 'first': ''}
    k = 0
    while k < len(ot):
        if ot[k:k + 4] == rt[k:k + 4]:
            k += 4 if k + 4 <= len(ot) else 1
            continue
        if k + 4 <= len(ot):
            ov = int.from_bytes(ot[k:k + 4], 'little')
            rv = int.from_bytes(rt[k:k + 4], 'little')
            ino, inr = oa <= ov < oa + osz, ra <= rv < ra + rsz
            if ino and inr and ov - oa == rv - ra:
                masked += 1
                k += 4
                continue
            if not ino and not inr and cand(ov) and cand(rv):
                fk, note = field_kind(ctx, ov, rv)
                if fk != 'bad':
                    if fk != 'ok':
                        bad.append({'at': 'table+%#x' % (ots - oa + k), 'kind': fk, 'note': note, 'orig': 'dword', 'ours': 'dword'})
                    masked += 1
                    k += 4
                    continue
        return 'DIFFERENT', {'why': 'table / data tail differs at +%#x' % (ots - oa + k), 'first': ''}
    hard = [f for f in bad if f['kind'] != 'content']
    if hard:
        return 'MASK-UNPAIRED', {'fields': bad, 'masked': masked}
    if bad:
        return 'MASK-CONTENT', {'fields': bad, 'masked': masked}
    return 'MASK-PAIRED', {'masked': masked}


def _pairtxt(oc, rc, j):
    o = oc[j].text if j < len(oc) else '(end)'
    r = rc[j].text if j < len(rc) else '(end)'
    oa = '%#x' % oc[j].addr if j < len(oc) else '-'
    ra = '%#x' % rc[j].addr if j < len(rc) else '-'
    return 'orig %s %s | ours %s %s' % (oa, o, ra, r)


CLASS_ORDER = ('RAW', 'MASK-PAIRED', 'MASK-CONTENT', 'MASK-UNPAIRED', 'DIFFERENT')


def cmp_parts(ctx, addr, size, ra, rsz, inner):
    """cmp_fn for a Ghidra extent that runs on over further functions (0x4f4a40 jumps to the next one, 0x4f4a60, and
    Ghidra merged them). inner: [(orig start, our start, our size)] of the paired functions that start inside the extent.
    Each part is judged against its own counterpart; the row gets the worst class and all the fields."""
    if not inner:
        return cmp_fn(ctx, addr, size, ra, rsz)
    parts = [(addr, ra, rsz)] + sorted(inner)
    ends = [p[0] for p in parts[1:]] + [addr + size]
    res = [cmp_fn(ctx, o, end - o, r, n) if n > 0 else ('DIFFERENT', {'why': 'our function %#x has no size' % r, 'first': ''})
           for (o, r, n), end in zip(parts, ends)]
    cls, d = max(res, key=lambda x: CLASS_ORDER.index(x[0]))
    d = dict(d, parts=len(parts))
    fields = [f for _c, x in res for f in x.get('fields', [])]
    if fields:
        d['fields'] = fields
    return cls, d


# ---------------------------------------------------------------- the real world
class ModelCtx(Ctx):
    def __init__(self, m):
        import equiv
        self.m, self.eq = m, equiv
        self.lab = {r: o for o, (r, _sz) in m.label_pairs.items()}      # staticpairs thunks (labels)

    def oread(self, a, n): return self.m.orig.read(a, n)
    def rread(self, a, n): return self.m.ours.read(a, n)

    def decode(self, side, code, base):
        eq = self.eq
        out, off = [], 0
        while off < len(code):
            got = False
            for ci in eq._CS.disasm(bytes(code[off:off + 16]), base + off, 1):
                out.append(eq.Ins(ci))
                off += ci.size
                got = True
            if not got:
                break
        return out

    def oimg(self, v): return self.m.orig.base <= v < self.m.orig.base + self.m.orig.size
    def rimg(self, v): return self.m.ours.base <= v < self.m.ours.base + self.m.ours.size
    def tr(self, v):
        t = self.m.tr(v)
        return t if t is not None else self.lab.get(v)

    def _init(self, img, a, n):
        return any(va <= a and a + n <= va + len(b) for va, b in img.chunks)

    def content_equal(self, ov, rv, width, is_imm):
        """unpaired targets that hold equal INITIALISED bytes (float pool constants, string literals): the content
        reccmp compares for FLOAT / string entities. bss and code targets never qualify."""
        m = self.m
        if m.orig.in_text(ov) or m.ours.in_text(rv):
            return False
        if is_imm:
            ob, rb = m.orig.read(ov, 160), m.ours.read(rv, 160)
            oz, rz = ob.find(b'\0'), rb.find(b'\0')
            if oz >= 3 and ob[:oz] == rb[:rz] and all(32 <= c < 127 or c in (9, 10, 13) for c in ob[:oz]) \
                    and self._init(m.orig, ov, oz + 1) and self._init(m.ours, rv, oz + 1):
                return True
        w = max(1, min(width, 16))
        if not (self._init(m.orig, ov, w) and self._init(m.ours, rv, w)):
            return False
        ob, rb = m.orig.read(ov, w), m.ours.read(rv, w)
        return ob == rb

    def same_callee(self, ov, rv):
        m = self.m
        if m.fold.get(ov, ov) == m.fold.get(m.r2o.get(rv, -1), -2):
            return True
        a, b = m.import_thunk('orig', ov), m.import_thunk('ours', rv)
        return bool(a) and a == b


# ---------------------------------------------------------------- main
def reccmp_class(a, e):
    if e is None:
        return 'nosource'
    mt = e.get('matching')
    if e.get('effective'):
        return '100*'
    if isinstance(mt, (int, float)) and mt >= 1.0:
        return '100'
    return 'below'


def run(a, m=None):
    """rows for every game function; m = an equiv.Model to reuse (tools/exe_score.py), else built here"""
    import progress_common as pc
    import equiv
    bdir = os.path.abspath(a.build)
    rj = os.path.join(bdir, 'reccmp.json')
    data = json.load(open(rj))['data']
    ent = {int(e['address'], 16): e for e in data if e.get('type') == 1 and not e.get('stub')
           and isinstance(e.get('matching'), (int, float))}
    gf = pc.game_functions()
    scores = pc.load_scores(rj)
    thunks = pc.thunk_exact(os.path.join(bdir, 'staticpairs_thunks.txt'))
    for t in thunks:
        scores.setdefault(t, 1.0)
    verd, _ = pc.equiv_verdicts()
    st = pc.classify(gf, scores, verd)
    m = m or equiv.Model(bdir)
    ctx = ModelCtx(m)
    rows = []
    starts = sorted(o for o in m.o2r if o not in gf)       # paired functions Ghidra has no row for
    for addr, size in sorted(gf.items()):
        e = ent.get(addr)
        rc = reccmp_class(addr, e)
        if addr in thunks and e is None:
            rc = '100'                     # paired atexit thunk, counted by the headline
        counted = st[addr] == 'identical'  # the headline's own membership
        ra = m.o2r.get(addr)
        row = {'addr': addr, 'size': size, 'reccmp': rc, 'headline': counted}
        lab = m.label_pairs.get(addr) if ra is None else None
        if ra is None and lab is not None:
            ra = lab[0]                    # staticpairs atexit thunk: paired as a label, size from the label
        if ra is None:
            row['cls'] = 'NO-PAIR'
        else:
            rsz = (m.rsize.get(ra) or 0) if lab is None else lab[1]
            row['thunk'] = lab is not None
            row['ours'] = ra
            row['ours_size'] = rsz
            if rsz <= 0:
                row['cls'], row['detail'] = 'DIFFERENT', {'why': 'our function has no size', 'first': ''}
            else:
                inner = [(o, m.o2r[o], m.rsize.get(m.o2r[o]) or 0)
                         for o in starts[bisect.bisect_right(starts, addr):bisect.bisect_left(starts, addr + size)]]
                row['cls'], row['detail'] = cmp_parts(ctx, addr, size, ra, rsz, inner)
        rows.append(row)
    return rows


def table(rows):
    cls = ['RAW', 'MASK-PAIRED', 'MASK-CONTENT', 'MASK-UNPAIRED', 'DIFFERENT', 'NO-PAIR']
    rcs = ['100', '100*', 'below', 'nosource']
    cnt = Counter((r['reccmp'], r['cls']) for r in rows)
    L = ['| reccmp \\ audit | ' + ' | '.join(cls) + ' | total |', '|---|' + '---:|' * (len(cls) + 1)]
    for rc in rcs:
        L.append('| %s | %s | %d |' % (rc, ' | '.join(str(cnt[(rc, c)]) for c in cls), sum(cnt[(rc, c)] for c in cls)))
    L.append('| total | %s | %d |' % (' | '.join(str(sum(cnt[(rc, c)] for rc in rcs)) for c in cls), len(rows)))
    return L


def report(rows, maxlist):
    L = ['# Headline audit (independent of reccmp scoring)', '', 'MEASURED. Same game-function set as tools/counts.py (%d functions).' % len(rows), '']
    L += table(rows)
    h = [r for r in rows if r['headline']]
    byc = Counter(r['cls'] for r in h)
    L += ['', 'Headline members (reccmp 100, incl. paired atexit thunks): %d. By audit class: %s.' % (
        len(h), ', '.join('%s %d' % (k, v) for k, v in sorted(byc.items())))]
    L += ['', 'Audit-strict count (RAW + MASK-PAIRED over ALL functions): %d; RAW only: %d; reccmp 100 AND audit RAW/MASK-PAIRED: %d.' % (
        sum(1 for r in rows if r['cls'] in ('RAW', 'MASK-PAIRED')), sum(1 for r in rows if r['cls'] == 'RAW'),
        sum(1 for r in h if r['cls'] in ('RAW', 'MASK-PAIRED')))]
    L += ['', 'Audit count with benign content-only operands (RAW + MASK-PAIRED + MASK-CONTENT) over ALL functions: %d; among the headline members: %d.' % (
        sum(1 for r in rows if r['cls'] in ('RAW', 'MASK-PAIRED', 'MASK-CONTENT')),
        sum(1 for r in h if r['cls'] in ('RAW', 'MASK-PAIRED', 'MASK-CONTENT')))]
    rawb = [r for r in rows if r['cls'] == 'RAW' and r.get('detail', {}).get('fields')]
    L += ['RAW functions whose identical bytes name a target that does not pair: %d (of %d RAW).' % (
        len(rawb), sum(1 for r in rows if r['cls'] == 'RAW'))]
    for title, sel in (('reccmp 100 but audit MASK-UNPAIRED (points at a different / unpaired target)',
                        [r for r in h if r['cls'] == 'MASK-UNPAIRED']),
                       ('reccmp 100 but audit DIFFERENT (first differing instruction)',
                        [r for r in h if r['cls'] == 'DIFFERENT']),
                       ('reccmp 100 but audit NO-PAIR', [r for r in h if r['cls'] == 'NO-PAIR']),
                       ('reccmp 100* (effective) classes', None)):
        if sel is None:
            c = Counter(r['cls'] for r in rows if r['reccmp'] == '100*')
            L += ['', '## ' + title, '', ', '.join('%s %d' % kv for kv in sorted(c.items()))]
            continue
        L += ['', '## %s: %d' % (title, len(sel)), '']
        for r in sel[:maxlist]:
            d = r.get('detail', {})
            if r['cls'] == 'MASK-UNPAIRED':
                f = next((x for x in d['fields'] if x['kind'] != 'content'), d['fields'][0])
                L.append('- `%#x` (%d B, ours `%#x`) %d unpaired field(s); first at %s [%s]: %s | `%s` vs `%s`' % (
                    r['addr'], r['size'], r.get('ours', 0), len(d['fields']), f['at'], f['kind'], f['note'], f['orig'], f['ours']))
            else:
                L.append('- `%#x` (%d B, ours `%#x`): %s; %s' % (r['addr'], r['size'], r.get('ours', 0), d.get('why', ''), d.get('first', '')))
        if len(sel) > maxlist:
            L.append('- ... %d more (see the JSON)' % (len(sel) - maxlist))
    uk = Counter(f['kind'] for r in rows if r['cls'] == 'MASK-UNPAIRED' for f in r['detail']['fields'])
    L += ['', 'MASK-UNPAIRED field kinds over all functions: ' + (', '.join('%s %d' % kv for kv in sorted(uk.items())) or 'none')]
    L += ['', '## Limits of this method', '',
          '- Where the pairing is wrong in the same way on both sides (reccmp pairs the wrong entity consistently) nothing here sees it; MASK-PAIRED means "agrees with the pairing", not "is correct".',
          '- Address-like constants (any dword inside the image) are masked as addresses; a genuine integer constant that happens to be an image address would be misread (it still must pair to the same target to count as MASK-PAIRED).',
          '- Code is decoded linearly; a table or data inside the function is cut at the first `[reg+abs]` reference that lands in the function. Data-in-code without such a reference is compared as code and would show as DIFFERENT.',
          '- Sizes: original size from Ghidra, ours from reccmp (recomp_size). A function whose extent differs is DIFFERENT even when reccmp ignores trailing padding.',
          '- Calls to link-folded bodies and import thunks are treated as the same callee by the fold table / thunk name (the same device reccmp has).',
          '- Not covered: whether the data a paired operand names has the right content (tools/exe_score.py, dataaudit.py, datacheck.py).']
    return L


def selftest():
    import equiv
    import capstone

    base_o, base_r = 0x400000, 0x400000

    class Fake(Ctx):
        def __init__(self, mem_o, mem_r, trmap):
            self.mo, self.mr, self.t = mem_o, mem_r, trmap
            self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
            self.md.detail = True

        def oread(self, a, n): return self.mo[a][:n]
        def rread(self, a, n): return self.mr[a][:n]

        def decode(self, side, code, base):
            return [equiv.Ins(c) for c in self.md.disasm(bytes(code), base)]

        def oimg(self, v): return 0x400000 <= v < 0x600000
        def rimg(self, v): return 0x400000 <= v < 0x700000
        def tr(self, v): return self.t.get(v)

    def f(code_o, code_r, tm):
        return Fake({0x401000: code_o}, {0x402000: code_r}, tm)

    def le(v): return v.to_bytes(4, 'little')
    # mov eax,[abs]; ret
    o = b'\xa1' + le(0x540000) + b'\xc3'
    cx = f(o, o, {})
    assert cmp_fn(cx, 0x401000, len(o), 0x402000, len(o))[0] == 'RAW'
    r = b'\xa1' + le(0x560000) + b'\xc3'
    c = f(o, r, {0x560000: 0x540000})
    assert cmp_fn(c, 0x401000, len(o), 0x402000, len(o))[0] == 'MASK-PAIRED'
    c = f(o, r, {})
    cl, d = cmp_fn(c, 0x401000, len(o), 0x402000, len(o))
    assert cl == 'MASK-UNPAIRED' and d['fields'][0]['kind'] == 'unpaired', (cl, d)
    c = f(o, r, {0x560000: 0x541000})
    cl, d = cmp_fn(c, 0x401000, len(o), 0x402000, len(o))
    assert cl == 'MASK-UNPAIRED' and d['fields'][0]['kind'] == 'elsewhere', (cl, d)
    c = f(o, r, {0x560000: 0x540004})
    assert cmp_fn(c, 0x401000, len(o), 0x402000, len(o))[1]['fields'][0]['kind'] == 'offset'
    # a register differs: DIFFERENT
    r2 = b'\x8b\x0d' + le(0x560000) + b'\xc3'
    cl, d = cmp_fn(f(o, r2, {0x560000: 0x540000}), 0x401000, len(o) + 1, 0x402000, len(r2))
    assert cl == 'DIFFERENT', (cl, d)
    # call rel32 to an outside target, paired / not paired
    def call(frm, to): return b'\xe8' + ((to - (frm + 5)) & 0xFFFFFFFF).to_bytes(4, 'little') + b'\xc3'
    oc, rc = call(0x401000, 0x410000), call(0x402000, 0x430000)
    assert cmp_fn(f(oc, rc, {0x430000: 0x410000}), 0x401000, 6, 0x402000, 6)[0] == 'MASK-PAIRED'
    assert cmp_fn(f(oc, rc, {}), 0x401000, 6, 0x402000, 6)[0] == 'MASK-UNPAIRED'
    # immediate that is not an address in ours: DIFFERENT
    o3 = b'\xb8' + le(0x540000) + b'\xc3'
    r3 = b'\xb8' + le(0x1234) + b'\xc3'
    assert cmp_fn(f(o3, r3, {}), 0x401000, 6, 0x402000, 6)[0] == 'DIFFERENT'
    # in-function jump table word: same offset from the function start -> MASK-PAIRED
    # jmp [eax*4 + table]; table = 1 word pointing at function+0
    t_o, t_r = 0x401007, 0x402007
    jo = b'\xff\x24\x85' + le(t_o) + b'\xc3' * 0 + le(0x401000)
    jr = b'\xff\x24\x85' + le(t_r) + le(0x402000)
    cl, d = cmp_fn(f(jo, jr, {}), 0x401000, len(jo), 0x402000, len(jr))
    assert cl == 'MASK-PAIRED', (cl, d)
    jr2 = b'\xff\x24\x85' + le(t_r) + le(0x402004)
    assert cmp_fn(f(jo, jr2, {}), 0x401000, len(jo), 0x402000, len(jr2))[0] == 'DIFFERENT'
    # an extent over two functions: ours may have them apart; a difference in the second still counts
    two = Fake({0x401000: o + b'\x90\x90' + o, 0x401006: b'\x90\x90' + o, 0x401008: o}, {0x402000: r, 0x403000: r, 0x404000: r2}, {0x560000: 0x540000})
    assert cmp_parts(two, 0x401000, 14, 0x402000, 6, [])[0] == 'DIFFERENT'
    assert cmp_parts(two, 0x401000, 14, 0x402000, 6, [(0x401008, 0x403000, 6)])[0] == 'MASK-PAIRED'
    assert cmp_parts(two, 0x401000, 14, 0x402000, 6, [(0x401008, 0x404000, 7)])[0] == 'DIFFERENT'
    t = table([{'reccmp': '100', 'cls': 'RAW'}, {'reccmp': '100', 'cls': 'MASK-UNPAIRED'}, {'reccmp': 'below', 'cls': 'DIFFERENT'}])
    assert '| 100 | 1 | 0 | 0 | 1 | 0 | 0 | 2 |' in t, t
    print('headline_audit selftest OK')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', default=builddir.default())
    ap.add_argument('--out')
    ap.add_argument('--json')
    ap.add_argument('--max-list', type=int, default=60)
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    rows = run(a)
    L = report(rows, a.max_list)
    txt = '\n'.join(L) + '\n'
    if a.out:
        open(a.out, 'w', encoding='utf-8').write(txt)
    print('\n'.join(L[:12]))
    if a.json:
        keep = [{k: (v if k != 'detail' else v) for k, v in r.items()} for r in rows]
        json.dump({'counts': {'%s/%s' % k: v for k, v in Counter((r['reccmp'], r['cls']) for r in rows).items()},
                   'rows': keep}, open(a.json, 'w'), default=str)


if __name__ == '__main__':
    main()
