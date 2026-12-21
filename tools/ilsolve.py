#!/usr/bin/env python
"""ilsolve.py - stage 1 of the compiler-based solver (deep1-ilb, 2026-11-23): BACKEND SEARCH over IL edits.

  python ilsolve.py UNIT.cpp:0xADDR[@SRC] ... | --list FILE  [--jobs N] [--depth D] [--beam K] [--budget RUNS]
                    [--kinds a,b,...] [--out DIR] [--no-targets]
  python ilsolve.py --selftest [--jobs N]   pre-fix sources from git -> must re-find 0x4d8950 (E1) 0x445a80 (E7)
                                            0x46d3c0 (E3) 0x50bea0 (E12) 0x485160 (E14) 0x4d3a60 (E15)
                                            0x4d1390 (E11, HEAD source; skipped once it is at 100)
  python ilsolve.py --selftest-quick        0x445a80 only (a handful of runs)
  python ilsolve.py --canon DIR --fn 0xADDR          canonical IL listing (keys by first use, no line/file marks)

For each function: the unit is captured once (c2replay capture, optionally from a variant source @SRC), the
function's ex (postfix IL) and sy (local symbol records) blocks are cut out as standalone buffers, and IL edits are
applied to those buffers (variable length; the buffers are spliced back with every later offset of the unit fixed
up by c2replay_mut.Full). c2 alone is run on each edited set (one private copy of the set per worker), and the
function is scored against the ORIGINAL with the build's scorer (the same as `c2replay.py run --score`).
Search: all single edits (dedup by resulting IL bytes), then beam levels 2..D over the best K states (default
D 3, K 6; level >= 3 is a greedy climb, needed for multi-merge solutions like 0x4d8950), stop at the first 100,
`--budget` caps c2 runs per function. Every edited IL is re-decoded to its end before it is run; c2 rc != 0 = invalid.

Edit kinds (E-numbers of the deep1-ilb brief). `legal` = meaning preserved by the stated check; `nh` = needs a human
(alias / call / control flow not decided by the check); `U` = hypothesis edit (changes types / context, not meaning-
checked). Checks are on the IL: pure = only sym/symaddr/const/load/cast/arith tokens (no call 0x55, no assign 0x4b,
no op-assign, no unknown opcode).
  E1 merge    two class-1 locals of one record type and size, not address-taken, every occurrence of one before
              every occurrence of the other, the later one's first occurrence a plain definition, no loop holding
              both -> one symbol (key B -> key A, B's record dropped)                                  [legal]
              also `merge*`: every same-name twin group at once                                         [legal]
  E2 split    a local re-defined by a plain definition D that dominates the rest (no jump from before D to after
              it, D's block not closed before the last later use, no loop holding D and an earlier use) -> the uses
              from D on get a new symbol (new record, fresh key)                                       [legal]
  E3 name     a pure subtree rooted at a value load (global, member, chain) inside a statement whose earlier part
              (postfix order) is pure -> `T tmp = expr;` inserted before the statement, the subtree replaced by a
              load of tmp (the front end's shape, measured on worldrain 0x46d3c0: two line marks, sym tmp, expr,
              op_32 type, assign; record type 86 nn class 1 size 4)                 [legal; nh after a label]
  E4 unname   a local defined once by a pure expression and read once in the next statement -> substituted, its
              definition and record removed                                         [legal when the read's prefix is pure]
  E5 move     statement moves (ilsweep.enumerate_moves: movestmt / swapstmt / movexblk with its legality classes;
              illegal moves are not run)                                            [ilsweep class]
  E6 swap     commutative operand swap, reassociation (regscreen_il), compare operand swap (cmpswap)
                                                                       [commute legal; reassoc, cmpswap nh]
  E7 dupread  a later read `sym L; load` of a local defined once by a pure expression E -> a fresh copy of E (the
              image of re-reading through the member chain, legocar 0x445a80); `reuse` = the reverse (a later
              subtree byte-equal to E -> a read of L). Check: from the definition to the use (plus any loop that
              holds the use but not the definition) no call and no store except to plain locals E does not read
                                                                     [legal; nh when a call / store / jump is in the way]
  E8 index    `v[j]` <-> pointer walk is not an IL-local edit: only LOGGED when an indexed load is seen in a loop
  E9 keyshift keys of the function's own address constants + N (mod 64), N = 1..63 (single level only) [U context]
  E10 ptrint  type byte of one node int <-> pointer (regscreen_il)                                       [U]
 Added by deep2-il (shapes from captured minimal source pairs, notes/workers/deep2-il.md):
  E11 opassign `L = L op Y` -> `L op= Y` [legal; nh if Y is not pure]; opjoin the reverse [legal];
              opsplit `L = X op Y` -> `L = X; L op= Y;` (Y pure, not reading L) [legal]; opmerge the reverse [legal]
  E12 ptrwalk for loop with `j = 0 ... j++` and reads `v[j]` -> `*v` with `v++` in the increment
                                                         [legal; nh if j does not start at 0 / v is read after]
  E13 callname   a call's scalar value inside a statement -> `T tmp = f(..);` before it [legal; nh if an effect
                 precedes the call in the statement]; callunname the reverse (one read, next statement);
      copy       `T c = L;` after L's single definition, later reads of L read c (float copy chain) [legal];
      uncopy     the reverse (c a copy of a once-written local) [legal]
  E14 tailonce   `if (c) { A; T; return; } B; T` -> `if (c) { A } else { B } T` (rule X49) [legal];
      taildup    the reverse: T copied into the if arm with a return, the else arm becomes the code after [legal]
  E15 guard      `if (c) { A; return; } F` -> `if (!c) { F; return; } A` (rule X48; F = straight path to the
                 return, dropped where nothing else reaches it) [legal]; unguard the reverse [legal];
      armswap    `if (c) A else B` -> `if (!c) B else A` [legal]; elsewrap / elseunwrap: the code after an if
                 that returns <-> its else arm [legal]; for2while / while2for: `for (i; c; inc) body` <->
                 `i; while (c) { body; inc; }` (no continue in the body) [legal]
  The inverted condition is the inverse compare (!= ==, > <=, >= <), else the conditional jump flips (`if (!x)`).
  Structural edits rebuild every block-close value and the scope records from the new nesting (c2 reads the
  scope records in step with the block opens: a missing one = rc 2); new labels get a fresh key at the end
  (the front end numbers the label where it parses it, so its later keys are +1: key ORDER is kept, values not).
      case       E16 caseswap / caseshare / casedup (switch case order); param: E17 paramcopy (deep2-il)
 Added by deep3-d (shapes: probe5 pairs + netsession 0x4b1fa0 pre/post, notes/workers/deep3-d.md):
  E20 into     callinto / nameinto: the value callname / name would put in a new local stored into an EXISTING plain
               local of the same type that is dead there (`value = atol(..); if (value >= n)`, netsession)
               [offered only when legal: the local is never read, or (callinto) only read before with no loop
               holding both; nameinto only into a local that is never read]
  E21 perm     stmtperm: a run of 3-4 neighbouring call-free stores in an order no single move (E5) reaches
               (reversal, ...; X54 store order) [offered only when ilsweep.verdict says legal for every exchanged
               pair]; movecall: a statement holding a call moved past 1-2 neighbouring statements [verdict class]
  E22 decl     keyswap: two locals declared in the other order (only their front-end keys change; tokens and record
               order do not, probe prDc/prDd) [legal]; declinit: two neighbouring initialised declarations swapped
               (statements + keys, prDa/prDb) [verdict class]
  E23 chain    chain: `b = c; a = c;` / `b = c; a = b;` -> `a = b = c;` (one statement: targets a, b, value, two
               store conversions, one assign); unchain the reverse [legal; nh when a's address reads b or both
               stores go through memory]
  E24 cond     condswap: `a && b` -> `b && a`, `a || b` -> `b || a` (operand runs exchanged; for || the jumps keep
               their targets by position with the inverse sense) [legal only when both operands read plain variables
               / this members / constants; nh with a call, a store or a dereference]
  E25 commute  commute+: | and ^ operands, and + * & with a call in an operand (E6 skips both) [legal; nh when
               both operands hold a call]
  Frontier: besides the best --beam states and --beam-same no-change states, --beam-div (default 6) further kinds (structural kinds first)
  keep their best code-changing legal state whatever its score (an order edit can lose alone and win in a pair).
  E26 embed    embed: `L = E;` then the next statement's first read of L -> `(L = E)` at that read (x87: the value
               stays on the FPU stack, `fld st(0); fmul [m]` at that use, register-local reads after it; 0x48c540,
               0x4767c0) [legal]; unembed the reverse [legal]                            (res1, notes/workers/res1.md)
  E27 consttype a stored constant 0 int <-> float 0.0 (bit-identical; CONST-REG rule CR1) [legal]
  E28 constweb cmpzero `!x` <-> `x == 0`; constlocal / constlocal*: constant-0 uses read a new `int zero = 0;` [legal]
  E29 lmerge   two plain locals of one record type whose LIVE RANGES are disjoint by IL liveness (tools/ilmerge_live.py:
               interleaved / loop uses E1's occurrence-order test rejects) -> one symbol [legal] (res5)
  E32 dup59    an op_59 node (value / paren node) duplicated: two 0x162 fp-pseudos, c2 FUN_107657b0 bypasses only one,
               the next x87 load waits 3 cycles; source  via a parenthesizing macro (ng21 0x40c460) [legal]
  E33 killdef  a second, killed definition of a plain local (killinit / killre [legal], killtop [nh]): no code, but it
               moves the tie key, a split piece's benefit and the emitted store's place (KILLED-DEF-KEY, I79; 0x50a8b0;
               op217)
  --kinds names: merge lmerge dupread name unname split opassign call ptrwalk tail block else loop case param into chain
  cond decl commute embed dup59 killdef consttype constweb swap move perm keyshift.

Outputs (under --out, default this script's directory): runs/<addr>.tsv (every run), targets/<addr>/ for each solved
function (a full saved c2replay set whose IL is the winning edit, ref.obj regenerated from it, edit.json),
solved.tsv (one row per function tried), stats.tsv (per kind: tried / c2 ok / changed / gains / 100s).
"""
import argparse
import time as _t0mod
T0 = _t0mod.time()     # process start: --max-seconds counts from here (scorer start-up included)
import hashlib
import json
import os
import re
import shutil
import struct
import sys
import threading
import time
import queue
import lr2paths
from concurrent.futures import ThreadPoolExecutor

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-ilsolve')
os.makedirs(HERE, exist_ok=True)
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
TOOLS = TOOLDIR
sys.path.insert(0, TOOLS)
import c2replay as C  # noqa: E402
import c2replay_il as IL  # noqa: E402
import c2replay_mut as M  # noqa: E402
import regscreen_il as RS  # noqa: E402
import ilsweep as SW  # noqa: E402

LEAF = {0x26, 0x28, 0x33}
UNARY = {0x30, 0x08, 0x0e, 0x5a, 0x2c, 0x32}    # 0x39 is a conditional jump (deep2-il probe pr15c), not a cast
BINARY = {0x02, 0x03, 0x04, 0x05, 0x06, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x27}
PURE = LEAF | UNARY | BINARY
LOADS = {0x30, 0x5a}
CALLOPS = {0x55}            # the call itself (0x3e opens a call: its operands follow; measured in the dumps)
OPASSIGN = set(range(0x0f, 0x1a)) | {0x35, 0x36}
JUMPS = {0x38, 0x39, 0x3a, 0x3b}
PRAGMA, LABEL, BOPEN, BCLOSE, ASSIGN, SYM = 0x4f, 0x29, 0x53, 0x54, 0x4b, 0x26
# source operator of each binary IL opcode (deep2-il probe pr11a; c2replay_il.OPN names 0x09..0x0d wrongly)
SRCOP = {0x02: '+', 0x03: '-', 0x04: '*', 0x05: '/', 0x06: '%', 0x0b: '&', 0x0c: '|', 0x0d: '^', 0x09: '<<',
         0x0a: '>>', 0x27: '+'}
KEY_I, NAME_I, LEVEL_I = 2, 4, 1


# ============================================================================================ function IL model
class Fn:
    """standalone ex / sy buffers of one function, decoded"""

    def __init__(self, ex, sy, tb, unit):
        self.ex, self.sy, self.tb, self.unit = ex, sy, tb, unit
        self.toks, r = IL.read_body(ex, 0, tb)
        if r.p != len(ex):
            raise IL.FormatError('ex block decodes to %d of %d bytes' % (r.p, len(ex)))
        self.syms, r2 = IL.read_syms(sy, 0)
        if r2.p != len(sy):
            raise IL.FormatError('sy block decodes to %d of %d bytes' % (r2.p, len(sy)))
        self.rec = {}
        for rec in self.syms:
            if rec.kind in (1, 2, 3, 7) and 'key' in rec.f:
                self.rec[rec.f['key']] = rec
        self.labels = set(k for k, r in self.rec.items() if r.kind == 3)
        self.occ = {}
        for i, t in enumerate(self.toks):
            for p in t.keys():
                if p[2] in self.rec:
                    self.occ.setdefault(p[2], []).append(i)
        self.label_at = {}
        for i, t in enumerate(self.toks):
            if t.op == LABEL and t.keys():
                self.label_at[t.keys()[0][2]] = i
        # loop ranges: a jump / conditional jump back to an earlier label
        self.loops = []
        for i, t in enumerate(self.toks):
            if t.op in JUMPS and t.keys():
                a = self.label_at.get(t.keys()[0][2])
                if a is not None and a < i:
                    self.loops.append((a, i))
        self.depth = []
        d = 0
        for t in self.toks:
            if t.op == BOPEN:
                d += 1
            self.depth.append(d)
            if t.op == BCLOSE:
                d -= 1
        self._segs = None

    def tb_(self, i):
        t = self.toks[i]
        return self.ex[t.off:t.end]

    def name(self, key):
        r = self.rec.get(key)
        if r is not None:
            return r.f.get('name') or 'k%d' % key
        n = self.unit.names.get(key) or 'k%d' % key
        m = re.match(r'^\?([A-Za-z_0-9]+)@@', n)
        return m.group(1) if m else n

    # ------------------------------------------------------------------ trees
    def sub_start(self, i):
        if i < 0:
            return None
        op = self.toks[i].op
        if op == 0x28 and self.toks[i].keys() and self.toks[i].keys()[0][2] == 0:
            # fx6: `symaddr k0` = the index add of `&v[j]` (base, scaled index): binary, not a leaf (deep3-d)
            r = self.sub_start(i - 1)
            if r is None or r == 0:
                return None
            return self.sub_start(r - 1)
        if op in LEAF:
            return i
        if op in UNARY:
            return self.sub_start(i - 1)
        if op in BINARY:
            r = self.sub_start(i - 1)
            if r is None or r == 0:
                return None
            return self.sub_start(r - 1)
        return None

    def pure(self, lo, hi):
        return all(self.toks[k].op in PURE for k in range(lo, hi))

    def segments(self):
        """[(first token, end token excl)] at every line mark; label / block tokens stand alone"""
        if self._segs is None:
            segs, cur = [], None
            for i, t in enumerate(self.toks):
                if t.op == PRAGMA:
                    if cur is not None and cur[0] != i:
                        segs.append((cur[0], i))
                    cur = [i]
                elif t.op in (LABEL, BOPEN, BCLOSE):
                    if cur is not None and cur[0] != i:
                        segs.append((cur[0], i))
                    segs.append((i, i + 1))
                    cur = None
                elif cur is None:
                    cur = [i]
            if cur is not None:
                segs.append((cur[0], len(self.toks)))
            self._segs = segs
        return self._segs

    def body_start(self, s0, s1):
        k = s0
        while k < s1 and self.toks[k].op == PRAGMA:
            k += 1
        return k

    def seg_of(self, i):
        for s0, s1 in self.segments():
            if s0 <= i < s1:
                return s0, s1
        return None

    def line(self, i):
        for k in range(i, -1, -1):
            t = self.toks[k]
            if t.op == PRAGMA and t.sub == 1:
                return t.prims[1][2]
        return 0

    def simple_def(self, key):
        """the single plain definition `sym key; E; op_32 T; assign` -> (seg start, sym index, E lo, E hi, assign
        index) or None. Only if key has exactly one such definition and no other write."""
        found = []
        for s0, s1 in self.segments():
            b = self.body_start(s0, s1)
            if b >= s1:
                continue
            t = self.toks[b]
            if t.op == SYM and t.keys() and t.keys()[0][2] == key and self.toks[s1 - 1].op == ASSIGN:
                a = s1 - 1
                if self.toks[a - 1].op == 0x32 and self.sub_start(a - 2) == b + 1:
                    found.append((s0, b, b + 1, a - 1, a))
                else:
                    return None
        if len(found) != 1:
            return None
        d = found[0]
        # every other occurrence must be a plain read `sym key; load`
        for i in self.occ.get(key, []):
            if i == d[1]:
                continue
            if not (self.toks[i].op == SYM and i + 1 < len(self.toks) and self.toks[i + 1].op == 0x30):
                return None
        if any(key in [p[2] for p in self.toks[k].keys()] for k in range(d[2], d[3])):
            return None
        return d

    def is_read(self, i):
        return self.toks[i].op == SYM and i + 1 < len(self.toks) and self.toks[i + 1].op == 0x30

    def plain_local(self, key):
        r = self.rec.get(key)
        return (r is not None and r.kind == 1 and r.f.get('class') == 1 and not r.f.get('flags', 0) & 0x2000
                and all(self.toks[i].op == SYM for i in self.occ.get(key, [])))

    def plain_var(self, key):
        """plain_local, or a by-value parameter (class 3) whose address is not taken (res1: opsplit on p_dt, 0x426820)"""
        r = self.rec.get(key)
        return self.plain_local(key) or (r is not None and r.kind == 1 and r.f.get('class') == 3 and not
                                         r.f.get('flags', 0) & 0x2000 and all(self.toks[i].op == SYM for i in
                                                                               self.occ.get(key, [])))

    def expr_text(self, lo, hi):
        st = []
        for k in range(lo, hi):
            t = self.toks[k]
            op = t.op
            try:
                if op == 0x28 and t.keys() and t.keys()[0][2] == 0:
                    y = st.pop()
                    x = st.pop()
                    st.append(('v', '(%s + %s)' % (x[1], y[1])))
                elif op in (0x26, 0x28):
                    nm = self.name(t.keys()[0][2])
                    st.append(('a', nm) if op == 0x26 else ('v', '&' + nm))
                elif op == 0x33:
                    v = [p[2] for p in t.prims if p[0] in ('V', 'Q', 'S')]
                    st.append(('c', v[0] if v else 0))
                elif op in LOADS:
                    x = st.pop()
                    if x[0] == 'a':
                        st.append(('v', x[1]))
                    else:
                        st.append(('v', '*(%s)' % x[1]))
                elif op in (0x2c, 0x32, 0x39):
                    pass
                elif op in (0x27, 0x02) and st and st[-1][0] == 'c':
                    c = st.pop()[1]
                    x = st.pop()
                    if x[0] == 'a':
                        st.append(('a', '%s.m_%x' % (x[1], c)))
                    elif x[0] == 'v':
                        st.append(('a', '%s->m_%x' % (x[1], c)))
                    else:
                        st.append(('v', '%s+%s' % (x[1], c)))
                elif op in BINARY:
                    b = st.pop()
                    a = st.pop()
                    st.append(('v', '(%s %s %s)' % (a[1], SRCOP.get(op, 'op%x' % op), b[1])))
                else:
                    st.append(('v', 'op%x' % op))
            except IndexError:
                return '?'
        return st[-1][1] if st else '?'


def tok_with_keys(buf, t, m):
    out, p = [], t.off
    for kind, off, v in t.prims:
        if kind == 'K' and v in m:
            out += [buf[p:off], IL.enc('K', m[v])]
            p = off + len(IL.enc('K', v))
    out.append(buf[p:t.end])
    return b''.join(out)


def rebuild_ex(fn, repl):
    """repl: {(lo, hi): bytes} token ranges replaced (hi exclusive; lo == hi = insertion before lo)"""
    out, p = [], 0
    toks = fn.toks
    for (lo, hi), nb in sorted(repl.items(), key=lambda kv: (kv[0][0], kv[0][1])):
        o = toks[lo].off if lo < len(toks) else len(fn.ex)
        e = toks[hi - 1].end if hi > lo else o
        if o < p:
            raise IL.FormatError('overlap')
        out += [fn.ex[p:o], nb]
        p = e
    out.append(fn.ex[p:])
    return b''.join(out)


def remap_ex(fn, m):
    return b''.join(tok_with_keys(fn.ex, t, m) if any(p[0] == 'K' and p[2] in m for p in t.prims)
                    else fn.ex[t.off:t.end] for t in fn.toks)


# ============================================================================================ edit kinds
class Edit:
    __slots__ = ('kind', 'params', 'human', 'legal', 'ex', 'sy', 'fresh', 'files')

    def __init__(self, kind, params, human, legal, ex=None, sy=None, fresh=0, files=None):
        self.kind, self.params, self.human, self.legal = kind, params, human, legal
        self.ex, self.sy, self.fresh, self.files = ex, sy, fresh, files


def ekey(e):
    return hashlib.sha1((e.ex or b'') + b'|' + (e.sy or b'')).hexdigest() if e.files is None else \
        'F' + e.kind + json.dumps(e.params, sort_keys=True)


class Ctx:
    """what an edit generator may use: the function, its unit, a fresh-key source, record templates"""

    def __init__(self, fn, fresh, templates, src_lines):
        self.fn, self.fresh, self.templates, self.src = fn, fresh, templates, src_lines

    def srcline(self, n):
        if 0 < n <= len(self.src):
            return self.src[n - 1].strip()[:80]
        return ''


def drop_rec(fn, key):
    r = fn.rec[key]
    return fn.sy[:r.off] + fn.sy[r.end:]


def merge_keys(fn, pairs):
    """pairs: [(keep A, drop B)] -> (ex, sy)"""
    m = {b: a for a, b in pairs}
    ex = remap_ex(fn, m)
    sy = fn.sy
    for b in sorted(m, key=lambda k: -fn.rec[k].off):
        r = fn.rec[b]
        sy = sy[:r.off] + sy[r.end:]
    return ex, sy


def loop_holds(fn, i, j):
    return any(a <= i <= b and a <= j <= b for a, b in fn.loops)


def first_is_def(fn, key):
    occ = fn.occ.get(key, [])
    if not occ:
        return False
    i = occ[0]
    s = fn.seg_of(i)
    if s is None:
        return False
    b = fn.body_start(*s)
    if b != i or fn.toks[s[1] - 1].op != ASSIGN:
        return False
    return whole_def(fn, i, s[1] - 1, key)


def whole_def(fn, i, a, key):
    """statement body i..a is `sym key; RHS; assign` storing the whole variable, RHS not reading key. The RHS may
    hold calls (operand shapes the arity table does not know): the target is recognised by its first two tokens."""
    if fn.toks[a].op != ASSIGN or a <= i + 1:
        return False
    nx = fn.toks[i + 1]
    if nx.op in LOADS or (nx.op == 0x33 and i + 2 < a and fn.toks[i + 2].op in (0x27, 0x02)):
        return False
    lo = fn.sub_start(a - 1)
    if lo is not None and lo != i + 1:
        return False
    return key not in [p[2] for k in range(i + 1, a) for p in fn.toks[k].keys()]


def e1_merge(ctx):
    fn = ctx.fn
    loc = [k for k in fn.occ if fn.plain_local(k)]
    out = []
    twins = {}
    for x in range(len(loc)):
        for y in range(len(loc)):
            a, b = loc[x], loc[y]
            if a == b:
                continue
            ra, rb = fn.rec[a], fn.rec[b]
            if (ra.f['type'], ra.f['size']) != (rb.f['type'], rb.f['size']):
                continue
            oa, ob = fn.occ[a], fn.occ[b]
            if not oa or not ob or max(oa) >= min(ob):
                continue            # every occurrence of a (kept) before every occurrence of b
            if not first_is_def(fn, b):
                continue
            if any(loop_holds(fn, i, j) for i in oa for j in ob):
                continue
            na, nb = ra.f['name'], rb.f['name']
            same = na == nb and na
            if same:
                twins.setdefault(na, []).append((a, b))
            ex, sy = merge_keys(fn, [(a, b)])
            out.append(Edit('merge', {'keep': a, 'drop': b, 'names': [na, nb]},
                            'local %s (key %d, line %d) and local %s (key %d, line %d) merged into one symbol%s' % (
                                na, a, fn.line(oa[0]), nb, b, fn.line(ob[0]),
                                ' (sibling-scope twins: one declaration at the enclosing scope)' if same else
                                ' (one variable reused for both values)'), 'legal', ex, sy))
    # compound: every same-name twin chain at once
    if len(twins) >= 2:
        pairs = []
        for nm, ps in twins.items():
            seen = set()
            chain = sorted(set(k for p in ps for k in p), key=lambda k: fn.occ[k][0])
            for k in chain[1:]:
                if k not in seen:
                    pairs.append((chain[0], k))
                    seen.add(k)
        ex, sy = merge_keys(fn, pairs)
        out.append(Edit('merge*', {'pairs': pairs}, 'every same-name sibling twin merged (%s): one declaration each '
                        'at the enclosing scope' % ', '.join(sorted(twins)), 'legal', ex, sy))
    return out


