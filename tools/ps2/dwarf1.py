"""DWARF v1 (.debug) reader for the PS2 ELF, and its type report / diff against our PDB (worker pt1).

  python tools/ps2/dwarf1.py                      # write notes/ps2_types.md (main checkout's notes/)
  python tools/ps2/dwarf1.py --show cMenuManager sPoint   # print layouts to stdout
  python tools/ps2/dwarf1.py --diff [--build DIR] [--typeaudit-json F] [--out FILE (default: <build>/ps2_types_diff.md)]
  python tools/ps2/dwarf1.py --counts             # DIE / type counts and any unknown encodings
  python tools/ps2/dwarf1.py --lines [--rows]     # per file: each function's source line span, in code order
  python tools/ps2/dwarf1.py --selftest           # line-table parser on synthetic bytes (no disc needed)

--lines reads `.line` (one table per function CU, AT_stmt_list): u32 length, u32 base address, then 10-byte rows
(u32 line, u16 column, u32 address delta); a line-0 row ends the table. There is no file index. MW gives inlined
code the call site's line. A non-leaf function's first row is its opening brace (the prologue) and its last row the
closing brace; a leaf's first row is its first statement. `gap` = first line - previous function's last line.

SLUS_200.42 carries a Metrowerks DWARF v1 `.debug` section for two game files (Overlay\\Font.cpp,
Overlay\\Loading Screens.cpp) plus three gcc_wrapper.c stubs: every class / struct / enum those files could
see, with member offsets, and parameters / locals of the functions compiled in them. Member functions are
not listed (MW emits data members only).

Tree: each DIE's AT_sibling (0x12) points past its children, so children = the DIEs between the end of the
DIE and its sibling. Type references (AT_user_def_type 0x72, AT_mod_u_d_type 0x83) are .debug offsets.
Metrowerks attributes used: 0x2008 mangled name, 0x2013 frame (sp + N at entry = frame size), 0x2a3 return
address slot, 0x2043.. saved registers, 0x2303 list of referenced global DIEs. Locations are printed raw:
`reg N` (OP_REG), `sp+N` (OP_BASEREG 29 + const), `@addr` (OP_ADDR), `freg N` (MW op 0x80).
Bitfields: AT_bit_offset (0xc5) / AT_bit_size (0xd6). MW counts bit_offset from the LEAST significant bit
(not DWARF v1's MSB rule): checked on cTexture +0x90 (Shared bit 0, DefaultSkybox bit 1 = our `& 1`, `& 2`)
and cBaseTexture +0x2 NameHash bits 6-13 (= our cTexture `(m_unk0x06 & 0x3fc0) >> 6`).

The input is the user's own disc file, read from outside the repository; nothing raw is written here
except derived facts (names, types, offsets) into notes/.
"""
import argparse, collections, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import elf32

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import lr2paths
EXTRACT = lr2paths.EXTRACT
SHARED = os.environ.get("LR2_SHARED") or lr2paths.SHARED
ELF = os.path.join(EXTRACT, "SLUS_200.42")

TAG = {0x01: 'array', 0x02: 'class', 0x03: 'entry', 0x04: 'enum', 0x05: 'param', 0x06: 'gsub', 0x07: 'gvar',
       0x0a: 'label', 0x0b: 'block', 0x0c: 'local', 0x0d: 'member', 0x0f: 'ptr', 0x10: 'ref', 0x11: 'cu',
       0x12: 'string', 0x13: 'struct', 0x14: 'sub', 0x15: 'subrtype', 0x16: 'typedef', 0x17: 'union',
       0x18: 'unspec', 0x19: 'variant', 0x1c: 'inherit', 0x1d: 'inlined', 0x1f: 'ptrmember', 0x21: 'subrange'}
AT_SIBLING, AT_LOCATION, AT_NAME, AT_FUND, AT_MODFUND, AT_UDT, AT_MODUDT = 0x12, 0x23, 0x38, 0x55, 0x63, 0x72, 0x83
AT_ORDERING, AT_SUBSCR, AT_BYTESIZE, AT_BITOFF, AT_BITSIZE, AT_ELEMS = 0x95, 0xa3, 0xb6, 0xc5, 0xd6, 0xf4
AT_STMT, AT_LOWPC, AT_HIGHPC, AT_LANG, AT_PRIVATE, AT_PRODUCER, AT_PUBLIC, AT_RETADDR = \
    0x106, 0x111, 0x121, 0x136, 0x248, 0x258, 0x288, 0x2a3
MW_MANGLED, MW_FRAME, MW_GLOBALS = 0x2008, 0x2013, 0x2303
KNOWN_ATTRS = {AT_SIBLING, AT_LOCATION, AT_NAME, AT_FUND, AT_MODFUND, AT_UDT, AT_MODUDT, AT_ORDERING, AT_SUBSCR,
               AT_BYTESIZE, AT_BITOFF, AT_BITSIZE, AT_ELEMS, AT_STMT, AT_LOWPC, AT_HIGHPC, AT_LANG, AT_PRIVATE,
               AT_PRODUCER, AT_PUBLIC, AT_RETADDR, MW_MANGLED, MW_FRAME, MW_GLOBALS}
# 0x2043..0x20e3: MW saved-register slots (block locations); accepted, printed as "saved"
FT = {0x1: ('char', 1), 0x2: ('signed char', 1), 0x3: ('unsigned char', 1), 0x4: ('short', 2),
      0x5: ('signed short', 2), 0x6: ('unsigned short', 2), 0x7: ('int', 4), 0x8: ('int', 4),
      0x9: ('unsigned int', 4), 0xa: ('long', 4), 0xb: ('long', 4), 0xc: ('unsigned long', 4), 0xd: ('void*', 4),
      0xe: ('float', 4), 0xf: ('double', 8), 0x10: ('long double', 8), 0x14: ('void', 0), 0x15: ('bool', 1),
      0x8008: ('long long', 8), 0x8208: ('unsigned long long', 8)}
