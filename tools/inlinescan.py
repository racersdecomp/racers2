#!/usr/bin/env python
"""tools/inlinescan.py - call sites one binary has and the other has not (worker b227)

    (also runnable as `python tools/inlsites.py --scan ...` - plan_1214 2.4 folded it into inlsites; this file
     stays the implementation and the old command keeps working)

    python tools/inlinescan.py                      # ranked callee report over every function < 100%
    python tools/inlinescan.py 0xADDR [0xADDR ...]  # per-function call differences
    python tools/inlinescan.py --check N            # noise check: N random 100% functions (must flag none)
    options: --build DIR (default <worktree>/build: LEGORacers2.exe/.map + reccmp.json from tools/cmp.sh),
             --top N (report rows, default 40), --callers (list the callers under each callee), --all (keep
             library callees >= GAME_END and unmapped ours-only calls into CRT/SDK code)

For each paired function the direct `call` targets of both binaries are counted, our targets mapped back to
original addresses (reccmp.json pairing, a jmp thunk, or FUN_<addr> in our symbol name); a target with no pairing
keeps our symbol name. Per callee and function the count difference is one of two kinds:
  (a) OURS calls F more often than the original: the original expanded F (it was inline in its header, or our
      inline budget refuses a site the original's accepted), or the original has no F at all (a body we split out);
  (b) the ORIGINAL calls G more often: we expanded G (inline in our header / budget) or wrote its body by hand.
Each callee row says whether OUR copy is an inline function (map flag `i`: defined in a class body / `inline`):
`ours-inline` on a kind (a) row means the declaration is already inline and the difference is the inline BUDGET
(tools/inlinecheck.py, rules I1 I2 I7), not where the function is defined.
Counting is per function (not per aligned block): a call moved to another place inside the same function does
not show; a call replaced by a call of another callee shows as one (a) row plus one (b) row (look for both).
Indirect calls (vtable, pointer) are not counted. Callers are ranked by reach: number of unmatched callers and
their unmatched bytes (size * (1 - score)).
"""
import argparse
import bisect
import json
import os
import builddir
import random
import re
import sys
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import inlsites as IS  # noqa: E402  (Image, decode, orig function sizes, EXE path)


def load_map(path):
    """[(addr, name, obj, inline_flag)] of our .text symbols, sorted"""
    syms = []
    for ln in open(path, errors='replace'):
        m = re.match(r'\s*0001:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+((?:[fi]\s+)*)(\S+)?', ln)
        if m:
            syms.append((int(m.group(2), 16), m.group(1), m.group(4) or '', 'i' in m.group(3).split()))
    syms.sort()
    return syms


