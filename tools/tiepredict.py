#!/usr/bin/env python
"""tiepredict.py - show how VC6 c2 orders the operands of commutative operations in a unit, and which orders are
decided by a NUMBERING TIE (notes/vc6_numbering.md section 9, matching_rules X15/X16).

usage:
  python tools/tiepredict.py src/unit.cpp [--fn SUBSTR | --fn 0xADDR] [--all] [--raw]

c2 sorts the operand list of every commutative tuple (int/float + * & | ^) with the comparator FUN_1070f6ae
(0x1070f6b4: unsigned compare of the operand rank key at node+0xc); the operand with the LARGER key is evaluated /
loaded first (`fld [a]; fmul [b]`, `mov r,[a]; imul r,[b]`); equal keys keep the list order. The key is
  height << 24 | count << 16 | hash16
and hash16 of a memory operand [base+disp] is (disp + op - 0x145 + 0x100 * hash(base)) & 0xffff, with
hash(user symbol) = id << 5 and hash(optimizer temp) = id << 6 - so between two same-shape memory operands only the
base symbols' ids MOD 8 (user symbols: params, locals, inline-expansion symbols) or MOD 4 (optimizer temps) decide.

The tool READS each key from c2 at the compare; it does not compute one, so no formula here can be wrong. How c2 builds
the key (matching_rules I111, FUN_1070da9a): height = the first child's; a later child that is higher gives its height + 1,
an equal one + 1, a lower one nothing; tuple kind 0x0e adds 7, kind 0x12 adds 5. count (8 bits) = 1 + the children's
counts, a constant leaf 0. The index register is not hashed. hash16 of an n-ary node = op - 0x145 + sum(key16(child i) << i),
children in sorted order: a product of two fields a*b (a first) ranks by 32*id(a) + 64*id(b), which WRAPS when
id(a) + 2*id(b) passes 0x800. So a uniform id shift can reorder the TERMS of a dot without touching any pair (op231).

This tool compiles the unit with the build's real cl.exe and flags under a breakpoint logger (no source change) and
prints, per function, every operand compare: both keys decoded, the operands (kind, displacement, base symbol and its
id), the order c2 chose, and for hash-decided compares what id change would flip it. Pick the function with --fn
(substring of the decorated name, or an original address whose `// FUNCTION:` annotation is in the unit).
Only compares whose two keys share the high 16 bits (same shape) are printed unless --all (--all also shows the
compares made before the global optimizer; their operands are re-sorted later, so they never decide the code).

Optimizer temps (cmp6, notes/vc6_numbering.md section 10): every temp is a VALUE-NUMBERING table entry. The global
optimizer's sub-pass FUN_10711209 walks the function's tuple list (block order) and looks every expression tuple up
in the VN table (FUN_10707fc4: op + type + operands); a MISS inserts an entry (FUN_10707e22) and gives it a fresh temp
(FUN_10707ebc, symbol kind 0xf, own 32-record pools without reuse); a hit (same op/type/operands seen earlier) makes
none. After the walk the stores (op 0x15b) are entered (FUN_10708c14). So temp id mod 4 = (number of earlier misses)
mod 4. --temps prints them in creation order: `t#id (temp #n, id&3): op(operands) [walk | walk:operand-load |
stores | other]`, operands as sym#id(name), t#id(#n), constants, [..+disp]; --plain prints the same id-free
("temp #n: ...") so two source variants can be diffed to see which construct added or removed a value. Every hash
compare that involves a temp names the temp's expression.

User symbols (cx10, notes/vc6_symbol_ids.md): --ids lists every user symbol record of the function in CREATION order
(sites 0x1071db70 for parameters / locals / an expansion's this, FUN_10703ba0 for the pieces of an aggregate) with
its id, kind, name, for a piece offset:size and type (int / flt / blk), and every free (FUN_10706247: a freed record
keeps its id and the next allocation reuses it, so the symbols of inline expansions recycle ids). Compares are then
annotated with the names: sym#12(target+0:flt4) vs sym#11(p_s). --quiet prints only the annotated compares.
--cl "/DV=1" passes extra cl options (probe files with #if variants).
"""
import argparse
import glob
import os
import shutil
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
SHARED = os.environ.get('LR2_SHARED') or ROOT
if not os.path.isdir(os.path.join(SHARED, 'tools', 'msvc600-sp5')):
    # No env.sh sourced and this is a worktree: the toolchain lives in the main checkout (same as fscore.shared()).
    _main = os.path.join(os.path.dirname(os.path.dirname(ROOT)), 'lr2')
    if os.path.isdir(os.path.join(_main, 'tools', 'msvc600-sp5')):
        SHARED = _main
    else:
        sys.exit('toolchain not found under %s: source tools/env.sh (or set LR2_SHARED) first' % SHARED)
