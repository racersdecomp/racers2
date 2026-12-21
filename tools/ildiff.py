#!/usr/bin/env python
"""ildiff.py - canonical form, distance and explanation of the difference between two front-end outputs (IL) of ONE
function (deep1-ilinv, 2026-11-23). Library + CLI.

  python tools/ildiff.py SET_A SET_B --fn 0xADDR|NAME [--json] [--show]
  python tools/ildiff.py --selftest

SET_A / SET_B are saved c2replay sets (tools/c2replay.py capture ... --out DIR); they are only READ.

Canonical form (canon()):
  * the function's ex tokens, cut into STATEMENTS: a run of tokens ends at assign-statement (0x4b), conditional jumps
    (0x38 0x3b), jump (0x3a) and label (0x29); block open / close (0x53 0x54) and pragmas other than line numbers are
    statements of their own; line-number pragmas are dropped (the last line seen is kept as the statement's LINE, used
    only to point at source); the source-file pragma (0x4f sub 2) is dropped.
  * symbol operands: the function's own symbols (sy records: parameters, locals, labels, statics) and compiler-made
    names ('$...', unnamed) are LOCAL and renamed by order of first appearance in the token stream; every other key
    is named by its unit-level NAME (file paths reduced to the base name). So keys and record order vanish.
  * per local: (record kind, type word, storage class, size, scope level); names, debug type index, flags dropped
    (measured not to be c2 inputs, notes/c2replay.md Stage 3).
  * tree(): each statement as an expression tree where the operand counts are known (arity table inferred from
    ~10700 statements of 4 units, calls 0x3e .. 0x55 .. 0x4c handled; else the statement stays flat). Display only.
Not in the canonical form: the key residue mod 64 of address constants (rule G10, a real c2 input that a source edit
anywhere in the unit moves); `residues()` gives it, and explain() reports a change of it as `keyres` (info).

distance(A, B): 0 iff canonical forms are equal. Otherwise >= 1:
  statements are aligned by LCS on a SHAPE hash (locals replaced by their type/size), a local-symbol correspondence
  A->B is voted from the aligned pairs, then statements are compared exactly under that mapping: a statement present
  on both sides but out of LCS order costs 1 (move); the rest of each unaligned region costs the token edit distance
  (insert/delete 1, same opcode with other operands 0.5) of the region's tokens; plus symbol-table deltas
  (|#locals| difference, per mapped local 0.5 per differing attribute, 0.25 per def/use count difference).
explain(A, B): list of IL EDIT KINDS (dicts {kind, human, line_a, line_b, ...}); A = ours / start, B = target:
  named-value-inserted / named-value-removed   B has a local L whose one definition `L = X` + loads of L replace the
                                               run X in A (or the reverse)
  expr-reused / expr-duplicated                a load of an existing local in one side where the other recomputes
                                               the local's defining expression X
  symbol-merge / symbol-split                  two locals of A are one local of B (merge) or the reverse; tested by
                                               unifying them and re-comparing
  stmt-moved / stmt-swapped                    a statement present on both sides at another place (adjacent = swap)
  operand-swap                                 a region X Y in A is Y X in B with X, Y complete subexpressions
  type-change / const-change                   same opcodes, only type operands / only constant values differ
  control-flow                                 the label / jump / conditional-jump statements differ
  scope-change                                 only the scope level of locals or the scope records differ
  symbol-attr                                  a mapped local differs in type / size / class (not in tokens)
  other                                        what remains (with the A and B token runs)
"""
import argparse
import hashlib
import json
import os
import re
import sys
import lr2paths
from collections import Counter, defaultdict

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-ilinv')
os.makedirs(HERE, exist_ok=True)
sys.path.insert(0, TOOLDIR)
import c2replay_il as IL  # noqa: E402

END = {0x4b, 0x38, 0x3a, 0x3b, 0x29}
SOLO = {0x53, 0x54, 0x4f, 0x4d}
CTRL = {0x38, 0x3a, 0x3b, 0x29}
# operand counts (inferred: an arity probe over captured statements; leaves 0, then 1 / 2 / 3). 0x41 = return value
# (pops 1, pushes nothing); 0x3e = call open (pops the this-argument node 0x99 when there is one); 0x4c = call close
# (pops arguments down to the call open, then the callee); 0x55 = argument appended.
ARITY = {0x26: 0, 0x33: 0, 0x28: 0, 0x40: 0, 0x5d: 0, 0x5e: 0, 0x9b: 0,
         0x08: 1, 0x0e: 1, 0x1a: 1, 0x2a: 1, 0x2b: 1, 0x2c: 1, 0x2d: 1, 0x30: 1, 0x37: 1, 0x39: 1, 0x3c: 1, 0x3d: 1,
         0x42: 1, 0x46: 1, 0x47: 1, 0x59: 1, 0x5a: 1, 0x99: 1, 0x9a: 1, 0x9d: 1,
         0x02: 2, 0x03: 2, 0x04: 2, 0x05: 2, 0x06: 2, 0x09: 2, 0x0a: 2, 0x0b: 2, 0x0c: 2, 0x0d: 2, 0x0f: 2, 0x10: 2,
         0x11: 2, 0x12: 2, 0x13: 2, 0x15: 2, 0x16: 2, 0x17: 2, 0x18: 2, 0x19: 2, 0x1f: 2, 0x20: 2, 0x21: 2, 0x22: 2,
         0x23: 2, 0x24: 2, 0x27: 2, 0x32: 2, 0x35: 2, 0x36: 2, 0x44: 2, 0x55: 2, 0x5c: 2, 0x77: 2, 0x43: 3}
CMPOPS = {0x1f, 0x20, 0x21, 0x22, 0x23, 0x24}
COMM = {0x02, 0x04, 0x09, 0x0a, 0x0b, 0x1f, 0x20, 0x27}    # add mul and xor or, ==? !=? (0x1f 0x20 assumed), ptr+off
SHORT = dict(IL.OPN)
SHORT.update({0x32: '=', 0x5a: 'deref', 0x99: 'this', 0x3e: 'call(', 0x55: ',', 0x4c: ')', 0x41: 'ret',
              0x2c: 'conv', 0x1f: 'cmp1f', 0x20: 'cmp20', 0x22: 'cmp22', 0x35: 'post35', 0x77: 'op77'})


