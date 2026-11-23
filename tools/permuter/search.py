"""Search driver: compile pool + scoring + population hill-climb / annealing for one function."""
import difflib
import hashlib
import json
import math
import os
import random
import re
import shutil
import subprocess
import time

from . import coff
from . import helpers as H
from . import guide as G
from . import passes as P
from . import source as S
from . import valuecheck as VC


def lin_names(lineage):
    return lineage[-3:] if lineage else []


def norm_hash(toks):
    return hashlib.sha1(" ".join(t.text for t in toks).encode("latin-1", "replace")).hexdigest()[:16]


class Job:
    __slots__ = ("proc", "slot", "toks", "h", "lineage", "t0", "src", "obj", "log")


class Compiler:
    """Up to `jobs` concurrent cl.exe processes, one private scratch dir per slot."""

    def __init__(self, project, func_src, jobs, work):
        self.project, self.func_src, self.jobs = project, func_src, jobs
        self.work = work
        self.pch = None  # (prefix text, replacement text, .pch path) once setup_pch succeeded
        self.base = os.path.basename(func_src)
        self.slots = []
        for k in range(jobs):
            d = os.path.join(work, "w%02d" % k)
            os.makedirs(d, exist_ok=True)
            self.slots.append(d)
        self.free = list(range(jobs))
        self.running = []
        self.compile_s = 0.0
        self.n = 0

    INC_RE = re.compile(r"\A(?:[ \t]*(?:#include[^\n]*|//[^\n]*)?\r?\n)*")

    def setup_pch(self, text):
        """Precompile the leading #include block of the scratch source (same flags, same include
        paths). Candidates are then compiled with /Yu, ~3x faster than re-parsing the headers.
        Line numbers are preserved (the block is replaced by blank lines). True on success."""
        m = self.INC_RE.match(text)
        block = m.group(0) if m else ""
        lines = block.split("\n")
        last = max([i for i, l in enumerate(lines) if l.lstrip().startswith("#include")], default=-1)
        if last < 0:
            return False
        prefix = "\n".join(lines[:last + 1]) + "\n"
        d = os.path.join(self.work, "pch")
        os.makedirs(d, exist_ok=True)
        with open(os.path.join(d, "pch.h"), "w", newline="") as fh:
            fh.write("\n".join(l.rstrip("\r") for l in lines[:last + 1] if l.lstrip().startswith("#include")) + "\n")
        with open(os.path.join(d, "pchgen.cpp"), "w") as fh:
            fh.write('#include "pch.h"\n')
        pch = os.path.join(d, "pch.pch")
        cmd = self.project.compile_cmd(self.func_src, os.path.join(d, "pchgen.cpp"), os.path.join(d, "pchgen.obj"))
        cmd = cmd[:-3] + ["/Ycpch.h", "/Fp" + pch, "/Fo" + os.path.join(d, "pchgen.obj"), "-c", "pchgen.cpp"]
        r = subprocess.run(cmd, cwd=d, capture_output=True, text=True,
                           creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0) |
                           getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0))
        if r.returncode != 0 or not os.path.exists(pch):
            return False
        self.pch = (prefix, '#include "pch.h"' + "\n" * prefix.count("\n"), pch)
        return True

    def submit(self, text, toks, h, lineage, nopch=False):
        k = self.free.pop()
        d = self.slots[k]
        src = os.path.join(d, self.base)
        obj = os.path.join(d, "cand.obj")
        for p in (obj,):
            if os.path.exists(p):
                os.remove(p)
        cmd = self.project.compile_cmd(self.func_src, src, obj)
        if self.pch and not nopch and text.startswith(self.pch[0]):
            text = self.pch[1] + text[len(self.pch[0]):]
            cmd = cmd[:-2] + ["/Yupch.h", "/Fp" + self.pch[2], "-c", src]
        with open(src, "w", encoding="latin-1", newline="") as fh:
            fh.write(text)
        log = open(os.path.join(d, "cl.log"), "w")
        j = Job()
        j.proc = subprocess.Popen(cmd, cwd=d, stdout=log, stderr=subprocess.STDOUT,
                                  creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0) |
                                  getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0))
        j.slot, j.toks, j.h, j.lineage, j.t0, j.src, j.obj, j.log = k, toks, h, lineage, time.time(), src, obj, log
        self.running.append(j)
        return j

    def wait_any(self, timeout=120):
        """-> list of finished jobs (proc.returncode set)."""
        while True:
            done = [j for j in self.running if j.proc.poll() is not None]
            if done:
                for j in done:
                    self.running.remove(j)
                    self.free.append(j.slot)
                    j.log.close()
                    self.compile_s += time.time() - j.t0
                    self.n += 1
                return done
            for j in self.running:
                if time.time() - j.t0 > timeout:
                    j.proc.kill()
            time.sleep(0.01)

    def close(self):
        for j in self.running:
            try:
                j.proc.kill()
            except OSError:
                pass
            j.log.close()
        self.running = []


