#!/usr/bin/env python
"""regscreen.py - sensitivity screen: which source freedoms reach register choice with instructions unchanged (cx20).

  python tools/regscreen.py run UNIT.cpp [...] --out F.tsv [--jobs N] [--cap K] [--fns 0xA,0xB] [--below]
                                               [--passes a,b] [--ref self|orig] [--keep DIR] [--limit N]
  python tools/regscreen.py table F.tsv [...] [--md]
  python tools/regscreen.py hits F.tsv [--cls R] [--pass NAME]
  python tools/regscreen.py census UNIT.cpp [...] [--cap K]         (no compile: mutants per class)

run: for every annotated function of the unit that is at 100% in build/reccmp.json (`--below`: the ones below 100;
`--fns`: exactly these), every mutation class is applied ONE AT A TIME at up to --cap distinct sites (the permuter's
passes, tools/permuter/passes*.py + passes_lm.py, each run with seeds until no new text appears or the cap is reached,
plus the regex classes X_* below). Each mutant is ONE cl compile through tools/c2replay.py capture (object + the
front end's intermediate files), in a process pool inside the machine-wide CPU budget (tools/slots.py, class build).
Reference (--ref self, default) = the tool's own unmutated capture of the unit; `--ref orig` scores the mutated
function against the original with the build's scorer (fscore's) and adds the score column.

Result per mutant (one TSV row): unit fn pass site cls ilraw ilnorm regmap others score text-hash
  cls   I  identical bytes + relocations of the mutated function
        R  REGISTER-ONLY: same instruction stream in order (mnemonic, operand shapes, immediates, displacements,
           relocation targets, jump targets as instruction indices) with registers replaced by their size class
        S  as R after also abstracting [esp+N] displacements (register + stack slot)
        O  the same MULTISET of register-abstracted instructions in another order (scheduling / block order)
        X  instructions changed
        CF compile failed (not counted in rates)
  ilraw / ilnorm   1 = the bytes c2 reads for the function are identical / identical without line numbers, debug
        type indices and key values (tools/c2replay_il.py il_hash); ilnorm 1 with cls != I = unit context (rule G10)
  regmap   for R / S: the register renames base>mutant, and a first-cut mechanism: scratch (only eax ecx edx: local
        round-robin pass), callee (only esi edi ebx ebp: global pop / pick order or role swap), mixed
  others   other functions of the unit whose bytes moved, as addr:cls
Extra classes: X_null_comment (control: a comment in the body), X_null_lines (control: 3 blank lines before the
function), X_register (`register` on one local), X_pragma_* (optimize / inline_depth pragmas around the function).
Nothing is written to src/. Scratch: build/scratch-regscreen/.
"""
import argparse
import hashlib
import json
import os
import builddir
import random
import re
import shutil
import sys
import time
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
WORK = os.environ.get('REGSCREEN_WORK') or os.path.join(ROOT, 'build', 'scratch-regscreen')

REG32 = 'eax ecx edx ebx esi edi ebp'.split()
REG16 = 'ax cx dx bx si di bp'.split()
REG8 = 'al cl dl bl ah ch dh bh'.split()
RCLS = {}
for _r in REG32:
    RCLS[_r] = 'R32'
for _r in REG16:
    RCLS[_r] = 'R16'
for _r in REG8:
    RCLS[_r] = 'R8'
RRE = re.compile(r'\b(' + '|'.join(REG32 + REG16 + REG8) + r')\b')
WIDE = {'ax': 'eax', 'cx': 'ecx', 'dx': 'edx', 'bx': 'ebx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp', 'al': 'eax', 'ah': 'eax',
        'cl': 'ecx', 'ch': 'ecx', 'dl': 'edx', 'dh': 'edx', 'bl': 'ebx', 'bh': 'ebx'}
SCRATCH = {'eax', 'ecx', 'edx'}


# ------------------------------------------------------------------------------------------ classification
def _dis(code):
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    out = []
    for i in md.disasm(code, 0):
        out.append((i.address, i.size, i.mnemonic, i.op_str))
    end = (out[-1][0] + out[-1][1]) if out else 0
    return out, code[end:]


