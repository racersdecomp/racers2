#!/usr/bin/env python
"""paritysolve.py - joint temp-parity solver for the X16 operand-order compares of one function (obb3, 2026-12-07).

Every commutative x87/int operand order is decided by c2's rank-key sort (X16, tools/tiepredict.py); between two
same-shape operands only hash16 decides, and hash16 of a memory operand [tmp+d] depends on the address temp id & 3, of
a temp leaf on id << 6, of a product / sum on its operands' hashes (H = big + 2*small + c, c per opcode). Optimizer temp
ids are value-numbering misses in walk order (X17), so a source edit that adds / removes ONE distinct value (e.g. a
float paren layer, DOUBLE-PAREN-FP-PSEUDO) shifts the id of every later temp by one: one edit flips compares far away.
This tool solves all those compares JOINTLY over a set of natural, tree-preserving source edits.

  python tools/paritysolve.py UNIT --fn FN dag                 # log the base, rebuild the hash DAG, self-check
  python tools/paritysolve.py UNIT --fn FN sites [--lines A-B]  # list candidate paren sites (no compile)
  python tools/paritysolve.py UNIT --fn FN measure [--lines A-B] [-j 4]
                                                           # compile every single-site variant, record its temp effect
  python tools/paritysolve.py UNIT --fn FN validate S1+S2 ...   # predicted vs real compare outcomes for site combos
  python tools/paritysolve.py UNIT --fn FN solve --want WANT.py [--max-edits 4] [--top 10]
  python tools/paritysolve.py UNIT --fn FN apply S1+S2 [-o OUT]  # write the edited unit (default: in place)

Model (each piece validated against real compiles, see notes/workers/obb3.md):
  leaves  [tmp#t+d] (height 0) = d + 7 + (t & 3) << 14      [sym#s+d] = d + 7 + (s & 7) << 13
          tmp#t leaf = t << 6                                sym#s leaf = s << 5          (all & 0xffff)
  value   an operand that is the result of an earlier commutative tuple: its hash is rebuilt from the sibling pair
          that tuple sorted (the earlier comparator hit whose two operands give H = big + 2*small + c, c in OPC).
  order   larger full key first (height << 24 | count << 16 | hash16); equal keys keep list order; the LAST hit of a
          pair decides (keys are recomputed between c2's sorts, X16-PUSH-FORM).
  sites   one site = add or remove one paren layer around a binary-operator node such that the C parse tree is unchanged
          AND the layer separates different operator families (a product inside a sum, a sum inside a product). A layer
          between same-family operators ((a + b) + c) is an ASSOCIATION BARRIER in VC6: removing it lets c2 regroup the
          float sum (measured 0x505ae0: ((z + y) + x) -> y + (z + x), fporder 1 event, behaviour change); --assoc
          offers those too, for research only. `measure` compiles each and records, from the id-free temp list
          (tiepredict --plain alignment), where temps were inserted / deleted. Combos are additive.
WANT.py:  def want(c): -> 'A' | 'B' | None    c = Compare (c.a, c.b canonical operand texts, c.first base winner,
          c.idx); None = keep the base outcome (default for every compare not mentioned). Or WANT = {canon: first}.
  python tools/paritysolve.py UNIT --fn FN emit S1 S1+S2 ... -o SPEC.py   # fscore --variant spec (whole body swapped)
  --fn takes a decorated-name prefix ('?Overlap@scOBox') or 0xADDR; --body 0xADDR picks the source body for sites/emit.

Use (lessons, obb3):
  * predicted compare outcomes are exact (215/216, 218/218, 213/215 on real compiles), but "kept = base outcome" is a
    weak proxy: the base is wrong on many non-target compares, so always rank solve's candidates with fscore
    (emit -> tools/fscore.py ADDR --variant SPEC.py). 0x505ae0: every 18/18-wanted form scored 73-89, the best real
    steps were 1-wanted-pair edits (82.45 -> 90.17 -> 90.38).
  * census without a WANT: `sites` -> `emit` every single id -> fscore (build/scratch-obb3/census.sh pattern); 40 free
    x87 rows -> 2 PERFECT + 3 gains from single product-paren edits (notes/workers/obb3.md).
  * site tags (psv1, 2026-12-07): a = first layer inside arithmetic (above); r = layer around a whole RHS / return
    value / call argument / compare operand (no neighbouring operator, never an association barrier); w = second
    layer around an already bracketed value (first layer stays: safe even between same-family operators);
    d = delete a layer (one of 2+ only, when the node needs one); l (--leaf) = layer around a call result / named
    value. --kinds arwdl filters. Every r / w site measured is a pure +1 temp insert; 0x4f8470 5 combos (r, w, up to
    3 edits, 7-18 flips) predicted == real on every compare. Census of the 22 old "0 sites" rows: r sites took
    0x41a810 0x463f40 0x501580 to 100 and 0x41a340 98.87 -> 99.62, an l site took 0x48d8d0 to 100; w sites never
    gained (notes/workers/psv1.md).
Data: build/paritysolve/<unit>-<fn>/ (base log, sites.json, per-site results). Needs `source tools/env.sh` and one
tools/cmp.sh (flags.make).
"""
import argparse
import difflib
import importlib.util
import itertools
import json
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import tiepredict as tp  # noqa: E402

OPC = (0x45, 0x46, 0x47, 0x48)      # c of H = big + 2*small + c seen for fadd / fmul (filled in by `dag` stats)