def new_record(ctx, like_key, level, type_bytes=None, name=None):
    """bytes of a new kind-1 local record: a copy of a template with a fresh key"""
    fn = ctx.fn
    key = ctx.fresh[0]
    ctx.fresh[0] += 1
    if like_key is not None:
        r, data = fn.rec[like_key], fn.sy
    else:
        r, data = ctx.templates[type_bytes]
    b = M.rec_with(r, data, {KEY_I: IL.enc('K', key), NAME_I: IL.enc('Z', name or 'ilb%d' % key),
                             LEVEL_I: bytes([level])})
    return key, b


def insert_rec(fn, b, level):
    """after the last kind-1/2 record of the same level, else before the end record"""
    pos = None
    for r in fn.syms:
        if r.kind in (1, 2) and r.f['level'] == level:
            pos = r.end
    if pos is None:
        pos = fn.syms[-1].off
    return fn.sy[:pos] + b + fn.sy[pos:]


def e2_split(ctx):
    fn = ctx.fn
    out = []
    for key in list(fn.occ):
        if not fn.plain_local(key):
            continue
        occ = fn.occ[key]
        for p in occ[1:]:
            s = fn.seg_of(p)
            if s is None or fn.body_start(*s) != p or fn.toks[s[1] - 1].op != ASSIGN:
                continue
            if not whole_def(fn, p, s[1] - 1, key):
                continue
            before = [i for i in occ if i < p]
            after = [i for i in occ if i >= p]
            if any(lo <= p <= hi and any(lo <= i <= hi for i in before) for lo, hi in fn.loops):
                continue
            # D dominates the later uses: its block stays open up to the last later use, no jump from before D
            # to a label after D
            d0 = fn.depth[p]
            if any(fn.depth[k] < d0 for k in range(p, max(after) + 1)):
                continue
            bad = False
            for k in range(0, p):
                t = fn.toks[k]
                if t.op in JUMPS and t.keys():
                    tgt = fn.label_at.get(t.keys()[0][2])
                    if tgt is not None and tgt > p:
                        bad = True
                        break
            if bad:
                continue
            level = fn.rec[key].f['level']
            nk, rb = new_record(ctx, key, level, name='%s_%d' % (fn.rec[key].f['name'] or 'v', p))
            ex = remap_ex_range(fn, {key: nk}, p)
            sy = insert_rec(fn, rb, level)
            out.append(Edit('split', {'key': key, 'at_line': fn.line(p), 'new': nk},
                            'local %s split at line %d (`%s`): the uses from there on are a second variable '
                            '(block-local redeclaration)' % (fn.rec[key].f['name'], fn.line(p),
                                                              ctx.srcline(fn.line(p))), 'legal', ex, sy))
    return out


def remap_ex_range(fn, m, start):
    return b''.join(tok_with_keys(fn.ex, t, m) if i >= start and any(p[0] == 'K' and p[2] in m for p in t.prims)
                    else fn.ex[t.off:t.end] for i, t in enumerate(fn.toks))


def stmt_prefix_pure(fn, b, lo):
    """tokens of the statement body before the subtree [lo..] contain no call / store"""
    for k in range(b, lo):
        op = fn.toks[k].op
        if op in CALLOPS or op == ASSIGN or op in OPASSIGN or op in JUMPS or op == LABEL:
            return False
        if op not in PURE and op not in (0x3e, 0x99, 0x4c):
            return False
    return True


def after_label(fn, s0):
    return s0 > 0 and fn.toks[s0 - 1].op == LABEL


def e3_name(ctx):
    fn = ctx.fn
    out = []
    ln_tok = None
    for t in fn.toks:
        if t.op == PRAGMA and t.sub == 1:
            ln_tok = t
            break
    for s0, s1 in fn.segments():
        b = fn.body_start(s0, s1)
        if b >= s1 or fn.toks[s0].op != PRAGMA:
            continue
        for r in range(b, s1):
            t = fn.toks[r]
            tb = [p[2] for p in t.prims if p[0] == 'B']
            if t.op != 0x30 or len(tb) < 2 or tb[0] != 134 or (tb[1] & 0xf0) != 0x40 or (tb[1] & 0xf) not in (1, 2, 3, 5):
                continue
            lo = fn.sub_start(r)
            if lo is None or lo < b or not fn.pure(lo, r + 1):
                continue
            if any(fn.toks[k].op == 0x28 and fn.toks[k].keys() and fn.toks[k].keys()[0][2] == 0
                   for k in range(lo, r + 1)):
                continue        # symaddr k0: an index / array access form, not a named value
            n = r + 1 - lo
            ks = [p[2] for k in range(lo, r + 1) for p in fn.toks[k].keys()]
            if n <= 2 and all(k in fn.rec for k in ks):
                continue        # a read of a local: naming a copy of a local is not a source form
            # the whole RHS of a plain assignment to a local: `T a = x; L = a;` is not useful
            if fn.toks[s1 - 1].op == ASSIGN and r + 2 == s1 - 1 + 0 and fn.toks[b].op == SYM and lo == b + 1:
                continue
            legal = 'legal' if stmt_prefix_pure(fn, b, lo) else 'nh'
            if legal == 'legal' and after_label(fn, s0):
                legal = 'nh'
            tbytes = fn.ex[t.off + 1:t.end]
            if tbytes not in ctx.templates and not any(
                    rr.kind == 1 and rr.f['class'] == 1 and rr.f['type'] == 0x600 | (tb[1] & 0xf) and rr.f['size'] == 4
                    for rr in fn.syms):
                continue
            like = next((k for k, rr in fn.rec.items() if rr.kind == 1 and rr.f['class'] == 1 and
                         rr.f['type'] == 0x600 | (tb[1] & 0xf) and rr.f['size'] == 4), None)
            if like is None and tbytes not in ctx.templates:
                continue
            level = max(fn.depth[b] - 1, 1)
            nk, rb = new_record(ctx, like, level, tbytes)
            sym = bytes([SYM]) + IL.enc('K', nk)
            lt = fn.ex[fn.toks[s0].off:fn.toks[s0].end] if fn.toks[s0].sub == 1 else fn.ex[ln_tok.off:ln_tok.end]
            ins = sym + fn.ex[fn.toks[lo].off:t.end] + bytes([0x32]) + tbytes + bytes([ASSIGN]) + lt + lt
            ex = rebuild_ex(fn, {(b, b): ins, (lo, r + 1): sym + bytes([0x30]) + tbytes})
            sy = insert_rec(fn, rb, level)
            txt = fn.expr_text(lo, r + 1)
            out.append(Edit('name', {'line': fn.line(b), 'expr': txt, 'tok': [lo, r]},
                            'value %s named in a new local before the statement at line %d (`%s`): '
                            '`T tmp = %s;` then tmp used' % (txt, fn.line(b), ctx.srcline(fn.line(b)), txt),
                            legal, ex, sy))
    return out


def region_check(fn, d_end, use, ekeys):
    """-> 'legal' / 'nh' for re-evaluating a pure expression reading ekeys at `use` instead of at d_end"""
    rng = set(range(d_end, use))
    for lo, hi in fn.loops:
        if lo <= use <= hi and not lo <= d_end <= hi:
            rng |= set(range(lo, hi + 1))
    cls = 'legal'
    for k in sorted(rng):
        t = fn.toks[k]
        op = t.op
        if op in CALLOPS or op in OPASSIGN:
            return 'nh'
        if op in (LABEL,) or op in JUMPS:
            cls = 'nh'
        if op == ASSIGN:
            s = fn.seg_of(k)
            b = fn.body_start(*s) if s else k
            tk = fn.toks[b].keys()
            ok = (fn.toks[b].op == SYM and tk and fn.plain_local(tk[0][2]) and tk[0][2] not in ekeys
                  and fn.sub_start(k - 1) == b + 1)
            if not ok:
                return 'nh'
        if op not in PURE and op not in (ASSIGN, PRAGMA, LABEL, BOPEN, BCLOSE, 0x3e, 0x99, 0x4c) and op not in JUMPS:
            cls = 'nh'
    return cls


def e7_dup(ctx):
    fn = ctx.fn
    out = []
    for key in list(fn.occ):
        if not fn.plain_local(key):
            continue
        d = fn.simple_def(key)
        if d is None:
            continue
        s0, sb, elo, ehi, a = d
        if not fn.pure(elo, ehi):
            continue
        ekeys = set(p[2] for k in range(elo, ehi) for p in fn.toks[k].keys())
        tconv = fn.ex[fn.toks[ehi].off + 1:fn.toks[ehi].end]
        etext = fn.expr_text(elo, ehi)
        ebytes = fn.ex[fn.toks[elo].off:fn.toks[ehi - 1].end]
        reads = [i for i in fn.occ[key] if i != sb and fn.is_read(i)]
        if ehi - elo == 1 and fn.toks[elo].op == 0x33:
            continue        # a constant: not a duplicate read
        for i in reads:
            lt = fn.ex[fn.toks[i + 1].off + 1:fn.toks[i + 1].end]
            if lt != tconv:
                continue
            cls = region_check(fn, a + 1, i, ekeys)
            ex = rebuild_ex(fn, {(i, i + 2): ebytes})
            rest = [j for j in reads if j != i]
            sy = fn.sy
            note = ''
            if not rest:
                note = ' (%s is then never read)' % fn.rec[key].f['name']
            out.append(Edit('dupread', {'local': fn.rec[key].f['name'], 'line': fn.line(i), 'expr': etext},
                            'at line %d (`%s`) read %s again instead of through local %s%s' % (
                                fn.line(i), ctx.srcline(fn.line(i)), etext, fn.rec[key].f['name'], note),
                            cls, ex, sy))
        # reverse: a later byte-equal subtree -> read of the local
        n = ehi - elo
        for k in range(a + 1, len(fn.toks) - n + 1):
            if fn.toks[k + n - 1].end - fn.toks[k].off != len(ebytes):
                continue
            if fn.ex[fn.toks[k].off:fn.toks[k + n - 1].end] != ebytes or fn.sub_start(k + n - 1) != k:
                continue
            if fn.toks[k + n].op == 0x32 and fn.toks[k + n + 1].op == ASSIGN:
                pass
            cls = region_check(fn, a + 1, k, ekeys)
            ex = rebuild_ex(fn, {(k, k + n): bytes([SYM]) + IL.enc('K', key) + bytes([0x30]) + tconv})
            out.append(Edit('reuse', {'local': fn.rec[key].f['name'], 'line': fn.line(k), 'expr': etext},
                            'at line %d (`%s`) %s read through the existing local %s instead of again' % (
                                fn.line(k), ctx.srcline(fn.line(k)), etext, fn.rec[key].f['name']), cls, ex, fn.sy))
    return out


def e4_unname(ctx):
    fn = ctx.fn
    out = []
    segs = fn.segments()
    for key in list(fn.occ):
        if not fn.plain_local(key):
            continue
        d = fn.simple_def(key)
        if d is None:
            continue
        s0, sb, elo, ehi, a = d
        reads = [i for i in fn.occ[key] if i != sb]
        if len(reads) != 1 or not fn.pure(elo, ehi):
            continue
        i = reads[0]
        tconv = fn.ex[fn.toks[ehi].off + 1:fn.toks[ehi].end]
        if fn.ex[fn.toks[i + 1].off + 1:fn.toks[i + 1].end] != tconv:
            continue
        # the read is in the next statement (line marks between are fine)
        k = a + 1
        while k < len(fn.toks) and fn.toks[k].op == PRAGMA:
            k += 1
        s = fn.seg_of(i)
        if s is None or fn.body_start(*s) != k:
            continue
        cls = 'legal' if stmt_prefix_pure(fn, k, i) else 'nh'
        ekeys = set(p[2] for kk in range(elo, ehi) for p in fn.toks[kk].keys())
        if cls == 'legal':
            cls = region_check(fn, a + 1, i, ekeys)
        ebytes = fn.ex[fn.toks[elo].off:fn.toks[ehi - 1].end]
        ex = rebuild_ex(fn, {(sb, a + 1): b'', (i, i + 2): ebytes})
        sy = drop_rec(fn, key)
        out.append(Edit('unname', {'local': fn.rec[key].f['name'], 'line': fn.line(sb)},
                        'local %s (line %d, `%s`) removed: its value %s written inline at its one use (line %d)' % (
                            fn.rec[key].f['name'], fn.line(sb), ctx.srcline(fn.line(sb)), fn.expr_text(elo, ehi),
                            fn.line(i)), cls, ex, sy))
    return out


def e5_move(ctx, dist=6, cross=1):
    fn = ctx.fn
    vi = SW.VarInfo(fn.unit, fn.syms)
    out = []
    for e in SW.enumerate_moves(fn.toks, fn.ex, fn.labels, vi, dist, cross):
        if e['cls'] == 'illegal':
            continue
        out.append(Edit(e['kind'], {'from': e['from'], 'to': e['to'], 'dir': e['dir'], 'n': e['n']},
                        'statement at line %d (`%s`) moved %s past %d statement(s) to %s line %d' % (
                            e['from'], ctx.srcline(e['from']), e['dir'], e['n'],
                            'after' if e['dir'] == 'down' else 'before', e['to']),
                        'legal' if e['cls'] == 'legal' else 'nh', e['new'], fn.sy))
    return out


def e6_swap(ctx):
    fn = ctx.fn
    out = []
    eds, _ = RS.edits(fn.toks, fn.ex)
    for kind, site, desc, new in eds:
        m = re.match(r'token (\d+)', desc)
        ln = fn.line(int(m.group(1))) if m else 0
        if kind in ('commute', 'reassoc') and m and fn.toks[int(m.group(1))].op in (0x09, 0x0a):
            continue        # 0x09 / 0x0a are << / >> (deep2-il probe pr11a), not and / xor: not commutative
        if kind == 'ptrint':
            out.append(Edit('ptrint', {'site': site, 'desc': desc}, 'line %d (`%s`): %s (an int <-> pointer cast of '
                            'that value)' % (ln, ctx.srcline(ln), desc), 'U', new, fn.sy))
        else:
            out.append(Edit(kind, {'site': site, 'desc': desc}, 'line %d (`%s`): %s' % (ln, ctx.srcline(ln), desc),
                            'legal' if kind == 'commute' else 'nh', new, fn.sy))
    for kind, site, desc, files in RS.cmp_edits(fn.toks, fn.ex):
        m = re.match(r'token (\d+)', desc)
        ln = fn.line(int(m.group(1))) if m else 0
        out.append(Edit('cmpswap', {'site': site}, 'line %d (`%s`): compare operands exchanged (a < b -> b > a)' % (
            ln, ctx.srcline(ln)), 'nh', files['ex'], fn.sy))
    return out


def e8_log(fn):
    """indexed load in a loop: sym base load, index load, const, mul, add/arg, load"""
    hits = []
    for i, t in enumerate(fn.toks):
        if t.op == 0x04 and i + 1 < len(fn.toks) and i >= 3 and fn.toks[i + 1].op in (0x02, 0x27, 0x28) and \
                fn.toks[i - 1].op == 0x33 and fn.toks[i - 2].op == 0x30 and fn.toks[i - 3].op == SYM and \
                fn.toks[i - 3].keys() and fn.toks[i - 3].keys()[0][2] in fn.rec and \
                any(lo <= i <= hi for lo, hi in fn.loops):
            hits.append(fn.line(i))
    return sorted(set(hits))


# ============================================================================================ deep2-il kinds E11-E15
# Shapes measured on captures of minimal source pairs (deep2-il, probe functions appended to a copy of
# hulltriangle.cpp, and the landed pre/post pairs of 0x50bea0 0x485160 0x4e9b20 0x4d3a60); notes/workers/deep2-il.md.
import ildiff as ID  # noqa: E402  (read-only: its operand-count table)

CJ = {0x38, 0x39}                    # 0x38 jump when the condition is FALSE, 0x39 jump when TRUE (probe pr15c)
CMPINV = {0x1f: 0x20, 0x20: 0x1f, 0x21: 0x24, 0x24: 0x21, 0x22: 0x23, 0x23: 0x22}   # != == / > <= / >= <
# binary operator -> op-assign (front-end numbering: + - * / % & | ^ << >> = 02 03 04 05 06 0b 0c 0d 09 0a)
BIN2OPA = {0x02: 0x0f, 0x03: 0x10, 0x04: 0x11, 0x05: 0x12, 0x06: 0x13, 0x0b: 0x17, 0x0c: 0x19, 0x0d: 0x18,
           0x09: 0x15, 0x0a: 0x16}
OPA2BIN = {v: k for k, v in BIN2OPA.items()}
SIDE = {0x4c, ASSIGN, 0x35, 0x36, 0x41} | OPASSIGN | CJ | {0x3a}
ENDST = {ASSIGN, 0x41}


def stmt_starts(fn, b, e):
    """forward stack over the tokens b..e-1 of one statement body -> {token index: start of its subtree} or None.
    Calls: callee, [object 0x99 / 0x9a], 0x3e open, arguments chained by 0x55, 0x4c close."""
    st = []
    out = {}
    for i in range(b, e):
        op = fn.toks[i].op
        if op == PRAGMA:
            continue
        if op in (ASSIGN, 0x41) or op in CJ:
            if not st:
                return None
            s = st.pop()[0]
        elif op == 0x3e:
            s = st.pop()[0] if st and st[-1][1] in (0x99, 0x9a) else i
        elif op == 0x4c:
            if len(st) < 2 or st[-1][1] not in (0x3e, 0x55):
                return None
            st.pop()
            s = st.pop()[0]
        else:
            n = ID.ARITY.get(op)
            if op == 0x28 and fn.toks[i].keys() and fn.toks[i].keys()[0][2] == 0:
                n = 2           # `symaddr k0` = the index add of `v[j]` (base, scaled index), not a leaf (deep3-d)
            if n is None or len(st) < n:
                return None
            s = i
            for _ in range(n):
                s = min(s, st.pop()[0])
        st.append((s, op))
        out[i] = s
    return out


def stmts_in(fn, lo, hi):
    """[(start, end excl)] of expression statements between lo and hi: runs of non-structure tokens ending at an
    assign / return-value token (pragmas inside are kept)"""
    out, cur = [], None
    for i in range(lo, hi):
        op = fn.toks[i].op
        if op in (LABEL, BOPEN, BCLOSE, 0x3a) or op in CJ:
            cur = None
            continue
        if op == PRAGMA:
            continue
        if cur is None:
            cur = i
        if op in ENDST:
            out.append((cur, i + 1))
            cur = None
    return out


def nopragma(fn, lo, hi):
    return b''.join(fn.ex[fn.toks[k].off:fn.toks[k].end] for k in range(lo, hi) if fn.toks[k].op != PRAGMA)


class Struct:
    """block / if-statement structure of a function body"""

    def __init__(self, fn):
        self.fn = fn
        toks = fn.toks
        self.match, self.parent, st = {}, {}, []
        self.opens = []
        for i, t in enumerate(toks):
            if t.op == BOPEN:
                self.parent[i] = st[-1] if st else None
                st.append(i)
                self.opens.append(i)
            elif t.op == BCLOSE:
                if not st:
                    raise IL.FormatError('block close without open')
                o = st.pop()
                self.match[o] = i
        self.ret = next((r.f['key'] for r in fn.syms if r.kind == 3 and r.f.get('b1') == 31), None)
        self.ret_at = fn.label_at.get(self.ret)
        self.jumps_to = {}
        for i, t in enumerate(toks):
            if (t.op in CJ or t.op == 0x3a) and t.keys():
                self.jumps_to.setdefault(t.keys()[0][2], []).append(i)
        self._ifs = None

    def nxt(self, i):
        """next index >= i that is not a pragma"""
        n = len(self.fn.toks)
        while i < n and self.fn.toks[i].op == PRAGMA:
            i += 1
        return i

    def prv(self, i):
        while i >= 0 and self.fn.toks[i].op == PRAGMA:
            i -= 1
        return i

    def children(self, o):
        c = self.match[o]
        return [k for k in self.opens if o < k < c and self.parent[k] == o]

    def ifs(self):
        """[dict] if statements: wrapper block o, close c, cond region (o+1 .. a), arm a (+ else arm b)"""
        if self._ifs is not None:
            return self._ifs
        fn, toks, out = self.fn, self.fn.toks, []
        for o in self.opens:
            c = self.match[o]
            ch = self.children(o)
            if not ch:
                continue
            a = ch[0]
            cj = [k for k in range(o + 1, a) if toks[k].op in CJ]
            if not cj or any(toks[k].op in (ASSIGN, 0x3a, 0x41) or toks[k].op in OPASSIGN for k in range(o + 1, a)):
                continue
            ac = self.match[a]
            k = self.nxt(ac + 1)
            d = {'o': o, 'c': c, 'a': a, 'ac': ac, 'cj': cj, 'b': None}
            if toks[k].op == LABEL:
                if self.nxt(k + 1) != c:
                    continue
                d['lskip'] = k
            elif toks[k].op == 0x3a and toks[k].keys():
                k2 = self.nxt(k + 1)
                if toks[k2].op != LABEL:
                    continue
                k3 = self.nxt(k2 + 1)
                if toks[k3].op != BOPEN or k3 not in ch:
                    continue
                bc = self.match[k3]
                k4 = self.nxt(bc + 1)
                if toks[k4].op != LABEL or toks[k4].keys()[0][2] != toks[k].keys()[0][2] or self.nxt(k4 + 1) != c:
                    continue
                d.update({'jend': k, 'lskip': k2, 'b': k3, 'bc': bc, 'lend': k4})
            else:
                continue
            lk = toks[d['lskip']].keys()[0][2]
            if toks[cj[-1]].keys()[0][2] != lk:
                continue
            out.append(d)
        self._ifs = out
        return out

    def arm_returns(self, a):
        """the last real token of the arm block is `jump RET` -> its index, else None"""
        k = self.match[a] - 1
        while k > a and self.fn.toks[k].op in (PRAGMA, BCLOSE):
            k -= 1
        t = self.fn.toks[k]
        if t.op == 0x3a and t.keys() and t.keys()[0][2] == self.ret:
            return k
        return None

    def fallthrough(self, i, plain=True):
        """the code executed from token i on until the return: -> ([(lo, hi)], index of the final `jump RET` or of
        the RET label) or None. plain: straight-line statements only; else nested blocks, loops and forward jumps
        inside the region are allowed as opaque chunks (lo, hi) whose first token is not a statement start"""
        toks = self.fn.toks
        k = i
        out = []
        while k < len(toks):
            t = toks[k]
            if t.op == 0x3a or t.op in CJ:
                key = t.keys()[0][2] if t.keys() else None
                if t.op == 0x3a and key == self.ret:
                    return out, k
                tl = self.fn.label_at.get(key)
                if plain or tl is None or tl < i:
                    return None
                out.append((k, k + 1))
                k += 1
                continue
            if t.op == LABEL:
                if t.keys() and t.keys()[0][2] == self.ret:
                    return out, k
                k += 1
                continue
            if t.op in (PRAGMA, BCLOSE):
                k += 1
                continue
            if t.op == BOPEN:
                if plain:
                    return None
                out.append((k, self.match[k] + 1))
                k = self.match[k] + 1
                continue
            s = stmts_in(self.fn, k, min(len(toks), k + 3000))
            if s and s[0][0] == k and not any(toks[q].op in CJ or toks[q].op in (0x3a, LABEL, BOPEN, BCLOSE)
                                              for q in range(s[0][0], s[0][1])):
                out.append(s[0])
                k = s[0][1]
                continue
            if plain:
                return None
            q = k
            while q < len(toks) and toks[q].op not in CJ and toks[q].op not in (0x3a, LABEL, BOPEN, BCLOSE):
                q += 1
            out.append((k, q))
            k = q
        return None

    def is_stmt(self, s):
        return self.fn.toks[s[1] - 1].op in ENDST and not any(
            self.fn.toks[q].op in CJ or self.fn.toks[q].op in (0x3a, LABEL, BOPEN, BCLOSE) for q in range(*s))