def _norm(ins, relocs):
    """-> (strict list, slot-abstracted list, register token lists)"""
    idx = {a: k for k, (a, _, _, _) in enumerate(ins)}
    rel = sorted(relocs)
    strict, slot, regs = [], [], []
    for a, sz, mn, ops in ins:
        rs = RRE.findall(ops)
        o = RRE.sub(lambda m: RCLS[m.group(1)], ops)
        if (mn.startswith('j') or mn in ('call', 'loop')) and re.match(r'^0x[0-9a-f]+$|^\d+$', ops):
            t = int(ops, 0)
            o = ('@%d' % idx[t]) if t in idx else 'X'
        r = [n for off, _, n in rel if a <= off < a + sz]
        s = '%s %s %s' % (mn, o, '|'.join(r))
        strict.append(s)
        slot.append(re.sub(r'\[esp( [-+] (0x[0-9a-f]+|\d+))?\]', '[esp S]', s))
        regs.append(rs)
    return strict, slot, regs


def classify(base, mut):
    """base / mut = (bytes, [(off, type, name)]) -> (cls, regmap text)"""
    if base == mut:
        return 'I', ''
    bi, btail = _dis(base[0])
    mi, mtail = _dis(mut[0])
    bs, bsl, br = _norm(bi, base[1])
    ms, msl, mr = _norm(mi, mut[1])
    if bs == ms and btail == mtail:
        cls = 'R'
    elif bsl == msl and btail == mtail:
        cls = 'S'
    elif Counter(bsl) == Counter(msl):
        # same multiset of abstracted instructions: is it a pure reordering, or do registers differ as well?
        cb = Counter('%s %s' % (m, o) for _, _, m, o in bi if not m.startswith('j'))
        cm = Counter('%s %s' % (m, o) for _, _, m, o in mi if not m.startswith('j'))
        return 'O', ('order-only' if cb == cm else 'order+reg')
    else:
        return 'X', ''
    # which instructions differ: only compare / test with the two operands exchanged = not an allocator decision
    dif = [(bi[k], mi[k]) for k in range(min(len(bi), len(mi))) if bi[k][2:] != mi[k][2:]]
    if dif and all(b[2] in ('cmp', 'test') and [s.strip() for s in b[3].split(',')][::-1] == [s.strip() for s in m[3].split(',')]
                   for b, m in dif):
        return cls, 'cmpswap:%d instr' % len(dif)
    pairs = Counter()
    for x, y in zip(br, mr):
        for p, q in zip(x, y):
            p, q = WIDE.get(p, p), WIDE.get(q, q)
            if p != q:
                pairs[(p, q)] += 1
    used = set()
    for p, q in pairs:
        used.add(p)
        used.add(q)
    if not used:
        mech = 'none'       # same registers, other encoding or slot only
    elif used <= SCRATCH:
        mech = 'scratch'
    elif not (used & SCRATCH):
        mech = 'callee'
    else:
        mech = 'mixed'
    return cls, mech + ':' + ','.join('%s>%s' % k for k, _ in pairs.most_common(6)) + ' (%d instr)' % len(dif)


def _relname(n):
    return re.sub(r'^(\$[A-Za-z]+)\d+$', r'\1', n or '')


def fn_bytes(obj, mangled):
    f = obj.function(mangled)
    if f is None:
        return None
    body, relocs, _ = f
    return bytes(body), [(off, t, _relname(getattr(sym, 'name', str(sym)))) for off, t, sym in relocs]


# ------------------------------------------------------------------------------------------ worker
_W = {}


def _winit(ref):
    import c2replay as C
    import c2replay_il as IL
    from permuter import coff
    prj = C.project()
    env = C.cl_env()
    C.project = lambda: prj
    C.cl_env = lambda: dict(env)
    _W.update(C=C, IL=IL, coff=coff, ref=ref, sc=None)