# ------------------------------------------------------------------------------------------ reading
class TReader(IL.Reader):
    """a Reader that tags the primitives read for an IL type operand as kind 'T'"""

    def TX(self):
        n0 = len(self.prims)
        v = IL.Reader.TX(self)
        for p in self.prims[n0:]:
            p[0] = 'T'
        return v


def read_body(b, off, tb):
    r = TReader(b, off)
    out = []
    while True:
        t = IL.read_tok(r, tb)
        out.append(t)
        if t.op == 0x4d or (t.op == 0x54 and t.prims and t.prims[0][2] == 0):
            return out


_UNITS = {}


def unit(d):
    d = os.path.abspath(d)
    if d not in _UNITS:
        u = IL.Unit(d)
        for k, v in list(u.names.items()):
            if v and ('\\' in v or '/' in v):
                u.names[k] = os.path.basename(v.replace('\\', '/'))
        _UNITS[d] = u
    return _UNITS[d]


_MANGLED = os.path.join(HERE, 'mangled.json')


def mangled_name(meta, addr):
    """0xADDR -> decorated name through the scorer, cached in mangled.json (the scorer is slow to build)"""
    try:
        cache = json.load(open(_MANGLED))
    except (OSError, ValueError):
        cache = {}
    k = '0x%x' % addr
    if k not in cache:
        cache[k] = IL.decorated(meta, addr)
        tmp = _MANGLED + '.%d' % os.getpid()
        json.dump(cache, open(tmp, 'w'), indent=0, sort_keys=True)
        os.replace(tmp, _MANGLED)
    return cache[k]


def annotated_name(u, addr):
    """member / function name under `// FUNCTION: LEGORACERS2 addr` in the source the set was captured from, or None"""
    p = os.path.join(u.dir, 'src', os.path.basename(u.meta['unit']))
    if not os.path.exists(p):
        return None
    m = re.search(r'FUNCTION:\s*LEGORACERS2\s+0x0*%x\b[^\n]*\n(?:[ \t]*//[^\n]*\n)*[^\n(]*?\b(\w+)\s*\(' % addr,
                  open(p, encoding='latin-1').read(), re.I)
    return m.group(1) if m else None


def find_fn(u, fn):
    if isinstance(fn, str) and re.match(r'^0x[0-9a-fA-F]+$', fn):
        fn = int(fn, 16)
    addr = fn if isinstance(fn, int) else None
    if isinstance(fn, int):
        fn = '0x%x' % fn
    if re.match(r'^0x[0-9a-fA-F]+$', fn):
        fn = mangled_name(u.meta, int(fn, 16))
    hit = [f for f in u.funcs if f.f['name'] == fn]
    if not hit and fn.startswith('?') and '@' in fn:
        # the decorated name comes from the CURRENT build; a set captured from an older source (pinned selftests) may
        # have the same member under another class name: accept a unique match on the bare member name
        stem = fn[:fn.index('@') + 1]
        alt = [f for f in u.funcs if f.f['name'].startswith(stem)]
        if len(alt) == 1:
            hit = alt
    if not hit and addr is not None:     # renamed since the set's source: use the name that source annotates
        old = annotated_name(u, addr)
        alt = [f for f in u.funcs if old and f.f['name'].startswith('?%s@' % old)]
        if len(alt) == 1:
            hit = alt
    if not hit:
        raise LookupError('%s not in %s' % (fn, u.dir))
    return hit[0]