BIN =os.path.join(SHARED, 'tools', 'msvc600-sp5', 'VC98', 'Bin')
CMP_FN = 0x1070f6ae      # operand rank comparator (ecx, edx = operand nodes)
FN_START = 0x1071b95b    # per-function compile start, before any operand sort (ecx = function symbol; [ecx+0x18] = name)
VN_INSERT = 0x10707e22   # value-numbering table insert on a miss (edx = op, key operands in the list at 0x10799620)
SYM_MADE = 0x1071db7c    # symbol record just taken for an IL entity (esi = record, +0x1c = id; edi = entity, +0x18 = name)
PIECE_MADE = 0x10703c88  # FUN_10703ba0: piece record of an aggregate (esi = record, +0x20 size, +0x24 offset; edi = whole)
SYM_FREE = 0x10706247    # FUN_10706247: records of a symbol go back to the free list (ecx = first; chain at +0xc)
IL_SITES = {0x1071567e: 'param(first)', 0x10715618: 'param', 0x10714d21: 'local'}
TEMP_MADE = 0x10707ec6   # inside FUN_10707ebc right after the temp symbol record is taken (eax = record, +0x1c = id)
# --sums (op226): the n-ary operand list of a commutative node before / after the key sort, and the list the tree
# linearizer FUN_1070e114 folds left-deep (((t0 op t1) op t2) op t3). register = the node that owns the list.
SUM_PRE = {0x1070d8f7: 'ebp', 0x1070da85: 'ebx'}
SUM_LIN = {0x1070e18e: 'ebx'}
SUM_N = 5                # operands dumped per list
SUM_D = 17               # dumps per operand
WHERE = {0x107115dc: 'walk', 0x10711250: 'walk:operand-load', 0x10711676: 'stores', 0x10708c77: 'stores'}
OPS = {0x16d: '+', 0x16e: '-', 0x16f: '*', 0x14c: 'load', 0x15b: 'store', 0x15d: 'value'}


def opnd_text(node, sym, name):
    if len(node) < 10:
        return '?'
    k = node[2] & 0xff
    if k in (1, 2) and len(sym) > 7:
        if (sym[1] & 0xff) == 3:
            return 't#%x' % sym[7]
        nm = dstr(name) if name else ''
        nm = nm if nm and all(32 < ord(c) < 127 for c in nm) else ''
        return 'sym#%x%s' % (sym[7], ('(' + nm + ')') if nm else '')
    if k == 7:
        v = node[6]
        return '%d' % (v - (1 << 32) if v & 0x80000000 else v) if v < 0x10000 or v > 0xffff0000 else '%#x' % v
    if k == 6:
        disp = node[9] - (1 << 32) if node[9] & 0x80000000 else node[9]
        return '[..%+#x]' % disp
    return 'k%d' % k


def vn_text(pending, temps):
    """pending = (op, dumps of the VN insert breakpoint) -> 'op(a, b)' with temps named by ordinal."""
    op, ds = pending
    n = len([w for w in (ds[1] if len(ds) > 1 else [])[:2] if w])
    args = []
    for i in range(min(n, 2)):
        b = 2 + 3 * i
        if len(ds) > b + 2:
            t = opnd_text(ds[b], ds[b + 1], ds[b + 2])
            m = re.match(r't#([0-9a-f]+)$', t)
            if m and int(m.group(1), 16) in temps:
                t += '(#%d)' % temps[int(m.group(1), 16)][0]
            args.append(t)
    return '%s(%s)' % (OPS.get(op, 'op%x' % op), ', '.join(args))


