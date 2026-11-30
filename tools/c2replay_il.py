#!/usr/bin/env python
"""c2replay_il.py - static decoder / editor of the VC6 front end's intermediate files (used by tools/c2replay.py).

Layout [read in c2: build-c2log/ghidra/out/decomp.c; every field boundary checked against a trace of c2's own
primitive readers, tools/c2replay_trace.py]:

  gl  header (B 0x11, W magic 0x386, D version, D, B, D, S, S, S), then symbol records to EOF. A record starts with a
      kind byte (reader FUN_10741b6d):
        1 variable   2 variable with an extra word   4 function declared   14 function with a body (holds the
        offsets of its blocks in ex and sy)   16 function alias (thunk of another key)   8 enum / constant
        9 section    10 linker directives    11 type name    18 source file name
  sy  per function body: records from the function's sy offset up to kind 6 (FUN_107418a4): 1 / 2 parameter or
      local (level, KEY, name, type, storage class, size, flags, type index), 3 label, 7 static local, 13 scope
      marker (1 = open, 2 = close), 6 end.
  ex  per function body: a postfix stream of tokens from the function's ex offset up to the block-end token 0x54 with depth 0
      (FUN_107163e9 / FUN_10716450). A token is an opcode byte and operands whose shape is given by the operand
      class table at c2 0x107a2ff8 (22 classes: type, key, constant, counts); opcode 0x4f is a "pragma" token with a
      sub-opcode and a format string from the table at 0x107a30c0 (sub-opcode 1 = line number).
  in  initialised data (not decoded here).    db  /Z7 type records (not decoded here).

Primitive encodings: B byte; S signed byte or 0x80 + 16 bits; V signed byte or 0x80 + 32 bits; Q signed byte or
0x80 + 64 bits; K (symbol key) 16 bits, bit 15 set = 15 bits + 16 more bits << 15; Z NUL-terminated text; T type
= one byte, or two when bit 7 is set, plus a V when the low nibble is 6 and the size bits are 0.

A symbol KEY is the front end's own running number (one counter for everything the front end declares in the
unit: globals, types, parameters, locals, labels). The IL refers to symbols only by key.
"""
import hashlib
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
C2_BASE = 0x10700000
CLS_TABLE = 0x107a2ff8
FMT_TABLE = 0x107a30c0


class FormatError(Exception):
    pass


# ---------------------------------------------------------------- tables read from the user's own c2.dll
class Tables:
    _cache = {}

    def __init__(self, dll):
        b = open(dll, 'rb').read()
        pe = struct.unpack_from('<I', b, 0x3c)[0]
        n = struct.unpack_from('<H', b, pe + 6)[0]
        o = pe + 24 + struct.unpack_from('<H', b, pe + 20)[0]
        self.secs = [struct.unpack_from('<IIII', b, o + 40 * i + 8) for i in range(n)]
        self.b = b
        self.cls = self.at(CLS_TABLE, FMT_TABLE - CLS_TABLE)
        self.fmt = {}
        for i in range(0x80):
            p = struct.unpack_from('<I', self.at(FMT_TABLE + 8 * i, 4))[0]
            if not p:
                continue
            try:
                s = self.at(p, 16)
            except FormatError:
                continue
            self.fmt[i] = s.split(b'\0')[0]

    def at(self, va, n):
        rva = va - C2_BASE
        for vs, sva, rs, rp in self.secs:
            if sva <= rva < sva + max(vs, rs) and rp:
                return self.b[rp + rva - sva:rp + rva - sva + n]
        raise FormatError('va %x not in c2.dll' % va)

    @classmethod
    def get(cls, dll):
        if dll not in cls._cache:
            cls._cache[dll] = cls(dll)
        return cls._cache[dll]


