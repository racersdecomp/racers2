"""Search driver: compile pool + scoring + population hill-climb / annealing for one function."""
import difflib
import hashlib
import json
import math
import os
import random
import shutil
import subprocess
import time

from . import coff
from . import passes as P
from . import source as S


def norm_hash(toks):
    return hashlib.sha1(" ".join(t.text for t in toks).encode("latin-1", "replace")).hexdigest()[:16]


class Job:
    __slots__ = ("proc", "slot", "toks", "h", "lineage", "t0", "src", "obj", "log")


class Compiler:
    """Up to `jobs` concurrent cl.exe processes, one private scratch dir per slot."""

    def __init__(self, project, func_src, jobs, work):
        self.project, self.func_src, self.jobs = project, func_src, jobs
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

    def submit(self, text, toks, h, lineage):
        k = self.free.pop()
        d = self.slots[k]
        src = os.path.join(d, self.base)
        obj = os.path.join(d, "cand.obj")
        for p in (obj,):
            if os.path.exists(p):
                os.remove(p)
        with open(src, "w", encoding="latin-1", newline="") as fh:
            fh.write(text)
        cmd = self.project.compile_cmd(self.func_src, src, obj)
        log = open(os.path.join(d, "cl.log"), "w")
        j = Job()
        j.proc = subprocess.Popen(cmd, cwd=d, stdout=log, stderr=subprocess.STDOUT,
                                  creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0) | 0x4000)  # BELOW_NORMAL_PRIORITY_CLASS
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

    def _params(self):
        """parameter kinds from the signature tokens"""
        out = {}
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
                            seg = []
                        else:
                            seg.append(toks[j])
                    break
        return out

    def text_of(self, body):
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
            self.population.append(dict(score=e["score"], toks=toks, h=e["h"], lineage=e.get("lineage", [])))
        if st.get("best"):
            b = st["best"]
            toks, _ = S.tokenize(b["body"])
            if toks:
                toks[0].ws = self.body0[0].ws
            self.best = dict(score=b["score"], toks=toks, h=b["h"], lineage=b.get("lineage", []), perfect=b.get("perfect"))
        self.rng.seed(self.args.seed + self.iter)
        return True

    def save_state(self):
        def ent(e):
            return dict(score=e["score"], h=e["h"], lineage=e["lineage"][-30:], body=S.render(e["toks"]))
        st = dict(addr="0x%x" % self.addr, name=self.tgt.name, file=os.path.relpath(self.loc.path, self.project.root),
                  body0_hash=norm_hash(self.body0), iter=self.iter, base_score=self.base_score,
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
        orig = self.text_of(self.body0)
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
        # tiny tie-break: prefer the original size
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

    def mutate(self, toks):
        """1..3 passes in a row; returns (toks, [pass names]) or (None, names)."""
        n = 1
        while n < 3 and self.rng.random() < 0.35:
            n += 1
        names = []
        cur = toks
        weights = [p.weight for p in self.passes]
        for _ in range(n):
            p = self.rng.choices(self.passes, weights)[0]
            st = self.pass_stats[p.name]
            st["tried"] += 1
            try:
                ctx = P.Ctx(cur, self.ti, self.rng, self.params, self.args.fp, self.args.unsafe)
                out = p.fn(ctx)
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
                return dict(score=r["ratio"], toks=toks, h=j.h, lineage=names)
        return None

    def run(self):
        a = self.args
        work = os.path.join(a.state_root, "_work", "%x-%d" % (self.addr, os.getpid()))
        comp = Compiler(self.project, self.loc.path, a.jobs, work)
        t0 = time.time()
        try:
            base = self.evaluate_base(comp)
            self.base_score = base["ratio"]
            linked, eff = self.scorer.score_linked(self.tgt)
            self.log("0x%x %s  file %s  base %.4f (reccmp full build %.4f%s)%s" % (
                self.addr, self.tgt.name, os.path.basename(self.loc.path), base["ratio"], linked, " effective" if eff else "",
                "  unresolved: " + ",".join(base["unresolved"][:4]) if base["unresolved"] else ""))
            if abs(base["ratio"] - linked) > 1e-9:
                self.log("WARNING: scratch score differs from the full build's reccmp score (scoring model mismatch)")
            resumed = self.load_state()
            if not self.population:
                e = dict(score=base["ratio"], toks=self.body0, h=norm_hash(self.body0), lineage=[])
                self.population = [e]
                self.best = dict(e, perfect=base["perfect"])
                self.cache[e["h"]] = base["ratio"]
            if base["perfect"] and getattr(a, "perturb", 0):
                # self-test: start from a randomly rewritten copy of a matching function and see
                # whether the search gets back to 100% (the original body is NOT in the cache)
                start = self.perturbed_start(comp, a.perturb)
                if start is None:
                    self.log("perturb: no rewrite of this body lowers the score; nothing to test")
                    return dict(status="perfect0", base=1.0, best=1.0, iters=0, secs=time.time() - t0, rate=0)
                self.base_score = start["score"]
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
                    toks, names = self.mutate(par["toks"])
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
                    sc = r["ratio"] if r else -1
                    self.cache[j.h] = sc
                    for nm in set(names):
                        if nm in self.pass_stats:
                            self.pass_stats[nm]["compiled"] += 1
                    if sc < 0:
                        continue
                    e = dict(score=sc, toks=j.toks, h=j.h, lineage=j.lineage)
                    if sc > self.best["score"]:
                        for nm in set(names):
                            if nm in self.pass_stats:
                                self.pass_stats[nm]["improved"] += 1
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
        st = "solved" if self.best.get("perfect") else ("improved" if self.best["score"] > self.base_score else "no-progress")
        if exhausted and st != "solved":
            st += "/exhausted"
        self.log("%s: base %.4f -> best %.4f  %d candidates in %.0fs (%.2f/s, %.2f/s/job), %d duplicates skipped" % (
            st, self.base_score, self.best["score"], n_new, secs, rate, rate / max(1, a.jobs), dup))
        return dict(status=st, base=self.base_score, best=self.best["score"], iters=n_new, secs=secs, rate=rate)