def _measure(unit, text, tag, mangled, target, base, keep):
    """one mutant -> dict(cf=bool, fns={addr: (bytes, relocs)} only where != base digest, il={addr: (raw, norm)},
    score=float|None). base = {addr: digest} or None (then every function is returned)."""
    C, IL, coff = _W['C'], _W['IL'], _W['coff']
    d = os.path.join(WORK, 'w%d' % os.getpid(), tag)
    os.makedirs(os.path.dirname(d), exist_ok=True)
    srcf = d + '.cpp'
    open(srcf, 'w', newline='').write(text)
    res = {'cf': False, 'fns': {}, 'il': {}, 'score': None}
    t0 = time.time()
    try:
        try:
            C.capture(unit, src=srcf, out=d, quiet=True)
        except SystemExit as e:
            res['cf'] = True
            res['log'] = str(e)[-600:]
            return res
        except Exception as e:  # pylint: disable=broad-except
            res['cf'] = True
            res['log'] = repr(e)[-600:]
            return res
        obj = coff.Obj(os.path.join(d, 'ref.obj'))
        moved = []
        for a, mg in mangled.items():
            fb = fn_bytes(obj, mg)
            if fb is None:
                continue
            dg = digest(fb)
            if base is None or base.get(a) != dg:
                res['fns'][a] = fb
                moved.append(a)
        want = set(moved) | ({target} if target else set())
        if base is None:
            want = set(mangled)
        try:
            u = IL.Unit(d)
            for k, v in list(u.names.items()):      # the unit's own path is a named symbol: keep the file name only
                if v and (chr(92) in v or '/' in v):
                    u.names[k] = os.path.basename(v.replace(chr(92), '/'))
            byname = {f.f['name']: f for f in u.funcs}
            for a in want:
                f = byname.get(mangled[a])
                if f is not None:
                    res['il'][a] = IL.il_hash(u, f)
        except Exception as e:  # pylint: disable=broad-except
            res['ilerr'] = repr(e)[:200]
        if _W['ref'] == 'orig' and target:
            if _W['sc'] is None:
                _W['sc'] = C.Score()
            try:
                res['score'] = _W['sc'].score(target, unit, os.path.join(d, 'ref.obj'))
            except Exception as e:  # pylint: disable=broad-except
                res['scerr'] = repr(e)[:200]
        res['dt'] = time.time() - t0
        if keep and (target in res['fns'] or base is None):
            os.makedirs(keep, exist_ok=True)
            shutil.copyfile(srcf, os.path.join(keep, tag + '.cpp'))
        return res
    finally:
        shutil.rmtree(d, ignore_errors=True)
        try:
            os.remove(srcf)
        except OSError:
            pass


def digest(fb):
    h = hashlib.sha1(fb[0])
    h.update(repr(fb[1]).encode())
    return h.hexdigest()[:16]