# ---------------------------------------------------------------- primitives
def enc(kind, v):
    if kind == 'B':
        return bytes([v & 0xff])
    if kind == 'S':
        return struct.pack('<b', v) if -128 < v < 128 else b'\x80' + struct.pack('<h', v)
    if kind == 'V':
        return struct.pack('<b', v) if -128 < v < 128 else b'\x80' + struct.pack('<i', v)
    if kind == 'V5':                      # always the long form (c2 accepts it for any value)
        return b'\x80' + struct.pack('<i', v)
    if kind == 'Q':
        return struct.pack('<b', v) if -128 < v < 128 else b'\x80' + struct.pack('<q', v)
    if kind == 'K':
        if v < 0x8000:
            return struct.pack('<H', v)
        return struct.pack('<HH', (v & 0x7fff) | 0x8000, v >> 15)
    if kind == 'W':
        return struct.pack('<H', v)
    if kind == 'D':
        return struct.pack('<I', v)
    if kind == 'Z':
        return v.encode('latin-1') + b'\0'
    if kind == 'R':
        return v
    raise ValueError(kind)


class Reader:
    """prims = [kind, offset, value] for every primitive read, in order"""

    def __init__(self, b, p=0):
        self.b, self.p, self.prims = b, p, []
        self.notkey = set()

    def _add(self, kind, p0, v):
        self.prims.append([kind, p0, v])
        return v

    def B(self):
        p = self.p
        if p >= len(self.b):
            raise FormatError('end of file')
        self.p += 1
        return self._add('B', p, self.b[p])

    def _esc(self, kind, fmt, n):
        p = self.p
        v = struct.unpack_from('<b', self.b, p)[0]
        if v != -128:
            self.p += 1
        else:
            v = struct.unpack_from(fmt, self.b, p + 1)[0]
            self.p += 1 + n
        return self._add(kind, p, v)

    def S(self):
        return self._esc('S', '<h', 2)

    def V(self):
        return self._esc('V', '<i', 4)

    def Q(self):
        return self._esc('Q', '<q', 8)

    def K(self):
        p = self.p
        v = struct.unpack_from('<H', self.b, p)[0]
        self.p += 2
        if v & 0x8000:
            v = (v & 0x7fff) | (struct.unpack_from('<H', self.b, self.p)[0] << 15)
            self.p += 2
        return self._add('K', p, v)

    def F(self):
        """a flags word: same encoding as a key, but not a key"""
        self.notkey.add(self.p)
        return self.K()

    def W(self):
        p = self.p
        self.p += 2
        return self._add('W', p, struct.unpack_from('<H', self.b, p)[0])

    def D(self):
        p = self.p
        self.p += 4
        return self._add('D', p, struct.unpack_from('<I', self.b, p)[0])

    def Z(self):
        p = self.p
        e = self.b.index(b'\0', p)
        self.p = e + 1
        return self._add('Z', p, self.b[p:e].decode('latin-1'))

    def R(self, n):
        p = self.p
        self.p += n
        return self._add('R', p, self.b[p:p + n])

    def T(self):
        """type word (FUN_10741878) -> (u, extra)"""
        b1 = self.B()
        if b1 & 0x80:
            if b1 & 0x40:
                raise FormatError('type byte %x at %x' % (b1, self.p - 1))
            u = ((b1 << 8) | self.B()) & 0x7fff
        else:
            u = b1
        return u

    def TX(self):
        """IL operand type (FUN_10716aa9) -> c2 type code"""
        u = self.T()
        nib, sz = u & 0xf, (u >> 4) & 0x1f
        if nib == 6 and sz == 0:
            sz = self.V()
        if nib == 0:
            return 0
        if nib == 2:
            return sz | 0x2000
        if nib == 1:
            return sz | 0x1000
        if nib == 7:
            return 4 | 0x1000
        if nib in (3, 4, 0xb):
            return 0x3004
        if nib in (5, 6):
            return 0x5000 | (sz if sz <= 0xfff else 0)
        # nibble 10 (and anything else) is floating point [measured: the trace reads 12 raw bytes after a6 aa]
        return 0x400a if sz == 10 else sz | 0x4000


