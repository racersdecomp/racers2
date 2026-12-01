"""LR2 permuter: search meaning-preserving source rewrites of one function until its compiled bytes
match the original exe (reccmp 100%). See notes/permuter.md. Use through tools/perm.sh.

  list [--min 0.9] [--max-size N] [--equiv] [--top N]   candidate targets
  run ADDR [--budget N] [--time S] [--jobs N] [...]     search one function (resumable)
  batch FILE|--top N [same flags]                       search several, one after another
  status                                                summary of every state dir
  verify ADDR                                           full-build check of the best candidate
  apply ADDR                                            apply a VERIFIED candidate to src/
  calibrate ADDR...|--sample N                          scratch-obj score vs reccmp full-build score
  selftest                                              run every pass over every annotated function
"""
import argparse
import hashlib
import json
import os
import random
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.dirname(HERE))

from permuter import project as PJ  # noqa: E402
from permuter import source as S  # noqa: E402
from permuter import typeinfo as TI  # noqa: E402


def parse_addr(s):
    return int(s, 16) if s.lower().startswith("0x") else int(s, 16)


class Logger:
    def __init__(self, path=None, quiet=False):
        self.fh = open(path, "a") if path else None
        self.quiet = quiet

    def __call__(self, msg):
        line = time.strftime("%H:%M:%S ") + msg
        if not self.quiet:
            print(msg, flush=True)
        if self.fh:
            self.fh.write(line + "\n")
            self.fh.flush()


def load_scorer(bdir, log):
    from permuter.score import Scorer
    t = time.time()
    sc = Scorer(bdir)
    log("reccmp database loaded in %.0fs" % (time.time() - t))
    return sc


def common(ap):
    ap.add_argument("--build", default=os.path.join(ROOT, "build"))
    ap.add_argument("--state-root", default=None, help="default <build>/perm")


def search_flags(ap):
    ap.add_argument("--budget", type=int, default=0, help="candidates to compile (0 = no limit)")
    ap.add_argument("--time", type=float, default=0, help="seconds (0 = no limit)")
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--pop", type=int, default=8, help="population size")
    ap.add_argument("--temp", type=float, default=0.01, help="initial annealing temperature (score units)")
    ap.add_argument("--cool", type=float, default=0.999)
    ap.add_argument("--fp", action="store_true", help="also reorder floating-point operands (OFF by default)")
    ap.add_argument("--unsafe", action="store_true", help="also run passes that are not meaning-preserving")
    ap.add_argument("--passes", default="", help="comma-separated subset of passes")
    ap.add_argument("--fresh", action="store_true", help="ignore saved state")
    ap.add_argument("--no-pch", action="store_true", help="do not use the precompiled-header fast path")
    ap.add_argument("--no-guide", action="store_true", help="uniform pass choice (ignore the diff-driven guidance)")
    ap.add_argument("--no-macros", action="store_true", help="do not expand macros in bodies that fail to parse")
    ap.add_argument("--route", action="store_true",
                    help="diff-class routing (classify.py of the current build): boost the passes of the function's class, "
                         "enable --fp for x87 diffs, constructors get ctor_init_split")
    ap.add_argument("--perturb", type=int, default=0,
                    help="self-test on a 100%% function: start from N random rewrites, try to get back "
                         "(use a separate --state-root)")


def setup(args):
    args.build = os.path.abspath(args.build)
    if not args.state_root:
        args.state_root = os.path.join(args.build, "perm")
    args.state_root = os.path.abspath(args.state_root)
    os.makedirs(args.state_root, exist_ok=True)
    return PJ.Project(ROOT, args.build)


def locate(prj, addr, ann=None):
    ann = ann or S.annotation_index(prj.src)
    if addr not in ann:
        raise LookupError("0x%x has no annotation in src/" % addr)
    path, kind = ann[addr]
    return S.find_function(path, addr), kind