# ------------------------------------------------------------------------------------------ mutants
class Gen:
    def __init__(self):
        from permuter import project as PJ, typeinfo as TI, source as S, passes as P, passes_lm, valuecheck as VC
        self.S, self.P, self.VC = S, P, VC
        self.prj = PJ.Project(ROOT, builddir.default())
        self.ti = TI.TypeInfo([self.prj.src])
        self.gtypes = passes_lm.global_types([self.prj.src])
        self.hcache = {}
        self.passes = list(P.PASSES) + list(passes_lm.LM_PASSES)

    def shell(self, path, addr):
        import lastmile
        loc = self.S.find_function(path, addr)
        return lastmile.make_shell(self, addr, loc)

    def one(self, sh, p, seed):
        P = self.P
        fp = bool(p.fp)
        ctx = P.Ctx(sh.body0, self.ti, random.Random(seed), sh.params, fp, True)
        ctx.ret_type, ctx.param_types, ctx.gtypes = sh.ret_type, sh.param_types, self.gtypes
        out = p.fn(ctx)
        if out is None:
            return None
        if p.preserving and not self.VC.guard(p.name, sh.body0, out):
            return None
        return out

    def extra(self, sh):
        """regex / token classes that the permuter does not have: [(class, text)]"""
        S = self.S
        out = []
        b = sh.body0
        base = sh.text_of(b)

        def with_body(nb):
            return sh.text_of(nb)
        out.append(('X_null_comment', with_body(b[:1] + [S.Tok('p', '/* regscreen */', ' ')] + b[1:])))
        # text-level edits around the function: find the signature start
        pre = S.render(sh.prefix)
        k = pre.rfind('// FUNCTION:')
        if k < 0:
            k = pre.rfind('\n', 0, len(pre) - 1) + 1
        head = base[:len(S.render(sh.prefix + b))]
        tail = base[len(head):]

        def wrap(before, after=''):
            return base[:k] + before + base[k:len(head)] + ('\n' + after if after else '') + tail
        out.append(('X_null_lines', wrap('\n\n\n')))
        for nm, bf, af in (
                ('X_pragma_inline_depth0', '#pragma inline_depth(0)\n', '#pragma inline_depth()'),
                ('X_pragma_inline_depth255', '#pragma inline_depth(255)\n', '#pragma inline_depth()'),
                ('X_pragma_inline_recursion', '#pragma inline_recursion(on)\n', '#pragma inline_recursion(off)'),
                ('X_pragma_optimize_restate', '#pragma optimize("", on)\n', ''),
                ('X_pragma_optimize_a_off', '#pragma optimize("a", off)\n', '#pragma optimize("", on)'),
                ('X_pragma_optimize_w_off', '#pragma optimize("w", off)\n', '#pragma optimize("", on)'),
                ('X_pragma_optimize_p_on', '#pragma optimize("p", on)\n', '#pragma optimize("", on)'),
                ('X_pragma_optimize_y_restate', '#pragma optimize("y", on)\n', '#pragma optimize("", on)'),
                ('X_pragma_optimize_t_restate', '#pragma optimize("t", on)\n', '#pragma optimize("", on)'),
                ('X_pragma_intrinsic_off', '#pragma function(memcpy, memset, strlen, strcpy, strcmp, strcat)\n',
                 '#pragma intrinsic(memcpy, memset, strlen, strcpy, strcmp, strcat)')):
            out.append((nm, wrap(bf, af)))
        # `register` on one scalar local declaration at a time
        try:
            ctx = self.P.Ctx(b, self.ti, random.Random(0), sh.params, False, True)
            for st, _par in ctx.decls:
                t0 = b[st.type_lo]
                if t0.text in ('static', 'register', 'const'):
                    continue
                nb = b[:st.type_lo] + [S.Tok('id', 'register', t0.ws), S.clone(t0, ' ')] + b[st.type_lo + 1:]
                out.append(('X_register', with_body(nb)))
        except Exception:  # pylint: disable=broad-except
            pass
        return out

    def mutants(self, path, addr, cap, only=None):
        """-> [(class, site index, text)] deduped by text; None when the function does not parse"""
        try:
            sh = self.shell(path, addr)
            self.P.Ctx(sh.body0, self.ti, random.Random(0), sh.params)
            base = sh.text_of(sh.body0)
        except Exception:  # pylint: disable=broad-except
            return None
        seen = {hashlib.sha1(base.encode('utf-8', 'replace')).digest()}
        out = []
        for p in self.passes:
            if only and p.name not in only:
                continue
            n = miss = 0
            for seed in range(cap * 6):
                try:
                    nb = self.one(sh, p, seed)
                except Exception:  # pylint: disable=broad-except
                    nb = None
                if nb is None:
                    miss += 1
                    if miss >= 3 and n == 0:
                        break
                    continue
                try:
                    t = sh.text_of(nb)
                except Exception:  # pylint: disable=broad-except
                    continue
                h = hashlib.sha1(t.encode('utf-8', 'replace')).digest()
                if h in seen:
                    miss += 1
                    if miss >= cap * 2:
                        break
                    continue
                seen.add(h)
                out.append((p.name, n, t))
                n += 1
                if n >= cap:
                    break
        if not only or any(o.startswith('X_') for o in only):
            cnt = Counter()
            for nm, t in self.extra(sh):
                if only and nm not in only:
                    continue
                h = hashlib.sha1(t.encode('utf-8', 'replace')).digest()
                if h in seen or cnt[nm] >= cap:
                    continue
                seen.add(h)
                out.append((nm, cnt[nm], t))
                cnt[nm] += 1
        return out


