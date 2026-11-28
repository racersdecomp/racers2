#!/usr/bin/env python
"""regscreen_edits.py - deterministic source edits for register residue: naming, distance, width; singles and PAIRS (cx22).

  python tools/regscreen_edits.py run 0xADDR [0xADDR ...] | --list FILE  --out F.tsv [--jobs N] [--kinds a,b]
                                  [--cap K] [--pairs K] [--keep DIR] [--passes a,b] [--pcap K] [--dry]
  python tools/regscreen_edits.py best F.tsv [--min GAIN]
  python tools/regscreen_edits.py show 0xADDR KIND SITE [--kinds ...]      (prints the edited function)

Where regscreen.py samples the permuter's passes at random sites, this tool ENUMERATES every site of a few edit kinds
and keeps each edit as a list of token-range replacements, so that any two edits that do not overlap can be applied
together. Every mutant is one cl compile through the c2replay shim (regscreen's worker), scored against the original.

Legality screen (rules G75, G76): unname / name / dist edits are generated only when the expression has no side
effect and nothing between the old and the new place of evaluation writes an identifier it reads, reads or writes the
moved local, or (when it reads memory) stores or calls anything; no use inside a loop the definition is outside of.
`--unsafe` adds the screened-out ones, marked U. ltype / cmpw / pass:cast_variant are TYPE hypotheses and always U:
for those only a 100 against the original, then equiv, counts.
Kinds:
  unname   a local with an initialiser (or one plain assignment) and 1-3 reads: the initialiser written at the uses
           (all uses and the declaration removed; with 2-3 uses also each use alone)
  name     a side-effect-free expression that occurs twice or more (member, global, cast, integer / float arithmetic,
           with a type the tool can write): `T tmpN = e;` before the statement of the first occurrence, the
           occurrences in that block replaced; a second variant declares it in the innermost block holding them all
  dist     a declaration with an initialiser or a plain assignment moved 1 or 2 statements down or up in its block
           (definition-to-use distance, rule G72)
  ltype    the type of an integer local: int / unsigned int / short / unsigned short / char / unsigned char
  cmpw     one operand of a compare cast to each of those six types (signedness and width of the compare)
  ifelse   block-count forms with the same code (deep10): `if (c) x = e;` -> own local `T y; if (c) y = e; else y = x;`
           (later uses renamed); `x = a; ... if (c) x = e;` -> `if (c) x = e; else x = a;`; the reverse (if / else of
           one variable -> default + one-armed if). An arm that is an empty copy after coalescing is still a block
           while c2 colours, so ranges live across it pay its N_b once more (regwhatif CROSS-ROUND verdict)
  pass:<name>  the permuter pass <name> (--passes), sampled with seeds up to --pcap sites, turned into a token edit
Pairs (--pairs K): per function the K best single edits (score gain first, then edits that changed only registers
against our own code, then other changes; one per distinct result) are combined two at a time.

TSV: unit fn kind site cls ilraw ilnorm regmap score digest desc     (cls as regscreen.py; BASE row per function)
"""
import argparse
import hashlib
import json
import os
import random
import re
import shutil
import sys
import time
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)

INT6 = ['int', 'unsigned int', 'short', 'unsigned short', 'char', 'unsigned char']
PLAIN_INT = {'int', 'long', 'unsigned', 'unsigned int', 'DWORD', 'BOOL', 'UINT', 'LONG', 'ULONG', 'unsigned long'}
CMP = ('<', '>', '<=', '>=', '==', '!=')
DEF_PASSES = ('inline_temp,hoist_temp,hoist_multi,unhoist,lm_call_temp,lm_dup_expr,lm_global_local,lm_merge_locals,'
              'fresh_local,reuse_local,ref_temp,elem_ptr,ptr_walk,unwalk,sink_decl,cast_variant,temp_sink_move,'
              'param_fresh,lm_param_reuse,lm_step_perm,loop_form,early_return,lm_single_exit,ternary,swap_if_else')


class Edit:
    __slots__ = ('kind', 'site', 'desc', 'reps')

    def __init__(self, kind, desc, reps):
        self.kind, self.desc, self.reps, self.site = kind, desc, reps, 0

    def span(self):
        return [(lo, hi) for lo, hi, _ in self.reps]


def apply(body, reps):
    out = list(body)
    for lo, hi, new in sorted(reps, key=lambda r: (-r[0], -r[1])):
        new = list(new)
        if new and hi > lo:
            new[0] = type(new[0])(new[0].kind, new[0].text, body[lo].ws)
        elif new and lo < len(body):
            new[0] = type(new[0])(new[0].kind, new[0].text, '\n\t')
        out[lo:hi] = new
    return out


def compatible(a, b):
    """two edits can be applied together: no range of one touches a range of the other"""
    for lo, hi in a.span():
        for l2, h2 in b.span():
            if lo == hi and l2 == h2:
                if lo == l2:
                    return False
            elif lo == hi:
                if l2 <= lo < h2:
                    return False
            elif l2 == h2:
                if lo <= l2 < hi:
                    return False
            elif lo < h2 and l2 < hi:
                return False
    return True