def build_dbg():
    out = os.path.join(ROOT, 'build', 'tiepredict')
    os.makedirs(out, exist_ok=True)
    exe = os.path.join(out, 'dbg.exe')
    src = os.path.join(HERE, 'tiepredict_dbg.c')
    if not os.path.exists(exe) or os.path.getmtime(exe) < os.path.getmtime(src):
        env = dict(os.environ)
        vc = os.path.join(SHARED, 'tools', 'msvc600-sp5', 'VC98')
        env['INCLUDE'] = os.path.join(vc, 'Include')
        env['LIB'] = os.path.join(vc, 'Lib')
        env['PATH'] = BIN + os.pathsep + os.path.join(SHARED, 'tools', 'msvc600-sp5', 'Common', 'MSDev98', 'Bin') + \
            os.pathsep + env.get('PATH', '')
        r = subprocess.run([os.path.join(BIN, 'cl.exe'), '-nologo', '-Fe' + exe, '-Fo' + os.path.join(out, 'dbg.obj'),
                            src], capture_output=True, text=True, env=env, cwd=out, timeout=300)
        if not os.path.exists(exe):
            sys.exit('cannot build %s:\n%s%s' % (exe, r.stdout, r.stderr))
    return exe


def flags():
    fm = os.path.join(ROOT, 'build', 'CMakeFiles', 'lr2.dir', 'flags.make')
    if not os.path.exists(fm):
        sys.exit('no build/CMakeFiles/lr2.dir/flags.make: run tools/cmp.sh once')
    t = open(fm).read()
    inc = re.search(r'^CXX_INCLUDES = (.*)$', t, re.M).group(1).split()
    fl = re.search(r'^CXX_FLAGS = (.*)$', t, re.M).group(1).split()
    fl = [f for f in fl if f not in ('/Z7',)]
    # Game units also get the Platform SDK Win32 headers as a per-source trailing /I (hsolve6, CMakeLists.txt), which
    # flags.make does not carry: append it when the build extracted them.
    psdk = os.path.join(ROOT, 'build', 'psdkinc')
    tail = ['/I' + psdk.replace('\\', '/')] if os.path.exists(os.path.join(psdk, 'Windows.h')) else []
    return fl + inc + tail


# A function name in a source signature: [Class::]name / ~name / operatorX, followed by "(".
SIG_RE = re.compile(r'(?:\b(\w+)\s*::\s*)?(\boperator\s*(?:\(\)|\[\]|(?:new|delete)\b|[-+*/%^&|~!=<>,]+)|~?\b\w+)\s*\(')
# VC6 decorated-name codes of the operators ("??4cFoo@@..." is cFoo::operator=).
OPCODES = {'new': '2', 'delete': '3', '=': '4', '>>': '5', '<<': '6', '!': '7', '==': '8', '!=': '9', '[]': 'A',
           '->': 'C', '*': 'D', '++': 'E', '--': 'F', '-': 'G', '+': 'H', '&': 'I', '->*': 'J', '/': 'K', '%': 'L',
           '<': 'M', '<=': 'N', '>': 'O', '>=': 'P', ',': 'Q', '()': 'R', '~': 'S', '^': 'T', '|': 'U', '&&': 'V',
           '||': 'W', '*=': 'X', '+=': 'Y', '-=': 'Z', '/=': '_0', '%=': '_1', '>>=': '_2', '<<=': '_3', '&=': '_4',
           '|=': '_5', '^=': '_6'}


def signature(line):
    """-> (cls or None, name) of the function defined on this source line, or None. Operators come back as
    'operator=' etc. (no blank)."""
    for m in SIG_RE.finditer(line.split('//')[0]):
        name = re.sub(r'\s+', '', m.group(2))
        if name not in ('if', 'while', 'for', 'return', '__declspec'):
            return m.group(1), name
    return None


def resolve_unit(unit):
    """Accepts src/x.cpp, x.cpp or x (from any directory), optionally with ":0xADDR" appended.
    -> (absolute path, address string or None); exits with a clear message when there is no such file (a bare name used
    to reach cl.exe and come back as an unexplained "compile failed under the logger")."""
    m = re.match(r'^(.*):(0x[0-9a-fA-F]+)$', unit)
    unit, addr = (m.group(1), m.group(2)) if m else (unit, None)
    for p in (unit, os.path.join(ROOT, unit), os.path.join(ROOT, 'src', unit), os.path.join(ROOT, 'src', unit + '.cpp')):
        if os.path.isfile(p):
            return os.path.abspath(p), addr
    sys.exit('no such unit: %s (looked in . , %s and its src/)' % (unit, ROOT))