def pass_flags():
    from permuter import passes as P, passes_lm
    return {p.name: ('' if p.preserving else 'U') + ('F' if p.fp else '') for p in list(P.PASSES) + list(passes_lm.LM_PASSES)}


def scores100():
    j = json.load(open(os.path.join(builddir.default(), 'reccmp.json')))
    rows = j['data'] if isinstance(j, dict) and 'data' in j else j
    out = {}
    for r in rows:
        try:
            out[int(r['address'], 16)] = float(r.get('matching', 0))
        except (KeyError, ValueError, TypeError):
            pass
    return out


ANN = re.compile(r'//\s*FUNCTION:\s*LEGORACERS2\s+0x([0-9a-fA-F]+)')


def unit_fns(unit):
    t = open(os.path.join(ROOT, 'src', unit), errors='replace').read()
    return [int(m.group(1), 16) for m in ANN.finditer(t)]


# ------------------------------------------------------------------------------------------ run
def cmd_run(a):
    import c2replay as C
    import c2replay_il as IL
    from concurrent.futures import ProcessPoolExecutor, as_completed
    import slots
    os.makedirs(WORK, exist_ok=True)
    gen = Gen()
    sc100 = scores100()
    want = set(int(x, 16) for x in a.fns.split(',')) if a.fns else None
    only = set(a.passes.split(',')) if a.passes else None
    done = set()
    if os.path.exists(a.out):
        for line in open(a.out, errors='replace'):
            f = line.rstrip('\n').split('\t')
            if len(f) > 3 and f[0] != 'unit':
                done.add((f[0], f[1], f[2], f[3]))
    else:
        open(a.out, 'w').write('unit\tfn\tpass\tsite\tcls\tilraw\tilnorm\tregmap\tothers\tscore\thash\n')
    outf = open(a.out, 'a')
    t00 = time.time()
    total = 0
    with slots.hold(cpu=a.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        with ProcessPoolExecutor(a.jobs, initializer=_winit, initargs=(a.ref,)) as ex:
            for unit in a.units:
                unit = os.path.basename(unit)
                path = os.path.join(ROOT, 'src', unit)
                fns = unit_fns(unit)
                # base capture in the parent: mangled names
                bd = C.capture(unit, out=os.path.join(WORK, 'base-%d-%s' % (os.getpid(), unit)), quiet=True)
                meta = json.load(open(os.path.join(bd, 'meta.json')))
                mangled = {}
                for f in fns:
                    try:
                        mangled[f] = IL.decorated(meta, f)
                    except Exception:  # pylint: disable=broad-except
                        pass
                shutil.rmtree(bd, ignore_errors=True)
                text0 = open(path, errors='replace', newline='').read()
                b0 = ex.submit(_measure, unit, text0, 'base0_' + unit, mangled, None, None, None).result()
                b1 = ex.submit(_measure, unit, text0, 'base1_' + unit, mangled, None, None, None).result()
                if b0['cf']:
                    sys.stderr.write('%s: base capture failed: %s\n' % (unit, b0.get('log')))
                    continue
                basefn = b0['fns']
                based = {k: digest(v) for k, v in basefn.items()}
                if {k: digest(v) for k, v in b1['fns'].items()} != based or b0['il'] != b1['il']:
                    sys.stderr.write('%s: WARNING two unmutated captures differ\n' % unit)
                baseil = b0['il']
                sel = []
                for f in fns:
                    if f not in mangled or f not in basefn:
                        continue
                    if want is not None:
                        if f not in want:
                            continue
                    elif a.below != (sc100.get(f, 0) < 1.0):
                        continue
                    sel.append(f)
                if a.ref == 'orig':
                    # base scores
                    pass
                futs = {}
                dts = []
                nmut = 0
                tg = time.time()
                for f in sel:
                    ms = gen.mutants(path, f, a.cap, only)
                    if ms is None:
                        outf.write('%s\t0x%x\tPARSE\t0\tNA\t\t\t\t\t\t\n' % (unit, f))
                        continue
                    for cls, site, text in ms:
                        if (unit, '0x%x' % f, cls, str(site)) in done:
                            continue
                        if a.limit and nmut >= a.limit:
                            break
                        tag = '%s_%x_%s_%d' % (unit.replace('.', '_'), f, cls, site)
                        h = hashlib.sha1(text.encode('utf-8', 'replace')).hexdigest()[:12]
                        fu = ex.submit(_measure, unit, text, tag, mangled, f, based, a.keep)
                        futs[fu] = (f, cls, site, h)
                        nmut += 1
                sys.stderr.write('%s: %d functions, %d mutants generated in %.0f s\n' % (unit, len(sel), nmut, time.time() - tg))
                if a.ref == 'orig' and sel:
                    for f in sel:
                        r = ex.submit(_measure, unit, text0, 'bs_%x' % f, mangled, f, based, None).result()
                        outf.write('%s\t0x%x\tBASE\t0\tI\t1\t1\t\t\t%s\t\n' % (unit, f, '' if r['score'] is None else '%.2f' % r['score']))
                for fu in as_completed(futs):
                    f, cls, site, h = futs[fu]
                    try:
                        r = fu.result()
                    except Exception as e:  # pylint: disable=broad-except
                        r = {'cf': True, 'log': repr(e)}
                    total += 1
                    dts.append(r.get('dt', 0))
                    if r['cf']:
                        outf.write('%s\t0x%x\t%s\t%d\tCF\t\t\t\t\t\t%s\n' % (unit, f, cls, site, h))
                        continue
                    if f in r['fns']:
                        c, rm = classify(basefn[f], r['fns'][f])
                    else:
                        c, rm = 'I', ''
                    il = r['il'].get(f)
                    bi = baseil.get(f)
                    ilraw = '' if not il or not bi else str(int(il[0] == bi[0]))
                    ilnorm = '' if not il or not bi else str(int(il[1] == bi[1]))
                    oth = []
                    for g, fb in r['fns'].items():
                        if g == f:
                            continue
                        oc, _ = classify(basefn[g], fb) if g in basefn else ('?', '')
                        gi, gb = r['il'].get(g), baseil.get(g)
                        oth.append('0x%x:%s%s' % (g, oc, '' if not gi or not gb else ('n' if gi[1] == gb[1] else 'N')))
                    outf.write('%s\t0x%x\t%s\t%d\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' % (
                        unit, f, cls, site, c, ilraw, ilnorm, rm, ' '.join(oth),
                        '' if r.get('score') is None else '%.2f' % r['score'], h))
                    if total % 200 == 0:
                        outf.flush()
                outf.flush()
                sys.stderr.write('%s: done, %d mutants so far, %.0f s (%.1f/s)\n' % (
                    unit, total, time.time() - t00, total / max(1e-9, time.time() - t00)))
    outf.close()
    return 0


# ------------------------------------------------------------------------------------------ table
def read_rows(files):
    rows = []
    for fn in files:
        for line in open(fn, errors='replace'):
            f = line.rstrip('\n').split('\t')
            if len(f) < 11 or f[0] == 'unit' or f[2] in ('PARSE', 'BASE'):
                continue
            rows.append(dict(unit=f[0], fn=f[1], cls_=f[2], site=f[3], cls=f[4], ilraw=f[5], ilnorm=f[6], regmap=f[7],
                             others=f[8], score=f[9], hash=f[10]))
    return rows


def cmd_table(a):
    rows = read_rows(a.files)
    flags = pass_flags()
    by = defaultdict(list)
    for r in rows:
        by[r['cls_']].append(r)
    tot = Counter()
    out = []
    for name, rs in by.items():
        ok = [r for r in rs if r['cls'] != 'CF']
        n = len(ok)
        c = Counter(r['cls'] for r in ok)
        ilsame = sum(1 for r in ok if r['ilnorm'] == '1')
        ctx = sum(1 for r in ok if r['ilnorm'] == '1' and r['cls'] != 'I')
        mech = Counter(r['regmap'].split(':')[0] for r in ok if r['cls'] in ('R', 'S'))
        oth = sum(1 for r in ok if r['others'])
        fnsR = len(set(r['fn'] for r in ok if r['cls'] == 'R'))
        out.append((name, flags.get(name, ''), n, len(rs) - n, c, ilsame, ctx, mech, oth, fnsR, len(set(r['fn'] for r in ok))))
        for k, v in c.items():
            tot[k] += v
        tot['n'] += n
    out.sort(key=lambda x: (-(x[4]['R'] / x[2] if x[2] else 0), -x[2]))

    def pc(x, n):
        return '%5.1f' % (100.0 * x / n) if n else '    -'
    hdr = ['class', 'flag', 'mutants', 'fns', 'cfail', '%ident', '%REG', '%slot', '%order', '%instr', '%IL-same', 'ctx(G10)',
           'REG fns', 'mech scratch/callee/mixed/none', 'other-fn moved']
    lines = []
    for name, fl, n, cf, c, ilsame, ctx, mech, oth, fnsR, nf in out:
        lines.append([name, fl, str(n), str(nf), str(cf), pc(c['I'], n), pc(c['R'], n), pc(c['S'], n), pc(c['O'], n), pc(c['X'], n),
                      pc(ilsame, n), str(ctx), str(fnsR), '%d/%d/%d/%d' % (mech['scratch'], mech['callee'], mech['mixed'], mech['none']),
                      str(oth)])
    n = tot['n']
    lines.append(['ALL', '', str(n), str(len(set(r['fn'] for r in rows))), str(len(rows) - n), pc(tot['I'], n), pc(tot['R'], n),
                  pc(tot['S'], n), pc(tot['O'], n), pc(tot['X'], n), '', '', '', '', ''])
    if a.md:
        print('| ' + ' | '.join(hdr) + ' |')
        print('|' + '---|' * len(hdr))
        for l in lines:
            print('| ' + ' | '.join(x.strip() for x in l) + ' |')
    else:
        w = [max(len(hdr[i]), max(len(l[i]) for l in lines)) for i in range(len(hdr))]
        print('  '.join(h.ljust(w[i]) for i, h in enumerate(hdr)))
        for l in lines:
            print('  '.join(x.ljust(w[i]) for i, x in enumerate(l)))
    if n:
        print('\nregister-only per 1000 mutants: %.1f (R %d of %d); with slot: %.1f; unchanged-instruction-order O: %.1f' % (
            1000.0 * tot['R'] / n, tot['R'], n, 1000.0 * (tot['R'] + tot['S']) / n, 1000.0 * tot['O'] / n))
        ne = [r for r in rows if r['cls'] not in ('CF', 'I')]
        print('of %d non-identical mutants: R %.1f%%  S %.1f%%  O %.1f%%  X %.1f%%' % (
            len(ne), *(100.0 * sum(1 for r in ne if r['cls'] == k) / max(1, len(ne)) for k in 'RSOX')))
    return 0


def cmd_reclass(a):
    """recompile the kept sources of the rows of one class and classify them again (after a classifier change)"""
    import c2replay as C
    import c2replay_il as IL
    from concurrent.futures import ProcessPoolExecutor
    import slots
    rows = [r for r in read_rows([a.file]) if r['cls'] in a.cls.split(',')]
    byunit = defaultdict(list)
    for r in rows:
        byunit[r['unit']].append(r)
    os.makedirs(WORK, exist_ok=True)
    with slots.hold(cpu=a.jobs, cls=os.environ.get('LR2_CPU_CLASS', 'build')):
        with ProcessPoolExecutor(a.jobs, initializer=_winit, initargs=('self',)) as ex:
            for unit, rs in byunit.items():
                bd = C.capture(unit, out=os.path.join(WORK, 'base-%d-%s' % (os.getpid(), unit)), quiet=True)
                meta = json.load(open(os.path.join(bd, 'meta.json')))
                want = sorted(set(int(r['fn'], 16) for r in rs))
                mangled = {f: IL.decorated(meta, f) for f in want}
                shutil.rmtree(bd, ignore_errors=True)
                text0 = open(os.path.join(ROOT, 'src', unit), errors='replace', newline='').read()
                b0 = ex.submit(_measure, unit, text0, 'rbase_' + unit, mangled, None, None, None).result()
                futs = []
                for r in rs:
                    f = int(r['fn'], 16)
                    tag = '%s_%x_%s_%s' % (unit.replace('.', '_'), f, r['cls_'], r['site'])
                    p = os.path.join(a.keep, tag + '.cpp')
                    if not os.path.exists(p):
                        continue
                    text = open(p, errors='replace', newline='').read()
                    futs.append((r, f, ex.submit(_measure, unit, text, 'r' + tag, {f: mangled[f]}, f, None, None)))
                for r, f, fu in futs:
                    m = fu.result()
                    if m['cf'] or f not in m['fns']:
                        continue
                    c, rm = classify(b0['fns'][f], m['fns'][f])
                    print('\t'.join([r['unit'], r['fn'], r['cls_'], r['site'], c, rm]))
    return 0


def cmd_hits(a):
    rows = read_rows([a.file])
    for r in rows:
        if r['cls'] in a.cls.split(',') and (not a.pass_ or r['cls_'] == a.pass_):
            print('\t'.join(r[k] for k in ('unit', 'fn', 'cls_', 'site', 'cls', 'ilraw', 'ilnorm', 'regmap', 'others', 'score')))
    return 0


def cmd_census(a):
    gen = Gen()
    sc100 = scores100()
    tot = Counter()
    for unit in a.units:
        unit = os.path.basename(unit)
        path = os.path.join(ROOT, 'src', unit)
        nf = np = 0
        for f in unit_fns(unit):
            if sc100.get(f, 0) < 1.0:
                continue
            ms = gen.mutants(path, f, a.cap)
            if ms is None:
                np += 1
                continue
            nf += 1
            for c, _, _ in ms:
                tot[(unit, c)] += 1
                tot[('ALL', c)] += 1
                tot[(unit, '*')] += 1
        print('%s: %d functions parsed, %d not, %d mutants' % (unit, nf, np, tot[(unit, '*')]))
    for (u, c), n in sorted(tot.items(), key=lambda kv: -kv[1]):
        if u == 'ALL':
            print('  %-28s %d' % (c, n))
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd')
    p = sub.add_parser('run')
    p.add_argument('units', nargs='+')
    p.add_argument('--out', required=True)
    p.add_argument('--jobs', type=int, default=8)
    p.add_argument('--cap', type=int, default=6)
    p.add_argument('--fns')
    p.add_argument('--below', action='store_true')
    p.add_argument('--passes')
    p.add_argument('--ref', default='self', choices=('self', 'orig'))
    p.add_argument('--keep')
    p.add_argument('--limit', type=int, default=0)
    p = sub.add_parser('table')
    p.add_argument('files', nargs='+')
    p.add_argument('--md', action='store_true')
    p = sub.add_parser('hits')
    p.add_argument('file')
    p.add_argument('--cls', default='R')
    p.add_argument('--pass', dest='pass_')
    p = sub.add_parser('census')
    p.add_argument('units', nargs='+')
    p.add_argument('--cap', type=int, default=6)
    p = sub.add_parser('reclass')
    p.add_argument('file')
    p.add_argument('--keep', required=True)
    p.add_argument('--cls', default='O')
    p.add_argument('--jobs', type=int, default=8)
    a = ap.parse_args()
    if a.cmd == 'reclass':
        return cmd_reclass(a)
    if a.cmd == 'run':
        return cmd_run(a)
    if a.cmd == 'table':
        return cmd_table(a)
    if a.cmd == 'hits':
        return cmd_hits(a)
    if a.cmd == 'census':
        return cmd_census(a)
    ap.print_help()
    return 1


if __name__ == '__main__':
    sys.exit(main())