def run_one(prj, scorer, tinfo, addr, args, ann=None):
    from permuter.search import Search
    loc, _ = locate(prj, addr, ann)
    sd = os.path.join(args.state_root, "%x" % addr)
    os.makedirs(sd, exist_ok=True)
    log = Logger(os.path.join(sd, "log.txt"))
    scorer.target_for(addr, prj.obj_of(loc.path))
    route = None
    if getattr(args, "classes", None) is not None and addr in args.classes:
        from permuter import routing
        cls, kinds = args.classes[addr]
        is_ctor = False
        names, want_fp = routing.plan(cls, kinds, is_ctor)
        if want_fp and not args.fp:
            import copy
            args = copy.copy(args)
            args.fp = True
        route = (cls, names)
        log("route: class %s%s -> boost %s" % (cls, " (+fp)" if args.fp else "", ",".join(sorted(names))))
    s = Search(prj, scorer, tinfo, addr, loc, args, log)
    if route:
        s.route = set(route[1])
        s.cls = route[0]
    return s.run()


def load_route(prj, args):
    args.classes = None
    if getattr(args, "route", False):
        import subprocess as sp
        from permuter import routing
        tsv = os.path.join(args.state_root, "classes.tsv")
        js = os.path.join(args.build, "reccmp.json")
        sp.run([sys.executable, os.path.join(HERE, "classify.py"), js, "--src", prj.src, "--out", tsv, "--lo", "0.5"],
               stdout=sp.DEVNULL, check=False)
        args.classes = routing.load_classes(tsv)


def cmd_run(args):
    prj = setup(args)
    load_route(prj, args)
    log = Logger()
    scorer = load_scorer(args.build, log)
    tinfo = TI.TypeInfo([prj.src])
    for a in args.addrs:
        r = run_one(prj, scorer, tinfo, parse_addr(a), args)
        print(json.dumps({k: (round(v, 4) if isinstance(v, float) else v) for k, v in r.items()}))


def candidates(prj, args):
    data = prj.reccmp_json()
    ann = S.annotation_index(prj.src)
    sizes = prj.functions_csv()
    eqp, eq = prj.equiv_json()
    out = []
    for e in data:
        if e.get("type") != 1 or e.get("library") or e.get("stub"):
            continue
        a = int(e["address"], 16)
        m = e.get("matching", 0)
        if m >= 1.0 or m < args.min or a not in ann or ann[a][1] != "FUNCTION":
            continue
        size = sizes.get(a, 0)
        if args.max_size and size > args.max_size:
            continue
        v = eq.get(a, {}).get("verdict", "-")
        if args.equiv and v != "EQUIVALENT":
            continue
        rank = (1 - m) * 100 + size / 100.0
        out.append(dict(addr=a, name=e.get("name", ""), m=m, size=size, verdict=v,
                        file=os.path.basename(ann[a][0]), rank=rank, effective=bool(e.get("effective"))))
    out.sort(key=lambda r: r["rank"])
    return out, eqp


def cmd_list(args):
    prj = setup(args)
    rows, eqp = candidates(prj, args)
    path = os.path.join(args.state_root, "list.txt")
    with open(path, "w") as fh:
        for r in rows:
            fh.write("0x%x %6.2f%% %5d %-10s %-18s %s\n" % (r["addr"], r["m"] * 100, r["size"], r["verdict"], r["file"], r["name"]))
    for r in rows[:args.top]:
        print("0x%x %6.2f%% %5d %-10s %-18s %s" % (r["addr"], r["m"] * 100, r["size"], r["verdict"], r["file"], r["name"][:50]))
    print("%d candidates (full list: %s; equiv data: %s)" % (len(rows), path, eqp or "none"))