class Scan:
    def __init__(self, bdir):
        self.img_o = IS.Image(IS.EXE)
        self.osz, self.onames, _ = IS.load_orig_funcs()
        self.img_r = IS.Image(os.path.join(bdir, 'LEGORacers2.exe'))
        syms = load_map(os.path.join(bdir, 'LEGORacers2.map'))
        self.raddrs = [s[0] for s in syms]
        self.rname = {}
        self.rinl = {}
        for a, n, o, i in syms:
            self.rname.setdefault(a, n)
            self.rinl[a] = self.rinl.get(a, False) or i
        rj = json.load(open(os.path.join(bdir, 'reccmp.json')))['data']
        self.rec = {}
        self.o2r = {}
        self.r2o = {}
        for e in rj:
            try:
                oa = int(e['address'], 16)
            except Exception:
                continue
            if e.get('type', 1) != 1:
                continue
            self.rec[oa] = e
            if e.get('recomp'):
                ra = int(e['recomp'], 16)
                self.o2r[oa] = ra
                self.r2o.setdefault(ra, oa)
        self._memo = {}
        self.key2r = {}  # call key -> our address of the callee

    # ---- extents
    def rextent(self, ra):
        k = bisect.bisect_right(self.raddrs, ra)
        end = self.raddrs[k] if k < len(self.raddrs) else ra + 0x4000
        return min(end - ra, 0x8000)

    def rsym(self, ra):
        k = bisect.bisect_right(self.raddrs, ra) - 1
        return self.raddrs[k] if k >= 0 else None

    # ---- call targets
    def _jmp_target(self, img, t):
        ins = IS.decode(img, t, 8)
        if ins and ins[0][2] == 'jmp' and ins[0][3] and ins[0][3][0][0] == 't':
            return ins[0][3][0][1]
        return None

    def orig_target(self, t):
        # a jmp thunk (also a 5-byte jmp followed by padding that functions.csv sizes as 16) -> its target
        j = self._jmp_target(self.img_o, t) if t < IS.GAME_END + 0x40000 else None
        return j if j is not None else t

    def ours_target(self, t):
        if t in self._memo:
            return self._memo[t]
        r = self.r2o.get(t)
        key = None
        if r is None:
            j = self._jmp_target(self.img_r, t)
            if j is not None:
                r = self.r2o.get(j)
                if r is None:
                    t = j
        if r is None:
            m = re.search(r'FUN_00([0-9a-f]{6})', self.rname.get(t, ''))
            if m and int(m.group(1), 16) in self.osz:
                r = int(m.group(1), 16)
        if r is not None:
            r = self.orig_target(r)
        key = r if r is not None else ('ours', self.rname.get(t, '0x%x' % t))
        self.key2r.setdefault(key, t)
        self._memo[t] = (key, self.rinl.get(t, False))
        return self._memo[t]

    # ---- per function
    def calls_orig(self, oa):
        sz = self.osz.get(oa)
        if not sz:
            return None
        c = Counter()
        for a, s, m, ops in IS.decode(self.img_o, oa, sz):
            if m == 'call' and ops and ops[0][0] == 't' and self.img_o.kind(ops[0][1]) == 'code':
                c[self.orig_target(ops[0][1])] += 1
        return c

    def calls_ours(self, oa):
        ra = self.o2r.get(oa)
        if ra is None:
            return None, {}
        c = Counter()
        inl = {}
        for a, s, m, ops in IS.decode(self.img_r, ra, self.rextent(ra)):
            if m == 'call' and ops and ops[0][0] == 't' and self.img_r.kind(ops[0][1]) == 'code':  # not phantom calls (data bytes decoded as code)
                k, i = self.ours_target(ops[0][1])
                c[k] += 1
                inl[k] = inl.get(k, False) or i
        return c, inl

    def diff(self, oa, keep_lib=False):
        co = self.calls_orig(oa)
        cr, inl = self.calls_ours(oa)
        if co is None or cr is None:
            return None
        rows = []
        for k in set(co) | set(cr):
            d = cr[k] - co[k]
            if d == 0:
                continue
            if not keep_lib and isinstance(k, int) and k >= IS.GAME_END:
                continue
            if not keep_lib and not isinstance(k, int) and k[1].startswith(('__', '_', '?_')) and '@@' not in k[1]:
                continue
            rows.append([k, 'a' if d > 0 else 'b', abs(d), co[k], cr[k],
                         inl.get(k, self.rinl.get(self.o2r.get(k), False) if isinstance(k, int) else False), None])
        # FOLD: an (a) callee whose OUR body equals the ORIGINAL body of a (b) callee of the same function = the
        # original linker folded the two (ICF merges only COMDATs = inline / template / compiler-made functions)
        for ra_ in rows:
            if ra_[1] != 'a':
                continue
            sa = self.sig(self.img_r, self.key2r.get(ra_[0]) or self.o2r.get(ra_[0]))
            for rb in rows:
                if rb[1] == 'b' and rb[6] is None and sa and sa == self.sig(self.img_o, rb[0]):
                    ra_[6] = rb[0]
                    rb[6] = ra_[0]
                    break
        return [tuple(r) for r in rows]

    def sig(self, img, a):
        """normalised body of a small function: mnemonics + operands, absolute addresses blanked; None if > 64 B"""
        if not isinstance(a, int):
            return None
        out = []
        for x, s, m, ops in IS.decode(img, a, 80):
            out.append((m, tuple(('A',) if o[0] == 't' or (o[0] == 'i' and o[1] >= 0x400000)
                                 or (o[0] == 'm' and o[2] is None and o[3] is None) else o for o in ops)))
            if m == 'ret' or (m == 'jmp' and len(out) == 1):
                return tuple(out)
            if x + s - a > 64:
                return None
        return None

    def label(self, k):
        if isinstance(k, int):
            e = self.rec.get(k)
            nm = e['name'] if e and e.get('name') else self.onames.get(k, '?')
            ra = self.o2r.get(k)
            sc = e.get('matching') if e else None
            return '0x%x %s%s' % (k, nm, '' if sc is None else ' [%.0f%%]' % (100 * sc))
        return 'ours-only %s' % k[1]

    def callee_inline(self, k):
        if isinstance(k, int):
            ra = self.o2r.get(k)
            return bool(ra and self.rinl.get(ra))
        return None