def cond_float(fn, lo, hi):
    """a float / double value in the condition tokens (type bytes 134 69/70, float constants 166 170): the
    inverted compare differs from the original under NaN -> such inversions are nh"""
    for k in range(lo, hi):
        bs = [p[2] for p in fn.toks[k].prims if p[0] == 'B']
        if any(bs[q] == 134 and bs[q + 1] in (69, 70) for q in range(len(bs) - 1)) or 170 in bs:
            return True
    return False


def cond_inverted(fn, cj):
    """bytes of the condition's last two tokens inverted: a compare before the jump gets its inverse compare,
    else the jump flips (0x38 <-> 0x39). -> {token index: new bytes}"""
    t = fn.toks[cj]
    p = fn.toks[cj - 1]
    if p.op in CMPINV:
        return {cj - 1: bytes([CMPINV[p.op]]) + fn.ex[p.off + 1:p.end]}
    return {cj: bytes([0x39 if t.op == 0x38 else 0x38]) + fn.ex[t.off + 1:t.end]}


class Builder:
    """a new token stream as items: ('t', i) original token, ('x', bytes) new non-block token(s), ('o', origin open
    index or None), ('c',). build() recomputes every block-close value and the scope records from the new nesting
    (c2 reads the scope records in step with the block opens: measured, a missing record = c2 rc 2)."""

    def __init__(self, fn, ctx):
        self.fn, self.ctx, self.items, self.labels = fn, ctx, [], []

    def tok(self, i, repl=None):
        op = self.fn.toks[i].op
        if op == BOPEN:
            self.items.append(('o', i))
        elif op == BCLOSE:
            self.items.append(('c',))
        elif repl and i in repl:
            self.items.append(('x', repl[i]))
        else:
            self.items.append(('t', i))

    def rng(self, lo, hi, repl=None, skip=()):
        for i in range(lo, hi):
            if i not in skip:
                self.tok(i, repl)

    def x(self, b):
        self.items.append(('x', b))

    def open(self, origin=None):
        self.items.append(('o', origin))

    def close(self):
        self.items.append(('c',))

    def new_label(self, like_b1=30):
        fn = self.fn
        key = self.ctx.fresh[0]
        self.ctx.fresh[0] += 1
        r = next((r for r in fn.syms if r.kind == 3 and r.f.get('b1') == like_b1), None) or \
            next(r for r in fn.syms if r.kind == 3)
        repl = {KEY_I: IL.enc('K', key), 3: bytes([like_b1])}
        if like_b1 == 0 and r.f.get('b1') != 0:
            repl[NAME_I] = IL.enc('Z', 'ilb%d' % key)      # a user (goto) label carries its name (probe prSg)
        self.labels.append(M.rec_with(r, fn.sy, repl))
        return key

    def build(self, drop_labels=()):
        fn = self.fn
        ex, lv, opens, stack, where = [], -1, [], [], {}
        for it in self.items:
            if it[0] == 't':
                t = fn.toks[it[1]]
                ex.append(fn.ex[t.off:t.end])
                where.setdefault(it[1], stack[-1] if stack else None)
            elif it[0] == 'x':
                ex.append(it[1])
            elif it[0] == 'o':
                lv += 1
                ex.append(bytes([BOPEN]))
                stack.append(len(opens))
                opens.append((it[1], lv))
            else:
                if not stack:
                    raise IL.FormatError('unbalanced blocks')
                ex.append(bytes([BCLOSE]) + IL.enc('V', lv))
                lv -= 1
                stack.pop()
        if lv != -1:
            raise IL.FormatError('unbalanced blocks')
        # sy: head (records before the first scope >= 3), groups per original block, end record
        recs = fn.syms
        st = Struct(fn)
        orig_opens = [o for o in st.opens if fn.depth[o] - 1 >= 3]
        groups, head, cur, gi = {}, [], None, 0
        for r in recs:
            if r.kind == 6:
                continue
            if r.kind == 13 and r.f.get('scope', 0) >= 3:
                cur = orig_opens[gi] if gi < len(orig_opens) else None
                gi += 1
                groups.setdefault(cur, [])
                continue
            if r.kind == 3 and r.f.get('key') in drop_labels:
                continue
            raw = fn.sy[r.off:r.end]
            (groups[cur] if cur is not None else head).append(raw)
        if gi != len(orig_opens):
            raise IL.FormatError('scope records %d vs block opens %d' % (gi, len(orig_opens)))
        # each original block's group goes with the new block holding the block itself, else (block dissolved)
        # with the new block that holds the first token directly inside it
        entry_of = {o: n for n, (o, v) in enumerate(opens) if o is not None}
        inner = {}
        stk = []
        for i, t in enumerate(fn.toks):
            if t.op == BOPEN:
                stk.append(i)
            elif t.op == BCLOSE:
                stk.pop()
            elif stk and stk[-1] not in inner and i in where:
                inner[stk[-1]] = i
        attach = {}
        for o in orig_opens:
            if not groups.get(o):
                continue
            n = entry_of.get(o)
            if n is None or opens[n][1] < 3:
                i = inner.get(o)
                n = where.get(i) if i is not None else None
                while n is not None and opens[n][1] < 3:
                    n = None
            attach.setdefault(n, []).extend(groups[o])
        sy = list(self.labels) + head + attach.get(None, [])
        for n, (o, v) in enumerate(opens):
            if v < 3:
                continue
            sy.append(bytes([13, v]))
            sy += attach.get(n, [])
        sy.append(fn.sy[recs[-1].off:recs[-1].end])
        return b''.join(ex), b''.join(sy)


# ---------------------------------------------------------------- E11 op-assign form
def e11_opassign(ctx):
    """`L = L op R` <-> `L op= R` (opassign / opjoin) and `L = A op R` <-> `L = A; L op= R` (opsplit / opmerge);
    shapes from the probe pairs pr11a/b (int, 10 operators), pr11c/d (float), pr11e/f (unsigned)"""
    fn = ctx.fn
    out = []
    splits = []
    segs = stmts_in(fn, 0, len(fn.toks))
    for si, (b, e) in enumerate(segs):
        a = e - 1
        if fn.toks[a].op != ASSIGN or fn.toks[b].op != SYM or not fn.toks[b].keys():
            continue
        L = fn.toks[b].keys()[0][2]
        ss = stmt_starts(fn, b, e)
        if ss is None:
            continue
        lb = fn.ex[fn.toks[b].off:fn.toks[b].end]
        ln = fn.line(b)
        nm = fn.name(L)
        p = fn.toks[a - 1]
        reads_L = lambda lo, hi: any(fn.toks[k].keys() and fn.toks[k].keys()[0][2] == L for k in range(lo, hi))  # noqa
        # plain store `sym L; RHS; op_32 T; assign` with RHS = X Y op
        if p.op == 0x32 and fn.toks[a - 2].op in BIN2OPA and ss.get(a - 2) == b + 1:
            tb = fn.ex[p.off + 1:p.end]
            opi = a - 2
            ys = ss.get(opi - 1)
            if ys is None:
                continue
            xs = b + 1
            if ss.get(ys - 1) != xs:
                continue
            opa = bytes([BIN2OPA[fn.toks[opi].op]]) + tb
            ybytes = nopragma(fn, ys, opi)
            pure_y = all(fn.toks[k].op in PURE or fn.toks[k].op == PRAGMA for k in range(ys, opi))
            # X == `sym L; load T` -> L op= Y
            if ys - xs == 2 and fn.toks[xs].op == SYM and fn.toks[xs].keys() and fn.toks[xs].keys()[0][2] == L and \
                    fn.toks[xs + 1].op == 0x30:
                ex = rebuild_ex(fn, {(b, e): lb + ybytes + opa + bytes([ASSIGN])})
                out.append(Edit('opassign', {'line': ln, 'var': nm, 'op': fn.toks[opi].op},
                                'line %d (`%s`): `%s = %s op Y` written `%s op= Y`' % (ln, ctx.srcline(ln), nm, nm, nm),
                                'legal' if pure_y else 'nh', ex, fn.sy))
            elif pure_y and not reads_L(ys, opi) and fn.plain_var(L):
                # L = X op Y -> L = X; L op= Y
                xb = nopragma(fn, xs, ys)
                nb_ = lb + xb + bytes([0x32]) + tb + bytes([ASSIGN]) + line_tok(fn, b) + lb + ybytes + opa +                     bytes([ASSIGN])
                splits.append((b, e, nb_, L, xb, ln, nm))
                ex = rebuild_ex(fn, {(b, e): nb_})
                out.append(Edit('opsplit', {'line': ln, 'var': nm, 'op': fn.toks[opi].op},
                                'line %d (`%s`): `%s = X op Y` written `%s = X; %s op= Y;`' % (
                                    ln, ctx.srcline(ln), nm, nm, nm), 'legal', ex, fn.sy))
        # op-assign `sym L; Y; opa T; assign`
        elif p.op in OPA2BIN and ss.get(a - 2) is not None:
            ys = ss[a - 2]
            if ys != b + 1:
                continue
            tb = fn.ex[p.off + 1:p.end]
            ybytes = nopragma(fn, ys, a - 1)
            binb = bytes([OPA2BIN[p.op]])
            lt = tb
            ex = rebuild_ex(fn, {(b, e): lb + lb + bytes([0x30]) + lt + ybytes + binb + bytes([0x32]) + tb +
                                 bytes([ASSIGN])})
            out.append(Edit('opjoin', {'line': ln, 'var': nm, 'op': p.op},
                            'line %d (`%s`): `%s op= Y` written `%s = %s op Y`' % (ln, ctx.srcline(ln), nm, nm, nm),
                            'legal', ex, fn.sy))
            # previous statement `sym L; X; op_32 T; assign` (X not reading L, Y pure not reading L) -> merged
            if si > 0 and fn.plain_local(L):
                pb, pe = segs[si - 1]
                if fn.toks[pb].op == SYM and fn.toks[pb].keys() and fn.toks[pb].keys()[0][2] == L and \
                        fn.toks[pe - 1].op == ASSIGN and fn.toks[pe - 2].op == 0x32 and \
                        fn.ex[fn.toks[pe - 2].off + 1:fn.toks[pe - 2].end] == tb and \
                        all(fn.toks[k].op not in (LABEL, BOPEN, BCLOSE, 0x3a) and fn.toks[k].op not in CJ
                            for k in range(pe, b)):
                    ps = stmt_starts(fn, pb, pe)
                    if ps and ps.get(pe - 3) == pb + 1 and not reads_L(pb + 1, pe - 2) and not reads_L(ys, a - 1) and \
                            all(fn.toks[k].op in PURE or fn.toks[k].op == PRAGMA for k in range(ys, a - 1)):
                        xb = nopragma(fn, pb + 1, pe - 2)
                        ex = rebuild_ex(fn, {(pb, pe): b'', (b, e): lb + xb + ybytes + binb + bytes([0x32]) + tb +
                                             bytes([ASSIGN])})
                        out.append(Edit('opmerge', {'line': ln, 'var': nm, 'op': p.op},
                                        'line %d (`%s`): `%s = X; %s op= Y;` written `%s = X op Y`' % (
                                            ln, ctx.srcline(ln), nm, nm, nm), 'legal', ex, fn.sy))
    # opsplit*: a chain of splits at once - a later split whose X is a read of an earlier split's local (spline
    # 0x4d1390: t2 = p_t * p_t; t3 = t2 * p_t -> both; each one alone leaves the code unchanged)
    for x in range(len(splits)):
        chain = [splits[x]]
        for y in range(x + 1, len(splits)):
            head = bytes([SYM]) + IL.enc('K', chain[-1][3]) + bytes([0x30])
            xb = splits[y][4]
            if xb.startswith(head) and len(xb) - len(head) in (1, 2):      # `sym Lprev; load T` exactly
                chain.append(splits[y])
        if len(chain) > 1:
            ex = rebuild_ex(fn, {(c0[0], c0[1]): c0[2] for c0 in chain})
            out.append(Edit('opsplit*', {'line': chain[0][5], 'vars': [c0[6] for c0 in chain]},
                            'lines %s: %s each written as a copy then op= (`%s = X; %s op= Y;`)' % (
                                ', '.join(str(c0[5]) for c0 in chain), ', '.join(c0[6] for c0 in chain),
                                chain[0][6], chain[0][6]), 'legal', ex, fn.sy))
    return out


def line_tok(fn, i):
    """bytes of the line mark in force at token i (one line pragma), or b''"""
    for k in range(i, -1, -1):
        t = fn.toks[k]
        if t.op == PRAGMA and t.sub == 1:
            return fn.ex[t.off:t.end]
    return b''


# ---------------------------------------------------------------- E12 pointer walk vs index
def e12_ptrwalk(ctx):
    """for loop `j = 0; ...; j++` with `v[j]` reads (sym v; load P; sym j; load; const S; mul; symaddr k0) ->
    `*v` and `j++, v++` in the increment (hulltriangle 0x50bea0 pre/post pair: the increment becomes
    `sym j; const 1; op_35 I; sym v; const S; op_35 P; op_44; assign`)"""
    fn = ctx.fn
    toks = fn.toks
    out = []
    for i, t in enumerate(toks):
        # for loop: jump Lc; label Lk; INCR; label Lc; ... jump Lk (back); label Lx
        if t.op != 0x3a or not t.keys():
            continue
        lk = fn.label_at.get(t.keys()[0][2])
        if lk is None or lk >= i or lk == 0 or toks[lk - 1].op != 0x3a:
            continue
        lc_key = toks[lk - 1].keys()[0][2] if toks[lk - 1].keys() else None
        lc = fn.label_at.get(lc_key)
        if lc is None or lc <= lk:
            continue
        inc = [s for s in stmts_in(fn, lk + 1, lc)]
        if len(inc) != 1:
            continue
        ib, ie = inc[0]
        # index variables incremented by 1: `sym j; const 1; op_35 T`
        js = {}
        for k in range(ib, ie - 2):
            if toks[k].op == SYM and toks[k + 1].op == 0x33 and toks[k + 2].op == 0x35 and toks[k].keys():
                v = [p[2] for p in toks[k + 1].prims if p[0] in ('V', 'Q', 'S')]
                if v and v[0] == 1 and fn.plain_local(toks[k].keys()[0][2]):
                    js[toks[k].keys()[0][2]] = k
        if not js:
            continue
        lo, hi = lk, i
        for j in js:
            # indexed reads of any pointer local v with index j inside the loop
            sites = {}
            for k in range(lc, hi - 6):
                if toks[k].op == SYM and toks[k + 1].op == 0x30 and toks[k + 2].op == SYM and \
                        toks[k + 2].keys() and toks[k + 2].keys()[0][2] == j and toks[k + 3].op == 0x30 and \
                        toks[k + 4].op == 0x33 and toks[k + 5].op == 0x04 and toks[k + 6].op == 0x28 and \
                        toks[k + 6].keys() and toks[k + 6].keys()[0][2] == 0 and toks[k].keys():
                    sites.setdefault(toks[k].keys()[0][2], []).append(k)
            for v, ks in sites.items():
                if v == j or v not in fn.rec or fn.rec[v].kind != 1:
                    continue
                cb = set(fn.ex[toks[k + 4].off:toks[k + 4].end] for k in ks)
                lb = set(fn.ex[toks[k + 1].off:toks[k + 1].end] for k in ks)
                if len(cb) != 1 or len(lb) != 1:
                    continue
                inloop = [k for k in fn.occ.get(v, []) if lo <= k <= hi]
                cbytes, lbytes = cb.pop(), lb.pop()
                init = stmts_in(fn, max(0, lk - 40), lk)
                ln = fn.line(ks[0])
                ok0 = bool(init) and toks[init[-1][0]].op == SYM and toks[init[-1][0]].keys()[0][2] == j and \
                    toks[init[-1][0] + 1].op == 0x33 and \
                    [p[2] for p in toks[init[-1][0] + 1].prims if p[0] in ('V', 'Q', 'S')][:1] == [0]
                jw = any(lo <= w <= hi and not ib <= w < ie for w in writes_of(fn, j))
                # ptrwalk+: a NEW pointer local walks the array (`T* p = v;` before the loop, `*p`, `p++`); v keeps
                # its other uses
                tpl = local_template(ctx, lbytes[1:])
                if tpl is not None:
                    like, tb2 = tpl
                    level = max(fn.depth[lk] - 1, 1)
                    nk, rb = new_record(ctx, like, level, tb2)
                    psym = bytes([SYM]) + IL.enc('K', nk)
                    at = init[-1][0] if init else lk - 1
                    repl = {(k, k + 7): psym + fn.ex[toks[k + 1].off:toks[k + 1].end] for k in ks}
                    repl[(at, at)] = psym + bytes([SYM]) + IL.enc('K', v) + lbytes + bytes([0x32]) + tb2 +                         bytes([ASSIGN]) + line_tok(fn, at)
                    repl[(ib, ie)] = fn.ex[toks[ib].off:toks[ie - 1].off] + psym + cbytes + bytes([0x35]) +                         lbytes[1:] + bytes([0x44, ASSIGN])
                    try:
                        ex = rebuild_ex(fn, repl)
                        out.append(Edit('ptrwalk+', {'line': ln, 'ptr': fn.name(v), 'index': fn.name(j)},
                                        'loop at line %d (`%s`): `%s[%s]` read through a new pointer `T* p = %s;` '
                                        'before the loop, `*p`, `p++` in the increment' % (
                                            ln, ctx.srcline(ln), fn.name(v), fn.name(j), fn.name(v)),
                                        'legal' if ok0 and not jw else 'nh', ex, insert_rec(fn, rb, level)))
                    except IL.FormatError:
                        pass
                if sorted(inloop) != sorted(ks):
                    continue            # v used otherwise in the loop
                legal = 'legal'
                # j starts at 0 right before the loop, v not used after the loop
                if not ok0 or any(k > hi for k in fn.occ.get(v, [])):
                    legal = 'nh'
                # j written in the loop besides its increment; v defined outside an enclosing loop
                if any(lo <= w <= hi and not ib <= w < ie for w in writes_of(fn, j)):
                    legal = 'nh'
                vdefs = writes_of(fn, v)
                if any(a0 < lo and hi < b0 and not any(a0 <= w <= b0 for w in vdefs) for a0, b0 in fn.loops):
                    legal = 'nh'
                repl = {(k, k + 7): fn.ex[toks[k].off:toks[k + 1].end] for k in ks}
                incb = fn.ex[toks[ib].off:toks[ie - 1].off] + bytes([SYM]) + IL.enc('K', v) + cbytes + \
                    bytes([0x35]) + lbytes[1:] + bytes([0x44, ASSIGN])
                repl[(ib, ie)] = incb
                ex = rebuild_ex(fn, repl)
                out.append(Edit('ptrwalk', {'line': ln, 'ptr': fn.name(v), 'index': fn.name(j)},
                                'loop at line %d (`%s`): `%s[%s]` read as `*%s` with `%s++` added to the loop increment'
                                % (ln, ctx.srcline(ln), fn.name(v), fn.name(j), fn.name(v), fn.name(v)), legal, ex,
                                fn.sy))
    return out


# ---------------------------------------------------------------- E13 call results and copy chains
def local_template(ctx, tbytes):
    """(like key, template bytes) for a new 4-byte scalar local of load type tbytes, or None"""
    fn = ctx.fn
    if len(tbytes) < 2 or tbytes[0] != 134 or (tbytes[1] & 0xf0) != 0x40 or (tbytes[1] & 0xf) not in (1, 2, 3, 5):
        return None
    like = next((k for k, rr in fn.rec.items() if rr.kind == 1 and rr.f['class'] == 1 and
                 rr.f['type'] == 0x600 | (tbytes[1] & 0xf) and rr.f['size'] == 4), None)
    if like is None and tbytes[:2] not in ctx.templates:
        return None
    return like, tbytes[:2]


def writes_of(fn, key):
    """token indices where key is the target of a store (sym key not followed by load)"""
    return [i for i in fn.occ.get(key, []) if fn.toks[i].op == SYM and not fn.is_read(i)]