class Search:
    def __init__(self, project, scorer, tinfo, addr, loc, args, log):
        self.project, self.scorer, self.ti, self.addr, self.loc, self.args = project, scorer, tinfo, addr, loc, args
        self.log = log
        self.tgt = scorer.target_for(addr)
        self.prefix = loc.toks[:loc.body_lo]
        self.suffix = loc.toks[loc.body_hi + 1:]
        self.body0 = [S.clone(t) for t in loc.toks[loc.body_lo:loc.body_hi + 1]]
        self.body_orig = self.body0
        self.state_dir = os.path.join(args.state_root, "%x" % addr)
        os.makedirs(self.state_dir, exist_ok=True)
        self.passes = P.enabled(args.fp, args.unsafe, args.passes.split(",") if args.passes else None)
        self.rng = random.Random(args.seed)
        self.cache = {}
        self.pass_stats = {p.name: dict(tried=0, nosite=0, error=0, compiled=0, cfail=0, improved=0) for p in self.passes}
        self.population = []
        self.best = None
        self.iter = 0
        self.params = self._params()
        self.ret_type = self._ret_type()
        from . import passes_lm as LM
        self.gtypes = LM.global_types([project.src])
        self.ti.helpers = H.collect(project, loc.path, tinfo.type_names)
        self.ti.cur_class = self._class()
        self.ti.cur_members = {}
        self.init_mode = False
        self.route = set()
        self.boost_route = 4.0

    def _ret_type(self):
        """return type text of the function (lastmile.py's rule), None for constructors/destructors"""
        toks, loc = self.loc.toks, self.loc
        q = loc.sig_lo
        while q < loc.body_lo and toks[q].text != "(":
            q += 1
        name_lo = q - 1
        while name_lo - 2 >= loc.sig_lo and toks[name_lo - 1].text == "::":
            name_lo -= 2
        if name_lo > loc.sig_lo and toks[name_lo - 1].text == "~":
            name_lo -= 1
        rt = [t.text for t in toks[loc.sig_lo:name_lo] if t.text not in ("static", "inline", "virtual", "__cdecl",
                                                                         "__stdcall", "__fastcall", "extern")]
        return "".join((x if x in ("*", "&") else " " + x) for x in rt).strip() or None

    def _params(self):
        """parameter kinds from the signature tokens"""
        out = {}
        self.param_types = {}
        toks = self.loc.toks
        lo = self.loc.sig_lo
        hi = self.loc.body_lo
        depth = 0
        start = None
        for i in range(lo, hi):
            x = toks[i].text
            if x == "(":
                depth += 1
                if depth == 1:
                    start = i + 1
            elif x == ")":
                depth -= 1
                if depth == 0 and start is not None:
                    seg = []
                    for j in range(start, i + 1):
                        if toks[j].text in (",", ")"):
                            if len(seg) >= 2 and seg[-1].kind == "id":
                                ty = " ".join(t.text for t in seg[:-1])
                                k = self.ti.kind_of_type(ty.replace("*", " ").replace("&", " ").strip(), "*" if "*" in ty else "",
                                                         self.ti.typedef_kind)
                                out[seg[-1].text] = k
                                self.param_types[seg[-1].text] = ty.replace(" *", "*").replace("* ", "*")
                            seg = []
                        else:
                            seg.append(toks[j])
                    break
        return out

    def _class(self):
        toks = self.loc.toks
        for q in range(self.loc.sig_lo, self.loc.body_lo):
            if toks[q].text == "(":
                if q >= 3 and toks[q - 2].text == "::":
                    return toks[q - 3].text
                return None
        return None

    def maybe_expand_macros(self):
        """A body that does not parse because it uses macros (INTERNALTRAVERSELIST ...) is replaced, in
        the scratch copy only, by its macro expansion (__LINE__ kept at the real line)."""
        db = self.ti.helpers
        stmt_macro = any(t.kind == "id" and t.text in db.local_macros and
                         any(b.text in ("for", "while", "do", "if", "{", "switch") for b in db.local_macros[t.text].body)
                         for t in self.body0)
        if not stmt_macro:
            try:
                P.Ctx(self.body0, self.ti, self.rng, self.params)
                return
            except (S.ParseError, IndexError, KeyError, ValueError, RecursionError):
                pass
        lines, n = [], 1
        for t in self.loc.toks[:self.loc.body_hi + 1]:
            n += t.ws.count(chr(10))
            lines.append(n)
            n += t.text.count(chr(10))
        base = self.loc.body_lo
        new, count = H.expand_macros(self.body0, db, lambda i: lines[base + i])
        if not count:
            return
        try:
            P.Ctx(new, self.ti, self.rng, self.params)
        except (S.ParseError, IndexError, KeyError, ValueError, RecursionError):
            self.log("macros expanded (%d) but the body still does not parse" % count)
            return
        self.log("macros expanded in the scratch body (%d invocations); the diff shows the expansion" % count)
        self.body0 = new

    def split_init(self):
        """Constructors: the member-initialiser list becomes the pseudo statement `__init__( items );` at the
        top of the mutable body, so ctor_init_split can move members between list and body. text_of()
        renders it back as `: items` after the parameter list (the list is verbatim, the colon keeps its
        original whitespace)."""
        loc, toks = self.loc, self.loc.toks
        cls = self.ti.cur_class
        if not cls or loc.name != cls or toks[loc.body_lo].text != "{":
            return
        q = loc.sig_lo
        while q < loc.body_lo and toks[q].text != "(":
            q += 1
        if q >= loc.body_lo:
            return
        rp = S.match_brace(toks, q)
        items = []
        colon_ws = "\n\t"
        if rp + 1 < loc.body_lo:
            if toks[rp + 1].text != ":":
                return
            colon_ws = toks[rp + 1].ws
            items = [S.clone(t) for t in toks[rp + 2:loc.body_lo]]
            if items and items[-1].text != ")":
                return
        self.prefix = toks[:rp + 1]
        self.colon_ws = colon_ws
        self.ti.cur_members = self.ti.class_members(cls)
        pseudo = [S.Tok("id", "__init__", "\n\t"), S.Tok("p", "(", "")] + items + [S.Tok("p", ")", ""), S.Tok("p", ";", "")]
        self.body0 = [self.body0[0]] + pseudo + self.body0[1:]
        self.body_orig = self.body0
        self.init_mode = True

    def text_of(self, body):
        if self.init_mode and len(body) > 3 and body[1].text == "__init__" and body[2].text == "(":
            try:
                e = S.match_brace(body, 2)
            except S.ParseError:
                e = None
            if e is not None and e + 1 < len(body) and body[e + 1].text == ";":
                items = [S.clone(t) for t in body[3:e]]
                if items:
                    items[0].ws = " "
                    pre = self.prefix + [S.Tok("p", ":", self.colon_ws)] + items
                else:
                    pre = list(self.prefix)
                return S.render(pre + body[:1] + body[e + 2:] + self.suffix, self.loc.tail)
        return S.render(self.prefix + body + self.suffix, self.loc.tail)

    # ---- state
    def state_path(self):
        return os.path.join(self.state_dir, "state.json")

    def load_state(self):
        p = self.state_path()
        if not os.path.exists(p) or self.args.fresh:
            return False
        st = json.load(open(p))
        if st.get("body0_hash") != norm_hash(self.body0):
            self.log("state is for a different source version: starting fresh")
            return False
        self.cache = st.get("cache", {})
        self.iter = st.get("iter", 0)
        for ps, s in st.get("pass_stats", {}).items():
            if ps in self.pass_stats:
                self.pass_stats[ps].update(s)
        for e in st.get("population", []):
            toks, _ = S.tokenize(e["body"])
            if toks:
                toks[0].ws = self.body0[0].ws
            self.population.append(dict(score=e["score"], toks=toks, h=e["h"], lineage=e.get("lineage", []), cats=e.get("cats", {})))
        if st.get("best"):
            b = st["best"]
            toks, _ = S.tokenize(b["body"])
            if toks:
                toks[0].ws = self.body0[0].ws
            self.best = dict(score=b["score"], toks=toks, h=b["h"], lineage=b.get("lineage", []), perfect=b.get("perfect"))
        self.best_ratio = max(self.best_ratio, st.get("best_ratio", 0))
        self.rng.seed(self.args.seed + self.iter)
        return True

    def save_state(self):
        def ent(e):
            return dict(score=e["score"], h=e["h"], lineage=e["lineage"][-30:], body=S.render(e["toks"]), cats=e.get("cats", {}))
        st = dict(addr="0x%x" % self.addr, name=self.tgt.name, file=os.path.relpath(self.loc.path, self.project.root),
                  body0_hash=norm_hash(self.body0), iter=self.iter, base_score=self.base_score,
                  best_ratio=getattr(self, "best_ratio", self.base_score),
                  best=dict(ent(self.best), perfect=self.best.get("perfect")) if self.best else None,
                  population=[ent(e) for e in self.population], pass_stats=self.pass_stats, cache=self.cache,
                  updated=time.strftime("%Y-%m-%d %H:%M:%S"))
        tmp = self.state_path() + ".tmp"
        with open(tmp, "w") as fh:
            json.dump(st, fh)
        os.replace(tmp, self.state_path())

    def write_outputs(self):
        if not self.best:
            return
        orig = self.text_of(self.body_orig)
        new = self.text_of(self.best["toks"])
        rel = os.path.relpath(self.loc.path, self.project.root).replace("\\", "/")
        diff = "".join(difflib.unified_diff(orig.splitlines(True), new.splitlines(True), "a/" + rel, "b/" + rel))
        with open(os.path.join(self.state_dir, "best.diff"), "w", newline="") as fh:
            fh.write(diff)
        with open(os.path.join(self.state_dir, "best_body.cpp"), "w", newline="") as fh:
            fh.write(S.render(self.best["toks"]))

    # ---- scoring
    def score_obj(self, objpath):
        try:
            obj = coff.Obj(objpath)
        except (OSError, ValueError):
            return None
        r = self.scorer.score_obj(self.tgt, obj=obj)
        if r is None:
            return None
        r["cats"], r["fine"] = G.classify_and_distance(r["result"])
        r["adj"] = r["ratio"] - 0.002 * min(1.0, r["fine"] / G.ninst(r["result"]))
        if r["perfect"]:
            r["adj"] = 1.0
        return r

    def evaluate_base(self, comp):
        text = self.text_of(self.body0)
        j = comp.submit(text, self.body0, norm_hash(self.body0), [])
        done = comp.wait_any()
        j = done[0]
        if j.proc.returncode != 0:
            raise RuntimeError("baseline source does not compile in scratch: see %s" % os.path.join(comp.slots[j.slot], "cl.log"))
        r = self.score_obj(j.obj)
        if r is None:
            raise RuntimeError("function %s not found in the scratch object" % self.tgt.mangled)
        return r

    def try_pch(self, comp, base):
        """Enable the precompiled-header fast path when it reproduces the baseline score and size."""
        text = self.text_of(self.body0)
        try:
            if not comp.setup_pch(text):
                return
            comp.submit(text, self.body0, norm_hash(self.body0), [])
            j = comp.wait_any()[0]
            r = self.score_obj(j.obj) if j.proc.returncode == 0 else None
        except OSError:
            r = None
        if r is None or abs(r["ratio"] - base["ratio"]) > 1e-9 or r["size"] != base["size"]:
            comp.pch = None
            self.log("pch: baseline differs under /Yu, fast path disabled")

    def mutate(self, toks, cats=None):
        """1..3 passes in a row; returns (toks, [pass names]) or (None, names)."""
        n = 1
        while n < 3 and self.rng.random() < 0.35:
            n += 1
        names = []
        cur = toks
        if cats and not getattr(self.args, "no_guide", False):
            weights = [p.weight * G.boost(cats, p.name) for p in self.passes]
        else:
            weights = [p.weight for p in self.passes]
        if self.route:
            weights = [w * (self.boost_route if p.name in self.route else 1.0) for w, p in zip(weights, self.passes)]
        for _ in range(n):
            p = self.rng.choices(self.passes, weights)[0]
            st = self.pass_stats[p.name]
            st["tried"] += 1
            try:
                ctx = P.Ctx(cur, self.ti, self.rng, self.params, self.args.fp, self.args.unsafe)
                ctx.param_types = self.param_types
                ctx.ret_type, ctx.gtypes = self.ret_type, self.gtypes
                out = p.fn(ctx)
                if out is not None and not VC.guard(p.name, cur, out):     # lm3: never emit a value-changing variant
                    st["error"] += 1
                    out = None
            except (S.ParseError, IndexError, KeyError, ValueError, RecursionError, AttributeError, TypeError):
                st["error"] += 1
                out = None
            if out is None:
                st["nosite"] += 1
                continue
            cur = out
            names.append(p.name)
        if not names:
            return None, names
        return cur, names

    def pick_parent(self):
        pop = sorted(self.population, key=lambda e: -e["score"])
        k = min(len(pop), 3)
        # tournament of 3, biased to the best
        c = [self.rng.choice(pop) for _ in range(k)]
        return max(c, key=lambda e: e["score"])

    def perturbed_start(self, comp, n):
        """Apply n random passes to the body until a compiling variant scores below 1.0."""
        for _ in range(40):
            toks, names = self.body0, []
            for _ in range(n):
                t2, nm = self.mutate(toks)
                if t2 is not None:
                    toks, names = t2, names + nm
            if not names:
                continue
            comp.submit(self.text_of(toks), toks, norm_hash(toks), names)
            j = comp.wait_any()[0]
            if j.proc.returncode != 0:
                continue
            r = self.score_obj(j.obj)
            if r and not r["perfect"]:
                return dict(score=r["adj"], ratio=r["ratio"], toks=toks, h=j.h, lineage=names, cats=r["cats"])
        return None

    def run(self):
        a = self.args
        work = os.path.join(a.state_root, "_work", "%x-%d" % (self.addr, os.getpid()))
        comp = Compiler(self.project, self.loc.path, a.jobs, work)
        t0 = time.time()
        try:
            if not getattr(a, "no_macros", False):
                self.maybe_expand_macros()
            self.split_init()
            if self.init_mode:
                from . import routing
                self.route |= set(routing.CTOR.split())
            base = self.evaluate_base(comp)
            if not getattr(a, "no_pch", False):
                self.try_pch(comp, base)
            self.base_score = base["ratio"]
            self.best_ratio = base["ratio"]
            linked, eff = self.scorer.score_linked(self.tgt)
            self.log("0x%x %s  file %s  base %.4f (reccmp full build %.4f%s)%s" % (
                self.addr, self.tgt.name, os.path.basename(self.loc.path), base["ratio"], linked, " effective" if eff else "",
                "  unresolved: " + ",".join(base["unresolved"][:4]) if base["unresolved"] else ""))
            if abs(base["ratio"] - linked) > 1e-9:
                self.log("WARNING: scratch score differs from the full build's reccmp score (scoring model mismatch)")
            resumed = self.load_state()
            if not self.population:
                e = dict(score=base["adj"], toks=self.body0, h=norm_hash(self.body0), lineage=[], cats=base["cats"])
                self.population = [e]
                self.best = dict(e, perfect=base["perfect"])
                self.cache[e["h"]] = base["adj"]
            if base["perfect"] and getattr(a, "perturb", 0):
                # self-test: start from a randomly rewritten copy of a matching function and see
                # whether the search gets back to 100% (the original body is NOT in the cache)
                start = self.perturbed_start(comp, a.perturb)
                if start is None:
                    self.log("perturb: no rewrite of this body lowers the score; nothing to test")
                    return dict(status="perfect0", base=1.0, best=1.0, iters=0, secs=time.time() - t0, rate=0)
                self.base_score = start["ratio"]
                self.best_ratio = start["ratio"]
                self.population = [start]
                self.best = dict(start, perfect=False)
                self.cache = {start["h"]: start["score"]}
                self.log("perturb: starting from %.4f (%s)" % (start["score"], ",".join(start["lineage"])))
            elif base["perfect"]:
                self.log("PERFECT at iteration 0 (already 100%)")
                self.best = dict(score=1.0, toks=self.body0, h=norm_hash(self.body0), lineage=[], perfect=True)
                self.save_state()
                return dict(status="perfect0", base=base["ratio"], best=1.0, iters=0, secs=time.time() - t0)
            if resumed:
                self.log("resumed at iteration %d, best %.4f" % (self.iter, self.best["score"]))
            try:
                P.Ctx(self.body0, self.ti, self.rng, self.params)
            except (S.ParseError, IndexError, KeyError, ValueError, RecursionError) as ex:
                self.log("UNPARSED: the body does not fit the statement model (%s); macros or asm?" % ex)
                self.save_state()
                return dict(status="unparsed", base=base["ratio"], best=base["ratio"], iters=0, secs=time.time() - t0, rate=0)
            temp = a.temp
            budget = a.budget
            deadline = t0 + a.time if a.time else None
            n_new = 0
            dup = 0
            barren = 0
            exhausted = False
            last_save = time.time()
            stop = False
            while not stop:
                # fill the pool
                tries = 0
                while comp.free and tries < 200:
                    if budget and n_new + len(comp.running) >= budget:
                        break
                    if deadline and time.time() > deadline:
                        break
                    tries += 1
                    par = self.pick_parent()
                    toks, names = self.mutate(par["toks"], par.get("cats"))
                    if toks is None:
                        barren += 1
                        continue
                    h = norm_hash(toks)
                    if h in self.cache:
                        dup += 1
                        barren += 1
                        continue
                    barren = 0
                    self.cache[h] = None  # in flight
                    comp.submit(self.text_of(toks), toks, h, par["lineage"] + names)
                if not comp.running:
                    if barren < 3000 and not (deadline and time.time() > deadline) and not (budget and n_new >= budget):
                        continue
                    if barren >= 3000:
                        exhausted = True
                        self.log("search space exhausted (3000 attempts in a row gave no new candidate)")
                    break
                for j in comp.wait_any():
                    n_new += 1
                    self.iter += 1
                    names = j.lineage[len(j.lineage) - 3:] if j.lineage else []
                    if j.proc.returncode != 0:
                        self.cache[j.h] = -1
                        for nm in set(names):
                            if nm in self.pass_stats:
                                self.pass_stats[nm]["cfail"] += 1
                        continue
                    r = self.score_obj(j.obj)
                    sc = r["adj"] if r else -1
                    self.cache[j.h] = sc
                    for nm in set(names):
                        if nm in self.pass_stats:
                            self.pass_stats[nm]["compiled"] += 1
                    if sc < 0:
                        continue
                    e = dict(score=sc, toks=j.toks, h=j.h, lineage=j.lineage, cats=r["cats"])
                    if sc > self.best["score"]:
                        if r["ratio"] > self.best_ratio + 1e-12:
                            self.best_ratio = r["ratio"]
                            for nm in set(lin_names(j.lineage)):
                                if nm in self.pass_stats:
                                    self.pass_stats[nm]["improved"] += 1
                                    self.pass_stats[nm].setdefault("wins", [])
                        self.best = dict(e, perfect=r["perfect"])
                        self.log("  iter %d: %.4f  (%s)" % (self.iter, sc, ",".join(j.lineage[-6:])))
                        self.write_outputs()
                        if r["perfect"]:
                            self.log("PERFECT at iteration %d" % self.iter)
                            stop = True
                    # population update (annealing acceptance against the worst member)
                    if not any(p["h"] == j.h for p in self.population):
                        lo = min(p["score"] for p in self.population)
                        # a random member among the worst (never the best one): neutral drift on plateaus
                        worst = self.rng.choice([p for p in self.population if p["score"] == lo])
                        if len(self.population) < a.pop:
                            if sc >= lo or self.rng.random() < math.exp((sc - self.best["score"]) / max(temp, 1e-6)):
                                self.population.append(e)
                        elif (sc >= lo or self.rng.random() < math.exp((sc - lo) / max(temp, 1e-6)) * 0.2) and \
                                not (worst["h"] == self.best["h"] and sc < worst["score"]):
                            self.population.remove(worst)
                            self.population.append(e)
                    temp *= a.cool
                if budget and n_new >= budget:
                    stop = True
                if deadline and time.time() > deadline:
                    stop = True
                if time.time() - last_save > 30:
                    self.save_state()
                    last_save = time.time()
            for j in comp.wait_any() if comp.running else []:
                pass
        finally:
            comp.close()
            shutil.rmtree(work, ignore_errors=True)
        secs = time.time() - t0
        self.cache = {k: v for k, v in self.cache.items() if v is not None}
        self.save_state()
        self.write_outputs()
        rate = n_new / secs if secs else 0
        st = "solved" if self.best.get("perfect") else ("improved" if self.best_ratio > self.base_score + 1e-9 else "no-progress")
        if exhausted and st != "solved":
            st += "/exhausted"
        self.log("%s: base %.4f -> best %.4f  %d candidates in %.0fs (%.2f/s, %.2f/s/job), %d duplicates skipped" % (
            st, self.base_score, self.best["score"], n_new, secs, rate, rate / max(1, a.jobs), dup))
        return dict(status=st, base=self.base_score, best=self.best_ratio, iters=n_new, secs=secs, rate=rate,
                    lineage=self.best.get("lineage", []))
