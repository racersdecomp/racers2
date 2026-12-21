"""Match PS2 functions (ps2db.json) to original PC functions (pcdb.json).

usage: python tools/ps2/ps2match.py [--name-anchors] [--holdout FRAC --seed N] [--out build/ps1/matches.json]
       python tools/ps2/ps2match.py --name-diff          # HIGH pairs whose PS2 name differs from ours
       python tools/ps2/ps2match.py --name-crosscheck    # our names the other evidence contradicts
       python tools/ps2/ps2match.py --slot-names         # PS2 names for our placeholder-named vtable slots

Stages (each pair records the stage and its evidence codes):
  N  (--name-anchors) name anchors: our current PC name `Class::Method` (from reccmp.json via pcdb) equals
     exactly one PS2 function and no other PC function has it. Added after S (strings win a conflict). This
     adds about 2400 anchors (fnm3: HIGH pairs 1691 -> 2700) and relies on our names being right: a pair of
     stage N only repeats what we already believe. --name-crosscheck tests the names themselves.
  S  string anchors: literals referenced by both (case-folded); weight 1/(|P|*|X|) per string,
     mutual best with margin.  __sinit_<file> only votes for file<->unit (not a name).
  U  file <-> unit table (PC units = notes/units.txt ranges) from the votes.
  V  vtable pairing (PS2 slots = words[2:], PC slots from ghidra vtables.csv): equal slot count, scored by
     already-matched slots and matched functions referencing both tables; then every slot pair is named.
  G  call-graph propagation: candidates are callees/callers of matched pairs; similarity score;
     mutual best with margin.
  O  order alignment: inside one file<->unit pair the functions are in the same order on both platforms
     (measured: 0 inversions apart from __sinit); DP alignment between consecutive matched pairs.
Similarity (sim): size ratio (calibrated on S anchors), shared strings / rare constants, matched call
neighbours, vtable references, `ret N` vs parameter count (penalty only).
--slot-names (implies --name-anchors) walks every paired PS2 <-> PC vtable and lists the slots whose PC
function has a placeholder name (FUN_/VTable/Body0x/unk) with the PS2 name of the same slot. Only the primary
table of a class is paired; secondary (multiple-inheritance) tables follow the base class's slot names.
--name-diff (implies --name-anchors) lists the HIGH pairs whose PS2 Class::Method differs from our name.
--name-crosscheck splits the name anchors into 5 folds, hides one fold at a time and reports every hidden
name where the other stages pair the PS2 function or the PC function with something else (band HIGH/MEDIUM):
the old name is then suspect (check the body; the recovery is not proof).
With --holdout, name anchors are hidden at the same FRAC and their recovery is reported as `name holdout`
(self-check: fnm3 measured 260/260 correct among recovered HIGH pairs).
--holdout hides a fraction of the S anchors (they still are not used as anchors) and reports how many of
them the other stages recover correctly, per band.
"""
import argparse, bisect, collections, json, math, os, random, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mwdemangle

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import lr2paths
SHARED = os.environ.get("LR2_SHARED") or lr2paths.SHARED
FOLDED = {0x4038d0, 0x403910, 0x403920, 0x403930, 0x4038e0, 0x40ec90}
FOURBYTE = re.compile(r"^(const )?(unsigned )?(int|long|float|char\*|.*[*&])$|^(const )?\w+(::\w+)*[*&]( const)?$|^(const )?(unsigned )?(int|long|float|bool|char|short)$")


def norm(s):
    return s.lower().replace("/", "\\")