# ----------------------------------------------------------------------------------------------- compile + log
def run_logger(unit_path, fn, keep_dir=None):
    """Compile unit_path under the breakpoint logger. -> dict(temps=[(id, text)], hits=[Hit dict], asm=path)."""
    dbg = tp.build_dbg()
    base = keep_dir or os.path.join(ROOT, 'build', 'paritysolve', '_tmp')
    os.makedirs(base, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix='ps-', dir=base)
    bp = os.path.join(tmp, 'bp.txt')
    vn = ''
    for o in (0x10799620, 0x10799624):
        vn += ' [abs+%#x]+0:12 [[abs+%#x]+0x14]+0:8 [[[abs+%#x]+0x14]+0x18]+0:6' % (o, o, o)
    open(bp, 'w').write(
        '%x [ecx+0x18]+0:24\n' % tp.FN_START +
        '%x ecx+0:12 edx+0:12 [ecx+0x28]+0:8 [edx+0x28]+0:8 [[ecx+0x28]+0x14]+0:8 [[edx+0x28]+0x14]+0:8 '
        '[ecx+0x14]+0:8 [edx+0x14]+0:8 [[ecx+0x14]+0x18]+0:6 [[edx+0x14]+0x18]+0:6\n' % tp.CMP_FN +
        '%x esp+0:3 abs+0x10799620:3%s\n' % (tp.VN_INSERT, vn) +
        '%x eax+0x1c:1 esp+0:24\n' % tp.TEMP_MADE +
        '%x esi+0:12 edi+0:16 [edi+0x18]+0:10 esp+0:40\n' % tp.SYM_MADE +
        '%x esi+0:12 edi+0:12 [[edi+0]+0x18]+0:10 esp+0:40\n' % tp.PIECE_MADE)
    log = os.path.join(tmp, 'log.txt')
    env = dict(os.environ)
    env['DBG_OUT'] = log
    vc = os.path.join(tp.SHARED, 'tools', 'msvc600-sp5', 'VC98')
    env['INCLUDE'] = os.path.join(vc, 'Include')
    env['PATH'] = tp.BIN + os.pathsep + env.get('PATH', '')
    cmd = [dbg, bp, os.path.join(tp.BIN, 'cl.exe'), '/nologo', '/c'] + tp.flags() + \
        ['/Fo' + os.path.join(tmp, 'u.obj'), '/FAs', '/Fa' + os.path.join(tmp, 'u.asm'), unit_path]
    subprocess.run(cmd, capture_output=True, text=True, env=env, cwd=tmp, timeout=1200)
    if not os.path.exists(log):
        raise RuntimeError('no log for %s' % unit_path)
    filt = tp.fn_filter(unit_path, fn) if re.match(r'^0x[0-9a-fA-F]+$', fn) else None
    return parse_log(log, fn, filt), tmp


def _w(s):
    return tp.words(s)


def parse_log(log, fn, filt=None):
    cur = '?'
    temps = []            # (id, vn text) in creation order
    tid_ord = {}
    syms = {}             # user sym id -> name (pieces: name+off), latest owner
    piece_ct = {}
    hits = []
    pending = None
    infn = False
    for line in open(log, encoding='latin-1'):
        parts = line.rstrip('\n').split(' |')
        head = parts[0].split()
        if len(head) < 2 or head[0] != 'BP':
            continue
        addr = int(head[1], 16)
        ds = [_w(p.partition(':')[2]) for p in parts[1:]]
        if addr == tp.FN_START:
            if infn:
                break
            cur = tp.dstr(ds[0]) if ds else '?'
            infn = tp.fn_match(filt, cur) if filt else cur.startswith(fn) if fn.startswith('?') else fn in cur
            continue
        if not infn:
            continue
        if addr in (tp.SYM_MADE, tp.PIECE_MADE):
            if len(ds) < 3 or len(ds[0]) < 10:
                continue
            rec = ds[0]
            nm = tp.dstr(ds[2]) if ds[2] else '?'
            nm = nm.lstrip('_') if nm and all(32 < ord(ch) < 127 for ch in nm) else '?'
            if addr == tp.PIECE_MADE:
                k = '%s+%d' % (nm, rec[9])
                piece_ct[k] = piece_ct.get(k, 0) + 1
                nm = '%s#%d' % (k, piece_ct[k])     # n-th piece of that name+offset: stable across paren variants
            syms[rec[7]] = nm
            continue
        if addr == tp.VN_INSERT:
            regs = dict(x.split('=') for x in head[3:] if '=' in x)
            pending = (int(regs.get('edx', '0'), 16), ds)
            continue
        if addr == tp.TEMP_MADE:
            tid = ds[0][0] if ds and ds[0] else -1
            txt = tp.vn_text(pending, {}) if pending else '?'
            txt = re.sub(r'sym#([0-9a-f]+)(\([^)]*\))?', lambda m: syms.get(int(m.group(1), 16), 'sym'), txt)
            txt = re.sub(r't#[0-9a-f]+', 't', txt)
            tid_ord[tid] = len(temps)
            temps.append((tid, txt))
            pending = None
            continue
        if addr != tp.CMP_FN or len(ds) < 8 or len(ds[0]) < 12 or len(ds[1]) < 12:
            continue
        if not temps:          # before the global optimizer: re-sorted later
            continue
        ops = []
        for side in (0, 1):
            n, b, bs, s = ds[side], ds[2 + side], ds[4 + side], ds[6 + side]
            ops.append(operand(n, b, bs, s, syms, tid_ord))
        hits.append(dict(n=int(head[2]), a=ops[0], b=ops[1]))
    return dict(temps=temps, hits=hits, syms=syms)


