#!/usr/bin/env python
"""typeaudit.py - member types and struct sizes the ORIGINAL implies, against our headers (worker ta1).

  python tools/typeaudit.py [--build DIR] [--out notes/typeaudit_report.md] [--json FILE]
  python tools/typeaudit.py --fn 0xADDR [--build DIR]          # every event of one original function
  python tools/typeaudit.py --field CLASS+0xOFF [--build DIR]  # every event that lands on one of our fields
  python tools/typeaudit.py --validate [--build DIR]            # the known 2026-11-17 cases (run on a PRE-FIX build)

Needs a finished tools/cmp.sh in --build (LEGORacers2.exe, .pdb, reccmp.json). Runs cvdump -t/-s/-g on the PDB
(cached in DIR/typeaudit/, keyed by the PDB's mtime). ~1-2 min.

ORIGINAL side - one forward dataflow per original function (basic blocks, values met at joins: equal or dropped;
eax/ecx/edx killed at calls; esp/ebp tracked as entry-relative stack offsets, callee `ret N` read from the callee).
Typed roots (all from OUR PDB, through reccmp's pairing orig <-> ours):
  * `this` (ecx at entry) of a paired ThisCall function; stack arguments typed pointer-to-class;
  * eax after a call to a paired function returning pointer-to-class;
  * a load of a member our PDB types as pointer-to-class;
  * absolute addresses inside a global we know (annotated `// GLOBAL:` or named g_unk0x<orig address>, plus the
    cGameManager object at 0x5543f8): its type from the PDB;
  * `lea ecx,[esp+K]` + a call to a paired T:: ThisCall method (or a T* argument) = a stack object of type T at K
    (second pass types the frame accesses inside it).
Events per (root class, offset): x87 memory operand (f4 / f8 float / double; fi2 / fi4 integer fild / fist),
movsx / movzx (sx1 zx1 sx2 zx2), integer arithmetic / compare on the member or on a value loaded from it (int),
loaded value dereferenced (ptr) or used as a scaled index (int), immediate stores (float-looking bit pattern = fimm,
other non-zero = iimm, image address = pimm), plain mov loads / stores (width only), indirect call through the
member (fptr), lea of the member, a member function of class D called on it / a D* argument (emb D), pointer
walks (a pointer met at a loop header with offsets K apart = stride K), scaled index accesses (stride = scale x
the index register's tracked multiplier), rep movs / stos lengths, mov copies member -> member (copy links),
and member values passed to a paired callee whose OUR parameter type is float / int / pointer (weak arg* events).
Sizes: `push N; call operator new` then a paired ctor on the result (or vptr stores on it), the element size given
to `vector constructor iterator`, the slot-20 size getter, whole-object rep movs, a pointer walk over a class
(stride = sizeof), stack objects closer together than our sizeof (and not our member at that offset).

OUR side: cvdump -t of our PDB, flattened to leaves: each (class, offset) -> the member chain down to a primitive /
pointer leaf, with every enclosing array (element size, count). Events aggregate on the innermost DECLARING struct
and the member's offset in it (cGameManager +0x80d4 and sFoo* walks all land on the struct that declares the field).

Verdicts per field (only fields with at least one disagreement are listed):
  SIZE       new / vector-ctor / getter / rep-copy / stride / stack-frame size != our sizeof; access past our end
  FLOAT-INT  x87 or float immediates on a field we hold as integer / pointer, or integer use of a float field
  WIDTH      narrow access to a wide field (stores / extends, not `test byte`) or wide access to a narrow field;
             access inside a scalar (offset not at the field start)
  SIGN       movsx on unsigned / movzx on signed, unanimous
  ARRAY      a stride / scaled index over a field we hold as a scalar, or with a stride != our element size
  EMBED      a D member function called on an offset where our layout has no D subobject
  UNDECLARED typed evidence in a gap of our layout or inside a padding array (count only, at the end)
Tier: CONFIRMED = some evidence instruction is on an orig-only line of reccmp's diff (our code really differs there);
MATCHED = all evidence instructions are aligned with ours (our source already produces that access: a cast, a union,
or a misattribution) - demoted; UNPAIRED = only from functions we have not decompiled.
Impact = number of functions below 100% (or unpaired) whose evidence supports the verdict.
Clean-room: the report prints addresses, offsets, types and counts only.
"""
import argparse
import collections
import csv
import json
import os
import re
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import inlsites as IS  # noqa: E402  (Image, decode, load_orig_funcs, SHARED)

EXE = IS.EXE
GAME_END = IS.GAME_END
OP_NEW = 0x4a4190
VEC_CTOR = 0x401020
ALLOCA = 0x51a060
GM_ADDR, GM_CLASS = 0x5543f8, 'cGameManager'

# ------------------------------------------------------------------------------------------------ our types

PRIM = {
    'T_REAL32': ('float', 4, None), 'T_REAL64': ('double', 8, None), 'T_REAL80': ('double', 10, None),
    'T_INT4': ('int', 4, True), 'T_LONG': ('int', 4, True), 'T_UINT4': ('int', 4, False), 'T_ULONG': ('int', 4, False),
    'T_SHORT': ('int', 2, True), 'T_USHORT': ('int', 2, False), 'T_INT2': ('int', 2, True), 'T_UINT2': ('int', 2, False),
    'T_WCHAR': ('int', 2, False),
    'T_CHAR': ('int', 1, True), 'T_RCHAR': ('int', 1, True), 'T_UCHAR': ('int', 1, False), 'T_INT1': ('int', 1, True),
    'T_UINT1': ('int', 1, False), 'T_BOOL08': ('int', 1, False),
    'T_QUAD': ('int', 8, True), 'T_UQUAD': ('int', 8, False), 'T_INT8': ('int', 8, True), 'T_UINT8': ('int', 8, False),
    'T_HRESULT': ('int', 4, True), 'T_VOID': ('void', 0, None), 'T_NOTYPE': ('void', 0, None),
}


def tok(s):
    """'T_INT4(0074)' -> 'T_INT4'; '0x1234' -> int"""
    s = s.strip().rstrip(',')
    if s.startswith('0x'):
        return int(s, 16)
    m = re.match(r'(T_\w+)', s)
    return m.group(1) if m else s