def e13_call(ctx):
    """callname: a call's value used inside a statement -> `T tmp = f(...);` before it (probe pr13a/b: `sym tmp;
    CALL; op_32 T; assign`, the use `sym tmp; load T`); callunname: the reverse for a local defined by a call and
    read once in the next statement; copy: `T c = L;` after the single definition of L and later reads of L read c
    (probe pr13c/d, float copy chain); uncopy: the reverse"""
    fn = ctx.fn
    toks = fn.toks
    out = []
    segs = stmts_in(fn, 0, len(toks))
    # condition runs right after an if's wrapper open: a call there is named before the if, T r = f(); if (r ..)
    conds = []
    cur = None
    for i, t in enumerate(toks):
        if t.op == PRAGMA:
            continue
        if t.op in (LABEL, BOPEN, BCLOSE, 0x3a, ASSIGN, 0x41):
            cur = None
            continue
        if cur is None:
            cur = i
        if t.op in CJ:
            pv = cur - 1
            while pv >= 0 and toks[pv].op == PRAGMA:
                pv -= 1
            if pv >= 0 and toks[pv].op == BOPEN:
                conds.append((cur, i + 1, pv))
            cur = None
    work = [(b, e, b) for b, e in segs] + conds
    for wi, (b, e, at) in enumerate(work):
        si = wi if wi < len(segs) else None
        ss = stmt_starts(fn, b, e)
        if ss is None:
            continue
        root_def = si is not None and toks[b].op == SYM and toks[e - 1].op == ASSIGN and toks[e - 2].op == 0x32
        ln = fn.line(b)
        s0 = fn.seg_of(b)
        for i in range(b, e):
            if toks[i].op != 0x4c:
                continue
            lo = ss.get(i)
            o3 = next((k for k in range(i - 1, lo - 1, -1) if toks[k].op == 0x3e and ss.get(k) is not None and
                       stmt_call_of(ss, toks, k, i)), None)
            if lo is None or o3 is None:
                continue
            nx = toks[i + 1].op if i + 1 < e else None
            if nx == ASSIGN or (root_def and lo == b + 1 and nx == 0x32):
                continue            # a statement-level call / already the whole RHS of a store
            # the call's value, and (deep3-d, netsession 0x4b1fa0 landed `value = atol(..)`) the value with the
            # conversion that follows it: `int v = f();` stores the converted value
            ends = [(i, fn.ex[toks[o3].off + 1:toks[o3].end])]
            if i + 1 < e and toks[i + 1].op == 0x2c:
                ends.append((i + 1, fn.ex[toks[i + 1].off + 1:toks[i + 1].end]))
            for i_, tbytes in ends:
                tpl = local_template(ctx, tbytes)
                if tpl is None:
                    continue
                like, tb2 = tpl
                pre_ok = all(toks[k].op not in SIDE for k in range(b, lo))
                # nh: an effect or a non-local read evaluated before the call in the statement, or a ternary after
                # it (the call may sit in a conditional arm and would become unconditional)
                if any(toks[k].op == SYM and toks[k].keys() and toks[k].keys()[0][2] not in fn.rec and k + 1 < lo and
                       toks[k + 1].op in LOADS for k in range(b, lo)) or any(toks[k].op in (0x42, 0x43) for k in range(i, e)):
                    pre_ok = False
                legal = 'legal' if pre_ok else 'nh'
                level = max(fn.depth[b] - 1, 1)
                nk, rb = new_record(ctx, like, level, tb2)
                sym = bytes([SYM]) + IL.enc('K', nk)
                lt = line_tok(fn, b)
                ins = sym + nopragma(fn, lo, i_ + 1) + bytes([0x32]) + tb2 + bytes([ASSIGN]) + lt
                ex = rebuild_ex(fn, {(at, at): ins, (lo, i_ + 1): sym + bytes([0x30]) + tb2})
                sy = insert_rec(fn, rb, level)
                callee = fn.expr_text(lo, lo + 1) if toks[lo].op in LEAF else 'call'
                out.append(Edit('callname', {'line': ln, 'callee': callee},
                                'line %d (`%s`): the result of %s(...) named in a local before the statement' % (
                                    ln, ctx.srcline(ln), callee) + (' (converted)' if i_ != i else ''), legal, ex, sy))
        if si is None:
            continue
        # callunname: `sym L; CALL; op_32 T; assign` + one read of L in the next statement
        if root_def and toks[e - 3].op == 0x4c and ss.get(e - 3) == b + 1 and toks[b].keys():
            L = toks[b].keys()[0][2]
            nxt_c = [cc for cc in conds if all(toks[k].op == PRAGMA for k in range(e, cc[2]))]
            if fn.plain_local(L) and len(writes_of(fn, L)) == 1 and (si + 1 < len(segs) or nxt_c):
                reads = [k for k in fn.occ[L] if k != b]
                if nxt_c:
                    nb, ne = nxt_c[0][0], nxt_c[0][1]      # the condition of the if right after
                    gap = range(e, nxt_c[0][2])
                else:
                    nb, ne = segs[si + 1]
                    gap = range(e, nb)
                if len(reads) == 1 and nb <= reads[0] < ne and all(
                        toks[k].op not in (LABEL, BOPEN, BCLOSE, 0x3a) and toks[k].op not in CJ for k in gap):
                    r = reads[0]
                    tconv = fn.ex[toks[e - 2].off + 1:toks[e - 2].end]
                    if fn.ex[toks[r + 1].off + 1:toks[r + 1].end] == tconv:
                        legal = 'legal' if all(toks[k].op not in SIDE for k in range(nb, r)) else 'nh'
                        ex = rebuild_ex(fn, {(b, e): b'', (r, r + 2): nopragma(fn, b + 1, e - 2)})
                        out.append(Edit('callunname', {'line': ln, 'local': fn.name(L)},
                                        'local %s (line %d, `%s`) removed: the call written at its one use' % (
                                            fn.name(L), ln, ctx.srcline(ln)), legal, ex, drop_rec(fn, L)))
        # copy / uncopy on a plain store `sym L; RHS; op_32 T; assign`
        if root_def and toks[b].keys():
            L = toks[b].keys()[0][2]
            if not fn.plain_local(L) or len(writes_of(fn, L)) != 1:
                continue
            tconv = fn.ex[toks[e - 2].off + 1:toks[e - 2].end]
            reads = [k for k in fn.occ[L] if k > e and fn.is_read(k) and
                     fn.ex[toks[k + 1].off + 1:toks[k + 1].end] == tconv]
            tpl = local_template(ctx, tconv)
            if reads and tpl is not None and len(reads) == len([k for k in fn.occ[L] if k != b]):
                like, tb2 = tpl
                level = max(fn.depth[b] - 1, 1)
                nk, rb = new_record(ctx, like, level, tb2)
                sym = bytes([SYM]) + IL.enc('K', nk)
                lb = bytes([SYM]) + IL.enc('K', L)
                repl = {(e, e): line_tok(fn, b) + sym + lb + bytes([0x30]) + tb2 + bytes([0x32]) + tb2 +
                        bytes([ASSIGN])}
                for k in reads:
                    repl[(k, k + 1)] = sym
                ex = rebuild_ex(fn, repl)
                out.append(Edit('copy', {'line': ln, 'local': fn.name(L)},
                                'after line %d (`%s`): `T c = %s;` and the later reads of %s read the copy' % (
                                    ln, ctx.srcline(ln), fn.name(L), fn.name(L)), 'legal', ex,
                                insert_rec(fn, rb, level)))
            # uncopy: RHS is `sym M; load T` of a local M with a single write before this statement
            if e - b == 5 and toks[b + 1].op == SYM and toks[b + 2].op == 0x30 and toks[b + 1].keys():
                Mk = toks[b + 1].keys()[0][2]
                if Mk != L and Mk in fn.rec and fn.rec[Mk].kind == 1 and \
                        all(w < b for w in writes_of(fn, Mk)) and len(writes_of(fn, Mk)) <= 1:
                    repl = {(b, e): b''}
                    mb = bytes([SYM]) + IL.enc('K', Mk)
                    for k in fn.occ[L]:
                        if k != b:
                            repl[(k, k + 1)] = mb
                    ex = rebuild_ex(fn, repl)
                    out.append(Edit('uncopy', {'line': ln, 'local': fn.name(L), 'of': fn.name(Mk)},
                                    'local %s (line %d, `%s`), a copy of %s, removed: its reads read %s' % (
                                        fn.name(L), ln, ctx.srcline(ln), fn.name(Mk), fn.name(Mk)), 'legal', ex,
                                    drop_rec(fn, L)))
    return out


def stmt_call_of(ss, toks, k, close):
    """the 0x3e at k opens the call closed at `close` (no other call close between that belongs to k)"""
    depth = 0
    for j in range(k + 1, close):
        if toks[j].op == 0x3e:
            depth += 1
        elif toks[j].op == 0x4c:
            depth -= 1
    return depth == 0


# ---------------------------------------------------------------- E14 shared tail / E15 block placement
def _arm_body(st, a):
    """(first, last excl) token range of an arm's statements: inside its innermost leading blocks"""
    lo, hi = a + 1, st.match[a]
    k = st.nxt(lo)
    if st.fn.toks[k].op == BOPEN and st.match[k] == st.prv(hi - 1):
        return k + 1, st.match[k], 2
    return lo, hi, 1


def e14_tail(ctx):
    """tailonce (rule X49): `if (c) { A; T; return; } B; T` -> `if (c) { A } else { B } T` (B empty: no else);
    taildup (X49 reverse): `if (c) { A } else { B } T` -> `if (c) { A; T; return; } B; T`.
    Shapes: corkscrew 0x485160 / d3dbuffer 0x4e9b20 pre/post pairs, probe prTa/prTb (if/else = wrapper block,
    cond, jF Lelse, arm blocks, jump Lend, label Lelse, arm blocks, label Lend, wrapper close)"""
    fn = ctx.fn
    st = Struct(fn)
    if st.ret is None:
        return []
    toks = fn.toks
    out = []
    for d in st.ifs():
        o, c, a, ac = d['o'], d['c'], d['a'], d['ac']
        ln = fn.line(o + 1)
        if d['b'] is None:
            jr = st.arm_returns(a)
            if jr is None:
                continue
            ft = st.fallthrough(c + 1, plain=False)
            if ft is None:
                continue
            R, rend = ft
            alo, ahi, nb = _arm_body(st, a)
            arm = stmts_in(fn, alo, jr)
            if not arm or any(toks[k].op in (BOPEN, LABEL) or toks[k].op in CJ for k in range(arm[-1][1], jr)):
                continue
            # common statement suffix of the arm (before its return) and of the path after the if
            k = 0
            while k < len(arm) and k < len(R) and st.is_stmt(R[-1 - k]) and \
                    nopragma(fn, *arm[-1 - k]) == nopragma(fn, *R[-1 - k]):
                k += 1
            if k == 0 or k == len(arm):
                continue
            # A' = arm statements before the common tail (the tail itself is straight-line)
            cut = arm[-k][0]
            if any(toks[q].op in (BOPEN, BCLOSE, LABEL) or toks[q].op in CJ or toks[q].op == 0x3a
                   for q in range(cut, jr)):
                continue
            Tstart = R[-k][0]
            pclose = st.match[st.parent[o]] if st.parent.get(o) is not None else len(toks)
            Bend = min(Tstart, pclose)
            Bs = [s for s in R[:len(R) - k] if s[0] < Bend]
            if any(s[1] > Bend for s in Bs) or any(toks[q].op not in (BCLOSE, LABEL, PRAGMA)
                                                   for q in range(Bend, Tstart)):
                continue
            # no label inside B is the target of a jump from outside B
            if any(toks[q].op == LABEL and any(not (c < j < Bend) for j in st.jumps_to.get(toks[q].keys()[0][2], []))
                   for q in range(c + 1, Bend)):
                continue
            bld = Builder(fn, ctx)
            bld.rng(0, o)
            bld.rng(o, cut)                                  # wrapper open, cond, arm open(s), A'
            q = jr + 1
            while q < ac + 1:                                # the arm's closes and pragmas after its return
                bld.tok(q)
                q += 1
            if Bs:
                lend = bld.new_label()
                bld.x(bytes([0x3a]) + IL.enc('K', lend))
                bld.tok(d['lskip'])
                bld.x(line_tok(fn, c + 1))
                bld.open(None)
                if nb == 2:
                    bld.open(None)
                bld.rng(c + 1, Bend)
                if nb == 2:
                    bld.close()
                bld.close()
                bld.x(bytes([LABEL]) + IL.enc('K', lend))
                bld.tok(c)
                bld.rng(Bend, len(toks))
            else:
                bld.rng(ac + 1, len(toks))
            try:
                ex, sy = bld.build()
            except IL.FormatError as _x:
                print("    struct edit failed: %r" % _x) if os.environ.get("ILSOLVE_DEBUG") else None
                continue
            out.append(Edit('tailonce', {'line': ln, 'k': k},
                            'if at line %d (`%s`): the %d statement(s) before its return written once after the if%s'
                            % (ln, ctx.srcline(ln), k, ' with the following code as its else block' if Bs else ''),
                            'legal', ex, sy))
        else:
            b, bc = d['b'], d['bc']
            ft = st.fallthrough(c + 1)
            if ft is None or not ft[0]:
                continue
            R, rend = ft
            if any(s[0] < c for s in R):
                continue
            alo, ahi, nb = _arm_body(st, a)
            blo, bhi, nbb = _arm_body(st, b)
            if st.arm_returns(a) is not None or st.arm_returns(b) is not None:
                continue
            bld = Builder(fn, ctx)
            bld.rng(0, o)
            bld.rng(o, ahi)                                  # wrapper, cond, arm A up to its inner close
            for s0, s1 in R:                                 # T copied into arm A, then return
                bld.x(line_tok(fn, s0) + nopragma(fn, s0, s1))
            if toks[rend].op == 0x3a:
                bld.x(fn.ex[toks[rend].off:toks[rend].end])
            else:
                bld.x(bytes([0x3a]) + IL.enc('K', st.ret))
            bld.rng(ahi, ac + 1)
            bld.tok(d['lskip'])
            bld.tok(c)
            bld.rng(blo, bhi)                                # B moved out of its arm into the parent block
            bld.rng(c + 1, len(toks))
            try:
                ex, sy = bld.build(drop_labels={toks[d['lend']].keys()[0][2]})
            except IL.FormatError as _x:
                print("    struct edit failed: %r" % _x) if os.environ.get("ILSOLVE_DEBUG") else None
                continue
            out.append(Edit('taildup', {'line': ln, 'k': len(R)},
                            'if/else at line %d (`%s`): the %d statement(s) after it copied into the if arm with a '
                            'return; the else arm becomes the code after the if' % (ln, ctx.srcline(ln), len(R)),
                            'legal', ex, sy))
    return out


def e15_block(ctx):
    """guard (rule X48): `if (c) { A; return; } F` (F = straight-line path to the return) ->
    `if (!c) { F; return; } A` ; unguard: the reverse; armswap: `if (c) A else B` -> `if (!c) B else A`.
    The inverted condition: compare op -> its inverse (probe pr15c), else the jump 0x38 <-> 0x39 (`if (!x)`).
    Shapes: occlusion 0x4d3a60 pre/post pair, probe prGa..prGd."""
    fn = ctx.fn
    st = Struct(fn)
    toks = fn.toks
    out = []
    if st.ret is None:
        return out
    for d in st.ifs():
        o, c, a, ac = d['o'], d['c'], d['a'], d['ac']
        if len(d['cj']) != 1:
            continue                # compound condition: no inversion here
        ln = fn.line(o + 1)
        inv = cond_inverted(fn, d['cj'][0])
        ilg = 'nh' if cond_float(fn, o + 1, d['cj'][0]) else 'legal'
        if d['b'] is not None:
            b, bc = d['b'], d['bc']
            bld = Builder(fn, ctx)
            bld.rng(0, o)
            bld.rng(o, a, repl=inv)
            bld.rng(b, bc + 1)
            bld.rng(ac + 1, b)
            bld.rng(a, ac + 1)
            bld.rng(bc + 1, len(toks))
            ex, sy = bld.build()
            out.append(Edit('armswap', {'line': ln}, 'if/else at line %d (`%s`): condition inverted and the two arms '
                            'exchanged' % (ln, ctx.srcline(ln)), ilg, ex, sy))
            continue
        jr = st.arm_returns(a)
        if jr is None:
            continue
        alo, ahi, nb = _arm_body(st, a)
        # guard: the path after the if goes into the guard arm, the arm's body follows the if
        ft = st.fallthrough(c + 1)
        if ft is not None:
            F, fend = ft
            # the path after the if is reached from nowhere else -> it is dropped there (no dead copy)
            only = F and not any(toks[q].op in (BCLOSE, LABEL) for q in range(c + 1, fend))
            bld = Builder(fn, ctx)
            bld.rng(0, o)
            bld.rng(o, a, repl=inv)
            bld.open(None)
            if nb == 2:
                bld.open(None)
            for s0, s1 in F:
                bld.x(line_tok(fn, s0) + nopragma(fn, s0, s1))
            bld.x(bytes([0x3a]) + IL.enc('K', st.ret))
            if nb == 2:
                bld.close()
            bld.close()
            bld.rng(ac + 1, c + 1)                           # label Lskip, wrapper close
            bld.rng(alo, ahi)                                # the old arm body, now after the if
            bld.rng((fend + 1 if toks[fend].op == 0x3a else fend) if only else c + 1, len(toks))
            try:
                ex, sy = bld.build()
                out.append(Edit('guard', {'line': ln, 'k': len(F)},
                                'if at line %d (`%s`): written as a guard `if (!c) { <the %d statement(s) after it>; '
                                'return; }` followed by its body' % (ln, ctx.srcline(ln), len(F)), ilg, ex, sy))
            except IL.FormatError as _x:
                print("    struct edit failed: %r" % _x) if os.environ.get("ILSOLVE_DEBUG") else None
        # unguard: `if (!c) { F; return; } REST` -> `if (c) { REST } F`: F is already the path after the parent
        # block (shared exit), or REST ends with a return and F is written after the if
        p = st.parent.get(o)
        if p is None or any(toks[k].op in (BOPEN, LABEL) or toks[k].op in CJ for k in range(alo, jr)):
            continue
        pc = st.match[p]
        arm = stmts_in(fn, alo, jr)
        ft2 = st.fallthrough(pc)
        shared = ft2 is not None and len(arm) == len(ft2[0]) and all(
            nopragma(fn, *x) == nopragma(fn, *y) for x, y in zip(arm, ft2[0]))
        lastr = st.prv(pc - 1)
        while lastr > c and toks[lastr].op in (BCLOSE, PRAGMA):
            lastr -= 1
        rest_returns = toks[lastr].op == 0x3a and toks[lastr].keys() and toks[lastr].keys()[0][2] == st.ret
        if not shared and not rest_returns:
            continue
        bld = Builder(fn, ctx)
        bld.rng(0, o)
        bld.rng(o, a, repl=inv)
        bld.open(a)
        if nb == 2:
            bld.open(None)
        bld.rng(c + 1, pc)                                   # the rest of the parent block becomes the arm
        if nb == 2:
            bld.close()
        bld.close()
        bld.rng(ac + 1, c + 1)
        if not shared:
            bld.rng(alo, jr + 1)                             # F (with its return) after the if
        bld.rng(pc, len(toks))
        try:
            ex, sy = bld.build()
        except IL.FormatError as _x:
            print("    struct edit failed: %r" % _x) if os.environ.get("ILSOLVE_DEBUG") else None
            continue
        out.append(Edit('unguard', {'line': ln}, 'guard at line %d (`%s`): written `if (c) { <rest of the block> }`'
                        ' %s' % (ln, ctx.srcline(ln), 'with the guard\'s statements left to the shared path' if shared
                                 else 'followed by the guard\'s statements'), ilg, ex, sy))
    return out


def e15_else(ctx):
    """elsewrap: `if (c) { A; return; } REST` (REST ends with a return) -> `if (c) { A; return; } else { REST }`;
    elseunwrap: the reverse (probe prRb / prRc: the else arm form keeps `jump Lend` after the returning arm)"""
    fn = ctx.fn
    st = Struct(fn)
    toks = fn.toks
    out = []
    if st.ret is None:
        return out
    for d in st.ifs():
        o, c, a, ac = d['o'], d['c'], d['a'], d['ac']
        ln = fn.line(o + 1)
        if st.arm_returns(a) is None:
            continue
        alo, ahi, nb = _arm_body(st, a)
        if d['b'] is None:
            p = st.parent.get(o)
            if p is None:
                continue
            pc = st.match[p]
            last = pc - 1
            while last > c and toks[last].op in (BCLOSE, PRAGMA):
                last -= 1
            if last <= c or not (toks[last].op == 0x3a and toks[last].keys() and toks[last].keys()[0][2] == st.ret):
                continue
            if any(toks[q].op == LABEL and any(not (c < j < pc) for j in st.jumps_to.get(toks[q].keys()[0][2], []))
                   for q in range(c + 1, pc)):
                continue
            bld = Builder(fn, ctx)
            bld.rng(0, ac + 1)
            lend = bld.new_label()
            bld.x(bytes([0x3a]) + IL.enc('K', lend))
            bld.tok(d['lskip'])
            bld.x(line_tok(fn, c + 1))
            bld.open(None)
            if nb == 2:
                bld.open(None)
            bld.rng(c + 1, pc)
            if nb == 2:
                bld.close()
            bld.close()
            bld.x(bytes([LABEL]) + IL.enc('K', lend))
            bld.tok(c)
            bld.rng(pc, len(toks))
            try:
                ex, sy = bld.build()
            except IL.FormatError:
                continue
            out.append(Edit('elsewrap', {'line': ln}, 'if at line %d (`%s`) that returns: the rest of the block written '
                            'as its else arm' % (ln, ctx.srcline(ln)), 'legal', ex, sy))
        else:
            b, bc = d['b'], d['bc']
            blo, bhi, nbb = _arm_body(st, b)
            bld = Builder(fn, ctx)
            bld.rng(0, ac + 1)
            bld.tok(d['lskip'])
            bld.tok(c)
            bld.rng(blo, bhi)
            bld.rng(c + 1, len(toks))
            try:
                ex, sy = bld.build(drop_labels={toks[d['lend']].keys()[0][2]})
            except IL.FormatError:
                continue
            out.append(Edit('elseunwrap', {'line': ln}, 'if/else at line %d (`%s`) whose if arm returns: the else arm '
                            'written as the code after the if' % (ln, ctx.srcline(ln)), 'legal', ex, sy))
    return out


def e15_loop(ctx):
    """for2while: `for (init; c; inc) body` -> `init; while (c) { body; inc; }` and while2for the reverse (probe
    prLa / prLb: for = jump Lc, label Lk, inc, label Lc, cond jF Lx, body block, jump Lk, label Lx; while = block
    { label Lk, cond jF Lx, body block holding inc at its end, jump Lk, label Lx } - the continue label is the top)"""
    fn = ctx.fn
    st = Struct(fn)
    toks = fn.toks
    out = []
    for i, t in enumerate(toks):
        if t.op != 0x3a or not t.keys():
            continue
        lkey = t.keys()[0][2]
        lk = fn.label_at.get(lkey)
        if lk is None or lk >= i:
            continue
        x = st.nxt(i + 1)
        if x >= len(toks) or toks[x].op != LABEL:
            continue
        lx_key = toks[x].keys()[0][2]
        if any(j != i for j in st.jumps_to.get(lkey, [])) and not (lk > 0 and toks[lk - 1].op == 0x3a):
            pass
        conts = [j for j in st.jumps_to.get(lkey, []) if j != i]
        ln = fn.line(lk)
        if lk > 0 and toks[lk - 1].op == 0x3a and toks[lk - 1].keys():
            # for form
            lc_key = toks[lk - 1].keys()[0][2]
            lc = fn.label_at.get(lc_key)
            if lc is None or not lk < lc < i or conts:
                continue
            inc = stmts_in(fn, lk + 1, lc)
            q = st.nxt(lc + 1)
            cjs = [k for k in range(lc + 1, i) if toks[k].op in CJ and toks[k].keys() and toks[k].keys()[0][2] == lx_key]
            if not cjs:
                continue
            body = st.nxt(cjs[0] + 1)
            if toks[body].op != BOPEN or st.match[body] != st.prv(i - 1) or len(inc) != 1:
                continue
            bc = st.match[body]
            blo, bhi, nb = _arm_body(st, body)
            if any(toks[k].op in (LABEL, 0x3a) or toks[k].op in CJ for k in range(q, cjs[0])
                   if toks[k].op != LABEL or k != cjs[0]) or len(st.jumps_to.get(lc_key, [])) != 1:
                continue
            bld = Builder(fn, ctx)
            bld.rng(0, lk - 1)
            bld.open(None)
            bld.tok(lk)
            bld.rng(lc + 1, bhi)                     # cond, body block(s) up to the inner close
            bld.x(line_tok(fn, inc[0][0]) + nopragma(fn, *inc[0]))
            bld.rng(bhi, x + 1)                      # closes, back jump, exit label
            bld.close()
            bld.rng(x + 1, len(toks))
            try:
                ex, sy = bld.build(drop_labels={lc_key})
            except IL.FormatError:
                continue
            out.append(Edit('for2while', {'line': ln}, 'for loop at line %d (`%s`) written as a while loop with the '
                            'increment at the end of the body' % (ln, ctx.srcline(ln)), 'legal', ex, sy))
        elif lk > 0 and toks[lk - 1].op == BOPEN and st.match[lk - 1] == st.nxt(x + 1) and not conts:
            # while form: block{ label Lk; cond jF Lx; body; jump Lk; label Lx }block
            w = lk - 1
            cjs = [k for k in range(lk + 1, i) if toks[k].op in CJ and toks[k].keys() and toks[k].keys()[0][2] == lx_key]
            if not cjs:
                continue
            body = st.nxt(cjs[0] + 1)
            if toks[body].op != BOPEN or st.match[body] != st.prv(i - 1):
                continue
            blo, bhi, nb = _arm_body(st, body)
            ss = stmts_in(fn, blo, bhi)
            if not ss:
                continue
            last = ss[-1]
            if any(toks[k].op not in (PRAGMA,) for k in range(last[1], bhi)) or not st.is_stmt(last):
                continue
            bld = Builder(fn, ctx)
            bld.rng(0, w)
            lc = bld.new_label(like_b1=8)
            bld.x(bytes([0x3a]) + IL.enc('K', lc))
            bld.tok(lk)
            bld.x(line_tok(fn, last[0]) + nopragma(fn, *last))
            bld.x(bytes([LABEL]) + IL.enc('K', lc))
            bld.rng(lk + 1, last[0])
            bld.rng(last[1], x + 1)
            bld.rng(st.match[w] + 1, len(toks))
            try:
                ex, sy = bld.build()
            except IL.FormatError:
                continue
            out.append(Edit('while2for', {'line': ln}, 'while loop at line %d (`%s`) written as a for loop with its '
                            'last statement as the increment' % (ln, ctx.srcline(ln)), 'legal', ex, sy))
    return out