def operand(n, b, bs, s, syms, tid_ord):
    """-> dict(node, key, kind, ...) kind: tmem smem tleaf sleaf val const other."""
    kind = n[2] & 0xff
    d = dict(node=n[5] if kind in (1, 2) else 0, addr=0, key=n[3])
    if kind == 6 and len(b) > 2 and (b[2] & 0xff) in (1, 2) and len(bs) > 7:
        disp = n[9] - (1 << 32) if n[9] & 0x80000000 else n[9]
        t = 'tmem' if (bs[1] & 0xff) == 3 else 'smem'
        d.update(kind=t, id=bs[7], disp=disp, nm=syms.get(bs[7]))
        return d
    if kind in (1, 2) and len(s) > 7:
        if (s[1] & 0xff) == 3:
            d.update(kind='tleaf' if s[7] in tid_ord else 'val', id=s[7])
        else:
            d.update(kind='sleaf', id=s[7], nm=syms.get(s[7]))
        return d
    if kind == 7:
        d.update(kind='const')
        return d
    d.update(kind='other')
    return d


# ----------------------------------------------------------------------------------------------- hash DAG
M16 = 0xffff


class Model(object):
    """Rebuilds every same-shape compare's hashes from leaves; predicts outcomes under temp-id shifts."""

    def __init__(self, data):
        self.temps = data['temps']
        self.syms = data['syms']
        self.ordof = dict((t, i) for i, (t, _) in enumerate(self.temps))
        self.hits = data['hits']
        self.vals = {}       # val node(sym ptr) -> (opA, opB, c) sibling pair it was built from
        self.stats = {}
        self.unres = set()
        self.names, self.used = {}, {}
        self.build()

    def leaf_hash(self, o, sh):
        k = o['kind']
        if k == 'tmem':
            t = o['id'] + sh(o['id'])
            return (o['disp'] + 7 + ((t & 3) << 14)) & M16
        if k == 'smem':
            return (o['disp'] + 7 + ((o['id'] & 7) << 13)) & M16
        if k == 'tleaf':
            return ((o['id'] + sh(o['id'])) << 6) & M16
        if k == 'sleaf':
            return (o['id'] << 5) & M16
        return None

    def build(self):
        # which operands are modelled leaves: observed hash == formula at shift 0
        z = lambda t: 0
        last_pair = []
        for i, h in enumerate(self.hits):
            for o in (h['a'], h['b']):
                o['mod'] = False
                hh = self.leaf_hash(o, z)
                if hh is not None and hh == o['key'] & M16 and (o['kind'] != 'tmem' or (o['key'] >> 24) == 0):
                    o['mod'] = 'leaf'
            for o in (h['a'], h['b']):
                if o['kind'] == 'val' and o['node'] not in self.vals:
                    self.resolve(o, i)
            for o in (h['a'], h['b']):
                if o['kind'] == 'val' and o['node'] in self.vals:
                    o['mod'] = 'val'

    def resolve(self, o, i):
        H = o['key'] & M16
        for j in range(i - 1, -1, -1):
            p = self.hits[j]
            a, b = p['a'], p['b']
            big, small = (a, b) if a['key'] >= b['key'] else (b, a)
            c = (H - (big['key'] & M16) - 2 * (small['key'] & M16)) & M16
            if c in OPC and (a['node'] != o['node'] and b['node'] != o['node']):
                self.vals[o['node']] = (a, b, c)
                self.stats[c] = self.stats.get(c, 0) + 1
                return
        self.unres.add(o['node'])

    def hash_of(self, o, sh, memo):
        if o.get('mod') == 'leaf':
            return self.leaf_hash(o, sh)
        if o.get('mod') == 'val':
            nd = o['node']
            if nd in memo:
                return memo[nd]
            memo[nd] = o['key'] & M16        # cycle guard
            a, b, c = self.vals[nd]
            ka, kb = self.key_of(a, sh, memo), self.key_of(b, sh, memo)
            big, small = (ka, kb) if ka >= kb else (kb, ka)
            memo[nd] = ((big & M16) + 2 * (small & M16) + c) & M16
            return memo[nd]
        return o['key'] & M16

    def key_of(self, o, sh, memo):
        return (o['key'] & ~M16) | self.hash_of(o, sh, memo)

    def name(self, o):
        """Unique canonical name: canon text, '#k' appended for the k-th distinct value node with the same text."""
        ident = ('v', o['node']) if o['kind'] == 'val' else self.canon(o)
        if ident not in self.names:
            t = self.canon(o)
            k = self.used.get(t, 0) + 1
            self.used[t] = k
            self.names[ident] = t if k == 1 else '%s#%d' % (t, k)
        return self.names[ident]

    def compares(self):
        """Decisive same-shape compares: last hit per (node pair) whose keys share the high 16 bits."""
        last = {}
        for i, h in enumerate(self.hits):
            a, b = h['a'], h['b']
            if (a['key'] >> 16) != (b['key'] >> 16):
                continue
            k = tuple(sorted((self.name(a), self.name(b))))
            last[k] = i
        return sorted(last.items(), key=lambda kv: kv[1])

    def canon(self, o, depth=0):
        k = o['kind']
        if k in ('tmem', 'tleaf'):
            t = self.ordof.get(o['id'])
            txt = self.temps[t][1] if t is not None else '?'
            return ('[%s%+d]' % (txt, o['disp'])) if k == 'tmem' else ('T{%s}' % txt)
        if k == 'smem':
            return '[%s%+d]' % (o.get('nm') or 's%x' % o['id'], o['disp'])
        if k == 'sleaf':
            return o.get('nm') or 's%x' % o['id']
        if k == 'val' and o['node'] in self.vals and depth < 6:
            a, b, c = self.vals[o['node']]
            x, y = sorted((self.canon(a, depth + 1), self.canon(b, depth + 1)))
            return '(%s %s %s)' % (x, {0x47: '*', 0x45: '+'}.get(c, '?%x' % c), y)
        return '%s:%x' % (k, o['key'] & M16)

    def outcome(self, i, sh):
        """-> 'A' if hit i's a operand goes first under shift sh, 'B' otherwise (equal keys: list order = a)."""
        h = self.hits[i]
        memo = {}
        ka, kb = self.key_of(h['a'], sh, memo), self.key_of(h['b'], sh, memo)
        return 'A' if ka >= kb else 'B'