# ------------------------------------------------------------------------------------------ canonical form
class FnIL:
    """one function of one set: statements with canonical tokens"""

    def __init__(self, d, fn):
        u = unit(d)
        self.u = u
        self.frec = find_fn(u, fn)
        self.name = self.frec.f['name']
        toks = read_body(u.data['ex'], self.frec.f['ex'], u.tb)
        syms, _ = IL.read_syms(u.data['sy'], self.frec.f['sy'])
        self.syms = syms
        own = {}
        level = 0
        self.scopes = []
        for rec in syms:
            if rec.kind == 13:
                self.scopes.append(rec.f['scope'])
            if 'key' in rec.f:
                f = rec.f
                own[f['key']] = (rec.kind, f.get('type'), f.get('class'), f.get('size'), f.get('level'), f.get('name', ''))
            if 'key2' in rec.f and rec.kind == 7:
                own.setdefault(rec.f['key2'], (7, None, None, None, None, ''))
        self.own = own
        self.first = {}          # key -> local index (first appearance in tokens)
        self.stmts = []          # [{'toks': [canon tok], 'raw': [Tok], 'line': n}]
        self.keyres = []         # (name, key % 64) of non-local symbols referred to, first appearance order
        line = 0
        cur, raw = [], []
        seen_g = set()

        def flush():
            if cur:
                self.stmts.append({'toks': list(cur), 'raw': list(raw), 'line': line})
            del cur[:]
            del raw[:]
        for t in toks:
            if t.op == 0x4f:
                if t.sub == 1:
                    line = t.prims[1][2] if len(t.prims) > 1 else line
                    continue
                if t.sub == 2:
                    continue
            ct = self.ctok(t, seen_g)
            if t.op in SOLO:
                flush()
                cur.append(ct)
                raw.append(t)
                flush()
                continue
            cur.append(ct)
            raw.append(t)
            if t.op in END:
                flush()
        flush()
        # local table in canonical order
        self.locals = []
        inv = sorted(self.first.items(), key=lambda kv: kv[1])
        for key, i in inv:
            a = own.get(key)
            self.locals.append(a[:5] if a else ('anon',))
        self.localname = {i: (own.get(k, (0, 0, 0, 0, 0, ''))[5] or '$%d' % i) for k, i in self.first.items()}
        self.keyof = {i: k for k, i in self.first.items()}
        # def / use counts per local
        self.uses = Counter()
        self.defs = Counter()
        for s in self.stmts:
            tk = s['toks']
            for j, t in enumerate(tk):
                for o in t[2]:
                    if o[0] == 'L':
                        self.uses[o[1]] += 1
            if len(tk) >= 3 and tk[-1][0] == 0x4b and tk[0][0] == 0x26 and tk[0][2] and tk[0][2][0][0] == 'L':
                self.defs[tk[0][2][0][1]] += 1

    def ctok(self, t, seen_g):
        ops = []
        skip = 1 if t.op == 0x4f else 0
        for kind, _, v in t.prims[skip:]:
            if kind == 'K':
                nm = self.u.names.get(v, '')
                if v in self.own or not nm or nm.startswith('$'):
                    if v == 0:
                        ops.append(('G', ''))
                        continue
                    if v not in self.first:
                        self.first[v] = len(self.first)
                    ops.append(('L', self.first[v]))
                else:
                    if v not in seen_g:
                        seen_g.add(v)
                        self.keyres.append((nm, v % 64))
                    ops.append(('G', nm))
            elif kind == 'R':
                ops.append(('R', v.hex()))
            else:
                ops.append((kind, v))
        return (t.op, t.sub, tuple(ops))

    def canon(self):
        return (tuple(tuple(s['toks']) for s in self.stmts), tuple(self.locals), tuple(self.scopes))

    def chash(self):
        return hashlib.sha1(repr(self.canon()).encode()).hexdigest()[:16]

    def residues(self):
        return self.keyres

    def light(self):
        """a picklable copy without the unit and raw tokens (enough for distance / explain / listing)"""
        import copy
        x = copy.copy(self)
        x.u = None
        x.frec = None
        x.syms = None
        x.own = None
        x.stmts = [{'toks': s['toks'], 'line': s['line']} for s in self.stmts]
        return x

    # ---------------------------------------------------------------- display
    def tok_str(self, t, names=None):
        op, sub, ops = t
        nm = SHORT.get(op, 'op_%02x' % op)
        if op == 0x4f:
            nm = 'pragma.%s' % sub
        out = []
        for o in ops:
            if o[0] == 'L':
                out.append((names or self.localname).get(o[1], 'L%d' % o[1]))
            elif o[0] == 'G':
                out.append(short_g(o[1]))
            elif o[0] == 'T':
                continue
            else:
                out.append(str(o[1]))
        if op == 0x26:
            return out[0] if out else 'sym'
        if op == 0x33:
            return '#' + (out[0] if out else '')
        return nm + ('(' + ','.join(out) + ')' if out else '')

    def run_str(self, toks, names=None):
        tr = tree(toks)
        if tr is not None:
            return '; '.join(render(n, lambda t: self.tok_str(t, names)) for n in tr)
        return ' '.join(self.tok_str(t, names) for t in toks)

    def listing(self):
        out = ['%s  locals %d  canon %s' % (self.name, len(self.locals), self.chash())]
        for i, a in enumerate(self.locals):
            out.append('  L%-3d %-14s %s uses %d defs %d' % (i, self.localname.get(i), a, self.uses[i], self.defs[i]))
        for k, s in enumerate(self.stmts):
            out.append('  %3d line %-5d %s' % (k, s['line'], self.run_str(s['toks'])))
        return '\n'.join(out)


def short_g(nm):
    m = re.match(r'^\?(\w+)@', nm or '')
    if m:
        return m.group(1)
    if nm.startswith('??_C@'):
        return 'str'
    return nm[:30]


# ------------------------------------------------------------------------------------------ trees (display + swaps)
def tree(toks):
    """postfix statement -> list of root nodes (node = (tok, [children])) or None when the arity table fails"""
    st = []
    for t in toks:
        op = t[0]
        if op in SOLO or op in (0x29, 0x3a):
            st.append((t, []))
            continue
        if op in (0x4b, 0x38, 0x3b, 0x41):
            if not st:
                return None
            c = st.pop()
            st.append((t, [c]))
            continue
        if op == 0x3e:
            if st and st[-1][0][0] == 0x99:
                c = st.pop()
                st.append((t, [c]))
            else:
                st.append((t, []))
            continue
        if op == 0x4c:
            args = []
            while st and st[-1][0][0] != 0x3e:
                args.append(st.pop())
            if not st:
                return None
            opn = st.pop()
            if not st:
                return None
            callee = st.pop()
            st.append((t, [callee, opn] + args[::-1]))
            continue
        n = ARITY.get(op)
        if n is None or len(st) < n:
            return None
        ch = st[len(st) - n:] if n else []
        del st[len(st) - n:]
        st.append((t, ch))
    return st


def render(n, ts):
    t, ch = n
    if not ch:
        return ts(t)
    op = t[0]
    if op == 0x27 and len(ch) == 2:
        return '%s+%s' % (render(ch[0], ts), render(ch[1], ts))
    if op == 0x32 and len(ch) == 2:
        return '%s = %s' % (render(ch[0], ts), render(ch[1], ts))
    if op == 0x30:
        return '*' + render(ch[0], ts) if ch[0][0][0] != 0x26 else render(ch[0], ts)
    if op == 0x4b:
        return render(ch[0], ts)
    return '%s(%s)' % (ts(t), ', '.join(render(c, ts) for c in ch))


def spans(toks):
    """[(lo, hi)] token ranges of every complete subexpression of a statement (from its tree), or []"""
    out = []
    st = []
    tr_ok = tree(toks) is not None
    if not tr_ok:
        return out
    # recompute with positions
    for i, t in enumerate(toks):
        op = t[0]
        if op in SOLO or op in (0x29, 0x3a):
            st.append(i)
            continue
        if op in (0x4b, 0x38, 0x3b, 0x41):
            lo = st.pop()
            st.append(lo)
            continue
        if op == 0x3e:
            if st and toks[i - 1][0] == 0x99:
                lo = st.pop()
                st.append(lo)
            else:
                st.append(i)
            continue
        if op == 0x4c:
            while st and toks[st[-1]][0] != 0x3e and not (toks[st[-1]][0] == 0x99):
                if st[-1] < i and any(toks[k][0] == 0x3e for k in range(st[-1], i)) and toks[st[-1]][0] != 0x3e:
                    # a node that starts before the call open belongs to the callee side
                    pass
                st.pop()
                if st and toks[st[-1]][0] == 0x3e:
                    break
            lo = st.pop() if st else 0
            lo = st.pop() if st else lo
            st.append(lo)
            out.append((lo, i + 1))
            continue
        n = ARITY.get(op, 0)
        lo = i
        for _ in range(n):
            if st:
                lo = st.pop()
        st.append(lo)
        out.append((lo, i + 1))
    return out