MOD = {1: '*', 2: '&', 3: ' const', 4: ' volatile'}


class Unknown(Exception):
    pass


class Die:
    __slots__ = ('off', 'tag', 'at', 'end', 'sib', 'kids', 'parent', 'cu')

    @property
    def kind(self):
        return TAG.get(self.tag, 'tag%#x' % self.tag)

    @property
    def name(self):
        return self.at.get(AT_NAME)


class Dwarf:
    def __init__(self, elf_path=ELF, elf=None):
        self.elf = elf or elf32.Elf32(elf_path)
        sec = next((s for s in self.elf.sections if s.name == '.debug'), None)
        if sec is None:
            raise Unknown('no .debug section in %s' % elf_path)
        self.dbg = self.elf.data[sec.offset:sec.offset + sec.size]
        self.warnings = []
        self.dies = {}
        self.order = []
        self._read()
        self._tree()
        self._index()

    # ---------------------------------------------------------------- raw DIEs
    def _read(self):
        dbg = self.dbg
        p = 0
        while p + 4 <= len(dbg):
            ln = struct.unpack_from('<I', dbg, p)[0]
            if ln < 8:  # null entry (padding / end of a sibling chain)
                p += max(ln, 4)
                continue
            d = Die()
            d.off, d.tag, d.end, d.at, d.kids, d.parent, d.cu = p, struct.unpack_from('<H', dbg, p + 4)[0], p + ln, {}, [], None, None
            q = p + 6
            while q + 2 <= d.end:
                a = struct.unpack_from('<H', dbg, q)[0]
                q += 2
                form = a & 0xf
                if form in (1, 2, 6):
                    v = struct.unpack_from('<I', dbg, q)[0]; q += 4
                elif form == 5:
                    v = struct.unpack_from('<H', dbg, q)[0]; q += 2
                elif form == 7:
                    v = struct.unpack_from('<Q', dbg, q)[0]; q += 8
                elif form == 3:
                    n = struct.unpack_from('<H', dbg, q)[0]; v = dbg[q + 2:q + 2 + n]; q += 2 + n
                elif form == 4:
                    n = struct.unpack_from('<I', dbg, q)[0]; v = dbg[q + 4:q + 4 + n]; q += 4 + n
                elif form == 8:
                    e = dbg.index(b'\0', q); v = dbg[q:e].decode('latin-1'); q = e + 1
                else:
                    raise Unknown('DIE %#x: attribute %#x has unknown form %d' % (p, a, form))
                if a not in KNOWN_ATTRS and not (0x2040 <= a <= 0x20ff):
                    self.warnings.append('DIE %#x (%s): unknown attribute %#x' % (p, TAG.get(d.tag, d.tag), a))
                d.at[a] = v
            if d.tag not in TAG:
                self.warnings.append('DIE %#x: unknown tag %#x' % (p, d.tag))
            d.sib = d.at.get(AT_SIBLING)
            self.dies[p] = d
            self.order.append(d)
            p = d.end

    def _tree(self):
        stack = []  # open parents: (die, sibling offset)
        cu = None
        for d in self.order:
            while stack and d.off >= stack[-1].sib:
                stack.pop()
            if d.tag == 0x11:
                stack = []
                cu = d
            d.cu = cu
            if stack:
                d.parent = stack[-1]
                stack[-1].kids.append(d)
            if d.sib and d.sib > d.end:
                stack.append(d)

    # ---------------------------------------------------------------- types
    def _mods(self, b):
        return ''.join(MOD[x] if x in MOD else self._unk('modifier %#x' % x) for x in reversed(b))

    def _unk(self, what):
        self.warnings.append('unknown ' + what)
        return '?'

    def fund(self, ft):
        if ft not in FT:
            self.warnings.append('unknown fund type %#x' % ft)
            return ('ft%#x' % ft, 0)
        return FT[ft]

    def type_of(self, at):
        """-> (printable type, size or None, shape) for a DIE's attribute dict.
        shape: ('ptr',) ('float',) ('int',) ('bool',) ('void',) ('enum', name) ('struct', name) ('array', dims, elshape)
        ('func',)"""
        if AT_FUND in at:
            n, s = self.fund(at[AT_FUND])
            return n, s, self._fshape(at[AT_FUND])
        if AT_MODFUND in at:
            b = at[AT_MODFUND]
            ft = struct.unpack_from('<H', b, len(b) - 2)[0]
            n, s = self.fund(ft)
            mods = b[:-2]
            if mods and mods[0] in (1, 2):
                return n + self._mods(mods), 4, ('ptr',)
            return n + self._mods(mods), s, self._fshape(ft)
        if AT_UDT in at:
            return self.ref(at[AT_UDT])
        if AT_MODUDT in at:
            b = at[AT_MODUDT]
            r = struct.unpack_from('<I', b, len(b) - 4)[0]
            n, s, sh = self.ref(r)
            mods = b[:-4]
            if mods and mods[0] in (1, 2):
                return n + self._mods(mods), 4, ('ptr',)
            return n + self._mods(mods), s, sh
        return 'void', 0, ('void',)

    @staticmethod
    def _fshape(ft):
        if ft == 0xd:
            return ('ptr',)
        if ft in (0xe, 0xf, 0x10):
            return ('float',)
        if ft == 0x14:
            return ('void',)
        if ft == 0x15:
            return ('bool',)
        return ('int',)

    def ref(self, r, depth=0):
        d = self.dies.get(r)
        if d is None:
            self.warnings.append('dangling type reference %#x' % r)
            return 'ref@%#x' % r, None, ('?',)
        if d.tag == 0x01:
            return self.array(d, depth)
        if d.tag in (0x02, 0x13, 0x17):
            full = self.classes.get(d.name) if d.name else None
            size = d.at.get(AT_BYTESIZE)
            if size is None and full:
                size = full['size']
            return d.name or 'anon@%#x' % r, size, ('struct', d.name)
        if d.tag == 0x04:
            return d.name or 'anon-enum@%#x' % r, d.at.get(AT_BYTESIZE, 4), ('enum', d.name)
        if d.tag == 0x15:
            ret = self.type_of(d.at)[0]
            args = ', '.join(self.type_of(k.at)[0] for k in d.kids if k.tag == 0x05)
            return '%s (*)(%s)' % (ret, args), 4, ('func',)
        if d.tag == 0x16:
            return d.name, None, ('typedef', d.name)
        self.warnings.append('type reference %#x to tag %#x' % (r, d.tag))
        return 'ref@%#x' % r, None, ('?',)

    def array(self, d, depth=0):
        b = d.at.get(AT_SUBSCR, b'')
        dims = []
        el = ('?', None, ('?',))
        i = 0
        while i < len(b):
            fmt = b[i]
            i += 1
            if fmt == 0:  # FMT_FT_C_C: index fund type, const lo, const hi
                lo, hi = struct.unpack_from('<ii', b, i + 2)
                i += 10
                dims.append(hi - lo + 1)
            elif fmt == 8:  # FMT_ET: element type attribute
                a = struct.unpack_from('<H', b, i)[0]
                i += 2
                form = a & 0xf
                if form == 5:
                    v = struct.unpack_from('<H', b, i)[0]; i += 2
                elif form == 2:
                    v = struct.unpack_from('<I', b, i)[0]; i += 4
                elif form == 3:
                    n = struct.unpack_from('<H', b, i)[0]; v = b[i + 2:i + 2 + n]; i += 2 + n
                else:
                    raise Unknown('array %#x: element attribute form %d' % (d.off, form))
                el = self.type_of({a: v})
            else:
                raise Unknown('array %#x: subscript format %d' % (d.off, fmt))
        n = 1
        for x in dims:
            n *= x
        size = el[1] * n if el[1] is not None else None
        return el[0] + ''.join('[%d]' % x for x in dims), size, ('array', tuple(dims), el[2])

    # ---------------------------------------------------------------- locations
    def loc(self, b):
        """-> (printable, member offset or None)"""
        if not b:
            return '', None
        out = []
        i = 0
        stack = []
        while i < len(b):
            op = b[i]
            i += 1
            v = struct.unpack_from('<I', b, i)[0] if i + 4 <= len(b) else 0
            if op in (1, 2, 3, 4, 0x80):
                i += 4
            if op == 1:
                out.append('reg %d' % v)
            elif op == 2:
                out.append('sp' if v == 29 else 'base reg %d' % v)
            elif op == 3:
                out.append('@%#x' % v)
            elif op == 4:
                stack.append(v)
                out.append('%#x' % v)
            elif op == 7:
                out.append('+')
            elif op == 0x80:
                out.append('freg %d' % v)
            else:
                raise Unknown('location op %#x in %s' % (op, b.hex()))
        if len(out) == 2 and out[1] == '+' and stack:  # member: const N, add
            return '+%#x' % stack[0], stack[0]
        if len(out) == 3 and out[0] == 'sp' and out[2] == '+':
            return 'sp+%#x' % stack[0], None
        return ' '.join(out), None

    # ---------------------------------------------------------------- index
    def _index(self):
        self.classes = {}       # name -> chosen layout dict
        self.class_copies = collections.defaultdict(list)
        self.enums = {}
        self.funcs = []
        self.globals = []
        self.cus = [d for d in self.order if d.tag == 0x11]
        # pass 1: class names (for sizes of forward references)
        raw = []
        for d in self.order:
            if d.tag in (0x02, 0x13, 0x17) and d.name:
                raw.append(d)
        for d in raw:
            mem = [k for k in d.kids if k.tag in (0x0d, 0x1c)]
            self.class_copies[d.name].append(d)
            if mem and (d.name not in self.classes or len(mem) > self.classes[d.name]['nmem']):
                self.classes[d.name] = dict(name=d.name, size=d.at.get(AT_BYTESIZE), die=d, nmem=len(mem))
        for name, c in self.classes.items():
            c.update(self.layout(c['die']))
            # copies that disagree (same name, members, different layout)
            sigs = set()
            for cp in self.class_copies[name]:
                if any(k.tag in (0x0d, 0x1c) for k in cp.kids):
                    sigs.add(tuple((m['off'], m['name'], m['type']) for m in self.layout(cp)['members']))
            c['copies'] = len(self.class_copies[name])
            c['disagree'] = len(sigs) > 1
        for d in self.order:
            if d.tag == 0x04 and d.name not in self.enums:
                self.enums[d.name or 'anon@%#x' % d.off] = dict(size=d.at.get(AT_BYTESIZE), vals=self.enum_vals(d), die=d)
            elif d.tag == 0x06:
                self.funcs.append(self.func(d))
            elif d.tag in (0x07, 0x0c) and d.parent is not None and d.parent.tag == 0x11:
                self.globals.append(dict(name=d.name, type=self.type_of(d.at)[0], loc=self.loc(d.at.get(AT_LOCATION, b''))[0],
                                         kind='global' if d.tag == 0x07 else 'file static', cu=d.cu.name))

    def layout(self, d):
        bases, members = [], []
        for k in d.kids:
            if k.tag == 0x1c:
                t, s, sh = self.type_of(k.at)
                bases.append(dict(off=self.loc(k.at.get(AT_LOCATION, b''))[1], type=t, size=s,
                                  access='private' if AT_PRIVATE in k.at else 'public' if AT_PUBLIC in k.at else ''))
            elif k.tag == 0x0d:
                t, s, sh = self.type_of(k.at)
                bits = None
                if AT_BITSIZE in k.at:
                    bits = (k.at.get(AT_BITOFF), k.at[AT_BITSIZE])
                members.append(dict(off=self.loc(k.at.get(AT_LOCATION, b''))[1], name=k.name, type=t, size=s,
                                    shape=sh, bits=bits))
        return dict(bases=bases, members=members)

    def enum_vals(self, d):
        b = d.at.get(AT_ELEMS, b'')
        out = []
        i = 0
        while i + 4 <= len(b):
            v = struct.unpack_from('<i', b, i)[0]
            e = b.index(b'\0', i + 4)
            out.append((b[i + 4:e].decode('latin-1'), v))
            i = e + 1
        return out

    def func(self, d):
        f = dict(name=d.name, mangled=d.at.get(MW_MANGLED), lo=d.at.get(AT_LOWPC), hi=d.at.get(AT_HIGHPC),
                 ret=self.type_of(d.at)[0], cu=d.cu.name if d.cu else None, params=[], locals=[], frame=None,
                 globals=[])
        fr = d.at.get(MW_FRAME)
        if fr:
            s, _ = self.loc(fr)
            m = re.match(r'(?:reg 29|sp) (0x[0-9a-f]+) \+$', s) or re.match(r'reg 29 (0x[0-9a-f]+) \+$', s)
            f['frame'] = int(m.group(1), 16) if m else s
        g = d.at.get(MW_GLOBALS, b'')
        for i in range(0, len(g) - 3, 4):
            r = struct.unpack_from('<I', g, i)[0]
            gd = self.dies.get(r)
            f['globals'].append(gd.name if gd else '@%#x' % r)

        def walk(n, depth):
            for k in n.kids:
                if k.tag == 0x05:
                    f['params'].append(dict(name=k.name, type=self.type_of(k.at)[0], loc=self.loc(k.at.get(AT_LOCATION, b''))[0]))
                elif k.tag == 0x0c:
                    f['locals'].append(dict(name=k.name, type=self.type_of(k.at)[0], loc=self.loc(k.at.get(AT_LOCATION, b''))[0],
                                            depth=depth))
                elif k.tag == 0x0b:
                    walk(k, depth + 1)
        walk(d, 0)
        return f