def shift_fn(model, plans):
    """plans: one change-point list per edit, [(base ordinal p, delta)] = from ordinal p on, a base temp's id moves by
    delta (absolute, until the next point). Edits are additive."""
    plans = [p for p in plans if p]
    if not plans:
        return lambda t: 0
    import bisect
    tabs = [([q for q, _ in p], [d for _, d in p]) for p in plans]

    def sh(t):
        o = model.ordof.get(t)
        if o is None:
            return 0
        tot = 0
        for ps, ds in tabs:
            i = bisect.bisect_right(ps, o) - 1
            if i >= 0:
                tot += ds[i]
        return tot
    return sh


# ----------------------------------------------------------------------------------------------- source sites
TOK = re.compile(r'\s*(->|\+\+|--|<=|>=|==|!=|&&|\|\||[-+*/<>=!&|^%~?:,;.()\[\]{}]|\d+\.\d*f?|\d*\.\d+f?|\d+f?|'
                 r'0x[0-9a-fA-F]+|[A-Za-z_]\w*)')
BIN = {'||': 1, '&&': 2, '|': 3, '^': 4, '&': 5, '==': 6, '!=': 6, '<': 7, '>': 7, '<=': 7, '>=': 7,
       '+': 9, '-': 9, '*': 10, '/': 10, '%': 10}


class Node(object):
    def __init__(self, op, kids, s, e):
        self.op, self.kids, self.s, self.e, self.par = op, kids, s, e, []   # par: [(open_tok, close_tok)]


def lex(text, off):
    toks = []
    i = 0
    while i < len(text):
        m = TOK.match(text, i)
        if not m or m.end() == i:
            if text[i:].strip() == '':
                break
            raise ValueError('lex at %r' % text[i:i + 20])
        toks.append((m.group(1), off + m.start(1), off + m.end(1)))
        i = m.end()
    return toks


class Parser(object):
    def __init__(self, toks):
        self.t, self.i = toks, 0

    def peek(self):
        return self.t[self.i][0] if self.i < len(self.t) else None

    def take(self, want=None):
        tok = self.t[self.i]
        if want and tok[0] != want:
            raise ValueError('want %s got %s' % (want, tok[0]))
        self.i += 1
        return tok

    def expr(self, minp=1):
        lhs = self.unary()
        while True:
            op = self.peek()
            p = BIN.get(op)
            if p is None or p < minp:
                return lhs
            self.take()
            rhs = self.expr(p + 1)
            # span includes the operands' own paren layers (psv1 fix: `(a - b) * s` started inside the paren)
            lhs = Node(op, [lhs, rhs], lhs.par[-1][0][1] if lhs.par else lhs.s,
                       rhs.par[-1][1][2] if rhs.par else rhs.e)

    def unary(self):
        op = self.peek()
        if op in ('-', '*', '&', '!', '~'):
            t = self.take()
            k = self.unary()
            return self.postfix(Node('u' + op, [k], t[1], k.par[-1][1][2] if k.par else k.e))
        return self.postfix(self.primary())

    def primary(self):
        t = self.take()
        if t[0] == '(':
            inner = self.expr()
            c = self.take(')')
            inner.par.append((t, c))
            inner.s0, inner.e0 = t[1], c[2]
            return inner
        if re.match(r'[A-Za-z_\d.]', t[0]):
            return Node('id', [], t[1], t[2])
        raise ValueError('primary %r' % (t,))

    def postfix(self, n):
        while True:
            op = self.peek()
            if op in ('.', '->'):
                self.take()
                m = self.take()
                n = Node('mem', [n], n.s, m[2])
            elif op == '(':
                self.take()
                args = []
                if self.peek() != ')':
                    args.append(self.expr())
                    while self.peek() == ',':
                        self.take()
                        args.append(self.expr())
                c = self.take(')')
                n = Node('call', [n] + args, n.s, c[2])
            elif op == '[':
                self.take()
                x = self.expr()
                c = self.take(']')
                n = Node('idx', [n, x], n.s, c[2])
            else:
                return n


def walk(n, parent=None, side=None, out=None):
    out = [] if out is None else out
    out.append((n, parent, side))
    for i, k in enumerate(n.kids):
        walk(k, n, i, out)
    return out


def fn_body(src, fn):
    """-> (start, end) offsets of the body of the function whose definition line contains fn (or its annotation)."""
    if fn.startswith('0x'):
        m = re.search(r'// FUNCTION: \w+ %s\s*\n[^{;]*?\)[^{;\n]*\n\{' % re.escape(fn), src)   # multi-line sigs
    else:
        m = re.search(r'\n[^\n;]*\b%s\s*\([^;{]*\)\s*(const)?\s*\n\{' % re.escape(fn.split('::')[-1]), src)
    if not m:
        raise SystemExit('function %s not found in the unit' % fn)
    s = m.end()
    depth, i = 1, s
    while depth:
        if src[i] == '{':
            depth += 1
        elif src[i] == '}':
            depth -= 1
        i += 1
    return s, i - 1


ASSOC_OK = False     # --assoc: also offer layers between same-family operators (fporder gate REQUIRED, see doc)
WRAP_OK = True       # psv1: offer a second layer around an already bracketed value (--no-wrap turns it off)
LEAF_OK = False      # --leaf: offer a first layer around a call result / named value inside arithmetic
KINDS = None         # --kinds arwdl: keep only these site tags
ARITH = ('+', '-', '*', '/')