# ------------------------------------------------------------------------------------------ alignment
def shape_tok(fa, t):
    op, sub, ops = t
    return (op, sub, tuple(('L', fa.locals[o[1]][:4] if o[1] < len(fa.locals) else None) if o[0] == 'L' else o
                           for o in ops))


def lcs_pairs(a, b):
    import difflib
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    return sm.get_opcodes()


def vote_map(A, B):
    """local index of A -> local index of B, voted from statements equal in shape"""
    sa = [tuple(shape_tok(A, t) for t in s['toks']) for s in A.stmts]
    sb = [tuple(shape_tok(B, t) for t in s['toks']) for s in B.stmts]
    ha = [hash(x) for x in sa]
    hb = [hash(x) for x in sb]
    votes = Counter()
    for tag, i1, i2, j1, j2 in lcs_pairs(ha, hb):
        if tag != 'equal':
            continue
        for i, j in zip(range(i1, i2), range(j1, j2)):
            for ta, tb in zip(A.stmts[i]['toks'], B.stmts[j]['toks']):
                for oa, ob in zip(ta[2], tb[2]):
                    if oa[0] == 'L' and ob[0] == 'L':
                        votes[(oa[1], ob[1])] += 1
    m, used = {}, set()
    for (x, y), n in sorted(votes.items(), key=lambda kv: (-kv[1], kv[0])):
        if x in m or y in used:
            continue
        m[x] = y
        used.add(y)
    # second pass for locals still unmapped (e.g. a local whose TYPE changed): statements equal in skeleton
    # (opcodes, unit-level names; types and local attributes ignored) vote for unmapped pairs of the same record kind
    def skel(t):
        return (t[0], t[1], tuple('L' if o[0] == 'L' else o for o in t[2] if o[0] != 'T'))
    ka = [hash(tuple(skel(t) for t in s['toks'])) for s in A.stmts]
    kb = [hash(tuple(skel(t) for t in s['toks'])) for s in B.stmts]
    v2 = Counter()
    for tag, i1, i2, j1, j2 in lcs_pairs(ka, kb):
        if tag != 'equal':
            continue
        for i, j in zip(range(i1, i2), range(j1, j2)):
            for ta, tb in zip(A.stmts[i]['toks'], B.stmts[j]['toks']):
                for oa, ob in zip(ta[2], tb[2]):
                    if oa[0] == 'L' and ob[0] == 'L' and oa[1] not in m and ob[1] not in used:
                        la = A.locals[oa[1]] if oa[1] < len(A.locals) else None
                        lb = B.locals[ob[1]] if ob[1] < len(B.locals) else None
                        if la and lb and la[0] == lb[0]:
                            v2[(oa[1], ob[1])] += 1
    for (x, y), n in sorted(v2.items(), key=lambda kv: (-kv[1], kv[0])):
        if x in m or y in used:
            continue
        m[x] = y
        used.add(y)
    return m, votes


def rename(fx, toks, mp, tag):
    out = []
    for op, sub, ops in toks:
        out.append((op, sub, tuple(('L', mp[o[1]] if o[1] in mp else '%s%d' % (tag, o[1])) if o[0] == 'L' else o
                                   for o in ops)))
    return tuple(out)


def tok_dist(a, b, cap=500):
    """edit distance over tokens: insert/delete 1, substitute 0.5 if same opcode else 1"""
    if not a:
        return float(len(b))
    if not b:
        return float(len(a))
    if len(a) > cap or len(b) > cap:
        import difflib
        sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
        return float(max(len(a), len(b)) - sum(x.size for x in sm.get_matching_blocks()))
    prev = [float(j) for j in range(len(b) + 1)]
    for i in range(1, len(a) + 1):
        cur = [float(i)] + [0.0] * len(b)
        ai = a[i - 1]
        for j in range(1, len(b) + 1):
            bj = b[j - 1]
            sub = 0.0 if ai == bj else (0.5 if ai[0] == bj[0] else 1.0)
            cur[j] = min(prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + sub)
        prev = cur
    return prev[-1]


class Diff:
    def __init__(self, A, B, mp=None):
        self.A, self.B = A, B
        if mp is None:
            mp, self.votes = vote_map(A, B)
        else:
            self.votes = Counter()
        self.mp = mp
        # A locals named by themselves 'm<i>' when mapped, B locals renamed to A's index
        self.ma = {i: i for i in mp}
        self.mb = {j: i for i, j in mp.items()}
        self.ea = [rename(A, s['toks'], self.ma, 'a') for s in A.stmts]
        self.eb = [rename(B, s['toks'], self.mb, 'b') for s in B.stmts]
        self.ops = lcs_pairs(self.ea, self.eb)
        self.ua, self.ub = [], []
        for tag, i1, i2, j1, j2 in self.ops:
            if tag != 'equal':
                self.ua += range(i1, i2)
                self.ub += range(j1, j2)
        # moves: an exact statement unmatched on both sides
        self.moves = []
        pool = defaultdict(list)
        for j in self.ub:
            pool[self.eb[j]].append(j)
        for i in self.ua:
            if pool.get(self.ea[i]):
                j = pool[self.ea[i]].pop(0)
                if self.ea[i] and self.ea[i][0][0] in SOLO:
                    pool[self.ea[i]].insert(0, j)
                    continue
                self.moves.append((i, j))

    def distance(self, levels=True):
        mi = {i for i, _ in self.moves}
        mj = {j for _, j in self.moves}
        d = float(len(self.moves))
        for tag, i1, i2, j1, j2 in self.ops:
            if tag == 'equal':
                continue
            ta = [t for i in range(i1, i2) if i not in mi for t in self.ea[i]]
            tb = [t for j in range(j1, j2) if j not in mj for t in self.eb[j]]
            d += tok_dist(ta, tb)
        A, B = self.A, self.B
        d += abs(len(A.locals) - len(B.locals))
        for i, j in self.mp.items():
            la, lb = A.locals[i], B.locals[j]
            if not levels:
                la, lb = (la[0],) + tuple(la[2:4]), (lb[0],) + tuple(lb[2:4])
            d += 0.5 * sum(1 for x, y in zip(la, lb) if x != y) + 0.5 * abs(len(la) - len(lb))
            d += 0.25 * (abs(A.uses[i] - B.uses[j]) + abs(A.defs[i] - B.defs[j]))
        if levels and A.scopes != B.scopes:
            d += 0.5
        return d