def log_tail(log, n=1500):
    """The compiler's output under the debugger goes to the DBG_OUT log, not to stdout: its non-breakpoint lines."""
    if not os.path.exists(log):
        return '(no log)'
    with open(log, encoding='latin-1') as f:
        return ''.join(l for l in f if not l.startswith('BP '))[-n:]


def fn_filter(unit, fn):
    if not fn:
        return None
    if re.match(r'^0x[0-9a-fA-F]+$', fn):
        src = open(unit, encoding='latin-1').read().split('\n')
        for i, l in enumerate(src):
            if re.search(r'//\s*FUNCTION:\s*LEGORACERS2\s+%s\b' % fn, l, re.I):
                for l2 in src[i + 1:i + 4]:
                    s = signature(l2)
                    if s:
                        return (s[1], s[0])
        sys.exit('no // FUNCTION: %s in %s' % (fn, unit))
    return (fn, None)


def fn_match(filt, cur):
    """does the decorated (or plain) function name `cur` name the function of fn_filter's (name, cls)? Exact on the
    decorated form: `?Initialise@cWorldRain@@` must not select `?InitialiseObject@cWorldRainManager@@`."""
    name, cls = filt
    if name.startswith('operator') and name[8:] in OPCODES:
        pre = '??' + OPCODES[name[8:]]
        return cur.startswith(pre) and (not cls or cls in cur[len(pre):].split('@@')[0].split('@'))
    if cur.startswith('??0') or cur.startswith('??1'):     # (scb1) constructor / destructor: ??0cFoo@@ / ??1cFoo@@
        parts = cur[3:].split('@@')[0].split('@')
        want = parts[0] if cur[2] == '0' else '~' + parts[0]
        return want == name and (not cls or cls == parts[0])
    if cur.startswith('?'):
        parts = cur[1:].split('@@')[0].split('@')
        if parts[0] != name:
            return False
        return not cls or cls in parts[1:]
    if cur.startswith('_') and cur[1:].split('@')[0] == name:      # __cdecl / __stdcall C names
        return not cls
    return cur == name and not cls


def words(s):
    try:
        return [int(x, 16) for x in s.split()]
    except ValueError:
        return []


def dstr(ws):
    b = b''.join(w.to_bytes(4, 'little') for w in ws)
    return b.split(b'\0')[0].decode('latin-1')


def describe(n, base, bsym, sym, name):
    """n: operand node dwords; base: [n+0x28] node; bsym: base node's symbol; sym: [n+0x14] (symbol of a leaf);
    name: the leaf symbol's name (symbol +0x18). Returns (text, (form, kind, id))."""
    if len(n) < 11:
        return '?', None
    kind = n[2] & 0xff
    if kind == 6 and len(base) > 2:                         # indirect memory [base + disp]
        bk = base[2] & 0xff
        disp = n[9] - (1 << 32) if n[9] & 0x80000000 else n[9]
        if bk in (1, 2) and len(bsym) > 7:
            t = 'tmp' if (bsym[1] & 0xff) == 3 else 'sym'
            return '[%s#%x%+#x]' % (t, bsym[7], disp), ('mem', t, bsym[7])
        return '[expr%+#x]' % disp, None
    if kind in (1, 2) and len(sym) > 7:
        t = 'tmp' if (sym[1] & 0xff) == 3 else 'sym'
        nm = dstr(name) if name else ''
        nm = nm if nm and all(32 < ord(c) < 127 for c in nm) else ''
        off = ''
        return '%s#%x%s%s' % (t, sym[7], off, ('(' + nm + ')') if nm else ''), ('leaf', t, sym[7])
    if kind == 7:
        return 'const', None
    return 'expr(op %x)' % n[1], None


LIVE = {}            # --ids: id -> current owner text (ids are recycled inside one function)
TYPES = {3: 'int', 4: 'flt', 5: 'blk'}