# ---------------------------------------------------------------- ex tokens
class Tok:
    __slots__ = ('off', 'end', 'op', 'sub', 'prims')

    def keys(self):
        return [p for p in self.prims if p[0] == 'K']

    def raw(self, b):
        return b[self.off:self.end]


def read_tok(r, tb):
    """one IL token at r.p; None at the end-of-function opcode 0x4d (which is consumed)"""
    t = Tok()
    t.off = r.p
    n0 = len(r.prims)
    op = r.B()
    t.op, t.sub = op, None
    if op == 0x4d:
        t.end, t.prims = r.p, r.prims[n0:]
        return t
    c = tb.cls[op] if op < len(tb.cls) else 0xb
    if c in (0, 0x10):
        pass
    elif c == 1:
        r.TX()
    elif c == 7:
        r.TX()
        r.K()
    elif c == 9:
        r.TX()
        r.B()
    elif c in (2, 8):
        r.K()
    elif c == 3:
        r.K()
        r.TX()
        r.B()
        r.B()
    elif c == 4:
        r.K()
        r.B()
    elif c == 5:
        r.TX()
        r.B()
    elif c == 6:
        code = r.TX()
        if code & 0xf000 == 0x4000:
            r.R(12)
        elif code & 0xfff == 8:
            r.Q()
        else:
            r.V()
    elif c == 10:
        r.B()
    elif c == 0xc:
        t.sub = r.S()
        for ch in tb.fmt.get(t.sub, b''):
            if ch in (0x02, 0x0e, 0x15, 0x6c):
                r.S()
            elif ch == 0x0b:
                r.B()
            elif ch == 0x0c:
                n = r.S()
                r.R(max(n, 0))
            elif ch == 0x14:
                r.V()
            elif ch in (0x16, 0x18, 0x73):
                r.K()
            elif ch == 0x17:
                while r.S() != -1:
                    r.B()
            else:
                raise FormatError('pragma %d format char %x at %x' % (t.sub, ch, t.off))
    elif c in (0xd, 0x11):
        r.V()
    elif c == 0xe:
        r.TX()
        r.K()
        r.K()
    elif c == 0xf:
        r.S()
    elif c == 0x12:
        r.TX()
        r.K()
    elif c == 0x13:
        r.TX()
        r.V()
    elif c == 0x14:
        r.V()
        r.V()
    elif c == 0x15:
        r.K()
        r.K()
        r.S()
    else:
        raise FormatError('opcode %x class %x at %x' % (op, c, t.off))
    t.end, t.prims = r.p, r.prims[n0 + 1:]
    return t


def read_body(b, off, tb):
    """tokens of one function body, the closing token included"""
    r = Reader(b, off)
    out = []
    while True:
        t = read_tok(r, tb)
        out.append(t)
        # a body is closed by the block-end token 0x54 whose operand (the depth left) is 0 [measured: c2 stops
        # reading there]; 0x4d ends the whole file
        if t.op == 0x4d or (t.op == 0x54 and t.prims and t.prims[0][2] == 0):
            return out, r


# ---------------------------------------------------------------- symbol records (gl and sy)
class Rec:
    __slots__ = ('off', 'end', 'kind', 'prims', 'f')

    def raw(self, b):
        return b[self.off:self.end]