def find_sites(src, fn, lines=None):
    """Every tree-preserving paren edit on a binary-operator node that is an operand of an arithmetic operator.
    -> [dict(id, kind add|del, line, at, text, open, close)] (offsets in src)."""
    s, e = fn_body(src, fn)
    body = re.sub(r'//[^\n]*|/\*.*?\*/', lambda m: ' ' * len(m.group(0)), src[s:e], flags=re.S)
    sites = []
    # statement-level expressions: split on ; and { } at depth 0 of parens
    pos = 0
    for m in re.finditer(r'[^;{}]+', body):
        seg = m.group(0)
        st = s + m.start()
        # take everything after the first top-level '=' (assignment) or inside if(...) / return
        txt = seg
        lm = re.match(r'(\s*(?:if\s*|return\s+|while\s*)?)', txt)
        try:
            eq = assign_split(txt)
        except Exception:
            continue
        for (a, b) in eq:
            try:
                toks = lex(txt[a:b], st + a)
                if not toks:
                    continue
                p = Parser(toks)
                root = p.expr()
                if p.i != len(toks):
                    continue
            except (ValueError, IndexError):
                continue
            if re.match(r'\s*(if|while)\s*\(', txt) and root.par and root.par[-1][0][1] == toks[0][1]:
                root.par = root.par[:-1]      # the if / while parens are syntax, not a layer
            for n, parent, side in walk(root):
                line = src.count('\n', 0, n.s) + 1
                if lines and not (lines[0] <= line <= lines[1]):
                    continue
                arith_parent = parent is not None and parent.op in ('+', '-', '*', '/')
                if n.op not in ARITH:
                    # LEAF (--leaf, psv1): first layer around a call result / named value inside arithmetic, as a
                    # whole RHS or as a call argument (PAREN-KEEP: a layer around a call / named local makes an
                    # entry; around a memory leaf none - those measure as no-ops)
                    leafpos = arith_parent or parent is None or (parent.op == 'call' and side >= 1)
                    if LEAF_OK and leafpos and not n.par and (n.op == 'call' or (
                            n.op == 'id' and re.match(r'[A-Za-z_]', src[n.s:n.s + 1]))):
                        sites.append(dict(kind='add', tag='l', line=line, open=n.s, close=n.e,
                                          text=src[n.s:n.e].replace('\n', ' ')[:70]))
                    continue
                if n.par and len(n.par) >= 1 and (WRAP_OK or len(n.par) >= 2):
                    # WRAP (psv1): one more layer around an already bracketed value. The existing layer stays, so
                    # this never changes association, whatever the parent (DOUBLE-PAREN-FP-PSEUDO: each layer counts)
                    o, c = n.par[-1]
                    if WRAP_OK:
                        sites.append(dict(kind='add', tag='w', line=line, open=o[1], close=c[2],
                                          text=src[o[1]:c[2]].replace('\n', ' ')[:70]))
                    if len(n.par) >= 2:       # drop one of two+ layers: the barrier survives
                        o, c = n.par[0]
                        sites.append(dict(kind='del', tag='d', line=line, open=o[1], close=c[1],
                                          text=src[o[1]:c[2]].replace('\n', ' ')[:70]))
                        continue
                if not arith_parent:
                    # TOP (psv1): a layer around a whole RHS / return value / call argument / compare operand: no
                    # neighbouring operator, so never an association barrier; offered both ways
                    if parent is not None and parent.op not in BIN and not (parent.op == 'call' and side >= 1):
                        continue
                    if parent is not None and parent.op in ('&&', '||'):
                        continue
                    if n.par:
                        o, c = n.par[0]
                        sites.append(dict(kind='del', tag='d', line=line, open=o[1], close=c[1],
                                          text=src[o[1]:c[2]].replace('\n', ' ')[:70]))
                    else:
                        sites.append(dict(kind='add', tag='r', line=line, open=n.s, close=n.e,
                                          text=src[n.s:n.e].replace('\n', ' ')[:70]))
                    continue
                pp, np_ = BIN[parent.op], BIN[n.op]
                need = np_ < pp or (side == 1 and np_ == pp)      # parens required for the same tree
                assoc = np_ == pp        # same family (+- in +-, */ in */): VC6 may REASSOCIATE across a removed layer
                if assoc and not ASSOC_OK:
                    continue
                if n.par:
                    if need and len(n.par) == 1:
                        continue
                    o, c = n.par[0]
                    sites.append(dict(kind='del', tag='d', line=line, open=o[1], close=c[1],
                                      text=src[o[1]:c[2]].replace('\n', ' ')[:70]))
                else:
                    sites.append(dict(kind='add', tag='a', line=line, open=n.s, close=n.e,
                                      text=src[n.s:n.e].replace('\n', ' ')[:70]))
    seen, out = set(), []
    for x in sites:     # stable id: line, kind, column of the layer's '(' (or of the node for an add)
        x['id'] = 'L%d%s%d' % (x['line'], x['tag'], x['open'] - src.rfind('\n', 0, x['open']))
        if x['id'] not in seen and (KINDS is None or x['tag'] in KINDS):
            seen.add(x['id'])
            out.append(x)
    return out


def assign_split(txt):
    """-> [(a, b)] spans of the expressions in one statement: the right side of `=`/`op=`, an if/while/return
    condition, a declaration initialiser, or a whole call statement."""
    t = txt
    m = re.match(r'\s*(if|while)\s*\(', t)
    if m:
        return [(m.end() - 1, len(t.rstrip()))]
    m = re.match(r'\s*return\b', t)
    if m:
        return [(m.end(), len(t))]
    depth = 0
    for i, ch in enumerate(t):
        if ch in '([':
            depth += 1
        elif ch in ')]':
            depth -= 1
        elif ch == '=' and depth == 0 and t[i + 1:i + 2] != '=' and t[i - 1:i] not in ('=', '!', '<', '>'):
            j = i - 1 if t[i - 1:i] in '+-*/' else i
            return [(i + 1, len(t))]
    return [(0, len(t))]