def e16_case(ctx):
    """switch case bodies (probe prSa..prSh): `block{ sel; 0x3b Ksw; block{ (label Lcase; body)* }block; jump Lbrk;
    sym Ksw; 0x3c Ldefault; (const v; 0x3d Lcase)*; label Lbrk }block` - the dispatch table names the case labels, so
    the body order is free. caseswap: two neighbouring case bodies that both end in a jump change places (source
    order of the cases) [legal]. caseshare: a later case whose last statements + final jump equal an earlier case's
    ends with `goto` into the earlier copy (a backward goto is a plain `jump L`, user label record b1 0: probe prSg)
    [nh: a goto]; casedup: the reverse (the shared tail written in the later case again) [legal]"""
    fn = ctx.fn
    st = Struct(fn)
    toks = fn.toks
    out = []
    targets = set()
    for t in toks:
        if t.op in (0x3c, 0x3d) and t.keys():
            targets.add(t.keys()[0][2])
    for i, t in enumerate(toks):
        if t.op != 0x3b:
            continue
        bo = st.nxt(i + 1)
        if bo >= len(toks) or toks[bo].op != BOPEN:
            continue
        bc = st.match[bo]
        d0 = fn.depth[bo]
        labs = [k for k in range(bo + 1, bc) if toks[k].op == LABEL and fn.depth[k] == d0 and toks[k].keys()
                and toks[k].keys()[0][2] in targets]
        if len(labs) < 2:
            continue
        segs = []
        for n, k in enumerate(labs):
            end = labs[n + 1] if n + 1 < len(labs) else bc
            last = end - 1
            while last > k and toks[last].op == PRAGMA:
                last -= 1
            segs.append((k, end, last, toks[last].op == 0x3a))
        ln = fn.line(i)
        for n in range(len(segs) - 1):
            a, b = segs[n], segs[n + 1]
            if not (a[3] and b[3]):
                continue
            ex = rebuild_ex(fn, {(a[0], b[1]): fn.ex[toks[b[0]].off:toks[b[1] - 1].end] +
                                 fn.ex[toks[a[0]].off:toks[a[1] - 1].end]})
            out.append(Edit('caseswap', {'line': fn.line(a[0] + 1), 'at': n},
                            'switch at line %d: case bodies at lines %d and %d written in the other order' % (
                                ln, fn.line(a[0] + 1), fn.line(b[0] + 1)), 'legal', ex, fn.sy))
        for x in range(len(segs)):
            for y in range(x + 1, len(segs)):
                A, B = segs[x], segs[y]
                if not (A[3] and B[3]) or fn.ex[toks[A[2]].off:toks[A[2]].end] != fn.ex[toks[B[2]].off:toks[B[2]].end]:
                    continue
                sa = stmts_in(fn, A[0] + 1, A[2])
                sb = stmts_in(fn, B[0] + 1, B[2])
                k = 0
                while k < len(sa) and k < len(sb) and nopragma(fn, *sa[-1 - k]) == nopragma(fn, *sb[-1 - k]):
                    k += 1
                if k == 0 or k == len(sb):
                    continue
                ta, tb = sa[-k][0], sb[-k][0]
                if any(toks[q].op in (LABEL, BOPEN, BCLOSE) or toks[q].op in CJ
                       for q in list(range(ta, A[2])) + list(range(tb, B[2]))):
                    continue
                bld = Builder(fn, ctx)
                lk = bld.new_label(like_b1=0)
                ex = rebuild_ex(fn, {(ta, ta): bytes([LABEL]) + IL.enc('K', lk),
                                     (tb, B[2] + 1): bytes([0x3a]) + IL.enc('K', lk)})
                out.append(Edit('caseshare', {'line': fn.line(B[0] + 1), 'k': k},
                                'switch at line %d: the case at line %d ends with `goto` into the same %d statement(s) '
                                'of the case at line %d' % (ln, fn.line(B[0] + 1), k, fn.line(A[0] + 1)), 'nh', ex,
                                b''.join(bld.labels) + fn.sy))
        # casedup: a case ending in `jump L`, L a plain label inside an earlier case followed by straight code + jump
        for B in segs:
            t = toks[B[2]]
            if not B[3] or not t.keys() or t.keys()[0][2] in targets:
                continue
            L = fn.label_at.get(t.keys()[0][2])
            if L is None or L >= B[0] or L < bo:
                continue
            A = next((s for s in segs if s[0] < L < s[1]), None)
            if A is None or not A[3] or any(toks[q].op in (LABEL, BOPEN, BCLOSE) or toks[q].op in CJ
                                            for q in range(L + 1, A[2])):
                continue
            repl = {(B[2], B[2] + 1): fn.ex[toks[L + 1].off:toks[A[2]].end]}
            sy = fn.sy
            lkey = t.keys()[0][2]
            if st.jumps_to.get(lkey) == [B[2]]:
                repl[(L, L + 1)] = b''             # the goto's label goes with it
                if lkey in fn.rec:
                    sy = drop_rec(fn, lkey)
            ex = rebuild_ex(fn, repl)
            out.append(Edit('casedup', {'line': fn.line(B[0] + 1)}, 'switch at line %d: the shared tail of the case at '
                            'line %d written again in the case at line %d instead of the goto' % (
                                ln, fn.line(A[0] + 1), fn.line(B[0] + 1)), 'legal', ex, sy))
    return out


def e17_param(ctx):
    """paramcopy: a parameter read into a named local at function entry (`int bb = b;` as the first statement, probe
    prPb vs prPa: `sym bb; sym b; load T; op_32 T; assign`), every later read of the parameter reads the local [legal]
    (the reverse is uncopy, E13). An expression computed first vs at its use is a statement move (E5, probe prPc)."""
    fn = ctx.fn
    toks = fn.toks
    out = []
    segs = stmts_in(fn, 0, len(toks))
    if not segs:
        return out
    first = segs[0][0]
    for key, r in fn.rec.items():
        if r.kind != 1 or r.f.get('class') != 3 or r.f.get('flags', 0) & 0x2000 or fn.name(key) == 'this':
            continue
        occ = [i for i in fn.occ.get(key, []) if i >= first]
        if not occ or not all(fn.is_read(i) for i in occ):
            continue
        lts = set(fn.ex[toks[i + 1].off + 1:toks[i + 1].end] for i in occ)
        if len(lts) != 1:
            continue
        tb = lts.pop()
        tpl = local_template(ctx, tb)
        if tpl is None:
            continue
        like, tb2 = tpl
        nk, rb = new_record(ctx, like, 2, tb2)
        sym = bytes([SYM]) + IL.enc('K', nk)
        repl = {(first, first): sym + bytes([SYM]) + IL.enc('K', key) + bytes([0x30]) + tb2 + bytes([0x32]) + tb2 +
                bytes([ASSIGN]) + line_tok(fn, first)}
        for i in occ:
            repl[(i, i + 1)] = sym
        ex = rebuild_ex(fn, repl)
        out.append(Edit('paramcopy', {'param': fn.name(key)}, 'parameter %s read into a local at function entry, the '
                        'body uses the local' % fn.name(key), 'legal', ex, insert_rec(fn, rb, 2)))
    return out


# ============================================================================================ deep3-d kinds E20-E25
# Shapes from captures of minimal source pairs (deep3-d: probe5 = probe.cpp + prX* prC* prD* prE* prF*, and the
# netsession 0x4b1fa0 pre-fix / landed pair of commit b70decee); notes/workers/deep3-d.md.

def _dead_class(fn, L, site, use):
    """reusing plain local L for a value stored at token `site` and read at `use` (indices in fn): 'legal' when L is
    never read, or every read of L comes before the site and no loop holds the site and a read; 'nh' when a later
    read exists but the first occurrence of L after the use is a store; None (not offered) otherwise"""
    reads = [i for i in fn.occ.get(L, []) if fn.is_read(i)]
    if not reads:
        return 'legal'
    if any(loop_holds(fn, site, r) for r in reads):
        return 'nh' if all(r < site for r in reads) else None
    if all(r < site for r in reads):
        return 'legal'
    later = [i for i in fn.occ.get(L, []) if i > use]
    if later and not fn.is_read(later[0]):
        return 'nh'
    return None


def e20_into(ctx):
    """callinto / nameinto: the value a callname (E13) or name (E3) edit would put in a NEW local is stored into an
    EXISTING plain local of the same type that is dead there (netsession 0x4b1fa0 landed `value = atol(..); if (value
    >= m_numDevices)` with `value` declared at function scope and otherwise only stored: shape = callname's, the
    destination key the existing local, no new record)"""
    fn = ctx.fn
    out = []
    base = list(e13_call(ctx)) + list(e3_name(ctx))
    loc = [k for k in fn.rec if fn.plain_local(k) and fn.rec[k].f.get('level', 0) <= 2]
    conv = set((e.params.get('line'), e.params.get('callee')) for e in base
               if e.kind == 'callname' and e.human.endswith('(converted)'))
    for e in base:
        if e.kind not in ('callname', 'name'):
            continue
        if e.kind == 'callname' and not e.human.endswith('(converted)') and \
                (e.params.get('line'), e.params.get('callee')) in conv:
            continue        # the stored value is the converted one (`v = f();` with int v, f long)
        try:
            fe = Fn(e.ex, e.sy, fn.tb, fn.unit)
        except Exception:  # pylint: disable=broad-except
            continue
        new = [k for k in fe.rec if k not in fn.rec]
        if len(new) != 1:
            continue
        nk = new[0]
        occ = fe.occ.get(nk, [])
        if len(occ) < 2:
            continue
        site, use = occ[0], occ[-1]
        nr = fe.rec[nk]
        for L in loc:
            r = fn.rec[L]
            if (r.f['type'], r.f['size']) != (nr.f['type'], nr.f['size']) or L not in fe.occ:
                continue
            cls = _dead_class(fe, L, site, use)
            # offered only where it is legal (the nh reuses multiplied the edits ~10x for nothing on the order
            # rows); a named VALUE goes only into a local that is never read (a pure dead store, netsession-like)
            if cls != 'legal' or e.legal != 'legal':
                continue
            if e.kind == 'name' and any(fn.is_read(i) for i in fn.occ.get(L, [])):
                continue
            ex = remap_ex(fe, {nk: L})
            kind = 'callinto' if e.kind == 'callname' else 'nameinto'
            nreads = sum(1 for i in fn.occ.get(L, []) if fn.is_read(i))
            out.append(Edit(kind, dict(e.params, into=fn.name(L), reads=nreads), e.human.replace(
                'named in a new local', 'stored in the existing local %s' % fn.name(L)).replace(
                'named in a local', 'stored in the existing local %s' % fn.name(L)), cls, ex, fn.sy))
    return out


def _segidx(fn):
    """(stmts, segs, first token index of each seg) of ilsweep's statement model"""
    vi = SW.VarInfo(fn.unit, fn.syms)
    stmts, segs = SW.segments(fn.toks, vi)
    pos = {id(t): i for i, t in enumerate(fn.toks)}
    return stmts, segs, [pos[id(s[0])] for s in segs]


def _is_callstmt(st, seg):
    return (st.call and not st.control and seg[-1].op == ASSIGN and seg[0].op == PRAGMA
            and getattr(seg[0], 'sub', None) == 1)


def _perm_class(stmts, order):
    """order: new order of statement indices; every pair whose relative order changes must be independent"""
    cls = 'legal'
    for x in range(len(order)):
        for y in range(x + 1, len(order)):
            a, b = order[x], order[y]
            if a > b:           # b was before a, now a is before b: move a up past b
                c, _ = SW.verdict(stmts[a], [stmts[b]])
                if c == 'illegal':
                    return None
                c2, _ = SW.verdict(stmts[b], [stmts[a]])
                if c2 == 'illegal':
                    return None
                if c != 'legal' or c2 != 'legal':
                    cls = 'nh'
    return cls


def e21_perm(ctx, maxrun=4):
    """stmtperm: a run of 3..4 neighbouring straight-line stores (no call, no control, ilsweep's `simple`) written in
    an order that one statement move (E5) does not reach (reversal etc.; X54 store order over several positions),
    every exchanged pair independent by ilsweep.verdict [legal only];
    movecall: a statement holding a call moved up / down past 1..2 neighbouring statements (E5 moves only call-free
    statements) [verdict class: a call against a memory access is nh]"""
    import itertools
    fn = ctx.fn
    stmts, segs, first = _segidx(fn)
    out = []
    ex = fn.ex
    span = lambda j: (segs[j][0].off, segs[j][-1].end)      # noqa: E731
    # runs of simple statements (markers skipped)
    real = [j for j in range(len(segs)) if not stmts[j].marker]
    runs, cur = [], []
    for j in real:
        ok = stmts[j].simple and not any(p[2] in fn.labels for t in segs[j] for p in t.keys())
        if ok and cur and all(stmts[q].marker for q in range(cur[-1] + 1, j)):
            cur.append(j)
        else:
            if len(cur) >= 3:
                runs.append(cur)
            cur = [j] if ok else []
    if len(cur) >= 3:
        runs.append(cur)
    seen = set()

    def rebuild(slots, order):
        lo, hi = span(slots[0])[0], span(slots[-1])[1]
        parts, p = [], lo
        for n, j in enumerate(slots):
            a0, a1 = span(j)
            parts.append(ex[p:a0])
            b0, b1 = span(order[n])
            parts.append(ex[b0:b1])
            p = a1
        parts.append(ex[p:hi])
        return ex[:lo] + b''.join(parts) + ex[hi:]

    def single_move(perm):
        n = len(perm)
        for i in range(n):
            rest = [x for x in range(n) if x != i]
            for k in range(n):
                if list(perm) == rest[:k] + [i] + rest[k:]:
                    return True
        return False
    for run in runs:
        for w in range(3, maxrun + 1):
            for s in range(0, len(run) - w + 1):
                slots = run[s:s + w]
                for perm in itertools.permutations(range(w)):
                    if single_move(perm):
                        continue
                    order = [slots[q] for q in perm]
                    cls = _perm_class(stmts, order)
                    if cls != 'legal':
                        continue        # legal only: the nh permutations (ilsweep-opaque stores) were ~90% of them
                    new = rebuild(slots, order)
                    if new in seen:
                        continue
                    seen.add(new)
                    out.append(Edit('stmtperm', {'line': stmts[slots[0]].line, 'order': [stmts[q].line for q in order]},
                                    'statements at lines %s written in the order %s' % (
                                        ', '.join(str(stmts[q].line) for q in slots),
                                        ', '.join(str(stmts[q].line) for q in order)), cls, new, fn.sy))
    # movecall
    for j in real:
        if not _is_callstmt(stmts[j], segs[j]) or any(p[2] in fn.labels for t in segs[j] for p in t.keys()):
            continue
        for step in (1, -1):
            passed, q = [], j + step
            while 0 <= q < len(segs) and len(passed) < 2:
                if stmts[q].marker:
                    q += step
                    continue
                if stmts[q].control or not (stmts[q].simple or _is_callstmt(stmts[q], segs[q])) or \
                        any(p[2] in fn.labels for t in segs[q] for p in t.keys()):
                    break
                passed.append(q)
                c, why = SW.verdict(stmts[j], [stmts[x] for x in passed])
                if c == 'illegal':
                    break
                a0, a1 = span(j)
                if step == 1:
                    e1 = span(q)[1]
                    new = ex[:a0] + ex[a1:e1] + ex[a0:a1] + ex[e1:]
                else:
                    b0 = span(q)[0]
                    new = ex[:b0] + ex[a0:a1] + ex[b0:a0] + ex[a1:]
                if new not in seen:
                    seen.add(new)
                    out.append(Edit('movecall', {'line': stmts[j].line, 'to': stmts[q].line, 'n': len(passed)},
                                    'call statement at line %d (`%s`) moved %s past %d statement(s) to %s line %d' % (
                                        stmts[j].line, ctx.srcline(stmts[j].line), 'down' if step == 1 else 'up',
                                        len(passed), 'after' if step == 1 else 'before', stmts[q].line),
                                    'legal' if c == 'legal' else 'nh', new, fn.sy))
                q += step
    return out


def _swap_keys_sy(fn, a, b):
    ra, rb = fn.rec[a], fn.rec[b]
    na = M.rec_with(ra, fn.sy, {KEY_I: IL.enc('K', b)})
    nb = M.rec_with(rb, fn.sy, {KEY_I: IL.enc('K', a)})
    parts = sorted([(ra.off, ra.end, na), (rb.off, rb.end, nb)])
    out, p = [], 0
    for o, e, by in parts:
        out += [fn.sy[p:o], by]
        p = e
    out.append(fn.sy[p:])
    return b''.join(out)


def e22_decl(ctx):
    """declaration order (probe5 prDa..prDd): the front end numbers locals in declaration order; the record order and
    the tokens do not change, only the two keys. keyswap: two locals neighbouring in key order exchange keys (`int b;
    int a;` for `int a; int b;`) [legal]; declinit: two neighbouring statements that are the initialised declarations
    of two locals swapped together with the keys (`int b = Y; int a = X;`, prDa -> prDb) [ilsweep verdict class]"""
    fn = ctx.fn
    out = []
    loc = sorted(k for k in fn.rec if fn.rec[k].kind == 1 and fn.rec[k].f.get('class') == 1 and k in fn.occ)
    for x in range(len(loc) - 1):
        a, b = loc[x], loc[x + 1]
        if fn.rec[a].f.get('level') != fn.rec[b].f.get('level'):
            continue
        out.append(Edit('keyswap', {'a': fn.name(a), 'b': fn.name(b)}, 'locals %s and %s declared in the other order '
                        '(front-end keys exchanged)' % (fn.name(a), fn.name(b)), 'legal', remap_ex(fn, {a: b, b: a}),
                        _swap_keys_sy(fn, a, b)))
    stmts, segs, first = _segidx(fn)
    real = [j for j in range(len(segs)) if not stmts[j].marker]
    for n in range(len(real) - 1):
        i, j = real[n], real[n + 1]
        if not (stmts[i].simple and stmts[j].simple) or not all(stmts[q].marker for q in range(i + 1, j)):
            continue
        ka = fn.toks[fn.body_start(first[i], first[i] + len(segs[i]))]
        kb = fn.toks[fn.body_start(first[j], first[j] + len(segs[j]))]
        if ka.op != SYM or kb.op != SYM or not ka.keys() or not kb.keys():
            continue
        a, b = ka.keys()[0][2], kb.keys()[0][2]
        if a == b or a not in fn.rec or b not in fn.rec or not (fn.plain_local(a) and fn.plain_local(b)):
            continue
        ia, ib = fn.body_start(first[i], first[i] + len(segs[i])), fn.body_start(first[j], first[j] + len(segs[j]))
        if fn.occ[a][0] != ia or fn.occ[b][0] != ib or fn.rec[a].f.get('level') != fn.rec[b].f.get('level'):
            continue
        c = _perm_class(stmts, [j, i])
        if c is None:
            continue
        a0, a1 = segs[i][0].off, segs[i][-1].end
        b0, b1 = segs[j][0].off, segs[j][-1].end
        ex1 = fn.ex[:a0] + fn.ex[b0:b1] + fn.ex[a1:b0] + fn.ex[a0:a1] + fn.ex[b1:]
        f1 = Fn(ex1, fn.sy, fn.tb, fn.unit)
        out.append(Edit('declinit', {'line': stmts[i].line, 'a': fn.name(a), 'b': fn.name(b)},
                        'initialised declarations of %s (line %d) and %s (line %d) written in the other order' % (
                            fn.name(a), stmts[i].line, fn.name(b), stmts[j].line), c, remap_ex(f1, {a: b, b: a}),
                        _swap_keys_sy(fn, a, b)))
    return out


def _store_parts(fn, b, e):
    """statement b..e-1 = `TARGET VALUE op_32 T assign` -> (value start, op_32 bytes) or None"""
    if fn.toks[e - 1].op != ASSIGN or fn.toks[e - 2].op != 0x32:
        return None
    ss = stmt_starts(fn, b, e)
    if ss is None or ss.get(e - 2) != b:
        return None
    vs = ss.get(e - 3)
    if vs is None or vs <= b:
        return None
    return vs, fn.ex[fn.toks[e - 2].off:fn.toks[e - 2].end]


def e23_chain(ctx):
    """chain: `b = c; a = c;` or `b = c; a = b;` (neighbouring statements, same store type) -> `a = b = c;` (probe5
    prXa/prXb/prXc, prXd..prXh: `TARGET_a TARGET_b C op_32 T op_32 T assign`) [legal when C is pure and a's address
    does not read b, nh when a store through memory is involved]; unchain: the reverse (`b = c; a = b;` when b is a
    plain local, else `a = c`) [same classes]"""
    fn = ctx.fn
    toks = fn.toks
    out = []
    segs = stmts_in(fn, 0, len(toks))
    memtgt = lambda lo, hi: not (hi - lo == 1 and toks[lo].op == SYM and fn.plain_local(toks[lo].keys()[0][2]))  # noqa
    for n in range(len(segs) - 1):
        (b1, e1), (b2, e2) = segs[n], segs[n + 1]
        if any(toks[k].op != PRAGMA for k in range(e1, b2)):
            continue
        p1, p2 = _store_parts(fn, b1, e1), _store_parts(fn, b2, e2)
        if not p1 or not p2 or p1[1] != p2[1]:
            continue
        v1, v2 = p1[0], p2[0]
        c1 = nopragma(fn, v1, e1 - 2)
        c2 = nopragma(fn, v2, e2 - 2)
        t1 = nopragma(fn, b1, v1)
        t2 = nopragma(fn, b2, v2)
        if not fn.pure(v1, e1 - 2) or not all(toks[k].op in PURE or toks[k].op == PRAGMA for k in range(b2, v2)):
            continue
        same = c1 == c2
        viab = (memtgt(b1, v1) is False and e2 - 2 - v2 == 2 and toks[v2].op == SYM and
                toks[v2].keys()[0][2] == toks[b1].keys()[0][2] and toks[v2 + 1].op == 0x30)
        if not (same or viab):
            continue
        k1 = set(p[2] for k in range(b1, v1) for p in toks[k].keys())
        if same and any(p[2] in k1 for k in range(v1, e1 - 2) for p in toks[k].keys()):
            continue        # `b = b + 1; a = b + 1;` is not `a = b = b + 1`
        reads_b = any(p[2] in k1 for k in range(b2, v2) for p in toks[k].keys())
        cls = 'legal'
        if reads_b or (memtgt(b1, v1) and (memtgt(b2, v2) or any(toks[k].op in LOADS for k in range(v1, e1 - 2)))):
            cls = 'nh'
        new = t2 + t1 + c1 + p1[1] + p2[1] + bytes([ASSIGN])
        ex = rebuild_ex(fn, {(b1, e2): line_tok(fn, b1) + new})
        out.append(Edit('chain', {'line': fn.line(b1)}, 'lines %d, %d: two stores of one value written as one '
                        'chained assignment `a = b = c`' % (fn.line(b1), fn.line(b2)), cls, ex, fn.sy))
    for b, e in segs:
        if e - b < 5 or toks[e - 1].op != ASSIGN or toks[e - 2].op != 0x32 or toks[e - 3].op != 0x32:
            continue
        ss = stmt_starts(fn, b, e)
        if ss is None or ss.get(e - 2) != b:
            continue
        i1 = ss.get(e - 3)
        vs = ss.get(e - 4)
        if i1 is None or vs is None or not b < i1 < vs:
            continue
        if fn.ex[toks[e - 2].off:toks[e - 2].end] != fn.ex[toks[e - 3].off:toks[e - 3].end]:
            continue
        if not fn.pure(vs, e - 3) or not all(toks[k].op in PURE or toks[k].op == PRAGMA for k in range(b, vs)):
            continue
        op32 = fn.ex[toks[e - 2].off:toks[e - 2].end]
        t2, t1, c = nopragma(fn, b, i1), nopragma(fn, i1, vs), nopragma(fn, vs, e - 3)
        lt = line_tok(fn, b)
        k1 = set(p[2] for k in range(i1, vs) for p in toks[k].keys())
        cls = 'nh' if any(p[2] in k1 for k in range(b, i1) for p in toks[k].keys()) or \
            (memtgt(i1, vs) and memtgt(b, i1)) else 'legal'
        # the value reads b: only `b = c; a = b;` keeps the meaning
        reads_b1 = any(p[2] in k1 for k in range(vs, e - 3) for p in toks[k].keys())
        vals = [] if reads_b1 else [('copy of the value', c)]
        if not memtgt(i1, vs):
            vals.append(('read of the first target', t1 + bytes([0x30]) + op32[1:]))
        for what, v in vals:
            ex = rebuild_ex(fn, {(b, e): t1 + c + op32 + bytes([ASSIGN]) + lt + t2 + v + op32 + bytes([ASSIGN])})
            out.append(Edit('unchain', {'line': fn.line(b), 'v': what}, 'line %d (`%s`): `a = b = c` written as two '
                            'stores (the second a %s)' % (fn.line(b), ctx.srcline(fn.line(b)), what), cls, ex, fn.sy))
    return out


CMPOPS = set(range(0x1f, 0x25))


def _cond_regions(fn):
    """[(start, cj index)]: condition operands, each ending at a conditional jump, starting after the previous
    block open / label / conditional jump / statement end (pragmas skipped)"""
    out, cur = [], None
    for i, t in enumerate(fn.toks):
        if t.op == PRAGMA:
            continue
        if t.op in (LABEL, BOPEN, BCLOSE, 0x3a, ASSIGN, 0x41):
            cur = None
            continue
        if cur is None:
            cur = i
        if t.op in CJ:
            out.append((cur, i))
            cur = None
    return out