def read_rec(r, in_gl):
    rec = Rec()
    rec.off = r.p
    n0 = len(r.prims)
    k = r.B()
    rec.kind, f = k, {}
    if k in (1, 2):
        f['level'] = r.B()
        f['key'] = r.K()
        f['b1'] = r.B()
        f['name'] = r.Z()
        f['type'] = r.T()
        f['b2'] = r.B()
        f['class'] = r.B()
        f['b3'] = r.B()
        f['size'] = r.V()
        f['flags'] = r.F()
        if f['flags'] & 0x200:
            f['key2'] = r.K()
        f['tyidx'] = r.V()
        if k == 2:
            f['extra'] = r.V()
    elif k == 3:
        f['level'] = r.B()
        f['key'] = r.K()
        f['b1'] = r.B()
        f['name'] = r.Z()
        r.S()
        r.B()
    elif k in (4, 14, 16):
        f['key'] = r.K()
        f['b1'] = r.B()
        f['name'] = r.Z()
        f['type'] = r.T()
        f['b2'] = r.B()
        f['size'] = r.V()
        f['flags'] = r.F()
        if f['flags'] & 0x200:
            f['key2'] = r.K()
        f['tyidx'] = r.V()
        if f['flags'] & 0xc == 0xc:
            r.B()
            r.V()
        if k == 14:
            if f['flags'] & 0xc == 0xc:
                r.V()
            f['ex'] = r.V()
            f['ex_prim'] = len(r.prims) - 1 - n0
            f['sy'] = r.V()
            f['sy_prim'] = len(r.prims) - 1 - n0
            r.S()
            r.K()
            r.S()
        elif k == 16:
            f['target'] = r.K()
    elif k == 6:
        pass
    elif k == 7:
        f['level'] = r.B()
        f['key'] = r.K()
        f['name'] = r.Z()
        f['type'] = r.T()
        r.B()
        r.V()
        r.B()
        r.V()
        r.V()
        f['key2'] = r.K()
        r.V()
    elif k == 8:
        r.B()
        f['key'] = r.K()
        f['name'] = r.Z()
        r.V()
        f['type'] = r.T()
        r.B()
        r.V()
        n = r.S()
        r.R(max(n, 0))
    elif k == 9:
        f['key'] = r.K()
        f['name'] = r.Z()
        r.B()
        r.Z()
    elif k == 10:
        r.V()
        r.Z()
        n = r.V()
        for _ in range(n):
            r.B()
            r.Z()
    elif k == 11:
        r.B()
        f['key'] = r.K()
        f['name'] = r.Z()
        r.B()
        r.V()
    elif k == 13:
        f['scope'] = r.B()
    elif k == 18:
        f['key'] = r.K()
        f['name'] = r.Z()
    else:
        raise FormatError('symbol record kind %d at %x (%s)' % (k, rec.off, 'gl' if in_gl else 'sy'))
    rec.end, rec.prims, rec.f = r.p, r.prims[n0:], f
    return rec


def read_gl(b):
    r = Reader(b)
    r.B(), r.W(), r.D(), r.D(), r.B(), r.D(), r.S(), r.S(), r.S()
    hdr_end = r.p
    recs = []
    while r.p < len(b):
        recs.append(read_rec(r, True))
    return hdr_end, recs, r


def read_syms(b, off):
    r = Reader(b, off)
    recs = []
    while True:
        rec = read_rec(r, False)
        recs.append(rec)
        if rec.kind == 6:
            return recs, r


# ---------------------------------------------------------------- a saved set
class Unit:
    def __init__(self, d, files=None):
        import c2replay as C
        self.dir, self.meta = C.load(d)
        self.data = {s: (files or {}).get(s) or open(os.path.join(self.dir, 'il' + s), 'rb').read()
                     for s in self.meta['files']}
        self.tb = Tables.get(self.meta['c2dll'])
        self.hdr_end, self.gl, self.glr = read_gl(self.data['gl'])
        self.names = {}
        for rec in self.gl:
            if 'key' in rec.f:
                self.names[rec.f['key']] = rec.f.get('name', '')
        self.funcs = [rec for rec in self.gl if rec.kind == 14]

    def find(self, name):
        """function record by decorated name, substring, or 0xADDR (through the scorer's pairing)"""
        if re.match(r'^0x[0-9a-fA-F]+$', name):
            name = decorated(self.meta, int(name, 16))
        hit = [f for f in self.funcs if f.f['name'] == name] or [f for f in self.funcs if name in f.f['name']]
        if len(hit) != 1:
            raise LookupError('%d functions match %s%s' % (len(hit), name, ': ' + ', '.join(
                h.f['name'] for h in hit[:6]) if hit else ''))
        return hit[0]

    def body(self, frec):
        toks, _ = read_body(self.data['ex'], frec.f['ex'], self.tb)
        syms, _ = read_syms(self.data['sy'], frec.f['sy'])
        return toks, syms