def apply_sites(src, sites):
    edits = []
    for x in sites:
        if x['kind'] == 'del':
            edits += [(x['open'], x['open'] + 1, ''), (x['close'], x['close'] + 1, '')]
        else:
            edits += [(x['open'], x['open'], '('), (x['close'], x['close'], ')')]
    for a, b, r in sorted(edits, key=lambda e: (e[0], e[1]), reverse=True):
        src = src[:a] + r + src[b:]
    return src


# ----------------------------------------------------------------------------------------------- temp-list effect
def temp_effect(base_temps, var_temps):
    """Alignment of the id-free temp texts -> (change points [(base ordinal, absolute delta)], pure).
    A base temp inside an unmatched run takes the delta of the next matched block (it was rewritten or moved)."""
    a = [t for _, t in base_temps]
    b = [t for _, t in var_temps]
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    cps, pure, cur = [], True, 0
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'replace':
            pure = False
    pos = 0
    for i, j, n in sm.get_matching_blocks():
        if n == 0 and i >= len(a):
            break
        d = j - i
        if d != cur:
            cps.append((pos, d))
            cur = d
        pos = i + n
    return cps, pure


# ----------------------------------------------------------------------------------------------- driver
def wdir(unit, fn):
    d = os.path.join(ROOT, 'build', 'paritysolve', '%s-%s' % (os.path.basename(unit).replace('.cpp', ''),
                                                               re.sub(r'\W', '_', fn)))
    os.makedirs(d, exist_ok=True)
    return d


def compile_variant(unit, fn, src, tag, d):
    p = os.path.join(os.path.dirname(unit), '_ps_%s_%s' % (re.sub(r'\W', '_', tag)[:40], os.path.basename(unit)))
    open(p, 'w').write(src)
    try:
        data, tmp = run_logger(p, fn, keep_dir=os.path.join(d, 'logs'))
    finally:
        os.remove(p)
    json.dump(data, open(os.path.join(d, 'v_%s.json' % re.sub(r'\W', '_', tag)[:80]), 'w'))
    return data, tmp


def load_base(unit, fn, d, fresh=False):
    f = os.path.join(d, 'base.json')
    if os.path.exists(f) and not fresh and os.path.getmtime(f) > os.path.getmtime(unit):
        data = json.load(open(f))
        data['syms'] = dict((int(k), v) for k, v in data['syms'].items())
        return data
    data, tmp = run_logger(unit, fn, keep_dir=os.path.join(d, 'logs'))
    json.dump(data, open(f, 'w'))
    data['syms'] = dict((int(k), v) for k, v in data['syms'].items())
    return data


def fix_syms(data):
    data['syms'] = dict((int(k), v) for k, v in data['syms'].items())
    return data