def _safe_operand(fn, lo, hi):
    """'legal' if the operand only reads plain variables / this->members / constants (no call, no store, no
    dereference of a pointer other than this), 'nh' otherwise"""
    toks = fn.toks
    for k in range(lo, hi):
        op = toks[k].op
        if op == PRAGMA:
            continue
        if op not in PURE and op not in CMPOPS or op in (0x05, 0x06):
            return 'nh'         # also / and %: the other operand may guard a zero divisor
        if op == 0x30:
            pv = k - 1
            if toks[pv].op == SYM:
                continue
            s = fn.sub_start(k - 1)
            if s is None or toks[s].op != SYM or fn.name(toks[s].keys()[0][2]) != 'this' or \
                    toks[s + 1].op != 0x5a or any(toks[q].op == 0x30 for q in range(s, k)):
                return 'nh'
    return 'legal'


def e24_cond(ctx):
    """condswap: the two operands of `a && b` / `a || b` exchanged (probe5 prCa/prCb, prCc/prCd, prCe/prCf, loop
    condition prCg/prCh). Two neighbouring condition operands X (jump jx to Lx) and Y (jump jy to Ly): same target ->
    X and Y change places with their jumps; Lx the label right after Y's jump (`||`, or `&&` inside `||`) -> Y with
    the inverse jump to Lx, then X with the inverse jump to Ly (Ly reached iff !jx && jy, both ways) [legal when both
    operands only read plain variables / this members / constants; nh otherwise (a call, a store, or a dereference
    the first operand may guard)]"""
    fn = ctx.fn
    toks = fn.toks
    out = []
    regs = _cond_regions(fn)
    for n in range(len(regs) - 1):
        (xa, xj), (ya, yj) = regs[n], regs[n + 1]
        if any(toks[k].op != PRAGMA for k in range(xj + 1, ya)):
            continue
        tx, ty = toks[xj], toks[yj]
        if not tx.keys() or not ty.keys():
            continue
        lx, ly = tx.keys()[0][2], ty.keys()[0][2]
        cls = 'legal' if _safe_operand(fn, xa, xj) == 'legal' and _safe_operand(fn, ya, yj) == 'legal' else 'nh'
        X, Y = nopragma(fn, xa, xj), nopragma(fn, ya, yj)
        jx, jy = fn.ex[tx.off:tx.end], fn.ex[ty.off:ty.end]
        if lx == ly:
            new = Y + jy + X + jx
        else:
            k = yj + 1
            while k < len(toks) and toks[k].op == PRAGMA:
                k += 1
            if k >= len(toks) or toks[k].op != LABEL or toks[k].keys()[0][2] != lx:
                continue
            flip = lambda t, key: bytes([0x39 if t.op == 0x38 else 0x38]) + IL.enc('K', key)   # noqa: E731
            if len(jx) != 1 + len(IL.enc('K', lx)) or len(jy) != 1 + len(IL.enc('K', ly)):
                continue
            new = Y + flip(ty, lx) + X + flip(tx, ly)
        ex = rebuild_ex(fn, {(xa, yj + 1): line_tok(fn, xa) + new})
        ln = fn.line(xa)
        out.append(Edit('condswap', {'line': ln}, 'line %d (`%s`): the two operands of the compound condition '
                        'exchanged' % (ln, ctx.srcline(ln)), cls, ex, fn.sy))
    return out


COMMOPS = {0x02, 0x04, 0x0b, 0x0c, 0x0d}


def e25_commute(ctx):
    """commute+: commutative operand swap that E6 (regscreen_il) does not offer: `|` `^` (0x0c 0x0d, probe5
    prFc/prFd) and + * & with an operand holding a call (prFa/prFb; E6's arity walk stops at a call) [legal when at
    most one operand has a call / effect, nh otherwise (the calls change order)]"""
    fn = ctx.fn
    toks = fn.toks
    out = []
    runs = stmts_in(fn, 0, len(toks)) + [(a, j + 1) for a, j in _cond_regions(fn)]
    seen = set()
    for b, e in runs:
        ss = stmt_starts(fn, b, e)
        if ss is None:
            continue
        for i in range(b, e):
            op = toks[i].op
            if op not in COMMOPS:
                continue
            rs = ss.get(i - 1)
            if rs is None:
                continue
            k = rs - 1
            while k >= b and toks[k].op == PRAGMA:
                k -= 1
            ls = ss.get(k)
            if ls is None:
                continue
            hasc = lambda lo, hi: any(toks[q].op in SIDE or toks[q].op == 0x3e for q in range(lo, hi))  # noqa
            cl, cr = hasc(ls, rs), hasc(rs, i)
            # a memory read on the other side of a call: the call may change it
            def own(k):      # a local or parameter whose address is not taken: a call cannot change it
                r = fn.rec.get(k)
                return r is not None and r.kind == 1 and not r.f.get('flags', 0) & 0x2000
            memrd = lambda lo, hi: any(toks[q].op in LOADS and not (toks[q - 1].op == SYM and toks[q - 1].keys() and  # noqa
                                       own(toks[q - 1].keys()[0][2])) for q in range(lo, hi))
            if op not in (0x0c, 0x0d) and not (cl or cr):
                continue        # E6 commute covers it
            A = fn.ex[toks[ls].off:toks[rs].off]
            B = fn.ex[toks[rs].off:toks[i].off]
            if A == B:
                continue
            ex = fn.ex[:toks[ls].off] + B + A + fn.ex[toks[i].off:]
            if ex in seen:
                continue
            seen.add(ex)
            ln = fn.line(i)
            nh = (cl and cr) or (cl and memrd(rs, i)) or (cr and memrd(ls, rs))
            out.append(Edit('commute+', {'line': ln, 'op': op}, 'line %d (`%s`): operands of %s exchanged' % (
                ln, ctx.srcline(ln), SRCOP.get(op, 'op%x' % op)), 'nh' if nh else 'legal', ex, fn.sy))
    return out


# ---------------------------------------------------------------- res1 (2026-11-28, notes/workers/res1.md)
# Shapes measured on captures (res1 probes): float constant = 0x33 86 aa + 12-byte extended (0.0 = 10 zero bytes +
# 04 00); int constant = 0x33 86 41 + V; the store conversion op_32 86 41 (int) / 86 45 (float). `if (x == 0)`
# = `x; const 0; op_1f; jtrue K` where `if (!x)` = `x; op_39 K` (same label). An assignment used as a value,
# `t.x * (s = m)`, = `sym s; E; op_32 T; op_59` in place of the read `sym s; load T`.
TY_INT, TY_FLT = bytes([0x86, 0x41]), bytes([0x86, 0x45])
CONST_I0 = bytes([0x33, 0x86, 0x41]) + IL.enc('V', 0)
CONST_F0 = bytes([0x33, 0x86, 0xaa]) + bytes(10) + bytes([0x04, 0x00])
CMPOPS = set(range(0x1a, 0x20))


def _zero_kind(fn, i):
    """'i' / 'f' when token i is an int / float constant 0, else None"""
    b = fn.tb_(i)
    if b == CONST_I0:
        return 'i'
    if b == CONST_F0:
        return 'f'
    return None


def e27_consttype(ctx):
    """consttype: a stored constant 0 changes type, int <-> float (`m = 0.0f` <-> `*(int*) &m = 0`; the stored bits
    are equal). CONST-REG residue: c2 gives an int 0 store the register that holds 0 (G16 web) and a float 0.0 store
    an immediate, or the reverse (0x4011b0, 0x501460) [legal: bit-identical store]"""
    fn = ctx.fn
    out = []
    for s0, s1 in fn.segments():
        if s1 - s0 < 3 or fn.toks[s1 - 1].op != ASSIGN or fn.toks[s1 - 2].op != 0x32:
            continue
        z = _zero_kind(fn, s1 - 3)
        cv = fn.tb_(s1 - 2)[1:]
        if z is None or (z == 'i' and cv != TY_INT) or (z == 'f' and cv != TY_FLT):
            continue
        nb = (CONST_F0 + bytes([0x32]) + TY_FLT) if z == 'i' else (CONST_I0 + bytes([0x32]) + TY_INT)
        ex = rebuild_ex(fn, {(s1 - 3, s1 - 1): nb})
        ln = fn.line(s1 - 1)
        out.append(Edit('consttype', {'line': ln, 'to': 'float' if z == 'i' else 'int'},
                        'line %d (`%s`): the stored 0 as %s' % (ln, ctx.srcline(ln), 'a float 0.0f' if z == 'i'
                                                                else 'an int 0 (`*(int*) &m = 0`)'),
                        'legal', ex, fn.sy))
    return out


def e28_constweb(ctx):
    """cmpzero: `if (!x)` (op_39) <-> `if (x == 0)` (const 0, op_1f, jtrue) [legal];
    constlocal: one int constant 0 used by a store / compare / call argument -> a read of a new local `int z = 0;`
    defined before the statement (which constant web the use joins: literal vs shared zero local) [legal];
    constlocal*: every such use in the function reads ONE zero local defined before the first of them [legal]"""
    fn = ctx.fn
    toks = fn.toks
    out = []
    for i, t in enumerate(toks):
        if t.op == 0x39 and t.keys() and i > 0 and toks[i - 1].op != PRAGMA:
            ex = rebuild_ex(fn, {(i, i + 1): CONST_I0 + bytes([0x1f, 0x38]) + fn.ex[t.off + 1:t.end]})
            ln = fn.line(i)
            out.append(Edit('cmpzero', {'line': ln, 'dir': 'explicit'}, 'line %d (`%s`): `!x` test as `x == 0`' % (
                ln, ctx.srcline(ln)), 'legal', ex, fn.sy))
        if (t.op == 0x38 and t.keys() and i >= 2 and toks[i - 1].op == 0x1f and toks[i - 1].end - toks[i - 1].off == 1
                and _zero_kind(fn, i - 2) == 'i'):
            ex = rebuild_ex(fn, {(i - 2, i + 1): bytes([0x39]) + fn.ex[t.off + 1:t.end]})
            ln = fn.line(i)
            out.append(Edit('cmpzero', {'line': ln, 'dir': 'implicit'}, 'line %d (`%s`): `x == 0` test as `!x`' % (
                ln, ctx.srcline(ln)), 'legal', ex, fn.sy))
    # constant-0 value uses
    uses = []
    for i in range(len(toks) - 1):
        if _zero_kind(fn, i) != 'i':
            continue
        nx = toks[i + 1].op
        if nx == 0x32 or nx in CMPOPS or nx == 0x55 or (nx == 0x33 and False):
            uses.append(i)
    like = next((k for k, rr in fn.rec.items() if rr.kind == 1 and rr.f['class'] == 1 and rr.f['type'] == 0x601 and
                 rr.f['size'] == 4), None)
    if like is None and TY_INT not in ctx.templates:
        return out
    ln_tok = next((t for t in toks if t.op == PRAGMA and t.sub == 1), None)
    segs = fn.segments()

    def seg_start(i):
        for s0, s1 in segs:
            if s0 <= i < s1:
                return s0, fn.body_start(s0, s1)
        return None, None
    def one(sel, kind, fresh):
        s0, b = seg_start(sel[0])
        if s0 is None or b > sel[0] or toks[s0].op != PRAGMA:
            return None
        level = max(fn.depth[b] - 1, 1)
        nk, rb = new_record(ctx, like, level, TY_INT, name='zero')
        sym = bytes([SYM]) + IL.enc('K', nk)
        lt = fn.ex[toks[s0].off:toks[s0].end] if toks[s0].sub == 1 else fn.ex[ln_tok.off:ln_tok.end]
        ins = sym + CONST_I0 + bytes([0x32]) + TY_INT + bytes([ASSIGN]) + lt + lt
        repl = {(b, b): ins}
        for u in sel:
            if u <= b:
                return None
            repl[(u, u + 1)] = sym + bytes([0x30]) + TY_INT
        ex = rebuild_ex(fn, repl)
        sy = insert_rec(fn, rb, level)
        ln = fn.line(sel[0])
        return Edit(kind, {'line': ln, 'n': len(sel)}, '%s: `int zero = 0;` before line %d (`%s`), %d use(s) of 0 read '
                    'it' % (kind, ln, ctx.srcline(ln), len(sel)), 'legal', ex, sy)
    for u in uses:
        e = one([u], 'constlocal', ctx.fresh)
        if e is not None:
            out.append(e)
    if len(uses) > 1:
        e = one(uses, 'constlocal*', ctx.fresh)
        if e is not None and fn.depth[uses[0]] == min(fn.depth[u] for u in uses):
            out.append(e)
    return out


def e26_embed(ctx):
    """embed: `L = E; ... L ...` (a plain definition of a local, E pure, then the next statement's first read of L
    with a pure prefix) -> `... (L = E) ...` (x87 operand rank: the assignment's value stays on the FPU stack and is
    duplicated, `fld [m]; fld st(0); fmul [y]`, where a read of the register local gives `fld [y]; fmul st(1)`;
    0x48c540 = 100) [legal]; unembed the reverse [legal when the statement's prefix is pure]"""
    fn = ctx.fn
    toks = fn.toks
    out = []
    segs = [s for s in fn.segments()]
    for n, (s0, s1) in enumerate(segs):
        b = fn.body_start(s0, s1)
        if b >= s1 - 3 or toks[s1 - 1].op != ASSIGN or toks[s1 - 2].op != 0x32 or toks[b].op != SYM:
            continue
        ks = toks[b].keys()
        if not ks or ks[0][2] not in fn.rec or fn.rec[ks[0][2]].kind != 1:
            continue
        L = ks[0][2]
        if fn.sub_start(s1 - 3) != b + 1 or not fn.pure(b + 1, s1 - 2):
            continue
        if any(L in [p[2] for p in toks[k].keys()] for k in range(b + 1, s1 - 2)):
            continue
        # the next statement (skip line-mark-only segments)
        m = n + 1
        while m < len(segs) and fn.body_start(*segs[m]) >= segs[m][1] and toks[segs[m][0]].op == PRAGMA:
            m += 1
        if m >= len(segs):
            continue
        t0, t1 = segs[m]
        tb = fn.body_start(t0, t1)
        if toks[t0].op != PRAGMA or tb >= t1:
            continue
        r = next((k for k in range(tb, t1 - 1) if toks[k].op == SYM and toks[k].keys() and toks[k].keys()[0][2] == L),
                 None)
        if r is None or toks[r + 1].op != 0x30 or not stmt_prefix_pure(fn, tb, r):
            continue
        if fn.ex[toks[r + 1].off + 1:toks[r + 1].end] != fn.ex[toks[s1 - 2].off + 1:toks[s1 - 2].end]:
            continue
        val = fn.ex[toks[b].off:toks[s1 - 2].end] + bytes([0x59])
        ex = rebuild_ex(fn, {(b, s1): b'', (r, r + 2): val})
        ln = fn.line(r)
        out.append(Edit('embed', {'line': ln, 'name': fn.name(L)}, 'line %d (`%s`): the definition of %s on the line '
                        'before moved into its first read: `(%s = ...)`' % (ln, ctx.srcline(ln), fn.name(L), fn.name(L)),
                        'legal', ex, fn.sy))
    for i, t in enumerate(toks):
        if t.op != 0x59 or i < 3 or toks[i - 1].op != 0x32:
            continue
        lo = fn.sub_start(i - 2)
        if lo is None or lo < 1 or toks[lo - 1].op != SYM or not fn.pure(lo, i - 1):
            continue
        s = fn.seg_of(i)
        if s is None or toks[s[0]].op != PRAGMA:
            continue
        b = fn.body_start(*s)
        if not stmt_prefix_pure(fn, b, lo - 1):
            continue
        sym = fn.ex[toks[lo - 1].off:toks[lo - 1].end]
        ty = fn.ex[toks[i - 1].off + 1:toks[i - 1].end]
        lt = fn.ex[toks[s[0]].off:toks[s[0]].end]
        ins = fn.ex[toks[lo - 1].off:toks[i - 1].end] + bytes([ASSIGN]) + lt + lt
        ex = rebuild_ex(fn, {(b, b): ins, (lo - 1, i + 1): sym + bytes([0x30]) + ty})
        ln = fn.line(i)
        out.append(Edit('unembed', {'line': ln}, 'line %d (`%s`): an assignment used as a value split out before the '
                        'statement' % (ln, ctx.srcline(ln)), 'legal', ex, fn.sy))
    return out


KINDS = {'merge': e1_merge, 'split': e2_split, 'name': e3_name, 'unname': e4_unname, 'move': e5_move,
         'swap': e6_swap, 'dupread': e7_dup, 'opassign': e11_opassign, 'ptrwalk': e12_ptrwalk, 'call': e13_call,
         'tail': e14_tail, 'block': e15_block, 'else': e15_else, 'loop': e15_loop, 'case': e16_case, 'param': e17_param,
         'into': e20_into, 'perm': e21_perm, 'decl': e22_decl, 'chain': e23_chain, 'cond': e24_cond,
         'commute': e25_commute, 'embed': e26_embed, 'consttype': e27_consttype, 'constweb': e28_constweb}


def e29_lmerge(ctx):
    """E29 lmerge (res5): merge of two locals whose live ranges are disjoint by IL liveness (tools/ilmerge_live.py)"""
    import ilmerge_live as LM
    LM.bind(sys.modules[__name__])
    return LM.e29_lmerge(ctx)


KINDS['lmerge'] = e29_lmerge
KIND_E = {'merge': 'E1', 'merge*': 'E1', 'split': 'E2', 'name': 'E3', 'unname': 'E4', 'movestmt': 'E5',
          'swapstmt': 'E5', 'movexblk': 'E5', 'commute': 'E6', 'reassoc': 'E6', 'cmpswap': 'E6', 'dupread': 'E7',
          'reuse': 'E7', 'keyshift': 'E9', 'ptrint': 'E10',
          'opassign': 'E11', 'opjoin': 'E11', 'opsplit': 'E11', 'opsplit*': 'E11', 'opmerge': 'E11', 'ptrwalk': 'E12', 'ptrwalk+': 'E12',
          'callname': 'E13', 'callunname': 'E13', 'copy': 'E13', 'uncopy': 'E13', 'tailonce': 'E14',
          'taildup': 'E14', 'guard': 'E15', 'unguard': 'E15', 'armswap': 'E15', 'elsewrap': 'E15',
          'elseunwrap': 'E15', 'for2while': 'E15', 'while2for': 'E15',
          'caseswap': 'E16', 'caseshare': 'E16', 'casedup': 'E16', 'paramcopy': 'E17',
          'callinto': 'E20', 'nameinto': 'E20', 'stmtperm': 'E21', 'movecall': 'E21', 'keyswap': 'E22',
          'declinit': 'E22', 'chain': 'E23', 'unchain': 'E23', 'condswap': 'E24', 'commute+': 'E25',
          'embed': 'E26', 'unembed': 'E26', 'consttype': 'E27', 'cmpzero': 'E28', 'constlocal': 'E28',
          'constlocal*': 'E28'}
ORDER = ['merge', 'dupread', 'name', 'unname', 'split', 'opassign', 'call', 'ptrwalk', 'tail', 'block', 'else',
         'loop', 'case', 'param', 'into', 'chain', 'cond', 'decl', 'commute', 'embed', 'consttype', 'constweb', 'swap',
         'move', 'perm']


ADDREC = {'name', 'callname', 'split', 'copy', 'ptrwalk+', 'paramcopy', 'constlocal', 'constlocal*'}     # edits that add a local record


def unnatural(e):
    """preference penalty among equal hits: one variable reused for two different named values, a context shift,
    a type edit, a move across control, a pure copy of a local"""
    if e.kind in ('merge', 'lmerge') and len(set(e.params.get('names', []))) > 1:
        return 1
    if e.kind in ('callinto', 'nameinto') and e.params.get('reads'):
        return 1        # a variable that holds another value elsewhere reused for this one
    return {'movexblk': 1, 'reassoc': 1, 'cmpswap': 1, 'copy': 1, 'ptrwalk+': 1, 'paramcopy': 1}.get(e.kind, 0)


KPRI = {'merge*': 0, 'merge': 0, 'dupread': 1, 'reuse': 1, 'name': 1, 'unname': 1, 'split': 2, 'swapstmt': 3,
        'movestmt': 3, 'commute': 4, 'reassoc': 4, 'cmpswap': 4, 'movexblk': 5, 'keyshift': 6, 'ptrint': 7,
        'opassign': 1, 'opjoin': 1, 'opsplit': 1, 'opsplit*': 1, 'opmerge': 1, 'callname': 1, 'callunname': 1, 'copy': 2,
        'uncopy': 1, 'ptrwalk': 2, 'ptrwalk+': 2, 'tailonce': 2, 'taildup': 2, 'guard': 2, 'unguard': 2, 'armswap': 2,
        'elsewrap': 2, 'elseunwrap': 2, 'for2while': 2, 'while2for': 2,
        'caseswap': 2, 'caseshare': 2, 'casedup': 2, 'paramcopy': 1,
        'callinto': 1, 'nameinto': 1, 'stmtperm': 3, 'movecall': 3, 'keyswap': 2, 'declinit': 3, 'chain': 2,
        'unchain': 2, 'condswap': 2, 'commute+': 4, 'embed': 2, 'unembed': 2, 'consttype': 3, 'cmpzero': 2,
        'constlocal': 3, 'constlocal*': 3}
KPRI['lmerge'] = 0
KIND_E['lmerge'] = 'E29'
ORDER.insert(1, 'lmerge')
KPRI['keyswap'] = 4     # changes code often, gained on no order row (deep3-d passes 1/2): after the structural kinds


def e30_unnameall(ctx):
    """E30 unnameall (fx2 LP4 / fx6): a local defined once by a pure expression and read 2+ times is removed and its
    expression written at EVERY read (E4 does one read, E7 keeps the local). TWINS (locals with the same name and
    the same defining expression text, e.g. one per loop) are also removed together in one edit, and all candidates
    of the function at once: each twin alone can score below the base (0x403bf0)."""
    fn = ctx.fn
    out = []
    cand = {}
    for key in list(fn.occ):
        if not fn.plain_local(key):
            continue
        d = fn.simple_def(key)
        if d is None:
            continue
        s0, sb, elo, ehi, a = d
        reads = [i for i in fn.occ[key] if i != sb]
        if len(reads) < 2 or not fn.pure(elo, ehi) or not all(fn.is_read(i) for i in reads):
            continue
        if ehi - elo == 1 and fn.toks[elo].op == 0x33:
            continue        # a constant
        tconv = fn.ex[fn.toks[ehi].off + 1:fn.toks[ehi].end]
        if any(fn.ex[fn.toks[i + 1].off + 1:fn.toks[i + 1].end] != tconv for i in reads):
            continue
        ekeys = set(p[2] for kk in range(elo, ehi) for p in fn.toks[kk].keys())
        cls = 'legal'
        for i in reads:
            if region_check(fn, a + 1, i, ekeys) != 'legal':
                cls = 'nh'
        ebytes = fn.ex[fn.toks[elo].off:fn.toks[ehi - 1].end]
        repl = {(sb, a + 1): b''}
        for i in reads:
            repl[(i, i + 2)] = ebytes
        cand[key] = (repl, cls, fn.rec[key].f['name'], fn.expr_text(elo, ehi), fn.line(sb), len(reads))

    def make(keys, what):
        repl = {}
        for k in keys:
            repl.update(cand[k][0])
        try:
            ex = rebuild_ex(fn, repl)
        except IL.FormatError:
            return                  # one local's expression reads another of the group
        sy = fn.sy
        for k in sorted(keys, key=lambda k: -fn.rec[k].off):
            r = fn.rec[k]
            sy = sy[:r.off] + sy[r.end:]
        cls = 'legal' if all(cand[k][1] == 'legal' for k in keys) else 'nh'
        desc = '; '.join('%s (line %d, `%s`) = %s at its %d reads' % (
            cand[k][2], cand[k][4], ctx.srcline(cand[k][4]), cand[k][3], cand[k][5]) for k in keys)
        out.append(Edit('unnameall', {'locals': [cand[k][2] for k in keys], 'lines': [cand[k][4] for k in keys],
                                      'line': cand[keys[0]][4], 'group': what},
                        '%s removed, the expression written at every read: %s' % (
                            'local' if len(keys) == 1 else '%d locals (%s)' % (len(keys), what), desc), cls, ex, sy))
    order = sorted(cand, key=lambda k: cand[k][4])
    twins, byname = {}, {}
    for k in order:
        make([k], 'single')
        twins.setdefault((cand[k][2], cand[k][3]), []).append(k)
        byname.setdefault(cand[k][2], []).append(k)
    done = []
    for ks in twins.values():
        if len(ks) > 1:
            make(ks, 'twins')
            done.append(ks)
    for ks in byname.values():
        if len(ks) > 1 and ks not in done:
            make(ks, 'same name')
            done.append(ks)
    if len(order) > 1 and order not in done:
        make(order, 'all')
    return out