_SCORE = []


def scorer():
    if not _SCORE:
        import c2replay as C
        _SCORE.append(C.Score())
    return _SCORE[0]


def decorated(meta, addr):
    sc = scorer()
    t = sc.sc.sc.target_for(addr, sc.sc.base_obj(meta['unit']))
    return t.mangled


# ---------------------------------------------------------------- names for the listing
# Opcode names. MEASURED (operand shape + listings of probes): sym, const, label, jump, pragma, block{ }block, end,
# assign, load. Everything else is ASSUMED from position in expressions (0x27 prints as `arg` but also follows
# a pointer + constant pair, so it is probably an add); unnamed opcodes print as op_XX. The operand SHAPE of
# every opcode is exact (table read from c2.dll, checked against c2's own reads).
OPN = {0x02: 'add', 0x03: 'sub', 0x04: 'mul', 0x05: 'div', 0x06: 'mod', 0x08: 'neg', 0x09: 'and', 0x0a: 'xor',
       0x0b: 'or', 0x0c: 'shl', 0x0d: 'shr', 0x0e: 'not', 0x0f: 'add=', 0x10: 'sub=', 0x11: 'mul=', 0x12: 'div=',
       0x13: 'mod=', 0x15: 'and=', 0x16: 'xor=', 0x17: 'or=', 0x18: 'shr=', 0x19: 'shl=',
       0x26: 'sym', 0x27: 'arg', 0x28: 'symaddr', 0x29: 'label', 0x30: 'load', 0x33: 'const', 0x38: 'jtrue',
       0x39: 'cast', 0x3a: 'jump', 0x3b: 'jfalse?', 0x4b: 'assign', 0x4c: 'pop?', 0x4d: 'end', 0x4f: 'pragma',
       0x53: 'block{', 0x54: '}block'}
PRAGMA = {1: 'line'}
RECN = {1: 'var', 2: 'var2', 3: 'label', 4: 'fn-decl', 6: 'end', 7: 'static-local', 8: 'const', 9: 'section',
        10: 'directives', 11: 'typename', 13: 'scope', 14: 'fn-body', 16: 'fn-alias', 18: 'file'}


def tok_text(t, names):
    name = OPN.get(t.op, 'op_%02x' % t.op)
    if t.op == 0x4f:
        name = 'pragma.%s' % PRAGMA.get(t.sub, t.sub)
    ops = []
    skip = 1 if t.op == 0x4f else 0
    for kind, _, v in t.prims[skip:]:
        if kind == 'K':
            nm = names.get(v)
            ops.append('k%d%s' % (v, '(%s)' % nm if nm else ''))
        elif kind == 'R':
            ops.append(v.hex())
        else:
            ops.append('%s:%s' % (kind.lower(), v))
    return '%s %s' % (name, ' '.join(ops))


def rec_text(rec):
    f = rec.f
    s = RECN.get(rec.kind, 'rec%d' % rec.kind)
    if rec.kind in (1, 2):
        return '%s level %d key %d %-16s type %04x class %d size %d flags %04x%s tyidx %d' % (
            s, f['level'], f['key'], f['name'] or '(unnamed)', f['type'], f['class'], f['size'], f['flags'],
            ' key2 %d' % f['key2'] if 'key2' in f else '', f['tyidx'])
    if rec.kind == 13:
        return 'scope %s' % {1: 'open', 2: 'close'}.get(f['scope'], f['scope'])
    return '%s %s' % (s, ' '.join('%s=%s' % (k, v) for k, v in f.items() if not k.endswith('_prim')))