# ---------------------------------------------------------------- printing

def fmt_class(c, out):
    out.append('### %s (size %s%s)' % (c['name'], '%#x' % c['size'] if c['size'] is not None else '?',
                                       ', copies in the two CUs disagree' if c['disagree'] else ''))
    out.append('')
    out.append('| off | member | type | note |')
    out.append('|---|---|---|---|')
    for b in c['bases']:
        out.append('| %s | (base) | %s | %s%s |' % ('%#x' % b['off'] if b['off'] is not None else '?', b['type'],
                                                  b['access'], ', size %#x' % b['size'] if b['size'] else ''))
    for m in c['members']:
        note = []
        if m['bits']:
            note.append('bitfield bit_offset %s bit_size %d' % (m['bits'][0], m['bits'][1]))
        if m['size'] and m['shape'][0] in ('struct', 'array'):
            note.append('size %#x' % m['size'])
        out.append('| %s | %s | `%s` | %s |' % ('%#x' % m['off'] if m['off'] is not None else '?', m['name'],
                                               m['type'], '; '.join(note)))
    out.append('')


def counts(dw):
    tags = collections.Counter(d.kind for d in dw.order)
    cls = dw.classes
    nmem = sum(len(c['members']) for c in cls.values())
    nbase = sum(len(c['bases']) for c in cls.values())
    nbits = sum(1 for c in cls.values() for m in c['members'] if m['bits'])
    game = [f for f in dw.funcs if f['cu'] and 'Lego Racers 2' in f['cu']]
    return dict(tags=dict(tags), cus=len(dw.cus), classes=len(cls), members=nmem, bases=nbase, bitfields=nbits,
                enums=len(dw.enums), arrays=tags.get('array', 0), funcs=len(dw.funcs), game_funcs=len(game),
                decl_only=len(set(n for n in dw.class_copies) - set(cls)),
                disagree=[c['name'] for c in cls.values() if c['disagree']])