def cmd_dag(a, unit, d):
    m = Model(load_base(unit, a.fn, d, a.fresh))
    cs = m.compares()
    nmod = sum(1 for k, i in cs if m.hits[i]['a'].get('mod') and m.hits[i]['b'].get('mod'))
    bad = 0
    z = lambda t: 0
    for k, i in cs:
        h = m.hits[i]
        for o in (h['a'], h['b']):
            if o.get('mod') == 'val' and m.hash_of(o, z, {}) != o['key'] & M16:
                bad += 1
    print('temps %d  comparator hits %d  decisive same-shape compares %d (both operands modelled: %d)' % (
        len(m.temps), len(m.hits), len(cs), nmod))
    print('value operands resolved %d, unresolved %d; c histogram %s; self-check mismatches %d' % (
        len(m.vals), len(m.unres), dict(('%#x' % k, v) for k, v in m.stats.items()), bad))
    if a.verbose:
        for k, i in cs:
            h = m.hits[i]
            print('  #%-5d %s %s | %s -> %s' % (h['n'], ''.join('L' if o.get('mod') == 'leaf' else 'V' if o.get('mod') == 'val' else '-' for o in (h['a'], h['b'])),
                                             m.name(h['a'])[:70], m.name(h['b'])[:70], m.outcome(i, z)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('--fn', required=True, help='0xADDR (its // FUNCTION: line), or a decorated-name prefix `?Name@cClass`')
    ap.add_argument('--body', help='function to edit in the source: 0xADDR of its // FUNCTION: line, or its name')
    ap.add_argument('cmd', choices=['dag', 'sites', 'measure', 'validate', 'solve', 'apply', 'emit'])
    ap.add_argument('args', nargs='*')
    ap.add_argument('--lines')
    ap.add_argument('-j', type=int, default=4)
    ap.add_argument('--want')
    ap.add_argument('--max-edits', type=int, default=4)
    ap.add_argument('--top', type=int, default=10)
    ap.add_argument('--beam', type=int, default=40)
    ap.add_argument('--wweight', type=int, default=3, help='beam ranking: weight of a wanted compare vs a kept one')
    ap.add_argument('--pareto', action='store_true', help='print the wanted/kept Pareto front')
    ap.add_argument('--anchor', help='S1+S2: start from this combo; its predicted outcomes become the kept targets')
    ap.add_argument('--only', help='regex on site ids allowed in solve (e.g. L3[3-9])')
    ap.add_argument('--fresh', action='store_true')
    ap.add_argument('-o')
    ap.add_argument('-v', '--verbose', action='store_true')
    ap.add_argument('--assoc', action='store_true', help='also offer same-family layers (regroup risk)')
    ap.add_argument('--no-wrap', action='store_true', help='do not offer second layers (w sites)')
    ap.add_argument('--leaf', action='store_true', help='also offer a layer around a call / named value (l sites)')
    ap.add_argument('--kinds', help='site tags to keep: a(dd in arith) r(oot/arg/compare) w(rap 2nd layer) d(el) l(eaf)')
    a = ap.parse_args()
    global ASSOC_OK, WRAP_OK, LEAF_OK, KINDS
    ASSOC_OK = a.assoc
    WRAP_OK = not a.no_wrap
    LEAF_OK = a.leaf or bool(a.kinds and 'l' in a.kinds)
    KINDS = set(a.kinds) if a.kinds else None
    unit, _ = tp.resolve_unit(a.unit)
    d = wdir(unit, a.fn)
    lines = tuple(int(x) for x in a.lines.split('-')) if a.lines else None
    body = a.body or a.fn
    if a.cmd == 'dag':
        return cmd_dag(a, unit, d)
    a.unit_path = unit
    src = open(unit).read()
    sites = find_sites(src, body, lines)
    byid = dict((x['id'], x) for x in sites)
    if a.cmd == 'sites':
        for x in sites:
            print('%-10s %s  %s' % (x['id'], x['kind'], x['text']))
        print('%d sites' % len(sites))
        return
    if a.cmd == 'emit':
        return cmd_emit(a, d, src, byid)
    if a.cmd == 'apply':
        out = apply_sites(src, [byid[s] for s in '+'.join(a.args).split('+') if s])
        open(a.o or unit, 'w').write(out)
        print('wrote', a.o or unit)
        return
    base = load_base(unit, a.fn, d, a.fresh)
    m = Model(base)
    if a.cmd == 'measure':
        return cmd_measure(a, unit, d, src, sites, base, m)
    eff = load_effects(d, base)
    if a.cmd == 'validate':
        return cmd_validate(a, unit, d, src, byid, base, m, eff)
    if a.cmd == 'solve':
        return cmd_solve(a, d, sites, m, eff)


def load_effects(d, base=None):
    """sites.json, with every plan recomputed from the saved variant temp lists (v_<site>.json) when base is given."""
    f = os.path.join(d, 'sites.json')
    eff = json.load(open(f)) if os.path.exists(f) else {}
    if base is not None:
        for sid, r in eff.items():
            vf = os.path.join(d, 'v_%s.json' % re.sub(r'\W', '_', sid)[:80])
            if os.path.exists(vf):
                r['plan'], r['pure'] = temp_effect(base['temps'], json.load(open(vf))['temps'])
    return eff


def cmd_measure(a, unit, d, src, sites, base, m):
    f = os.path.join(d, 'sites.json')
    eff = load_effects(d)
    todo = [x for x in sites if x['id'] not in eff or eff[x['id']].get('text') != x['text']]
    print('measuring %d of %d sites (-j %d)' % (len(todo), len(sites), a.j), flush=True)

    def one(x):
        try:
            data, tmp = compile_variant(unit, a.fn, apply_sites(src, [x]), x['id'], d)
        except Exception as ex:      # noqa
            return x, None, str(ex)
        plan, pure = temp_effect(base['temps'], data['temps'])
        return x, dict(plan=plan, pure=pure, text=x['text'], ntemps=len(data['temps'])), None

    with ThreadPoolExecutor(a.j) as ex:
        for x, r, err in ex.map(one, todo):
            if r is None:
                print('  %-10s FAIL %s' % (x['id'], err[:80]), flush=True)
                continue
            eff[x['id']] = r
            json.dump(eff, open(f, 'w'), indent=0)
            print('  %-10s %s %s %s' % (x['id'], 'pure' if r['pure'] else 'MIXED', r['plan'], x['text'][:50]), flush=True)


def predicted(m, cs, plan):
    sh = shift_fn(m, plan)
    return dict((k, m.outcome(i, sh)) for k, i in cs)


def cmd_validate(a, unit, d, src, byid, base, m, eff):
    cs = m.compares()
    for combo in a.args:
        ids = [s for s in combo.split('+') if s]
        plan = [eff[s]['plan'] for s in ids]
        pred = predicted(m, cs, plan)
        data, tmp = compile_variant(unit, a.fn, apply_sites(src, [byid[s] for s in ids]), combo, d)
        mv = Model(fix_syms(data))
        real = dict((k, mv.outcome(i, lambda t: 0)) for k, i in mv.compares())
        both = [k for k in pred if k in real]
        agree = sum(1 for k in both if winner(k, pred[k], m, cs) == winner(k, real[k], mv, mv.compares()))
        flips = sum(1 for k in both if pred[k] != m.outcome(dict(cs)[k], lambda t: 0))
        print('%-30s compares base %d variant %d common %d  predicted==real %d/%d  (predicted flips vs base %d)' % (
            combo, len(cs), len(real), len(both), agree, len(both), flips))
        if a.verbose:
            for k in both:
                pw, rw = winner(k, pred[k], m, cs), winner(k, real[k], mv, mv.compares())
                if pw != rw:
                    print('   MISS pred %s real %s : %s' % (pw[:50], rw[:50], ' | '.join(x[:60] for x in k)))


def winner(k, ab, m, cs):
    i = dict(cs)[k]
    o = m.hits[i]['a'] if ab == 'A' else m.hits[i]['b']
    return m.name(o)


def tieshift_want(a, m, cs, base_win):
    """Wanted winners from tools/tieshift.py -v (SWAP-MEM listing sites mapped to memory / leaf compares)."""
    addr = a.body if a.body and a.body.startswith('0x') else None
    if not addr:
        raise SystemExit('--want tieshift needs --body 0xADDR')
    txt = subprocess.run([sys.executable, os.path.join(HERE, 'tieshift.py'), addr, '-v', '--src', a.unit_path],
                         capture_output=True, text=True, errors='replace', cwd=ROOT).stdout
    rx = re.compile(r'^  S (\S+)\s+([0-9a-f]{8}) vs (\S+)\s+([0-9a-f]{8}) first=(\d) want=(\d)')

    def ident(t):
        mm = re.match(r'\[(tmp|sym)#([0-9a-f]+)(?:\([^)]*\))?\+0x([0-9a-f]+)\]$', t)
        if mm:
            return (mm.group(1)[0] + 'mem', int(mm.group(2), 16), int(mm.group(3), 16))
        mm = re.match(r'(tmp|sym)#([0-9a-f]+)', t)
        return (mm.group(1)[0] + 'leaf', int(mm.group(2), 16), None) if mm else None
    want = {}
    for line in txt.splitlines():
        mm = rx.match(line)
        if not mm:
            continue
        A, B = ident(mm.group(1)), ident(mm.group(3))
        w = A if mm.group(6) == '0' else B
        for k, i in cs:
            h = m.hits[i]
            ids = [(o['kind'], o.get('id'), o.get('disp') if o['kind'].endswith('mem') else None) for o in (h['a'], h['b'])]
            if sorted(ids, key=str) == sorted([A, B], key=str):
                want[k] = m.name(h['a']) if ids[0] == w else m.name(h['b'])
    print('tieshift: %d listing-site compares mapped' % len(want))
    return want


def cmd_solve(a, d, sites, m, eff):
    cs = m.compares()
    z = lambda t: 0
    base_out = dict((k, m.outcome(i, z)) for k, i in cs)
    base_win = dict((k, winner(k, base_out[k], m, cs)) for k in base_out)
    want = {}
    if a.want == 'tieshift':
        want = tieshift_want(a, m, cs, base_win)
    elif a.want:
        spec = importlib.util.spec_from_file_location('w', a.want)
        w = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(w)
        for k, i in cs:
            r = w.want(k, base_win[k], m) if hasattr(w, 'want') else w.WANT.get(k)
            if r is not None:
                want[k] = r            # canonical name of the operand that must go first
    anchor = tuple(sorted(x for x in (a.anchor or '').split('+') if x))
    if anchor:      # kept targets = the anchor combo's predicted outcomes (an fscore-better state), search starts there
        sha = shift_fn(m, [eff[x]['plan'] for x in anchor])
        base_win = dict((k, m.name(m.hits[i]['a' if m.outcome(i, sha) == 'A' else 'b'])) for k, i in cs)
    target = dict(base_win)
    target.update(want)
    print('compares %d, wanted %d (anchor/base already right on %d of them)' % (
        len(cs), len(want), sum(1 for k in want if base_win[k] == want[k])))
    usable = [s['id'] for s in sites if s['id'] in eff and eff[s['id']]['plan']]
    if a.only:
        rx = re.compile(a.only)
        usable = [x for x in usable if rx.search(x)]
    print('sites with a temp effect: %d of %d measured' % (len(usable), len(eff)))

    def score(ids):
        sh = shift_fn(m, [eff[x]['plan'] for x in ids])
        gw = gk = 0
        for k, i in cs:
            wn = m.name(m.hits[i]['a' if m.outcome(i, sh) == 'A' else 'b'])
            if k in want:
                gw += wn == want[k]
            else:
                gk += wn == target[k]
        return gw, gk
    beam = [(score(anchor), anchor)]
    seen = {anchor: beam[0][0]}
    best = list(beam)
    for depth in range(a.max_edits):
        nxt = []
        for sc, combo in beam:
            for x in usable:
                if x in combo:
                    continue
                c2 = tuple(sorted(combo + (x,)))
                if c2 in seen:
                    continue
                seen[c2] = score(c2)
                if seen[c2] == sc:          # the added edit changes no compare: never worth carrying
                    continue
                nxt.append((seen[c2], c2))
        nxt.sort(key=lambda r: (a.wweight * r[0][0] + r[0][1], r[0][0], -len(r[1])), reverse=True)
        beam = nxt[:a.beam]
        best += beam
        if beam:
            print('  depth %d: best wanted %d/%d kept %d/%d  %s' % (depth + 1, beam[0][0][0], len(want), beam[0][0][1],
                                                                   len(cs) - len(want), '+'.join(beam[0][1])), flush=True)
    best.sort(key=lambda r: (a.wweight * r[0][0] + r[0][1], r[0][0], -len(r[1])), reverse=True)
    if a.pareto:
        front = []
        for r in sorted(best, key=lambda r: (-r[0][0], -r[0][1], len(r[1]))):
            if not front or r[0][1] > front[-1][0][1]:
                front.append(r)
        best = front
    out = []
    for (gw, gk), combo in best[:a.top]:
        print('%3d/%d wanted  %4d/%d kept  %s' % (gw, len(want), gk, len(cs) - len(want), '+'.join(combo) or '(none)'))
        out.append(dict(wanted=gw, kept=gk, combo=list(combo)))
    json.dump(dict(nwant=len(want), ncmp=len(cs), top=out), open(os.path.join(d, 'solve.json'), 'w'), indent=1)


def cmd_emit(a, d, src, byid):
    """fscore variant spec: one variant per site combo (args, or the top solve results)."""
    combos = a.args or ['+'.join(r['combo']) for r in json.load(open(os.path.join(d, 'solve.json')))['top'] if r['combo']]
    s, e = fn_body(src, a.body or a.fn)
    lines = ['# generated by tools/paritysolve.py emit', 'VARIANTS = {']
    for c in combos:
        new = apply_sites(src, [byid[x] for x in c.split('+') if x])
        ns = new[s:e + (len(new) - len(src))]
        lines.append('    %r: [(%r, %r)],' % (c[:60], src[s:e], ns))
    lines.append('}')
    open(a.o or os.path.join(d, 'variants.py'), 'w').write('\n'.join(lines) + '\n')
    print('wrote %s (%d variants)' % (a.o or os.path.join(d, 'variants.py'), len(combos)))

if __name__ == '__main__':
    main()