KINDS['unnameall'] = e30_unnameall
KIND_E['unnameall'] = 'E30'
KPRI['unnameall'] = 1
ORDER.insert(ORDER.index('unname') + 1, 'unnameall')


def e31_armsink(ctx, maxk=3):
    """E31 (fx6, rule TM1) armsink: `if (c) { A } else { B } S1; S2;` -> `if (c) { A; S1; S2; } else { B; S1; S2; }`
    for the first 1..maxk plain statements after an if/else join; armhoist = the reverse (the arms' common last
    statements written once after the join). c2 cross-jumps the identical arm tails back into one copy, so the
    BYTES of the statements do not change - but the global allocator ranks the live ranges BEFORE that merge, with
    the statements' references counted in the arm blocks (N_b of the arms) instead of the join block: a value
    referenced only in the arms (`this`) gains priority over the values defined by the sunk statements
    (0x401f80: `this` ebx -> edi, 70.31 -> 100)."""
    fn = ctx.fn
    st = Struct(fn)
    toks = fn.toks
    out = []
    for d in st.ifs():
        if d['b'] is None:
            continue
        o, c, a, ac, b, bc = d['o'], d['c'], d['a'], d['ac'], d['b'], d['bc']
        ln = fn.line(o + 1)
        lend = toks[d['lend']].keys()[0][2]
        if st.jumps_to.get(lend, []) != [d['jend']]:
            continue
        if st.arm_returns(a) is not None or st.arm_returns(b) is not None:
            continue
        alo, ahi, nb = _arm_body(st, a)
        blo, bhi, nbb = _arm_body(st, b)
        # ---- armsink
        pclose = st.match[st.parent[o]] if st.parent.get(o) is not None else len(toks)
        S = []
        k = st.nxt(c + 1)
        for s0, s1 in stmts_in(fn, c + 1, min(pclose, len(toks))):
            if s0 != k or not st.is_stmt((s0, s1)) or len(S) >= maxk:
                break
            S.append((s0, s1))
            k = st.nxt(s1)
        for n in range(1, len(S) + 1):
            body = b''.join(line_tok(fn, s0) + nopragma(fn, s0, s1) for s0, s1 in S[:n])
            bld = Builder(fn, ctx)
            bld.rng(0, ahi)
            bld.x(body)
            bld.rng(ahi, bhi)
            bld.x(body)
            bld.rng(bhi, c + 1)
            bld.rng(S[n - 1][1], len(toks))
            try:
                ex, sy = bld.build()
            except IL.FormatError as _x:
                print("    struct edit failed: %r" % _x) if os.environ.get("ILSOLVE_DEBUG") else None
                continue
            out.append(Edit('armsink', {'line': ln, 'k': n, 'lines': [fn.line(s0) for s0, _ in S[:n]]},
                            'if/else at line %d (`%s`): the %d statement(s) after it (line %s, `%s`) written at the '
                            'end of BOTH arms instead' % (ln, ctx.srcline(ln), n,
                                                          ','.join(str(fn.line(s0)) for s0, _ in S[:n]),
                                                          ctx.srcline(fn.line(S[0][0]))), 'legal', ex, sy))
        # ---- armhoist
        A = [x for x in stmts_in(fn, alo, ahi)]
        B = [x for x in stmts_in(fn, blo, bhi)]
        k = 0
        while k < len(A) and k < len(B) and st.is_stmt(A[-1 - k]) and st.is_stmt(B[-1 - k]) and \
                nopragma(fn, *A[-1 - k]) == nopragma(fn, *B[-1 - k]):
            k += 1
        # the common tail must be the arms' last code (only pragmas up to the inner close)
        if k and (st.nxt(A[-1][1]) != ahi or st.nxt(B[-1][1]) != bhi):
            k = 0
        for n in range(1, k + 1):
            ca, cb = A[-n][0], B[-n][0]
            if any(toks[q].op in (BOPEN, BCLOSE, LABEL) or toks[q].op in CJ or toks[q].op == 0x3a
                   for q in list(range(ca, ahi)) + list(range(cb, bhi))):
                break
            bld = Builder(fn, ctx)
            bld.rng(0, ca)
            bld.rng(ahi, cb)
            bld.rng(bhi, c + 1)
            bld.x(b''.join(line_tok(fn, s0) + nopragma(fn, s0, s1) for s0, s1 in A[-n:]))
            bld.rng(c + 1, len(toks))
            try:
                ex, sy = bld.build()
            except IL.FormatError as _x:
                print("    struct edit failed: %r" % _x) if os.environ.get("ILSOLVE_DEBUG") else None
                continue
            out.append(Edit('armhoist', {'line': ln, 'k': n},
                            'if/else at line %d (`%s`): the last %d statement(s) of both arms (line %d, `%s`) written '
                            'once after the if/else' % (ln, ctx.srcline(ln), n, fn.line(ca), ctx.srcline(fn.line(ca))),
                            'legal', ex, sy))
    return out


KINDS['arms'] = e31_armsink
KIND_E['armsink'] = 'E31'
KIND_E['armhoist'] = 'E31'
KPRI['armsink'] = 2
KPRI['armhoist'] = 2
ORDER.insert(ORDER.index('tail') + 1, 'arms')


def e32_dup59(ctx):
    """E32 dup59 (ng21 / op24, rule G98 DOUBLE-OP59): an op_59 node (the front end's value / paren node: an
    assignment used as a value, a parenthesized float sub-expression) duplicated in place. Two consecutive op_59
    give two 0x162 fp-pseudo nodes; c2 FUN_1073a91f -> FUN_107657b0 bypasses only the second, so the next x87 load
    waits for the first one's 3-cycle latency (0x40c460 99.92 -> 100). Source form: `((expr))`, written as a
    function-like macro that parenthesizes its argument (tag `// match-only DOUBLE-PAREN`) [legal: no code change
    other than scheduling]"""
    fn = ctx.fn
    toks = fn.toks
    out = []
    for i, t in enumerate(toks):
        if t.op != 0x59 or t.end - t.off != 1:
            continue
        ex = rebuild_ex(fn, {(i + 1, i + 1): bytes([0x59])})
        ln = fn.line(i)
        n = 2
        k = i - 1
        while k >= 0 and toks[k].op == 0x59:
            n += 1
            k -= 1
        out.append(Edit('dup59', {'line': ln, 'tok': i, 'n': n}, 'line %d (`%s`): op_59 duplicated (%d in a row): '
                        'one more pair of parentheses around that float sub-expression, `((expr))`' % (
                            ln, ctx.srcline(ln), n), 'legal', ex, fn.sy))
    return out


FLT_TY = (0x45, 0x46, 0xaa)       # float / double / extended-constant type bytes after 0x86


def _isfloat(fn, i, depth=0):
    """True when the IL value ending at token i is a float (light postfix inference; calls are not followed)"""
    if i < 0 or depth > 40:
        return False
    t = fn.toks[i]
    b = fn.tb_(i)
    if t.op in (0x30, 0x33, 0x2c):
        return len(b) >= 3 and b[1] == 0x86 and b[2] in FLT_TY
    if t.op in (0x59, 0x08, 0x02, 0x03, 0x04, 0x05):
        return _isfloat(fn, i - 1, depth + 1)
    return False


def e32_add59(ctx):
    """E32 add59 / add59v (op24): op_59 inserted after a float value that has none = a NEW pair of parentheses
    around a float sub-expression (lab: c1 emits one op_59 per paren layer around ANY float value - expression,
    variable, call - and none for int parens or casts). add59: after a float + - * / or negation, one op_59
    (`(a*b)`) and two (`((a*b))`, a parenthesizing macro); add59v: after a float variable load, one op_59 (`(x)`,
    a macro argument such as SQR(x) ((x)*(x))) [legal: parentheses only]"""
    fn = ctx.fn
    toks = fn.toks
    out = []
    for i, t in enumerate(toks[:-1]):
        if toks[i + 1].op == 0x59 or not _isfloat(fn, i):
            continue
        ln = fn.line(i)
        if t.op in (0x02, 0x03, 0x04, 0x05, 0x08):
            for n in (1, 2):
                ex = rebuild_ex(fn, {(i + 1, i + 1): bytes([0x59]) * n})
                out.append(Edit('add59', {'line': ln, 'tok': i, 'n': n}, 'line %d (`%s`): %s around the float %s '
                                'ending at IL token %d' % (ln, ctx.srcline(ln), 'parentheses' if n == 1 else
                                'double parentheses ((..))', IL.OPN.get(t.op, '?'), i), 'legal', ex, fn.sy))
        elif t.op == 0x30:
            ex = rebuild_ex(fn, {(i + 1, i + 1): bytes([0x59])})
            out.append(Edit('add59v', {'line': ln, 'tok': i}, 'line %d (`%s`): parentheses around the float variable '
                            'read at IL token %d, `(x)`' % (ln, ctx.srcline(ln), i), 'legal', ex, fn.sy))
    return out


KINDS['add59'] = e32_add59
KIND_E['add59'] = 'E32'
KIND_E['add59v'] = 'E32'
KPRI['add59'] = 3
KPRI['add59v'] = 4
ORDER.insert(ORDER.index('embed') + 1, 'add59')
KINDS['dup59'] = e32_dup59
KIND_E['dup59'] = 'E32'
KPRI['dup59'] = 3
ORDER.insert(ORDER.index('embed') + 1, 'dup59')


def e33_killdef(ctx, maxpos=14):
    """E33 killdef (op217; KILLED-DEF-KEY + rule I79): a plain local gets a second, killed definition. c2 emits nothing
    for it, but it moves the tie key, the benefit of a split piece and (killre) the place of the emitted store.
    killinit: `L = 0;` before an earlier statement of the same straight-line run as a definition D of L, no reference
              of L in between (`T x = 0; ...; x = E;`)                                             [legal]
    killre:   D (constant value) repeated at a later statement of its run, before any reference of L: the copy is the
              emitted store and D is the killed one (fab12 0x50a8b0: `int bit = 1; ...; for (bit = 1, ..)`) [legal]
    killtop:  `L = 0;` at the head of the function for a local whose first definition is in a later block
              (initialised at a function-scope declaration)                         [nh: L must be dead there]"""
    fn = ctx.fn
    toks = fn.toks
    out = []
    segs = fn.segments()
    body = [fn.body_start(*s) for s in segs]
    ends = JUMPS | {0x38, 0x39}

    def kind(n):
        s0, s1 = segs[n]
        if toks[s0].op in (BOPEN, BCLOSE) or body[n] >= s1:
            return 'skip'                       # scope marks and bare line marks do not end a basic block
        if toks[s0].op == LABEL or any(toks[k].op in ends for k in range(s0, s1)):
            return 'end'
        return 'stmt'

    def keys_in(n):
        return {p[2] for k in range(*segs[n]) for p in toks[k].keys()}

    def zero_for(a):
        """constant 0 + conversion for the type the assign at a stores, or None (struct copies, unknown types)"""
        if toks[a - 1].op != 0x32:
            return None
        cv = fn.tb_(a - 1)[1:]
        if len(cv) != 2 or cv[0] != 0x86:
            return None
        if cv == TY_FLT:
            return CONST_F0 + bytes([0x32]) + cv
        if cv[1] & 0xf in (1, 2, 3):            # int / unsigned / pointer of 4 bytes
            return CONST_I0 + bytes([0x32]) + cv
        return None

    def mark(n):
        return line_tok(fn, body[n])

    firststmt = next((n for n in range(len(segs)) if kind(n) == 'stmt'), None)
    topped = set()
    for n in range(len(segs)):
        s0, s1 = segs[n]
        b = body[n]
        if b >= s1 or toks[b].op != SYM or not toks[b].keys() or toks[s1 - 1].op != ASSIGN:
            continue
        key = toks[b].keys()[0][2]
        if not fn.plain_local(key) or not whole_def(fn, b, s1 - 1, key):
            continue
        z = zero_for(s1 - 1)
        ln, nm = fn.line(b), fn.name(key)
        sym = fn.tb_(b)
        if z is not None:
            q, cnt, hit_end = n - 1, 0, False
            while q >= 0 and cnt < maxpos:
                kq = kind(q)
                if kq == 'end' or key in keys_in(q):
                    hit_end = True
                    break
                if kq == 'stmt':
                    cnt += 1
                    ins = mark(q) + sym + z + bytes([ASSIGN])
                    ex = rebuild_ex(fn, {(segs[q][0], segs[q][0]): ins})
                    out.append(Edit('killinit', {'local': nm, 'def_line': ln, 'before_line': fn.line(body[q])},
                                    'killed `%s = 0;` before line %d (`%s`), real definition line %d' % (
                                        nm, fn.line(body[q]), ctx.srcline(fn.line(body[q])), ln), 'legal', ex, fn.sy))
                q -= 1
            if (key not in topped and firststmt is not None and fn.occ[key][0] == b and firststmt < n
                    and (hit_end or cnt >= maxpos)):
                topped.add(key)
                ins = mark(firststmt) + sym + z + bytes([ASSIGN])
                ex = rebuild_ex(fn, {(segs[firststmt][0], segs[firststmt][0]): ins})
                out.append(Edit('killtop', {'local': nm, 'def_line': ln}, '`%s = 0;` at the function head, first real '
                                'definition line %d' % (nm, ln), 'nh', ex, fn.sy))
        if all(toks[k].op in (0x33, 0x2c, 0x32) for k in range(b + 1, s1 - 1)):
            stmt = fn.ex[toks[b].off:toks[s1 - 1].end]
            q, cnt = n + 1, 0
            while q < len(segs) and cnt < maxpos:
                kq = kind(q)
                if kq != 'skip':
                    if cnt and True or kq == 'stmt' or kq == 'end':
                        ex = rebuild_ex(fn, {(segs[q][0], segs[q][0]): mark(q) + stmt})
                        if q > n + 1:
                            out.append(Edit('killre', {'local': nm, 'def_line': ln, 'again_before': fn.line(body[q])
                                                       if body[q] < len(toks) else 0},
                                            '`%s` (line %d) assigned the same constant again before line %d (`%s`)' % (
                                                nm, ln, fn.line(segs[q][1] - 1), ctx.srcline(fn.line(segs[q][1] - 1))),
                                            'legal', ex, fn.sy))
                    cnt += 1
                    if kq == 'end' or key in keys_in(q):
                        break
                q += 1
    return out


KINDS['killdef'] = e33_killdef
for _k in ('killinit', 'killre', 'killtop'):
    KIND_E[_k] = 'E33'
    KPRI[_k] = 2
ORDER.insert(ORDER.index('split') + 1, 'killdef')


# ============================================================================================ unit / runner
class UnitCtx:
    def __init__(self, d):
        self.d = d
        self.F = M.Full(d)
        self.u = self.F.u
        self.templates = {}
        for recs, _ in self.F.syms.values():
            for r in recs:
                if r.kind == 1 and r.f.get('class') == 1 and r.f.get('size') == 4 and not r.f['flags'] & 0x2000:
                    t = r.f['type']
                    if t & 0xff00 == 0x600:
                        tb = bytes([0x86, 0x40 | (t & 0xf)])
                        self.templates.setdefault(tb, (r, self.u.data['sy']))
        src = os.path.join(d, 'src', self.u.meta['unit'])
        self.src_lines = open(src if os.path.exists(src) else self.u.meta['real'], errors='replace').read().split('\n')

    def fn_blocks(self, frec):
        exoff, syoff = frec.f['ex'], frec.f['sy']
        exend = self.F.bodies[exoff][1].p
        syend = self.F.syms[syoff][1].p
        return exoff, exend, syoff, syend

    def files_for(self, frec, ex, sy, fresh):
        exoff, exend, syoff, syend = self.fn_blocks(frec)
        F = self.F
        F.edits = [('ex', exoff, exend, ex, False), ('sy', syoff, syend, sy, False)]
        old = F.fresh
        F.fresh = fresh
        try:
            return F.files()
        finally:
            F.edits = []
            F.fresh = old


class Pool:
    """N private copies of each saved set; one run at a time per copy"""

    def __init__(self, root, n):
        self.root, self.n = root, n
        self.free = queue.Queue()
        for i in range(n):
            self.free.put(i)
        self.made = set()
        self.lock = threading.Lock()

    def copy(self, i, d):
        dst = os.path.join(self.root, 'w%d' % i, os.path.basename(d))
        with self.lock:
            if (i, d) not in self.made:
                shutil.rmtree(dst, ignore_errors=True)
                os.makedirs(dst)
                for f in os.listdir(d):
                    p = os.path.join(d, f)
                    if os.path.isfile(p):
                        shutil.copyfile(p, os.path.join(dst, f))
                self.made.add((i, d))
        return dst

    def run(self, d, files, tag, dec=None):
        """dec = an ildec.Dec: run c2 under the reglog logger and return its decision measure in place of the log"""
        i = self.free.get()
        try:
            w = self.copy(i, d)
            if dec is not None:
                import ildec
                ildec.patch_set(w)
                rc, obj, log, wd = dec.run(w, files=files, tag=tag)
            else:
                rc, obj, log, wd = C.run(w, files=files, tag=tag, timeout=120)
            keep = None
            if rc == 0 and obj:
                keep = os.path.join(self.root, 'w%d' % i, 'last.obj')
                os.replace(obj, keep)
            shutil.rmtree(wd, ignore_errors=True)
            return rc, keep, log, i
        finally:
            pass

    def release(self, i):
        self.free.put(i)


