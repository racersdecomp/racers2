#!/usr/bin/env python
"""ilgens.py - every available small SOURCE edit of one function, in one representation (deep1-ilinv; library
for ilinv.py, also used by nbsweep.py for its nameglob / reuse1 kinds).

  python tools/ilgens.py 0xADDR [--src FILE] [--families a,b] [-v]     (list the edits)
  python tools/ilgens.py --selftest                                    (every family non-empty on 0x501230)
Library extras: revert_commit / write_prefix(commit, unit, dir, near) rebuild a pre-fix copy of a unit from git (the
commit's hunks in that unit reversed on the current text) for the selftests of ilinv / nbsweep / scopesweep.

A variant = Var(family, kind, desc, hunks, unsafe): hunks = [(old, new)] unique text replacements on the unit file
(the fscore --variant format), so variants of DIFFERENT functions of one unit can be applied together (one compile).
Families (generators reused, not copied):
  re     tools/regscreen_edits.py Fn: unname name dist ltype cmpw  (ltype / cmpw are type hypotheses: unsafe)
  pass   the permuter's meaning-preserving passes (regscreen_edits DEF_PASSES), as token edits
  nb     tools/nbsweep.py NbFn: callobj callarg callboth unname1 accessor ptrwalk split merge rmw (nameglob via own)
  scope  tools/scopesweep.py variants(): hoist split/sink unreuse decltop declfirst initsplit
         forout/forin reuse scope
  own    this file: reuse1 (ONE use of an initialised local replaced by its initialiser, local kept), exprreuse (an
         occurrence of a local's initialiser replaced by the local), declswap (adjacent declarations swapped),
         commute (operands of == != + * & | ^ and < > <= >= with the operator mirrored, simple operands only),
         notzero (!x <-> x == 0, (x) <-> (x != 0) in conditions), incform (i++ / ++i / i += 1 / i = i + 1),
         compound (a op= b <-> a = a op b), nameglob (a global pointer read named in a local right before its
         statement; `{ }` in a switch body), opsplit (`T x = A op B;` -> `T x = A; x op= B;`)
"""
import argparse
import os
import re
import sys
import lr2paths

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-ilinv')
os.makedirs(HERE, exist_ok=True)
os.environ.setdefault('REGSCREEN_WORK', os.path.join(HERE, 'rs'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
NB = TOOLDIR
SC = TOOLDIR
FAMILIES = ['own', 're', 'pass', 'nb', 'scope']


class Var:
    __slots__ = ('family', 'kind', 'desc', 'hunks', 'unsafe', 'span')

    def __init__(self, family, kind, desc, hunks, unsafe=False, span=None):
        self.family, self.kind, self.desc, self.hunks, self.unsafe, self.span = family, kind, desc, hunks, unsafe, span

    def key(self):
        return (self.kind, tuple(self.hunks))


def apply(text, hunks):
    """apply [(old, new)] in order; None if an old text is not unique"""
    for h in hunks:
        old, new = h[0], h[1]
        if text.count(old) != 1:
            return None
        text = text.replace(old, new)
    return text


def hunks_of(old, new, ctx_min=0):
    """minimal [(old, new)] hunks (whole lines, widened until unique in old) turning old into new"""
    import difflib
    a = old.splitlines(True)
    b = new.splitlines(True)
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    out = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            continue
        lo, hi, blo, bhi = i1, i2, j1, j2
        while True:
            ot = ''.join(a[lo:hi])
            if ot and old.count(ot) == 1 and hi - lo >= ctx_min:
                break
            if lo == 0 and hi == len(a):
                break
            if lo > 0:
                lo -= 1
                blo -= 1
            if hi < len(a):
                hi += 1
                bhi += 1
        out.append((''.join(a[lo:hi]), ''.join(b[blo:bhi])))
    # overlapping hunks: merge by re-diffing as one
    chk = apply(old, out)
    if chk != new:
        p = 0
        while p < min(len(old), len(new)) and old[p] == new[p]:
            p += 1
        s = 0
        while s < min(len(old), len(new)) - p and old[-1 - s] == new[-1 - s]:
            s += 1
        lo = old.rfind('\n', 0, p) + 1
        hi = old.find('\n', len(old) - s)
        hi = len(old) if hi < 0 else hi + 1
        nhi = len(new) - (len(old) - hi)
        out = [(old[lo:hi], new[lo:nhi])]
        if apply(old, out) != new:
            return None
    return out


# ------------------------------------------------------------------------------------------ pre-fix sources (selftests)
def revert_commit(commit, unit, text=None, near=None):
    """current text of src/<unit> with the hunks that `commit` made to that file reversed (new -> old), each hunk
    applied only where its new side is unique in the current text (later unrelated edits elsewhere stay). near =
    a substring (e.g. 'FUNCTION: LEGORACERS2 0x501230'): only hunks inside the function that follows it are reverted.
    -> (text, applied, failed). Used by the selftests: the pre-fix copy is rebuilt from git, never from old scratch."""
    import subprocess
    if text is None:
        text = open(lr2paths.srcfile(unit), 'rb').read().decode('latin-1')
    crlf = '\r\n' in text
    t = text.replace('\r\n', '\n')
    d = subprocess.run(['git', 'diff', '-U2', '--no-color', commit + '~1', commit, '--', lr2paths.srcrel(unit)], cwd=ROOT,
                       capture_output=True).stdout.decode('latin-1').replace('\r\n', '\n')
    hunks, cur = [], None
    for line in d.split('\n'):
        if line.startswith('@@'):
            cur = ([], [])
            hunks.append(cur)
        elif cur is not None and line[:1] in (' ', '-', '+'):
            if line[:1] != '+':
                cur[0].append(line[1:])
            if line[:1] != '-':
                cur[1].append(line[1:])
    lo, hi = 0, len(t)
    if near:
        p = t.find(near)
        if p >= 0:
            lo = p
            q = t.find('// FUNCTION:', p + len(near))
            hi = len(t) if q < 0 else q
    ok = bad = 0
    for old, new in hunks:
        o, n = '\n'.join(old) + '\n', '\n'.join(new) + '\n'
        p = t.find(n, lo, hi)
        if p < 0 or t.count(n) != 1:
            bad += 1 if (p >= 0 or not near) else 0
            continue
        t = t[:p] + o + t[p + len(n):]
        hi += len(o) - len(n)
        ok += 1
    return (t.replace('\n', '\r\n') if crlf else t), ok, bad


def write_prefix(commit, unit, dest_dir, near=None):
    """write the reverted copy as dest_dir/<unit> (the unit name must stay: fscore / captures key on it)"""
    os.makedirs(dest_dir, exist_ok=True)
    t, ok, bad = revert_commit(commit, unit, near=near)
    p = os.path.join(dest_dir, unit)
    open(p, 'wb').write(t.encode('latin-1'))
    return p, ok, bad


# ------------------------------------------------------------------------------------------ shared state
_GEN = []


def rsgen():
    if not _GEN:
        import regscreen as RS
        _GEN.append(RS.Gen())
    return _GEN[0]


def _from_unit_texts(family, kind, desc, base_text, file_text, var_text, unsafe):
    if base_text != file_text:
        hs = hunks_of(base_text, var_text)
        if hs is None or apply(file_text, hs) is None:
            return None
    else:
        hs = hunks_of(file_text, var_text)
        if hs is None:
            return None
    return Var(family, kind, desc, hs, unsafe)


def gen_re(path, addr, file_text, kinds=None, passes=None):
    import regscreen_edits as RE
    out = []
    F = RE.Fn(rsgen(), path, addr)
    ks = kinds if kinds is not None else RE.KINDS
    ps = passes if passes is not None else []
    for e in F.edits(ks, 60, ps, 12, False):
        try:
            tx = F.text(e.reps)
        except Exception:  # pylint: disable=broad-except
            continue
        fam = 'pass' if e.kind.startswith('pass:') else 're'
        uns = e.desc.startswith('U') or e.kind in ('ltype', 'cmpw') or e.kind == 'pass:cast_variant'
        v = _from_unit_texts(fam, e.kind, e.desc, F.base_text, file_text, tx, uns)
        if v:
            out.append(v)
    return out


def gen_pass(path, addr, file_text):
    import regscreen_edits as RE
    return gen_re(path, addr, file_text, kinds=[], passes=RE.DEF_PASSES.split(','))


def gen_nb(path, addr, file_text):
    if NB not in sys.path:
        sys.path.insert(0, NB)
    import nbsweep
    out = []
    F = nbsweep.NbFn(rsgen(), path, addr)
    for e in F.edits(nbsweep.KINDS, 60, (), 0, True):
        try:
            tx = F.etext([e])
        except Exception:  # pylint: disable=broad-except
            continue
        v = _from_unit_texts('nb', 'nb:' + e.kind, e.desc, F.base_text, file_text, tx,
                             e.desc.startswith('U') or e.desc.startswith('S'))
        if v:
            out.append(v)
    return out


def gen_scope(path, addr, file_text):
    if SC not in sys.path:
        sys.path.insert(0, SC)
    import scopesweep
    unit, p2, fn, old, vs = scopesweep.variants(addr, 'abcde', path)
    out = []
    lf = file_text.replace('\r\n', '\n')
    crlf = '\r\n' in file_text
    for kind, name, desc, new in vs:
        tx = lf[:fn.ann] + new + lf[fn.e:]
        if crlf:
            tx = tx.replace('\r\n', '\n').replace('\n', '\r\n')
        v = _from_unit_texts('scope', 'scope:' + kind, desc, file_text, file_text, tx, kind == 'reuse')
        if v:
            out.append(v)
    return out


# ------------------------------------------------------------------------------------------ own generators
SIDE_FREE_BAD = {'++', '--', '=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>=', 'new', 'delete'}
ASSIGN = {'=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>='}
LDELIM = {'(', ',', '=', 'return', ';', '{', '}', '&&', '||', '?', ':'} | ASSIGN
RDELIM = {')', ',', ';', '&&', '||', '?', ':', ']'}
CDELIM_L = {'(', '&&', '||', '!', 'return', '=', ','} | ASSIGN
MIRROR = {'==': '==', '!=': '!=', '<': '>', '>': '<', '<=': '>=', '>=': '<=', '+': '+', '*': '*', '&': '&', '|': '|',
          '^': '^'}


def _sc():
    if SC not in sys.path:
        sys.path.insert(0, SC)
    import scopesweep
    return scopesweep


def _primary_end(T, i, hi):
    """index after a simple primary starting at i (id/num chains with -> . [..]), or None"""
    if i >= hi or not re.match(r'^[A-Za-z_]\w*$|^\d|^0x', T[i].t):
        return None
    if T[i].t in ('return', 'sizeof', 'new', 'delete', 'if', 'while', 'for'):
        return None
    j = i + 1
    while j < hi:
        if T[j].t in ('->', '.') and j + 1 < hi and re.match(r'^[A-Za-z_]\w*$', T[j + 1].t):
            j += 2
        elif T[j].t == '[':
            d, k = 0, j
            while k < hi:
                if T[k].t == '[':
                    d += 1
                elif T[k].t == ']':
                    d -= 1
                    if d == 0:
                        break
                k += 1
            inner = [x.t for x in T[j + 1:k]]
            if any(x in SIDE_FREE_BAD or x == '(' for x in inner):
                return None
            j = k + 1
        else:
            break
    if j < hi and T[j].t == '(':
        return None
    return j


def _primary_start(T, j, lo):
    """start index of a simple primary ending just before j (exclusive end j), or None"""
    for i in range(j - 1, max(lo, j - 30) - 1, -1):
        if _primary_end(T, i, j + 1) == j and (i == lo or T[i - 1].t not in ('->', '.', '::')):
            return i
    return None


def gen_own(path, addr, file_text):
    sc = _sc()
    fn = sc.Fn(file_text, addr)
    T = fn.toks
    out = []
    tx = file_text

    def var(kind, desc, reps, unsafe=False):
        # reps: [(s, e, text)] absolute offsets
        new = tx
        for s, e, t in sorted(reps, key=lambda r: (-r[0], -r[1])):   # same start: the replacement before the insertion
            new = new[:s] + t + new[e:]
        v = _from_unit_texts('own', 'own:' + kind, desc, tx, tx, new, unsafe)
        if v:
            v.span = (min(r[0] for r in reps), max(r[1] for r in reps))
            out.append(v)

    def ttext(a, b):
        return tx[T[a].s:T[b - 1].e]

    def writes_between(names, a, b):
        for k in range(a, b):
            if T[k].t in names:
                nx = T[k + 1].t if k + 1 < len(T) else ''
                pv = T[k - 1].t if k > 0 else ''
                if nx in ASSIGN or nx in ('++', '--') or pv in ('++', '--') or pv == '&':
                    return True
        return False

    def calls_between(a, b):
        return any(T[k].t == '(' and k > 0 and re.match(r'^[A-Za-z_]\w*$', T[k - 1].t) and
                   T[k - 1].t not in ('if', 'while', 'for', 'switch', 'return', 'sizeof') for k in range(a, b))

    # reuse1 / exprreuse
    for d in fn.decls:
        if not d.init or d.init[0] != '=' or not d.uses or d.static:
            continue
        a, b = d.init[1], d.init[2] + 1
        it = [x.t for x in T[a:b]]
        if not it or any(x in SIDE_FREE_BAD for x in it) or calls_between(a, b):
            continue
        ids = {x for x in it if re.match(r'^[A-Za-z_]\w*$', x)}
        reads_mem = any(x in ('->', '*', '[') for x in it)
        init_text = ttext(a, b)
        simple = _primary_end(T, a, b) == b
        rep = init_text if simple else '(' + init_text + ')'
        writes_d = [u for u in d.uses if (T[u + 1].t in ASSIGN or T[u + 1].t in ('++', '--') or T[u - 1].t in ('++', '--', '&'))]
        if writes_d:
            continue
        for k, u in enumerate(d.uses):
            uns = writes_between(ids, b, u) or (reads_mem and calls_between(b, u))
            var('reuse1', 'use %d of `%s` at line %d replaced by its initialiser `%s`%s' % (
                k, d.name, tx.count('\n', 0, T[u].s) + 1, init_text[:50], ' U' if uns else ''),
                [(T[u].s, T[u].e, rep)], uns)
        # exprreuse: later occurrences of the initialiser's token run
        n = b - a
        for k in range(b + 1, len(T) - n):
            if [x.t for x in T[k:k + n]] == it and (T[k - 1].t not in ('->', '.')) and \
                    (k + n >= len(T) or T[k + n].t not in ('->', '.', '[', '(') or simple):
                if any(T[q].t == d.name for q in range(b, k)) and writes_between({d.name}, b, k):
                    continue
                if (k + n < len(T) and (T[k + n].t in ASSIGN or T[k + n].t in ('++', '--'))) or \
                        T[k - 1].t in ('++', '--', '&'):
                    continue        # a store to / the address of the expression: not a read
                uns = writes_between(ids, b, k) or (reads_mem and calls_between(b, k))
                var('exprreuse', '`%s` at line %d replaced by local `%s`%s' % (
                    init_text[:50], tx.count('\n', 0, T[k].s) + 1, d.name, ' U' if uns else ''),
                    [(T[k].s, T[k + n - 1].e, d.name)], uns)
    # declswap: adjacent declaration statements (no initialiser or constant initialiser) of one block
    blocks = []

    def walk(st):
        if st.kind == 'block':
            blocks.append(st)
        for x in getattr(st, 'items', []) + getattr(st, 'subs', []):
            walk(x)
    walk(fn.body)
    for blk in blocks:
        its = blk.items
        for x, y in zip(its, its[1:]):
            if x.kind != 'decl' or y.kind != 'decl':
                continue

            def plain(st):
                for dd in st.decls:
                    if dd.init and not all(re.match(r'^[-\d.xXa-fA-FuUlLf]+$', q.t) for q in T[dd.init[1]:dd.init[2] + 1]):
                        return False
                return True
            if not (plain(x) and plain(y)):
                continue
            ta, tb = ttext(x.a, x.b + 1), ttext(y.a, y.b + 1)
            var('declswap', 'declarations `%s` / `%s` swapped' % (ta[:40], tb[:40]),
                [(T[x.a].s, T[x.b].e, tb), (T[y.a].s, T[y.b].e, ta)])
    # commute
    for k in range(1, len(T) - 1):
        op = T[k].t
        if op not in MIRROR:
            continue
        ls = _primary_start(T, k, 0)
        if ls is None or ls == 0:
            continue
        re_ = _primary_end(T, k + 1, len(T))
        if re_ is None or re_ >= len(T):
            continue
        before, after = T[ls - 1].t, T[re_].t
        if op in ('+', '*', '&', '|', '^'):
            if before not in LDELIM or after not in RDELIM:
                continue
            if op == '*' and before in ('(', ',', '=', 'return', ';', '{', '}') and before != '(' and False:
                continue
            if op in ('*', '&') and T[ls - 1].t in ('(', ',', '=', ';', '{', '}', 'return'):
                # could be a declaration / unary: require the left operand to be a known identifier use, not a type
                if ls > 0 and T[ls].t[0].isupper() and not T[ls].t.startswith(('m_', 'p_', 'g_')):
                    continue
        else:
            if before not in LDELIM | {'!'} or after not in RDELIM:
                continue
            if before == '!':
                continue
        a_t, b_t = ttext(ls, k), ttext(k + 1, re_)
        if a_t == b_t:
            continue
        var('commute', '`%s %s %s` -> `%s %s %s` at line %d' % (a_t, op, b_t, b_t, MIRROR[op], a_t,
                                                                 tx.count('\n', 0, T[k].s) + 1),
            [(T[ls].s, T[re_ - 1].e, '%s %s %s' % (b_t, MIRROR[op], a_t))])
    # notzero
    for k in range(len(T) - 1):
        ln = tx.count('\n', 0, T[k].s) + 1
        if T[k].t == '!' and (k == 0 or T[k - 1].t in CDELIM_L - {'!'}):
            e = _primary_end(T, k + 1, len(T))
            if e and T[e].t in (')', '&&', '||', '?', ';'):
                var('notzero', '`!%s` -> `%s == 0` at line %d' % (ttext(k + 1, e), ttext(k + 1, e), ln),
                    [(T[k].s, T[e - 1].e, '%s == 0' % ttext(k + 1, e))])
        if T[k].t in ('==', '!=') and k + 1 < len(T) and T[k + 1].t in ('0', 'NULL') and k + 2 < len(T) and \
                T[k + 2].t in (')', '&&', '||', '?', ';'):
            s0 = _primary_start(T, k, 0)
            if s0 and T[s0 - 1].t in ('(', '&&', '||', 'return', '=', ','):
                nt = ('!' if T[k].t == '==' else '') + ttext(s0, k)
                var('notzero', '`%s %s %s` -> `%s` at line %d' % (ttext(s0, k), T[k].t, T[k + 1].t, nt, ln),
                    [(T[s0].s, T[k + 1].e, nt)])
        if T[k].t in ('if', 'while') and T[k + 1].t == '(':
            e = _primary_end(T, k + 2, len(T))
            if e and T[e].t == ')':
                var('notzero', '`%s (%s)` -> `(%s != 0)` at line %d' % (T[k].t, ttext(k + 2, e), ttext(k + 2, e), ln),
                    [(T[k + 2].s, T[e - 1].e, '%s != 0' % ttext(k + 2, e))])
    # nameglob: one read of a global pointer named in a local declared just before its statement (stage-1 `name`
    # of a global: worldrain / skidmark / rageflame targets)
    gt = global_types()
    stmts = []

    def walk2(st, par=None):
        if st.kind in ('simple', 'decl'):
            stmts.append(st)
            # directly in a switch body before a later case label: a declaration there is C2360 -> `{ T x = g; stmt }`
            st._sw = par is not None and sc.switch_skip(fn, par, st.a)
        for x in getattr(st, 'items', []) + getattr(st, 'subs', []):
            walk2(x, st)
    walk2(fn.body)
    used_names = {t.t for t in T}
    for st in stmts:
        for k in range(st.a, st.b):
            g = T[k].t
            if (g not in gt and not global_macros().get(g)) or (k > 0 and T[k - 1].t in ('.', '->', '::', '++', '--')) or (k > 0 and T[k - 1].t == '&' and not (k + 1 < len(T) and T[k + 1].t == '->')):
                continue
            if k + 1 < len(T) and (T[k + 1].t in ASSIGN or T[k + 1].t in ('++', '--', '(')):
                continue
            base = re.sub(r'^(g_|gp|s_|g)', '', g) or 'v'
            nm = base[0].lower() + base[1:]
            while nm in used_names:
                nm += '2'
            ind = tx[tx.rfind('\n', 0, T[st.a].s) + 1:T[st.a].s]
            if ind.strip():
                continue
            uns = calls_between(st.a, k)
            if getattr(st, '_sw', False) and st.kind == 'decl':
                continue                 # a declaration would leave the braces it needs
            ob, cb = ('{ ', ' }') if getattr(st, '_sw', False) else ('', '')
            close = [(T[st.b].e, T[st.b].e, cb)] if cb else []
            mac = global_macros().get(g)
            if mac and mac[1] in gt:
                # `#define g ((T*) inner)`: name the inner global, keep the cast at the use
                cast, inner = mac
                ib = re.sub(r'^(g_|gp|s_|g)', '', inner) or 'v'
                nm2 = ib[0].lower() + ib[1:]
                while nm2 in used_names:
                    nm2 += '2'
                var('nameglob', '`%s` (macro of `%s`) read at line %d: `%s` named in local `%s` before the statement%s' % (
                    g, inner, tx.count('\n', 0, T[k].s) + 1, inner, nm2, ' U' if uns else ''),
                    [(T[st.a].s, T[st.a].s, '%s%s %s = %s;%s%s' % (ob, gt[inner], nm2, inner, '\r\n' if '\r\n' in tx else '\n', ind)),
                     (T[k].s, T[k].e, '((%s) %s)' % (cast, nm2))] + close, uns)
            if g not in gt:
                continue
            var('nameglob', '`%s` read at line %d named in local `%s` before the statement%s' % (
                g, tx.count('\n', 0, T[k].s) + 1, nm, ' U' if uns else ''),
                [(T[st.a].s, T[st.a].s, '%s%s %s = %s;%s%s' % (ob, gt[g], nm, g, '\r\n' if '\r\n' in tx else '\n', ind)),
                 (T[k].s, T[k].e, nm)] + close, uns)
    # stmtswap: two adjacent plain stores `L1 = R1; L2 = R2;` (no calls, no ++/--, neither reads / writes the other's
    # target, distinct targets) swapped (deep2-il movestmt 0x448980: store order inside a group of member stores)
    for blk in blocks:
        its = blk.items
        for x, y in zip(its, its[1:]):
            if x.kind != 'simple' or y.kind != 'simple':
                continue

            def store(st):
                ts = [q.t for q in T[st.a:st.b + 1]]
                if ts.count('=') != 1 or ts[-1] != ';' or any(q in SIDE_FREE_BAD - {'='} for q in ts) or \
                        calls_between(st.a, st.b + 1):
                    return None
                k = st.a + ts.index('=')
                return ttext(st.a, k).strip(), {q.t for q in T[st.a:k] if re.match(r'^[A-Za-z_]\w*$', q.t)}, \
                    {q.t for q in T[k + 1:st.b] if re.match(r'^[A-Za-z_]\w*$', q.t)}
            sx, sy = store(x), store(y)
            if not sx or not sy or sx[0] == sy[0]:
                continue
            lx, ly = sx[0], sy[0]
            # conservative: neither target's text occurs in the other statement, and pointer-ish targets
            # (through *, [] or ->) only when both go through the same base object
            if lx in ttext(y.a, y.b + 1) or ly in ttext(x.a, x.b + 1):
                continue
            if (sx[1] & sy[2]) - {'this'} and ('->' not in lx and '.' not in lx):
                continue
            if (sy[1] & sx[2]) - {'this'} and ('->' not in ly and '.' not in ly):
                continue
            ta, tb = ttext(x.a, x.b + 1), ttext(y.a, y.b + 1)
            var('stmtswap', '`%s` / `%s` swapped (line %d)' % (ta[:40], tb[:40], tx.count('\n', 0, T[x.a].s) + 1),
                [(T[x.a].s, T[x.b].e, tb), (T[y.a].s, T[y.b].e, ta)])
    # callunname: `T x = call(..);` used ONCE, in the next statement -> the call written at its use, declaration removed
    # (deep2-il 0x4d0890 `distance`); U when the using statement evaluates another call before the use
    for d in fn.decls:
        if not d.init or d.init[0] != '=' or d.static or len(d.uses) != 1 or d.forinit or not d.single:
            continue
        a, b = d.init[1], d.init[2] + 1
        if b >= len(T) or T[b].t != ';' or not calls_between(a, b):
            continue
        st = d.stmt
        if st is None or st.kind != 'decl':
            continue
        u = d.uses[0]
        if any(T[q].t == ';' for q in range(b + 1, u)) or any(T[q].t in ('{', '}') for q in range(b + 1, u)):
            continue                   # not in the statement right after the declaration
        if T[u + 1].t in ASSIGN or T[u + 1].t in ('++', '--') or T[u - 1].t in ('++', '--', '&'):
            continue
        s0 = tx.rfind('\n', 0, T[st.a].s) + 1
        if tx[s0:T[st.a].s].strip():
            continue
        e0 = tx.find('\n', T[b].e)
        e0 = len(tx) if e0 < 0 else e0 + 1
        if tx[T[b].e:e0].strip():
            continue
        init_text = ttext(a, b)
        depth, simple = 0, True        # a call chain (only names, -> . :: and bracketed parts at depth 0)
        for q in range(a, b):
            if T[q].t in ('(', '['):
                depth += 1
            elif T[q].t in (')', ']'):
                depth -= 1
            elif depth == 0 and not (re.match(r'^[A-Za-z_]\w*$', T[q].t) or T[q].t in ('->', '.', '::')):
                simple = False
        uns = calls_between(b + 1, u)
        var('callunname', '`%s = %s` written at its one use (line %d)%s' % (
            d.name, init_text[:50], tx.count('\n', 0, T[u].s) + 1, ' U' if uns else ''),
            [(s0, e0, ''), (T[u].s, T[u].e, init_text if simple else '(' + init_text + ')')], uns)
    # opsplit: `T x = A op B;` (A, B simple primaries) -> `T x = A; x op= B;` (deep2-il 0x4d1390: `float t2 = p_t;
    # t2 *= p_t;` 99.03 -> 100)
    for d in fn.decls:
        if not d.init or d.init[0] != '=' or d.static:
            continue
        a, b = d.init[1], d.init[2] + 1
        if b >= len(T) or T[b].t != ';':
            continue
        # split at the LAST top-level operator when B (after it) is a simple primary and every other top-level
        # operator binds at least as tightly (left-assoc): `A op B` == `(A) op B` (deep2-il 0x46b310:
        # `x = (Rand() - 1.0f) * 0.01f + 0.015f` -> `x = (Rand() - 1.0f) * 0.01f; x += 0.015f;`)
        tops, depth = [], 0
        for q in range(a, b):
            if T[q].t in ('(', '['):
                depth += 1
            elif T[q].t in (')', ']'):
                depth -= 1
            elif depth == 0 and T[q].t in ('+', '-', '*', '/', '|', '&', '^', '%', '<<', '>>', '?', ':', '&&', '||',
                                           '<', '>', '<=', '>=', '==', '!=', ','):
                tops.append(q)
        if not tops:
            continue
        e = tops[-1]
        if e == a or T[e - 1].t in ('(', ',', '=') or T[e].t not in ('+', '-', '*', '/', '|', '&', '^') or \
                _primary_end(T, e + 1, b) != b:
            continue
        PREC = {'*': 2, '/': 2, '%': 2, '+': 1, '-': 1}
        op = T[e].t
        if op in PREC:
            if any(T[q].t not in PREC or PREC[T[q].t] < PREC[op] for q in tops[:-1]):
                continue
            if any(T[q - 1].t in ('(', ',', '=', '+', '-', '*', '/') for q in tops[:-1]):
                continue             # a unary sign somewhere: keep it simple
        elif any(T[q].t != op for q in tops[:-1]):
            continue
        line0 = tx[tx.rfind('\n', 0, T[a].s) + 1:T[a].s]
        ind = line0[:len(line0) - len(line0.lstrip(' \t'))]
        nl = '\r\n' if '\r\n' in tx else '\n'
        op = T[e].t
        var('opsplit', '`%s = %s` -> `%s = %s; %s %s= %s` at line %d' % (
            d.name, ttext(a, b), d.name, ttext(a, e), d.name, op, ttext(e + 1, b), tx.count('\n', 0, T[a].s) + 1),
            [(T[a].s, T[b - 1].e, ttext(a, e)), (T[b].e, T[b].e, '%s%s%s %s= %s;' % (nl, ind, d.name, op, ttext(e + 1, b)))])
    # incform / compound
    for k in range(len(T) - 1):
        ln = tx.count('\n', 0, T[k].s) + 1
        if T[k].t in ('++', '--'):
            # postfix x++ in statement / for-increment position
            s0 = _primary_start(T, k, 0)
            if s0 is not None and s0 > 0 and T[s0 - 1].t in (';', '{', '}', ',') and T[k + 1].t in (';', ')', ','):
                x = ttext(s0, k)
                o = T[k].t
                for nt in (o + x, '%s %s= 1' % (x, o[0]), '%s = %s %s 1' % (x, x, o[0])):
                    var('incform', '`%s%s` -> `%s` at line %d' % (x, o, nt, ln), [(T[s0].s, T[k].e, nt)])
            e = _primary_end(T, k + 1, len(T))
            if e and k > 0 and T[k - 1].t in (';', '{', '}', ',', '(') and T[e].t in (';', ')', ','):
                if T[k - 1].t == '(' and not (k > 1 and T[k - 2].t == 'for'):
                    continue
                x = ttext(k + 1, e)
                o = T[k].t
                for nt in (x + o, '%s %s= 1' % (x, o[0])):
                    var('incform', '`%s%s` -> `%s` at line %d' % (o, x, nt, ln), [(T[k].s, T[e - 1].e, nt)])
        if T[k].t in ('+=', '-=', '*=', '|=', '&=', '^=', '<<=', '>>='):
            s0 = _primary_start(T, k, 0)
            if s0 is None or s0 == 0 or T[s0 - 1].t not in (';', '{', '}', ',', '('):
                continue
            j = k + 1
            d = 0
            while j < len(T) and not (d == 0 and T[j].t in (';', ',', ')')):
                d += T[j].t in ('(', '[')
                d -= T[j].t in (')', ']')
                j += 1
            if T[k].t == '+=' and T[k + 1].t == '1' and j == k + 2:
                var('incform', '`%s += 1` -> `%s++` at line %d' % (ttext(s0, k), ttext(s0, k), ln),
                    [(T[s0].s, T[k + 1].e, ttext(s0, k) + '++')])
            x = ttext(s0, k)
            rhs = ttext(k + 1, j)
            simple = _primary_end(T, k + 1, j) == j
            var('compound', '`%s %s ...` -> `%s = %s %s ...` at line %d' % (x, T[k].t, x, x, T[k].t[:-1], ln),
                [(T[s0].s, T[j - 1].e, '%s = %s %s %s' % (x, x, T[k].t[:-1], rhs if simple else '(' + rhs + ')'))])
        if T[k].t == '=' and k > 0:
            s0 = _primary_start(T, k, 0)
            if s0 is None or s0 == 0 or T[s0 - 1].t not in (';', '{', '}'):
                continue
            x = ttext(s0, k)
            n = k - s0
            if [t.t for t in T[k + 1:k + 1 + n]] == [t.t for t in T[s0:k]] and k + 1 + n < len(T) and \
                    T[k + 1 + n].t in ('+', '-', '*', '|', '&', '^', '<<', '>>'):
                j = k + 2 + n
                d = 0
                while j < len(T) and not (d == 0 and T[j].t == ';'):
                    d += T[j].t in ('(', '[')
                    d -= T[j].t in (')', ']')
                    j += 1
                rest = ttext(k + 2 + n, j)
                if any(T[q].t in ('+', '-', '*', '/', '<<', '>>', '|', '&', '^', '?') for q in range(k + 2 + n, j)) and \
                        not (T[k + 2 + n].t == '(' and _match_paren(T, k + 2 + n) == j - 1):
                    continue          # precedence: a = a - b + c is not a -= b + c
                var('compound', '`%s = %s %s ...` -> `%s %s= ...` at line %d' % (x, x, T[k + 1 + n].t, x, T[k + 1 + n].t, ln),
                    [(T[s0].s, T[j - 1].e, '%s %s= %s' % (x, T[k + 1 + n].t, rest))])
    return out


def _match_paren(T, i):
    d = 0
    for j in range(i, len(T)):
        if T[j].t in ('(', '['):
            d += 1
        elif T[j].t in (')', ']'):
            d -= 1
            if d == 0:
                return j
    return None


_GT = {}
_GM = {}


def global_macros():
    """`#define name ((T*) inner)` in src -> {name: (T*, inner)}"""
    if not _GM:
        d = os.path.join(ROOT, 'src')
        for fn in lr2paths.src_names(srcdir=d):
            if fn.endswith(('.h', '.cpp')):
                tx = open(lr2paths.srcfile(fn, d), encoding='latin-1').read()
                for m in re.finditer(r'(?m)^\s*#define\s+(\w+)\s+\(\(\s*([A-Za-z_]\w*\s*\*+)\s*\)\s*([A-Za-z_]\w*)\s*\)\s*$', tx):
                    _GM.setdefault(m.group(1), (' '.join(m.group(2).split()), m.group(3)))
        _GM['_'] = None
    return _GM


def global_types():
    """global name -> declared type text: permuter global_types + nbsweep extra_globals + `extern T* name;` in src"""
    if not _GT:
        try:
            _GT.update({k: v for k, v in rsgen().gtypes.items() if v})
        except Exception:  # pylint: disable=broad-except
            pass
        try:
            if NB not in sys.path:
                sys.path.insert(0, NB)
            import nbsweep
            _GT.update(nbsweep.extra_globals())
        except Exception:  # pylint: disable=broad-except
            pass
        d = os.path.join(ROOT, 'src')
        for fn in lr2paths.src_names(srcdir=d):
            if fn.endswith(('.h', '.cpp')):
                tx = open(lr2paths.srcfile(fn, d), encoding='latin-1').read()
                for m in re.finditer(r'(?m)^\s*extern\s+([A-Za-z_]\w*(?:\s*\*)+)\s*([A-Za-z_]\w*)\s*;', tx):
                    _GT.setdefault(m.group(2), ' '.join(m.group(1).split()).replace(' *', '*'))
        # pointer types only (a scalar global named in a local is a different, rarer form)
        for k in list(_GT):
            if '*' not in _GT[k]:
                del _GT[k]
    return _GT


GENS = {'own': gen_own, 're': gen_re, 'pass': gen_pass, 'nb': gen_nb, 'scope': gen_scope}


def all_vars(path, addr, families=None, file_text=None, errors=None):
    """-> [Var] deduped by resulting text, for the function at addr in the unit file path"""
    file_text = file_text if file_text is not None else open(path, newline='', errors='replace').read()
    out, seen = [], set()
    for fam in families or FAMILIES:
        try:
            vs = GENS[fam](path, addr, file_text)
        except Exception as e:  # pylint: disable=broad-except
            if errors is not None:
                errors.append('%s: %r' % (fam, e))
            continue
        for v in vs:
            t = apply(file_text, v.hunks)
            if t is None or t == file_text:
                continue
            h = hash(t)
            if h in seen:
                continue
            seen.add(h)
            out.append(v)
    return out


def selftest():
    """every family must give at least one edit for 0x501230 (watercourse Render with its landed fix undone: the fixed
    function may offer a family nothing to edit)"""
    import iltools_selftest as S
    from collections import Counter
    addr = 0x501230
    rd = S.run_dir(os.path.join(ROOT, 'build', 'work-ilgens'), 'ilgens')
    path = S.unfix(addr, rd)
    errs = []
    # one family at a time: all_vars over all of them drops a text an earlier family already made (own:nameglob = nb)
    vs = [v for fam in FAMILIES for v in all_vars(path, addr, families=[fam], errors=errs)]
    c = Counter(v.family for v in vs)
    for fam in FAMILIES:
        print('  %-6s %3d  %s' % (fam, c.get(fam, 0), ' '.join(sorted({v.kind for v in vs if v.family == fam}))))
    for e in errs:
        print('  generator error', e)
    good = all(c.get(f) for f in FAMILIES) and not errs
    if good:
        S.done_dir(rd)
    print('SELFTEST', 'PASS' if good else 'FAIL (kept %s)' % rd)
    return 0 if good else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--src', help='a copy of the unit (file name = unit name)')
    ap.add_argument('--families', help='comma list of ' + ','.join(FAMILIES))
    ap.add_argument('-v', action='store_true', help='list every edit')
    ap.add_argument('--selftest', action='store_true', help='every family non-empty on 0x501230')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not a.addr:
        ap.print_help()
        return 2
    addr = int(a.addr, 16)
    path = a.src
    if not path:
        import fscore
        path = lr2paths.srcfile(fscore.find_unit(addr, os.path.join(ROOT, 'src'))[0])
    errs = []
    vs = all_vars(path, addr, a.families.split(',') if a.families else None, errors=errs)
    from collections import Counter
    c = Counter(v.kind for v in vs)
    print('0x%x %s: %d variants  %s' % (addr, os.path.basename(path), len(vs), ' '.join('%s=%d' % kv for kv in sorted(c.items()))))
    for e in errs:
        print('  generator error', e)
    if a.v:
        for v in vs:
            print('  %-18s %s%s' % (v.kind, 'U ' if v.unsafe else '', v.desc[:120]))
    return 0


if __name__ == '__main__':
    sys.exit(main())