def loose(c):
    """canonical form without scope levels, scope records and the type word of locals ([M] 0x42c510: stage 1's new
    locals carry type 0x603, the source's 0x613; both give 100)"""
    return (c[0], tuple((l[0],) + tuple(l[2:4]) for l in c[1]))


def distance(A, B, levels=True):
    """levels=False: the scope level of locals and the scope records are ignored (`loose`; [M] on 0x4d8950 the
    stage-1 merge keeping the inner level and the source hoist to the outer level both give 100)"""
    if A.canon() == B.canon() or (not levels and loose(A.canon()) == loose(B.canon())):
        return 0.0
    return max(1.0, Diff(A, B).distance(levels))


# ------------------------------------------------------------------------------------------ explain
def _is_def(toks, L):
    return (len(toks) >= 3 and toks[-1][0] == 0x4b and toks[0][0] == 0x26 and toks[0][2] == (('L', L),)
            and toks[-2][0] == 0x32)


def _sub_load(toks, L, X):
    """replace every `sym L; load` by X in toks"""
    out, k, n = [], 0, 0
    while k < len(toks):
        t = toks[k]
        if t[0] == 0x26 and t[2] == (('L', L),) and k + 1 < len(toks) and toks[k + 1][0] == 0x30:
            out += X
            k += 2
            n += 1
            continue
        out.append(t)
        k += 1
    return out, n


def _find_run(hay, X):
    n = len(X)
    return [i for i in range(len(hay) - n + 1) if tuple(hay[i:i + n]) == tuple(X)]