def write_types(dw, path):
    c = counts(dw)
    L = ['# PS2 DWARF types (generated by tools/ps2/dwarf1.py, worker pt1)', '',
         'Source: the `.debug` section (DWARF v1, Metrowerks) of the user\'s PS2 ELF; derived facts only. '
         'Regenerate: `python tools/ps2/dwarf1.py`. Compare with our PDB: `python tools/ps2/dwarf1.py --diff` '
         '(notes/ps2_types_diff.md). Per-function lookup: `python tools/ps2/dossier.py 0xADDR`.', '',
         'Only two game files carry DWARF (Overlay\\Font.cpp, Overlay\\Loading Screens.cpp), so this is every type '
         'those two files could see: no member functions, no vtables. Offsets are PS2 offsets; PC and PS2 '
         'layouts agree for most classes (see the diff). Bitfield bit_offset is the raw DWARF v1 value '
         '(MW: bit position from the least significant bit; verified on cTexture / cBaseTexture).', '',
         '## Counts', '',
         '- %d compile units; %d classes/structs with members (%d data members, %d base records, %d bitfield '
         'members); %d named types seen only as declarations; %d enums; %d array types; %d functions with code '
         '(%d in the game files, the rest gcc_wrapper.c stubs).' % (
             c['cus'], c['classes'], c['members'], c['bases'], c['bitfields'], c['decl_only'], c['enums'], c['arrays'],
             c['funcs'], c['game_funcs']),
         '- Classes whose copies in the two game CUs differ: %s.' % (', '.join(c['disagree']) or 'none'), '']
    L += ['## Functions (parameters, locals, frame)', '',
          'frame = MW frame attribute (sp offset of the caller\'s frame, i.e. the frame size); locations raw: '
          '`reg N`, `sp+N`, `freg N` (FPU).', '']
    for f in dw.funcs:
        if not (f['cu'] and 'Lego Racers 2' in f['cu']):
            continue
        L.append('### %s  `%s`' % (f['name'], f['mangled']))
        L.append('')
        L.append('- file %s; PS2 %#x-%#x; returns `%s`; frame %s' % (os.path.basename(f['cu'].replace('\\', '/')),
                 f['lo'], f['hi'], f['ret'], '%#x' % f['frame'] if isinstance(f['frame'], int) else f['frame']))
        for p in f['params']:
            L.append('- param `%s %s` (%s)' % (p['type'], p['name'], p['loc']))
        for v in f['locals']:
            L.append('- local%s `%s %s` (%s)' % (' (block %d)' % v['depth'] if v['depth'] > 1 else '', v['type'], v['name'], v['loc']))
        if f['globals']:
            L.append('- globals referenced: ' + ', '.join(f['globals']))
        L.append('')
    L += ['## File-scope variables', '', '| name | type | kind | location | file |', '|---|---|---|---|---|']
    for g in dw.globals:
        L.append('| %s | `%s` | %s | %s | %s |' % (g['name'], g['type'], g['kind'], g['loc'], os.path.basename(g['cu'].replace('\\', '/'))))
    L += ['', '## Enums', '']
    for n in sorted(dw.enums, key=str.lower):
        e = dw.enums[n]
        L.append('- **%s**: %s' % (n, ', '.join('%s=%d' % kv for kv in e['vals'])))
    L += ['', '## Classes and structs (alphabetical)', '']
    for n in sorted(dw.classes, key=str.lower):
        fmt_class(dw.classes[n], L)
    open(path, 'w', encoding='utf-8').write('\n'.join(L) + '\n')
    return c