class Types:
    def __init__(self, path):
        self.rec = {}       # idx -> dict
        self.byname = {}    # class name -> defining idx
        self.allsizes = {}  # class name -> every size defined under that name (ODR check)
        self._parse(path)
        self._size = {}

    def _parse(self, path):
        cur = None
        r = None
        pend = None
        for line in open(path, encoding='utf-8', errors='replace'):
            m = re.match(r'^0x([0-9a-f]+) : Length = \d+, Leaf = 0x[0-9a-f]+ (\w+)', line)
            if m:
                cur = int(m.group(1), 16)
                r = {'k': m.group(2)}
                self.rec[cur] = r
                if r['k'] == 'LF_FIELDLIST':
                    r['f'] = []
                if r['k'] == 'LF_ARGLIST':
                    r['a'] = []
                pend = None
                continue
            if r is None:
                continue
            k = r['k']
            if k in ('LF_CLASS', 'LF_STRUCTURE', 'LF_UNION'):
                m = re.search(r'field list type 0x([0-9a-f]+)', line)
                if m:
                    r['fl'] = int(m.group(1), 16)
                    r['fwd'] = 'FORWARD REF' in line
                m = re.search(r'Size = (?:\(LF_\w+\) )?(\d+)\s*,\s*class name = ([^,]+),', line)
                if m:
                    r['size'], r['name'] = int(m.group(1)), m.group(2).strip()
                    if not r.get('fwd'):
                        self.byname[r['name']] = cur
                        self.allsizes.setdefault(r['name'], set()).add(r['size'])
            elif k == 'LF_POINTER':
                m = re.search(r'Element type : (\S+)', line)
                if m:
                    r['el'] = tok(m.group(1))
                if 'Reference' in line:
                    r['ref'] = True
            elif k == 'LF_ARRAY':
                m = re.search(r'Element type = (\S+)', line)
                if m:
                    r['el'] = tok(m.group(1))
                m = re.search(r'length = (?:\(LF_\w+\) )?(\d+)', line)
                if m:
                    r['len'] = int(m.group(1))
            elif k == 'LF_MODIFIER':
                m = re.search(r'modifies type (\S+)', line)
                if m:
                    r['el'] = tok(m.group(1))
            elif k == 'LF_ENUM':
                m = re.search(r'type = (T_\w+)', line)
                if m:
                    r['el'] = m.group(1)
                m = re.search(r'enum name = ([^,]+),', line)
                if m:
                    r['name'] = m.group(1).strip()
            elif k == 'LF_BITFIELD':
                m = re.search(r'Type = (\S+)', line)
                if m:
                    r['el'] = tok(m.group(1))
            elif k in ('LF_MFUNCTION', 'LF_PROCEDURE'):
                m = re.search(r'Return type = (\S+)', line)
                if m:
                    r['ret'] = tok(m.group(1))
                m = re.search(r'This type = (\S+)', line)
                if m:
                    r['this'] = tok(m.group(1))
                m = re.search(r'Call type = ([\w ]+)', line)
                if m:
                    r['cc'] = m.group(1).strip()
                m = re.search(r'Arg list type = (0x[0-9a-fA-F]+)', line)
                if m:
                    r['args'] = int(m.group(1), 16)
            elif k == 'LF_ARGLIST':
                m = re.search(r'list\[\d+\] = (\S+)', line)
                if m:
                    r['a'].append(tok(m.group(1)))
            elif k == 'LF_FIELDLIST':
                m = re.search(r'= LF_BCLASS, \w+, type = (\S+), offset = (?:\(LF_\w+\) )?(\d+)', line)
                if m:
                    r['f'].append(('base', tok(m.group(1)), int(m.group(2)), None))
                m = re.search(r'= LF_MEMBER, \w+, type = (\S+), offset = (?:\(LF_\w+\) )?(\d+)', line)
                if m:
                    pend = (tok(m.group(1)), int(m.group(2)))
                    continue
                m = re.search(r"member name = '([^']*)'", line)
                if m and pend:
                    r['f'].append(('member', pend[0], pend[1], m.group(1)))
                    pend = None
                if 'LF_VFUNCTAB' in line:
                    r['f'].append(('vfptr', None, 0, None))

    def resolve(self, t):
        """strip modifiers, resolve forward refs"""
        for _ in range(8):
            if isinstance(t, str):
                return t
            r = self.rec.get(t)
            if r is None:
                return None
            if r['k'] == 'LF_MODIFIER':
                t = r.get('el')
                continue
            if r['k'] in ('LF_CLASS', 'LF_STRUCTURE', 'LF_UNION') and r.get('fwd'):
                d = self.byname.get(r.get('name'))
                return d
            return t
        return None

    def size(self, t):
        t = self.resolve(t)
        if t is None:
            return 0
        if isinstance(t, str):
            if t.startswith('T_32P'):
                return 4
            return PRIM.get(t, ('?', 4, None))[1]
        r = self.rec[t]
        k = r['k']
        if k in ('LF_CLASS', 'LF_STRUCTURE', 'LF_UNION'):
            return r.get('size', 0)
        if k == 'LF_POINTER':
            return 4
        if k == 'LF_ARRAY':
            return r.get('len', 0)
        if k in ('LF_ENUM', 'LF_BITFIELD'):
            return self.size(r.get('el'))
        return 0

    def is_class(self, t):
        t = self.resolve(t)
        return isinstance(t, int) and self.rec[t]['k'] in ('LF_CLASS', 'LF_STRUCTURE', 'LF_UNION')

    def cname(self, t):
        t = self.resolve(t)
        return self.rec[t].get('name') if isinstance(t, int) else None

    def pointee_class(self, t):
        """pointer / reference to a class -> class name"""
        t = self.resolve(t)
        if isinstance(t, str) or t is None:
            return None
        r = self.rec[t]
        if r['k'] != 'LF_POINTER':
            return None
        e = self.resolve(r.get('el'))
        if isinstance(e, int) and self.rec[e]['k'] in ('LF_CLASS', 'LF_STRUCTURE', 'LF_UNION'):
            return self.rec[e].get('name')
        return None

    def cat(self, t):
        """-> (cat, size, signed, tname) of a scalar type"""
        t = self.resolve(t)
        if t is None:
            return ('?', 0, None, '?')
        if isinstance(t, str):
            if t.startswith('T_32P'):
                return ('ptr', 4, None, t)
            c, s, sg = PRIM.get(t, ('?', 4, None))
            return (c, s, sg, t.replace('T_', '').lower())
        r = self.rec[t]
        k = r['k']
        if k == 'LF_POINTER':
            e = self.resolve(r.get('el'))
            nm = self.cname(e) if isinstance(e, int) else (e.replace('T_', '').lower() if isinstance(e, str) else '?')
            return ('ptr', 4, None, '%s*' % (nm or 'T'))
        if k == 'LF_ENUM':
            c = self.cat(r.get('el'))
            return (c[0], c[1], c[2], 'enum ' + str(r.get('name')))
        if k == 'LF_BITFIELD':
            c = self.cat(r.get('el'))
            return (c[0], c[1], c[2], c[3] + ':bits')
        if k in ('LF_CLASS', 'LF_STRUCTURE', 'LF_UNION'):
            return ('class', r.get('size', 0), None, r.get('name'))
        if k == 'LF_ARRAY':
            return ('array', r.get('len', 0), None, 'array')
        return ('?', 0, None, k)

    def fields(self, t):
        t = self.resolve(t)
        r = self.rec.get(t) if isinstance(t, int) else None
        if not r or 'fl' not in r:
            return []
        return self.rec.get(r['fl'], {}).get('f', [])

    def has_vfptr(self, t):
        for kind, ft, off, nm in self.fields(t):
            if kind == 'vfptr':
                return True
            if kind == 'base' and off == 0 and self.has_vfptr(ft):
                return True
        return False

    def leaf(self, t, off, decl=None, dstart=0, path='', arrays=()):
        """our leaf covering byte `off` of type t. -> dict:
        kind: 'leaf' | 'gap' | 'beyond' | 'vfptr'; decl: innermost declaring class; doff: leaf start in decl;
        mstart: member start in decl (array start for arrays); start: leaf start relative to the root;
        cat/size/signed/tname of the leaf; arrays: [(root-relative start, elem size, count)]; path: member chain."""
        t = self.resolve(t)
        if t is None:
            return {'kind': 'gap', 'decl': decl, 'doff': off, 'start': dstart + off, 'path': path, 'arrays': arrays}
        if self.is_class(t):
            name = self.cname(t)
            sz = self.size(t)
            if off >= sz or off < 0:
                return {'kind': 'beyond', 'decl': name, 'doff': off, 'size': sz, 'start': dstart + off,
                        'path': path, 'arrays': arrays}
            best = None
            for kind, ft, foff, nm in self.fields(t):
                if kind == 'vfptr':
                    if off < 4 and not any(k == 'base' and o == 0 for k, _, o, _ in self.fields(t)):
                        return {'kind': 'vfptr', 'decl': name, 'doff': 0, 'mstart': 0, 'start': dstart,
                                'cat': 'ptr', 'size': 4, 'signed': None, 'tname': 'vfptr', 'path': path + '.vfptr',
                                'arrays': arrays}
                    continue
                fs = self.size(ft)
                if foff <= off < foff + max(fs, 1):
                    if best is None or (kind == 'member' and best[0] == 'base'):
                        best = (kind, ft, foff, nm)
            if best is None:
                return {'kind': 'gap', 'decl': name, 'doff': off, 'start': dstart + off, 'path': path,
                        'arrays': arrays, 'csize': sz}
            kind, ft, foff, nm = best
            sub = path + ('.' + nm if nm else '.<' + str(self.cname(ft)) + '>')
            res = self.leaf(ft, off - foff, name, dstart + foff, sub, arrays)
            if res.get('decl') is None or res.get('decl') == '<prim>':
                res['decl'] = name
                res['doff'] = foff + res.get('rel', 0)
                res['mstart'] = foff
                res['mname'] = nm
            return res
        r = self.rec.get(t) if isinstance(t, int) else None
        if r and r['k'] == 'LF_ARRAY':
            es = self.size(r.get('el')) or 1
            n = r.get('len', 0) // es if es else 0
            i = min(off // es, max(n - 1, 0))
            res = self.leaf(r.get('el'), off - i * es, None, dstart + i * es, path + '[%d]' % i,
                            arrays + ((dstart, es, n),))
            if res.get('decl') is None:
                # primitive array: the declaring struct is our caller; key on the array start
                res['decl'] = '<prim>'
                res['rel'] = 0
                res['inelem'] = off - i * es
            return res
        c = self.cat(t)
        return {'kind': 'leaf', 'decl': None, 'rel': 0, 'cat': c[0], 'size': c[1], 'signed': c[2], 'tname': c[3],
                'start': dstart, 'inleaf': off, 'path': path, 'arrays': arrays}

    def flatten(self, t, depth=0):
        """[(offset, class name)] of t and every class-typed subobject"""
        out = []
        t = self.resolve(t)
        if not self.is_class(t) or depth > 12:
            return out
        out.append((0, self.cname(t)))
        for kind, ft, off, nm in self.fields(t):
            if kind == 'vfptr':
                continue
            r = self.resolve(ft)
            if isinstance(r, int) and self.rec[r]['k'] == 'LF_ARRAY':
                el = r
                n = 0
                while isinstance(el, int) and self.rec[el]['k'] == 'LF_ARRAY':
                    el = self.resolve(self.rec[el].get('el'))
                if self.is_class(el):
                    es = self.size(el)
                    cnt = self.size(r) // es if es else 0
                    for i in range(min(cnt, 64)):
                        out += [(off + i * es + o, c) for o, c in self.flatten(el, depth + 1)]
                continue
            out += [(off + o, c) for o, c in self.flatten(r, depth + 1)]
        return out


# ------------------------------------------------------------------------------------------------ pdb dumps

def cvdump():
    return os.path.join(os.path.dirname(__import__('reccmp').__file__), 'bin', 'cvdump.exe')


def dump(build, flag):
    pdb = os.path.join(build, 'LEGORacers2.pdb')
    d = os.path.join(build, 'typeaudit')
    os.makedirs(d, exist_ok=True)
    p = os.path.join(d, 'cv%s.txt' % flag)
    if not os.path.exists(p) or os.path.getmtime(p) < os.path.getmtime(pdb):
        with open(p, 'w') as f:
            subprocess.run([cvdump(), '-' + flag, pdb], stdout=f, check=True)
    return p


def our_sections(build):
    d = open(os.path.join(build, 'LEGORacers2.exe'), 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    n = struct.unpack_from('<H', d, pe + 6)[0]
    osz = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    o = pe + 24 + osz
    out = []
    for i in range(n):
        out.append(base + struct.unpack_from('<I', d, o + 12)[0])
        o += 40
    return out


def load_procs(path, secs):
    """our VA -> (type idx, name)"""
    out = {}
    for ln in open(path, encoding='utf-8', errors='replace'):
        m = re.search(r'S_[GL]PROC32: \[([0-9A-F]{4}):([0-9A-F]{8})\], Cb: [0-9A-F]+, Type:\s+(\S+), (.+)$', ln)
        if m:
            va = secs[int(m.group(1), 16) - 1] + int(m.group(2), 16)
            out[va] = (tok(m.group(3)), m.group(4).strip())
    return out


def load_globals(path, secs, types):
    """name -> (our VA, type)"""
    out = {}
    for ln in open(path, encoding='utf-8', errors='replace'):
        m = re.search(r'S_[GL]DATA32: \[([0-9A-F]{4}):([0-9A-F]{8})\], Type:\s+(\S+), (\S+)\s*$', ln)
        if m:
            sec = int(m.group(1), 16)
            if sec - 1 < len(secs):
                out[m.group(4)] = (secs[sec - 1] + int(m.group(2), 16), tok(m.group(3)))
    return out


def annotated_globals(src):
    """orig address -> our name, from `// GLOBAL: LEGORACERS2 0x...` annotations"""
    out = {}
    for dp, dn, fn in os.walk(src):
        for f in fn:
            if not f.endswith(('.cpp', '.h')):
                continue
            lines = open(os.path.join(dp, f), encoding='utf-8', errors='replace').read().split('\n')
            for i, ln in enumerate(lines):
                m = re.match(r'\s*//\s*GLOBAL:\s*LEGORACERS2\s+(0x[0-9a-fA-F]+)', ln)
                if m and i + 1 < len(lines):
                    nxt = lines[i + 1]
                    mm = re.search(r'([A-Za-z_]\w*(?:::\w+)*)\s*(?:\[[^\]]*\]\s*)*(?:=|;|\()', nxt)
                    if mm:
                        out[int(m.group(1), 16)] = mm.group(1).split('::')[-1]
    return out


# ------------------------------------------------------------------------------------------------ original side

X87F = {'fld', 'fst', 'fstp', 'fadd', 'fsub', 'fsubr', 'fmul', 'fdiv', 'fdivr', 'fcom', 'fcomp'}
X87I = {'fild', 'fist', 'fistp', 'fiadd', 'fisub', 'fisubr', 'fimul', 'fidiv', 'fidivr', 'ficom', 'ficomp'}
INTOPS = {'add', 'sub', 'cmp', 'and', 'or', 'xor', 'inc', 'dec', 'neg', 'not', 'imul', 'mul', 'idiv', 'div',
          'shl', 'sal', 'shr', 'sar', 'adc', 'sbb', 'test'}
REGS = ('ax', 'cx', 'dx', 'bx', 'sp', 'bp', 'si', 'di')


def floaty(v):
    v &= 0xffffffff
    if v == 0 or 0x400000 <= v < 0x800000:
        return False
    e = (v >> 23) & 0xff
    if e == 0 or e == 0xff:
        return False
    f = abs(struct.unpack('<f', struct.pack('<I', v))[0])
    if v in (0x7f7fffff, 0xff7fffff):   # +-FLT_MAX
        return True
    return 1e-8 <= f <= 1e9 and v >= 0x2e000000


def image_addr(v):
    return 0x401000 <= (v & 0xffffffff) < 0x800000


def ret_n(img, addr, size, cache):
    if addr in cache:
        return cache[addr]
    n = None
    try:
        for a, s, m, ops in IS.decode(img, addr, min(size or 0x400, 0x4000)):
            if m == 'ret':
                n = ops[0][1] if ops else 0
                break
    except Exception:
        pass
    cache[addr] = n
    return n


class Ctx:
    """everything the per-function analysis needs"""
    pass


def J(a, b, loop):
    """meet of two abstract values"""
    if a == b:
        return a
    if a is None or b is None:
        return None
    if loop and a[0] in ('o', 's') and b[0] in ('o', 's') and a[1] == b[1]:
        # only a pointer that was really stepped (add / sub / lea r,[r+K] / rep) becomes a walk
        stepped = [v for v in (a, b) if v[0] == 's' or (isinstance(v[3], tuple) and v[3][0] == 'step')]
        if not stepped:
            return None
        if any(v[0] == 'o' and isinstance(v[3], tuple) and v[3][0] == 'idx' for v in (a, b)):
            return None   # a walk from an unknown element: its offsets are not known
        entry = [v for v in (a, b) if v not in stepped]
        k = abs(a[2] - b[2])
        ka = a[3] if a[0] == 's' else 0
        kb = b[3] if b[0] == 's' else 0
        ks = [x for x in (k, ka, kb) if x]
        if not ks:
            return None
        g = ks[0]
        for x in ks[1:]:
            if x % g and g % x:
                return None
            g = min(g, x)
        if g > 0x4000:
            return None
        return ('s', a[1], entry[0][2] if entry else min(a[2], b[2]), g)
    return None


def meet(sa, sb, loop):
    if sa is None:
        return sb
    if sb is None:
        return sa
    ra, ka, ea = sa
    rb, kb, eb = sb
    r = {}
    for k in ra:
        if k in rb:
            v = J(ra[k], rb[k], loop)
            if v is not None:
                r[k] = v
    k2 = {}
    for k in ka:
        if k in kb:
            v = J(ka[k], kb[k], loop)
            if v is not None:
                k2[k] = v
    e = ea if ea == eb else None
    return (r, k2, e)


class FnScan:
    def __init__(self, ctx, addr, size, proc):
        self.c = ctx
        self.addr = addr
        self.size = size
        self.proc = proc     # our proc type record or None
        self.ev = []         # (cls, off, kind, size, ins_addr, extra)
        self.links = []      # ((cls, off), (cls, off), ins_addr)
        self.sizes = []      # (cls, N, how, ins_addr)
        self.stackobjs = {}  # slot -> class
        self.typed_stack = {}
        self.rec = False

    # ---- values: ('o', cls, off, src) ('s', cls, off, K) ('sp', d) ('ld', loc, size, sx) ('imm', v)
    #              ('new', N) ('ix', K, src)
    def gval(self, v):
        """an absolute address -> value"""
        g = self.c.global_at(v)
        if g:
            return ('o', g[0], g[1], None)
        return ('imm', v)

    def addr_of(self, st, op):
        """memory operand -> location: ('f', cls, off, stride, src) | ('slot', d) | None; may record deref / index evidence"""
        regs, stk, esp = st
        _, size, b, x, sc, disp = op
        bv = regs.get(b) if b else None
        if b == 'sp':
            bv = ('sp', esp) if esp is not None else None
        xv = regs.get(x) if x else None
        stride = None
        known = False
        if x:
            mult = 1
            if xv and xv[0] == 'ix':
                mult = xv[1]
                known = True
                if xv[2] is not None:
                    self.e(xv[2], 'iidx', 4)
            elif xv and xv[0] == 'ld':
                self.e(xv[1], 'iidx', 4)
            elif xv and xv[0] in ('o', 's', 'sp'):
                # pointer in the index slot: swap roles if the base is an index
                if bv is None or bv[0] in ('ix', 'ld', 'imm'):
                    bv, xv = xv, bv
                    mult = 1
            stride = sc * mult if mult else None
        if b is None and not x:
            g = self.c.global_at(disp)
            if g:
                return ('f', g[0], g[1], None, None)
            if self.c.img.kind(disp) == 'ro':
                return ('ro', disp)
            return None
        if b is None and x:
            g = self.c.global_at(disp)
            if g and stride and stride > 1:
                return ('f', g[0], g[1], stride, known)
            return None
        if bv is None:
            return None
        if bv[0] == 'o':
            if bv[3] is not None and bv[3][0] not in ('step', 'idx'):
                self.e(bv[3], 'ptr', 4)
            return ('f', bv[1], bv[2] + disp, stride if (x and stride and stride > 1) else None, known)
        if bv[0] == 's':
            return ('f', bv[1], bv[2] + disp, bv[3], True)
        if bv[0] == 'sp':
            if x:
                return None
            d = bv[1] + disp
            t = self.c_stack(d)
            if t:
                return ('f', t[0], t[1], None, None)
            return ('slot', d)
        if bv[0] == 'ld':
            self.e(bv[1], 'ptr', 4)
            return None
        if bv[0] == 'ix' and bv[2] is not None:
            self.e(bv[2], 'iidx', 4)
        return None

    def c_stack(self, d):
        for s, (cls, n) in self.typed_stack.items():
            if s <= d < s + n:
                return (cls, d - s)
        return None

    def e(self, loc, kind, size, extra=None):
        if self.rec and loc:
            self.ev.append((loc[0], loc[1], kind, size, self.ia, extra))

    def ef(self, f, kind, size, extra=None):
        """event on a field location from addr_of"""
        if f and f[0] == 'f':
            self.e((f[1], f[2]), kind, size, extra)

    def load(self, st, f, size, sx=None):
        if f is None:
            return None
        if f[0] == 'ro':
            d = self.c.img.read(f[1], 4)
            return ('imm', struct.unpack('<I', d)[0]) if size == 4 and len(d) == 4 else None
        if f[0] == 'slot':
            return st[1].get(f[1])
        loc = (f[1], f[2])
        if size == 4:
            pc = self.c.ptr_class(loc)
            if pc:
                return ('o', pc, 0, loc)
        return ('ld', loc, size, sx)

    def run_block(self, ins, st):
        regs = dict(st[0])
        stk = dict(st[1])
        esp = st[2]
        npend = regs.pop('#npend', ('imm', 0))[1] if '#npend' in regs else 0
        c = self.c
        for (a, sz, m, ops) in ins:
            self.ia = a
            S = (regs, stk, esp)
            n = len(ops)
            o0 = ops[0] if n > 0 else None
            o1 = ops[1] if n > 1 else None
            mem = [o for o in ops if o[0] == 'm']
            f = self.addr_of(S, mem[0]) if mem and m not in ('lea', 'nop') else None
            if f and f[0] == 'f' and m not in ('lea',):
                if f[3]:
                    self.e((f[1], f[2]), 'stride' if f[4] else 'ustride', mem[0][1], f[3])

            def W(r, v):
                if r[0] == 'r' and r[1] in REGS:
                    if r[2] == 4:
                        if v is None:
                            regs.pop(r[1], None)
                        else:
                            regs[r[1]] = v
                    else:
                        regs.pop(r[1], None)

            def R(o):
                if o[0] == 'r' and o[2] == 4:
                    if o[1] == 'sp':
                        return ('sp', esp) if esp is not None else None
                    return regs.get(o[1])
                if o[0] == 'i':
                    return self.gval(o[1])
                return None

            if m in X87F or m in X87I:
                if f:
                    if m in X87F:
                        k = 'f4' if mem[0][1] == 4 else ('f8' if mem[0][1] == 8 else 'f10')
                    else:
                        k = 'fi%d' % mem[0][1]
                    if f[0] == 'f':
                        self.e((f[1], f[2]), k, mem[0][1], m)
                    elif f[0] == 'slot':
                        stk.pop(f[1], None)
                    if m in ('fst', 'fstp', 'fist', 'fistp') and f[0] == 'slot':
                        stk[f[1]] = ('x87', k)
                continue
            if m == 'mov':
                if o0[0] == 'm':
                    if o1[0] == 'i':
                        v = o1[1] & 0xffffffff
                        if o0[1] == 4:
                            k = 'fimm' if floaty(v) else ('pimm' if image_addr(v) else ('iimm' if v else 'zimm'))
                        else:
                            k = 'imm%d' % o0[1]
                        self.ef(f, k, o0[1], v)
                        if f and f[0] == 'slot':
                            stk[f[1]] = self.gval(v)
                    else:
                        v = R(o1)
                        self.ef(f, 'st', o0[1])
                        if f and f[0] == 'f' and v and v[0] == 'ld' and v[2] == o0[1]:
                            if self.rec:
                                self.links.append(((f[1], f[2]), v[1], a))
                        if f and f[0] == 'f' and v and v[0] == 'x87' and o0[1] == 4:
                            self.ef(f, 'fx87' if v[1] == 'f4' else ('ix87' if v[1] == 'fi4' else 'x87other'), 4)
                        if f and f[0] == 'slot':
                            if o0[1] == 4 and v is not None:
                                stk[f[1]] = v
                            else:
                                stk.pop(f[1], None)
                        if f and f[0] == 'f' and v and v[0] == 'imm' and o0[1] == 4 and v[1]:
                            vv = v[1] & 0xffffffff
                            self.ef(f, 'fimm' if floaty(vv) else ('pimm' if image_addr(vv) else 'iimm'), 4, vv)
                        if f and f[0] == 'f' and v and v[0] in ('o', 's', 'sp', 'new'):
                            self.ef(f, 'pst', 4)
                    continue
                if o0[0] == 'r':
                    if o1[0] == 'm':
                        self.ef(f, 'ld', o1[1])
                        v = self.load(S, f, o1[1])
                        if o0[1] == 'sp' and o0[2] == 4:
                            esp = None
                        W(o0, v)
                    elif o1[0] == 'r':
                        v = R(o1)
                        if o0[1] == 'sp' and o0[2] == 4:
                            esp = v[1] if v and v[0] == 'sp' else None
                        W(o0, v)
                    elif o1[0] == 'i':
                        W(o0, self.gval(o1[1] & 0xffffffff))
                    continue
            if m in ('movsx', 'movzx'):
                if f:
                    self.ef(f, ('sx' if m == 'movsx' else 'zx') + str(mem[0][1]), mem[0][1])
                v = None
                if f and f[0] == 'f':
                    v = ('ld', (f[1], f[2]), mem[0][1], m == 'movsx')
                W(o0, v)
                continue
            if m == 'lea':
                ad = self.addr_of(S, o1)
                _, _, b, x, sc, disp = o1
                v = None
                if ad and ad[0] == 'f':
                    if ad[3] and not ad[4]:
                        v = ('o', ad[1], ad[2], ('idx',))   # element i, multiplier unknown: element-relative only
                    elif ad[3]:
                        v = ('s', ad[1], ad[2], ad[3])
                    else:
                        v = ('o', ad[1], ad[2], ('step', disp) if (b == o0[1] and not x and disp) else None)
                    self.e((ad[1], ad[2]), 'lea', 0)
                elif ad and ad[0] == 'slot':
                    v = ('sp', ad[1])
                elif b and x and b == x:
                    bv = regs.get(b)
                    if bv is None or bv[0] in ('ix', 'ld'):
                        k0 = bv[1] if bv and bv[0] == 'ix' else 1
                        src = bv[2] if bv and bv[0] == 'ix' else (bv[1] if bv and bv[0] == 'ld' else None)
                        v = ('ix', k0 * (sc + 1), src)
                elif b is None and x and not disp:
                    bv = regs.get(x)
                    k0 = bv[1] if bv and bv[0] == 'ix' else 1
                    src = bv[2] if bv and bv[0] == 'ix' else (bv[1] if bv and bv[0] == 'ld' else None)
                    if bv is None or bv[0] in ('ix', 'ld'):
                        v = ('ix', k0 * sc, src)
                elif b and not x:
                    bv = R(('r', b, 4))
                    if bv and bv[0] == 'sp':
                        v = ('sp', bv[1] + disp)
                if o0[1] == 'sp':
                    esp = v[1] if v and v[0] == 'sp' else None
                else:
                    W(o0, v)
                continue
            if m == 'push':
                if o0[0] == 'm':
                    self.ef(f, 'push', o0[1])
                    v = self.load(S, f, 4)
                else:
                    v = R(o0)
                if esp is not None:
                    esp -= 4
                    if v is not None:
                        stk[esp] = v
                    else:
                        stk.pop(esp, None)
                npend += 1
                continue
            if m == 'pop':
                v = stk.get(esp) if esp is not None else None
                if esp is not None:
                    esp += 4
                if o0[0] == 'r':
                    if o0[1] == 'sp':
                        esp = None
                    W(o0, v)
                elif f:
                    self.ef(f, 'st', 4)
                npend = max(npend - 1, 0)
                continue
            if m == 'call':
                esp, npend = self.do_call(a, o0, regs, stk, esp, npend, f)
                continue
            if m.startswith('rep') or m in ('movsd', 'movsw', 'movsb', 'stosd', 'stosw', 'stosb'):
                self.do_rep(m, regs, stk, ins, a)
                continue
            if m == 'leave':
                bv = regs.get('bp')
                esp = bv[1] + 4 if bv and bv[0] == 'sp' else None
                regs.pop('bp', None)
                if bv and bv[0] == 'sp':
                    regs['bp'] = stk.get(bv[1]) if stk.get(bv[1]) else None
                    if regs['bp'] is None:
                        regs.pop('bp')
                continue
            if m in ('add', 'sub') and o0[0] == 'r' and o0[1] == 'sp' and o0[2] == 4:
                if o1[0] == 'i' and esp is not None:
                    esp += (o1[1] if m == 'add' else -o1[1]) if o1[1] < 0x80000000 else 0
                else:
                    esp = None
                continue
            if m in INTOPS:
                if f and f[0] == 'f':
                    if m == 'test' and o1 and o1[0] == 'i' and mem[0][1] == 4 and o1[1] == 0x7fffffff:
                        self.ef(f, 'fabs', 4)
                    elif m in ('test', 'and', 'or') and o1 and o1[0] == 'i' and mem[0][1] < 4:
                        self.ef(f, 'bit%d' % mem[0][1], mem[0][1])
                    else:
                        self.ef(f, 'int', mem[0][1], m)
                elif f and f[0] == 'slot' and o0[0] == 'm':
                    stk.pop(f[1], None)
                # register operands carrying a loaded value
                for oi, o in enumerate(ops):
                    if o[0] == 'r' and o[2] == 4:
                        v = regs.get(o[1])
                        if v and v[0] == 'ld':
                            if m in ('imul', 'mul', 'idiv', 'div', 'shl', 'sal', 'shr', 'sar', 'and', 'or',
                                     'inc', 'dec', 'neg', 'not', 'adc', 'sbb') or \
                                    (m == 'xor' and not (o1 and o1[0] == 'r' and o1[1] == o0[1])) or \
                                    (m in ('cmp', 'sub', 'add') and o1 and o1[0] == 'i' and o1[1] not in (0,)
                                     and m != 'add'):
                                self.e(v[1], 'int', v[2], m)
                if o0[0] == 'r':
                    v = regs.get(o0[1])
                    nv = None
                    if m in ('add', 'sub') and o1[0] == 'i' and v and v[0] in ('o', 's', 'sp'):
                        d = o1[1] if o1[1] < 0x80000000 else o1[1] - 0x100000000
                        d = d if m == 'add' else -d
                        nv = (v[0], v[1] + d) if v[0] == 'sp' else (
                            ('o', v[1], v[2] + d, ('step', d)) if v[0] == 'o' else (
                                v if d % v[3] == 0 else (v[0], v[1], v[2] + d, v[3])))
                    elif m in ('shl', 'sal') and o1[0] == 'i' and (v is None or v[0] in ('ix', 'ld')):
                        k0 = v[1] if v and v[0] == 'ix' else 1
                        src = v[2] if v and v[0] == 'ix' else (v[1] if v and v[0] == 'ld' else None)
                        nv = ('ix', k0 << o1[1], src)
                    elif m == 'imul' and len(ops) == 3 and ops[2][0] == 'i':
                        sv = R(ops[1]) if ops[1][0] == 'r' else None
                        src = sv[1] if sv and sv[0] == 'ld' else (sv[2] if sv and sv[0] == 'ix' else None)
                        if ops[1][0] == 'm' and f and f[0] == 'f':
                            src = (f[1], f[2])
                        nv = ('ix', ops[2][1], src)
                    elif m == 'imul' and len(ops) == 2 and o1[0] == 'i':
                        k0 = v[1] if v and v[0] == 'ix' else 1
                        nv = ('ix', k0 * o1[1], v[2] if v and v[0] == 'ix' else None)
                    elif m in ('cmp', 'test'):
                        continue
                    elif m == 'xor' and o1[0] == 'r' and o1[1] == o0[1]:
                        nv = ('imm', 0)
                    if o0[1] == 'sp' and o0[2] == 4:
                        esp = None
                    W(o0, nv)
                continue
            if m in ('cdq',):
                regs.pop('dx', None)
                continue
            if m.startswith('set') and o0[0] == 'r':
                W(o0, None)
                continue
            if m.startswith('j') or m in ('ret', 'nop', 'int3', 'fxch') or m.startswith('f'):
                if m.startswith('f') and f:
                    if f[0] == 'f':
                        self.ef(f, 'x87ctl', mem[0][1], m)
                    elif f[0] == 'slot':
                        stk.pop(f[1], None)
                if m.startswith('j') and o0 and o0[0] == 'm' and f:
                    self.ef(f, 'fptr', 4)
                if m == 'fnstsw' or m == 'fstsw':
                    regs.pop('ax', None)
                continue
            # anything else: kill written registers
            if o0 and o0[0] == 'r':
                if o0[1] == 'sp':
                    esp = None
                W(o0, None)
            if f and f[0] == 'slot' and o0 and o0[0] == 'm':
                stk.pop(f[1], None)
            if m in ('xchg',) and o1 and o1[0] == 'r':
                W(o1, None)
        regs['#npend'] = ('imm', npend)
        return (regs, stk, esp)

    def arg(self, stk, esp, i):
        if esp is None:
            return None
        return stk.get(esp + 4 * i)

    def do_call(self, a, o0, regs, stk, esp, npend, f):
        c = self.c
        tgt = o0[1] if o0[0] == 't' else None
        if o0[0] == 'm':
            if f and f[0] == 'f':
                self.ef(f, 'fptr', 4)
        elif o0[0] == 'r':
            v = regs.get(o0[1])
            if v and v[0] == 'ld':
                self.e(v[1], 'fptr', 4)
        ecx = regs.get('cx')
        eax_new = None
        pops = None
        if tgt is not None:
            if tgt == OP_NEW:
                av = self.arg(stk, esp, 0)
                if av and av[0] == 'imm':
                    eax_new = ('new', av[1])
            elif tgt == ALLOCA:
                av = regs.get('ax')
                if av and av[0] == 'imm' and esp is not None:
                    esp -= av[1]
                pops = 0
            elif tgt == VEC_CTOR:
                # (ptr, elem size, count, ctor)
                p, s_, n_, ct = [self.arg(stk, esp, i) for i in range(4)]
                if s_ and s_[0] == 'imm' and ct and ct[0] == 'imm':
                    cls = c.ctor_class(ct[1])
                    if cls:
                        self.size_ev(cls, s_[1], 'vector-ctor', a)
                if p and p[0] in ('o', 'sp') and s_ and s_[0] == 'imm' and n_ and n_[0] == 'imm' and ct and ct[0] == 'imm':
                    cls = c.ctor_class(ct[1])
                    if p[0] == 'o' and cls:
                        self.e((p[1], p[2]), 'emb', 0, cls)
                        self.e((p[1], p[2]), 'stride', 0, s_[1])
            info = c.callee(tgt)
            if info:
                ty, cls_this, cc, args, retcls = info
                if cls_this and cc == 'ThisCall' and ecx is not None:
                    self.this_arg(ecx, cls_this, tgt, a)
                for i, at in enumerate(args):
                    v = self.arg(stk, esp, i)
                    if v is None:
                        continue
                    pc = c.types.pointee_class(at)
                    if pc and v[0] in ('o', 'sp', 'new'):
                        self.this_arg(v, pc, None, a)
                    elif v[0] == 'ld':
                        ca = c.types.cat(at)
                        if ca[0] == 'float' and ca[1] == 4:
                            self.e(v[1], 'argf', 4)
                        elif ca[0] == 'ptr':
                            self.e(v[1], 'argp', 4)
                        elif ca[0] == 'int' and ca[1] == 4:
                            self.e(v[1], 'argi', 4)
                if retcls:
                    eax_new = ('o', retcls, 0, None)
            if pops is None:
                rn = ret_n(c.img, tgt, c.sizes.get(tgt), c.retcache)
                pops = rn if rn is not None else 0
        else:
            pops = 4 * npend  # indirect: thiscall / stdcall callee pops its arguments
        if esp is not None:
            esp += pops
        for r in ('ax', 'cx', 'dx'):
            regs.pop(r, None)
        if eax_new:
            regs['ax'] = eax_new
        return esp, 0

    def this_arg(self, v, cls, tgt, a):
        """an object pointer value handed to a member function / typed argument of class cls"""
        if v[0] == 'new':
            if tgt is not None and self.c.is_ctor(tgt):
                self.size_ev(cls, v[1], 'new+ctor', a)
        elif v[0] == 'o':
            self.e((v[1], v[2]), 'emb', 0, cls)
        elif v[0] == 'sp':
            if self.rec:
                self.stackobjs.setdefault(v[1], cls)

    def size_ev(self, cls, n, how, a):
        if self.rec:
            self.sizes.append((cls, n, how, a))

    def do_rep(self, m, regs, stk, ins, a):
        mm = m.split()[-1] if ' ' in m else m
        unit = {'d': 4, 'w': 2, 'b': 1}.get(mm[-1], 4)
        cnt = None
        if m.startswith('rep'):
            cv = regs.get('cx')
            cnt = cv[1] * unit if cv and cv[0] == 'imm' else None
        else:
            cnt = unit
        ed = regs.get('di')
        es = regs.get('si')
        kind = 'movs' if 'movs' in m else ('stos' if 'stos' in m else None)
        if kind and cnt is not None:
            if ed and ed[0] == 'o':
                self.e((ed[1], ed[2]), 'rep' + kind, cnt)
            if kind == 'movs' and es and es[0] == 'o':
                self.e((es[1], es[2]), 'repsrc', cnt)
        # pointers advance by the count
        for r in ('di', 'si'):
            v = regs.get(r)
            if v and v[0] == 'o' and cnt is not None and (r == 'di' or kind == 'movs'):
                regs[r] = ('o', v[1], v[2] + cnt, ('step', cnt))
            elif v and v[0] == 'sp' and cnt is not None and (r == 'di' or kind == 'movs'):
                regs[r] = ('sp', v[1] + cnt)
            elif r == 'di' or kind == 'movs':
                regs.pop(r, None)
        if m.startswith('rep'):
            regs['cx'] = ('imm', 0)

    # ---- CFG + fixpoint
    def analyse(self):
        c = self.c
        try:
            ins = IS.decode(c.img, self.addr, self.size)
        except Exception:
            return
        if not ins:
            return
        lo, hi = self.addr, self.addr + self.size
        idx = {x[0]: i for i, x in enumerate(ins)}
        leaders = {ins[0][0]}
        succ_extra = collections.defaultdict(list)
        for i, (a, sz, m, ops) in enumerate(ins):
            if m.startswith('j') or m.startswith('loop'):
                if ops and ops[0][0] == 't' and lo <= ops[0][1] < hi:
                    leaders.add(ops[0][1])
                if ops and ops[0][0] == 'm' and ops[0][2] is None and ops[0][3]:
                    # jump table
                    t = ops[0][5] & 0xffffffff
                    for k in range(256):
                        d = c.img.read(t + 4 * k, 4)
                        if len(d) < 4:
                            break
                        v = struct.unpack('<I', d)[0]
                        if not (lo <= v < hi) or v not in idx:
                            break
                        leaders.add(v)
                        succ_extra[a].append(v)
                if i + 1 < len(ins):
                    leaders.add(ins[i + 1][0])
            elif m == 'ret' and i + 1 < len(ins):
                leaders.add(ins[i + 1][0])
        starts = sorted(x for x in leaders if x in idx)
        blocks = {}
        for j, s in enumerate(starts):
            e = idx[starts[j + 1]] if j + 1 < len(starts) else len(ins)
            blocks[s] = ins[idx[s]:e]
        succ = {}
        preds = collections.defaultdict(list)
        for s, bl in blocks.items():
            last = bl[-1]
            a, sz, m, ops = last
            out = []
            if m == 'ret' or (m == 'jmp' and not (ops and ops[0][0] == 't' and ops[0][1] in blocks)):
                out = list(succ_extra.get(a, []))
            elif m.startswith('j') or m.startswith('loop'):
                if ops and ops[0][0] == 't' and ops[0][1] in blocks:
                    out.append(ops[0][1])
                if m != 'jmp':
                    nx = a + sz
                    if nx in blocks:
                        out.append(nx)
            else:
                nx = a + sz
                if nx in blocks:
                    out.append(nx)
            succ[s] = out
            for t in out:
                preds[t].append(s)
        loophead = {s for s in blocks if any(p >= s for p in preds[s])}
        entry = self.entry_state()
        self.allstack = {}
        self.stack_sizes = []
        self.stack_emb = []
        for pas in (0, 1, 2):
            outs = {}
            ins_st = {starts[0]: entry}
            work = [starts[0]]
            visits = collections.Counter()
            self.rec = False
            while work:
                s = work.pop(0)
                visits[s] += 1
                if visits[s] > 12:
                    continue
                st = ins_st.get(s)
                if st is None:
                    st = ({}, {}, None)
                o = self.run_block(blocks[s], st)
                if outs.get(s) == o:
                    continue
                outs[s] = o
                for t in succ[s]:
                    old = ins_st.get(t)
                    nw = meet(old, o, t in loophead) if t != starts[0] else meet(ins_st[t], o, True)
                    if visits[t] > 6 and old is not None:
                        nw = meet(old, nw, False) if nw != old else nw
                    if nw != old or t not in outs:
                        ins_st[t] = nw
                        if t not in work:
                            work.append(t)
            # record pass
            self.rec = True
            self.ev, self.links, self.sizes = [], [], []
            self.stackobjs = {}
            for s in starts:
                st = ins_st.get(s)
                if st is None:
                    # unreachable in our CFG (e.g. an unknown jump table): analyse with an empty state
                    st = ({}, {}, None)
                self.run_block(blocks[s], st)
            new = {s: c_ for s, c_ in self.stackobjs.items() if s not in self.allstack}
            if new and pas < 2:
                self.allstack.update(new)
                self.type_stack()
                continue
            break
        self.sizes += self.stack_sizes
        for c0, o, cls in self.stack_emb:
            self.ev.append((c0, o, 'emb', 0, self.addr, cls))

    def type_stack(self):
        """stack objects found by member calls: [slot, next object) typed, bounded by our sizeof"""
        slots = sorted(self.allstack)
        flat = {}
        self.typed_stack = {}
        self.stack_sizes = []
        self.stack_emb = []
        outer = None  # (slot, cls, n)
        for s in slots:
            cls = self.allstack[s]
            n = self.c.csize(cls)
            if not n:
                continue
            if outer and s < outer[0] + outer[2]:
                s0, c0, n0 = outer
                fl = flat.setdefault(c0, set(self.c.flat(c0)))
                if (s - s0, cls) in fl or any(o == s - s0 and (0, cls) in self.c.flat(c_) for o, c_ in fl):
                    continue  # our member: fine
                if s + n <= s0 + n0:
                    # fits inside: an embedded object we do not model, or our object is too big
                    self.stack_emb.append((c0, s - s0, cls))
                    continue
                # sticks out past our end: our outer object is bigger than the original's
                self.stack_sizes.append((c0, s - s0, 'stack-next-object<=', self.addr))
                self.typed_stack[s0] = (c0, s - s0)
            if s < 0 < s + n:
                self.stack_sizes.append((cls, -s, 'stack-frame-top<=', self.addr))
            self.typed_stack[s] = (cls, n if s >= 0 or s + n <= 0 else -s)
            outer = (s, cls, n)

    def entry_state(self):
        regs = {}
        stk = {}
        p = self.proc
        if p:
            ty, cls_this, cc, args, retcls = p
            if cls_this and cc == 'ThisCall':
                regs['cx'] = ('o', cls_this, 0, None)
            for i, at in enumerate(args):
                pc = self.c.types.pointee_class(at)
                if pc:
                    stk[4 + 4 * i] = ('o', pc, 0, None)
        g = self.c.global_obj_by_addr
        return (regs, stk, 0)


# ------------------------------------------------------------------------------------------------ context

class Context:
    def __init__(self, build):
        self.build = build
        self.img = IS.Image(EXE)
        self.sizes, self.onames, self.thunks = IS.load_orig_funcs()
        js = json.load(open(os.path.join(build, 'reccmp.json')))
        self.score = {}
        self.name = {}
        self.recomp = {}
        self.origonly = {}
        for e in js['data']:
            if e.get('type') == 5:
                continue
            a = int(e['address'], 16)
            self.score[a] = e.get('matching', 0.0)
            self.name[a] = e.get('name', '')
            if e.get('recomp'):
                self.recomp[a] = int(e['recomp'], 16)
            oo = set()
            for hunk in e.get('diff') or []:
                for ch in hunk[1]:
                    for ln in ch.get('orig', []):
                        if ln and ln[0]:
                            oo.add(int(ln[0], 16))
            self.origonly[a] = oo
        self.vtnames = {}
        for e in js['data']:
            if e.get('type') == 5:
                self.vtnames[int(e['address'], 16)] = e.get('name', '')
        secs = our_sections(build)
        self.secs = secs
        self.orig_stack = {}
        self.types = Types(dump(build, 't'))
        procs = load_procs(dump(build, 's'), secs)
        self.ours_proc = {}
        r2o = {v: k for k, v in self.recomp.items()}
        for va, (t, nm) in procs.items():
            o = r2o.get(va)
            if o is not None:
                self.ours_proc[o] = self.proc_info(t, nm)
        # globals
        gl = load_globals(dump(build, 'g'), secs, self.types)
        ann = annotated_globals(os.path.join(ROOT, 'src'))
        self.gobjs = []   # (orig addr, size, pseudo class name)
        self.gtypes = {}  # pseudo class -> type idx
        seen = set()

        def addg(oa, nm):
            if nm not in gl or oa in seen:
                return
            va, t = gl[nm]
            n = self.types.size(t)
            if n <= 0:
                return
            seen.add(oa)
            if self.types.is_class(t):
                pc = self.types.cname(t)
            else:
                pc = '$' + nm
                self.gtypes[pc] = t
            self.gobjs.append((oa, n, pc))
        for oa, nm in ann.items():
            addg(oa, nm)
        for nm in gl:
            m = re.match(r'g_unk0x([0-9a-f]{6})$', nm)
            if m:
                addg(int(m.group(1), 16), nm)
        if GM_ADDR not in seen and GM_CLASS in self.types.byname:
            self.gobjs.append((GM_ADDR, self.types.size(self.types.byname[GM_CLASS]), GM_CLASS))
        self.gobjs.sort()
        self.gstarts = [g[0] for g in self.gobjs]
        self.global_obj_by_addr = None
        self.retcache = {}
        self.stack_bounds = []
        self._flat = {}
        self._ptr = {}
        self._leaf = {}
        self._homog = {}
        self.ctor_addrs = {a for a, n in self.name.items() if self._is_ctor_name(n)}

    @staticmethod
    def _is_ctor_name(n):
        m = re.match(r'(?:.*::)?(\w+)::(\w+)$', n)
        return bool(m and m.group(1) == m.group(2))

    def is_ctor(self, a):
        return a in self.ctor_addrs

    def ctor_class(self, a):
        n = self.name.get(a, '')
        if self._is_ctor_name(n):
            return n.rsplit('::', 1)[0]
        return None

    def proc_info(self, t, nm):
        r = self.types.rec.get(t) if isinstance(t, int) else None
        if not r or r['k'] not in ('LF_MFUNCTION', 'LF_PROCEDURE'):
            return None
        cls_this = self.types.pointee_class(r['this']) if r.get('this') else None
        args = self.types.rec.get(r.get('args'), {}).get('a', [])
        retcls = self.types.pointee_class(r.get('ret')) if r.get('ret') is not None else None
        return (t, cls_this, r.get('cc', ''), args, retcls)

    def callee(self, a):
        return self.ours_proc.get(a)

    def global_at(self, v):
        import bisect
        i = bisect.bisect_right(self.gstarts, v) - 1
        if i >= 0:
            oa, n, pc = self.gobjs[i]
            if oa <= v < oa + n:
                return (pc, v - oa)
        return None

    def tidx(self, cls):
        if cls in self.gtypes:
            return self.gtypes[cls]
        return self.types.byname.get(cls)

    def csize(self, cls):
        t = self.tidx(cls)
        return self.types.size(t) if t is not None else 0

    def flat(self, cls):
        if cls not in self._flat:
            t = self.tidx(cls)
            self._flat[cls] = self.types.flatten(t) if t is not None else []
        return self._flat[cls]

    def homog(self, cls):
        """a struct of >= 2 scalars of one type (vectors, quaternions, colours, matrices): walkable as an array"""
        if cls not in self._homog:
            t = self.tidx(cls)
            lv = prim_leaves(self.types, t) if t is not None else []
            self._homog[cls] = len(lv) >= 2 and len({(c, s) for _, c, s, _ in lv}) == 1
        return self._homog[cls]

    def leaf(self, cls, off):
        k = (cls, off)
        if k not in self._leaf:
            t = self.tidx(cls)
            if t is None:
                self._leaf[k] = None
            else:
                lf = self.types.leaf(t, off)
                if lf.get('decl') in (None, '<prim>'):
                    lf['decl'] = cls
                    lf['doff'] = lf.get('start', 0)
                    lf['mstart'] = lf.get('start', 0)
                self._leaf[k] = lf
        return self._leaf[k]

    def ptr_class(self, loc):
        k = loc
        if k not in self._ptr:
            pc = None
            lf = self.leaf(*loc)
            if lf and lf.get('kind') == 'leaf' and lf.get('cat') == 'ptr' and lf.get('inleaf', 0) == 0:
                t = self.tidx(loc[0])
                # re-resolve the leaf's type index for the pointee class
                pc = self._leaf_ptr_class(t, loc[1])
            self._ptr[k] = pc
        return self._ptr[k]

    def _leaf_ptr_class(self, t, off):
        T = self.types
        for _ in range(32):
            t = T.resolve(t)
            if t is None or isinstance(t, str):
                return None
            r = T.rec[t]
            if r['k'] == 'LF_POINTER':
                return T.pointee_class(t) if off == 0 else None
            if r['k'] == 'LF_ARRAY':
                es = T.size(r.get('el')) or 1
                off %= es
                t = r.get('el')
                continue
            if r['k'] in ('LF_CLASS', 'LF_STRUCTURE', 'LF_UNION'):
                nxt = None
                for kind, ft, foff, nm in T.fields(t):
                    if kind == 'vfptr':
                        continue
                    fs = T.size(ft)
                    if foff <= off < foff + max(fs, 1):
                        if nxt is None or kind == 'member':
                            nxt = (ft, off - foff)
                if nxt is None:
                    return None
                t, off = nxt
                continue
            return None
        return None


# ------------------------------------------------------------------------------------------------ verdicts

OURS_RE = re.compile(r'(?:[cs][A-Z0-9]|\$)')
STRONG_F = {'f4', 'f8', 'f10', 'fimm', 'fabs', 'fx87'}
STRONG_I = {'int', 'fi2', 'fi4', 'fi8', 'iimm', 'iidx', 'ptr', 'pimm', 'fptr', 'pst', 'ix87'}
WEAK_F = {'argf'}
WEAK_I = {'argi', 'argp'}


def gather(ctx, funcs, progress=False):
    """run every function; -> (events, links, sizes)"""
    events, links, sizes = [], [], []
    for i, a in enumerate(funcs):
        fs = FnScan(ctx, a, ctx.sizes.get(a, 0), ctx.ours_proc.get(a))
        fs.analyse()
        ctx.orig_stack[a] = set(getattr(fs, 'allstack', {}).values())
        for ev in fs.ev:
            events.append((a,) + ev)
        for l in fs.links:
            links.append((a,) + l)
        for s in fs.sizes:
            sizes.append((a,) + s)
        if progress and i % 500 == 0:
            print('  %d/%d' % (i, len(funcs)), file=sys.stderr)
    return events, links, sizes


def fn_list(ctx):
    out = []
    for a, n in ctx.sizes.items():
        if a in ctx.thunks or a >= GAME_END or n <= 0:
            continue
        out.append(a)
    for a in ctx.score:
        if a not in ctx.sizes:
            continue
    return sorted(set(out))


def tier_of(ctx, fn, ia):
    if fn not in ctx.score or fn not in ctx.recomp:
        return 'U'
    if ctx.score[fn] >= 1.0:
        return 'M'
    return 'C' if ia in ctx.origonly.get(fn, ()) else 'M'


def key_of(ctx, cls, off):
    if off < 0:
        return None, None  # container header in front of the object (allocator / list node): not ours
    lf = ctx.leaf(cls, off)
    if lf is None:
        return None, None
    k = lf['kind']
    if k == 'beyond':
        return ('BEYOND', lf['decl'], 0), lf
    if k == 'gap':
        return ('GAP', lf['decl'], lf['doff']), lf
    return ('F', lf['decl'], lf.get('mstart', lf['doff'])), lf


def judge(ctx, events, links, sizes):
    """-> list of finding dicts"""
    byk = collections.defaultdict(list)
    leafs = {}
    for (fn, cls, off, kind, size, ia, extra) in events:
        k, lf = key_of(ctx, cls, off)
        if k is None:
            continue
        byk[k].append((fn, cls, off, kind, size, ia, extra, lf))
        leafs.setdefault(k, lf)
    # copy links: the partner's direct float / int class
    direct = {}
    for k, evs in byk.items():
        kinds = collections.Counter(e[3] for e in evs)
        f = sum(kinds[x] for x in STRONG_F)
        i = sum(kinds[x] for x in STRONG_I)
        direct[k] = 'float' if f and not i else ('int' if i and not f else None)
    copyev = collections.defaultdict(list)
    for (fn, dst, src, ia) in links:
        kd, _ = key_of(ctx, *dst)
        ks, _ = key_of(ctx, *src)
        if kd and ks and kd != ks:
            if direct.get(ks):
                copyev[kd].append((fn, direct[ks], ks, ia))
            if direct.get(kd):
                copyev[ks].append((fn, direct[kd], kd, ia))
    out = []

    def fnscore(fn):
        return ctx.score.get(fn) if fn in ctx.recomp else None

    def mk(kind, k, lf, ours, evid, sup, detail, sect, tier_ovr=None, touch=None):
        if not OURS_RE.match(k[1] or ''):
            return  # library / SDK / DirectShow types: not our headers
        fns = sorted({e[0] for e in sup} | set(touch or ()))
        tiers = [tier_of(ctx, e[0], e[5]) for e in sup]
        tier = 'CONFIRMED' if 'C' in tiers else ('UNPAIRED' if all(t == 'U' for t in tiers) else 'MATCHED')
        if 'C' not in tiers and 'U' in tiers and 'M' in tiers:
            tier = 'UNPAIRED'
        tier = tier_ovr or tier
        impact = sorted({fn for fn in fns if fnscore(fn) is None or fnscore(fn) < 1.0})
        out.append({'sect': sect, 'kind': kind, 'cls': k[1], 'off': k[2], 'member': (lf or {}).get('path', ''),
                    'ours': ours, 'evid': evid, 'n': len(sup), 'fns': fns, 'impact': impact, 'tier': tier,
                    'ex': sorted({e[5] for e in sup})[:4], 'detail': detail,
                    'all100': all(fnscore(fn) is not None and fnscore(fn) >= 1.0 for fn in fns)})

    for k, evs in byk.items():
        lf = leafs[k]
        kinds = collections.Counter(e[3] for e in evs)
        if k[0] == 'BEYOND':
            continue  # handled per class below
        if k[0] == 'GAP':
            typed = [e for e in evs if e[3] in STRONG_F | STRONG_I | {'sx1', 'zx1', 'sx2', 'zx2'}]
            if typed:
                mk('UNDECLARED', k, lf, 'gap', fmt_kinds(typed), typed, '', 'UNDECLARED')
            continue
        cat, size, sg, tn = lf.get('cat'), lf.get('size'), lf.get('signed'), lf.get('tname')
        ours = '%s (%d)' % (tn, size or 0)
        pad = bool(re.search(r'pad|unk_?arr|m_unk\w*\[', lf.get('path', ''), re.I)) or (
            lf.get('arrays') and cat == 'int' and size == 1 and len(lf['arrays']) == 1 and lf['arrays'][0][2] > 4)
        exact = [e for e in evs if lf.get('inleaf', 0) == 0 and e[2] == evs[0][2]] if False else evs
        fe = [e for e in evs if e[3] in STRONG_F]
        ie = [e for e in evs if e[3] in STRONG_I]
        f8 = [e for e in evs if e[3] == 'f8']
        f4 = [e for e in evs if e[3] in ('f4', 'fimm', 'fabs')]
        if pad and (fe or ie):
            mk('UNDECLARED', k, lf, ours + ' padding', fmt_kinds(fe + ie), fe + ie, '', 'UNDECLARED')
            continue
        # FLOAT-INT (pure: no contrary evidence; mixed evidence = a union / reinterpreting cast: own section)
        if cat in ('int', 'ptr') and size == 4 and fe:
            mk('FLOAT-INT', k, lf, ours, fmt_kinds(evs), fe, 'float use of an integer field%s' % (
                ' (also %d integer uses)' % len(ie) if ie else ''), 'FLOAT-INT' if not ie else 'MIXED')
        elif cat == 'float' and size == 4 and ie:
            ie2 = [e for e in ie if e[3] not in ('ptr',)] or ie
            mk('FLOAT-INT', k, lf, ours, fmt_kinds(evs), ie2, 'integer use of a float field%s' % (
                ' (also %d float uses)' % len(fe) if fe else ''), 'FLOAT-INT' if not fe else 'MIXED')
        elif cat == 'float' and size == 4 and f8 and not f4:
            mk('FLOAT-INT', k, lf, ours, fmt_kinds(evs), f8, 'double (qword) x87 access', 'FLOAT-INT')
        elif cat == 'double' and f4 and not f8:
            mk('FLOAT-INT', k, lf, ours, fmt_kinds(evs), f4, 'dword x87 access of a double', 'FLOAT-INT')
        elif cat == 'int' and size in (1, 2) and fe:
            mk('FLOAT-INT', k, lf, ours, fmt_kinds(evs), fe, 'x87 access of a %d-byte integer' % size, 'FLOAT-INT')
        elif cat == 'ptr' and ie and any(e[3] in ('int', 'fi4', 'iidx') for e in ie) and False:
            pass
        elif not fe and not ie and copyev.get(k) and cat in ('int', 'float') and size == 4:
            cf = [c for c in copyev[k] if c[1] != ('float' if cat == 'float' else 'int') and not (
                cat == 'int' and c[1] == 'int')]
            if cat == 'int' and any(c[1] == 'float' for c in copyev[k]):
                sup = [(c[0], None, None, 'copy', 4, c[3], None, None) for c in copyev[k] if c[1] == 'float']
                mk('FLOAT-INT', k, lf, ours, 'copied to/from float-used ' + ', '.join(
                    sorted({'%s+%#x' % (c[2][1], c[2][2]) for c in copyev[k] if c[1] == 'float'})[:3]), sup,
                    'only via copies (weak)', 'FLOAT-INT')
            elif cat == 'float' and any(c[1] == 'int' for c in copyev[k]):
                sup = [(c[0], None, None, 'copy', 4, c[3], None, None) for c in copyev[k] if c[1] == 'int']
                mk('FLOAT-INT', k, lf, ours, 'copied to/from int-used ' + ', '.join(
                    sorted({'%s+%#x' % (c[2][1], c[2][2]) for c in copyev[k] if c[1] == 'int'})[:3]), sup,
                    'only via copies (weak)', 'FLOAT-INT')
        # WIDTH (only accesses at the leaf start count for the narrow-vs-wide rule)
        at0 = [e for e in evs if ctx.leaf(e[1], e[2]).get('inleaf', 0) == 0 and e[3] not in ('lea', 'emb', 'stride')]
        inside = [e for e in evs if ctx.leaf(e[1], e[2]).get('inleaf', 0) != 0 and e[3] not in ('lea', 'emb', 'stride')]
        if cat in ('int', 'float', 'ptr') and size == 4 and at0:
            narrow = [e for e in at0 if e[4] in (1, 2)]
            strong_n = [e for e in narrow if e[3] in ('st', 'imm1', 'imm2', 'sx1', 'zx1', 'sx2', 'zx2', 'int')]
            if narrow and len(narrow) == len(at0) and strong_n and len(narrow) >= 2:
                mk('WIDTH', k, lf, ours, fmt_kinds(at0), narrow, 'every access is %s-byte' % '/'.join(
                    sorted({str(e[4]) for e in narrow})), 'WIDTH')
        if inside and size and 2 <= size <= 4 and cat in ('int', 'float', 'ptr'):
            ins_t = [e for e in inside if e[3] not in ('bit1', 'bit2')]
            if len(ins_t) >= 2:
                mk('WIDTH', k, lf, ours, fmt_kinds(inside), ins_t, 'access inside the field at +%s' % ','.join(
                    sorted({'%d' % ctx.leaf(e[1], e[2]).get('inleaf', 0) for e in ins_t})), 'WIDTH')
        if cat == 'int' and size in (1, 2) and at0:
            wide = [e for e in at0 if e[4] and e[4] > size and e[3] in ('int', 'iimm', 'fimm', 'pimm', 'zimm', 'st', 'ld')]
            strongw = [e for e in wide if e[3] in ('int', 'iimm', 'fimm', 'pimm', 'zimm')]
            if strongw:
                mk('WIDTH', k, lf, ours, fmt_kinds(at0), wide, '%d-byte field accessed %s-byte wide%s' % (
                    size, '/'.join(sorted({str(e[4]) for e in wide})),
                    '' if not lf.get('arrays') else ' (several fields as one)'), 'WIDTH')
            elif wide and len(wide) == len(at0):
                mk('WIDTH', k, lf, ours, fmt_kinds(at0), wide, 'only copied %s-byte wide (struct copy? weak)' % (
                    '/'.join(sorted({str(e[4]) for e in wide}))), 'WIDTH-WEAK')
        # SIGN
        if cat == 'int' and size in (1, 2) and sg is not None:
            sx = [e for e in at0 if e[3] == 'sx%d' % size]
            zx = [e for e in at0 if e[3] == 'zx%d' % size]
            if sg is False and len(sx) >= 2 and not zx:
                mk('SIGN', k, lf, ours, fmt_kinds(at0), sx, 'movsx only (signed)', 'SIGN')
            elif sg is True and len(zx) >= 2 and not sx:
                mk('SIGN', k, lf, ours, fmt_kinds(at0), zx, 'movzx only (unsigned)', 'SIGN')
        # ARRAY / stride ('stride' = multiplier known or a pointer walk; 'ustride' = scaled index, multiplier unknown)
        st = [e for e in evs if e[3] in ('stride', 'ustride') and e[6]]
        if st:
            bad = collections.defaultdict(list)
            for e in st:
                K = e[6]
                lfe = ctx.leaf(e[1], e[2])
                arrs_e = lfe.get('arrays') or ()
                if any(a_[1] and (K == a_[1] or K % a_[1] == 0) for a_ in arrs_e):
                    continue
                if ctx.homog(lfe.get('decl')) and K == lfe.get('size'):
                    continue  # (&v.m_x)[i] over a vector / colour / matrix
                n_root = ctx.csize(e[1])
                if n_root and (K == n_root or K % n_root == 0):
                    continue  # the root object is itself an array element
                if e[3] == 'ustride':
                    continue  # scaled index with an unknown multiplier: (&m_x)[i] on vectors is normal; never flags
                bad[(K, bool(arrs_e))].append(e)
            for (K, inarr), es in bad.items():
                if not inarr:
                    mk('ARRAY', k, lf, ours, 'stride %#x x%d' % (K, len(es)), es,
                       'walked with stride %#x%s; ours is a scalar' % (
                           K, '' if all(x[3] == 'stride' for x in es) else ' (scaled index)'), 'ARRAY')
                else:
                    arrs = ctx.leaf(es[0][1], es[0][2]).get('arrays') or ()
                    mk('ARRAY', k, lf, ours, 'stride %#x x%d' % (K, len(es)), es,
                       'stride %#x; our element sizes %s' % (K, '/'.join('%#x' % a_[1] for a_ in arrs)), 'ARRAY')
        # EMBED: a D method / D* argument on an offset where we hold a SCALAR (not a byte buffer, not offset 0)
        em = collections.defaultdict(list)
        for e in evs:
            if e[3] != 'emb' or e[2] == 0:
                continue
            D = e[6]
            fl = ctx.flat(e[1])
            if (e[2], D) in fl or any(o == e[2] and (0, D) in ctx.flat(c_) for o, c_ in fl):
                continue
            em[D].append(e)
        for D, es in em.items():
            # the same scalar leaves (e.g. two floats where the original has a 2-float vector) make no code difference
            dl = [(o, c_, s_) for o, c_, s_, _ in prim_leaves(ctx.types, ctx.tidx(D))] if ctx.tidx(D) else []
            base = es[0][2]
            ol = []
            for o, c_, s_ in dl:
                l2 = ctx.leaf(es[0][1], base + o)
                ol.append((o, l2.get('cat'), l2.get('size')) if l2 and l2.get('kind') == 'leaf' else None)
            if dl and ol == [(o, c_, s_) for o, c_, s_ in dl]:
                continue
            if cat in ('int', 'float', 'ptr') and not (size == 1 and lf.get('arrays')) and size and size < ctx.csize(D):
                mk('EMBED', k, lf, ours, 'emb %s x%d' % (D, len(es)), es,
                   'a %s (%#x bytes) is used here; ours is a scalar' % (D, ctx.csize(D)), 'EMBED')
    # TYPE-COPY: the original copies a dword between two of our fields that we declare float vs integer / pointer
    def fi(c):
        return 'float' if c == 'float' else ('int' if c in ('int', 'ptr') else None)
    tc = collections.defaultdict(list)
    for (fn, dst, src, ia) in links:
        kd, ld = key_of(ctx, *dst)
        ks, ls = key_of(ctx, *src)
        if not kd or not ks or kd == ks or kd[0] != 'F' or ks[0] != 'F':
            continue
        if ld.get('size') != 4 or ls.get('size') != 4 or ld.get('inleaf', 0) or ls.get('inleaf', 0):
            continue
        if ctx.homog(kd[1]) or ctx.homog(ks[1]):
            continue  # vectors / quaternions: their stack temporaries share frame slots with everything
        a_, b_ = fi(ld.get('cat')), fi(ls.get('cat'))
        if a_ and b_ and a_ != b_:
            tc[kd].append((fn, dst[0], dst[1], 'copy', 4, ia, (ks, b_), ld))
            tc[ks].append((fn, src[0], src[1], 'copy', 4, ia, (kd, a_), ls))
    npart = {k: len({e[6][0] for e in es}) for k, es in tc.items()}
    for k, es in tc.items():
        lf = es[0][7]
        mine = fi(lf.get('cat'))
        if direct.get(k) == mine:
            continue  # this side's own accesses agree with our type: the partner is the suspect
        # a field in conflict with many different partners (sVec3 on shared stack slots) is attribution noise
        es = [e for e in es if npart.get(e[6][0], 0) <= 3]
        if not es or npart[k] > 3:
            continue
        partners = sorted({'%s+%#x %s%s' % (e[6][0][1], e[6][0][2], e[6][1],
                                             ' (its own uses: %s)' % direct[e[6][0]] if direct.get(e[6][0]) else '')
                           for e in es})
        mk('TYPE-COPY', k, lf, '%s (%d)' % (lf.get('tname'), lf.get('size') or 0), 'dword copies x%d' % len(es), es,
           'copied to/from ' + '; '.join(partners[:3]), 'TYPE-COPY', tier_ovr='OURS',
           touch={e[0] for e in byk.get(k, ())})
    # ARRAY-RUN: >= 4 consecutive dwords stored with the same non-zero constant close together (an unrolled
    # constant loop) over fields we hold as separate scalars
    runs = collections.defaultdict(list)
    for (fn, cls, off, kind, size, ia, extra) in events:
        if kind == 'iimm' and size == 4:
            runs[(fn, cls, extra)].append((off, ia))
    agg = collections.defaultdict(list)
    for (fn, cls, v), lst in runs.items():
        lst = sorted(set(lst))
        chain = [lst[0]]
        for x in lst[1:] + [None]:
            if x is not None and x[0] == chain[-1][0] + 4 and abs(x[1] - chain[-1][1]) < 0x40:
                chain.append(x)
                continue
            if len(chain) >= 4:
                ks = [key_of(ctx, cls, o) for o, _ in chain]
                if all(k_ and k_[0] == 'F' for k_, _ in ks) and len({k_ for k_, _ in ks}) == len(chain) and \
                        not any(l_.get('arrays') for _, l_ in ks) and len({l_.get('cat') for _, l_ in ks}) == 1:
                    agg[ks[0][0]].append((fn, cls, chain[0][0], 'run', 4, chain[0][1], (len(chain), v), ks[0][1]))
            chain = [x] if x is not None else []
    for k, es in agg.items():
        lf = es[0][7]
        mk('ARRAY-RUN', k, lf, '%s (%d) x%d separate' % (lf.get('tname'), lf.get('size') or 0, es[0][6][0]),
           'run of %d stores of %#x' % es[0][6], es, 'unrolled constant loop over consecutive scalars? (weak)', 'ARRAY-RUN')
    # BEYOND our size: per class
    derived = set()
    for nm, t in ctx.types.byname.items():
        for kind, ft, off, _ in ctx.types.fields(t):
            if kind == 'base':
                bn = ctx.types.cname(ft)
                if bn:
                    derived.add(bn)
    beyond = collections.defaultdict(list)
    for k, evs in byk.items():
        if k[0] == 'BEYOND':
            for e in evs:
                beyond[k[1]].append(e)
    for cls, evs in beyond.items():
        lim_ = max(16 * ctx.csize(cls), 0x1000)
        typed = [e for e in evs if e[3] not in ('lea', 'emb', 'stride', 'ustride') and e[7].get('doff', e[2]) < lim_]
        if not typed:
            continue
        mx = max(e[7].get('doff', e[2]) for e in typed)
        n = ctx.csize(cls)
        mk('BEYOND', ('S', cls, n), None, 'sizeof %#x' % n, 'access up to +%#x' % mx, typed,
           'accessed past our end (max offset %#x + %d): class too small, or a derived-class method declared '
           'on it' % (mx, max(e[4] for e in typed if e[7].get('doff', e[2]) == mx) or 0),
           'BEYOND-BASE' if (cls in derived or cls == 'sObjectDesc') else 'BEYOND')
    # explicit size evidence
    bysz = collections.defaultdict(list)
    for (fn, cls, n, how, ia) in sizes:
        bysz[cls].append((fn, cls, n, how, 4, ia, None, None))
    # whole-object rep movs (copy shorter than the struct starting there, seen at least twice with one length)
    reps = collections.defaultdict(list)
    for (fn, cls, off, kind, size, ia, extra) in events:
        if kind in ('repmovs', 'repsrc') and size:
            cands = [c_ for o, c_ in ctx.flat(cls) if o == off]
            if cands and all(ctx.csize(c_) != size for c_ in cands):
                inner = cands[-1]
                if size < ctx.csize(inner):
                    reps[inner].append((fn, inner, size, 'rep-movs', 4, ia, None, None))
    for cls, evs in reps.items():
        c = collections.Counter(e[2] for e in evs)
        v, nv = c.most_common(1)[0]
        if nv >= 2:
            bysz[cls] += [e for e in evs if e[2] == v]
    for cls, evs in bysz.items():
        n = ctx.csize(cls)
        if not n:
            continue
        bad = []
        vec = {e[2] for e in evs if e[3] == 'vector-ctor'}
        for e in evs:
            how, N = e[3], e[2]
            if N == n:
                continue
            if how == 'new+ctor':
                # bigger: an inlined derived constructor calls ours; only a class nothing derives from is too small
                if N < n or cls not in derived:
                    bad.append(e)
            elif how == 'vector-ctor':
                if len(vec) == 1:   # one ctor shared (folded) by several classes gives several sizes: ignore
                    bad.append(e)
            elif how.startswith('stack-next'):
                if N < n and N >= 0.75 * n:   # the next object starts just before our end (not slot sharing)
                    bad.append(e)
            elif how == 'rep-movs':
                bad.append(e)
        if not bad:
            continue
        vals = collections.Counter('%#x %s' % (e[2], e[3]) for e in bad)
        mk('SIZE', ('S', cls, n), None, 'sizeof %#x' % n, ', '.join('%s x%d' % kv for kv in vals.most_common()),
           bad, 'size evidence disagrees', 'SIZE')
    return out


def prim_leaves(T, t, base=0, path='', depth=0, out=None):
    """our class -> [(offset, cat, size, path)] of every scalar leaf (arrays: first 4 elements)"""
    if out is None:
        out = []
    t = T.resolve(t)
    if t is None or depth > 10:
        return out
    if T.is_class(t):
        for kind, ft, off, nm in T.fields(t):
            if kind == 'vfptr':
                out.append((base, 'ptr', 4, path + '.vfptr'))
                continue
            prim_leaves(T, ft, base + off, path + '.' + (nm or '<base>'), depth + 1, out)
        return out
    r = T.rec.get(t) if isinstance(t, int) else None
    if r and r['k'] == 'LF_ARRAY':
        es = T.size(r.get('el')) or 1
        n = r.get('len', 0) // es
        for i in range(min(n, 4)):
            prim_leaves(T, r.get('el'), base + i * es, path + '[%d]' % i, depth + 1, out)
        return out
    c = T.cat(t)
    out.append((base, c[0], c[1], path))
    return out


def fn_local_classes(ctx, path):
    """orig function -> {our class names of its locals (objects or pointers) in OUR PDB}"""
    T = ctx.types
    r2o = {v: k for k, v in ctx.recomp.items()}
    secs = ctx.secs
    out = collections.defaultdict(set)
    cur = None
    for ln in open(path, encoding='utf-8', errors='replace'):
        m = re.search(r'S_[GL]PROC32: \[([0-9A-F]{4}):([0-9A-F]{8})\]', ln)
        if m:
            cur = r2o.get(secs[int(m.group(1), 16) - 1] + int(m.group(2), 16))
            continue
        if cur is None:
            continue
        m = re.search(r'S_(?:BP|REG)REL32: .*Type:\s+(\S+), ', ln)
        if m:
            t = tok(m.group(1))
            nm = T.cname(t)
            if nm:
                out[cur].add(nm)
    return out


def odr_check(ctx, finds_out):
    """one class name defined with different sizes in different units of OUR build (ODR violation: the layout a
    function sees depends on which header copy its unit included)"""
    for nm, ss in sorted(ctx.types.allsizes.items()):
        if len(ss) > 1 and OURS_RE.match(nm):
            finds_out.append({'sect': 'ODR', 'kind': 'ODR', 'cls': nm, 'off': 0, 'member': '',
                              'ours': 'sizes ' + '/'.join('%#x' % s for s in sorted(ss)), 'evid': 'our PDB',
                              'n': 0, 'fns': [], 'impact': [], 'tier': 'OURS', 'ex': [], 'all100': False,
                              'detail': 'one name, %d different definitions in our build' % len(ss)})


def dup_check(ctx, finds_out):
    """SUBSTITUTE: the original passes a stack object to a callee as class A (our callee's parameter type) while
    OUR version of that function declares the object as a different class B of the same size: B is a duplicate /
    placeholder of A. Every scalar leaf where A and B disagree (float vs int / pointer, or width) is listed."""
    T = ctx.types
    ours = fn_local_classes(ctx, dump(ctx.build, 's'))
    pairs = collections.defaultdict(set)
    for fn, aset in ctx.orig_stack.items():
        bset = ours.get(fn, ())
        for A in aset:
            if A in bset or A not in T.byname:
                continue
            na = T.size(T.byname[A])
            for B in bset:
                if B != A and B in T.byname and T.size(T.byname[B]) == na:
                    pairs[(A, B)].add(fn)
    for (A, B), fns in pairs.items():
        la = {o: (c, s_, pth) for o, c, s_, pth in prim_leaves(T, T.byname[A])}
        lb = {o: (c, s_, pth) for o, c, s_, pth in prim_leaves(T, T.byname[B])}
        fns = sorted(fns)
        impact = [f for f in fns if ctx.score.get(f, 0) < 1.0]
        common = set(la) & set(lb)
        agree = sum(1 for o in common if la[o][:2] == lb[o][:2])
        if len(la) > 1 and agree < 0.75 * max(len(la), len(lb)):
            continue  # not one struct declared twice (two objects sharing a frame slot, or unrelated)
        for o in sorted(common):
            ca, cb = la[o], lb[o]
            if ca[:2] == cb[:2]:
                continue
            fa = 'float' if ca[0] == 'float' else 'int'
            fb = 'float' if cb[0] == 'float' else 'int'
            if fa == fb and ca[1] == cb[1]:
                continue  # int vs pointer: not a code difference
            finds_out.append({
                'sect': 'DUP', 'kind': 'DUP', 'cls': B, 'off': o, 'member': cb[2],
                'ours': '%s (%d)' % (cb[0], cb[1]), 'evid': '%s%s is %s (%d)' % (A, ca[2], ca[0], ca[1]),
                'n': len(fns), 'fns': fns, 'impact': impact, 'tier': 'OURS', 'ex': [],
                'all100': not impact, 'detail': 'our %s stands in for %s (the original passes it as %s in %d '
                                                'function(s)); same size %#x' % (B, A, A, len(fns), T.size(T.byname[A]))})


def fmt_kinds(evs):
    c = collections.Counter(e[3] + ('/%d' % e[4] if e[3] in ('st', 'ld', 'push', 'int') and e[4] != 4 else '')
                            for e in evs)
    return ' '.join('%s:%d' % kv for kv in c.most_common(6))


SECTS = ['SIZE', 'ODR', 'BEYOND', 'FLOAT-INT', 'TYPE-COPY', 'DUP', 'WIDTH', 'SIGN', 'ARRAY', 'ARRAY-RUN', 'EMBED', 'MIXED', 'BEYOND-BASE', 'WIDTH-WEAK',
         'UNDECLARED']


def rank(f):
    tw = {'CONFIRMED': 2, 'UNPAIRED': 1, 'MATCHED': 0, 'OURS': 1}[f['tier']]
    return (-len(f['impact']), -tw, -f['n'])


def score_str(ctx, fn):
    if fn not in ctx.recomp:
        return '%#x(unpaired)' % fn
    s = ctx.score.get(fn, 0) * 100
    return '%#x(%s)' % (fn, '100' if s >= 100 else '%.1f' % s)


def write_report(ctx, finds, path, meta):
    L = ['# typeaudit: member types / struct sizes the original implies vs our headers', '',
         'Generated by `python tools/typeaudit.py` (worker ta1; method in the tool docstring). %s' % meta, '',
         'Columns: class +offset (member path in our layout), our type, evidence (event kind:count; f4/f8 x87 '
         'float/double, fimm float-looking immediate, int integer arithmetic/compare, iimm integer immediate, ptr '
         'loaded and dereferenced, iidx used as an index, sx/zx movsx/movzx, st/ld plain mov, stride walk), tier '
         '(CONFIRMED = an evidence instruction is orig-only in reccmp\'s diff; MATCHED = our code already does the '
         'same there; UNPAIRED = only undecompiled functions), impact = functions below 100% (or unpaired) behind '
         'the verdict (functions with SUPPORTING evidence, not every function touching the field); then those functions '
         'with scores and example instruction addresses. BEYOND-BASE = past-the-end accesses on a class something '
         'derives from (or sObjectDesc): usually a downcast, not a header error.', '']
    L.append('Counts: ' + ', '.join('%s %d' % (s, sum(1 for f in finds if f['sect'] == s)) for s in SECTS))
    L.append('')
    def table(fs, lim):
        L.append('| # | class +off (member) | ours | evidence | tier | impact | functions (score) | example insns | note |')
        L.append('|---|---|---|---|---|---|---|---|---|')
        for i, f in enumerate(fs[:lim]):
            fns = ' '.join(score_str(ctx, fn) for fn in (f['impact'] or f['fns'])[:5])
            if len(f['impact'] or f['fns']) > 5:
                fns += ' +%d' % (len(f['impact'] or f['fns']) - 5)
            L.append('| %d | %s +%#x %s | %s | %s | %s | %d/%d | %s | %s | %s |' % (
                i + 1, f['cls'], f['off'], f['member'].lstrip('.'), f['ours'], f['evid'].replace('|', '/'), f['tier'],
                len(f['impact']), len(f['fns']), fns, ' '.join('%#x' % x for x in f['ex']), f['detail']))
        if len(fs) > lim:
            L.append('')
            L.append('(%d more rows: `--json`)' % (len(fs) - lim))
        L.append('')

    main = [f for f in finds if f['tier'] != 'MATCHED']
    top = sorted([f for f in main if f['sect'] not in ('UNDECLARED', 'WIDTH-WEAK', 'MIXED', 'EMBED', 'BEYOND-BASE')],
                 key=lambda f: (-len(f['impact']), SECTS.index(f['sect']), -f['n']))
    L.append('## Top 25 by impact (all sections except UNDECLARED / WIDTH-WEAK / MIXED / EMBED / BEYOND-BASE; MATCHED excluded)')
    L.append('')
    table(top, 25)
    for s in SECTS:
        fs = sorted([f for f in main if f['sect'] == s], key=rank)
        if not fs:
            continue
        L.append('## %s (%d)' % (s, len(fs)))
        L.append('')
        table(fs, 150 if s != 'UNDECLARED' else 60)
    L.append('# Appendix: MATCHED rows (every evidence instruction is aligned with ours: our source already reads the '
             'field that way through a cast / union / placeholder, or the attribution is wrong). Low priority.')
    L.append('')
    for s in SECTS:
        fs = sorted([f for f in finds if f['sect'] == s and f['tier'] == 'MATCHED'], key=rank)
        if not fs:
            continue
        L.append('## MATCHED %s (%d)' % (s, len(fs)))
        L.append('')
        table(fs, 25)
    open(path, 'w', encoding='utf-8').write('\n'.join(L) + '\n')


# ------------------------------------------------------------------------------------------------ validation

KNOWN = [
    ('sMiniFigDesc size 0x68 (real 0x64)', lambda f: f['sect'] == 'SIZE' and f['cls'] == 'sMiniFigDesc'),
    ('sInitOverlayProps +0x34 int (real float)', lambda f: f['cls'] == 'sInitOverlayProps' and f['off'] == 0x34 and f['sect'] in ('FLOAT-INT', 'TYPE-COPY')),
    ('sSpriteDescN +0x40 int (real float)', lambda f: f['off'] == 0x40 and 'sSpriteDescN' in (f['cls'] + f['ours']) and f['sect'] in ('FLOAT-INT', 'TYPE-COPY', 'DUP')),
    ('cGameManager +0x80d0 five ints (real int[5])', lambda f: f['cls'] == 'cGameManager' and 0x80d0 <= f['off'] <= 0x80e0 and f['sect'] in ('ARRAY', 'ARRAY-RUN')),
    # sSkidColor: the fix was a ctor store ORDER; a WIDTH-WEAK row on it persists after the fix, so it is not a hit
    ('sSkidColor byte order (ctor store order only)', lambda f: False),
    ('effectspawner path buffer (stack local char[0x100])', lambda f: False),
    ('terrainrender wireframe colour dword (local)', lambda f: False),
]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--build', default=os.path.join(ROOT, 'build'))
    ap.add_argument('--out')
    ap.add_argument('--json')
    ap.add_argument('--fn')
    ap.add_argument('--field')
    ap.add_argument('--validate', action='store_true')
    ap.add_argument('--controls', type=int, default=0, help='print N random findings whose functions are all at 100%%')
    a = ap.parse_args()
    ctx = Context(a.build)
    if a.fn:
        fn = int(a.fn, 16)
        fs = FnScan(ctx, fn, ctx.sizes.get(fn, 0), ctx.ours_proc.get(fn))
        fs.analyse()
        print('proc', ctx.ours_proc.get(fn), 'typed stack', fs.typed_stack)
        for ev in fs.ev:
            cls, off, kind, size, ia, extra = ev
            lf = ctx.leaf(cls, off) or {}
            print('%#x %s+%#x %s/%d %s -> %s %s %s' % (ia, cls, off, kind, size, extra if extra is not None else '',
                  lf.get('kind'), lf.get('decl'), lf.get('path')))
        for s in fs.sizes:
            print('size', s)
        for l in fs.links:
            print('link', l)
        return
    funcs = fn_list(ctx)
    events, links, sizes = gather(ctx, funcs, progress=True)
    if a.field:
        c_, o_ = a.field.split('+')
        o_ = int(o_, 16)
        for (fn, cls, off, kind, size, ia, extra) in events:
            k, lf = key_of(ctx, cls, off)
            if k and k[1] == c_ and k[2] == o_ or (cls == c_ and off == o_):
                print('%s %#x %s+%#x %s/%d %s %s' % (score_str(ctx, fn), ia, cls, off, kind, size,
                                                    extra if extra is not None else '', lf.get('path') if lf else ''))
        return
    finds = judge(ctx, events, links, sizes)
    dup_check(ctx, finds)
    odr_check(ctx, finds)
    if a.json:
        json.dump(finds, open(a.json, 'w'), indent=1, default=list)
    if a.validate:
        print('known cases (recall):')
        hit = 0
        for name, pred in KNOWN:
            m = [f for f in finds if pred(f)]
            hit += bool(m)
            print('  %-50s %s' % (name, ('FLAGGED: ' + '; '.join('%s %s +%#x %s [%s]' % (
                f['sect'], f['cls'], f['off'], f['evid'], f['tier']) for f in m[:3])) if m else 'missed'))
        print('recall %d/%d' % (hit, len(KNOWN)))
    if a.controls:
        import random
        ctl = [f for f in finds if f['all100'] and f['sect'] not in ('UNDECLARED', 'WIDTH-WEAK')]
        random.seed(17)
        print('controls: %d findings with every function at 100%% (of %d)' % (len(ctl), len(finds)))
        for f in random.sample(ctl, min(a.controls, len(ctl))):
            print('  %s %s +%#x %s | %s | %s | %s' % (f['sect'], f['cls'], f['off'], f['member'], f['ours'], f['evid'],
                                                      ' '.join('%#x' % x for x in f['fns'][:3])))
    meta = '%d original functions scanned, %d events, %d findings.' % (len(funcs), len(events), len(finds))
    print(meta)
    if a.out:
        write_report(ctx, finds, a.out, meta)
        print('wrote', a.out)


if __name__ == '__main__':
    main()