def explain(A, B, limit=12):
    """A = ours / start, B = target. -> list of findings (dicts)"""
    out = []
    if A.canon() == B.canon():
        if A.residues() != B.residues():
            out.append({'kind': 'keyres', 'human': 'canonical IL equal; key residues mod 64 of address constants differ',
                        'detail': [(a, b) for a, b in zip(A.residues(), B.residues()) if a != b][:6]})
        return out
    D = Diff(A, B)
    eA, eB = D.ea, D.eb
    names_a = {i: A.localname.get(i) for i in range(len(A.locals))}
    names_b = {}
    for j in range(len(B.locals)):
        names_b[j] = B.localname.get(j)

    def sa(i):
        return A.run_str(A.stmts[i]['toks'])

    def sb(j):
        return B.run_str(B.stmts[j]['toks'])
    explained_a, explained_b = set(), set()
    # --- symbols: unmapped locals
    mapped_b = set(D.mp.values())
    new_b = [j for j in range(len(B.locals)) if j not in mapped_b and B.locals[j][0] in (1, 2)]
    new_a = [i for i in range(len(A.locals)) if i not in D.mp and A.locals[i][0] in (1, 2)]
    # named values inserted / removed: inline every single-definition unmatched local of one side JOINTLY (a statement
    # may use several), then look for the rewritten statements on the other side
    for side, F, G, eF, eG, cand, tag, uF, uG, exF, exG in (
            ('B', B, A, eB, eA, new_b, 'b', D.ub, D.ua, explained_b, explained_a),
            ('A', A, B, eA, eB, new_a, 'a', D.ua, D.ub, explained_a, explained_b)):
        defs = {}
        for L in cand:
            ks = [k for k in range(len(F.stmts)) if _is_def(F.stmts[k]['toks'], L)]
            if len(ks) == 1:
                defs[L] = ks[0]
        if not defs:
            continue
        rew = {k: list(eF[k]) for k in range(len(F.stmts)) if k not in defs.values()}
        used = defaultdict(list)
        for L, dk in sorted(defs.items(), key=lambda kv: -kv[1]):
            X = list(eF[dk][1:-2])
            for k in rew:
                new, n = _sub_load_tag(rew[k], '%s%d' % (tag, L), X)
                if n:
                    rew[k] = new
                    used[L].append(k)
        pool = defaultdict(list)
        for j in uG:
            pool[eG[j]].append(j)
        hit = {}
        for k in sorted({k for ks in used.values() for k in ks}):
            m = pool.get(tuple(rew[k]))
            if m:
                hit[k] = m.pop(0)
        for L, dk in sorted(defs.items(), key=lambda kv: kv[1]):
            ks = used.get(L, [])
            if not ks or not all(k in hit for k in ks):
                continue
            exF.add(dk)
            for k in ks:
                exF.add(k)
                exG.add(hit[k])
            gl = G.stmts[hit[ks[0]]]['line']
            X = F.run_str(F.stmts[dk]['toks'][1:-2])
            nm = F.localname.get(L)
            if side == 'B':
                out.append({'kind': 'named-value-inserted', 'line_a': gl, 'line_b': F.stmts[dk]['line'], 'symbol': nm,
                            'human': 'target names the value `%s` in a local (`%s`, %d use%s) where ours computes it in '
                                     'place (our line %d)' % (X, nm, len(ks), 's' if len(ks) > 1 else '', gl)})
            else:
                out.append({'kind': 'named-value-removed', 'line_a': F.stmts[dk]['line'], 'line_b': gl, 'symbol': nm,
                            'human': 'target computes `%s` in place; ours names it in local `%s` (our line %d)' % (
                                X, nm, F.stmts[dk]['line'])})
    # --- expression reused vs duplicated: one load of a local on one side where the other side has the local's
    # defining expression (the definition nearest before the statement); one occurrence at a time
    def dupscan(F, eF, uF, exF, G, eG, uG, exG, tagof, kind):
        pool = defaultdict(list)
        for j in uG:
            if j not in exG:
                pool[eG[j]].append(j)
        defs = defaultdict(list)
        for k, s_ in enumerate(F.stmts):
            tk = s_['toks']
            if len(tk) >= 3 and tk[-1][0] == 0x4b and tk[0][0] == 0x26 and tk[0][2] and tk[0][2][0][0] == 'L' \
                    and tk[-2][0] == 0x32:
                defs[tk[0][2][0][1]].append(k)
        for k in uF:
            if k in exF:
                continue
            toks = list(eF[k])
            done = False
            for p in range(len(toks) - 1):
                t = toks[p]
                if done or t[0] != 0x26 or len(t[2]) != 1 or t[2][0][0] != 'L' or toks[p + 1][0] != 0x30:
                    continue
                L = F.stmts[k]['toks'][p][2][0][1]
                prev = [d for d in defs.get(L, []) if d < k]
                if not prev:
                    continue
                X = list(eF[prev[-1]][1:-2])
                new = tuple(toks[:p] + X + toks[p + 2:])
                m = pool.get(new)
                if m:
                    jj = m.pop(0)
                    exF.add(k)
                    exG.add(jj)
                    done = True
                    nm = F.localname.get(L)
                    xs = F.run_str(F.stmts[prev[-1]]['toks'][1:-2])
                    if kind == 'expr-duplicated':
                        out.append({'kind': kind, 'line_a': F.stmts[k]['line'], 'line_b': G.stmts[jj]['line'], 'symbol': nm,
                                    'human': 'target re-computes `%s` at our line %d where ours re-uses local `%s` '
                                             '(local kept)' % (xs, F.stmts[k]['line'], nm)})
                    else:
                        out.append({'kind': kind, 'line_a': G.stmts[jj]['line'], 'line_b': F.stmts[k]['line'], 'symbol': nm,
                                    'human': 'target re-uses local `%s` where ours re-computes `%s` (our line %d)' % (
                                        nm, xs, G.stmts[jj]['line'])})
    dupscan(A, eA, D.ua, explained_a, B, eB, D.ub, explained_b, None, 'expr-duplicated')
    dupscan(B, eB, D.ub, explained_b, A, eA, D.ua, explained_a, None, 'expr-reused')
    # --- merge / split: unify two locals and re-compare
    nv = sum(1 for o in out if o['kind'] == 'named-value-inserted') - sum(1 for o in out if o['kind'] == 'named-value-removed')
    if len(B.locals) - len(A.locals) != nv and len(A.locals) + len(B.locals) < 400:
        base_d = D.distance()
        found = _merge_split(A, B, D, base_d)
        out += found
        if found:
            explained_a |= set(D.ua)
            explained_b |= set(D.ub)
    # --- moves / swaps
    for i, j in D.moves:
        if i in explained_a:
            continue
        explained_a.add(i)
        explained_b.add(j)
        sw = any((i2, j2) for i2, j2 in D.moves if abs(i2 - i) == 1 and abs(j2 - j) == 1)
        out.append({'kind': 'stmt-swapped' if sw else 'stmt-moved', 'line_a': A.stmts[i]['line'],
                    'line_b': B.stmts[j]['line'],
                    'human': 'statement `%s` at our line %d sits at target position of line %d' % (
                        sa(i), A.stmts[i]['line'], B.stmts[j]['line'])})
    # --- remaining unaligned regions, pairwise
    for tag, i1, i2, j1, j2 in D.ops:
        if tag == 'equal':
            continue
        ra = [i for i in range(i1, i2) if i not in explained_a]
        rb = [j for j in range(j1, j2) if j not in explained_b]
        if not ra and not rb:
            continue
        ta = [t for i in ra for t in eA[i]]
        tb = [t for j in rb for t in eB[j]]
        line_a = A.stmts[ra[0]]['line'] if ra else (A.stmts[i1 - 1]['line'] if i1 else 0)
        line_b = B.stmts[rb[0]]['line'] if rb else 0
        kinds = classify_region(ta, tb, A, B, ra, rb)
        for k, h in kinds:
            out.append({'kind': k, 'line_a': line_a, 'line_b': line_b, 'human': h})
    # --- symbol attributes / scopes
    for i, j in D.mp.items():
        la, lb = A.locals[i], B.locals[j]
        if la[:4] != lb[:4]:
            out.append({'kind': 'symbol-attr', 'symbol': names_a.get(i),
                        'human': 'local `%s`: ours %s, target %s (kind,type,class,size)' % (names_a.get(i), la[:4], lb[:4])})
        elif len(la) > 4 and len(lb) > 4 and la[4] != lb[4]:
            out.append({'kind': 'scope-change', 'symbol': names_a.get(i),
                        'human': 'local `%s` declared at scope level %s (ours) vs %s (target)' % (names_a.get(i), la[4], lb[4])})
    if A.scopes != B.scopes and not any(o['kind'] in ('scope-change', 'symbol-merge', 'symbol-split') for o in out):
        out.append({'kind': 'scope-change', 'human': 'scope records differ: %d vs %d' % (len(A.scopes), len(B.scopes))})
    if A.residues() != B.residues():
        out.append({'kind': 'keyres', 'human': 'key residues mod 64 of address constants differ (G10 input; info)'})
    return out[:limit * 3]


def _sub_load_tag(toks, L, X):
    out, k, n = [], 0, 0
    while k < len(toks):
        t = toks[k]
        if t[0] == 0x26 and t[2] == (('L', L),) and k + 1 < len(toks) and toks[k + 1][0] == 0x30:
            out += X
            k += 2
            n += 1
            continue
        out.append(t)
        k += 1
    return out, n