def cmd_batch(args):
    prj = setup(args)
    load_route(prj, args)
    if args.file:
        addrs = [parse_addr(l.split()[0]) for l in open(args.file) if l.strip() and not l.startswith("#")]
    else:
        args.min = args.min if args.min is not None else 0.9
        rows, _ = candidates(prj, args)
        addrs = [r["addr"] for r in rows[:args.top]]
    log = Logger(os.path.join(args.state_root, "batch.log"))
    scorer = load_scorer(args.build, log)
    tinfo = TI.TypeInfo([prj.src])
    ann = S.annotation_index(prj.src)
    for a in addrs:
        try:
            r = run_one(prj, scorer, tinfo, a, args, ann)
            log("0x%x %s %.4f -> %.4f (%d cand, %.0fs)" % (a, r["status"], r["base"], r["best"], r["iters"], r["secs"]))
        except Exception as ex:  # pylint: disable=broad-except
            log("0x%x ERROR %s: %s" % (a, type(ex).__name__, ex))


def cmd_status(args):
    setup(args)
    rows = []
    for d in sorted(os.listdir(args.state_root)):
        p = os.path.join(args.state_root, d, "state.json")
        if not os.path.exists(p):
            continue
        st = json.load(open(p))
        b = st.get("best") or {}
        ver = os.path.join(args.state_root, d, "verified.json")
        vs = json.load(open(ver)).get("result", "?") if os.path.exists(ver) else ""
        rows.append("%s %-40s %s base %.4f best %.4f%s iters %d %s" % (
            st["addr"], st.get("name", "")[:40], st.get("file", ""), st.get("base_score") or 0, b.get("score", 0),
            " PERFECT" if b.get("perfect") else "", st.get("iter", 0), vs))
    print("\n".join(rows) if rows else "no state under " + args.state_root)


def diff_hash(path):
    return hashlib.sha1(open(path, "rb").read()).hexdigest()[:16]


def sh(cmd, cwd, logf, timeout=3600, env=None):
    with open(logf, "a") as fh:
        fh.write("$ %s\n" % (cmd if isinstance(cmd, str) else " ".join(cmd)))
        fh.flush()
        return subprocess.run(cmd, cwd=cwd, stdout=fh, stderr=subprocess.STDOUT, timeout=timeout, env=env,
                              shell=isinstance(cmd, str)).returncode


def bash():
    for c in (r"C:\Program Files\Git\bin\bash.exe", r"C:\Program Files\Git\usr\bin\bash.exe"):
        if os.path.exists(c):
            return c
    return "bash"