def ids_line(addr, ds, cur, show):
    """--ids: one line per user symbol record taken or freed, in c2's order; keeps LIVE current."""
    def nm(ws):
        t = dstr(ws) if ws else ''
        return t if t and all(32 < ord(c) < 127 for c in t) else '?'
    if addr == SYM_FREE:
        if ds and len(ds[0]) > 7 and ds[0][7] and (ds[0][1] & 0xff) not in (0, 3, 0x10):
            ids = [d[7] for d in ds[:4] if len(d) > 7 and d[7]]
            if show:
                print('%-28s   free  %s' % (cur[:28], ' '.join('sym#%x(%s)' % (i, LIVE.get(i, '?')) for i in ids)))
        return
    if len(ds) < 4 or len(ds[0]) < 10:
        return
    rec = ds[0]
    chain = [w for w in ds[3] if 0x10700000 <= w < 0x107b0000]
    if addr == SYM_MADE:
        ent = ds[1]
        site = next((IL_SITES[w] for w in chain if w in IL_SITES), 'other %x' % (chain[1] if len(chain) > 1 else 0))
        off = ent[3] - (1 << 32) if ent[3] & 0x80000000 else ent[3]
        LIVE[rec[7]] = nm(ds[2]).lstrip('_')
        if show:
            print('%-28s sym#%-3x %-12s %-14s frame%+d size %d' % (cur[:28], rec[7], site, nm(ds[2]), off,
                                                                 ent[4] if len(ent) > 4 else 0))
    else:
        ty = rec[4] & 0xffff
        tn = TYPES.get(ty >> 12, '%x' % (ty >> 12))
        when = 'read' if 0x1071bbe6 in chain else 'late %x' % (chain[1] if len(chain) > 1 else 0)
        LIVE[rec[7]] = '%s+%d:%s%d' % (nm(ds[2]).lstrip('_'), rec[9], tn, rec[8])
        if show:
            print('%-28s sym#%-3x %-12s %s+%d:%d %s (piece of sym#%x) [%s]' % (
                cur[:28], rec[7], 'field', nm(ds[2]), rec[9], rec[8], tn, ds[1][7], when))


def sum_tokens(reg):
    """debugger tokens for one n-ary list: the node, then per operand: the operand, its definition tree (a temp leaf
    whose symbol +0x14 points to the tree), and kid 1 / kid 2 of the product (node, base node, base symbol, leaf symbol
    is not needed) read through either form."""
    out = ['%s+0:12' % reg, 'esp+0:12']
    op = '[%s+0x18]' % reg
    for _ in range(SUM_N):
        tree = '[[%s+0x14]+0x14]' % op
        out += [op + '+0:12', tree + '+0:12']
        for t in (op, tree):
            k = '[%s+0x18]' % t
            for kid in (k, '[%s+0]' % k):
                out.append(kid + '+0:12')
                out.append('[[%s+0x28]+0x14]+0:8' % kid)
        out.append('[%s+0x14]+0:8' % op)
        k = '[[%s+0x18]+0x18]' % tree                    # factors under a paren wrapper (op162) of the product
        for kid in (k, '[%s+0]' % k):
            out += [kid + '+0:12', '[[%s+0x28]+0x14]+0:8' % kid, '[%s+0x14]+0:8' % kid]
        op = '[%s+0]' % op
    return out