def _merge_split(A, B, D, base_d, rounds=6):
    """unify two same-attribute locals on the side that has more, repeatedly, while it lowers the distance"""
    out = []
    more, less, kind = (A, B, 'symbol-merge') if len(A.locals) > len(B.locals) else (B, A, 'symbol-split')
    cur_d = base_d
    for _ in range(rounds):
        cands = defaultdict(list)
        for i, l in enumerate(more.locals):
            if l[0] in (1, 2):
                cands[l[1:4]].append(i)
        best = None
        tried = 0
        for key, ids in cands.items():
            for x in range(len(ids)):
                for y in range(x + 1, len(ids)):
                    if tried > 80:
                        break
                    tried += 1
                    a, b = ids[x], ids[y]
                    M = _Merged(more, a, b)
                    d2 = Diff(M, less) if more is A or kind == 'symbol-merge' else Diff(less, M)
                    v = d2.distance()
                    if v < cur_d - 0.5 and (best is None or v < best[0]):
                        best = (v, a, b, M)
        if not best:
            break
        v, a, b, M = best
        n1, n2 = more.localname.get(a), more.localname.get(b)
        if kind == 'symbol-merge':
            h = 'target uses ONE local where ours has two: `%s` and `%s` (distance %.1f -> %.1f when unified)' % (
                n1, n2, cur_d, v)
        else:
            h = 'target has TWO locals where ours has one: target `%s` and `%s` (distance %.1f -> %.1f when unified)' % (
                n1, n2, cur_d, v)
        out.append({'kind': kind, 'human': h, 'symbol': '%s+%s' % (n1, n2)})
        more, cur_d = M, v
        if len(more.locals) <= len(less.locals):
            break
    return out


class _Merged(object):
    """view of an FnIL with local b renamed to a (first-appearance numbering kept)"""

    def __init__(self, f, a, b):
        self.__dict__.update(f.__dict__)
        lo, hi = min(a, b), max(a, b)

        def rn(o):
            if o[0] != 'L':
                return o
            v = o[1]
            if v == hi:
                v = lo
            elif v > hi:
                v -= 1
            return ('L', v)
        self.stmts = [dict(s, toks=[(t[0], t[1], tuple(rn(o) for o in t[2])) for t in s['toks']]) for s in f.stmts]
        self.locals = [l for i, l in enumerate(f.locals) if i != hi]
        self.localname = {(i if i < hi else i - 1): n for i, n in f.localname.items() if i != hi}
        self.uses = Counter()
        self.defs = Counter()
        for i, n in f.uses.items():
            self.uses[lo if i == hi else (i if i < hi else i - 1)] += n
        for i, n in f.defs.items():
            self.defs[lo if i == hi else (i if i < hi else i - 1)] += n

    def canon(self):
        return (tuple(tuple(s['toks']) for s in self.stmts), tuple(self.locals), tuple(self.scopes))

    def run_str(self, toks, names=None):
        return FnIL.run_str(self, toks, names)

    def tok_str(self, t, names=None):
        return FnIL.tok_str(self, t, names)

    def residues(self):
        return self.keyres


CASTS = {0x2c, 0x39}


def _chunk_class(x, y):
    """one differing chunk of a token diff (x = ours, y = target) -> class"""
    if not x and all(t[0] in CASTS for t in y) or not y and all(t[0] in CASTS for t in x):
        return 'type'
    if len(x) == len(y) and all(p[0] == q[0] for p, q in zip(x, y)):
        cls = set()
        for p, q in zip(x, y):
            pn = [o for o in p[2] if o[0] != 'T']
            qn = [o for o in q[2] if o[0] != 'T']
            if pn != qn:
                cls.add('const' if p[0] == 0x33 else 'sym')
            if [o for o in p[2] if o[0] == 'T'] != [o for o in q[2] if o[0] == 'T']:
                cls.add('type')
        return cls.pop() if len(cls) == 1 else 'mixed'
    if len(x) == len(y) == 1 and x[0][0] not in (0x26, 0x33, 0x28) and y[0][0] not in (0x26, 0x33, 0x28):
        return 'opform'
    if x and y and all(t[0] not in (0x26, 0x33, 0x28) for t in x + y):
        return 'opform'
    # operators and constants only (no symbol leaf added / removed): `!x` vs `x == 0`, `i++` vs `i += 1`
    if all(t[0] not in (0x26, 0x28) for t in x + y):
        return 'opform'
    return 'other'