def cmd_verify(args):
    """Apply best.diff in a private detached worktree of HEAD (build/perm/verify-tree, incremental
    build after the first), run its tools/cmp.sh + reccmp JSON, compare every function with this
    tree's build/reccmp.json, run tools/equiv.py on the target."""
    prj = setup(args)
    addr = parse_addr(args.addr)
    sd = os.path.join(args.state_root, "%x" % addr)
    dpath = os.path.join(sd, "best.diff")
    if not os.path.exists(dpath) or os.path.getsize(dpath) == 0:
        print("no candidate diff for 0x%x (run first; a function already at 100%% has nothing to verify)" % addr)
        return 1
    vt = os.path.join(args.build, "perm-verify-tree")
    logf = os.path.join(sd, "verify.log")
    open(logf, "w").close()
    head = subprocess.run(["git", "-C", ROOT, "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    dirty = subprocess.run(["git", "-C", ROOT, "status", "--porcelain", "--", "src"], capture_output=True, text=True).stdout.strip()
    if dirty:
        print("warning: src/ has uncommitted changes; the verify tree uses HEAD %s" % head[:8])
    if not os.path.isdir(vt):
        print("creating verify worktree (first full build takes a while)")
        if sh(["git", "-C", ROOT, "worktree", "add", "--detach", vt, head], ROOT, logf) != 0:
            print("git worktree add failed, see " + logf)
            return 1
    else:
        sh(["git", "checkout", "-q", "--force", "--detach", head], vt, logf)
    if sh(["git", "apply", "--whitespace=nowarn", dpath], vt, logf) != 0:
        print("diff does not apply to HEAD (source moved?), see " + logf)
        return 1
    ok = True
    try:
        rc = sh([bash(), "-c", "mkdir -p build && timeout 5400 tools/cmp.sh > build/cmp_summary.txt 2>&1"], vt, logf, timeout=5600)
        vb = os.path.join(vt, "build")
        if rc != 0 or not os.path.exists(os.path.join(vb, "LEGORacers2.exe")):
            print("verify build failed, see %s and %s" % (logf, os.path.join(vb, "build.log")))
            return 1
        vprj = PJ.Project(vt, vb)
        after = {e["address"]: e for e in vprj.reccmp_json(refresh=True) if e.get("type") == 1}
        before = {e["address"]: e for e in prj.reccmp_json() if e.get("type") == 1}
        key = "0x%x" % addr
        tm = after.get(key, {}).get("matching", 0)
        regress = [(k, before[k].get("matching", 0), after.get(k, {}).get("matching", 0)) for k in before
                   if k != key and before[k].get("matching", 0) - after.get(k, {}).get("matching", 0) > 1e-9]
        print("target %s: %.2f%% -> %.2f%%" % (key, before.get(key, {}).get("matching", 0) * 100, tm * 100))
        if tm < 1.0:
            ok = False
            print("FAIL: target is not at 100% in the full build")
        if regress:
            ok = False
            for k, b, a in regress[:20]:
                print("FAIL: regression %s %.2f%% -> %.2f%%" % (k, b * 100, a * 100))
        # behavioural check
        eqj = os.path.join(sd, "equiv.json")
        sh([bash(), "-c", "source tools/env.sh && timeout 600 python tools/equiv.py --build build --json '%s' %s" % (
            eqj.replace("\\", "/"), key)], vt, logf, timeout=700)
        verdict = "?"
        if os.path.exists(eqj):
            try:
                res = json.load(open(eqj)).get("results", [])
                verdict = res[0]["verdict"] if res else "?"
            except (ValueError, KeyError, IndexError):
                pass
        print("equiv: %s" % verdict)
        if verdict in ("DIFFERENT", "OUT-PARAM OVERRUN"):     # unattended: an overrun needs a reader
            ok = False
            print("FAIL: tools/equiv.py says %s" % verdict)
    finally:
        sh(["git", "checkout", "-q", "--force", "--detach", head], vt, logf)
    res = dict(result="VERIFIED" if ok else "FAILED", diff=diff_hash(dpath), head=head, equiv=verdict,
               when=time.strftime("%Y-%m-%d %H:%M:%S"))
    json.dump(res, open(os.path.join(sd, "verified.json"), "w"))
    print(res["result"])
    return 0 if ok else 1


def cmd_apply(args):
    setup(args)
    addr = parse_addr(args.addr)
    sd = os.path.join(args.state_root, "%x" % addr)
    dpath = os.path.join(sd, "best.diff")
    vp = os.path.join(sd, "verified.json")
    if not os.path.exists(vp):
        print("not verified: run perm.sh verify 0x%x first" % addr)
        return 1
    v = json.load(open(vp))
    if v.get("result") != "VERIFIED" or v.get("diff") != diff_hash(dpath):
        print("verification is missing, failed, or for a different diff")
        return 1
    rc = subprocess.run(["git", "-C", ROOT, "apply", "--whitespace=nowarn", dpath]).returncode
    print("applied %s" % dpath if rc == 0 else "git apply failed")
    return rc


def cmd_calibrate(args):
    """Score the build's own .obj with the scratch model and compare with reccmp's full-build score."""
    prj = setup(args)
    log = Logger()
    scorer = load_scorer(args.build, log)
    ann = S.annotation_index(prj.src)
    data = prj.reccmp_json()
    if args.sample:
        rnd = random.Random(args.seed)
        pool = [e for e in data if e.get("type") == 1 and not e.get("library") and int(e["address"], 16) in ann
                and ann[int(e["address"], 16)][1] == "FUNCTION"]
        perfect = [e for e in pool if e.get("matching") == 1.0]
        near = [e for e in pool if 0.9 <= e.get("matching", 0) < 1.0]
        sel = rnd.sample(perfect, min(args.sample, len(perfect))) + rnd.sample(near, min(args.sample, len(near)))
        addrs = [int(e["address"], 16) for e in sel]
    else:
        addrs = [parse_addr(a) for a in args.addrs]
    js = {int(e["address"], 16): e for e in data}
    from permuter import coff
    agree = mism = err = 0
    for a in addrs:
        try:
            path = ann[a][0]
            t = scorer.target_for(a, prj.obj_of(path))
            r = scorer.score_obj(t, obj=coff.Obj(prj.obj_of(path)))
            ref = js.get(a, {}).get("matching")
            if r is None:
                err += 1
                print("0x%x  not found in obj (%s)" % (a, t.mangled))
                continue
            same = ref is not None and abs(r["ratio"] - ref) < 1e-9 and (r["perfect"] == (ref == 1.0))
            agree += same
            mism += not same
            if not same or args.verbose:
                print("0x%x  scratch %.4f  reccmp %.4f  %s%s" % (a, r["ratio"], ref or 0, "ok" if same else "MISMATCH",
                                                               "  unresolved " + ",".join(r["unresolved"][:3]) if r["unresolved"] else ""))
        except Exception as ex:  # pylint: disable=broad-except
            err += 1
            print("0x%x  error %s: %s" % (a, type(ex).__name__, ex))
    print("calibration: %d agree, %d differ, %d errors" % (agree, mism, err))


def cmd_scoretest(args):
    """Scorer thread-safety self-test: score the same (function, object) candidates serially and from
    many threads at once; every result must be identical. With --unlocked the lock is off: the test then
    normally FAILS (that is the sched1 bug: one shared overlay slot)."""
    import concurrent.futures as cf
    from permuter import coff
    from permuter.score import Scorer
    prj = setup(args)
    sc = Scorer(args.build, locked=not args.unlocked)
    ann = S.annotation_index(prj.src)
    data = prj.reccmp_json()
    rnd = random.Random(args.seed)
    pool = [e for e in data if e.get("type") == 1 and not e.get("library") and int(e["address"], 16) in ann
            and ann[int(e["address"], 16)][1] == "FUNCTION" and e.get("matching", 0) > 0.5]
    near = [e for e in pool if e["matching"] < 1.0]
    perf = [e for e in pool if e["matching"] == 1.0]
    sel = rnd.sample(near, min(args.sample, len(near))) + rnd.sample(perf, min(args.sample, len(perf)))
    jobs = []
    for e in sel:
        a = int(e["address"], 16)
        op = prj.obj_of(ann[a][0])
        try:
            t = sc.target_for(a, op)
            jobs.append((a, t, coff.Obj(op)))
        except Exception:  # pylint: disable=broad-except
            pass

    def one(j):
        r = sc.score_obj(j[1], obj=j[2])
        return None if r is None else (round(r["ratio"], 9), r["perfect"], r["size"])
    serial = [one(j) for j in jobs]
    order = list(range(len(jobs))) * args.rounds
    rnd.shuffle(order)
    with cf.ThreadPoolExecutor(args.threads) as ex:
        res = list(ex.map(lambda i: (i, one(jobs[i])), order))
    bad = [(jobs[i][0], serial[i], r) for i, r in res if r != serial[i]]
    print("scoretest: %d candidates, %d concurrent scorings on %d threads (%s): %d mismatches" % (
        len(jobs), len(res), args.threads, "unlocked" if args.unlocked else "locked", len(bad)))
    for a, x, y in bad[:5]:
        print("  0x%x serial %s concurrent %s" % (a, x, y))
    return 1 if bad else 0


NEG_CASES = [
    "{ m_a = 1; return; m_b = 2; }",
    "{ while (c) { m_a = 1; if (d) break; m_b = 2; } }",
    "{ m_a = 1; if (c) return; m_b = 2; }",
    "{ goto L; m_a = 1; L: m_b = 2; }",
    "{ delete p; *p = 0; }",
    "{ *p = 0; delete p; }",
    "{ m_a = 1.0f; m_b = 1.0f - m_a; }",
    "{ m_b = m_a * 2; m_a = 1; }",
    "{ x = Compute(); m_a = x; }",
    "{ m_a = 0; Call(); m_b = 1; }",
    "{ Call(); m_a = 0; }",
    "{ Call1(); Call2(); }",
    "{ *p = 3; p++; }",
    "{ p++; *p = 3; }",
    "{ m_a = 1; m_a = 2; }",
    "{ m_a = 1; m_b = m_a; }",
    "{ i++; m_a[i] = 1; }",
    "{ q->m_a = 1; r = p->m_a; }",
    "{ a[0] = 1; r = b[1]; }",
]


def cmd_negtest(args):
    """Mandatory negative cases for statement-moving passes (coordinator list, from the k1/k3/r3 reports):
    a move may raise the reccmp score while changing behaviour. None of these may be rewritten by
    stmt_move / stmt_move_far / reorder_stmts / temp_sink_move."""
    from permuter import passes as P
    prj = setup(args)
    tinfo = TI.TypeInfo([prj.src])
    rnd = random.Random(1)
    names = ("stmt_move", "stmt_move_far", "reorder_stmts", "temp_sink_move", "ctor_init_split")
    bad = 0
    for text in NEG_CASES:
        toks = S.tokenize(text)[0]
        loc = dict(m_a="int", m_b="int", c="int", d="int", x="int", p="ptr", q="ptr", r="int", i="int", a="ptr", b="ptr")
        for nm in names:
            fn = next(p for p in P.PASSES if p.name == nm).fn
            for _ in range(20):
                try:
                    out = fn(P.Ctx(toks, tinfo, rnd, loc))
                except Exception:  # pylint: disable=broad-except
                    out = None
                if out is not None:
                    bad += 1
                    print("FAIL %s rewrote: %s -> %s" % (nm, text, S.render(out)))
                    break
    # positive control: independent adjacent stores must be movable by stmt_move
    toks = S.tokenize("{ m_a = 1; m_b = 2; }")[0]
    fn = next(p for p in P.PASSES if p.name == "stmt_move").fn
    pos = any(fn(P.Ctx(toks, tinfo, rnd, dict(m_a="int", m_b="int"))) is not None for _ in range(10))
    print("negtest: %d cases x %d passes, %d violations; positive control %s" % (len(NEG_CASES), len(names), bad, "ok" if pos else "MISSING"))
    return 1 if bad or not pos else 0


def cmd_selftest6(args):
    """Unit cases for the tools24 tie-break passes (passes6.py / selftest6.py)."""
    from permuter import selftest6
    prj = setup(args)
    return selftest6.run(prj.src)


def cmd_selftest5(args):
    """Unit cases for the perm5 numbering passes (passes4.py / selftest5.py)."""
    from permuter import selftest5
    prj = setup(args)
    return selftest5.run(prj.src)


def cmd_selftest(args):
    """Parse every annotated function and apply each pass a few times: counts per pass."""
    from permuter import passes as P
    prj = setup(args)
    tinfo = TI.TypeInfo([prj.src])
    ann = S.annotation_index(prj.src)
    stats = {p.name: [0, 0, 0] for p in P.PASSES}
    nparse = nfail = 0
    errs = {}
    rng = random.Random(1)
    addrs = sorted(a for a, (p, k) in ann.items() if k == "FUNCTION")
    if args.limit:
        addrs = rng.sample(addrs, min(args.limit, len(addrs)))
    from permuter import helpers as H
    hcache = {}
    for a in addrs:
        try:
            loc = S.find_function(ann[a][0], a)
            if loc.path not in hcache:
                hcache[loc.path] = H.collect(prj, loc.path, tinfo.type_names)
            tinfo.helpers = hcache[loc.path]
            body = loc.toks[loc.body_lo:loc.body_hi + 1]
            P.Ctx(body, tinfo, rng)
            nparse += 1
        except Exception:  # pylint: disable=broad-except
            nfail += 1
            continue
        for p in P.PASSES:
            for _ in range(2):
                try:
                    out = p.fn(P.Ctx(body, tinfo, rng, allow_fp=args.fp, allow_unsafe=True))
                    stats[p.name][0 if out is not None else 1] += 1
                    if out is not None:
                        S.Parser(out, tinfo.type_names).block(0)  # result must still parse
                except Exception as ex:  # pylint: disable=broad-except
                    stats[p.name][2] += 1
                    import traceback
                    fr = traceback.extract_tb(ex.__traceback__)[-1]
                    errs.setdefault((p.name, type(ex).__name__, "%s:%d" % (os.path.basename(fr.filename), fr.lineno)), []).append(hex(a))
    print("functions parsed %d, failed %d" % (nparse, nfail))
    for k, (ok, ns, ex) in stats.items():
        print("  %-18s applied %6d  no-site %6d  errors %5d" % (k, ok, ns, ex))
    for (pn, en, where), fns in sorted(errs.items()):
        print("  ERR %-18s %s at %s x%d (e.g. %s)" % (pn, en, where, len(fns), fns[0]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("list")
    common(p)
    p.add_argument("--min", type=float, default=0.9)
    p.add_argument("--max-size", type=int, default=0)
    p.add_argument("--equiv", action="store_true", help="only EQUIVALENT in the latest notes/equiv_full*.json")
    p.add_argument("--top", type=int, default=30)
    p = sub.add_parser("run")
    common(p)
    search_flags(p)
    p.add_argument("addrs", nargs="+")
    p = sub.add_parser("batch")
    common(p)
    search_flags(p)
    p.add_argument("file", nargs="?")
    p.add_argument("--top", type=int, default=20)
    p.add_argument("--min", type=float, default=0.9)
    p.add_argument("--max-size", type=int, default=400)
    p.add_argument("--equiv", action="store_true")
    p = sub.add_parser("status")
    common(p)
    for nm in ("verify", "apply"):
        p = sub.add_parser(nm)
        common(p)
        p.add_argument("addr")
    p = sub.add_parser("calibrate")
    common(p)
    p.add_argument("addrs", nargs="*")
    p.add_argument("--sample", type=int, default=0)
    p.add_argument("--seed", type=int, default=1)
    p.add_argument("--verbose", action="store_true")
    p = sub.add_parser("selftest5")
    common(p)
    p = sub.add_parser("selftest6")
    common(p)
    p = sub.add_parser("negtest")
    common(p)
    p = sub.add_parser("scoretest")
    common(p)
    p.add_argument("--sample", type=int, default=40)
    p.add_argument("--threads", type=int, default=8)
    p.add_argument("--rounds", type=int, default=3)
    p.add_argument("--seed", type=int, default=1)
    p.add_argument("--unlocked", action="store_true")
    p = sub.add_parser("selftest")
    common(p)
    p.add_argument("--limit", type=int, default=0)
    p.add_argument("--fp", action="store_true")
    args = ap.parse_args()
    fn = {"list": cmd_list, "run": cmd_run, "batch": cmd_batch, "status": cmd_status, "verify": cmd_verify,
          "apply": cmd_apply, "calibrate": cmd_calibrate, "scoretest": cmd_scoretest, "negtest": cmd_negtest, "selftest5": cmd_selftest5, "selftest6": cmd_selftest6, "selftest": cmd_selftest}[args.cmd]
    sys.exit(fn(args) or 0)


if __name__ == "__main__":
    main()