def score(e):
    return e.get('matching') or 0.0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('addrs', nargs='*')
    ap.add_argument('--build', default=builddir.default())
    ap.add_argument('--check', type=int)
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--callers', action='store_true')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--seed', type=int, default=1)
    a = ap.parse_args()
    S = Scan(a.build)
    if a.addrs:
        for x in a.addrs:
            oa = int(x, 16)
            rows = S.diff(oa, a.all)
            e = S.rec.get(oa, {})
            print('0x%x %s %.2f%%' % (oa, e.get('name', '?'), 100 * score(e)))
            if rows is None:
                print('  not paired')
                continue
            for k, kind, n, no, nr, inl, fold in sorted(rows, key=lambda r: r[1]):
                print('  (%s) %-60s orig %d ours %d%s%s' % (kind, S.label(k), no, nr, '  ours-inline' if inl else '', '  FOLD with ' + S.label(fold) if fold is not None else ''))
        return
    if a.check:
        pool = [oa for oa, e in S.rec.items() if score(e) >= 1.0 and oa < IS.GAME_END and oa in S.osz and oa in S.o2r]
        random.Random(a.seed).shuffle(pool)
        flagged = 0
        for oa in pool[:a.check]:
            rows = S.diff(oa, a.all)
            if rows:
                flagged += 1
                print('FLAG 0x%x %s: %s' % (oa, S.rec[oa].get('name'), ', '.join('(%s) %s' % (r[1], S.label(r[0])) for r in rows)))
        print('%d of %d matched functions flagged' % (flagged, min(a.check, len(pool))))
        return
    reach = defaultdict(lambda: {'a': [], 'b': []})
    inlk = {}
    folds = {}
    nf = 0
    for oa, e in S.rec.items():
        if score(e) >= 1.0 or oa >= IS.GAME_END or oa not in S.o2r:
            continue
        rows = S.diff(oa, a.all)
        if not rows:
            continue
        nf += 1
        ub = S.osz.get(oa, 0) * (1 - score(e))
        for k, kind, n, no, nr, inl, fold in rows:
            reach[k][kind].append((oa, ub, n))
            inlk[k] = inlk.get(k, False) or inl
            if fold is not None:
                folds[k] = fold
    out = []
    for k, d in reach.items():
        for kind in 'ab':
            if d[kind]:
                out.append((len(d[kind]), sum(x[1] for x in d[kind]), k, kind, d[kind]))
    out.sort(key=lambda r: (-r[0], -r[1]))
    print('%d unmatched functions with call differences; %d callee rows' % (nf, len(out)))
    for n, ub, k, kind, lst in out[:a.top]:
        ci = S.callee_inline(k)
        tag = ' ours-inline' if (ci or inlk.get(k)) else ''
        if k in folds:
            tag += '  FOLD with ' + S.label(folds[k])
        print('(%s) callers %3d  unmatched %6.0f B  %s%s' % (kind, n, ub, S.label(k), tag))
        if a.callers:
            for oa, u, c in sorted(lst, key=lambda x: -x[1]):
                e = S.rec[oa]
                print('        0x%x %.2f%% %4.0f B x%d %s' % (oa, 100 * score(e), u, c, e.get('name', '')))


if __name__ == '__main__':
    main()