def listing(u, frec, raw=False):
    toks, syms = u.body(frec)
    names = dict(u.names)
    out = ['function %s  key %d  ex %#x  sy %#x' % (frec.f['name'], frec.f['key'], frec.f['ex'], frec.f['sy']),
           '-- symbols (creation order = record order; key = front end number)']
    for i, rec in enumerate(syms):
        if 'key' in rec.f:
            names[rec.f['key']] = rec.f.get('name', '')
        out.append('  %3d %s%s' % (i, rec_text(rec), '   ' + rec.raw(u.data['sy']).hex() if raw else ''))
    out.append('-- IL (postfix)')
    for i, t in enumerate(toks):
        out.append('  %4d %s%s' % (i, tok_text(t, names), '   ' + t.raw(u.data['ex']).hex() if raw else ''))
    return '\n'.join(out)


# ---------------------------------------------------------------- hash
def il_hash(u, frec):
    """-> (raw, norm). raw = the bytes c2 reads for this function (its ex tokens and sy records).
    norm = the same with (a) symbol keys replaced by the order of first appearance for the function's own symbols
    and by the NAME for unit-level symbols, (b) line-number pragmas dropped, (c) the debug type index of a symbol
    dropped. norm is a FILTER, not an equivalence (the key of an address constant, mod 64, feeds c2's tie-breaks: notes/vc6_g10.md), so equal norm does not promise equal code (notes/c2replay.md says
    which of a-c were measured not to change the object)."""
    toks, syms = u.body(frec)
    ex, sy = u.data['ex'], u.data['sy']
    h = hashlib.sha1()
    for rec in syms:
        h.update(rec.raw(sy))
    for t in toks:
        h.update(t.raw(ex))
    raw = h.hexdigest()[:16]
    local = {}
    for rec in syms:
        for key in ('key', 'key2'):
            if key in rec.f:
                local.setdefault(rec.f[key], len(local))

    def kname(v):
        if v in local:
            return b'L%d' % local[v]
        if v in u.names and u.names[v]:
            return b'G' + u.names[v].encode('latin-1')
        local[v] = len(local)
        return b'L%d' % local[v]
    h = hashlib.sha1()
    for rec in syms:
        ty_i = None
        if rec.kind in (1, 2):
            vs = [i for i, p in enumerate(rec.prims) if p[0] == 'V']
            ty_i = vs[1] if len(vs) > 1 else None
        for i, (kind, _, v) in enumerate(rec.prims):
            if i == ty_i:
                continue
            h.update(kname(v) if kind == 'K' and rec.kind in (1, 2, 3, 7) and i < 4 else repr((kind, v)).encode())
    for t in toks:
        if t.op == 0x4f and t.sub == 1:
            continue
        h.update(b'|%d' % t.op)
        for kind, _, v in t.prims:
            h.update(kname(v) if kind == 'K' else repr((kind, v)).encode())
    return raw, h.hexdigest()[:16]


# ---------------------------------------------------------------- check against the trace
def check_trace(u):
    import c2replay_trace as TR
    ev, _ = TR.trace(u.dir)
    seen = {s: set() for s in ('gl', 'sy', 'ex')}
    funcs = []
    for e in ev:
        if e[0] == 'T' and e[1] in seen:
            seen[e[1]].add((e[2], e[3]))
        elif e[0] == 'F':
            funcs.append((e[1], e[2]))
    mine = {s: set() for s in seen}
    for kind, off, _ in u.glr.prims:
        mine['gl'].add((off, kind))
    bodies = 0
    for exoff, syoff in sorted(set(funcs)):
        toks, r = read_body(u.data['ex'], exoff, u.tb)
        mine['ex'].update((off, kind) for kind, off, _ in r.prims)
        _, r = read_syms(u.data['sy'], syoff)
        mine['sy'].update((off, kind) for kind, off, _ in r.prims)
        bodies += 1
    ok = True
    for s in ('gl', 'sy', 'ex'):
        only_t, only_m = seen[s] - mine[s], mine[s] - seen[s]
        if s == 'gl':
            # the value bytes of a constant record (kind 8) are not read through a hooked reader
            only_m = set(x for x in only_m if x[1] != 'R')
        print('%s: c2 read %d primitives, decoder %d, only in trace %d, only in decoder %d' % (
            s, len(seen[s]), len(mine[s]), len(only_t), len(only_m)))
        for x in sorted(only_t)[:5]:
            print('   trace only  %06x %s' % x)
        for x in sorted(only_m)[:5]:
            print('   decoder only %06x %s' % x)
        ok = ok and not only_t and not only_m
    print('%d function bodies read by c2 (of %d in the unit): decoder %s' % (
        bodies, len(u.funcs), 'AGREES with the trace' if ok else 'DIFFERS'))
    return ok