def sum_line(addr, ds, cur, temps, minops):
    """--sums: one block per n-ary commutative list"""
    if len(ds) < 2 + SUM_D * SUM_N or len(ds[0]) < 12:
        return
    node = ds[0]
    terms = []
    for i in range(SUM_N):
        o = ds[2 + SUM_D * i:2 + SUM_D * (i + 1)]
        n = o[0]
        if not n[1] and not n[2]:
            break

        def kid(k, bs, ls=()):
            if k[2] & 0xff in (1, 2) and len(ls) > 7 and ls[7]:
                tmp = (ls[1] & 0xff) == 3
                return '%s#%x%s {%08x}' % ('t' if tmp else 'sym', ls[7], '=#%d' % temps[ls[7]][0] if tmp and ls[7] in temps
                                           else '' if tmp else '(%s)' % LIVE.get(ls[7], '?'), k[3])
            if k[2] & 0xff != 6 or len(bs) < 8 or not bs[7]:
                return 'op%x k%d {%08x}' % (k[1], k[2] & 0xff, k[3])
            tmp = (bs[1] & 0xff) == 3
            disp = k[9] - (1 << 32) if k[9] & 0x80000000 else k[9]
            t = '[%s#%x%s%+#x]' % ('tmp' if tmp else 'sym', bs[7], '' if tmp else '(%s)' % LIVE.get(bs[7], '?'), disp)
            if tmp and bs[7] in temps:
                t += '=#%d' % temps[bs[7]][0]
            return '%s {%08x}' % (t, k[3])
        kind = n[2] & 0xff
        if 1 << (kind & 31) & 0xffe == 0:                # expression node in place
            txt = '%s(%s, %s)' % (OPS.get(n[1], 'op%x' % n[1]), kid(o[2], o[3]), kid(o[4], o[5]))
        elif kind in (1, 2) and o[10][5] and 0x145 <= o[1][1] < 0x200:    # leaf temp with a definition tree (+0x14)
            txt = '%s<-%s(%s, %s)' % ('t#%x' % o[10][7], OPS.get(o[1][1], 'op%x' % o[1][1]), kid(o[6], o[7]),
                                      kid(o[8], o[9]))
            if o[1][1] == 0x162 and len(o[6]) > 2 and o[6][1] in OPS:
                txt = 't#%x<-(%s(%s, %s))' % (o[10][7], OPS[o[6][1]], kid(*o[11:14]), kid(*o[14:17]))
            if o[10][7] in temps:
                txt = '#%d ' % temps[o[10][7]][0] + txt
        else:
            txt = '%s' % ('leaf#%x' % o[10][7] if len(o[10]) > 7 else '?')
        terms.append((n[3], txt))
        if not n[0]:
            break
    if len(terms) < minops or node[1] not in (0x16d, 0x16f):
        return
    what = 'linearize (left-deep)' if addr in SUM_LIN else 'pre-sort (keys of this round)'
    print('%-28s SUM %s%s type %04x %s ret %x' % (cur[:28], '' if temps else 'pre-opt ', OPS.get(node[1], '?'), node[2] >> 16, what,
                                                next((w for w in ds[1] if 0x10700000 <= w < 0x107b0000), 0)))
    for i, (k, t) in enumerate(terms):
        print('    t%d %08x  %s' % (i, k, t))