def classify_region(ta, tb, A, B, ra, rb):
    """one unaligned region -> [(kind, human)]"""
    import difflib
    out = []
    ctl_a = [t for t in ta if t[0] in CTRL]
    ctl_b = [t for t in tb if t[0] in CTRL]
    sa = ' | '.join(A.run_str(A.stmts[i]['toks']) for i in ra)[:220]
    sb = ' | '.join(B.run_str(B.stmts[j]['toks']) for j in rb)[:220]
    if [t[0] for t in ctl_a] != [t[0] for t in ctl_b]:
        out.append(('control-flow', 'control statements differ (ours %s / target %s): ours `%s` target `%s`' % (
            ''.join(SHORT.get(t[0], '?')[0] for t in ctl_a), ''.join(SHORT.get(t[0], '?')[0] for t in ctl_b), sa, sb)))
        return out
    if not ta:
        return [('stmt-inserted', 'target has extra statement(s) `%s`' % sb)]
    if not tb:
        return [('stmt-removed', 'ours has extra statement(s) `%s`' % sa)]
    # operand swap: same leaves, operator tokens may be mirrored (a <= b vs b >= a)
    lo = 0
    while lo < min(len(ta), len(tb)) and ta[lo] == tb[lo]:
        lo += 1
    hi = 0
    while hi < min(len(ta), len(tb)) - lo and ta[-1 - hi] == tb[-1 - hi]:
        hi += 1
    ma, mb = ta[lo:len(ta) - hi], tb[lo:len(tb) - hi]
    if ma and len(ma) == len(mb):
        if Counter(ma) == Counter(mb):
            for cut in range(1, len(ma)):
                if ma[cut:] + ma[:cut] == mb:
                    return [('operand-swap', 'two adjacent operand runs exchanged: ours `%s` target `%s`' % (sa, sb))]
        # mirrored compare: the last token is the operator, the rest is a rotation
        if ma[-1][0] != mb[-1][0] and ma[-1][0] in CMPOPS and mb[-1][0] in CMPOPS:
            ra_, rb_ = ma[:-1], mb[:-1]
            for cut in range(1, len(ra_)):
                if ra_[cut:] + ra_[:cut] == rb_:
                    return [('operand-swap', 'compare operands exchanged, operator mirrored: ours `%s` target `%s`' % (
                        sa, sb))]
        if Counter(ma) == Counter(mb):
            return [('reorder', 'same tokens in another order: ours `%s` target `%s`' % (sa, sb))]
    opa = Counter(t[0] for t in ta if 0x0f <= t[0] <= 0x19)
    opb = Counter(t[0] for t in tb if 0x0f <= t[0] <= 0x19)
    if opa != opb:
        return [('op-form', 'compound assignment vs plain assignment: ours `%s` target `%s`' % (sa, sb))]
    sm = difflib.SequenceMatcher(None, ta, tb, autojunk=False)
    cls = set()
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag != 'equal':
            cls.add(_chunk_class(ta[i1:i2], tb[j1:j2]))
    names = {'type': 'type-change', 'const': 'const-change', 'sym': 'symbol-use', 'opform': 'op-form'}
    if len(cls) == 1 and cls <= set(names):
        k = names[cls.pop()]
        return [(k, '%s: ours `%s` target `%s`' % (k, sa, sb))]
    if cls <= {'type', 'const', 'opform'} and cls:
        return [('op-form', 'operator / constant / type form: ours `%s` target `%s`' % (sa, sb))]
    return [('other', 'ours `%s` | target `%s`' % (sa, sb))]


# ------------------------------------------------------------------------------------------ CLI
def compare(da, db, fn, fn_b=None):
    A = FnIL(da, fn)
    B = FnIL(db, fn_b or A.name)
    return A, B, distance(A, B), explain(A, B)


def cmd_main(a):
    A, B, d, ex = compare(a.set_a, a.set_b, a.fn)
    if a.json:
        print(json.dumps({'fn': A.name, 'canon_a': A.chash(), 'canon_b': B.chash(), 'distance': d, 'explain': ex},
                         indent=1, default=str))
        return 0
    if a.show:
        print(A.listing())
        print(B.listing())
    print('%s  canon A %s  B %s  distance %.2f  locals %d/%d  statements %d/%d' % (
        A.name, A.chash(), B.chash(), d, len(A.locals), len(B.locals), len(A.stmts), len(B.stmts)))
    for e in ex:
        print('  %-22s %s' % (e['kind'], e['human']))
    return 0


SELFTEST = [  # unit, addr, EXACT counts of the IL edit kinds explain() must name (pre = A, post = B)
    ('worldrain', 0x46d3c0, {'named-value-inserted': 2}),             # areas, owner
    ('legocar', 0x445a80, {'expr-duplicated': 1}),                    # count via the member chain, not `base`
    ('displaytexture', 0x4d8950, {'symbol-merge': 3}),                # y, stepX, stepY twins
    ('hulltriangle', 0x50bea0, None),                                 # pointer walk: no edit kind for it (distance > 0)
]


def capture_side(src, out):
    """c2replay capture of one pinned source file (unit name = the file's name) -> saved set dir"""
    import subprocess
    r = subprocess.run([sys.executable, os.path.join(TOOLDIR, 'c2replay.py'), 'capture', os.path.basename(src),
                        '--src', src, '--out', out], cwd=ROOT, capture_output=True, text=True, errors='replace')
    if r.returncode or not os.path.exists(os.path.join(out, 'meta.json')):
        raise SystemExit('capture of %s failed (a pinned source that no longer compiles against the current headers '
                         'means: re-pin needed):\n%s' % (src, (r.stdout + r.stderr)[-1200:]))
    return out


def selftest():
    """pre / post sides of the fixing commit rebuilt from git (iltools_selftest.pin), captured into a fresh
    HERE/selftest/ildiff-<pid>; explain(pre, post) must name exactly the kinds deep1 found."""
    import iltools_selftest as S
    rd = S.run_dir(HERE, 'ildiff')
    ok = True
    for u, ad, want in SELFTEST:
        pre_src, post_src = S.pin(S.PIN_SLOT_PICK, u + '.cpp', os.path.join(rd, 'src_' + u), near='0x%x' % ad)
        pre = capture_side(pre_src, os.path.join(rd, u + '.pre'))
        post = capture_side(post_src, os.path.join(rd, u + '.post'))
        A, B, d, ex = compare(pre, post, ad)
        _, _, d0, _ = compare(post, post, ad)
        kinds = Counter(e['kind'] for e in ex)
        good = d0 == 0 and d > 0 and (want is None or all(kinds.get(k) == n for k, n in want.items()))
        ok = ok and good
        print('%s 0x%x distance pre->post %.2f (post->post %.2f) kinds %s want %s : %s' % (
            u, ad, d, d0, dict(kinds), want or 'distance > 0', 'OK' if good else 'FAIL'))
        for e in ex[:4]:
            print('     %s' % e['human'][:200])
    if ok:
        S.done_dir(rd)
    print('SELFTEST', 'PASS' if ok else 'FAIL (sets kept in %s)' % rd)
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('set_a', nargs='?')
    ap.add_argument('set_b', nargs='?')
    ap.add_argument('--fn')
    ap.add_argument('--json', action='store_true')
    ap.add_argument('--show', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not (a.set_a and a.set_b and a.fn):
        ap.print_help()
        return 2
    for d in (a.set_a, a.set_b):
        if not os.path.exists(os.path.join(d, 'meta.json')):
            sys.exit('ildiff: %s is not a saved c2replay set (no meta.json); make one with '
                     'python tools/c2replay.py capture UNIT.cpp [--src FILE] --out DIR' % d)
    return cmd_main(a)


if __name__ == '__main__':
    sys.exit(main())