# ---------------------------------------------------------------- commands
def cmd_dump(a):
    u = Unit(a.dir)
    if a.check_trace:
        return 0 if check_trace(u) else 1
    if a.stats:
        ops, recs, nt = {}, {}, 0
        bad = 0
        for f in u.funcs:
            try:
                toks, syms = u.body(f)
            except (FormatError, struct.error, IndexError, ValueError) as e:
                bad += 1
                print('  cannot decode %s: %s' % (f.f['name'], e))
                continue
            for t in toks:
                ops[t.op] = ops.get(t.op, 0) + 1
                nt += 1
            for r in syms:
                recs[r.kind] = recs.get(r.kind, 0) + 1
        for r in u.gl:
            recs[r.kind] = recs.get(r.kind, 0) + 1
        named = [o for o in ops if o in OPN]
        print('%s: %d function bodies (%d undecodable), %d IL tokens, %d distinct opcodes (%d with a name, most names assumed = %.0f%% of '
              'kinds, %.0f%% of tokens); record kinds %s' % (
                  u.meta['unit'], len(u.funcs), bad, nt, len(ops), len(named), 100.0 * len(named) / max(len(ops), 1),
                  100.0 * sum(ops[o] for o in named) / max(nt, 1), ' '.join('%d:%d' % kv for kv in sorted(recs.items()))))
        if a.raw:
            print(' '.join('%02x:%d' % kv for kv in sorted(ops.items())))
        return 0
    if not a.fn:
        for f in u.funcs:
            print('%6d ex %#07x sy %#07x %s' % (f.f['key'], f.f['ex'], f.f['sy'], f.f['name']))
        return 0
    f = u.find(a.fn)
    print(listing(u, f, a.raw))
    return 0


def cmd_ilhash(a):
    import c2replay as C
    target = a.target
    cached = not a.src and not a.fresh and os.path.isdir(C.set_dir(os.path.basename(target)))
    if os.path.isdir(target) or cached:
        C.refresh(target)
        u = Unit(target)
    else:
        d = C.capture(target, a.src, out=C.set_dir(os.path.basename(target), 'ilhash%d' % os.getpid()), quiet=True)
        u = Unit(d)
    f = u.find(a.fn)
    raw, norm = il_hash(u, f)
    print('%s raw %s norm %s' % (f.f['name'], raw, norm))
    if u.dir.endswith('ilhash%d' % os.getpid()):
        import shutil
        shutil.rmtree(u.dir, ignore_errors=True)
    return 0


def add_commands(sub, c2replay):
    p = sub.add_parser('dump')
    p.add_argument('dir')
    p.add_argument('--fn')
    p.add_argument('--raw', action='store_true')
    p.add_argument('--stats', action='store_true')
    p.add_argument('--check-trace', action='store_true')
    p.set_defaults(f=cmd_dump)
    p = sub.add_parser('ilhash')
    p.add_argument('target')
    p.add_argument('--fn', required=True)
    p.add_argument('--src')
    p.add_argument('--fresh', action='store_true')
    p.set_defaults(f=cmd_ilhash)
    try:
        import c2replay_mut
        c2replay_mut.add_commands(sub, c2replay)
    except ImportError:
        pass
