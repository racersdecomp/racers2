#!/usr/bin/env python
"""ilsweep.py - sweep of the IL statement-move search (tools/regscreen_il.py's movestmt / swapstmt) over many
functions, with a LEGALITY FILTER, so a matcher gets a vetted list (ilsweep, 2026-11-22).

  python tools/ilsweep.py run  [--list FILE | 0xADDR ...] [--out F.tsv] [--jobs N] [--cap N] [--dist N] [--cross N]
                               [--set-root DIR] [--budget-s S] [--exclude-searched]
  python tools/ilsweep.py pop  [--max N]         print the population (below 100, fewest diff sites first)
  python tools/ilsweep.py merge F.tsv ... --md OUT.md --tsv OUT.tsv      build notes/ilsweep.{tsv,md}
  python tools/ilsweep.py --selftest [--no-c2]   filter checks (synthetic) and, unless --no-c2, the 13 hand verdicts

What it does per function: capture the unit once (c2replay), decode the function's postfix IL, enumerate every
move of one plain assignment statement past up to --dist neighbouring statements (a neighbour swap is a move of 1),
CLASSIFY each move before running c2, run c2 on the edits (legal first, then needs-human, then illegal, up to
--cap), and score each against the original. Output rows: kind, from / to source lines (file:line and the line's
text), the legality class and why.

Legality (the moved statement M passes the statements S1..Sn between its old and new place):
  illegal      M reads a variable / member that some S writes (M would now precede the definition, or a later S
               would see a changed value), M writes what an S reads or writes, M and an S both touch the same
               pointer-based member (same base variable, overlapping offsets), or a call is on either side and the
               other side touches memory (global, pointer target, address-taken local).
  needs-human  nothing definite, but an access cannot be told apart from an alias: pointer targets through
               different base variables, a global against a pointer target, an address-taken local against one, a
               computed address, or a statement the IL model does not decode (opaque), or a move across control
               statements (movexblk).
  legal        every pair of touched locations is a different variable or a provably disjoint member, with no call
               in the way.
The model reads the IL statement by statement: variable key + constant offsets (`sym K; const c; arg` = K+c),
`load` = read, the assign's first operand = target. Loads it cannot place count as an unknown memory read, an
assign target it cannot place as an unknown memory write. Float / double / int widths are not known: two members
of one aggregate are disjoint when their offsets differ by 4 or more (a double next to a float can be missed: the
byte score and tools/equiv.py still gate the source change).
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
import c2replay as C  # noqa: E402
import c2replay_il as IL  # noqa: E402
import c2replay_mut as M  # noqa: E402
import regscreen_il as R  # noqa: E402

SHARED = os.environ.get('LR2_SHARED') or ROOT

LEAF = {0x26, 0x28, 0x33}
UNARY = {0x30, 0x39, 0x08, 0x0e, 0x5a, 0x2c, 0x32}
BINARY = {0x02, 0x03, 0x04, 0x05, 0x06, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x27}
CALLS = {0x3e, 0x55}
LOADS = {0x30, 0x5a}    # load; 0x5a = the same for a pointer variable such as `this` (measured: sym this; op_5a; const; arg)
SYMOPS = (0x26, 0x28)


# ---------------------------------------------------------------------------------------------- access model
class Acc:
    """one touched location. kind: L local variable, G global variable, P pointer target (base variable + level),
    U unknown memory, C call. off None = the whole variable / unknown offset. certain False = derived from an
    opaque statement (never reported as 'illegal', at most 'needs-human')."""
    __slots__ = ('kind', 'key', 'lvl', 'off', 'w', 'taken', 'certain')

    def __init__(self, kind, key, lvl, off, w, taken=False, certain=True):
        self.kind, self.key, self.lvl, self.off, self.w, self.taken, self.certain = kind, key, lvl, off, w, taken, certain

    def __repr__(self):
        return '%s%s%s%s%s' % ('W' if self.w else 'R', self.kind, '' if self.key is None else ' k%d' % self.key,
                               '' if self.lvl is None else ' L%d' % self.lvl, '' if self.off is None else '+%d' % self.off)


class VarInfo:
    def __init__(self, unit, syms):
        self.local = {}
        for r in syms:
            if r.kind in (1, 2, 7) and 'key' in r.f:
                self.local[r.f['key']] = r
        self.glob = {}
        self.func = set()
        for r in unit.gl:
            if 'key' not in r.f:
                continue
            if r.kind in (1, 2, 7, 8):
                self.glob[r.f['key']] = r
            elif r.kind in (4, 14, 16):
                self.func.add(r.f['key'])

    def kind(self, key):
        if key in self.local:
            return 'L'
        if key in self.func:
            return 'F'
        if key in self.glob:
            return 'G'
        return 'N'

    def taken(self, key):
        r = self.local.get(key)
        return bool(r is not None and r.f.get('flags', 0) & 0x2000)

    def size(self, key):
        r = self.local.get(key) or self.glob.get(key)
        return r.f.get('size', 4) if r is not None else 4


def const_int(t):
    if t.op != 0x33:
        return None
    for kind, _, v in t.prims:
        if kind in ('V', 'S', 'Q') and isinstance(v, int):
            return v
    return None


def sub_start(ts, i):
    """first token index of the subtree rooted at ts[i]; None when an opcode of unknown arity is inside"""
    op = ts[i].op
    if op in LEAF:
        return i
    if op in UNARY:
        return sub_start(ts, i - 1) if i > 0 else None
    if op in BINARY:
        r = sub_start(ts, i - 1) if i > 0 else None
        if r is None or r == 0:
            return None
        return sub_start(ts, r - 1)
    return None


def chain(ts, lo, hi, k):
    """parse a variable access chain starting at ts[k] (a sym) inside [lo, hi): K (const arg)* (load (const arg)*)*.
    -> (reads [(lvl, off, type)], end index, final) with final 'addr' (the chain's value is an address: lvl, off) or 'val'
    (ended with a load; the last read is in reads)"""
    key = ts[k].keys()[0][2]
    lvl, off = 0, 0
    reads = []
    j = k + 1
    while True:
        while j + 1 < hi and ts[j].op == 0x33 and ts[j + 1].op == 0x27 and const_int(ts[j]) is not None:
            off += const_int(ts[j])
            j += 2
        if j < hi and ts[j].op in LOADS:
            tb = [q[2] for q in ts[j].prims if q[0] == 'B']
            reads.append((lvl, off, tb[1] if len(tb) > 1 else 0))
            j += 1
            nxt = ts[j] if j < hi else None
            if nxt is not None and ((nxt.op == 0x33 and j + 1 < hi and ts[j + 1].op == 0x27) or nxt.op in LOADS):
                lvl, off = lvl + 1, 0
                continue
            return key, reads, j, 'val', lvl, off
        return key, reads, j, 'addr', lvl, off


class Stmt:
    __slots__ = ('acc', 'call', 'opaque', 'control', 'line', 'marker', 'simple', 'i0', 'i1')


def mkacc(vi, key, lvl, off, w, certain=True, whole=False):
    k = vi.kind(key)
    if k in ('F', 'N'):
        return None
    if lvl == 0:
        a = Acc(k, key, 0, None if whole else off, w, vi.taken(key) if k == 'L' else True, certain)
        if k == 'L' and vi.size(key) > 4 and whole:
            a.off = None
        return a
    if lvl == 1:
        return Acc('P', key, 1, off, w, True, certain)
    return Acc('U', None, None, None, w, True, certain)


def analyse(ts, vi, ctrl_ops, line_of):
    """-> Stmt for one statement segment (list of tokens)"""
    s = Stmt()
    s.acc, s.call, s.opaque = [], False, False
    s.control = any(t.op in ctrl_ops for t in ts) or ts[0].op != 0x4f
    s.marker = len(ts) == 1 and ts[0].op == 0x4f
    s.line = line_of(ts)
    s.i0, s.i1 = 0, 0
    body = [t for t in ts if t.op != 0x4f]
    s.simple = bool(len(ts) > 1 and ts[-1].op == 0x4b and ts[0].op == 0x4f and getattr(ts[0], 'sub', None) == 1
                    and not any(t.op in ctrl_ops or t.op in (0x4c, 0x4e) for t in ts))
    if not body:
        return s
    pre = 0
    while pre < len(ts) and ts[pre].op == 0x4f:
        pre += 1
    toks = ts
    hi = len(toks)
    s.call = any(t.op in CALLS for t in toks)
    known = LEAF | UNARY | BINARY | CALLS | {0x4b, 0x4f, 0x4c, 0x4e, 0x29, 0x53, 0x54, 0x38, 0x3a, 0x3b, 0x22}
    unknown = [t for t in toks if t.op not in known]
    s.opaque = bool(unknown) or s.control and not s.marker
    if s.call:
        s.acc.append(Acc('C', None, None, None, True))
        s.acc.append(Acc('U', None, None, None, True))
        s.acc.append(Acc('U', None, None, None, False))
    # target of a plain assignment
    tgt_lo = tgt_hi = None
    soft = False
    if toks[-1].op == 0x4b and not s.call and not unknown:
        a = hi - 1
        rs = sub_start(toks, a - 1) if a - 1 >= pre else None
        ls = sub_start(toks, rs - 1) if rs is not None and rs - 1 >= pre else None
        if rs is not None and ls is not None and ls == pre:
            tgt_lo, tgt_hi = ls, rs
        else:
            soft = True         # the stream does not parse as [address][value] assign with the arity table (array
            #                     indexing leaves a pointer + index add the table does not know): first chain = target
    elif toks[-1].op == 0x4b:
        s.opaque = True
    # walk chains
    nload = sum(1 for t in toks if t.op in LOADS)
    used = 0
    k = pre
    wrote = False
    while k < hi:
        t = toks[k]
        if t.op in SYMOPS and t.keys():
            key = t.keys()[0][2]
            if vi.kind(key) in ('F', 'N'):
                k += 1
                continue
            key, reads, end, fin, lvl, off = chain(toks, k, hi, k)
            used += len(reads)
            is_tgt = tgt_lo is not None and k == tgt_lo
            cert = not s.opaque
            if soft and k == pre:
                for (l, o, ty) in (reads if fin == 'addr' else reads[:-1]):
                    x = mkacc(vi, key, l, o, False, cert)
                    if x:
                        s.acc.append(x)
                if fin == 'addr':
                    x = mkacc(vi, key, lvl, None, True, False, whole=True)
                else:
                    l, o, ty = reads[-1]
                    x = mkacc(vi, key, l, o, False, cert)
                    if x:
                        s.acc.append(x)
                    x = mkacc(vi, key, l + 1, None, True, False, whole=True)
                if x:
                    s.acc.append(x)
                wrote = True
            elif is_tgt and end == tgt_hi:
                if fin == 'addr':
                    for (l, o, ty) in reads:
                        x = mkacc(vi, key, l, o, False, cert, whole=ty >= 100)
                        if x:
                            s.acc.append(x)
                    x = mkacc(vi, key, lvl, off, True, cert)
                    if x:
                        s.acc.append(x)
                    wrote = True
                else:       # the last load fetched the pointer the assignment stores through
                    for (l, o, ty) in reads[:-1]:
                        x = mkacc(vi, key, l, o, False, cert)
                        if x:
                            s.acc.append(x)
                    l, o, ty = reads[-1]
                    x = mkacc(vi, key, l, o, False, cert)
                    if x:
                        s.acc.append(x)
                    x = mkacc(vi, key, l + 1, 0, True, cert)
                    if x:
                        s.acc.append(x)
                    wrote = True
            else:
                for (l, o, ty) in reads:
                    x = mkacc(vi, key, l, o, False, cert, whole=ty >= 100)
                    if x:
                        s.acc.append(x)
                if fin == 'addr':
                    # an address used as a value (&var, &p->m) or an operand of an op the model does not decode
                    x = mkacc(vi, key, lvl, off, True, False, whole=True)
                    if x:
                        s.acc.append(x)
                    y = mkacc(vi, key, lvl, off, False, False, whole=True)
                    if y:
                        s.acc.append(y)
                    if reads == [] and lvl == 0 and (vi.kind(key) != 'L' or True):
                        pass
            k = end
            continue
        k += 1
    if nload > used:
        s.acc.append(Acc('U', None, None, None, False, True, not (s.opaque or soft)))
    if toks[-1].op == 0x4b and not wrote:
        s.acc.append(Acc('U', None, None, None, True, True, False))
        s.opaque = True
    if s.opaque and not s.marker:
        # opaque: assume every variable seen is also written; never a definite verdict
        for a in list(s.acc):
            if not a.w and a.kind in ('L', 'G', 'P'):
                s.acc.append(Acc(a.kind, a.key, a.lvl, a.off, True, a.taken, False))
    return s


def overlap(a, b):
    """do two accesses of the same variable / base overlap? None offset = whole"""
    if a.off is None or b.off is None:
        return True
    return abs(a.off - b.off) < 4


def pair(a, b):
    """'yes' / 'maybe' / 'no' for the two accesses touching the same memory, at least one a write"""
    if not (a.w or b.w):
        return 'no'
    cert = a.certain and b.certain
    res = 'no'
    ka, kb = a.kind, b.kind
    if ka == 'C' or kb == 'C':
        return 'no'            # calls are handled by the caller
    ml = lambda x: x.kind in ('G', 'P', 'U') or (x.kind == 'L' and x.taken)   # noqa: E731 memory-ish
    if ka in ('L', 'G') and kb == ka and a.key == b.key:
        res = 'yes' if overlap(a, b) else 'no'
    elif ka == 'P' and kb == 'P' and a.key == b.key and a.lvl == b.lvl:
        res = 'yes' if overlap(a, b) else 'no'
    elif ka in ('L', 'G') and kb in ('L', 'G'):
        res = 'no'
        if ka == 'L' and a.taken and kb == 'L' and b.taken:
            res = 'no'          # two distinct address-taken locals do not alias each other
    elif ka == 'U' or kb == 'U':
        o = b if ka == 'U' else a
        res = 'maybe' if ml(o) or o.kind == 'U' else 'no'
    else:
        # one of L / G against P (or P against P with another base)
        x, y = (a, b) if ka != 'P' else (b, a)
        if x.kind == 'P' and y.kind == 'P':
            res = 'maybe'
        elif x.kind == 'G':
            res = 'maybe'
        elif x.kind == 'L':
            res = 'maybe' if x.taken else 'no'
    if res == 'yes' and not cert:
        res = 'maybe'
    return res


def verdict(m, passed):
    """classify moving statement m past the statements `passed` -> (class, reason)"""
    maybe = None
    for s in passed:
        if s.control:
            return 'needs-human', 'crosses control statement'
        if m.call or s.call:
            other = s if m.call else m
            both = m.call and s.call
            mem = [a for a in other.acc if a.kind in ('G', 'P', 'U', 'C') or (a.kind == 'L' and a.taken)]
            if both or mem:
                return 'needs-human', 'crosses a call (lines %d, %d): the callee may touch what it passes' % (m.line, s.line)
        for a in m.acc:
            for b in s.acc:
                r = pair(a, b)
                if r == 'yes':
                    return 'illegal', 'line %d %s vs line %d %s: %s' % (
                        m.line, 'writes' if a.w else 'reads', s.line, 'writes' if b.w else 'reads', describe(a, b))
                if r == 'maybe' and maybe is None:
                    maybe = 'line %d vs line %d: may alias (%s)' % (m.line, s.line, describe(a, b))
        if (m.opaque or s.opaque) and maybe is None:
            maybe = 'statement not decoded (line %d / %d)' % (m.line, s.line)
    if maybe:
        return 'needs-human', maybe
    return 'legal', ''


def describe(a, b):
    def d(x):
        return '%s%s%s' % (x.kind, '' if x.key is None else ' k%d' % x.key, '' if x.off is None else '+%d' % x.off)
    return '%s / %s' % (d(a), d(b))


# ---------------------------------------------------------------------------------------------- enumeration
CTRL = R.CTRL


def segments(toks, vi):
    segs = R.stmt_segments(toks)

    def line_of(ts):
        return R.seg_line(ts)
    return [analyse(s, vi, CTRL, line_of) for s in segs], segs


def enumerate_moves(toks, ex, labels, vi, dist, cross):
    """-> [(kind, desc, new ex, class, reason, info dict)] sorted legal first"""
    stmts, segs = segments(toks, vi)
    out = []
    for i, s in enumerate(segs):
        st = stmts[i]
        if not (st.simple and not any(p[2] in labels for t in s for p in t.keys())):
            continue
        a0, a1 = s[0].off, s[-1].end
        for step in (1, -1):
            d = x = 0
            j = i + step
            passed = []
            while 0 <= j < len(segs):
                t = segs[j]
                tst = stmts[j]
                if tst.marker:
                    j += step
                    continue
                ctl = tst.control or any(p[2] in labels for tt in t for p in tt.keys())
                if ctl:
                    x += 1
                    if x > cross:
                        break
                d += 1
                if d > dist:
                    break
                passed.append(tst)
                if step == 1:
                    j1 = t[-1].end
                    new = ex[:a0] + ex[a1:j1] + ex[a0:a1] + ex[j1:]
                else:
                    j0 = t[0].off
                    new = ex[:j0] + ex[a0:a1] + ex[j0:a0] + ex[a1:]
                kind = 'movexblk' if x else ('swapstmt' if d == 1 else 'movestmt')
                cls, why = verdict(st, passed)
                if x and cls == 'legal':
                    cls, why = 'needs-human', 'crosses control statement'
                out.append({'kind': kind, 'dist': d + 3 * x, 'new': new, 'cls': cls, 'why': why,
                            'from': st.line, 'to': tst.line, 'dir': 'down' if step == 1 else 'up', 'n': d,
                            'issue': same_line(stmts, i, j)})
                j += step
    rank = {'legal': 0, 'needs-human': 1, 'illegal': 2}
    out.sort(key=lambda e: (rank[e['cls']], e['dist']))
    seen, uniq = set(), []
    for e in out:
        h = hash(e['new'])
        if h in seen:
            continue
        seen.add(h)
        uniq.append(e)
    return uniq


def same_line(stmts, i, j):
    """note when the moved statement shares its source line with another IL statement (a compiler-made copy)"""
    n = sum(1 for k, s in enumerate(stmts) if not s.marker and s.simple and s.line == stmts[i].line)
    return 'shares line with %d IL statements' % (n - 1) if n > 1 else ''


# ---------------------------------------------------------------------------------------------- one function
def source_lines(meta):
    try:
        return open(meta['real'], errors='replace').read().split('\n')
    except OSError:
        return []


def line_text(lines, n):
    if 0 < n <= len(lines):
        return lines[n - 1].strip()[:90]
    return ''


class Skip(Exception):
    pass


def search(spec, a, sc, lock, outf):
    unit, fn = spec.split(':')
    addr = int(fn, 16)
    d = os.path.join(a.set_root, os.path.basename(unit))
    if not os.path.exists(os.path.join(d, 'meta.json')):
        C.capture(unit, out=d, quiet=True)
    u = IL.Unit(d)
    try:
        f = u.find(fn)
    except LookupError as e:
        raise Skip('no front-end output for the function: %s' % e)
    toks, syms = u.body(f)
    ex = u.data['ex']
    vi = VarInfo(u, syms)
    labels = set(r.f['key'] for r in syms if r.kind == 3)
    moves = enumerate_moves(toks, ex, labels, vi, a.dist, a.cross)
    total = len(moves)
    if a.cap and len(moves) > a.cap:
        # keep all legal / needs-human first, then illegal ones, nearest first, up to the cap
        moves = moves[:a.cap]
    name = f.f['name']
    from permuter import coff
    ref = M.fn_sig(coff.Obj(os.path.join(u.dir, 'ref.obj')), name)
    base = sc.score(addr, u.meta['unit'], os.path.join(u.dir, 'ref.obj'))
    lines = source_lines(u.meta)
    srcname = os.path.basename(u.meta['real'])
    res = []
    deadline = time.time() + a.fn_timeout

    def one(e):
        if time.time() > deadline:
            return dict(e, rc=-998, score=None, changed=None)
        tag = 'ils-%x-%d' % (addr, e['_n'])
        rc, obj, log, w = C.run(u.dir, files={'ex': e['new']}, tag=tag, objname='%s.obj' % tag, timeout=a.c2_timeout)
        r = dict(e, rc=rc, score=None, changed=None)
        if rc == 0 and obj:
            try:
                r['changed'] = M.fn_sig(coff.Obj(obj), name) != ref
                with lock:
                    r['score'] = sc.score(addr, u.meta['unit'], obj)
            except Exception as ex_:  # pylint: disable=broad-except
                r['why'] += ' [score error %r]' % ex_
        shutil.rmtree(w, ignore_errors=True)
        if obj and os.path.exists(obj):
            try:
                os.remove(obj)
            except OSError:
                pass
        return r
    for n, e in enumerate(moves):
        e['_n'] = n
    with ThreadPoolExecutor(a.jobs) as exr:
        for r in exr.map(one, moves):
            res.append(r)
    ok = [r for r in res if r['score'] is not None]
    fails = sum(1 for r in res if r['rc'] != 0)
    cls_n = {}
    for e in moves:
        cls_n[e['cls']] = cls_n.get(e['cls'], 0) + 1
    srcfile = os.path.join('src', srcname)
    rows = []
    for r in ok:
        if base is not None and r['score'] < base + 0.005:
            continue
        rows.append(r)
    rows.sort(key=lambda r: (-r['score']))
    best_legal = max([r['score'] for r in ok if r['cls'] == 'legal'] + ([base] if base is not None else [None]),
                     key=lambda v: -1 if v is None else v)
    summary = {'addr': addr, 'unit': os.path.basename(unit), 'base': base, 'moves': total, 'run': len(res),
               'fails': fails, 'cls': cls_n,
               'best_legal': best_legal,
               'best_raw': max([r['score'] for r in ok] or [None], key=lambda v: -1 if v is None else v),
               'timeouts': sum(1 for r in res if r['rc'] == -998), 'res': res}
    with lock:
        outf.write('FN\t0x%x\t%s\t%s\t%s\t%d\t%d\t%d\t%s\t%s\t%s\t%d\n' % (
            addr, summary['unit'], '' if base is None else '%.2f' % base, '' if best_legal is None else '%.2f' % best_legal,
            total, len(res), fails, cls_n.get('legal', 0), cls_n.get('needs-human', 0), cls_n.get('illegal', 0),
            summary['timeouts']))
        for r in rows:
            outf.write('MV\t0x%x\t%s\t%.2f\t%s\t%s\t%s:%d\t%s\t%s:%d\t%s\t%s\t%s\t%s\n' % (
                addr, summary['unit'], r['score'], r['kind'], r['cls'], srcfile, r['from'], line_text(lines, r['from']),
                srcfile, r['to'], line_text(lines, r['to']), r['dir'] + ' %d' % r['n'], r['why'].replace('\t', ' '),
                r['issue']))
        outf.flush()
    return summary


def read_gl_scores(path):
    rows = []
    with open(path) as fh:
        hdr = fh.readline().rstrip('\n').split('\t')
        for ln in fh:
            p = ln.rstrip('\n').split('\t')
            if len(p) < len(hdr):
                continue
            rows.append(dict(zip(hdr, p)))
    return rows


def searched_set():
    """addresses b245 / b246 already ran the IL search on (their notes)"""
    s = set()
    for tag in ('b245', 'b246'):
        p = os.path.join(SHARED, 'notes', 'workers', tag + '.md')
        if os.path.exists(p):
            txt = open(p, errors='replace').read()
            if tag == 'b245':
                # rows with IL search: BIN 1 and BIN 2 and the "IL none" lines
                for m in re.finditer(r'\| (?:1 store/statement order|2 slot offset) \| \d+ \| ([^|]+)\|', txt):
                    s.update(int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]+', m.group(1)))
                for line in txt.split('\n'):
                    if line.startswith('- IL none') or 'IL ' in line and line.startswith('- FN'):
                        s.update(v for v in (int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]+', line)) if v >= 0x400000)
            else:
                for line in txt.split('\n'):
                    if line.startswith('| 0x'):
                        s.update(int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]+', line.split('|')[1]))
    return s


def population(maxn=0, exclude=True, below=100.0):
    ds = os.path.join(SHARED, 'notes', 'diffsites.tsv')
    rows = read_gl_scores(ds)
    skip = searched_set() if exclude else set()
    pop = []
    for r in rows:
        addr = int(r['addr'], 16)
        if addr in skip:
            continue
        if float(r['score']) >= below:
            continue
        pop.append((int(r['sites_collapsed']), int(r['size']), addr, r['unit'], float(r['score'])))
    pop.sort()
    return pop[:maxn] if maxn else pop


# ---------------------------------------------------------------------------------------------- commands
def cmd_pop(a):
    pop = population(a.max, not a.include_searched)
    if a.lists:
        # one list file per worker process; a unit goes whole to one worker (one capture per unit); each worker's
        # list is in the global order (fewest sites first, then size)
        d, n = a.lists, a.parts
        os.makedirs(d, exist_ok=True)
        first = {}
        for p in pop:
            first.setdefault(p[3], len(first))
        buckets = [[] for _ in range(n)]
        load = [0] * n
        unit_order = sorted(first, key=lambda u: first[u])
        for u in unit_order:
            w = load.index(min(load))
            fs = [p for p in pop if p[3] == u]
            buckets[w].extend(fs)
            load[w] += len(fs)
        for i, b in enumerate(buckets):
            b.sort()
            with open(os.path.join(d, 'list%d.txt' % i), 'w') as fh:
                for p in b:
                    fh.write('%s:0x%x  # sites %d size %d score %.2f\n' % (p[3], p[2], p[0], p[1], p[4]))
        print('%d functions in %d lists, units per list: %s' % (len(pop), n, load))
        return
    for p in pop:
        print('%d\t%d\t0x%x\t%s\t%.2f' % p)
    print('# %d functions' % len(pop), file=sys.stderr)


def cmd_run(a):
    if a.list:
        specs = []
        for ln in open(a.list):
            ln = ln.split('#')[0].strip()
            if ln:
                specs.append(ln)
    elif a.addrs:
        pop = {('0x%x' % p[2]): p for p in population(0, False)}
        specs = []
        for x in a.addrs:
            x = '0x%x' % int(x, 16)
            if x not in pop:
                print('%s: not in diffsites below 100' % x)
                continue
            specs.append('%s:%s' % (pop[x][3], x))
    else:
        specs = ['%s:0x%x' % (p[3], p[2]) for p in population(a.max, not a.include_searched)]
    os.makedirs(a.set_root, exist_ok=True)
    sc = C.Score()
    lock = threading.Lock()
    import slots
    t0 = time.time()
    done = {}
    if os.path.exists(a.out):
        for ln in open(a.out):
            if ln.startswith('FN\t'):
                done[ln.split('\t')[1]] = 1
    with slots.hold(cpu=a.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        with open(a.out, 'a') as outf:
            for spec in specs:
                unit, fn = spec.split(':')
                if '0x%x' % int(fn, 16) in done:
                    continue
                if a.budget_s and time.time() - t0 > a.budget_s:
                    outf.write('STOP\t%s\tbudget\n' % spec)
                    print('budget reached before', spec)
                    break
                t1 = time.time()
                try:
                    s = search(spec, a, sc, lock, outf)
                    print('%s base %s moves %d run %d (legal %d nh %d ill %d) best legal %s raw %s  %.0fs' % (
                        spec, '-' if s['base'] is None else '%.2f' % s['base'], s['moves'], s['run'],
                        s['cls'].get('legal', 0), s['cls'].get('needs-human', 0), s['cls'].get('illegal', 0),
                        s['best_legal'], s['best_raw'], time.time() - t1))
                except Skip as e:
                    outf.write('SKIP\t%s\t%s\n' % (fn, e))
                    print('%s: SKIP %s' % (spec, e))
                except SystemExit as e:
                    outf.write('SKIP\t%s\tcapture failed: %s\n' % (fn, str(e)[:160].replace('\n', ' ')))
                    print('%s: SKIP capture failed' % spec)
                except Exception as e:  # pylint: disable=broad-except
                    outf.write('SKIP\t%s\terror %r\n' % (fn, e))
                    print('%s: SKIP error %r' % (spec, e))
                outf.flush()
                sys.stdout.flush()
    return 0


def parse_out(paths):
    fns, mvs, skips = {}, [], {}
    for p in paths:
        if not os.path.exists(p):
            continue
        for ln in open(p, errors='replace'):
            f = ln.rstrip('\n').split('\t')
            if f[0] == 'FN':
                fns[f[1]] = f
            elif f[0] == 'MV':
                mvs.append(f)
            elif f[0] == 'SKIP':
                skips[f[1]] = f[2] if len(f) > 2 else ''
    return fns, mvs, skips


def cmd_merge(a):
    fns, mvs, skips = parse_out(a.files)
    sizes = {}
    for r in read_gl_scores(os.path.join(SHARED, 'notes', 'diffsites.tsv')):
        sizes[r['addr']] = (r['size'], r['sites_collapsed'])
    byfn = {}
    for m in mvs:
        byfn.setdefault(m[1], []).append(m)
    rows = []
    for addr, m_list in byfn.items():
        fnrow = fns.get(addr)
        base = float(fnrow[3]) if fnrow and fnrow[3] else None
        for m in m_list:
            rows.append(dict(addr=addr, unit=m[2], size=sizes.get(addr, ('?', '?'))[0], base=base, score=float(m[3]),
                             kind=m[4], cls=m[5], frm=m[6], frm_t=m[7], to=m[8], to_t=m[9], how=m[10], why=m[11],
                             note=m[12] if len(m) > 12 else ''))
    hdr = ['addr', 'unit', 'size', 'score_before', 'best_legal_score', 'kind', 'result_score', 'class', 'from', 'from_text',
           'to', 'to_text', 'move', 'why', 'note']
    out = ['\t'.join(hdr)]
    for addr, fnrow in sorted(fns.items()):
        legal_best = fnrow[4]
        ms = sorted(byfn.get(addr, []), key=lambda m: -float(m[3]))
        if not ms:
            out.append('\t'.join([addr, fnrow[2], sizes.get(addr, ('?', '?'))[0], fnrow[3], legal_best, 'none', '', 'none', '', '', '', '', '', '', '']))
        for m in ms:
            out.append('\t'.join([addr, m[2], sizes.get(addr, ('?', '?'))[0], fnrow[3], legal_best, m[4], m[3], m[5], m[6], m[7],
                                  m[8], m[9], m[10], m[11], m[12] if len(m) > 12 else '']))
    for addr, why in sorted(skips.items()):
        out.append('\t'.join([addr, '', '', '', '', 'skipped', '', 'skipped', '', '', '', '', '', why, '']))
    open(a.tsv, 'w').write('\n'.join(out) + '\n')
    write_md(a, fns, rows, skips)
    print('wrote', a.tsv, a.md)


def write_md(a, fns, rows, skips):
    """notes/ilsweep.md: legal HITs, legal GAINs by points, needs-human, illegal raw hits, totals and coverage"""
    def best_per_fn(cls, hit, minpts=0.0):
        best = {}
        for r in rows:
            if r['cls'] != cls:
                continue
            if hit != (r['score'] >= 99.995):
                continue
            if not hit and r['score'] - (r['base'] or 0) < minpts:
                continue
            cur = best.get(r['addr'])
            if cur is None or r['score'] > cur['score']:
                best[r['addr']] = r
        return best

    def alts(addr, r):
        """other moves of the same function with the same score and class (different statements)"""
        n = [x for x in rows if x['addr'] == addr and x['cls'] == r['cls'] and abs(x['score'] - r['score']) < 0.005
             and (x['frm'], x['to']) != (r['frm'], r['to'])]
        pairs = sorted(set((x['frm'].split(':')[-1], x['to'].split(':')[-1]) for x in n))
        return ' alt: ' + ', '.join('%s>%s' % p for p in pairs[:4]) if pairs else ''

    def line(r):
        f, t = r['frm'].replace('\\', '/'), r['to'].replace('\\', '/')
        pos = 'after' if r['how'].startswith('down') else 'before'
        return '| %s | %s | %s | %.2f -> %.2f | %s | `%s` %s | %s %s `%s` | %s%s |' % (
            r['addr'], r['unit'], r['size'], r['base'] or 0, r['score'], r['kind'], r['frm_t'].replace('|', '/'), f,
            pos, t, r['to_t'].replace('|', '/'), r['how'] + ('; ' + r['note'] if r['note'] else ''), alts(r['addr'], r))
    th = ('| addr | unit | size | score | kind | statement to move (text, file:line) | put it | how |\n'
          '|---|---|---|---|---|---|---|---|')
    md = ['# ilsweep: IL statement-move search with a legality filter (tools/ilsweep.py)', '',
          'Raw per-function output: build/scratch-ilsweep/sweep*.tsv in the ilsweep worktree (not committed); notes/ilsweep.tsv has',
          'every gaining move. A move = one IL assignment statement moved past 1..8 neighbouring statements (1 = swap): "put it',
          'after line T" means the statement ends up right after the statement at line T (`down N` = it passed N statements),',
          '"before" likewise. Lines are the unit source lines as the front end numbered them (`note` when one source line holds',
          'several IL statements). Classes: legal = no dependence or alias the model can see; needs-human = may alias / not',
          'decoded / crosses a call; illegal = a definite use-before-definition or write conflict (raw hit only). The tool edited',
          'no source: matchers apply the move in source and gate it (score, firstdiff, equiv, fporder, rtgate; G71: the moved',
          'statement\'s instructions must leave the diff). Rule G103: still read the two lines once before trusting `legal`.', '']
    for title, cls, hit, minpts in (('Legal HITs (reach 100)', 'legal', True, 0),
                                    ('Legal GAINs (by points gained, +0.005 or more)', 'legal', False, 0.005),
                                    ('Needs-human HITs (reach 100; read before using)', 'needs-human', True, 0),
                                    ('Needs-human GAINs (+1.0 or more; the rest are in the tsv)', 'needs-human', False, 1.0)):
        best = best_per_fn(cls, hit, minpts)
        md += ['## %s: %d functions' % (title, len(best)), '']
        if best:
            md += [th]
            for r in sorted(best.values(), key=lambda r: -(r['score'] - (r['base'] or 0))):
                md.append(line(r))
        md += ['']
    ill = best_per_fn('illegal', True)
    illg = best_per_fn('illegal', False, 1.0)
    md += ['## Illegal raw HITs: %d functions (illegal gains of +1.0 or more: %d functions, in the tsv)' % (len(ill), len(illg)), '']
    if ill:
        md += [th] + [line(r) for r in sorted(ill.values(), key=lambda r: r['addr'])] + ['']
    nfn = len(fns)

    def tot(i):
        return sum(int(f[i]) for f in fns.values() if len(f) > i and f[i] != '')
    scored = set(r['addr'] for r in rows)
    raw_hit = set(r['addr'] for r in rows if r['score'] >= 99.995)
    legal_hit = set(r['addr'] for r in rows if r['score'] >= 99.995 and r['cls'] == 'legal')
    raw_gain = set(r['addr'] for r in rows) - raw_hit
    legal_gain = set(r['addr'] for r in rows if r['score'] < 99.995 and r['cls'] == 'legal') - legal_hit
    nh_only = set(r['addr'] for r in rows if r['cls'] == 'needs-human') - legal_hit - legal_gain
    md += ['## Totals and coverage', '',
           '- functions searched: %d; skipped: %d' % (nfn, len(skips)),
           '- moves enumerated %d, run through c2 %d (per-function cap; legal first, then needs-human, then illegal); '
           'c2 failed on %d; stopped for the per-function time limit: %d' % (tot(5), tot(6), tot(7), tot(11)),
           '- classified before the cap: legal %d, needs-human %d, illegal %d' % (tot(8), tot(9), tot(10)),
           '- functions with a RAW hit (100): %d; with a LEGAL hit: %d' % (len(raw_hit), len(legal_hit)),
           '- functions with a raw gain below 100: %d; with a legal gain: %d; with only needs-human gains: %d' % (
               len(raw_gain - raw_hit), len(legal_gain), len(nh_only)),
           '- functions with no move that raises the score: %d' % (nfn - len(scored)), '']
    if skips:
        md += ['### Skipped', '']
        for k, v in sorted(skips.items()):
            md.append('- %s: %s' % (k, v.replace('capture failed: c2replay: no such unit ?', 'no source unit (unit column is ? in diffsites: stub or unmapped function)')))
        md.append('')
    open(a.md, 'w').write('\n'.join(md) + '\n')


# ---------------------------------------------------------------------------------------------- selftest
def synthetic_selftest():
    ok = 0
    bad = []

    def chk(name, got, want):
        nonlocal ok
        if got == want:
            ok += 1
        else:
            bad.append('%s: got %r want %r' % (name, got, want))

    def S(*acc, call=False, opaque=False, line=1, control=False):
        s = Stmt()
        s.acc, s.call, s.opaque, s.control, s.line = list(acc), call, opaque, control, line
        s.marker = s.simple = False
        return s
    L = lambda k, w, off=0, taken=False: Acc('L', k, 0, off, w, taken)   # noqa: E731
    P = lambda k, w, off=0: Acc('P', k, 1, off, w, True)                  # noqa: E731
    G = lambda k, w, off=0: Acc('G', k, 0, off, w, True)                  # noqa: E731
    chk('def before use', verdict(S(L(1, True), line=1), [S(L(1, False), line=2)])[0], 'illegal')
    chk('use passes def', verdict(S(L(1, False), line=1), [S(L(1, True), line=2)])[0], 'illegal')
    chk('write-write', verdict(S(L(1, True)), [S(L(1, True))])[0], 'illegal')
    chk('independent locals', verdict(S(L(1, True), L(2, False)), [S(L(3, True), L(4, False))])[0], 'legal')
    chk('read-read same', verdict(S(L(1, False)), [S(L(1, False))])[0], 'legal')
    chk('struct members disjoint', verdict(S(L(1, True, 0)), [S(L(1, True, 4))])[0], 'legal')
    chk('struct member overlap', verdict(S(L(1, True, 4)), [S(L(1, False, 4))])[0], 'illegal')
    chk('whole struct vs member', verdict(S(Acc('L', 1, 0, None, True, False)), [S(L(1, False, 8))])[0], 'illegal')
    chk('same base member same off', verdict(S(P(1, True, 8)), [S(P(1, False, 8))])[0], 'illegal')
    chk('same base member other off', verdict(S(P(1, True, 8)), [S(P(1, True, 16))])[0], 'legal')
    chk('other base pointers', verdict(S(P(1, True, 8)), [S(P(2, False, 8))])[0], 'needs-human')
    chk('pointer vs global', verdict(S(P(1, True, 8)), [S(G(9, False))])[0], 'needs-human')
    chk('pointer vs plain local', verdict(S(P(1, True, 8)), [S(L(5, True))])[0], 'legal')
    chk('pointer vs taken local', verdict(S(P(1, True, 8)), [S(L(5, True, 0, True))])[0], 'needs-human')
    chk('call vs pointer store', verdict(S(P(1, True, 8)), [S(Acc('C', None, None, None, True), call=True)])[0], 'needs-human')
    chk('call vs plain locals', verdict(S(L(1, True)), [S(Acc('C', None, None, None, True), L(2, False), call=True)])[0], 'legal')
    chk('opaque never illegal', verdict(S(L(1, True)), [S(Acc('L', 1, 0, 0, True, False, False), opaque=True)])[0], 'needs-human')
    chk('unknown mem vs pointer', verdict(S(Acc('U', None, None, None, True)), [S(P(1, False))])[0], 'needs-human')
    chk('control crossing', verdict(S(L(1, True)), [S(control=True)])[0], 'needs-human')
    return ok, bad


# hand verdicts: (addr, unit file, source rev or None = the working tree, score of the move in question, expectation)
# 'reject' = b245 / b246 read the moved statement as illegal: NO legal move may reach that score.
# 'accept' = they landed it: SOME legal move must reach that score.
CASES = [
    # b246 rejected (source unchanged)
    ('0x432310', 'hud.cpp', None, 99.28, 'reject'),
    ('0x430300', 'hud.cpp', None, 97.90, 'reject'),
    ('0x490e50', 'pickupmanager.cpp', None, 96.70, 'reject'),
    ('0x50d890', 'bezier.cpp', None, 77.78, 'reject'),
    ('0x4827c0', 'bloodhound.cpp', 'integration', 87.23, 'reject'),
    # b245 rejected (source unchanged)
    ('0x509600', 'sphere.cpp', None, 98.82, 'reject'),
    ('0x403bf0', 'carbuilderbrick.cpp', None, 97.96, 'reject'),
    ('0x46e770', 'worldsnow.cpp', None, 99.26, 'reject'),
    # b246 accepted (source before the b246 commits = integration)
    ('0x45a740', 'mechai.cpp', 'integration', 100.0, 'accept'),
    ('0x4d9970', 'displaytexture.cpp', 'integration', 100.0, 'accept'),
    ('0x4f68f0', 'animtrack.cpp', 'integration', 99.51, 'accept'),
    ('0x48e570', 'tbweapon.cpp', 'integration', 99.22, 'accept'),
    ('0x47a000', 'skidmark.cpp', 'integration', 98.52, 'accept'),
    ('0x43d2d0', 'reverb.cpp', 'integration', 97.75, 'accept'),
    ('0x4827c0', 'bloodhound.cpp', 'integration', 82.35, 'accept'),
    ('0x4d40a0', 'occlusion.cpp', 'integration', 97.89, 'accept'),
    # b245 accepted (source before the b245 commits)
    ('0x4f14e0', 'wavstream.cpp', '1f122b20^', 100.0, 'accept'),
    ('0x453500', 'aicontroller.cpp', '1f122b20^', 100.0, 'accept'),
    ('0x454d80', 'bonusai.cpp', '823df236^', 98.72, 'accept'),
    ('0x463f40', 'unk463b60.cpp', '823df236^', 98.37, 'accept'),
]


def case_set(root, unit, rev):
    """saved set for the unit at a git revision (None = working tree)"""
    tag = 'wt' if rev is None else re.sub(r'[^0-9A-Za-z]', '_', rev)
    d = os.path.join(root, tag, unit)
    if os.path.exists(os.path.join(d, 'meta.json')):
        return d
    if rev is None:
        C.capture(unit, out=d, quiet=True)
        return d
    old = os.path.join(ROOT, 'build', 'scratch-ilsweep', 'old', tag)
    os.makedirs(old, exist_ok=True)
    txt = subprocess.run(['git', 'show', '%s:src/%s' % (rev, unit)], cwd=ROOT, capture_output=True).stdout
    open(os.path.join(old, unit), 'wb').write(txt)
    C.capture(unit, src=os.path.join(old, unit), out=d, quiet=True)
    return d


def cmd_selftest(a):
    ok, bad = synthetic_selftest()
    print('synthetic: %d ok, %d FAILED' % (ok, len(bad)))
    for b in bad:
        print('  ' + b)
    rc = 1 if bad else 0
    if a.no_c2:
        return rc
    root = os.path.join(ROOT, 'build', 'c2replay', 'ilsweep-val')
    sc = C.Score()
    lock = threading.Lock()
    import slots
    results = []
    with slots.hold(cpu=a.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        for addr, unit, rev, want, exp in CASES:
            tag = 'wt' if rev is None else re.sub(r'[^0-9A-Za-z]', '_', rev)
            case_set(root, unit, rev)
            ns = argparse.Namespace(set_root=os.path.join(root, tag), dist=8, cross=0, cap=0, jobs=a.jobs,
                                    fn_timeout=900, c2_timeout=100)
            with open(os.devnull, 'w') as nul:
                s = search('%s:%s' % (unit, addr), ns, sc, lock, nul)
            hits = [r for r in s['res'] if r['score'] is not None and r['score'] >= want - 0.015]
            legal = [r for r in hits if r['cls'] == 'legal']
            nh = [r for r in hits if r['cls'] == 'needs-human']
            if exp == 'reject':
                good = not legal
            else:
                good = bool(legal)
            line = '%s %-22s %-6s base %s want %.2f: moves at that score %d (legal %d, needs-human %d, illegal %d)  %s' % (
                addr, unit, exp, '-' if s['base'] is None else '%.2f' % s['base'], want, len(hits), len(legal), len(nh),
                len(hits) - len(legal) - len(nh), 'OK' if good else 'WRONG')
            print(line)
            for r in hits[:4]:
                print('      %s line %d %s %d to line %d: %s %s' % (r['kind'], r['from'], r['dir'], r['n'], r['to'], r['cls'], r['why']))
            results.append(good)
    print('validation: %d of %d cases as the hand verdicts' % (sum(results), len(results)))
    return rc or (0 if all(results) else 1)


def cmd_explain(a):
    """print the statements of one function with their accesses, and the classified moves"""
    unit, fn = a.spec.split(':')
    d = os.path.join(a.set_root, os.path.basename(unit))
    if not os.path.exists(os.path.join(d, 'meta.json')):
        C.capture(unit, out=d, quiet=True)
    u = IL.Unit(d)
    toks, syms = u.body(u.find(fn))
    vi = VarInfo(u, syms)
    labels = set(r.f['key'] for r in syms if r.kind == 3)
    stmts, segs = segments(toks, vi)
    lines = source_lines(u.meta)
    for s, sg in zip(stmts, segs):
        if s.marker:
            continue
        print('line %d%s%s%s %s' % (s.line, ' simple' if s.simple else '', ' opaque' if s.opaque else '',
                                    ' call' if s.call else '', line_text(lines, s.line)))
        print('    ' + ', '.join(repr(x) for x in s.acc))
    for e in enumerate_moves(toks, u.data['ex'], labels, vi, a.dist, a.cross):
        print('%-12s %-11s line %d %s %d to %s line %d  %s' % (e['kind'], e['cls'], e['from'], e['dir'], e['n'], '', e['to'], e['why']))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--no-c2', action='store_true', help='selftest: synthetic checks only')
    ap.add_argument('--jobs', type=int, default=4)
    sub = ap.add_subparsers(dest='cmd')
    p = sub.add_parser('run')
    p.add_argument('addrs', nargs='*')
    p.add_argument('--list')
    p.add_argument('--out', default=os.path.join(ROOT, 'build', 'scratch-ilsweep', 'sweep.tsv'))
    p.add_argument('--jobs', type=int, default=4)
    p.add_argument('--cap', type=int, default=220)
    p.add_argument('--dist', type=int, default=8)
    p.add_argument('--cross', type=int, default=0)
    p.add_argument('--max', type=int, default=0)
    p.add_argument('--budget-s', type=float, default=0)
    p.add_argument('--fn-timeout', type=float, default=420)
    p.add_argument('--c2-timeout', type=float, default=100)
    p.add_argument('--include-searched', action='store_true')
    p.add_argument('--set-root', default=os.path.join(ROOT, 'build', 'c2replay', 'ilsweep'))
    p.set_defaults(f=cmd_run)
    p = sub.add_parser('explain')
    p.add_argument('spec')
    p.add_argument('--dist', type=int, default=8)
    p.add_argument('--cross', type=int, default=0)
    p.add_argument('--set-root', default=os.path.join(ROOT, 'build', 'c2replay', 'ilsweep'))
    p.set_defaults(f=cmd_explain)
    p = sub.add_parser('pop')
    p.add_argument('--max', type=int, default=0)
    p.add_argument('--include-searched', action='store_true')
    p.add_argument('--lists', help='write per-worker list files into this directory')
    p.add_argument('--parts', type=int, default=4)
    p.set_defaults(f=cmd_pop)
    p = sub.add_parser('merge')
    p.add_argument('files', nargs='+')
    p.add_argument('--md', default=os.path.join(SHARED, 'notes', 'ilsweep.md'))
    p.add_argument('--tsv', default=os.path.join(SHARED, 'notes', 'ilsweep.tsv'))
    p.set_defaults(f=cmd_merge)
    a = ap.parse_args()
    if a.selftest:
        return cmd_selftest(a)
    if not a.cmd:
        ap.print_help()
        return 2
    return a.f(a) or 0


if __name__ == '__main__':
    sys.exit(main())