class M:
    def __init__(self, a):
        self.a = a
        p = json.load(open(a.ps2))
        c = json.load(open(a.pc))
        self.P = {f["addr"]: f for f in p["funcs"]}
        self.X = {f["addr"]: f for f in c["funcs"]}
        self.pvt = p["vtables"]
        self.xvt = {int(k, 16): v for k, v in c["vtables"].items()}
        for f in self.P.values():
            f["pd"] = mwdemangle.parse_demangled(f["name"]) or {}
        self.units = []
        if not os.path.exists(os.path.join(SHARED, "notes", "units.txt")): raise SystemExit('ps2match.py: needs ' + os.path.join(SHARED, "notes", "units.txt") + ' (local notes data, not in the repo)')
        for ln in open(os.path.join(SHARED, "notes", "units.txt")):
            s, e = ln.split()[0].split("-")
            self.units.append((int(s, 16), int(e, 16)))
        self.ustarts = [u[0] for u in self.units]
        self.pgame = {a2 for a2, f in self.P.items() if f["file"].endswith(".cpp") and not f["name"].startswith("@")
                      and not f["file"].startswith("PS2")}
        self.xok = {a2 for a2, f in self.X.items() if not f["library"] and a2 not in FOLDED
                    and not f["name"].startswith("$")}
        self.mp, self.mx = {}, {}   # ps2 -> (pc, stage, evidence), pc -> ps2
        # rare-constant weights
        cnt = collections.Counter()
        for f in self.P.values():
            for k in {self.ckey(x[0]) for x in f["consts"]}:
                cnt[k] += 1
        for f in self.X.values():
            for k in {self.ckey(x[0]) for x in f["consts"]}:
                cnt[k] += 1
        self.cw = {k: (math.log(4000 / n) if n < 60 else 0) for k, n in cnt.items()}
        self.vtpair = {}  # ps2 class -> pc vtable addr

    @staticmethod
    def ckey(v):
        if v == 0 or v != v or abs(v) == float("inf"):
            return "0"
        return "%.5g" % v

    def unit_of(self, x):
        i = bisect.bisect_right(self.ustarts, x) - 1
        return i if i >= 0 and x < self.units[i][1] else None

    def accept(self, p, x, stage, ev):
        if p in self.mp or x in self.mx:
            return False
        self.mp[p] = (x, stage, ev)
        self.mx[x] = p
        return True

    # ---------------- S: strings
    # ---------------- N: names
    @staticmethod
    def name_key(n):
        return (n or "").split("(")[0].strip()

    @staticmethod
    def real_name(n):
        return "::" in n and not re.search(r"FUN_|VTable|unk|Unk|\$", n)

    def name_candidates(self):
        ps = collections.defaultdict(list)
        xs = collections.defaultdict(list)
        for p in self.pgame:
            ps[self.name_key(self.P[p]["name"])].append(p)
        for x in self.xok:
            n = self.name_key(self.X[x].get("name"))
            if self.real_name(n):
                xs[n].append(x)
        return sorted((ps[k][0], x[0]) for k, x in xs.items() if len(x) == 1 and len(ps.get(k, [])) == 1)

    def stage_names(self, hidden_names=(), holdout_frac=0.0, seed=1):
        rnd = random.Random(seed + 6)
        self.hidden_names = {}
        n = 0
        for p, x in self.name_candidates():
            if p in hidden_names or (holdout_frac and rnd.random() < holdout_frac):
                self.hidden_names[p] = x
                continue
            if self.accept(p, x, "N", "N1"):
                self.unit_votes[self.P[p]["file"]][self.unit_of(x)] += 0.2
                n += 1
        return n

    def stage_strings(self, holdout_frac=0.0, seed=1):
        ps = collections.defaultdict(set)
        xs = collections.defaultdict(set)
        for a2 in self.pgame:
            for s in self.P[a2]["strings"]:
                ps[norm(s)].add(a2)
        for a2 in self.xok:
            for s in self.X[a2]["strings"]:
                xs[norm(s)].add(a2)
        w = collections.defaultdict(float)
        n = collections.Counter()
        self.unit_votes = collections.defaultdict(collections.Counter)
        for s in set(ps) & set(xs):
            P_, X_ = ps[s], xs[s]
            for p in P_:
                if self.P[p]["name"].startswith("__sinit_"):
                    for x in X_:
                        self.unit_votes[self.P[p]["file"]][self.unit_of(x)] += 1.0 / len(X_)
            P_ = {p for p in P_ if not self.P[p]["name"].startswith("__sinit_")}
            if not P_ or len(P_) * len(X_) > 6:
                continue
            for p in P_:
                for x in X_:
                    w[(p, x)] += 1.0 / (len(P_) * len(X_))
                    n[(p, x)] += 1
        bp = collections.defaultdict(list)
        bx = collections.defaultdict(list)
        for (p, x), v in w.items():
            bp[p].append((v, x))
            bx[x].append((v, p))
        anchors = []
        for p, l in bp.items():
            l.sort(reverse=True)
            v, x = l[0]
            v2 = l[1][0] if len(l) > 1 else 0
            lx = sorted(bx[x], reverse=True)
            if lx[0][1] != p or (len(lx) > 1 and lx[1][0] * 2 > v):
                continue
            if v >= 0.99 and v >= 2 * v2:
                anchors.append((p, x, v, n[(p, x)]))
        rnd = random.Random(seed)
        self.hidden = {}
        for p, x, v, k in anchors:
            if holdout_frac and rnd.random() < holdout_frac:
                self.hidden[p] = x
                # blind the other stages to the strings of hidden pairs
                self.P[p]["strings"] = []
                self.X[x]["strings"] = []
                continue
            self.accept(p, x, "S", "S%d" % k)
        for p, (x, st, ev) in self.mp.items():
            self.unit_votes[self.P[p]["file"]][self.unit_of(x)] += 1
        return len(anchors)

    # ---------------- U: file <-> unit
    def stage_units(self):
        self.file_unit, self.unit_file = {}, {}
        allv = collections.defaultdict(collections.Counter)
        for f, c in self.unit_votes.items():
            for u, v in c.items():
                if u is not None:
                    allv[u][f] += v
        share = collections.defaultdict(list)
        for f, c in self.unit_votes.items():
            c = {u: v for u, v in c.items() if u is not None}
            if not c:
                continue
            u, v = max(c.items(), key=lambda t: t[1])
            tot = sum(c.values())
            if v >= 0.7 * tot and v >= 1:
                share[u].append(f)
        # a units.txt range can hold several original files (units without the maths header are not split
        # there): order the files by their matched PC addresses and split the range between them
        self.file_rng = {}
        for u, fs in share.items():
            s0, e0 = self.units[u]
            if len(fs) == 1:
                self.file_unit[fs[0]] = u
                self.file_rng[fs[0]] = (s0, e0)
                continue
            spans = []
            for f in fs:
                xs = sorted(x for p, (x, st, ev) in self.mp.items() if self.P[p]["file"] == f and s0 <= x < e0
                            and self.P[p].get("bind") != "multidef")
                if xs:
                    spans.append((xs[len(xs) // 2], xs[0], xs[-1], f))
            spans.sort()
            for k, (med, lo, hi, f) in enumerate(spans):
                a = s0 if k == 0 else spans[k - 1][2] + 1
                b = e0 if k == len(spans) - 1 else spans[k + 1][1]
                if a < b:
                    self.file_unit[f] = u
                    self.file_rng[f] = (a, b)

    def in_file(self, f, x):
        r = self.file_rng.get(f)
        return r is None or r[0] <= x < r[1]

    def refresh_units(self):
        self.unit_votes = collections.defaultdict(collections.Counter, self.unit_votes)
        votes = collections.defaultdict(collections.Counter)
        for f, c in self.unit_votes.items():
            votes[f].update(c)
        for p, (x, st, ev) in self.mp.items():
            if self.P[p].get("bind") != "multidef":
                votes[self.P[p]["file"]][self.unit_of(x)] += 1
        self.unit_votes = votes
        self.stage_units()

    # ---------------- similarity
    def calibrate(self):
        r = [math.log(self.P[p]["size"] / max(self.X[x]["size"], 1)) for p, (x, st, ev) in self.mp.items()]
        r.sort()
        self.mu = r[len(r) // 2]
        q1, q3 = r[len(r) // 4], r[3 * len(r) // 4]
        self.sigma = max((q3 - q1) / 1.35, 0.15)
        return self.mu, self.sigma

    def param_penalty(self, p, x):
        pd = self.P[p]["pd"]
        rn = self.X[x].get("retn")
        if not pd or rn is None or pd.get("params") is None:
            return 0
        params = pd["params"]
        if any(t == "..." for t in params):
            return 0
        if not all(FOURBYTE.match(t.strip()) for t in params):
            return 0
        exp = 4 * len(params)
        if pd.get("cls") and rn == exp:
            return 1.0
        if pd.get("cls") is None and rn == 0:
            return 0.3
        if pd.get("cls") and rn == 0 and exp == 0:
            return 0.3
        if pd.get("cls") and rn == 0:  # possibly static member (cdecl)
            return -0.7
        return -2.5

    def sim(self, p, x, detail=False):
        fp, fx = self.P[p], self.X[x]
        ev = []
        r = math.log(fp["size"] / max(fx["size"], 1)) - self.mu
        z = r / self.sigma
        s = max(1.0 - 0.5 * z * z, -4.0)
        sp, sx = {norm(t) for t in fp["strings"]}, {norm(t) for t in fx["strings"]}
        sh = len(sp & sx)
        if sh:
            s += 3 * sh
            ev.append("S%d" % sh)
        elif sp and sx:
            s -= 2
        cp, cx = {self.ckey(t[0]) for t in fp["consts"]}, {self.ckey(t[0]) for t in fx["consts"]}
        kw = sum(self.cw.get(k, 0) for k in cp & cx)
        if kw:
            s += min(kw, 8) * 0.5
            ev.append("K%.0f" % kw)
        # call neighbours
        xc = set(fx["callees"])
        xr = set(fx["callers"])
        ag = sum(1 for c in set(fp["callees"]) if c in self.mp and self.mp[c][0] in xc)
        ag += sum(1 for c in set(fp["callers"]) if c in self.mp and self.mp[c][0] in xr)
        if ag:
            s += 2.0 * ag
            ev.append("C%d" % ag)
        # callee count shape
        np_, nx = len(set(fp["callees"])), len(xc)
        s -= 0.15 * abs(np_ - nx)
        # vtable refs
        vt = sum(1 for v in fp["vtables"] if self.vtpair.get(v[:-6] if v.endswith("::__vt") else v) in fx["vtables"])
        if vt:
            s += 4 * vt
            ev.append("T%d" % vt)
        pp = self.param_penalty(p, x)
        s += pp
        if pp < 0:
            ev.append("A!")
        return (s, ev) if detail else s

    # ---------------- V: vtables
    def stage_vtables(self):
        xvts = collections.defaultdict(list)
        for xa, v in self.xvt.items():
            if any(self.X.get(s, {}).get("library") for s in v["slots"]):
                continue  # DirectShow / CRT classes have no PS2 counterpart
            xvts[len(v["slots"])].append(xa)
        # functions referencing a vtable (ctors/dtors)
        pref = collections.defaultdict(set)
        for a2 in self.pgame:
            for v in self.P[a2]["vtables"]:
                pref[v[:-6] if v.endswith("::__vt") else v].add(a2)
        xref = collections.defaultdict(set)
        for a2, f in self.X.items():
            for v in f["vtables"]:
                xref[v].add(a2)
        # factory registrations: a PC static initialiser that references the class-name string and the
        # factory's vtable  <->  PS2 cRegister<Name>
        nref = collections.Counter(v for a2, f in self.X.items() if f["name"].startswith("$") for v in set(f["vtables"]))
        factory_x = collections.defaultdict(set)
        for a2, f in self.X.items():
            if f["name"].startswith("$") and f["strings"]:
                for s in f["strings"]:
                    for v in f["vtables"]:
                        if nref[v] <= 2:
                            factory_x[s.lower()].add(v)
        cand = []
        for cls, v in self.pvt.items():
            slots = v["slots"][2:]
            if not slots:
                continue
            for xa in xvts.get(len(slots), []):
                ws = self.xvt[xa]["slots"]
                agree = dis = 0
                for a2, b in zip(slots, ws):
                    if a2 is None or a2 not in self.mp:
                        continue
                    if self.mp[a2][0] == b:
                        agree += 1
                    elif b not in FOLDED:
                        dis += 1
                rf = sum(1 for a2 in pref.get(cls, ()) if a2 in self.mp and self.mp[a2][0] in xref.get(xa, ()))
                # unit agreement of the table's referencing functions
                ux = {self.unit_of(a2) for a2 in xref.get(xa, ())}
                fu = self.file_unit.get(v["file"])
                uni = 1 if fu is not None and fu in ux else 0
                fac = 0
                if cls.startswith("cRegister"):
                    k = cls[len("cRegister"):].lower()
                    if xa in factory_x.get(k, ()) or xa in factory_x.get("c" + k, ()):
                        fac = 1
                score = agree + 3 * rf + 2 * uni - 2 * dis + 6 * fac
                if score > 0:
                    cand.append((score, cls, xa, agree, rf, uni, dis))
        cand.sort(reverse=True)
        byc = collections.defaultdict(list)
        byx = collections.defaultdict(list)
        for t in cand:
            byc[t[1]].append(t)
            byx[t[2]].append(t)
        self.vtinfo = {}
        for t in cand:
            score, cls, xa = t[0], t[1], t[2]
            if cls in self.vtpair or xa in self.vtpair.values():
                continue
            c2 = [u for u in byc[cls] if u[2] != xa]
            x2 = [u for u in byx[xa] if u[1] != cls]
            sec = max([u[0] for u in c2 + x2] or [0])
            if score >= 2 and score >= sec + 2:
                self.vtpair[cls] = xa
                self.vtinfo[cls] = t
        # name every slot
        votes = collections.defaultdict(collections.Counter)
        for cls, xa in self.vtpair.items():
            for i, (a2, b) in enumerate(zip(self.pvt[cls]["slots"][2:], self.xvt[xa]["slots"])):
                if a2 is None or a2 not in self.pgame or b in FOLDED or b not in self.xok:
                    continue
                votes[a2][b] += 1
        n = 0
        for a2, c in votes.items():
            if a2 in self.mp:
                continue
            (b, k), = c.most_common(1)
            if len(c) == 1 and b not in self.mx:
                cls = self.P[a2]["pd"].get("cls")
                if self.accept(a2, b, "V", "V%d" % k):
                    n += 1
        return len(self.vtpair), n

    # ---------------- G: call graph
    def stage_graph(self, thr=3.0, margin=1.5):
        cand = collections.defaultdict(set)
        for p, (x, st, ev) in list(self.mp.items()):
            fp, fx = self.P[p], self.X[x]
            pc_ = [c for c in set(fp["callees"]) if c in self.pgame and c not in self.mp]
            xc_ = [c for c in set(fx["callees"]) if c in self.xok and c not in self.mx]
            for a2 in pc_:
                cand[a2].update(xc_)
            pr = [c for c in set(fp["callers"]) if c in self.pgame and c not in self.mp]
            xr = [c for c in set(fx["callers"]) if c in self.xok and c not in self.mx]
            for a2 in pr:
                cand[a2].update(xr)
        best = {}
        for p, xs in cand.items():
            sc = sorted(((self.sim(p, x), x) for x in xs), reverse=True)
            if not sc:
                continue
            s1, x1 = sc[0]
            s2 = sc[1][0] if len(sc) > 1 else -9
            if s1 >= thr and s1 - s2 >= margin:
                best[p] = (s1, x1)
        byx = collections.defaultdict(list)
        for p, (s, x) in best.items():
            byx[x].append((s, p))
        n = 0
        for x, l in byx.items():
            l.sort(reverse=True)
            if len(l) > 1 and l[0][0] - l[1][0] < margin:
                continue
            s, p = l[0]
            # unit consistency: a non-multidef function must land in its file's unit when known
            if not self.unit_ok(p, x):
                continue
            _, ev = self.sim(p, x, True)
            if self.accept(p, x, "G", " ".join(ev)):
                n += 1
        return n

    def unit_ok(self, p, x):
        if self.P[p].get("bind") == "multidef":
            return True
        return self.in_file(self.P[p]["file"], x)

    # ---------------- O: order alignment
    def stage_order(self, thr=1.0):
        n = 0
        for f, u in self.file_unit.items():
            ps = sorted(a2 for a2 in self.pgame if self.P[a2]["file"] == f and self.P[a2].get("bind") != "multidef"
                        and not self.P[a2]["name"].startswith("__sinit_"))
            s0, e0 = self.file_rng[f]
            xs = sorted(a2 for a2 in self.xok if s0 <= a2 < e0)
            # anchors: matched pairs inside this file/unit, monotone subsequence
            anc = [(i, xs.index(self.mp[p][0])) for i, p in enumerate(ps)
                   if p in self.mp and self.mp[p][0] in xs]
            anc = longest_increasing(anc)
            bounds = [(-1, -1)] + anc + [(len(ps), len(xs))]
            for (i0, j0), (i1, j1) in zip(bounds, bounds[1:]):
                P_ = [p for p in ps[i0 + 1:i1] if p not in self.mp]
                X_ = [x for x in xs[j0 + 1:j1] if x not in self.mx]
                if not P_ or not X_:
                    continue
                for p, x, s in align(P_, X_, lambda p, x: self.sim(p, x) - thr):
                    _, ev = self.sim(p, x, True)
                    exact = len(P_) == len(X_)
                    if self.accept(p, x, "O", " ".join(ev + ["O%d/%d" % (len(P_), len(X_))])):
                        n += 1
        return n


def inline_mismatch(ps2name, pcname):
    """True when a PS2 inline copy (multidef) sits on a PC function with another class or method name: the
    pattern of the wrong pairs son284/son285 found (the PC body is an override, a sibling class, an ICF fold
    or another function around the inline). A class's own destructor <-> `scalar deleting destructor' is not one."""
    ca, _, ma = M.name_key(ps2name).rpartition("::")
    cb, _, mb = M.name_key(pcname).rpartition("::")
    if ca != cb:
        return True
    if ma.startswith("~") and "deleting destructor" in mb:
        return False
    return ma != mb and M.real_name(M.name_key(pcname))


def apply_bad_pairs(m, res):
    """Honour badpairs.tsv on the finished table (after matching, so no other pair moves): drop the listed
    pairs (every pair of the address when the row names no wrong PS2 function) and write the true pair.
    A row whose 4th column is "=" CONFIRMS the pair with the named PS2 function instead (kept, band HIGH)."""
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), "badpairs.tsv")
    if not os.path.exists(p):
        return res
    byname = collections.defaultdict(list)
    for a2 in m.pgame:
        byname[m.name_key(m.P[a2]["name"])].append(a2)
    for l in open(p):
        if not l.startswith("0x"):
            continue
        r = l.rstrip("\n").split("\t")
        x = int(r[0], 16)
        if len(r) > 3 and r[3] == "=":
            # confirmed pair under another name of ours (hand-checked): keep the listed PS2 function, band HIGH
            for a2 in [a2 for a2, v in res.items() if v[0] == x]:
                if m.name_key(m.P[a2]["name"]) == r[2]:
                    res[a2] = (x, "T", "T1", "HIGH", res[a2][4])
            continue
        for a2 in [a2 for a2, v in res.items() if v[0] == x]:
            if len(r) < 3 or m.name_key(m.P[a2]["name"]) == r[2]:
                del res[a2]
        true = byname.get(r[3], ()) if len(r) > 3 else ()
        if len(true) == 1 and x in m.X:
            for a2 in [a2 for a2, v in res.items() if v[0] == x]:
                del res[a2]
            res[true[0]] = (x, "T", "T1", "HIGH", round(m.sim(true[0], x), 1))
    return res


def bad_pairs():
    """PC addresses (ints) whose pairing is known wrong (tools/ps2/badpairs.tsv)."""
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), "badpairs.tsv")
    if not os.path.exists(p):
        return set()
    return {int(l.split("\t")[0], 16) for l in open(p)
            if l.startswith("0x") and l.rstrip("\n").split("\t")[3:4] != ["="]}


def finalize(m):
    """Recompute evidence for every pair with the final state; assign bands (defined before measuring):
    HIGH   = unique-string anchor, or >= 2 independent evidence kinds, or >= 3 matched call neighbours;
             and no parameter-count contradiction
    MEDIUM = exactly one non-order evidence kind (strings, calls, vtable slot / vtable ref, rare constants)
    LOW    = order + size only, or HIGH/MEDIUM with a parameter-count contradiction (demoted one band),
             or a PS2 multidef (inline copy) on a PC function of another class / method name (M!)
    badpairs.tsv is applied last (apply_bad_pairs; stage T = its hand-checked true pair).
    """
    # vtable slot agreement for every pair
    vslot = collections.defaultdict(set)
    for cls, xa in m.vtpair.items():
        for i, (a2, b) in enumerate(zip(m.pvt[cls]["slots"][2:], m.xvt[xa]["slots"])):
            if a2 is not None and m.mp.get(a2, (None,))[0] == b:
                vslot[a2].add("%s:%d" % (cls, i))
    # order consistency per file/unit
    inorder = set()
    for f, u in m.file_unit.items():
        s0, e0 = m.file_rng[f]
        l = sorted((p, x) for p, (x, st, ev) in m.mp.items()
                   if m.P[p]["file"] == f and s0 <= x < e0 and m.P[p].get("bind") != "multidef"
                   and not m.P[p]["name"].startswith("__sinit_"))
        for p, x in longest_increasing([(p, x) for p, x in l]):
            inorder.add(p)
    res = {}
    for p, (x, st, ev) in m.mp.items():
        s, evl = m.sim(p, x, True)
        kinds = set()
        codes = []
        for e in evl:
            k = e[0]
            if k == "S":
                kinds.add("S")
            elif k == "C":
                kinds.add("C")
            elif k == "T":
                kinds.add("T")
            elif k == "K" and float(e[1:]) >= 3:
                kinds.add("K")
            codes.append(e)
        if p in vslot:
            kinds.add("V")
            codes.append("V%d" % len(vslot[p]))
        if p in inorder:
            codes.append("O")
        ncall = max([int(e[1:]) for e in evl if e.startswith("C")] or [0])
        contra = "A!" in evl
        if st == "N":
            codes.insert(0, "N1")
        if st in ("S", "N") or len(kinds) >= 2 or ncall >= 3:
            band = 3
        elif kinds:
            band = 2
        else:
            band = 1
        if contra:
            band = max(1, band - 1)
        if m.P[p].get("bind") != "multidef" and m.file_unit.get(m.P[p]["file"]) is not None \
                and p not in inorder and band > 1:
            band -= 1
            codes.append("X!")  # out of order in its file/unit
        if st != "S" and m.P[p].get("bind") == "multidef" and inline_mismatch(m.P[p]["name"], m.X[x].get("name") or ""):
            band = 1
            codes.append("M!")  # PS2 inline copy on a differently named PC function
        res[p] = (x, st, " ".join(codes), {3: "HIGH", 2: "MEDIUM", 1: "LOW"}[band], round(s, 1))
    return apply_bad_pairs(m, res)


def longest_increasing(pairs):
    """pairs sorted by i; keep the longest subsequence increasing in j."""
    if not pairs:
        return []
    import bisect as b
    tails, idx, prev = [], [], [-1] * len(pairs)
    for k, (i, j) in enumerate(pairs):
        pos = b.bisect_left(tails, j)
        if pos == len(tails):
            tails.append(j)
            idx.append(k)
        else:
            tails[pos] = j
            idx[pos] = k
        prev[k] = idx[pos - 1] if pos else -1
    out, k = [], idx[-1]
    while k >= 0:
        out.append(pairs[k])
        k = prev[k]
    return out[::-1]


def align(P_, X_, score):
    n, m = len(P_), len(X_)
    if n * m > 40000:
        return []
    S = [[score(p, x) for x in X_] for p in P_]
    D = [[0.0] * (m + 1) for _ in range(n + 1)]
    for i in range(1, n + 1):
        for j in range(1, m + 1):
            D[i][j] = max(D[i - 1][j], D[i][j - 1], D[i - 1][j - 1] + S[i - 1][j - 1] if S[i - 1][j - 1] > 0 else -1e9)
    out = []
    i, j = n, m
    while i > 0 and j > 0:
        if S[i - 1][j - 1] > 0 and D[i][j] == D[i - 1][j - 1] + S[i - 1][j - 1]:
            out.append((P_[i - 1], X_[j - 1], S[i - 1][j - 1]))
            i, j = i - 1, j - 1
        elif D[i][j] == D[i - 1][j]:
            i -= 1
        else:
            j -= 1
    return out[::-1]


def run(a, hidden_names=()):
    m = M(a)
    log = []
    na = m.stage_strings(a.holdout, a.seed)
    log.append("S anchors %d (hidden %d)" % (na, len(m.hidden)))
    m.hidden_names = {}
    if a.name_anchors:
        nn = m.stage_names(hidden_names, a.holdout, a.seed)
        log.append("N name anchors %d (hidden %d)" % (nn, len(m.hidden_names)))
    m.stage_units()
    log.append("U file<->unit %d" % len(m.file_unit))
    log.append("calibration mu %.3f sigma %.3f" % m.calibrate())
    for it in range(4):
        nv = m.stage_vtables()
        ng = m.stage_graph()
        m.refresh_units()
        no = m.stage_order()
        m.refresh_units()
        log.append("iter %d: vtables %d (+%d slots) graph +%d order +%d units %d total %d"
                   % (it, nv[0], nv[1], ng, no, len(m.file_unit), len(m.mp)))
    return m, log


def recovery(m, fin, hidden, verbose):
    res = collections.Counter()
    for p, x in hidden.items():
        if p not in m.mp or p not in fin:
            res["unrecovered"] += 1
        else:
            res[(fin[p][3], fin[p][0] == x)] += 1
            if fin[p][0] != x and verbose:
                print("  WRONG %x %s -> %x %s (true %x %s) %s" % (p, m.P[p]["name"][:50], fin[p][0],
                      m.X[fin[p][0]]["name"][:40], x, m.X[x]["name"][:40], fin[p][1:]))
    return sorted(res.items(), key=str)


def name_diff(m, fin):
    """HIGH pairs whose PS2 Class::Method is not our name (stage N pairs agree by construction)."""
    for p, (x, st, ev, b, s) in sorted(fin.items(), key=lambda t: t[1][0]):
        if b != "HIGH" or st == "N":
            continue
        ps2, ours = m.name_key(m.P[p]["name"]), m.name_key(m.X[x].get("name"))
        if ps2 != ours:
            print("%x\t%s\t%s\t%s\t%s %s\t%s" % (x, ours, m.P[p]["name"], m.P[p]["file"], st, ev, m.P[p].get("bind")))


def slot_names(m):
    for cls, xa in sorted(m.vtpair.items()):
        for i, (a2, b) in enumerate(zip(m.pvt[cls]["slots"][2:], m.xvt[xa]["slots"])):
            if a2 is None or a2 not in m.P or b not in m.X:
                continue
            ours = m.name_key(m.X[b].get("name"))
            if re.search(r"FUN_|VTable|Body0x|unk|Unk", ours) and b not in FOLDED:
                print("%x\t%s\t+%02x\t%s\tvt %s@%x" % (b, ours, i * 4, m.P[a2]["name"], cls, xa))


def name_crosscheck(a):
    a.name_anchors = True
    m = M(a)
    cands = m.name_candidates()
    random.Random(a.seed).shuffle(cands)
    seen = {}
    for k in range(5):
        fold = dict(cands[k::5])
        m, _ = run(a, set(fold))
        fin = finalize(m)
        for p, x in m.hidden_names.items():
            got = fin.get(p)
            if got and got[0] != x and got[3] != "LOW":
                seen[x] = "%x\t%s\tPS2 function paired with %x %s\t%s %s %s" % (
                    x, m.name_key(m.X[x]["name"]), got[0], m.X[got[0]].get("name"), got[3], got[1], got[2])
            q = m.mx.get(x)
            if q is not None and q != p and fin[q][3] != "LOW":
                seen[x] = "%x\t%s\tPC function paired with %s\t%s %s %s" % (
                    x, m.name_key(m.X[x]["name"]), m.P[q]["name"], fin[q][3], fin[q][1], fin[q][2])
    for x in sorted(seen):
        print(seen[x])
    print("suspect names: %d of %d name anchors" % (len(seen), len(cands)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ps2", default="build/ps1/ps2db.json")
    ap.add_argument("--pc", default="build/ps1/pcdb.json")
    ap.add_argument("--out", default="build/ps1/matches.json")
    ap.add_argument("--holdout", type=float, default=0.0)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--name-anchors", action="store_true", help="seed with our current Class::Method names")
    ap.add_argument("--name-diff", action="store_true")
    ap.add_argument("--name-crosscheck", action="store_true")
    ap.add_argument("--slot-names", action="store_true")
    ap.add_argument("-v", "--verbose", action="store_true")
    a = ap.parse_args()
    if a.name_crosscheck:
        return name_crosscheck(a)
    a.name_anchors |= a.name_diff or a.slot_names
    m, log = run(a)
    for l in log:
        print(l)
    fin = finalize(m)
    bands = collections.Counter(v[3] for v in fin.values())
    print("bands:", dict(bands))
    if a.name_diff:
        return name_diff(m, fin)
    if a.slot_names:
        return slot_names(m)
    if a.holdout:
        print("holdout:", recovery(m, fin, m.hidden, a.verbose))
        if a.name_anchors:
            print("name holdout:", recovery(m, fin, m.hidden_names, a.verbose))
        return
    out = dict(pairs=[dict(ps2=p, pc=x, stage=st, ev=ev, band=b, sim=s)
                      for p, (x, st, ev, b, s) in sorted(fin.items())],
               file_unit={f: "%x-%x" % m.file_rng[f] for f in m.file_unit},
               vtpair={c: "%x" % x for c, x in m.vtpair.items()},
               vtinfo={c: list(t) for c, t in m.vtinfo.items()},
               log=log, mu=m.mu, sigma=m.sigma)
    json.dump(out, open(a.out, "w"), indent=0)


if __name__ == "__main__":
    main()