class Solver:
    def __init__(self, a, sc):
        self.a, self.sc = a, sc
        self.slock = threading.Lock()
        self.tl = threading.local()
        self.dec = None
        self.out = a.out
        self.pool = Pool(os.path.join(self.out, 'work'), a.jobs)
        self.stats = {}
        self.units = {}
        self.deadline = T0 + a.max_seconds if getattr(a, 'max_seconds', 0) else None

    def expired(self):
        return self.deadline is not None and time.time() > self.deadline

    def unit(self, unit, src):
        tag = os.path.basename(unit) + ('.' + hashlib.sha1(open(src, 'rb').read()).hexdigest()[:8] if src else '')
        if tag not in self.units:
            d = os.path.join(self.out, 'sets', tag)
            have = os.path.exists(os.path.join(d, 'meta.json'))
            try:
                if not have:
                    C.capture(unit, src, out=d, quiet=True)
                elif not os.environ.get('LR2_ILSOLVE_REUSE') and not (src and C.fresh(d, unit, src)):
                    # tools30: a capture is one cl compile (~2 s) but the source may have changed since the set
                    # was written: recapture beside it; keep the old set (and the run caches keyed by its IL hash)
                    # when the IL is identical, else replace it
                    nd = d + '.new'
                    C.capture(unit, src, out=nd, quiet=True)
                    if json.load(open(os.path.join(nd, 'meta.json')))['sha'] == json.load(
                            open(os.path.join(d, 'meta.json')))['sha']:
                        shutil.rmtree(nd, ignore_errors=True)
                    else:
                        shutil.rmtree(d, ignore_errors=True)
                        os.replace(nd, d)
            except SystemExit as e:
                raise RuntimeError('capture failed: %s' % str(e)[:300])
            self.units[tag] = UnitCtx(d)
        return self.units[tag]

    def score_files(self, U, frec, addr, files, tag):
        dec = getattr(self, 'dec', None)
        rc, obj, log, slot = self.pool.run(U.d, files, tag, dec)
        self.tl.dec = log if dec is not None else None        # the run's decision measure (thread-local)
        try:
            if rc != 0 or not obj:
                return rc, None, None
            from permuter import coff
            o = coff.Obj(obj)
            sig = M.fn_sig(o, frec.f['name'])
            with self.slock:
                r = self.sc.sc.score(addr, U.u.meta['unit'], obj, obj=o)
                s = None if r is None else r['ratio'] * 100.0
            return rc, sig, s
        finally:
            self.pool.release(slot)

    def enumerate(self, U, frec, ex, sy, fresh, kinds, level1):
        tb = U.u.tb
        fn = Fn(ex, sy, tb, U.u)
        ctx = Ctx(fn, [fresh], U.templates, U.src_lines)
        eds = []
        for k in ORDER:
            if k not in kinds:
                continue
            try:
                got = KINDS[k](ctx)
            except (IL.FormatError, IndexError, KeyError, struct.error, ValueError, TypeError) as e:
                print('    enumerate %s failed: %r' % (k, e))
                got = []
            for e in got:
                e.fresh = ctx.fresh[0]
            eds += got
        return fn, eds

    def solve(self, spec, logf):
        a = self.a
        m = re.match(r'^([^:]+):(0x[0-9a-fA-F]+)(?:@(.+))?$', spec)
        unit, fnaddr, src = m.group(1), m.group(2), m.group(3)
        addr = int(fnaddr, 16)
        t0 = time.time()
        U = self.unit(unit, src)
        frec = U.u.find(fnaddr)
        erec = U.u.find(a.edit_fn) if getattr(a, "edit_fn", None) else frec      # the body that is edited
        exoff, exend, syoff, syend = U.fn_blocks(erec)
        ex0, sy0 = U.u.data['ex'][exoff:exend], U.u.data['sy'][syoff:syend]
        from permuter import coff
        refsig = M.fn_sig(coff.Obj(os.path.join(U.d, 'ref.obj')), frec.f['name'])
        base = self.sc.score(addr, U.u.meta['unit'], os.path.join(U.d, 'ref.obj'))
        # null control: decode + splice with no edit -> same function bytes
        nfiles = U.files_for(erec, ex0, sy0, U.F.fresh)
        decmode = getattr(a, 'score', 'bytes') == 'decisions'
        self.dec = None
        if decmode:
            import ildec
            self.dec = ildec.Dec(addr, frec.f['name'], '\n'.join(U.src_lines))
        rc, sig, s = self.score_files(U, frec, addr, nfiles, 'null')
        if rc != 0 or sig != refsig:
            raise RuntimeError('null control failed (rc %s, same %s)' % (rc, sig == refsig))
        base_dec = self.tl.dec if decmode else None
        if decmode and base_dec is None:
            raise RuntimeError('decision measure failed on the unedited function (%s)' % getattr(
                self.dec, 'last_err', 'function not in the log / listing'))
        res = {'spec': spec, 'addr': fnaddr, 'unit': U.u.meta['unit'], 'base': base, 'best': base, 'best_path': [],
               'runs': 0, 'hit': None, 'e8': [], 'erec': erec}
        DEC = {}        # id(edit) -> decision measure
        DBAD = 10 ** 6

        def dist(e):
            r = DEC.get(id(e))
            return r['dist'] if r else DBAD
        if decmode:
            res['base_dec'] = base_dec
            res['best_dec'] = (base_dec['dist'], base, [], base_dec)
            print('    decisions: base %s' % ildec.fmt(base_dec))
        kinds = set(a.kinds.split(',')) if a.kinds else set(ORDER) | {'keyshift'}
        fn0 = Fn(ex0, sy0, U.u.tb, U.u)
        res['e8'] = e8_log(fn0)
        if base is not None and base >= 99.995:
            res['secs'] = time.time() - t0
            res['already'] = True       # the current source is at 100 already (landed since the triage)
            return res
        seen = {hashlib.sha1(ex0 + b'|' + sy0).hexdigest()}
        # level states: (score, path[list of Edit], ex, sy, fresh)
        frontier = [(base, [], ex0, sy0, U.F.fresh)]
        lock = threading.Lock()
        # run cache (deep15): a killed call resumes instead of restarting; key = edited IL + unit set
        cdir = os.environ.get('LR2_ILSOLVE_CACHE') or os.path.join(self.out, 'cache')
        os.makedirs(cdir, exist_ok=True)
        ilh = hashlib.sha1(json.dumps(json.load(open(os.path.join(U.d, 'meta.json')))['sha'], sort_keys=True)
                           .encode()).hexdigest()[:10]
        cpath = os.path.join(cdir, '%s.%s.%s%s.tsv' % (fnaddr, os.path.basename(U.d), ilh, '.dec' if decmode else ''))
        cache = {}
        if os.path.exists(cpath):
            for ln in open(cpath):
                p_ = ln.rstrip('\n').split('\t')
                if len(p_) == (5 if decmode else 4):
                    rc_ = int(p_[1]) if p_[1].lstrip('-').isdigit() else p_[1]
                    ch_ = None if p_[2] == 'None' else p_[2] == 'True'
                    cache[p_[0]] = (rc_, ch_, None if p_[3] == 'None' else float(p_[3])) + (
                        (json.loads(p_[4]),) if decmode else ())
        cfile = open(cpath, 'a')

        def run_one(job):
            path, e = job
            ck = ekey(e)
            if ck in cache:
                rc_, ch_, s_ = cache[ck][:3]
                if decmode and cache[ck][3]:
                    DEC[id(e)] = cache[ck][3]
                return job, rc_, ch_, s_
            r = run_one_(job)
            with lock:
                if decmode:
                    dm = self.tl.dec
                    if dm:
                        DEC[id(e)] = dm
                    cache[ck] = r[1:] + (dm,)
                    cfile.write('%s\t%s\t%s\t%s\t%s\n' % (ck, r[1], r[2], r[3], json.dumps(dm)))
                else:
                    cache[ck] = r[1:]
                    cfile.write('%s\t%s\t%s\t%s\n' % (ck, r[1], r[2], r[3]))
                cfile.flush()
            return r

        def run_one_(job):
            path, e = job
            if e.files is not None:
                files = e.files
            else:
                try:
                    Fn(e.ex, e.sy, U.u.tb, U.u)       # re-decode: must parse to the end
                except Exception as x:  # pylint: disable=broad-except
                    return job, 'bad', None, None
                files = U.files_for(erec, e.ex, e.sy, e.fresh)
            self.tl.dec = None
            rc, sig, s = self.score_files(U, frec, addr, files, 'e')
            return job, rc, (sig != refsig) if sig is not None else None, s

        for level in range(1, a.depth + 1):
            jobs = []
            for fi, (sc_, path, ex, sy, fresh) in enumerate(frontier):
                _, eds = self.enumerate(U, frec, ex, sy, fresh, kinds, level == 1)
                if level == 1 and 'keyshift' in kinds:
                    eds += self.keyshift_edits(U, fnaddr)
                for e in eds:
                    k = ekey(e)
                    if k in seen:
                        continue
                    seen.add(k)
                    if level > 1 and e.legal == 'U':
                        continue            # hypothesis edits only as single edits
                    jobs.append((fi, path, e))
            # structural kinds (symbols / values) first, then legal before nh, then the better frontier state first
            rank = {'legal': 0, 'nh': 1, 'U': 2}
            jobs.sort(key=lambda j: (KPRI.get(j[2].kind, 9), rank.get(j[2].legal, 3), j[0]))
            jobs = [(p, e) for _, p, e in jobs]
            left = a.budget - res['runs']
            if left <= 0:
                break
            if level < a.depth:
                left = max(left // 2, min(left, 200))     # keep runs for the deeper levels
            jobs = jobs[:left]
            results = []
            stop = threading.Event()

            def guarded(job):
                if self.expired():
                    return job, 'skip', None, None
                # after a hit, still run the remaining symbol / value edits of this level (a more natural 100
                # may be among them), skip the rest
                if stop.is_set() and KPRI.get(job[1].kind, 9) > 1:
                    return job, 'skip', None, None
                r = run_one(job)
                if isinstance(r[1], int) and r[1] == 0 and r[3] is not None and r[3] >= 99.995:
                    stop.set()
                return r
            with ThreadPoolExecutor(a.jobs) as exr:
                for job, rc, changed, s in exr.map(guarded, jobs):
                    if rc == 'skip':
                        continue
                    path, e = job
                    res['runs'] += 1
                    st = self.stats.setdefault(e.kind, [0, 0, 0, 0, 0])
                    st[0] += 1
                    ok = isinstance(rc, int) and rc == 0 and s is not None
                    st[1] += ok
                    st[2] += bool(changed)
                    pre = path[-1][0] if path else base
                    st[3] += bool(ok and s > (pre or 0) + 0.005)
                    st[4] += bool(ok and s >= 99.995)
                    full = path + [(s, e)]
                    dtxt = ''
                    if decmode:
                        dm = DEC.get(id(e))
                        dtxt = '\t' + (ildec.fmt(dm) if dm else 'dec=?')
                    logf.write('%s\t%d\t%s\t%s\t%s\t%s\t%s\t%s\t%s%s\n' % (
                        fnaddr, level, e.kind, e.legal, rc, changed, '' if s is None else '%.2f' % s,
                        ' + '.join(x[1].human for x in full), json.dumps(e.params), dtxt))
                    if ok:
                        results.append((s, full, e, bool(changed)))
                        if decmode and DEC.get(id(e)) and (dist(e), -s) < (res['best_dec'][0],
                                                                           -(res['best_dec'][1] or 0)):
                            res['best_dec'] = (dist(e), s, full, DEC[id(e)])
            logf.flush()
            if self.expired():
                res['partial'] = True       # resume: rerun the same command, finished runs replay from the cache
                break
            results.sort(key=lambda r: (-r[0], len(r[1])))
            if results and results[0][0] > res['best'] + 1e-9:
                res['best'] = results[0][0]
                res['best_path'] = results[0][1]
            hit = [r for r in results if r[0] >= 99.995] + res.setdefault('hits_before', [])
            if hit:
                # prefer legal edits, then fewer
                def spread(r):
                    ls = [x[1].params.get('line') or x[1].params.get('at_line') or 0 for x in r[1]]
                    ls = [v for v in ls if v]
                    return max(ls) - min(ls) if ls else 0
                rank2 = lambda r: (sum(rank.get(x[1].legal, 3) + unnatural(x[1]) for x in r[1]), len(r[1]),  # noqa: E731
                                   sum(1 for x in r[1] if x[1].kind in ADDREC), spread(r))   # fewer new locals first
                hit.sort(key=rank2)
                # deep3-d: when every hit so far holds an unnatural form, look one level deeper for a
                # cleaner one (worldrain 0x46d3c0: nameinto into a live pointer at level 1, two names at level 2)
                if all(any(unnatural(x[1]) for x in h[1]) for h in hit) and level < a.depth and \
                        not res.get('deeper'):
                    res['deeper'] = True
                    res['hits_before'] = hit
                    hit = []
            if hit:
                res['hit'] = hit[0][1]
                res['best'] = 100.0
                res['best_path'] = hit[0][1]
                break
            if level == a.depth:
                break
            # next frontier: the best K states that changed code (edits on IL bytes only; keyshift is single-level)
            # plus symbol / value edits that did not change the code alone: their effect can need a second one
            # (two values named in one block, 0x42c510-like)
            nxt = [r for r in results if r[2].files is None and r[3] and r[0] >= base - a.slack][:a.beam]
            if decmode:
                # fx6: rank the changed states by DECISION distance (bytes break ties); a state may be byte-worse
                # than the base as long as it is not further away in decisions (twin edits, 0x403bf0)
                bd = base_dec['dist']
                nxt = sorted([r for r in results if r[2].files is None and r[3] and dist(r[2]) <= bd],
                             key=lambda r: (dist(r[2]), DEC[id(r[2])].get('lost', 0), -r[0], len(r[1])))[:a.beam]
            pool = [r for r in results if r[2].files is None and not r[3] and KPRI.get(r[2].kind, 9) <= 2
                    and r[2].legal != 'U']
            # round robin over the edit kinds (deep2-il): one kind with many no-change edits (name) must not fill
            # every slot (0x4d1390 needs two opsplit edits that each leave the code unchanged)
            byk = {}
            for r in pool:
                byk.setdefault(r[2].kind, []).append(r)
            same = []
            while len(same) < a.beam_same and any(byk.values()):
                for k in sorted(byk, key=lambda k: KPRI.get(k, 9)):
                    if byk[k] and len(same) < a.beam_same:
                        same.append(byk[k].pop(0))
            # diversity (deep3-d): the best changed state of each further kind, legal, whatever its score - an order
            # edit can lose alone and win with a second edit (netsession 0x4b1fa0: caseswap 89.44 alone, 100 with
            # callinto)
            div, have = [], set(id(r) for r in nxt)
            for r in sorted(results, key=lambda r: (KPRI.get(r[2].kind, 9), -r[0])):
                if len(div) >= a.beam_div:
                    break
                if r[2].files is None and r[3] and r[2].legal == 'legal' and id(r) not in have and \
                        r[2].kind not in set(x[2].kind for x in nxt + div):
                    div.append(r)
            frontier = [(r[0], r[1], r[2].ex, r[2].sy, r[2].fresh) for r in nxt + div + same]
            if not frontier:
                break
        if res.get('partial'):
            res['secs'] = time.time() - t0
            return res
        if not res['hit'] and res.get('hits_before'):
            # the deeper look found nothing cleaner (or ran out of budget): keep the best earlier hit
            res['hit'] = res['best_path'] = res['hits_before'][0][1]
            res['best'] = 100.0
        res['secs'] = time.time() - t0
        if res['hit'] and not a.no_targets:
            self.write_target(U, frec, res)
        elif getattr(a, 'save_best', False) and res.get('best_path') and res.get('best', 0) > res.get('base', 1e9):
            # fe1: also keep the best partial gain as a target set (ilrekey / ilmap need the edited IL)
            res['hit'] = res['best_path']
            self.write_target(U, frec, res)
            res['hit'] = []
        return res

    def keyshift_edits(self, U, fnaddr):
        out = []
        try:
            F, f, desc, files = M.mutate(U.d, fnaddr, 'keyshift', 1)
        except Exception:  # pylint: disable=broad-except
            return out
        if 'keys (' not in desc or ': 0 keys' in desc:
            return out
        for n in range(1, 64):
            try:
                F, f, desc, files = M.mutate(U.d, fnaddr, 'keyshift', n)
            except Exception:  # pylint: disable=broad-except
                continue
            out.append(Edit('keyshift', {'n': n}, 'unit context: the front-end keys of the function\'s own address '
                            'constants +%d mod 64 (e.g. %d more symbols declared before the function)' % (n, n),
                            'U', files=files))
        return out

    def write_target(self, U, frec, res):
        e = res['hit'][-1][1]
        addr = res['addr']
        d = os.path.join(self.out, 'targets', addr)
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d)
        if e.files is not None:
            files = e.files
        else:
            files = U.files_for(res.get("erec", frec), e.ex, e.sy, e.fresh)
        meta = json.load(open(os.path.join(U.d, 'meta.json')))
        for s in meta['files']:
            p = os.path.join(d, 'il' + s)
            if s in files:
                open(p, 'wb').write(files[s])
            else:
                shutil.copyfile(os.path.join(U.d, 'il' + s), p)
        if os.path.isdir(os.path.join(U.d, 'src')):
            shutil.copytree(os.path.join(U.d, 'src'), os.path.join(d, 'src'))
        meta['sha'] = {s: hashlib.sha1(open(os.path.join(d, 'il' + s), 'rb').read()).hexdigest() for s in meta['files']}
        meta['ilsolve'] = 'edited IL (deep1-ilb ilsolve.py); ref.obj = c2 on this IL'
        json.dump(meta, open(os.path.join(d, 'meta.json'), 'w'), indent=1)
        rc, obj, log, w = C.run(d, timeout=120)
        if rc == 0 and obj:
            os.replace(obj, os.path.join(d, 'ref.obj'))
        shutil.rmtree(w, ignore_errors=True)
        ej = {'addr': addr, 'unit': res['unit'], 'base_score': round(res['base'], 2), 'score': round(res['best'], 2),
              'edits': [{'kind': x[1].kind, 'E': KIND_E.get(x[1].kind, '?'), 'legality': x[1].legal,
                         'params': x[1].params, 'human': x[1].human, 'score_after': round(x[0], 2)}
                        for x in res['hit']]}
        json.dump(ej, open(os.path.join(d, 'edit.json'), 'w'), indent=1)


# ============================================================================================ canonical IL
def canon(d, fnname, files=None):
    """-> (token lines, record lines): keys of the function's own symbols by first use, line / file marks dropped,
    records as sorted (kind, type, class, size, flags) - names, levels, record order, debug type index dropped"""
    u = IL.Unit(d, files)
    f = u.find(fnname)
    toks, syms = u.body(f)
    own = {}
    for r in syms:
        if 'key' in r.f:
            own[r.f['key']] = r
    first = {}
    lines = []
    for t in toks:
        if t.op == PRAGMA and t.sub in (1, 2):
            continue
        ops = []
        for kind, _, v in (t.prims[1:] if t.op == PRAGMA else t.prims):
            if kind == 'K':
                if v in own:
                    first.setdefault(v, len(first))
                    ops.append('L%d' % first[v])
                else:
                    ops.append('G:' + u.names.get(v, str(v)))
            else:
                ops.append('%s%s' % (kind, v.hex() if isinstance(v, bytes) else v))
        lines.append('%02x %s' % (t.op, ' '.join(ops)))
    recs = sorted('%d %s %s %s %s %s' % (r.kind, 'L%s' % first.get(r.f['key'], '-') if 'key' in r.f else '',
                                          r.f.get('type'), r.f.get('class'), r.f.get('size'), r.f.get('flags'))
                  for r in syms if r.kind in (1, 2, 3, 7))
    return lines, recs


def canon_hash(d, fnname, files=None):
    t, r = canon(d, fnname, files)
    return hashlib.sha1('\n'.join(t).encode()).hexdigest()[:12], hashlib.sha1('\n'.join(r).encode()).hexdigest()[:12]


# ============================================================================================ driver
def read_list(path):
    out = []
    for ln in open(path):
        ln = ln.strip()
        if not ln or ln.startswith('#'):
            continue
        if re.match(r'^[^\s:]+:0x[0-9a-fA-F]+', ln):
            out.append(ln.split()[0])
            continue
        p = ln.split('\t') if '\t' in ln else ln.split()
        if p[0].startswith('0x') and len(p) > 1:
            out.append('%s:%s' % (p[1], p[0]))
    return out


def fmt_row(res):
    path = res.get('hit') or res.get('best_path') or []
    kinds = '+'.join(x[1].kind for x in path) or ('ALREADY-100' if res.get('already') else '-')
    human = ' + '.join(x[1].human for x in path) or '-'
    leg = '+'.join(x[1].legal for x in path) or '-'
    if res.get('best_dec'):
        import ildec
        bd = res['best_dec']
        human += ' [decisions: base %s; closest state %s at %.2f bytes: %s]' % (
            ildec.fmt(res['base_dec']), ildec.fmt(bd[3]), bd[1] or 0, ' + '.join(x[1].human for x in bd[2]) or '-')
    return '%s\t%s\t%.2f\t%.2f\t%s\t%s\t%d\t%s\t%s' % (
        res['addr'], res['unit'], res['base'] or 0, res['best'] or 0, kinds, leg, res['runs'],
        ','.join(str(x) for x in res.get('e8') or []) or '-', human)


SOLVED_HDR = 'addr\tunit\tbase\tbest\tedit_kinds\tlegality\truns\te8_lines\thuman\n'


def write_stats(a, stats):
    name = 'stats.tsv' if not getattr(a, 'list', None) or 'strict' in a.list else \
        'stats_%s.tsv' % os.path.splitext(os.path.basename(a.list))[0]
    with open(os.path.join(a.out, name), 'w') as f:
        f.write('kind\tE\ttried\tc2_ok\tchanged\tgains\thits100\n')
        for k, v in sorted(stats.items()):
            f.write('%s\t%s\t%s\n' % (k, KIND_E.get(k, '?'), '\t'.join(str(x) for x in v)))


def run_specs(a, specs, solved_name='solved.tsv'):
    sc = C.Score()
    S = Solver(a, sc)
    os.makedirs(os.path.join(a.out, 'runs'), exist_ok=True)
    sp = os.path.join(a.out, solved_name)
    done = set()
    if os.path.exists(sp) and not a.redo:
        for ln in open(sp):
            if ln.startswith('0x'):
                done.add(ln.split('\t')[0])
    else:
        open(sp, 'w').write(SOLVED_HDR)
    results = []
    import slots
    with slots.hold(cpu=a.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        for spec in specs:
            addr = spec.split(':')[1].split('@')[0]
            if addr in done:
                continue
            with open(os.path.join(a.out, 'runs', '%s.tsv' % addr), 'w') as logf:
                try:
                    res = S.solve(spec, logf)
                except Exception as e:  # pylint: disable=broad-except
                    import traceback
                    traceback.print_exc()
                    print('%s: FAILED %r' % (spec, e))
                    with open(sp, 'a') as f:
                        f.write('%s\t%s\t\t\tFAILED\t\t0\t\t%r\n' % (addr, spec.split(':')[0], e))
                    continue
            results.append(res)
            if res.get('partial'):
                print('%s %s PARTIAL after %d runs (%.0fs, --max-seconds): rerun the same command to resume '
                      '(finished runs replay from the cache)' % (addr, res['unit'], res['runs'], res['secs']))
                sys.stdout.flush()
                break
            row = fmt_row(res)
            with open(sp, 'a') as f:
                f.write(row + '\n')
            print('%s %s base %.2f best %.2f runs %d %.0fs %s' % (
                addr, res['unit'], res['base'] or 0, res['best'] or 0, res['runs'], res['secs'],
                'SOLVED ' + ' + '.join(x[1].human for x in res['hit']) if res['hit'] else
                ('best: ' + ' + '.join(x[1].human for x in res['best_path']))[:300]))
            sys.stdout.flush()
            write_stats(a, S.stats)
    return results, S


# (unit, addr, commit of the landed fix, E-kinds one of which the winning path must use). The pre-fix source is the
# current src/UNIT with the fix undone (iltools_selftest.UNFIX), the landed one is src/UNIT itself.
# racemanager 0x40c460 (3c6355d9, E32 dup59) has no row: its double-paren site was rewritten with FSUM / FDIV macros.
SELFTEST = [('displaytexture.cpp', '0x4d8950', 'b7d6c1d2', {'E1'}),
            ('legocar.cpp', '0x445a80', 'b7d6c1d2', {'E7'}),
            ('worldrain.cpp', '0x46d3c0', 'b7d6c1d2', {'E3'}),
            ('hulltriangle.cpp', '0x50bea0', 'b7d6c1d2', {'E12'}),
            ('corkscrew.cpp', '0x485160', '5f107520', {'E14'}),
            ('occlusion.cpp', '0x4d3a60', '5f107520', {'E15'}),
            # caseswap + the atol result named: callinto (E20) while HEAD kept the old `value = 0;` store in case
            # 4/5; since that store became `continue;` (deep4) the hit is caseswap + callname (E13). E20 itself is
            # covered only by deep3-d's shape checks (notes/workers/deep3-d.md), not by this row.
            ('netsession.cpp', '0x4b1fa0', 'b70decee', {'E16'}),
            ('slizerdisk.cpp', '0x48c540', '10eedcce', {'E26'}),      # res1: embed (x87 operand rank), 1 run
            ('spline.cpp', '0x4d1390', None, {'E11'})]      # None: HEAD's source (not landed; skipped once at 100)
SELFTEST_QUICK = [SELFTEST[1]]


def selftest(a, quick=False):
    rows = SELFTEST_QUICK if quick else SELFTEST
    a.out_main = a.out
    a.out = os.path.join(a.out_main, 'selftest' + ('_quick' if quick else ''))
    import iltools_selftest as S_
    old = os.path.join(a.out, 'old')
    calib = os.path.join(a.out, 'calib')
    os.makedirs(old, exist_ok=True)
    specs = []
    for unit, addr, commit, _ in rows:
        p = lr2paths.srcfile(unit)
        if commit:
            p = S_.unfix(int(addr, 16), os.path.join(old, '%s_%s' % (commit, addr)), unit)
        specs.append('%s:%s@%s' % (unit, addr, p))
    if quick:
        a.budget = min(a.budget, 60)
    results, S = run_specs(a, specs, 'solved_selftest.tsv')
    by = {r['addr']: r for r in results}
    ok = True
    print('\nSELFTEST%s (pre-fix sources from git; expected: 100 by an edit of the named kind)' % (
        ' quick' if quick else ''))
    for unit, addr, commit, want in rows:
        res = by.get(addr)
        if res is None:
            print('  %s %-18s FAILED (no result)' % (addr, unit))
            ok = False
            continue
        if res.get('already'):
            print('  %s %-18s base 100 already: skipped (pre-fix source no longer differs)' % (addr, unit))
            continue
        kinds = set(KIND_E.get(x[1].kind, '?') for x in res['hit'] or [])
        got = bool(res['hit']) and bool(kinds & want)
        ok &= got
        line = '  %s %-18s base %6.2f best %6.2f %s by %s (expected %s)' % (
            addr, unit, res['base'], res['best'], 'HIT' if res['hit'] else 'miss',
            '+'.join(x[1].kind for x in res['hit'] or []) or '-', '/'.join(sorted(want)))
        # calibration: the winning IL against the landed source's IL (canonical form)
        nd = os.path.join(calib, 'new_' + unit)
        try:
            if commit is None:
                print(line)
                continue
            if not os.path.exists(os.path.join(nd, 'meta.json')):
                C.capture(unit, out=nd, quiet=True)
            U = S.units[[k for k in S.units if k.startswith(unit)][0]]
            frec = U.u.find(addr)
            nh = canon_hash(nd, addr)
            if res['hit']:
                e = res['hit'][-1][1]
                files = e.files if e.files is not None else U.files_for(frec, e.ex, e.sy, e.fresh)
                wh = canon_hash(U.d, addr, files)
                line += '\n      canonical IL vs the landed source: tokens %s, records %s' % (
                    'EQUAL' if wh[0] == nh[0] else 'differ', 'equal' if wh[1] == nh[1] else 'differ')
        except Exception as x:  # pylint: disable=broad-except
            line += ' (calibration failed: %r)' % x
        print(line)
    print('SELFTEST %s' % ('PASSED' if ok else 'FAILED'))
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('specs', nargs='*')
    ap.add_argument('--list')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--depth', type=int, default=3)
    ap.add_argument('--beam', type=int, default=6)
    ap.add_argument('--beam-same', type=int, default=8,
                    help='next level also expands this many symbol/value edits that left the code unchanged')
    ap.add_argument('--beam-div', type=int, default=6,
                    help='next level also expands the best code-changing legal state of this many further kinds, '
                         'whatever its score')
    ap.add_argument('--slack', type=float, default=0.0, help='next level: states scoring >= base - slack')
    ap.add_argument('--budget', type=int, default=2500)
    ap.add_argument('--score', choices=['bytes', 'decisions'], default='bytes',
                    help='decisions (fx6): rank the beam by tools/ildec.py decision distance (local-pass cursor events '
                         '+ callee-saved assignments + unaligned runs), bytes only break ties and decide a hit; each '
                         'run is c2 under the reglog logger (slower)')
    ap.add_argument('--max-seconds', type=float, default=0,
                    help='stop cleanly after this many wall seconds (includes ~60 s start-up); the function is left '
                         'unfinished (no solved.tsv row) and the same command resumes from the run cache')
    ap.add_argument('--kinds', default='', help='subset of: ' + ','.join(ORDER + ['keyshift']))
    ap.add_argument('--out', default=HERE)
    ap.add_argument('--save-best', action='store_true', help='write targets/<addr> for the best partial gain too (fe1)')
    ap.add_argument('--no-targets', action='store_true')
    ap.add_argument('--redo', action='store_true', help='start solved.tsv afresh (default: skip addrs already in it)')
    ap.add_argument('--selftest', action='store_true', help='re-derive the known closures from their pre-fix sources (git)')
    ap.add_argument('--selftest-quick', action='store_true', help='selftest on 0x445a80 only (budget 60)')
    ap.add_argument('--canon')
    ap.add_argument('--fn')
    ap.add_argument('--edit-fn', help='edit this function body (decorated name or substring) while scoring the target, e.g. an inline the target calls')
    a = ap.parse_args()
    a.out = os.path.abspath(a.out)    # dec1: the reglog logger (DBG_OUT) runs in another cwd: a relative --out lost every decision log
    if a.canon:
        t, r = canon(a.canon, a.fn)
        print('\n'.join(r))
        print('\n'.join(t))
        return 0
    if a.selftest or a.selftest_quick:
        a.redo = True
        return selftest(a, quick=a.selftest_quick)
    specs = list(a.specs)
    if a.list:
        specs += read_list(a.list)
    if not specs:
        ap.print_help()
        return 2
    run_specs(a, specs)
    return 0


if __name__ == '__main__':
    sys.exit(main())