# ---------------------------------------------------------------- diff against our PDB

def load_classmap(path):
    """PS2 class -> [(our class, confidence)] from ps2_names_classes.tsv"""
    m = collections.defaultdict(list)
    for ln in open(path, encoding='utf-8'):
        f = ln.rstrip('\n').split('\t')
        if f[0] == 'our_class' or len(f) < 6:
            continue
        m[f[1]].append((f[0], f[5]))
    return m


def our_chain(T, t, off, base=0, depth=0):
    """[(name, type idx, start, size, cls)] of our members covering byte `off` of type t, outer to inner.
    Bases appear as '<Base>'. Stops at a primitive / pointer / array of primitives."""
    t = T.resolve(t)
    if depth > 12 or not T.is_class(t):
        return []
    for kind, ft, foff, nm in T.fields(t):
        if kind == 'vfptr':
            continue
        fs = T.size(ft) or 0
        if foff <= off < foff + max(fs, 1):
            lab = nm if kind == 'member' else '<%s>' % T.cname(ft)
            here = [(lab, ft, base + foff, fs, T.cname(t))]
            r = T.resolve(ft)
            if T.is_class(r):
                return here + our_chain(T, r, off - foff, base + foff, depth + 1)
            if isinstance(r, int) and T.rec[r]['k'] == 'LF_ARRAY':
                el = T.resolve(T.rec[r].get('el'))
                es = T.size(el) or 1
                if T.is_class(el):
                    i = (off - foff) // es
                    return here + our_chain(T, el, off - foff - i * es, base + foff + i * es, depth + 1)
            return here
    return []