class Fn:
    """edit enumeration for one function"""

    def __init__(self, gen, path, addr):
        from permuter import source as S, passes as P
        self.S, self.P, self.gen = S, P, gen
        self.sh = gen.shell(path, addr)
        self.body = self.sh.body0
        self.ctx = P.Ctx(self.body, gen.ti, random.Random(0), self.sh.params, True, True)
        self.ctx.ret_type, self.ctx.param_types, self.ctx.gtypes = self.sh.ret_type, self.sh.param_types, gen.gtypes
        self.t = self.body
        self.parent = {}
        for st, par in self.ctx.root.walk():
            self.parent[id(st)] = par
        self.base_text = self.sh.text_of(self.body)
        self.used = {t.text for t in self.body}
        self.allow_unsafe = False

    # ---------------------------------------------------------------- helpers
    def T(self, text):
        return self.S.new_toks(text)

    def copy(self, lo, hi):
        out = [self.S.clone(t) for t in self.t[lo:hi]]
        if out:
            out[0].ws = ' '
        return out

    def txt(self, lo, hi):
        return self.S.text_of(self.t, lo, hi)

    def text(self, reps):
        return self.sh.text_of(apply(self.body, reps))

    def is_write(self, k):
        t = self.t
        nx = t[k + 1].text if k + 1 < len(t) else ''
        pv = t[k - 1].text if k > 0 else ''
        if nx in self.S.ASSIGN_OPS or nx in ('++', '--'):
            return True
        if pv in ('++', '--'):
            return True
        if pv == '&' and k > 1 and (t[k - 2].kind == 'p' and t[k - 2].text not in (')', ']')):
            return True          # address taken
        return False

    def uses(self, name, lo, hi):
        t = self.t
        return [k for k in range(lo, hi) if t[k].kind == 'id' and t[k].text == name and
                (k == 0 or t[k - 1].text not in ('.', '->', '::'))]

    def stmt_in_block(self, k):
        """the statement directly inside a block that holds token k (innermost), its block"""
        best = None
        for st, par in self.ctx.root.walk():
            if par is not None and par.kind == 'block' and st.lo <= k < st.hi:
                best = (st, par)
        return best

    def blocks_holding(self, lo, hi):
        """innermost block statement whose range holds [lo, hi)"""
        best = None
        for st, _ in self.ctx.root.walk():
            if st.kind == 'block' and st.lo <= lo and hi <= st.hi:
                best = st
        return best

    def fresh(self):
        k = 0
        while 'tmp%d' % k in self.used:
            k += 1
        self.used.add('tmp%d' % k)
        return 'tmp%d' % k

    def unsafe(self, e, lo, hi):
        """could e's value differ when evaluated at hi instead of lo? (rough)"""
        ids = set(self.S.idents(self.t, e))
        for q in range(lo, hi):
            x = self.t[q]
            if x.kind == 'id' and x.text in ids and self.is_write(q):
                return True
        if self.P.reads_memory(self.ctx, e) and self.P.stmt_writes(self.ctx, self.S.Stmt('x', lo, hi)):
            return True
        return False

    def in_loop_after(self, def_lo, use_toks):
        """a use sits in a loop that the definition is outside of (the expression would be evaluated again)"""
        for st, _ in self.ctx.root.walk():
            if st.kind in ('for', 'while', 'do') and not (st.lo <= def_lo < st.hi) and any(st.lo <= k < st.hi for k in use_toks):
                return True
        return False

    def legal_move(self, st, skipped, name, isdecl):
        """moving the definition `name = e` across the statements `skipped` cannot change the meaning: e has no side
        effects; no skipped statement reads or writes `name`, writes an identifier e reads, or (when e reads memory)
        stores or calls anything; none is a jump."""
        S, t = self.S, self.t
        lo = st.names[0]['init'][0] if isdecl else st.lo + 2
        hi = st.names[0]['init'][1] if isdecl else st.hi - 1
        if isdecl and st.names[0]['init'][2] != '=':
            return False
        try:
            e = self.ctx.expr(lo, hi)
        except (S.ParseError, KeyError, IndexError, RecursionError):
            return False
        if S.has_side_effects(t, e):
            return False
        ids = set(S.idents(t, e))
        mem = self.P.reads_memory(self.ctx, e)
        for s2 in skipped:
            if self.uses(name, s2.lo, s2.hi):
                return False
            for q in range(s2.lo, s2.hi):
                x = t[q]
                if x.kind == 'id' and x.text in ('return', 'break', 'continue', 'goto'):
                    return False
                if x.kind == 'id' and x.text in ids and self.is_write(q):
                    return False
            if mem and self.P.stmt_writes(self.ctx, s2):
                return False
        return True

    # ---------------------------------------------------------------- unname
    def k_unname(self):
        S, t = self.S, self.t
        out = []
        cands = []          # (name, type text or None, init lo, init hi, delete range, scope hi, what)
        for st, par in self.ctx.root.walk():
            if par is None or par.kind != 'block':
                continue
            if st.kind == 'decl' and len(st.names) == 1 and not st.static:
                d = st.names[0]
                if d['arr']:
                    continue
                ty = self.txt(st.type_lo, st.type_hi) + (' *' if d['ptr'] else '')
                if d['init'] and d['init'][2] == '=':
                    cands.append((d['name'], ty, d['init'][0], d['init'][1], (st.lo, st.hi), par.hi, st.hi))
                elif not d['init']:
                    # one plain assignment statement `x = e;` in the same block
                    asg = [s for s in par.body if s.kind == 'expr' and s.lo > st.lo and t[s.lo].text == d['name'] and
                           t[s.lo + 1].text == '=']
                    wr = [k for k in self.uses(d['name'], st.hi, par.hi) if self.is_write(k)]
                    if len(asg) == 1 and len(wr) == 1:
                        a = asg[0]
                        cands.append((d['name'], ty, a.lo + 2, a.hi - 1, (a.lo, a.hi), par.hi, a.hi))
        for name, ty, ilo, ihi, dele, shi, from_ in cands:
            us = self.uses(name, from_, shi)
            if not 1 <= len(us) <= 3 or any(self.is_write(k) for k in us):
                continue
            if self.uses(name, dele[0], dele[1])[1:] and dele[0] != ilo:
                pass
            try:
                e = self.ctx.expr(ilo, ihi)
            except (S.ParseError, KeyError, IndexError, RecursionError):
                continue
            if S.has_side_effects(t, e):
                continue
            plain = e.kind == 'cast' or (ty.strip() in PLAIN_INT and self.ctx.kind(e) == 'int')

            def rep():
                core = self.T('(') + self.copy(ilo, ihi) + self.T(')')
                if e.kind in ('atom', 'paren'):
                    core = self.copy(ilo, ihi)
                if not plain:
                    core = self.T('((' + ty + ')') + core + self.T(')')
                return core
            flag = 'U ' if self.unsafe(e, from_, us[-1]) or self.in_loop_after(dele[0], us) else ''
            if flag and not self.allow_unsafe:
                continue
            out.append(Edit('unname', '%s%s: all %d uses = %s' % (flag, name, len(us), self.txt(ilo, ihi)[:50]),
                            [(dele[0], dele[1], [])] + [(k, k + 1, rep()) for k in us]))
            if len(us) >= 2:
                for n, k in enumerate(us):
                    out.append(Edit('unname', '%s%s: use %d of %d = %s' % (flag, name, n + 1, len(us), self.txt(ilo, ihi)[:50]),
                                    [(k, k + 1, rep())]))
        return out

    # ---------------------------------------------------------------- name
    def type_of(self, n):
        t = self.t
        if n.kind in ('member', 'atom'):
            nm = t[n.hi - 1].text
            if n.kind == 'atom' and (t[n.lo].kind != 'id' or nm in self.ctx.locals or nm in ('this', 'NULL', 'true', 'false')):
                return None
            ty = self.ctx.ti.type_text(nm)
            if ty and self.ctx.ti.kind_of(nm) in ('int', 'ptr', 'fp') and '[' not in ty:
                return ty
            return None
        if n.kind == 'cast':
            lo, hi = n.op
            return self.txt(lo + 1, hi - 1)
        if n.kind == 'bin' and n.op not in self.S.ASSIGN_OPS and n.op not in (',', '&&', '||'):
            k = self.ctx.kind(n)
            if n.op in CMP:
                return 'int'
            if k == 'int':
                return 'int'
            if k == 'fp':
                return 'float'
        return None

    def k_name(self):
        S, t = self.S, self.t
        groups = defaultdict(list)
        for root, _st in self.ctx.all_exprs():
            for n, par in root.walk():
                if n.kind not in ('member', 'atom', 'cast', 'bin'):
                    continue
                if n.kind == 'atom' and n.hi - n.lo != 1:
                    continue
                if par is not None and par.kind == 'call' and par.kids and par.kids[0] is n:
                    continue                                # the callee
                if par is not None and par.kind == 'member' and par.kids and par.kids[0] is not n:
                    continue
                if S.has_side_effects(t, n):
                    continue
                ty = self.type_of(n)
                if not ty:
                    continue
                groups[self.txt(n.lo, n.hi)].append((n, ty))
        out = []
        for txt, ns in sorted(groups.items(), key=lambda kv: -len(kv[1]) * len(kv[0])):
            ns = sorted(ns, key=lambda x: x[0].lo)
            # outermost only, reads only
            sel = []
            for n, ty in ns:
                if self.is_write(n.hi - 1) or (n.lo > 0 and t[n.lo - 1].text == '&' and t[n.lo - 2].kind == 'p'
                                                and t[n.lo - 2].text not in (')', ']')):
                    continue
                if sel and n.lo < sel[-1][0].hi:
                    continue
                sel.append((n, ty))
            if len(sel) < 2:
                continue
            ty = sel[0][1]
            first = sel[0][0]
            variants = []
            sb = self.stmt_in_block(first.lo)
            if sb is None:
                continue
            st, blk = sb
            inblk = [n for n, _ in sel if blk.lo <= n.lo and n.hi <= blk.hi]
            if len(inblk) >= 2:
                variants.append(('at first use', st, inblk))
                if len(inblk) > 2:
                    variants.append(('first two', st, inblk[:2]))
            allb = self.blocks_holding(first.lo, sel[-1][0].hi)
            if allb is not None and allb is not blk:
                st2 = next((s for s in allb.body if s.lo <= first.lo < s.hi), None)
                if st2 is not None:
                    variants.append(('block of all uses', st2, [n for n, _ in sel]))
            for what, at, occ in variants:
                if at.kind in ('case', 'default', 'label'):
                    continue
                nm = self.fresh()
                flag = 'U ' if self.unsafe(first, at.lo, occ[-1].hi) or self.in_loop_after(at.lo, [n.lo for n in occ]) else ''
                if flag and not self.allow_unsafe:
                    continue
                decl = self.T(ty + ' ' + nm + ' =') + self.copy(first.lo, first.hi) + self.T(';')
                reps = [(at.lo, at.lo, decl)] + [(n.lo, n.hi, self.T(nm)) for n in occ]
                out.append(Edit('name', '%s%s x%d (%s) as %s' % (flag, txt[:50], len(occ), what, ty), reps))
        return out

    def k_name1(self):
        """ONE occurrence of an expression gets a name, declared immediately before the statement that uses it
        (definition-to-use distance 0). Same node filter and legality screen as `name`."""
        S, t = self.S, self.t
        out, seen = [], set()
        for root, _st in self.ctx.all_exprs():
            for n, par in root.walk():
                if n.kind not in ('member', 'cast', 'bin'):
                    continue
                if par is None:
                    continue                                # the whole expression of a statement
                if par.kind == 'call' and par.kids and par.kids[0] is n:
                    continue
                if par.kind == 'member' and par.kids and par.kids[0] is not n:
                    continue
                if par.kind == 'bin' and par.op in S.ASSIGN_OPS and par.kids and par.kids[0] is n:
                    continue                                # the target of an assignment
                if S.has_side_effects(t, n) or (n.lo, n.hi) in seen:
                    continue
                if self.is_write(n.hi - 1) or (n.lo > 0 and t[n.lo - 1].text == '&'):
                    continue
                ty = self.type_of(n)
                if not ty:
                    continue
                sb = self.stmt_in_block(n.lo)
                if sb is None:
                    continue
                at = sb[0]
                if at.kind in ('case', 'default', 'label'):
                    continue
                seen.add((n.lo, n.hi))
                flag = 'U ' if self.unsafe(n, at.lo, n.hi) or self.in_loop_after(at.lo, [n.lo]) else ''
                if flag and not self.allow_unsafe:
                    continue
                nm = self.fresh()
                decl = self.T(ty + ' ' + nm + ' =') + self.copy(n.lo, n.hi) + self.T(';')
                out.append(Edit('name1', '%s%s as %s' % (flag, self.txt(n.lo, n.hi)[:60], ty),
                                [(at.lo, at.lo, decl), (n.lo, n.hi, self.T(nm))]))
        return out

    # ---------------------------------------------------------------- dist
    def k_dist(self):
        t = self.t
        out = []
        for blk, _ in self.ctx.root.walk():
            if blk.kind != 'block':
                continue
            b = blk.body
            for i, st in enumerate(b):
                isdecl = st.kind == 'decl' and len(st.names) == 1 and st.names[0]['init'] and not st.static
                isasg = st.kind == 'expr' and t[st.lo].kind == 'id' and t[st.lo + 1].text == '=' and \
                    t[st.lo].text in self.ctx.locals
                if not (isdecl or isasg):
                    continue
                name = st.names[0]['name'] if isdecl else t[st.lo].text
                for dlt in (1, 2, -1, -2):
                    j = i + dlt
                    if j < 0 or j >= len(b):
                        continue
                    skipped = b[i + 1:j + 1] if dlt > 0 else b[j:i]
                    if any(s.kind in ('case', 'default', 'label', 'return', 'break', 'continue', 'goto') for s in skipped):
                        continue
                    if dlt > 0 and any(self.uses(name, s.lo, s.hi) for s in skipped):
                        continue
                    if dlt < 0 and any(s.kind == 'decl' for s in skipped) and \
                            any(self.uses(n['name'], st.lo, st.hi) for s in skipped if s.kind == 'decl' for n in s.names):
                        continue
                    flag = '' if self.legal_move(st, skipped, name, isdecl) else 'U'
                    if flag and not self.allow_unsafe:
                        continue
                    moved = [self.S.clone(x) for x in t[st.lo:st.hi]]
                    at = b[j].hi if dlt > 0 else b[j].lo
                    out.append(Edit('dist', flag + ' %s %+d: %s' % ('decl' if isdecl else 'asg', dlt, self.txt(st.lo, st.hi)[:50]),
                                    [(st.lo, st.hi, []), (at, at, moved)]))
        # definitions first (G72), then assignments
        out.sort(key=lambda e: (' decl ' not in e.desc, abs(int(re.search(r' ([-+]\d): ', e.desc).group(1)))))
        return out

    # ---------------------------------------------------------------- ifelse (deep10)
    def _single_asg(self, st):
        """`x = e;` (or `{ x = e; }`) with x a local / parameter -> (stmt, name, (elo, ehi)) or None"""
        t = self.t
        if st is not None and st.kind == 'block' and len(st.body) == 1:
            st = st.body[0]
        if st is None or st.kind != 'expr' or st.hi - st.lo < 4:
            return None
        if t[st.lo].kind != 'id' or t[st.lo + 1].text != '=' or t[st.hi - 1].text != ';':
            return None
        nm = t[st.lo].text
        if nm not in self.ctx.locals and nm not in (self.sh.params or ()):
            return None
        return st, nm, (st.lo + 2, st.hi - 1)

    def _pure(self, lo, hi):
        try:
            e = self.ctx.expr(lo, hi)
        except (self.S.ParseError, KeyError, IndexError, RecursionError):
            return False
        return not self.S.has_side_effects(self.t, e)

    def _decl_of(self, name):
        for st, par in self.ctx.root.walk():
            if st.kind == 'decl' and any(n['name'] == name for n in st.names):
                return st, par
        return None, None

    def k_ifelse(self):
        """Block-count edits that keep the generated code (deep10, 0x4c9260): an arm that becomes an empty copy
        after coalescing still is a block while c2 colours, so every range live across the if pays its N_b once
        more (live-through term). Forms: (C) `if (c) x = e;` -> new local `T y; if (c) y = e; else y = x;` with
        the later uses of x in the block renamed (also with the arms swapped); (A) `x = a; ... if (c) x = e;` ->
        `if (c) x = e; else x = a;`; (B) the reverse of A: `if (c) x = e1; else x = e2;` -> `x = e2; if (c) x = e1;`
        and `x = e1; if (!(c)) x = e2;`."""
        t = self.t
        out = []
        for blk, _ in self.ctx.root.walk():
            if blk.kind != 'block':
                continue
            b = blk.body
            for j, st in enumerate(b):
                if st.kind != 'if':
                    continue
                clo, chi = st.cond
                ctext = self.txt(clo, chi)
                if not self._pure(clo, chi):
                    continue
                a1 = self._single_asg(st.then)
                if st.els is None and a1:
                    s1, x, (elo, ehi) = a1
                    etext = self.txt(elo, ehi)
                    # (C) new local for the result
                    dst, dpar = self._decl_of(x)
                    if (dst is not None and dpar is blk and dst.lo < st.lo) or \
                            (dst is None and x in (self.sh.params or ()) and blk is self.ctx.root):
                        if dst is not None:
                            ty = self.txt(dst.type_lo, dst.type_hi)
                            nmi = [n for n in dst.names if n['name'] == x][0]
                            if nmi.get('ptr'):
                                ty += '*'
                        else:
                            ty = (self.sh.param_types or {}).get(x) if isinstance(self.sh.param_types, dict) else None
                        if ty:
                            y = x + '_2'
                            while y in self.used:
                                y += '_'
                            self.used.add(y)
                            ren = [(k, k + 1, self.T(y)) for k in self.uses(x, st.hi, blk.hi - 1)]
                            if ren:
                                for sw in (0, 1):
                                    if sw:
                                        new = '%s %s; if (!(%s)) { %s = %s; } else { %s = %s; }' % (ty, y, ctext, y, x, y, etext)
                                    else:
                                        new = '%s %s; if (%s) { %s = %s; } else { %s = %s; }' % (ty, y, ctext, y, etext, y, x)
                                    out.append(Edit('ifelse', 'C%s new local %s for `if (%s) %s = ...`' % ('s' if sw else '', y, ctext[:30], x),
                                                    [(st.lo, st.hi, self.T(new))] + ren))
                    # (A) a previous plain definition of x moves into an else arm
                    for i in range(j - 1, -1, -1):
                        si = b[i]
                        isdecl = si.kind == 'decl' and len(si.names) == 1 and si.names[0]['name'] == x and \
                            si.names[0]['init'] and si.names[0]['init'][2] == '=' and not si.static
                        isasg = si.kind == 'expr' and t[si.lo].kind == 'id' and t[si.lo].text == x and t[si.lo + 1].text == '='
                        if not (isdecl or isasg):
                            if self.uses(x, si.lo, si.hi):
                                break
                            continue
                        skipped = b[i + 1:j]
                        if self.uses(x, clo, chi) or not self.legal_move(si, skipped, x, isdecl):
                            break
                        if any(s.kind in ('case', 'default', 'label') for s in skipped):
                            break
                        alo, ahi = (si.names[0]['init'][0], si.names[0]['init'][1]) if isdecl else (si.lo + 2, si.hi - 1)
                        atext = self.txt(alo, ahi)
                        keep = self.T('%s %s;' % (self.txt(si.type_lo, si.type_hi) + ('*' if si.names[0].get('ptr') else ''), x)) if isdecl else []
                        for sw in (0, 1):
                            if sw:
                                new = 'if (!(%s)) { %s = %s; } else { %s = %s; }' % (ctext, x, atext, x, etext)
                            else:
                                new = 'if (%s) { %s = %s; } else { %s = %s; }' % (ctext, x, etext, x, atext)
                            out.append(Edit('ifelse', 'A%s `%s = %s` into the else of `if (%s)`' % ('s' if sw else '', x, atext[:25], ctext[:30]),
                                            [(si.lo, si.hi, keep), (st.lo, st.hi, self.T(new))]))
                        break
                # (B) if / else of one variable -> default first, one-armed if
                a2 = self._single_asg(st.els) if st.els is not None else None
                if a1 and a2 and a1[1] == a2[1] and not self.uses(a1[1], clo, chi):
                    x = a1[1]
                    e1, e2 = self.txt(*a1[2]), self.txt(*a2[2])
                    if self._pure(*a2[2]):
                        out.append(Edit('ifelse', 'B `%s = %s;` before a one-armed `if (%s)`' % (x, e2[:25], ctext[:30]),
                                        [(st.lo, st.hi, self.T('%s = %s; if (%s) { %s = %s; }' % (x, e2, ctext, x, e1)))]))
                    if self._pure(*a1[2]):
                        out.append(Edit('ifelse', 'Bs `%s = %s;` before a one-armed `if (!(%s))`' % (x, e1[:25], ctext[:30]),
                                        [(st.lo, st.hi, self.T('%s = %s; if (!(%s)) { %s = %s; }' % (x, e1, ctext, x, e2)))]))
        return out

    # ---------------------------------------------------------------- ltype
    def k_ltype(self):
        out = []
        parser = self.S.Parser(self.t, self.ctx.types)
        decls = [st for st, _ in self.ctx.decls]
        for st, _ in self.ctx.root.walk():
            if st.kind == 'for' and st.init[1] > st.init[0]:
                try:
                    d0 = parser.decl(st.init[0], st.init[1])
                except (self.S.ParseError, IndexError):
                    d0 = None
                if d0 is not None:
                    decls.append(d0)
        for st in decls:
            cur = self.txt(st.type_lo, st.type_hi)
            if getattr(st, 'static', False) or any(d['ptr'] for d in st.names):
                continue
            if self.ctx.ti.kind_of_type(cur, '', self.ctx.ti.typedef_kind) != 'int':
                continue
            for ty in INT6:
                if ty == cur or (cur == 'unsigned' and ty == 'unsigned int'):
                    continue
                out.append(Edit('ltype', 'U %s: %s -> %s' % (','.join(d['name'] for d in st.names), cur, ty),
                                [(st.type_lo, st.type_hi, self.T(ty))]))
        return out

    # ---------------------------------------------------------------- cmpw
    def k_cmpw(self):
        t = self.t
        out = []
        for root, _ in self.ctx.all_exprs():
            for n, _par in root.walk():
                if n.kind != 'bin' or n.op not in CMP:
                    continue
                for side, k in enumerate(n.kids):
                    if k.kind == 'atom' and t[k.lo].kind in ('num', 'chr'):
                        continue
                    if self.ctx.kind(k) in ('fp', 'ptr', 'obj'):
                        continue
                    if k.kind == 'atom' and t[k.lo].text in ('NULL', 'this'):
                        continue
                    for ty in INT6:
                        inner = self.copy(k.lo, k.hi)
                        if k.prec() < 15:
                            inner = self.T('(') + inner + self.T(')')
                        out.append(Edit('cmpw', 'U (%s) on %s of `%s`' % (ty, 'lr'[side], self.txt(n.lo, n.hi)[:50]),
                                        [(k.lo, k.hi, self.T('(' + ty + ')') + inner)]))
        return out

    # ---------------------------------------------------------------- permuter passes as edits
    def k_passes(self, names, pcap):
        out = []
        base = [x.text for x in self.body]
        for p in self.gen.passes:
            if p.name not in names or (not p.preserving and not self.allow_unsafe and p.name != 'cast_variant'):
                continue
            seen = set()
            miss = 0
            for seed in range(pcap * 6):
                try:
                    nb = self.gen.one(self.sh, p, seed)
                except Exception:  # pylint: disable=broad-except
                    nb = None
                if nb is None:
                    miss += 1
                    if miss >= 3 and not seen:
                        break
                    continue
                new = [x.text for x in nb]
                if new == base:
                    continue
                key = tuple(new)
                if key in seen:
                    miss += 1
                    if miss >= pcap * 2:
                        break
                    continue
                seen.add(key)
                a = 0
                while a < len(base) and a < len(new) and base[a] == new[a]:
                    a += 1
                z = 0
                while z < len(base) - a and z < len(new) - a and base[-1 - z] == new[-1 - z]:
                    z += 1
                rep = [self.S.clone(x) for x in nb[a:len(nb) - z]]
                out.append(Edit('pass:' + p.name, '%s tokens %d..%d: %s' % ('' if p.preserving else 'U', a, len(base) - z,
                                                                          ' '.join(x.text for x in rep)[:60]),
                                [(a, len(base) - z, rep)]))
                if len(seen) >= pcap:
                    break
        return out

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
                sys.stderr.write('  %s: %s failed: %r\n' % (hex(self.sh.addr), k, e))
                es = []
            for i, e in enumerate(es[:cap]):
                e.site = i
            out += es[:cap]
        if passes:
            es = self.k_passes(set(passes), pcap)
            cnt = defaultdict(int)
            for e in es:
                e.site = cnt[e.kind]
                cnt[e.kind] += 1
            out += es
        # dedupe by text
        seen = {hashlib.sha1(self.base_text.encode('utf-8', 'replace')).digest()}
        res = []
        for e in out:
            try:
                tx = self.text(e.reps)
            except Exception:  # pylint: disable=broad-except
                continue
            h = hashlib.sha1(tx.encode('utf-8', 'replace')).digest()
            if h in seen:
                continue
            seen.add(h)
            res.append(e)
        return res


