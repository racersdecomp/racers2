#!/usr/bin/env python
"""nbsweep.py - N_b lever sweep: name / un-name the values of a call, per-call-site singleton accessors, pointer walks.

  python tools/nbsweep.py run 0xADDR ... | --list FILE  --out F.tsv [--jobs N] [--kinds a,b]
                                         [--pairs K] [--budget SEC] [--src FILE] [--no-unsafe] [--dry [-v]]
  python tools/nbsweep.py best F.tsv [--min G]
  python tools/nbsweep.py spec 0xADDR KIND SITE [KIND SITE ...] --out SPEC.py [--name N] [--src FILE]
        (writes an fscore --variant spec for one edit or a combination; PAIR sites 'k.i+k.j' accepted)
  python tools/nbsweep.py stats F.tsv
  python tools/nbsweep.py confirm F.tsv [..] --out C.tsv [--min G] [--top N] [--budget SEC]
        (each gaining row -> spec in <dir of C.tsv>/specs/ -> fscore --variant --others: the confirm line, incl. other
        functions of the unit that moved; resumable)
  python tools/nbsweep.py --selftest [--jobs N]   (watercourse.cpp before 5e7c1b07 rebuilt from git: 0x501230 callobj
        must reach 100 in the sweep and in fscore from the emitted spec; ~45 s)

Global colouring pops ranges by priority = sum over blocks of refs x N_b x 2^depth (N_b = distinct values referenced in
the block): adding / removing ONE named value in one block moves the priority of every range referenced there. The
kinds enumerated here move N_b by one at one site (deep1-pick closures 0x46d3c0, 0x50bea0, 0x42c510):
  callobj   (a) the object of a member call `X->F(..)` (global, member, member chain, cast) named in a local declared
            immediately before the statement
  callarg   (b) one argument of a call that is a plain global / member / member-chain read, named the same way
  callboth  (a)+(b): object and every nameable argument of ONE call named together (0x46d3c0 `reverb_owner`)
  unname1   (c) a single-use local declared immediately before the statement that uses it, substituted back
  accessor  (d) file-local `static inline T* FUN_nb_<g>() { T* m = g; return m; }` before the function, used at ONE /
            ALL `g->` sites of the function (0x42c510 `inl2`)
  ptrwalk   (e) `for (j = 0; j < N; j++) .. v[j] ..` over a named local base -> `j++, v++` / `*v` (counter kept;
            0x50bea0 `vptr`), a member array base named first and walked; and the reverse (walk -> index)
  split     (f) one local `T p = g;` used by calls in two+ statements of a block -> one local per call statement
  merge     (f') two+ statements of one block calling through the same global / member -> one local before the first
  nameglob  (g) a global pointer read (or the inner global of `#define g ((T*) inner)`) named in a local right before
            its statement (ilgens own:nameglob as a text edit; deep1 X51 closures 0x47a8e0 0x4761e0 0x4cfc00 0x4fe440)
  rmw       (h) read-modify-write of a plain global / member: `T v = X; X = v + e;` for `X = X + e;` / `X += e;`
            (deep1 0x45e9e0 `float phase = g_x; g_x = phase + s_step;`)
  value1    (optional, --kinds value1) any plain global / member / chain READ named at one site
  reuse1    (optional, --kinds reuse1) one use of an initialised local replaced by its initialiser (ilgens own:reuse1)
  callunname (optional) a call-initialised single-use local written at its use in the next statement (ilgens)
  stmtswap  (optional) two adjacent plain stores swapped (ilgens own:stmtswap)
  opsplit   (optional, --kinds opsplit) `T x = A op B;` -> `T x = A; x op= B;` (ilgens own:opsplit)
  callobj also emits "each of N sites of obj X": every call site of one object value with its own local.
  A local declared directly in a switch body is scoped with its statement: `{ T x = ..; stmt }` (desc ends in {}).
  spec: pass the run's --kinds (e.g. --kinds value1) so the site numbers match that run's numbering.
Legality: a value is named immediately before its statement only when the read can be evaluated first
(permuter passes_lm._read_first_ok: no other call / ++ / second assignment in the statement, not under && || ?: ,);
anything else is flagged U ('U ' in desc). split / merge re-read / share a value across calls: flagged S (assumes the
pointer is not changed by the calls in between; true for singletons, not checked).
Measurement: regscreen._measure (one compile through the c2replay shim: score vs original, byte digest, IL hash).
Work dir $LR2_WORK (default build/work-nbsweep); REGSCREEN_WORK defaults to $LR2_WORK/rs, compiles are keyed by
pid there, so concurrent runs are safe as long as each has its own --out. Resume: rerun the same command; functions
with an END row in --out are skipped, half-done ones resume per (fn, kind, site). TSV columns as
tools/regscreen_edits.py.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import sys
import time
from collections import defaultdict

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
# work dir (captures, private sets, caches): never in the repo; override with LR2_WORK
HERE = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-nbsweep')
os.makedirs(HERE, exist_ok=True)
os.environ.setdefault('REGSCREEN_WORK', os.path.join(HERE, 'rs'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

import regscreen_edits as RE      # noqa: E402

Edit = RE.Edit
KINDS = ['callobj', 'callarg', 'callboth', 'unname1', 'accessor', 'ptrwalk', 'split', 'merge', 'nameglob', 'rmw']
OPT_KINDS = ['value1', 'reuse1', 'opsplit', 'callunname', 'stmtswap']      # only with --kinds


class TextEdit(Edit):
    """an edit given as text hunks [(old, new)] on the rendered unit text (ilgens own generators)"""

    def __init__(self, kind, desc, hunks):
        Edit.__init__(self, kind, desc, [])
        self.hunks = hunks


_GX = None


def extra_globals():
    """global name -> type for the forms permuter global_types() misses: LR2_GM_MEMBER(T, off), (*(T*) ...),
    non-pointer externs / file statics"""
    global _GX
    if _GX is None:
        _GX = {}
        d = os.path.join(ROOT, 'src')
        for fn in sorted(os.listdir(d)):
            if not fn.endswith(('.h', '.cpp')):
                continue
            tx = open(os.path.join(d, fn), encoding='latin-1').read()
            for m in re.finditer(r'(?m)^[ \t]*#define[ \t]+(g_\w+)[ \t]+LR2_GM_MEMBER\(\s*([^,]+?)\s*,', tx):
                _GX.setdefault(m.group(1), ' '.join(m.group(2).split()))
            for m in re.finditer(r'(?m)^[ \t]*#define[ \t]+(g_\w+)[ \t]+\(\*\(([A-Za-z_][\w ]*\**)\s*\*\)', tx):
                _GX.setdefault(m.group(1), ' '.join(m.group(2).split()))
            for m in re.finditer(r'(?m)^[ \t]*(?:extern|static)[ \t]+((?:const[ \t]+)?(?:unsigned[ \t]+)?[A-Za-z_]\w*(?:[ \t]*\*)*)'
                                 r'[ \t]*((?:g|s)_\w+)[ \t]*[;=]', tx):
                _GX.setdefault(m.group(2), ' '.join(m.group(1).split()))
            for m in re.finditer(r'(?m)^[ \t]*(?:extern[ \t]+|static[ \t]+)?(?:const[ \t]+)?[A-Za-z_][\w \t]*?\**[ \t]*'
                                 r'\b((?:g|s)_\w+)[ \t]*\[', tx):
                ARRAYS.add(m.group(1))
    return _GX


ARRAYS = set()


def _scalar_type(ty):
    if not ty:
        return None
    ty = ' '.join(ty.replace('*', ' * ').split()).replace(' *', '*')
    if '[' in ty or '&' in ty or ty.startswith('static') or ty.startswith('virtual'):
        return None
    return ty


class NbFn(RE.Fn):
    def __init__(self, gen, path, addr, text_override=None):
        RE.Fn.__init__(self, gen, path, addr)
        self.addr = addr
        self.gt = dict(extra_globals())
        self.gt.update(gen.gtypes)
        self.cls = self.ctx.ti.cur_class
        self._cm = {}
        self.local_types = dict(self.sh.param_types)
        for st, _ in self.ctx.decls:
            for d in st.names:
                self.local_types[d['name']] = self.txt(st.type_lo, st.type_hi) + (' *' if d['ptr'] else '') + \
                    ('[]' if d['arr'] else '')
        self.skips = defaultdict(int)
        self.acc_defs = {}

    # ---------------------------------------------------------------- types
    def members(self, cls):
        if cls not in self._cm:
            self._cm[cls] = self.ctx.ti.class_members(cls) if cls else {}
        return self._cm[cls]

    def rawtype(self, n):
        """declared type text of a value expression, or None"""
        t = self.t
        if n.kind == 'paren':
            return self.rawtype(n.kids[0])
        if n.kind == 'cast':
            lo, hi = n.op
            return self.txt(lo + 1, hi - 1)
        if n.kind == 'atom' and n.hi - n.lo == 1 and t[n.lo].kind == 'id':
            nm = t[n.lo].text
            if nm == 'this':
                return (self.cls + ' *') if self.cls else None
            if nm in self.local_types:
                return self.local_types[nm]
            if nm in ARRAYS:
                return None
            if nm in self.gt:
                return self.gt[nm]
            if nm.startswith('m_'):
                ty = self.members(self.cls).get(nm)
                if ty:
                    return ty
            return self.ctx.ti.type_text(nm)
        if n.kind == 'member' and n.op == '->':
            nm = t[n.hi - 1].text
            ot = self.rawtype(n.kids[0])
            if ot:
                c = ot.replace('*', ' ').replace('const', ' ').split()
                if c and ot.count('*') == 1:
                    ty = self.members(c[-1]).get(nm)
                    if ty:
                        return ty
            return self.ctx.ti.type_text(nm)
        if n.kind == 'member' and n.op == '.':
            return self.ctx.ti.type_text(self.t[n.hi - 1].text)
        return None

    def vtype(self, n):
        ty = _scalar_type(self.rawtype(n))
        if not ty:
            return None
        k = self.ctx.ti.kind_of_type(ty.replace('*', ''), '*' if '*' in ty else '', self.ctx.ti.typedef_kind)
        if k not in ('int', 'ptr', 'fp'):
            return None
        return ty

    def plain_value(self, n):
        """a global / member / member chain / cast of one, no calls, no index, no address-of"""
        t = self.t
        if n.kind == 'paren':
            return self.plain_value(n.kids[0])
        if n.kind == 'cast':
            return self.plain_value(n.kids[0])
        if n.kind == 'atom':
            if n.hi - n.lo != 1 or t[n.lo].kind != 'id':
                return False
            nm = t[n.lo].text
            if nm in self.ctx.locals or nm in ('this', 'NULL', 'true', 'false') or nm in self.ctx.ti.enum_consts:
                return False
            return nm in self.gt or nm.startswith('m_') or nm.startswith('g_') or nm.startswith('s_')
        if n.kind == 'member' and n.op == '->':
            k = n.kids[0]
            if k.kind == 'atom' and t[k.lo].kind == 'id':
                return True                                  # p->m, this->m
            return self.plain_value(k) or (k.kind == 'paren' and k.kids[0].kind == 'un' and k.kids[0].op == '*')
        return False

    def fresh_from(self, txt):
        m = re.findall(r'[A-Za-z_]\w*', txt)
        base = m[-1] if m else 'v'
        base = re.sub(r'^(m_|g_|s_|p_)', '', base)
        base = re.sub(r'^unk0x', 'p', base)
        base = base[:1].lower() + base[1:] if base else 'v'
        if not re.match(r'^[A-Za-z_]', base):
            base = 'v' + base
        nm, k = base, 2
        while nm in self.used or nm in self.gt or nm in self.local_types:
            nm = '%s%d' % (base, k)
            k += 1
        self.used.add(nm)
        return nm

    # ---------------------------------------------------------------- site discovery
    def stmt_sites(self):
        """(stmt, parent block, expr lo, hi) for statements directly in a block, plus if/switch conditions"""
        out = []
        for st, par in self.ctx.root.walk():
            if par is None or par.kind != 'block':
                continue
            if st.kind in ('expr', 'return'):
                lo, hi = st.expr
            elif st.kind in ('if', 'switch'):
                lo, hi = st.cond
            elif st.kind == 'decl' and len(st.names) == 1 and st.names[0]['init'] and st.names[0]['init'][2] == '=':
                lo, hi = st.names[0]['init'][:2]
            else:
                continue
            if hi > lo:
                out.append((st, par, lo, hi))
        return out

    def guarded(self, root, n):
        """n is evaluated conditionally / after something else inside root (&& || rhs, ?: arm, comma)"""
        chain = []

        def find(e, path):
            if e is n:
                chain.extend(path)
                return True
            for k in e.kids:
                if find(k, path + [(e, k)]):
                    return True
            return False
        find(root, [])
        for par, kid in chain:
            if par.kind == 'bin' and par.op in ('&&', '||', ',') and par.kids[1] is kid:
                return True
            if par.kind == 'tern' and kid is not par.kids[0]:
                return True
        return False

    def legal_first(self, st, lo, hi, root, n):
        from permuter import passes_lm as PL
        if self.guarded(root, n):
            return False
        if st.kind in ('if', 'switch'):
            # condition: the read may move before it when nothing in the condition runs before it
            return PL._read_first_ok(self.ctx, lo, hi, n.lo, n.hi)
        return PL._read_first_ok(self.ctx, lo, hi, n.lo, n.hi)

    def decl_toks(self, ty, nm, n):
        return self.T('%s %s =' % (ty, nm)) + self.copy(n.lo, n.hi) + self.T(';')

    def calls(self):
        """(st, par, lo, hi, root, callnode)"""
        S = self.S
        out = []
        for st, par, lo, hi in self.stmt_sites():
            try:
                root = self.ctx.expr(lo, hi)
            except (S.ParseError, KeyError, IndexError, RecursionError):
                self.skips['parse'] += 1
                continue
            for n, _ in root.walk():
                if n.kind == 'call':
                    out.append((st, par, lo, hi, root, n))
        return out

    # ---------------------------------------------------------------- (a) (b) (a+b)
    def _named(self, st, lo, hi, root, nodes, kind, what):
        reps, decls, flag = [], [], ''
        for n in nodes:
            ty = self.vtype(n)
            if not ty:
                self.skips[kind + ':type'] += 1
                return None
            if not self.legal_first(st, lo, hi, root, n):
                flag = 'U '
            nm = self.fresh_from(self.txt(n.lo, n.hi))
            decls += self.decl_toks(ty, nm, n)
            reps.append((n.lo, n.hi, self.T(nm)))
        if flag and not self.allow_unsafe:
            self.skips[kind + ':unsafe'] += 1
            return None
        if self.in_case_block(st):
            # a declaration directly in a switch body would be skipped by the case labels: scope it with the statement
            return Edit(kind, '%s%s {}' % (flag, what), [(st.lo, st.lo, self.T('{') + decls)] + reps +
                        [(st.hi, st.hi, self.T('}'))])
        return Edit(kind, '%s%s' % (flag, what), [(st.lo, st.lo, decls)] + reps)

    def in_case_block(self, st):
        par = self.parent.get(id(st))
        return par is not None and par.kind == 'block' and any(s.kind in ('case', 'default', 'label') for s in par.body)

    def k_callobj(self):
        return self._call_kinds('callobj')

    def k_callarg(self):
        return self._call_kinds('callarg')

    def k_callboth(self):
        return self._call_kinds('callboth')

    def _call_kinds(self, kind):
        t = self.t
        out = []
        each = defaultdict(list)
        out = self._call_sites(kind, each)
        if kind == 'callobj':
            # every call site of one object value, one local per site (what a per-call accessor gives)
            for txt, es in each.items():
                if len(es) >= 2:
                    reps = [r for e in es for r in e.reps]
                    flag = 'U ' if any(e.desc.startswith('U') for e in es) else ''
                    out.append(Edit(kind, '%seach of %d sites of obj %s' % (flag, len(es), txt), reps))
        return out

    def _call_sites(self, kind, each):
        t = self.t
        out = []
        for st, par, lo, hi, root, c in self.calls():
            callee = c.kids[0]
            objs = []
            if callee.kind == 'member' and callee.op == '->':
                o = callee.kids[0]
                if self.plain_value(o):
                    objs.append(o)
                    # the root of a chain `m_a->m_b->F()` too
                    r = o
                    while r.kind == 'member' and r.op == '->' and self.plain_value(r.kids[0]):
                        r = r.kids[0]
                        if r.kind in ('atom',) and t[r.lo].text != 'this':
                            objs.append(r)
            args = [a for a in c.kids[1:] if self.plain_value(a)]
            ctxt = self.txt(c.lo, c.hi)[:60]
            if kind == 'callobj':
                for o in objs:
                    e = self._named(st, lo, hi, root, [o], kind, 'obj %s of %s' % (self.txt(o.lo, o.hi), ctxt))
                    if e:
                        out.append(e)
                        each[self.txt(o.lo, o.hi)].append(e)
            elif kind == 'callarg':
                for a in args:
                    e = self._named(st, lo, hi, root, [a], kind, 'arg %s of %s' % (self.txt(a.lo, a.hi), ctxt))
                    if e:
                        out.append(e)
            elif kind == 'callboth' and objs and args:
                e = self._named(st, lo, hi, root, [objs[0]] + args, kind, 'obj+args of %s' % ctxt)
                if e:
                    out.append(e)
        return out

    # ---------------------------------------------------------------- value1 (optional, not in the default kinds)
    def k_value1(self):
        """any plain global / member / member-chain READ (not only call operands) named at one site"""
        S, t = self.S, self.t
        out, seen = [], set()
        for st, par, lo, hi in self.stmt_sites():
            try:
                root = self.ctx.expr(lo, hi)
            except (S.ParseError, KeyError, IndexError, RecursionError):
                continue
            for n, p in root.walk():
                if not self.plain_value(n) or n.kind == 'paren' or (n.lo, n.hi) in seen:
                    continue
                if p is not None and p.kind == 'member' and p.kids[0] is n:
                    if t[n.hi].text == '.':
                        continue
                    if p.hi < len(t) and t[p.hi].text != '(' and self.plain_value(p):
                        continue                    # the longer chain is named instead
                if p is not None and p.kind == 'bin' and p.op in S.ASSIGN_OPS and p.kids[0] is n:
                    continue
                if p is not None and p.kind in ('un', 'post') and p.op in ('&', '++', '--'):
                    continue
                if p is not None and p.kind == 'call' and p.kids[0] is n:
                    continue
                seen.add((n.lo, n.hi))
                e = self._named(st, lo, hi, root, [n], 'value1', 'value %s in %s' % (self.txt(n.lo, n.hi), self.txt(lo, hi)[:50]))
                if e:
                    out.append(e)
        return out

    # ---------------------------------------------------------------- (c)
    def k_unname1(self):
        save = self.allow_unsafe
        self.allow_unsafe = True
        try:
            es = RE.Fn.k_unname(self)
        finally:
            self.allow_unsafe = save
        sib = {}
        for st, par in self.ctx.root.walk():
            if st.kind == 'block':
                for i, s in enumerate(st.body):
                    sib[s.lo] = st.body[i + 1] if i + 1 < len(st.body) else None
        out = []
        for e in es:
            if ': all 1 uses' not in e.desc:
                continue
            dele = e.reps[0]
            k = e.reps[1][0]
            nx = sib.get(dele[0])
            # skip other declarations in between (`T* a = g; U* o = m_o; a->F(o);`)
            while nx is not None and nx.kind == 'decl' and not (nx.lo <= k < nx.hi) and \
                    not any(self.t[q].text == '(' for q in range(nx.lo, nx.hi)):
                nx = sib.get(nx.lo)
            if nx is None or not (nx.lo <= k < nx.hi):
                self.skips['unname1:notnext'] += 1
                continue
            if e.desc.startswith('U') and not self.allow_unsafe:
                self.skips['unname1:unsafe'] += 1
                continue
            out.append(Edit('unname1', e.desc, e.reps))
        return out

    # ---------------------------------------------------------------- (d)
    def k_accessor(self):
        t = self.t
        sites = defaultdict(list)
        for q in range(len(t) - 1):
            if t[q].kind == 'id' and t[q].text in self.gt and t[q + 1].text == '->' and \
                    (q == 0 or t[q - 1].text not in ('.', '->', '::')) and '*' in self.gt[t[q].text]:
                sites[t[q].text].append(q)
        out = []
        for g, qs in sorted(sites.items()):
            ty = _scalar_type(self.gt[g])
            if not ty:
                continue
            fn = 'FUN_nb_' + re.sub(r'^g_', '', g)
            pre = 'static inline %s %s()\n{\n\t%s m = %s;\n\treturn m;\n}\n\n' % (ty, fn, ty, g)
            self.acc_defs[g] = pre
            call = lambda: self.T(fn + '()')
            mark = (-1 - len(self.acc_defs), -1 - len(self.acc_defs), ('PRE', g, pre))
            out.append(Edit('accessor', 'all %d sites of %s' % (len(qs), g), [mark] + [(q, q + 1, call()) for q in qs]))
            if len(qs) > 1:
                for i, q in enumerate(qs[:6]):
                    out.append(Edit('accessor', 'site %d of %d of %s' % (i + 1, len(qs), g), [mark, (q, q + 1, call())]))
        return out

    # ---------------------------------------------------------------- (e)
    def k_ptrwalk(self):
        S, t = self.S, self.t
        out = []
        blocks = {}
        for st, par in self.ctx.root.walk():
            if st.kind == 'block':
                for s in st.body:
                    blocks[id(s)] = st
        for st, par in self.ctx.root.walk():
            if st.kind != 'for' or id(st) not in blocks:
                continue
            ilo, ihi = st.init
            slo, shi = st.step
            init = [x.text for x in t[ilo:ihi]]
            step = [x.text for x in t[slo:shi]]
            if len(init) == 3 and init[1] == '=' and init[2] == '0':
                j = init[0]
            elif len(init) == 4 and init[2] == '=' and init[3] == '0':
                j = init[1]
            else:
                continue
            blo, bhi = st.body.lo, st.body.hi
            blk = blocks[id(st)]
            after = [k for k in range(st.hi, blk.hi)]
            if step in ([j, '++'], ['++', j]):
                # forward: every use of j in the body is the index of v[j], v a local pointer
                uses = self.uses(j, blo, bhi)
                if not uses or any(self.is_write(k) for k in uses):
                    continue
                bases = set()
                ok = True
                for k in uses:
                    if not (k >= 2 and t[k - 1].text == '[' and t[k + 1].text == ']' and t[k - 2].kind == 'id'):
                        ok = False
                        break
                    bases.add(t[k - 2].text)
                # beside the counter: j has other uses too; every `v[j]` of ONE local pointer v (v not written in the
                # body) read through a new walking pointer `T* p = v;` stepped with j (deep2-il 0x4ca6a0 `tiles`)
                idx = [k for k in uses if k >= 2 and t[k - 1].text == '[' and t[k + 1].text == ']' and
                       t[k - 2].kind == 'id']
                vb = {t[k - 2].text for k in idx}
                if not ok and len(vb) == 1 and idx:
                    v = vb.pop()
                    ty = self.local_types.get(v, '')
                    vw = [k for k in self.uses(v, blo, bhi) if t[k + 1].text in self.S.ASSIGN_OPS or
                          t[k + 1].text in ('++', '--') or t[k - 1].text in ('++', '--')]
                    if '*' in ty and '[]' not in ty and not vw and ',' not in step:
                        p = self.fresh_from(v[:-1] if v.endswith('s') and len(v) > 2 else v + 'p')
                        reps = [(st.lo, st.lo, self.T('%s %s = %s;' % (ty.replace(' *', '*'), p, v))),
                                (slo, shi, self.T('%s++, %s++' % (j, p)))]
                        reps += [(k - 2, k + 2, self.T(('(*%s)' if k + 2 < len(t) and t[k + 2].text in ('.', '->', '[')
                                                         else '*%s') % p)) for k in idx]
                        out.append(Edit('ptrwalk', 'walk %s beside %s over %s (%d of %d uses)' % (p, j, v, len(idx),
                                                                                         len(uses)), reps))
                if not ok or len(bases) != 1:
                    self.skips['ptrwalk:shape'] += 1
                    continue
                v = bases.pop()
                if v in self.local_types and '*' in self.local_types[v] and '[]' not in self.local_types[v]:
                    vu = self.uses(v, blo, bhi)
                    if len(vu) != len(uses) or any(self.is_write(k) for k in vu) or self.uses(v, st.hi, blk.hi) \
                            or self.uses(v, st.cond[0], st.cond[1]):
                        self.skips['ptrwalk:vuse'] += 1
                        continue
                    # v must be set in the loop's own block before it (re-initialised per outer iteration)
                    if not any(self.uses(v, s.lo, s.hi) and s.hi <= st.lo for s in blk.body):
                        if v not in self.sh.param_types:
                            self.skips['ptrwalk:vdef'] += 1
                            continue
                    reps = [(slo, shi, self.T('%s++, %s++' % (j, v)))]
                    reps += [(k - 2, k + 2, self.T(('(*%s)' if k + 2 < len(t) and t[k + 2].text in ('.', '->', '[')
                                                     else '*%s') % v)) for k in uses]
                    out.append(Edit('ptrwalk', 'walk %s over %s' % (v, j), reps))
                else:
                    self.skips['ptrwalk:base'] += 1
            elif len(step) == 5 and step[1] == '++' and step[2] == ',' and step[4] == '++' and step[0] == j:
                v = step[3]
                if v not in self.local_types or '*' not in self.local_types[v]:
                    continue
                vu = self.uses(v, blo, bhi)
                if not vu or any(self.is_write(k) for k in vu) or self.uses(v, st.hi, blk.hi):
                    continue
                if not all(k > 0 and t[k - 1].text == '*' and t[k - 2].text in ('(', '=', '==', '!=', '||', '&&', ',', 'return', '{', ';', '!')
                           for k in vu):
                    self.skips['unwalk:shape'] += 1
                    continue
                reps = [(slo, shi, self.T('%s++' % j))] + [(k - 1, k + 1, self.T('%s[%s]' % (v, j))) for k in vu]
                out.append(Edit('ptrwalk', 'unwalk %s -> %s[%s]' % (v, v, j), reps))
        return out

    # ---------------------------------------------------------------- (f) split / merge
    def k_split(self):
        S, t = self.S, self.t
        out = []
        for blk, _ in self.ctx.root.walk():
            if blk.kind != 'block':
                continue
            for i, st in enumerate(blk.body):
                if st.kind != 'decl' or len(st.names) != 1 or st.static:
                    continue
                d = st.names[0]
                if not d['init'] or d['init'][2] != '=' or d['arr'] or not d['ptr']:
                    continue
                try:
                    e = self.ctx.expr(d['init'][0], d['init'][1])
                except (S.ParseError, KeyError, IndexError, RecursionError):
                    continue
                if not self.plain_value(e):
                    continue
                nm = d['name']
                if any(self.is_write(k) for k in self.uses(nm, st.hi, blk.hi)):
                    continue
                users = [s for s in blk.body[i + 1:] if self.uses(nm, s.lo, s.hi)]
                if len(users) < 2 or any(s.kind not in ('expr', 'return', 'decl', 'if') for s in users[1:]):
                    continue
                if any(s.kind in ('case', 'default', 'label') for s in blk.body):
                    continue
                ty = self.txt(st.type_lo, st.type_hi) + ' *'
                reps = []
                for s in users[1:]:
                    n2 = self.fresh_from(nm)
                    reps.append((s.lo, s.lo, self.T('%s %s =' % (ty, n2)) + self.copy(d['init'][0], d['init'][1]) + self.T(';')))
                    reps += [(k, k + 1, self.T(n2)) for k in self.uses(nm, s.lo, s.hi)]
                out.append(Edit('split', 'S %s: one local per statement (%d)' % (nm, len(users)), reps))
        return out

    def k_merge(self):
        S, t = self.S, self.t
        out = []
        for blk, _ in self.ctx.root.walk():
            if blk.kind != 'block':
                continue
            occ = defaultdict(list)       # value text -> [(stmt index, lo, hi)]
            if any(s.kind in ('case', 'default', 'label') for s in blk.body):
                self.skips['merge:switch'] += 1
                continue
            for i, st in enumerate(blk.body):
                if st.kind in ('case', 'default', 'label'):
                    continue
                for q in range(st.lo, st.hi - 1):
                    if t[q].kind == 'id' and t[q + 1].text == '->' and (q == 0 or t[q - 1].text not in ('.', '->', '::')):
                        nm = t[q].text
                        if nm in self.gt or (nm.startswith('m_') and nm not in self.ctx.locals):
                            occ[nm].append((i, q))
            for nm, lst in occ.items():
                stm = sorted({i for i, _ in lst})
                if len(stm) < 2:
                    continue
                n = self.S.Expr('atom', lst[0][1], lst[0][1] + 1)
                ty = self.vtype(n)
                if not ty or '*' not in ty:
                    continue
                first = blk.body[stm[0]]
                if any(self.is_write(k) for k in self.uses(nm, blk.lo, blk.hi)):
                    continue
                ln = self.fresh_from(nm)
                reps = [(first.lo, first.lo, self.T('%s %s = %s;' % (ty, ln, nm)))] + [(q, q + 1, self.T(ln)) for _, q in lst]
                out.append(Edit('merge', 'S %s: one local for %d statements' % (nm, len(stm)), reps))
        return out

    # ---------------------------------------------------------------- (g) read-modify-write of a global / member
    def k_rmw(self):
        """`X = .. X ..;` / `X op= e;` with X a plain global / member value: the read named in a local declared just
        before the statement (`T v = X; X = v + e;`; deep1 0x45e9e0 `float phase = g_x; g_x = phase + s_step;`)"""
        S, t = self.S, self.t
        out = []
        for st, par, lo, hi in self.stmt_sites():
            if st.kind != 'expr':
                continue
            try:
                root = self.ctx.expr(lo, hi)
            except (S.ParseError, KeyError, IndexError, RecursionError):
                continue
            if root.kind != 'bin' or root.op not in S.ASSIGN_OPS:
                continue
            lhs, rhs = root.kids[0], root.kids[1]
            if not self.plain_value(lhs):
                continue
            ltxt = self.txt(lhs.lo, lhs.hi)
            ty = self.vtype(lhs)
            if not ty:
                self.skips['rmw:type'] += 1
                continue
            hascall = any(n.kind == 'call' for n, _ in rhs.walk())
            if root.op == '=':
                occ = [n for n, _ in rhs.walk() if n.kind != 'paren' and self.plain_value(n) and
                       self.txt(n.lo, n.hi) == ltxt]
                if not occ:
                    continue
                flag = 'U ' if (hascall or any(self.guarded(root, n) for n in occ)) else ''
                if flag and not self.allow_unsafe:
                    self.skips['rmw:unsafe'] += 1
                    continue
                nm = self.fresh_from(ltxt)
                reps = [(st.lo, st.lo, self.decl_toks(ty, nm, lhs))] + [(n.lo, n.hi, self.T(nm)) for n in occ]
                what = '%sread of %s named before its store: %s' % (flag, ltxt, self.txt(lo, hi)[:60])
            else:
                flag = 'U ' if hascall else ''
                if flag and not self.allow_unsafe:
                    self.skips['rmw:unsafe'] += 1
                    continue
                q = lhs.hi
                if t[q].text != root.op:
                    self.skips['rmw:shape'] += 1
                    continue
                nm = self.fresh_from(ltxt)
                simple = rhs.kind == 'atom' or rhs.kind == 'paren'
                reps = [(st.lo, st.lo, self.decl_toks(ty, nm, lhs)),
                        (q, q + 1, self.T('= %s %s%s' % (nm, root.op[:-1], '' if simple else ' (')))]
                if not simple:
                    reps.append((rhs.hi, rhs.hi, self.T(')')))
                what = '%s%s %s .. -> %s = %s %s ..' % (flag, ltxt, root.op, ltxt, nm, root.op[:-1])
            if self.in_case_block(st):
                reps = [(st.lo, st.lo, self.T('{') + reps[0][2])] + reps[1:] + [(st.hi, st.hi, self.T('}'))]
                what += ' {}'
            out.append(Edit('rmw', what, reps))
        return out

    # ---------------------------------------------------------------- ilgens own generators as text edits
    def _own(self, kind):
        import ilgens as G
        vs = G.gen_own(None, self.addr, self.base_text)
        return [TextEdit(kind, ('U ' if v.unsafe else '') + v.desc, v.hunks) for v in vs if v.kind == 'own:' + kind]

    def k_nameglob(self):
        """a global pointer (or the inner global of `#define g ((T*) inner)`) read at one statement named in a local
        declared right before it (deep1 X51: 0x501230 0x47a8e0 0x4761e0 0x4cfc00 0x4fe440)"""
        return self._own('nameglob')

    def k_opsplit(self):
        """(optional) `T x = A op B;` -> `T x = A; x op= B;` (ilgens own:opsplit; deep2-il 0x4d1390)"""
        return self._own('opsplit')

    def k_callunname(self):
        """(optional) `T x = call(..);` used once in the next statement -> the call written at its use (ilgens
        own:callunname; deep2-il 0x4d0890)"""
        return self._own('callunname')

    def k_stmtswap(self):
        """(optional) two adjacent plain stores swapped (ilgens own:stmtswap; deep2-il 0x448980)"""
        return self._own('stmtswap')

    def k_reuse1(self):
        """(optional) one use of an initialised local replaced by its initialiser (re-read; 0x445a80)"""
        return self._own('reuse1')

    def etext(self, es):
        """unit text with the edits es applied (token edits first, then text hunks in order)"""
        tx = self.text([r for e in es for r in e.reps])
        for e in es:
            for o, n in getattr(e, 'hunks', None) or []:
                if tx.count(o) != 1:
                    raise ValueError('text hunk does not apply')
                tx = tx.replace(o, n)
        return tx

    # ---------------------------------------------------------------- text
    def text(self, reps):
        pres = {}
        body = []
        for r in reps:
            if r[0] < 0:
                pres[r[2][1]] = r[2][2]
            else:
                body.append(r)
        tx = self.sh.text_of(RE.apply(self.body, body))
        if pres:
            m = None
            for mm in re.finditer(r'(?im)^[ \t]*//[ \t]*\w+:[ \t]*LEGORACERS2[ \t]+0x0*%x\b[^\n]*\n' % self.addr, tx):
                m = mm
                break
            if m is None:
                raise ValueError('no annotation line for 0x%x' % self.addr)
            pos = m.start()
            # step back over a contiguous run of annotation / comment lines directly above
            while True:
                prev = tx.rfind('\n', 0, pos - 1)
                line = tx[prev + 1:pos]
                if pos > 0 and re.match(r'^[ \t]*//', line):
                    pos = prev + 1
                else:
                    break
            tx = tx[:pos] + ''.join(pres[g] for g in sorted(pres)) + tx[pos:]
        return tx

    def edits(self, kinds, cap, passes=(), pcap=0, allow_unsafe=False):
        out = []
        self.allow_unsafe = allow_unsafe
        for k in kinds:
            fn = getattr(self, 'k_' + k, None)
            if fn is None:
                continue
            try:
                es = fn()
            except Exception as e:  # pylint: disable=broad-except
                sys.stderr.write('  0x%x: %s failed: %r\n' % (self.addr, k, e))
                self.skips[k + ':error'] += 1
                es = []
            for i, e in enumerate(es[:cap]):
                e.site = i
            out += es[:cap]
        seen = {hashlib.sha1(self.base_text.encode('utf-8', 'replace')).digest()}
        res = []
        for e in out:
            try:
                tx = self.etext([e])
            except Exception:  # pylint: disable=broad-except
                self.skips[e.kind + ':render'] += 1
                continue
            h = hashlib.sha1(tx.encode('utf-8', 'replace')).digest()
            if h in seen:
                self.skips[e.kind + ':dupe'] += 1
                continue
            seen.add(h)
            res.append(e)
        return res


# ------------------------------------------------------------------------------------------ run
def read_addrs(a):
    addrs = [int(x, 16) for x in a.addrs]
    if a.list:
        for line in open(a.list):
            m = re.match(r'\s*(0x[0-9a-fA-F]+)', line)
            if m:
                addrs.append(int(m.group(1), 16))
    return addrs


def unit_path(a, unit):
    return os.path.abspath(a.src) if a.src else os.path.join(ROOT, 'src', unit)


def cmd_run(a):
    import regscreen as RS
    import c2replay as C
    import c2replay_il as IL
    import fscore
    import slots
    from concurrent.futures import ProcessPoolExecutor, as_completed
    os.makedirs(RS.WORK, exist_ok=True)
    kinds = a.kinds.split(',') if a.kinds else KINDS
    addrs = read_addrs(a)
    byunit = defaultdict(list)
    for ad in addrs:
        u = fscore.find_unit(ad, os.path.join(ROOT, 'src'))
        if not u:
            sys.stderr.write('0x%x: no unit\n' % ad)
            continue
        byunit[os.path.basename(u[0])].append(ad)
    gen = RS.Gen()
    done = set()
    donefn = set()
    if os.path.exists(a.out):
        for line in open(a.out, errors='replace'):
            f = line.rstrip('\n').split('\t')
            if len(f) > 3 and f[0] != 'unit':
                done.add((f[1], f[2], f[3]))
                if f[2] == 'END':
                    donefn.add(f[1])
    else:
        open(a.out, 'w').write('unit\tfn\tkind\tsite\tcls\tilraw\tilnorm\tregmap\tscore\tdigest\tdesc\n')
    if a.dry:
        for unit, fns in byunit.items():
            for f in fns:
                try:
                    F = NbFn(gen, unit_path(a, unit), f)
                except Exception as e:  # pylint: disable=broad-except
                    print('0x%x %s PARSE %r' % (f, unit, e))
                    continue
                es = F.edits(kinds, a.cap, (), 0, not a.no_unsafe)
                cnt = defaultdict(int)
                for e in es:
                    cnt[e.kind] += 1
                print('0x%x %s %d edits: %s | skips %s' % (f, unit, len(es), ' '.join('%s=%d' % kv for kv in sorted(cnt.items())),
                                                           dict(F.skips)))
                if a.verbose:
                    for e in es:
                        print('   %s %d %s' % (e.kind, e.site, e.desc))
        return 0
    outf = open(a.out, 'a')
    t00 = time.time()
    stopped = False
    with slots.hold(cpu=a.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        with ProcessPoolExecutor(a.jobs, initializer=RS._winit, initargs=('orig',)) as ex:
            for unit, fns in byunit.items():
                fns = [f for f in fns if '0x%x' % f not in donefn]
                if not fns:
                    continue
                if time.time() - t00 > a.budget:
                    stopped = True
                    break
                path = unit_path(a, unit)
                bd = C.capture(unit, out=os.path.join(RS.WORK, 'base-%d-%s' % (os.getpid(), unit)), quiet=True)
                meta = json.load(open(os.path.join(bd, 'meta.json')))
                mangled = {}
                for f in RS.unit_fns(unit):
                    try:
                        mangled[f] = IL.decorated(meta, f)
                    except Exception:  # pylint: disable=broad-except
                        pass
                shutil.rmtree(bd, ignore_errors=True)
                for f in fns:
                    if time.time() - t00 > a.budget:
                        stopped = True
                        break
                    if f not in mangled:
                        sys.stderr.write('0x%x: no mangled name\n' % f)
                        outf.write('%s\t0x%x\tEND\t0\tNA\t\t\t\t\t\tno mangled name\n' % (unit, f))
                        continue
                    try:
                        F = NbFn(gen, path, f)
                    except Exception as e:  # pylint: disable=broad-except
                        outf.write('%s\t0x%x\tPARSE\t0\tNA\t\t\t\t\t\t%r\n' % (unit, f, e))
                        outf.write('%s\t0x%x\tEND\t0\tNA\t\t\t\t\t\t\n' % (unit, f))
                        continue
                    one = {f: mangled[f]}
                    b0 = ex.submit(RS._measure, unit, F.base_text, 'eb_%x' % f, one, f, None, None).result()
                    if b0['cf'] or f not in b0['fns']:
                        outf.write('%s\t0x%x\tBASEFAIL\t0\tNA\t\t\t\t\t\t\n' % (unit, f))
                        outf.write('%s\t0x%x\tEND\t0\tNA\t\t\t\t\t\t\n' % (unit, f))
                        continue
                    basefb = b0['fns'][f]
                    based = {f: RS.digest(basefb)}
                    baseil = b0['il'].get(f)
                    bscore = b0['score']
                    if ('0x%x' % f, 'BASE', '0') not in done:
                        outf.write('%s\t0x%x\tBASE\t0\tI\t1\t1\t\t%s\t%s\t\n' % (unit, f, '' if bscore is None else '%.2f' % bscore,
                                                                               based[f]))
                    es = F.edits(kinds, a.cap, (), 0, not a.no_unsafe)
                    results = {}

                    def submit(tag, text):
                        return ex.submit(RS._measure, unit, text, tag, one, f, based, None)

                    def record(kind, site, desc, r):
                        if r['cf']:
                            outf.write('%s\t0x%x\t%s\t%s\tCF\t\t\t\t\t\t%s\n' % (unit, f, kind, site, desc))
                            return None
                        if f in r['fns']:
                            c, rm = RS.classify(basefb, r['fns'][f])
                            dg = RS.digest(r['fns'][f])
                        else:
                            c, rm, dg = 'I', '', based[f]
                        il = r['il'].get(f)
                        ilraw = '' if not il or not baseil else str(int(il[0] == baseil[0]))
                        ilnorm = '' if not il or not baseil else str(int(il[1] == baseil[1]))
                        sc = r.get('score')
                        if sc is None and c == 'I':
                            sc = bscore
                        outf.write('%s\t0x%x\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' % (
                            unit, f, kind, site, c, ilraw, ilnorm, rm, '' if sc is None else '%.2f' % sc, dg, desc))
                        return c, sc, dg

                    futs = {}
                    for e in es:
                        if ('0x%x' % f, e.kind, str(e.site)) in done:
                            continue
                        futs[submit('e_%x_%s_%d' % (f, e.kind, e.site), F.etext([e]))] = e
                    for fu in as_completed(futs):
                        e = futs[fu]
                        try:
                            r = fu.result()
                        except Exception as x:  # pylint: disable=broad-except
                            r = {'cf': True, 'log': repr(x)}
                        got = record(e.kind, e.site, e.desc, r)
                        if got:
                            results[(e.kind, e.site)] = (e,) + got
                    outf.flush()
                    best1 = max([v[2] for v in results.values() if v[2] is not None] or [-1])
                    npair, best2 = 0, -1
                    if a.pairs and results and best1 < 99.995:
                        bydg = {}
                        for (kind, site), (e, c, sc, dg) in results.items():
                            if sc is None:
                                continue
                            if c == 'I':
                                dg = 'I.%s.%d' % (kind, site)   # identical code alone: may still matter as a pair
                            rank = (0 if sc > (bscore or 0) + 0.005 else (1 if c in ('R', 'S') else (3 if c == 'I' else 2)),
                                    -sc, len(e.reps))
                            if dg not in bydg or rank < bydg[dg][0]:
                                bydg[dg] = (rank, e)
                        cands = [e for _, e in sorted(bydg.values(), key=lambda v: v[0])][:a.pairs]
                        futs = {}
                        for i in range(len(cands)):
                            for j in range(i + 1, len(cands)):
                                x, y = cands[i], cands[j]
                                if not RE.compatible(x, y) or (getattr(x, 'hunks', None) and getattr(y, 'hunks', None)
                                                                and set(x.hunks) & set(y.hunks)):
                                    continue
                                site = '%s.%d+%s.%d' % (x.kind, x.site, y.kind, y.site)
                                if ('0x%x' % f, 'PAIR', site) in done:
                                    continue
                                try:
                                    tx = F.etext([x, y])
                                except Exception:  # pylint: disable=broad-except
                                    continue
                                futs[submit('p_%x_%d_%d' % (f, i, j), tx)] = (site, '[%s] + [%s]' % (x.desc, y.desc))
                        for fu in as_completed(futs):
                            site, desc = futs[fu]
                            try:
                                r = fu.result()
                            except Exception as x:  # pylint: disable=broad-except
                                r = {'cf': True, 'log': repr(x)}
                            got = record('PAIR', site, desc, r)
                            npair += 1
                            if got and got[1] is not None:
                                best2 = max(best2, got[1])
                    sk = ' '.join('%s=%d' % kv for kv in sorted(F.skips.items()))
                    outf.write('%s\t0x%x\tEND\t0\tNA\t\t\t\t\t\tskips %s\n' % (unit, f, sk))
                    outf.flush()
                    print('0x%x %s base %s | %d singles best %.2f | %d pairs best %.2f | %.0f s' % (
                        f, unit, '-' if bscore is None else '%.2f' % bscore, len(results), best1, npair, best2,
                        time.time() - t00), flush=True)
                if stopped:
                    break
    outf.close()
    if stopped:
        print('BUDGET reached after %.0f s: rerun the same command to continue' % (time.time() - t00))
    return 0


# ------------------------------------------------------------------------------------------ spec
def _hunks(old, new):
    """[(old_text, new_text)] minimal line hunks, each widened by context lines until old_text is unique in old"""
    import difflib
    a = old.splitlines(True)
    b = new.splitlines(True)
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    out = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            continue
        lo, hi = i1, i2
        blo, bhi = j1, j2
        while True:
            ot = ''.join(a[lo:hi])
            if ot and old.count(ot) == 1:
                break
            if lo > 0:
                lo -= 1
                blo -= 1
            if hi < len(a):
                hi += 1
                bhi += 1
            if lo == 0 and hi == len(a):
                break
        out.append((''.join(a[lo:hi]), ''.join(b[blo:bhi])))
    # merge overlapping hunks by applying sequentially on a check copy
    return out


def cmd_spec(a):
    import regscreen as RS
    import fscore
    ad = int(a.addr, 16)
    u = fscore.find_unit(ad, os.path.join(ROOT, 'src'))
    unit = os.path.basename(u[0])
    gen = RS.Gen()
    path = unit_path(a, unit)
    F = NbFn(gen, path, ad)
    es = F.edits(a.kinds.split(',') if a.kinds else KINDS, 100000, (), 0, True)
    idx = {(e.kind, e.site): e for e in es}
    specs = []
    it = iter(a.items)
    for k in it:
        s = next(it)
        if k == 'PAIR':
            specs += [tuple(x.rsplit('.', 1)) for x in s.split('+')]
        else:
            specs.append((k, s))
    chosen, descs = [], []
    for k, s in specs:
        e = idx.get((k, int(s)))
        if e is None:
            sys.exit('no edit %s %s' % (k, s))
        chosen.append(e)
        descs.append('%s %s: %s' % (k, s, e.desc))
    lf = lambda s: s.replace('\r\n', '\n')          # fscore reads the unit as latin-1 with CRLF -> LF
    filetext = lf(open(path, 'rb').read().decode('latin-1'))
    base = lf(F.base_text)
    new = lf(F.etext(chosen))
    if base != filetext:
        print('WARNING: rendered base differs from the file text (macro expansion?); spec may not apply')
    import ilgens as G
    hunks = G.hunks_of(filetext if base == filetext else base, new) or _hunks(filetext if base == filetext else base, new)
    chk = filetext
    for o, n in hunks:
        if chk.count(o) != 1:
            sys.exit('hunk not unique in file: %r' % o[:200])
        chk = chk.replace(o, n)
    if chk != new and base == filetext:
        sys.exit('spec does not reproduce the variant text')
    name = a.name or ('_'.join('%s%s' % (k, s) for k, s in specs))
    vs = {}
    if os.path.exists(a.out):
        ns = {}
        exec(compile(open(a.out).read(), a.out, 'exec'), ns)   # our own generated spec
        vs = ns.get('VARIANTS', {})
    vs[name] = hunks
    with open(a.out, 'w', newline='') as fo:
        fo.write('# nbsweep spec for 0x%x (%s)\n' % (ad, unit))
        fo.write('VARIANTS = {\n')
        for nm, hs in vs.items():
            fo.write('    %r: [\n' % nm)
            for o, n in hs:
                fo.write('        (%r,\n         %r),\n' % (o, n))
            fo.write('    ],\n')
        fo.write('}\n')
    a.descs = descs
    print('\n'.join(descs))
    print('wrote %s variant %s (%d hunks)' % (a.out, name, len(hunks)))
    return 0


# ------------------------------------------------------------------------------------------ best / stats
def _rows(files):
    base, rows = {}, defaultdict(list)
    for fn in files:
        for line in open(fn, errors='replace'):
            f = line.rstrip('\n').split('\t')
            if len(f) < 11 or f[0] == 'unit':
                continue
            if f[2] == 'BASE':
                base[f[1]] = (f[0], float(f[8]) if f[8] else None)
            elif f[2] not in ('END', 'PARSE', 'BASEFAIL'):
                rows[f[1]].append(f)
    return base, rows


def cmd_best(a):
    base, rows = _rows(a.files)
    for fn in sorted(base, key=lambda x: base[x][0]):
        unit, b = base[fn]
        rs = sorted([r for r in rows[fn] if r[8] and r[4] != 'CF'], key=lambda r: -float(r[8]))
        top = [r for r in rs if b is not None and float(r[8]) >= b + a.min]
        print('%s %s base %s: %d scored, %d changed code, %d gains' % (fn, unit, b, len(rs), sum(1 for r in rs if r[4] != 'I'), len(top)))
        for r in top[:a.top]:
            print('    %s %s %s %s il=%s | %s' % (r[8], r[2], r[3], r[4], r[6], r[10][:150]))
    return 0


def cmd_stats(a):
    base, rows = _rows(a.files)
    st = defaultdict(lambda: [0, 0, 0, 0, 0, 0])   # tried, cf, changed code, il changed, gains, 100s
    for fn, rs in rows.items():
        b = base.get(fn, (None, None))[1]
        for r in rs:
            k = r[2] + ('/U' if r[10].startswith('U ') or ' U ' in r[10][:3] else '')
            s = st[k]
            s[0] += 1
            if r[4] == 'CF':
                s[1] += 1
                continue
            if r[4] != 'I':
                s[2] += 1
            if r[6] == '0':
                s[3] += 1
            if r[8] and b is not None and float(r[8]) > b + 0.005:
                s[4] += 1
            if r[8] and float(r[8]) >= 99.995:
                s[5] += 1
    print('%-14s %6s %5s %7s %6s %6s %5s' % ('kind', 'tried', 'CF', 'changed', 'ILchg', 'gains', '100s'))
    for k in sorted(st):
        print('%-14s %6d %5d %7d %6d %6d %5d' % ((k,) + tuple(st[k])))
    return 0


CONF_HDR = 'fn\tunit\tkind\tsite\tsweep\tbase\tfscore\tothers\tdesc\tspec\n'


def _fscore_variant(addr, spec, name, src):
    import subprocess
    cmd = [sys.executable, os.path.join(ROOT, 'tools', 'fscore.py'), '0x%x' % addr, '--variant', spec, '--names', name,
           '--others', '--jobs', '2']
    if src:
        cmd += ['--src', src]
    try:
        r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=1500)
    except subprocess.TimeoutExpired:
        return None, None, 'timeout'
    base = sc = None
    oth = ''
    for l in r.stdout.splitlines():
        m = re.match(r'^(\S+)\s+0x[0-9a-f]+\s+([\d.]+)%', l)
        if m and m.group(1) == 'base':
            base = float(m.group(2))
        elif m and m.group(1) == name:
            sc = float(m.group(2))
        elif 'others changed' in l:
            oth = l.split(':', 1)[1].strip()
        elif 'COMPILE FAILED' in l:
            oth = 'COMPILE FAILED'
    if base is None and sc is None:
        oth = (r.stdout[-200:] + r.stderr[-200:]).replace('\n', ' | ').replace('\t', ' ')
    return base, sc, oth


def cmd_confirm(a):
    """every gaining row of the sweep TSVs -> spec (nbsweep spec) -> fscore --variant --others -> --out TSV (resumable)"""
    base, rows = _rows(a.files)
    done = set()
    if os.path.exists(a.out):
        for l in open(a.out, errors='replace'):
            f = l.rstrip('\n').split('\t')
            if len(f) > 3:
                done.add((f[0], f[2], f[3]))
    else:
        open(a.out, 'w').write(CONF_HDR)
    sd = os.path.join(os.path.dirname(os.path.abspath(a.out)), 'specs')
    os.makedirs(sd, exist_ok=True)
    todo = []
    for fn, rs in rows.items():
        unit, b = base.get(fn, (None, None))
        if b is None or (a.only and fn not in a.only.split(',')):
            continue
        g = [r for r in rs if r[8] and r[4] != 'CF' and float(r[8]) >= b + a.min]
        g.sort(key=lambda r: -float(r[8]))
        for r in g[:a.top]:
            todo.append((fn, unit, b, r))
    todo.sort(key=lambda x: -float(x[3][8]))
    import time
    t0 = time.time()
    for fn, unit, b, r in todo:
        if (fn, r[2], r[3]) in done:
            continue
        if a.budget and time.time() - t0 > a.budget:
            print('BUDGET reached: rerun to continue')
            break
        kind, site = r[2], r[3]
        items = [kind, site] if kind != 'PAIR' else ['PAIR', site]
        kinds = sorted({x.rsplit('.', 1)[0] for x in site.split('+')}) if kind == 'PAIR' else [kind]
        name = re.sub(r'\W', '_', '%s_%s' % (kind, site))[:60]
        spec = os.path.join(sd, '%s_%s.py' % (fn, name))
        if os.path.exists(spec):
            os.remove(spec)
        try:
            ns = argparse.Namespace(addr=fn, items=items, out=spec, name=name, src=a.src, kinds=','.join(kinds))
            cmd_spec(ns)
            if kind != 'PAIR' and ns.descs[0].split(': ', 1)[-1][:60] != r[10][:60]:
                raise SystemExit('site numbering changed since the sweep (%s)' % ns.descs[0][:80])
            bs, sc, oth = _fscore_variant(int(fn, 16), spec, name, a.src)
        except SystemExit as e:
            bs, sc, oth, spec = None, None, 'spec failed: %s' % e, ''
        line = '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' % (
            fn, unit, kind, site, r[8], '' if bs is None else '%.2f' % bs, '' if sc is None else '%.2f' % sc, oth,
            r[10][:200], os.path.relpath(spec, ROOT) if spec else '')
        open(a.out, 'a').write(line)
        print(line.rstrip('\n'), flush=True)
    return 0


def cmd_selftest(a):
    """pre-fix watercourse.cpp rebuilt from git (commit 5e7c1b07 reverted inside 0x501230) -> the sweep must find
    `cRenderer* renderer = g_renderer;` (callobj / nameglob) at 100, and fscore must confirm it from the spec."""
    import subprocess
    import ilgens as G
    d = os.path.join(HERE, 'selftest_%d' % os.getpid())
    pre, ok, bad = G.write_prefix('5e7c1b07', 'watercourse.cpp', d, near='LEGORACERS2 0x501230')
    print('pre-fix copy %s (%d hunk reverted, %d failed)' % (pre, ok, bad))
    out = os.path.join(d, 'nb.tsv')
    ns = argparse.Namespace(addrs=['0x501230'], list=None, out=out, jobs=a.jobs, kinds='callobj,nameglob', cap=60,
                            pairs=0, budget=900, src=pre, no_unsafe=False, dry=False, verbose=False)
    cmd_run(ns)
    hits, base = [], 100.0
    for line in open(out):
        f = line.rstrip('\n').split('\t')
        if len(f) > 8 and f[2] == 'BASE' and f[8]:
            base = float(f[8])
        if len(f) > 10 and f[2] in ('callobj', 'nameglob') and f[8] and float(f[8]) >= 99.995:
            hits.append((f[2], f[3], f[10]))
    for h in hits:
        print('  100: %s %s %s' % h)
    # not vacuous: the revert must have applied and the start must be below 100
    good = any(h[0] == 'callobj' for h in hits) and ok >= 1 and bad == 0 and base < 99.995
    if not good:
        print('  revert %d/%d, base %.2f' % (ok, bad, base))
    if good:
        spec = os.path.join(d, 'spec.py')
        k, s, _ = [h for h in hits if h[0] == 'callobj'][0]
        cmd_spec(argparse.Namespace(addr='0x501230', items=[k, s], out=spec, name='self', src=pre, kinds='callobj,nameglob'))
        r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'fscore.py'), '0x501230', '--src', pre, '--variant',
                            spec, '--names', 'self', '--others', '--jobs', '2'], cwd=ROOT, capture_output=True, text=True)
        lines = [l for l in r.stdout.splitlines() if l.startswith(('base', 'self')) or 'others' in l]
        print('\n'.join('  fscore: ' + l for l in lines))
        good = any(l.startswith('self') and '100.00%' in l for l in lines)
    print('SELFTEST', 'PASS' if good else 'FAIL')
    if good:
        shutil.rmtree(d, ignore_errors=True)
    return 0 if good else 1


def main():
    if '--selftest' in sys.argv[1:]:
        sys.argv = [sys.argv[0], 'selftest'] + [x for x in sys.argv[1:] if x != '--selftest']
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd')
    st = sub.add_parser('selftest', help='re-derive the 0x501230 closure from its pre-fix source (git)')
    st.add_argument('--jobs', type=int, default=4)
    r = sub.add_parser('run', help='sweep functions (resumable: rows already in --out are skipped)')
    r.add_argument('addrs', nargs='*')
    r.add_argument('--list')
    r.add_argument('--out', default=os.path.join(HERE, 'nb.tsv'))
    r.add_argument('--jobs', type=int, default=4)
    r.add_argument('--kinds')
    r.add_argument('--cap', type=int, default=60)
    r.add_argument('--pairs', type=int, default=6)
    r.add_argument('--budget', type=float, default=480)
    r.add_argument('--src')
    r.add_argument('--no-unsafe', action='store_true')
    r.add_argument('--dry', action='store_true')
    r.add_argument('-v', dest='verbose', action='store_true')
    b = sub.add_parser('best')
    b.add_argument('files', nargs='+')
    b.add_argument('--min', type=float, default=0.01)
    b.add_argument('--top', type=int, default=8)
    s = sub.add_parser('spec')
    s.add_argument('addr')
    s.add_argument('items', nargs='+')
    s.add_argument('--out', required=True)
    s.add_argument('--name')
    s.add_argument('--src')
    s.add_argument('--kinds', help='the --kinds of the run that produced the site numbers')
    c = sub.add_parser('confirm', help='gaining rows of sweep TSVs -> spec + fscore --variant --others (resumable)')
    c.add_argument('files', nargs='+')
    c.add_argument('--out', required=True)
    c.add_argument('--min', type=float, default=0.01, help='minimum gain over the base')
    c.add_argument('--top', type=int, default=3, help='rows per function (best first)')
    c.add_argument('--only', help='comma list of 0xaddr')
    c.add_argument('--src')
    c.add_argument('--budget', type=float, default=0)
    t = sub.add_parser('stats')
    t.add_argument('files', nargs='+')
    a = ap.parse_args()
    if a.cmd == 'run':
        return cmd_run(a)
    if a.cmd == 'selftest':
        return cmd_selftest(a)
    if a.cmd == 'best':
        return cmd_best(a)
    if a.cmd == 'spec':
        return cmd_spec(a)
    if a.cmd == 'stats':
        return cmd_stats(a)
    if a.cmd == 'confirm':
        return cmd_confirm(a)
    ap.print_help()
    return 2


if __name__ == '__main__':
    sys.exit(main())