def our_shape(T, t):
    r = T.resolve(t)
    if T.is_class(r):
        return ('struct', T.cname(r))
    if isinstance(r, int):
        rec = T.rec[r]
        if rec['k'] == 'LF_ARRAY':
            dims = []
            while isinstance(r, int) and T.rec[r]['k'] == 'LF_ARRAY':
                es = T.size(T.rec[r].get('el')) or 1
                dims.append((T.rec[r].get('len', 0)) // es)
                r = T.resolve(T.rec[r].get('el'))
            return ('array', tuple(dims), our_shape(T, r))
        if rec['k'] == 'LF_POINTER':
            return ('ptr',)
        if rec['k'] == 'LF_ENUM':
            return ('enum', rec.get('name'))
        if rec['k'] == 'LF_BITFIELD':
            return ('bitfield',)
        if rec['k'] in ('LF_PROCEDURE', 'LF_MFUNCTION'):
            return ('func',)
    c = T.cat(r)
    if c[0] == 'float':
        return ('float',)
    if c[0] == 'ptr':
        return ('ptr',)
    return ('int',)


def is_pad(T, entry):
    """our member is padding / an unknown byte blob: a name containing 'pad' or 'gap', or a byte array
    (char / unsigned char elements) named m_unk* / m_field* / m_data*"""
    name, ft = entry[0], entry[1]
    if not name:
        return False
    if re.search(r'pad|gap', name, re.I):
        return True
    sh = our_shape(T, ft)
    if sh[0] == 'array' and re.match(r'(m_)?(unk|field|data|bytes|raw)', name, re.I):
        el = T.resolve(ft)
        while isinstance(el, int) and T.rec[el]['k'] == 'LF_ARRAY':
            el = T.resolve(T.rec[el].get('el'))
        return (T.size(el) or 0) == 1
    return False


def shape_str(sh):
    if sh[0] == 'array':
        return shape_str(sh[2]) + ''.join('[%d]' % x for x in sh[1])
    if sh[0] in ('struct', 'enum'):
        return str(sh[1])
    return sh[0]


def norm(sh):
    """coarse kind for comparison: enum/bool/int all 'int'; nested arrays flattened to one dims tuple"""
    k = sh[0]
    if k in ('enum', 'bool', 'int'):
        return ('int',)
    if k == 'array':
        dims, el = tuple(sh[1]), sh[2]
        while el[0] == 'array':
            dims, el = dims + tuple(el[1]), el[2]
        return ('array', dims, norm(el))
    if k == 'struct':
        return ('struct',)
    return (k,)


def trust(n, pct):
    """the trust rule: >= 90% of the PS2 offsets agree, over at least 3 members"""
    if pct < 90:
        return ''
    return 'TRUSTED' if n >= 3 else 'agrees (under 3 members: not judged)'


MEMBER_HOOK = None   # a list: diff() appends (PS2 class, our class, conf, offset, PS2 member, status, our member)


def diff(dw, build, ta_json, classmap_path, out_path):
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    import json
    import typeaudit
    pdb = os.path.join(build, 'LEGORacers2.pdb')
    T = typeaudit.Types(typeaudit.dump(build, 't'))
    cmap = load_classmap(classmap_path)
    finds = json.load(open(ta_json)) if ta_json else []
    ta = collections.defaultdict(list)
    for f in finds:
        ta[f['cls']].append(f)

    def verdicts(chain, off, size, root):
        """typeaudit findings on any class of our chain over the PS2 member's byte range [off, off + size);
        with no chain (nothing of ours there / beyond our end) the root class's SIZE findings"""
        out = []
        size = max(size or 4, 1)

        def add(f):
            s = '%s/%s@%#x' % (f['sect'], f['tier'], f['off'])
            if s not in out:
                out.append(s)
        prev = 0  # start of the class declaring each chain level, root-relative
        # the object's own classes only (root, then bases down to the class declaring the top member); findings
        # on an embedded struct type (sVec3...) are about every use of that type, not this member
        for (nm, ft, start, msize, cls) in chain:
            lo = off - prev
            for f in ta.get(cls, []):
                if lo <= f['off'] < lo + size or f['off'] <= lo < f['off'] + 4:
                    add(f)
            if not nm.startswith('<'):
                break
            prev = start
        if not chain:
            for f in ta.get(root, []):
                if f['sect'] == 'SIZE' or off <= f['off'] < off + size:
                    add(f)
        return out

    rows = []      # per class summary
    detail = []
    unmapped = []
    for pname in sorted(dw.classes, key=str.lower):
        c = dw.classes[pname]
        ours = [(o, conf) for o, conf in cmap.get(pname, [])]
        if not ours and pname in T.byname:
            ours = [(pname, 'NAME')]
        ours = [(o, conf) for o, conf in ours if o in T.byname]
        if not ours:
            unmapped.append(pname)
            continue
        for oc, conf in ours:
            t = T.byname[oc]
            osize = T.size(t)
            mems = [m for m in c['members'] if m['off'] is not None]
            offs = collections.Counter(m['off'] for m in mems)
            n = agree = 0
            diffs = []
            seen = set()
            for m in mems:
                o = m['off']
                bitf = m['bits'] is not None or offs[o] > 1
                if o in seen:
                    continue
                seen.add(o)
                n += 1
                chain = our_chain(T, t, o)
                ps2_bytes = m['shape'][0] == 'array' and m['size'] and m['shape'][2] == ('int',) and \
                    m['type'].split('[')[0] in ('char', 'signed char', 'unsigned char')
                padded = bool(chain) and is_pad(T, chain[-1]) and not ps2_bytes
                starts = [x for x in chain if x[2] == o and not (is_pad(T, x) and not ps2_bytes)]
                # a base subobject starting here is not a member: compare against what is inside it
                starts = [x for x in starts if not x[0].startswith('<')] or starts
                if not chain or padded:
                    status = 'beyond' if osize is not None and o >= osize else 'none'
                    ourm = '(no member%s)' % (': in ' + chain[-1][0] if chain else '')
                elif starts:
                    status = 'start'
                    agree += 1
                    ourm = starts[0][0]
                else:
                    status = 'inside'
                    ourm = '%s+%#x' % (chain[-1][0], o - chain[-1][2])
                ps_sh = ('bitfield',) if bitf else m['shape']
                if MEMBER_HOOK is not None:   # tools/ps2/nametable.py collects every member pairing
                    MEMBER_HOOK.append((pname, oc, conf, o, m['name'], status, ourm if status == 'start' else ''))
                if status == 'start':
                    osh = our_shape(T, starts[0][1])
                    same = norm(ps_sh) == norm(osh) or (bitf and osh[0] in ('bitfield',))
                    # a PS2 struct member where ours starts a struct of the same size counts as the same shape
                    if not same and ps_sh[0] == 'struct' and osh[0] == 'struct':
                        same = True
                    if not same:
                        ourt = shape_str(osh)
                        names = [x for x in [m['name'] if not bitf else ', '.join(mm['name'] for mm in mems if mm['off'] == o)]]
                        diffs.append((o, names[0], m['type'] if not bitf else 'bitfields in ' + m['type'], 'shape', ourm, ourt,
                                      verdicts(chain, o, m['size'], oc)))
                    elif m['size'] and starts[0][3] and m['size'] != starts[0][3] and ps_sh[0] in ('struct', 'array'):
                        diffs.append((o, m['name'], m['type'], 'size %#x vs ours %#x' % (m['size'], starts[0][3]),
                                      ourm, '', verdicts(chain, o, m['size'], oc)))
                else:
                    ourt = shape_str(our_shape(T, chain[-1][1])) if status == 'inside' else ''
                    diffs.append((o, m['name'], m['type'], status, ourm, ourt, verdicts(chain, o, m['size'], oc)))
            bases = []
            for b in c['bases']:
                bo = [(T.cname(ft), off) for kind, ft, off, nm in T.fields(t) if kind == 'base']
                bases.append('%s@%s' % (b['type'], '%#x' % b['off'] if b['off'] is not None else '?'))
            pct = 100.0 * agree / n if n else 0
            sz = 'size %s/%s' % ('%#x' % c['size'] if c['size'] else '?', '%#x' % osize if osize else '?')
            rows.append((pname, oc, conf, n, agree, pct, sz, c['size'] == osize, ' '.join(bases),
                         ' '.join('%s@%#x' % bo for bo in [(T.cname(ft), off) for kind, ft, off, nm in T.fields(t) if kind == 'base'])))
            if diffs:
                detail.append((pname, oc, conf, pct, diffs, n))
    trusted = [r for r in rows if trust(r[3], r[5]) == 'TRUSTED']
    L = ['# PS2 DWARF layouts vs our PDB (generated by `python tools/ps2/dwarf1.py --diff`, worker pt1)', '',
         'Our side: %s (mtime %s), member layout from cvdump -t through tools/typeaudit.py. typeaudit findings: %s. '
         'Class pairing: ps2_names_classes.tsv (%s), then an exact-name fallback (conf NAME).' % (
             pdb, __import__('time').strftime('%Y-%m-%d %H:%M', __import__('time').localtime(os.path.getmtime(pdb))),
             ta_json or 'not given (no verdict column)', classmap_path), '',
         'agree = PS2 data members (one per distinct offset; a bitfield group counts once) at whose offset one of our '
         'members starts (at any nesting level, through bases and embedded structs). A member of ours named like a '
         'pad (`m_pad`, `m_unk`, `m_field`...) does not count. TRUSTED = agree >= 90% over at least 3 members: trust the PS2 layout of that '
         'class as a description of ours (names, types). Below 90% the pairing or our layout is doubtful.', '',
         'Statuses in the detail: shape (both start here, different kind: int/float/ptr/struct/array dims/bitfield), '
         'size (same kind, struct/array size differs), inside (the PS2 member starts inside one of ours), none (ours '
         'has nothing or only padding there), beyond (past our sizeof). typeaudit column: its findings (section/tier) '
         'on our declaring class at that offset; "no finding" means typeaudit lists no disagreement there, not "OK".', '',
         '## Summary', '',
         '- %d PS2 classes with members; %d paired with %d of our classes (%d pairings); %d unpaired.' % (
             len(dw.classes), len(set(r[0] for r in rows)), len(set(r[1] for r in rows)), len(rows), len(unmapped)),
         '- TRUSTED (>= 90%% agree over >= 3 members): %d pairings; not trusted: %d. Members compared %d, agreeing %d.' % (
             len(trusted), len(rows) - len(trusted), sum(r[3] for r in rows), sum(r[4] for r in rows)), '',
         '| PS2 class | our class | conf | agree | % | sizes PS2/ours | bases PS2 | bases ours | trust |',
         '|---|---|---|---|---|---|---|---|---|']
    for r in sorted(rows, key=lambda r: (-r[5], r[0])):
        L.append('| %s | %s | %s | %d/%d | %.0f | %s%s | %s | %s | %s |' % (
            r[0], r[1], r[2], r[4], r[3], r[5], r[6], '' if r[7] else ' (differ)', r[8], r[9],
            trust(r[3], r[5])))
    L += ['', '## Differing members', '']
    for pname, oc, conf, pct, diffs, n in sorted(detail, key=lambda d: (-d[3], d[0])):
        L.append('### %s -> %s (%s, %.0f%% agree of %d%s)' % (pname, oc, conf, pct, n, ', ' + trust(n, pct) if trust(n, pct) else ''))
        L.append('')
        L.append('| off | PS2 member | PS2 type | status | ours | our type | typeaudit |')
        L.append('|---|---|---|---|---|---|---|')
        for o, nm, ty, st, ourm, ourt, v in diffs:
            L.append('| %#x | %s | `%s` | %s | %s | %s | %s |' % (o, nm, ty, st, ourm, ourt, ', '.join(v) or 'no finding'))
        L.append('')
    L += ['## Unpaired PS2 classes', '', ', '.join(unmapped), '']
    open(out_path, 'w', encoding='utf-8').write('\n'.join(L) + '\n')
    return rows, detail, unmapped


def classmap_default():
    for p in (os.path.join(SHARED, 'notes', 'ps2_names_classes.tsv'),   # local copy (notes/.gitignore: ps2*)
              os.path.join(ROOT, 'build', 'ps1', 'ps2_names_classes.tsv'),
              os.path.join(SHARED, 'build', 'ps1', 'ps2_names_classes.tsv'),
              os.path.join(os.path.dirname(SHARED), 'lr2-wt', 'ps1', 'build', 'ps1', 'ps2_names_classes.tsv')):
        if os.path.exists(p):
            return p
    return None


# ---------------------------------------------------------------- line tables

def line_table(sec, off):
    """[(address, line)] of the .line table at byte `off`; the terminating line-0 row is dropped."""
    length, base = struct.unpack_from('<II', sec, off)
    rows = []
    for p in range(off + 8, off + length - 9, 10):
        line, _col, delta = struct.unpack_from('<IHI', sec, p)
        if line:
            rows.append((base + delta, line))
    return rows


def line_functions(dw):
    """{source file: [dict(name, lo, hi, first, last, rows)]} for every function CU with a line table, by address."""
    sec = next(s for s in dw.elf.sections if s.name == '.line')
    raw = dw.elf.data[sec.offset:sec.offset + sec.size]
    out = collections.defaultdict(list)
    for d in dw.order:
        if d.tag not in (0x06, 0x14) or d.cu is None or AT_STMT not in d.cu.at:
            continue
        rows = line_table(raw, d.cu.at[AT_STMT])
        if not rows:
            continue
        mg = d.at.get(MW_MANGLED, d.name)
        m = re.search(r'__(\d+)', mg or '')
        cls = mg[m.end():m.end() + int(m.group(1))] if m else ''
        short = {'__ct': cls, '__dt': '~' + cls}.get(d.name, d.name)
        out[d.cu.name].append(dict(name='%s::%s' % (cls, short) if cls else short,
                                   lo=d.cu.at.get(AT_LOWPC), hi=d.cu.at.get(AT_HIGHPC),
                                   first=min(l for _a, l in rows), last=max(l for _a, l in rows), rows=rows))
    for v in out.values():
        v.sort(key=lambda f: f['lo'])
    return out


def print_lines(dw, show_rows):
    for path, funcs in sorted(line_functions(dw).items()):
        if 'Lego Racers 2' not in path:
            continue
        print(path.split('\\')[-1])
        print('  %-10s %5s %5s %5s %5s  %s' % ('address', 'first', 'last', 'span', 'gap', 'function'))
        prev = 0
        for f in funcs:
            print('  %#-10x %5d %5d %5d %5d  %s' % (f['lo'], f['first'], f['last'], f['last'] - f['first'] + 1,
                                                    f['first'] - prev, f['name']))
            prev = f['last']
            if show_rows:
                seq = []
                for _a, l in f['rows']:
                    if not seq or seq[-1] != l:
                        seq.append(l)
                print('             ' + ' '.join(map(str, seq)))


def selftest():
    rows = [(10, 0), (12, 8), (0, 16)]
    body = b''.join(struct.pack('<IHI', l, 0xffff, d) for l, d in rows)
    sec = b'xx' + struct.pack('<II', 8 + len(body), 0x1000) + body
    got = line_table(sec, 2)
    assert got == [(0x1000, 10), (0x1008, 12)], got
    print('dwarf1 selftest OK')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--elf', default=ELF)
    ap.add_argument('--out')
    ap.add_argument('--show', nargs='+')
    ap.add_argument('--counts', action='store_true')
    ap.add_argument('--diff', action='store_true')
    ap.add_argument('--build', default=os.path.join(ROOT, 'build'))
    ap.add_argument('--typeaudit-json', help='typeaudit.py --json output for the same build (else it is run)')
    ap.add_argument('--no-typeaudit', action='store_true')
    ap.add_argument('--classmap', default=None, help='ps2_names_classes.tsv (default: build/ps1, then ps1\'s tree)')
    ap.add_argument('--lines', action='store_true')
    ap.add_argument('--rows', action='store_true', help='with --lines: each function\'s line sequence in code order')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        selftest()
        return
    dw = Dwarf(a.elf)
    if a.lines:
        print_lines(dw, a.rows)
        return
    if a.show:
        for n in a.show:
            if n in dw.classes:
                L = []
                fmt_class(dw.classes[n], L)
                print('\n'.join(L))
            elif n in dw.enums:
                print(n, dw.enums[n]['vals'])
            else:
                print(n, 'not found')
        return
    if a.counts:
        c = counts(dw)
        for k, v in c.items():
            print(k, v)
        for w in dw.warnings[:40]:
            print('WARNING', w)
        return
    if a.diff:
        cm = a.classmap or classmap_default()
        if not cm:
            sys.exit('no ps2_names_classes.tsv: run python tools/ps2/ps2report.py (see notes/ps2_names.md) or pass --classmap')
        taj = a.typeaudit_json
        if not taj and not a.no_typeaudit:
            taj = os.path.join(a.build, 'typeaudit', 'pt1_findings.json')
            pdb = os.path.join(a.build, 'LEGORacers2.pdb')
            if not os.path.exists(taj) or os.path.getmtime(taj) < os.path.getmtime(pdb):
                print('running typeaudit --json (1-2 min) ...', file=sys.stderr)
                import subprocess
                subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'typeaudit.py'), '--build', a.build,
                                '--json', taj], check=True, stdout=subprocess.DEVNULL)
        out = a.out or os.path.join(a.build, 'ps2_types_diff.md')
        rows, detail, unm = diff(dw, a.build, taj, cm, out)
        print('pairings %d, trusted %d, with differing members %d, unpaired PS2 classes %d -> %s' % (
            len(rows), sum(1 for r in rows if trust(r[3], r[5]) == 'TRUSTED'), len(detail), len(unm), out))
        return
    out = a.out or os.path.join(SHARED, 'notes', 'ps2_types.md')
    c = write_types(dw, out)
    print('classes %d members %d bases %d bitfields %d enums %d arrays %d funcs %d (game %d) -> %s' % (
        c['classes'], c['members'], c['bases'], c['bitfields'], c['enums'], c['arrays'], c['funcs'], c['game_funcs'], out))
    for w in dw.warnings[:20]:
        print('WARNING', w)


if __name__ == '__main__':
    main()