def flip_hint(a, b):
    """a, b = (form, kind, id) of two same-shape operands: which number decides."""
    if not a or not b:
        return ''
    if a[0] == 'mem' and b[0] == 'mem':
        def v(x):
            return (x[2] & 7) if x[1] == 'sym' else 2 * (x[2] & 3)
        return 'base fields %d vs %d (user sym: id&7, temp: 2*(id&3))' % (v(a), v(b))
    if a[0] == 'leaf' and b[0] == 'leaf':
        return 'leaf hash: id<<5 (user) / id<<6 (temp), low 16 bits: the larger goes first'
    return ''


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('--fn')
    ap.add_argument('--all', action='store_true', help='also print compares decided by shape (height/count)')
    ap.add_argument('--raw', action='store_true')
    ap.add_argument('--temps', action='store_true',
                    help='also list the optimizer temps in creation order (value-numbering inserts, see below)')
    ap.add_argument('--plain', action='store_true',
                    help='with --temps: id-free lines ("temp #n: expr") to diff two source variants')
    ap.add_argument('--quiet', action='store_true', help='with --ids: only annotate the compares, no creation list')
    ap.add_argument('--cl', default='', help='extra cl options, e.g. "/DV=1" (probes)')
    ap.add_argument('--ids', action='store_true', help='list every user symbol piece in creation order')
    ap.add_argument('--cmp-tok', action='append', default=[], metavar='TOKEN',
                    help='raw debugger token for the comparator breakpoint (tiepredict_dbg.c syntax), e.g. '
                         '`s0=edx@4896 w=s0+0xc=1c008` = save the edx node at hit 4896 and force its key at every later '
                         'hit (node-sticky force; imulorder.py)')
    ap.add_argument('--sums', type=int, nargs='?', const=3, default=0, metavar='MINOPS',
                    help='dump every n-ary + / * list of MINOPS (default 3) or more operands: each term with its full key '
                         'and the keys of its two factors, before the sort and as folded left-deep (op226, '
                         'vc6_numbering.md 12)')
    ap.add_argument('--hits-shape', action='store_true',
                    help='with --hits: also record the hits of post-optimizer SHAPE compares between two memory operands '
                         '(an RMW `x = [p+d] OP x` with d != 0: the [p+d] address is a height-1 tree; imulorder.py --shape)')
    ap.add_argument('--hits', action='store_true',
                    help='after the compares, print every comparator hit of each hash pair: '
                         '`HITS <X> | <Y> : hit:side:kecx:kedx ...` with side A = the X operand came in ecx '
                         '(input for --poke; tools/imulorder.py)')
    ap.add_argument('--poke', action='append', default=[], metavar='HIT:REG+OFF=HEXVAL',
                    help='FORCE a compare: at comparator hit HIT (BP hit number in log.txt) write HEXVAL at REG+OFF, '
                         'e.g. 5372:edx+0xc=13200 raises the edx operand rank key (xp1). The forced u.obj / u.asm '
                         'stay in the printed build/tiepredict/tiepredict-* directory')
    a = ap.parse_args()
    if a.plain:
        a.temps = True
    unit = os.path.abspath(a.unit)
    filt = fn_filter(unit, a.fn)
    dbg = build_dbg()
    os.makedirs(os.path.join(ROOT, 'build', 'tiepredict'), exist_ok=True)
    old = sorted((p for p in glob.glob(os.path.join(ROOT, 'build', 'tiepredict', 'tiepredict-*'))), key=os.path.getmtime)
    for p in old[:-3]:          # each run leaves obj/asm/log (MBs with the VN breakpoints): keep the last 3
        shutil.rmtree(p, ignore_errors=True)
    tmp = tempfile.mkdtemp(prefix='tiepredict-', dir=os.path.join(ROOT, 'build', 'tiepredict'))
    bp = os.path.join(tmp, 'bp.txt')
    vn = ''
    for o in (0x10799620, 0x10799624):          # the VN key's operand list (up to 9 entries; 2 shown)
        vn += ' [abs+%#x]+0:12 [[abs+%#x]+0x14]+0:8 [[[abs+%#x]+0x14]+0x18]+0:6' % (o, o, o)
    open(bp, 'w').write(
        '%x [ecx+0x18]+0:24\n' % FN_START +
        '%x ecx+0:12 edx+0:12 [ecx+0x28]+0:8 [edx+0x28]+0:8 [[ecx+0x28]+0x14]+0:8 [[edx+0x28]+0x14]+0:8 '
        '[ecx+0x14]+0:8 [edx+0x14]+0:8 [[ecx+0x14]+0x18]+0:6 [[edx+0x14]+0x18]+0:6%s%s\n' % (CMP_FN, ''.join(
            ' w=%s@%s' % (pk.split(':', 1)[1], pk.split(':', 1)[0]) for pk in a.poke), ''.join(
            ' ' + t for t in a.cmp_tok)) +   # <= 12 dumps
        '%x esp+0:3 abs+0x10799620:3%s\n' % (VN_INSERT, vn) +   # always: compares name their temps
        '%x eax+0x1c:1 esp+0:24\n' % TEMP_MADE +
        ('%x esi+0:12 edi+0:16 [edi+0x18]+0:10 esp+0:40\n'
         '%x esi+0:12 edi+0:12 [[edi+0]+0x18]+0:10 esp+0:40\n'
         '%x ecx+0:12 [ecx+0xc]+0:12 [[ecx+0xc]+0xc]+0:12 [[[ecx+0xc]+0xc]+0xc]+0:12 esp+0:12\n'
         % (SYM_MADE, PIECE_MADE, SYM_FREE) if a.ids or a.sums else '') +
        ''.join('%x %s\n' % (ad, ' '.join(sum_tokens(rg)))
                for ad, rg in list(SUM_PRE.items()) + list(SUM_LIN.items()) if a.sums))
    log = os.path.join(tmp, 'log.txt')
    env = dict(os.environ)
    env['DBG_OUT'] = log
    vc = os.path.join(SHARED, 'tools', 'msvc600-sp5', 'VC98')
    env['INCLUDE'] = os.path.join(vc, 'Include')
    env['PATH'] = BIN + os.pathsep + env.get('PATH', '')
    cmd = [dbg, bp, os.path.join(BIN, 'cl.exe'), '/nologo', '/c'] + flags() + a.cl.split() + \
        ['/Fo' + os.path.join(tmp, 'u.obj'), '/FAs', '/Fa' + os.path.join(tmp, 'u.asm'), unit]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=900)
    if not os.path.exists(log):
        sys.exit('no log: %s %s' % (r.stdout, r.stderr))
    cur = '?'
    shown = 0
    seen = set()
    temps = {}             # temp id -> (ordinal, text)
    pending = None
    for line in open(log, encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        ds = [words(p.partition(':')[2]) for p in parts[1:]]
        if addr == FN_START:
            cur = dstr(ds[0]) if ds else '?'
            temps = {}
            LIVE.clear()
            continue
        if filt:
            name, cls = filt
            if not fn_match((name, cls), cur):
                continue
        if addr in (SYM_MADE, PIECE_MADE, SYM_FREE):
            ids_line(addr, ds, cur, a.ids and not a.quiet)
            continue
        if addr in SUM_PRE or addr in SUM_LIN:
            sum_line(addr, ds, cur, temps, a.sums)
            continue
        if addr == VN_INSERT:
            regs = dict(x.split('=') for x in head[3:] if '=' in x)
            pending = (int(regs.get('edx', '0'), 16), ds)
            continue
        if addr == TEMP_MADE:
            tid = ds[0][0] if ds and ds[0] else -1
            stack = [w for w in (ds[1] if len(ds) > 1 else []) if 0x10700000 <= w < 0x107b0000]
            where = next((WHERE[w] for w in stack if w in WHERE), 'other')
            txt = vn_text(pending, temps) if pending else '?'
            temps[tid] = (len(temps), '%s  [%s]' % (txt, where))
            if a.plain:      # id-free, for diffing two variants: temp ordinals only
                print('temp #%d: %s  [%s]' % (len(temps) - 1, re.sub(r't#[0-9a-f]+\(#(\d+)\)', r'#\1', txt), where))
            elif a.temps:
                print('%-40s t#%x (temp #%d, id&3=%d): %s  [%s]' % (cur[:40], tid, len(temps) - 1, tid & 3, txt, where))
            pending = None
            continue
        if addr != CMP_FN:
            continue
        if len(ds) < 8 or len(ds[0]) < 12 or len(ds[1]) < 12:
            continue
        na, nb = ds[0], ds[1]
        ka, kb = na[3], nb[3]
        same_shape = (ka >> 16) == (kb >> 16)
        if not same_shape and not a.all and not a.hits_shape:
            continue
        pre = not temps     # before the global optimizer: its operands (recycled kind-3 temps) are re-sorted later
        if pre and not a.all:
            continue
        da, ida = describe(na, ds[2], ds[4], ds[6], ds[8] if len(ds) > 8 else [])
        db, idb = describe(nb, ds[3], ds[5], ds[7], ds[9] if len(ds) > 9 else [])
        if a.ids:
            da, db = [re.sub(r'sym#([0-9a-f]+)(\([^)]*\))?', lambda m: 'sym#%s(%s)' % (m.group(1), LIVE.get(int(m.group(1), 16), '?')), t) for t in (da, db)]
        first = da if ka > kb else db if kb > ka else 'list order (tie: %s stays first)' % da
        x, y = sorted([(da, ka), (db, kb)])
        key = (cur, x, y)
        if not pre and (same_shape or (a.hits_shape and da.startswith('[') and db.startswith('['))):
            HITS.setdefault((cur, x[0], y[0]), []).append('%s:%s:%x:%x' % (head[2], 'A' if da == x[0] else 'B', ka, kb))
        if key in seen and not a.raw:      # the same pair is compared again by later sort passes
            continue
        seen.add(key)
        print('%-40s %s %08x vs %s %08x  -> %s first%s%s' % (
            cur[:40], da, ka, db, kb, first,
            '  [pre-opt, re-sorted later]' if pre else '  [hash]' if same_shape else '  [shape]',
            ('  ' + flip_hint(ida, idb)) if same_shape and not pre else ''))
        if same_shape and not pre:
            for d in (ida, idb):
                if d and d[1] == 'tmp' and d[2] in temps:
                    o, t = temps[d[2]]
                    print('%-40s     tmp#%x = temp #%d of the function: %s' % ('', d[2], o, t))
        if a.raw:
            print('   ', line.strip()[:400])
        shown += 1
    if not shown:
        print('no operand compares%s (function not compiled by the global optimizer, no commutative operands, or '
              'name filter %r did not match: decorated names seen are in %s)' % ('' if a.all else ' of equal shape',
                                                                                 filt, log))
    if a.hits:
        for (c, x, y), hs in HITS.items():
            print('HITS %s | %s : %s' % (x, y, ' '.join(hs)))
    print('log: %s' % log)


HITS = {}

if __name__ == '__main__':
    main()