# ------------------------------------------------------------------------------------------ run
KINDS = ['unname', 'name', 'dist', 'ltype', 'cmpw', 'ifelse']


def read_addrs(a):
    addrs = [int(x, 16) for x in a.addrs]
    if a.list:
        for line in open(a.list):
            m = re.search(r'0x[0-9a-fA-F]+', line)
            if m:
                addrs.append(int(m.group(0), 16))
    return addrs


def cmd_run(a):
    import regscreen as RS
    import c2replay as C
    import c2replay_il as IL
    import fscore
    import slots
    from concurrent.futures import ProcessPoolExecutor, as_completed
    os.makedirs(RS.WORK, exist_ok=True)
    kinds = a.kinds.split(',') if a.kinds else KINDS
    passes = [p for p in (a.passes or '').split(',') if p]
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
    if os.path.exists(a.out):
        for line in open(a.out, errors='replace'):
            f = line.rstrip('\n').split('\t')
            if len(f) > 3 and f[0] != 'unit':
                done.add((f[1], f[2], f[3]))
    else:
        open(a.out, 'w').write('unit\tfn\tkind\tsite\tcls\tilraw\tilnorm\tregmap\tscore\tdigest\tdesc\n')
    if a.dry:
        for unit, fns in byunit.items():
            for f in fns:
                try:
                    F = Fn(gen, os.path.join(ROOT, 'src', unit), f)
                except Exception as e:  # pylint: disable=broad-except
                    print('0x%x %s PARSE %r' % (f, unit, e))
                    continue
                es = F.edits(kinds, a.cap, passes, a.pcap, a.unsafe)
                cnt = defaultdict(int)
                for e in es:
                    cnt[e.kind] += 1
                print('0x%x %s %d edits: %s' % (f, unit, len(es), ' '.join('%s=%d' % kv for kv in sorted(cnt.items()))))
                if a.verbose:
                    for e in es:
                        print('   %s %d %s' % (e.kind, e.site, e.desc))
        return 0
    outf = open(a.out, 'a')
    t00 = time.time()
    with slots.hold(cpu=a.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        with ProcessPoolExecutor(a.jobs, initializer=RS._winit, initargs=('orig',)) as ex:
            for unit, fns in byunit.items():
                path = os.path.join(ROOT, 'src', unit)
                bd = C.capture(unit, out=os.path.join(RS.WORK, 'base-%d-%s' % (os.getpid(), unit)), quiet=True)
                meta = json.load(open(os.path.join(bd, 'meta.json')))
                mangled = {}
                for f in RS.unit_fns(unit):
                    try:
                        mangled[f] = IL.decorated(meta, f)
                    except Exception:  # pylint: disable=broad-except
                        pass
                shutil.rmtree(bd, ignore_errors=True)
                text0 = open(path, errors='replace', newline='').read()
                for f in fns:
                    if f not in mangled:
                        sys.stderr.write('0x%x: no mangled name\n' % f)
                        continue
                    try:
                        F = Fn(gen, path, f)
                    except Exception as e:  # pylint: disable=broad-except
                        outf.write('%s\t0x%x\tPARSE\t0\tNA\t\t\t\t\t\t%r\n' % (unit, f, e))
                        continue
                    one = {f: mangled[f]}
                    b0 = ex.submit(RS._measure, unit, F.base_text, 'eb_%x' % f, one, f, None, None).result()
                    if b0['cf'] or f not in b0['fns']:
                        sys.stderr.write('0x%x: base failed %s\n' % (f, b0.get('log', '')[-300:]))
                        outf.write('%s\t0x%x\tBASEFAIL\t0\tNA\t\t\t\t\t\t\n' % (unit, f))
                        continue
                    basefb = b0['fns'][f]
                    based = {f: RS.digest(basefb)}
                    baseil = b0['il'].get(f)
                    bscore = b0['score']
                    if ('0x%x' % f, 'BASE', '0') not in done:
                        outf.write('%s\t0x%x\tBASE\t0\tI\t1\t1\t\t%s\t%s\t\n' % (unit, f, '' if bscore is None else '%.2f' % bscore,
                                                                               based[f]))
                    es = F.edits(kinds, a.cap, passes, a.pcap, a.unsafe)
                    results = {}        # (kind, site) -> (edit, cls, score, digest, ilnorm)

                    def submit(tag, text, keepit=True):
                        return ex.submit(RS._measure, unit, text, tag, one, f, based, a.keep if keepit else None)

                    def record(e, kind, site, desc, r):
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
                        outf.write('%s\t0x%x\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' % (
                            unit, f, kind, site, c, ilraw, ilnorm, rm, '' if sc is None else '%.2f' % sc, dg, desc))
                        return c, sc, dg

                    futs = {}
                    for e in es:
                        if ('0x%x' % f, e.kind, str(e.site)) in done:
                            continue
                        tag = 'e_%x_%s_%d' % (f, e.kind.replace(':', '-'), e.site)
                        futs[submit(tag, F.text(e.reps))] = e
                    for fu in as_completed(futs):
                        e = futs[fu]
                        try:
                            r = fu.result()
                        except Exception as x:  # pylint: disable=broad-except
                            r = {'cf': True, 'log': repr(x)}
                        got = record(e, e.kind, e.site, e.desc, r)
                        if got:
                            results[(e.kind, e.site)] = (e,) + got
                    outf.flush()
                    best1 = max([v[2] for v in results.values() if v[2] is not None] or [-1])
                    npair = 0
                    best2 = -1
                    if a.pairs and results and best1 < 99.995:
                        # candidates: one per distinct result; gain first, register-only change next, other changes last
                        bydg = {}
                        for (kind, site), (e, c, sc, dg) in results.items():
                            if c == 'I' or sc is None:
                                continue
                            rank = (0 if sc > (bscore or 0) + 0.005 else (1 if c in ('R', 'S') else 2), -sc, len(e.reps))
                            if dg not in bydg or rank < bydg[dg][0]:
                                bydg[dg] = (rank, e)
                        cands = [e for _, e in sorted(bydg.values(), key=lambda v: v[0])][:a.pairs]
                        futs = {}
                        for i in range(len(cands)):
                            for j in range(i + 1, len(cands)):
                                x, y = cands[i], cands[j]
                                if not compatible(x, y):
                                    continue
                                site = '%s.%d+%s.%d' % (x.kind, x.site, y.kind, y.site)
                                if ('0x%x' % f, 'PAIR', site) in done:
                                    continue
                                try:
                                    tx = F.text(x.reps + y.reps)
                                except Exception:  # pylint: disable=broad-except
                                    continue
                                tag = 'p_%x_%d_%d' % (f, i, j)
                                futs[submit(tag, tx)] = (site, '[%s] + [%s]' % (x.desc, y.desc))
                        for fu in as_completed(futs):
                            site, desc = futs[fu]
                            try:
                                r = fu.result()
                            except Exception as x:  # pylint: disable=broad-except
                                r = {'cf': True, 'log': repr(x)}
                            got = record(None, 'PAIR', site, desc, r)
                            npair += 1
                            if got and got[1] is not None:
                                best2 = max(best2, got[1])
                        outf.flush()
                    print('0x%x %s base %s | %d singles best %.2f | %d pairs best %.2f | %.0f s' % (
                        f, unit, '-' if bscore is None else '%.2f' % bscore, len(results), best1, npair, best2,
                        time.time() - t00), flush=True)
    outf.close()
    return 0


def cmd_best(a):
    rows = defaultdict(list)
    base = {}
    for fn in a.files:
        for line in open(fn, errors='replace'):
            f = line.rstrip('\n').split('\t')
            if len(f) < 11 or f[0] == 'unit':
                continue
            if f[2] == 'BASE':
                base[f[1]] = (f[0], float(f[8]) if f[8] else None)
                continue
            if f[4] in ('CF', 'NA') or not f[8]:
                continue
            rows[f[1]].append((float(f[8]), f[2], f[3], f[4], f[7], f[10]))
    for fn in sorted(base):
        unit, b = base[fn]
        rs = sorted(rows.get(fn, []), reverse=True)
        n = len(rs)
        chg = sum(1 for r in rs if r[3] != 'I')
        top = [r for r in rs if b is not None and r[0] >= b + a.min][:a.top]
        print('%s %s base %s: %d scored, %d changed the code, %d at +%.1f or more' % (
            fn, unit, b, n, chg, sum(1 for r in rs if b is not None and r[0] >= b + a.min), a.min))
        for r in top:
            print('    %.2f %s %s %s | %s | %s' % (r[0], r[1], r[2], r[3], r[4][:40], r[5][:150]))
    return 0


def cmd_show(a):
    import regscreen as RS
    import fscore
    ad = int(a.addr, 16)
    u = fscore.find_unit(ad, os.path.join(ROOT, 'src'))
    gen = RS.Gen()
    F = Fn(gen, os.path.join(ROOT, 'src', os.path.basename(u[0])), ad)
    es = F.edits(KINDS, 100000, [a.kind[5:]] if a.kind.startswith('pass:') else (), a.pcap)
    idx = {(e.kind, e.site): e for e in es}
    reps = []
    for spec in [a.kind + '.' + a.site] if a.kind != 'PAIR' else a.site.split('+'):
        k, _, s = spec.rpartition('.')
        e = idx.get((k, int(s)))
        if e is None:
            sys.exit('no edit %s' % spec)
        print('// %s %d: %s' % (e.kind, e.site, e.desc))
        reps += e.reps
    S = F.S
    body = apply(F.body, reps)
    text = S.render(body)
    if a.out:
        open(a.out, 'w', newline='').write(F.sh.text_of(body))
        print('// whole unit written to %s' % a.out)
    print(text)
    return 0


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest='cmd')
    r = sub.add_parser('run')
    r.add_argument('addrs', nargs='*')
    r.add_argument('--list')
    r.add_argument('--out', default='regscreen_edits.tsv')
    r.add_argument('--jobs', type=int, default=6)
    r.add_argument('--kinds')
    r.add_argument('--cap', type=int, default=150)
    r.add_argument('--pairs', type=int, default=0)
    r.add_argument('--passes', default='')
    r.add_argument('--pcap', type=int, default=20)
    r.add_argument('--keep')
    r.add_argument('--dry', action='store_true')
    r.add_argument('--unsafe', action='store_true')
    r.add_argument('-v', dest='verbose', action='store_true')
    b = sub.add_parser('best')
    b.add_argument('files', nargs='+')
    b.add_argument('--min', type=float, default=0.3)
    b.add_argument('--top', type=int, default=6)
    s = sub.add_parser('show')
    s.add_argument('addr')
    s.add_argument('kind')
    s.add_argument('site')
    s.add_argument('--pcap', type=int, default=20)
    s.add_argument('--out')
    a = ap.parse_args()
    if a.cmd == 'run':
        if a.passes == 'default':
            a.passes = DEF_PASSES
        return cmd_run(a)
    if a.cmd == 'best':
        return cmd_best(a)
    if a.cmd == 'show':
        return cmd_show(a)
    ap.print_help()
    return 2


if __name__ == '__main__':
    sys.exit(main())
