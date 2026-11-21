#!/usr/bin/env python
"""stylecensus.py - measured source-style census of the matched corpus, per unit, and a deviation list (cx16).

usage: python tools/stylecensus.py [--out FILE.md] [--tsv FILE.tsv] [--min-n 8] [--min-share 0.85] [--top N]
       python tools/stylecensus.py --fn 0xADDR          # the votes of one function + its unit's norms
       python tools/stylecensus.py --unit foo.cpp       # one unit's table
       python tools/stylecensus.py --selftest

What it does:
  * reads every `// FUNCTION: LEGORACERS2 0xADDR` body in src/*.cpp and src/*.h (comments and strings stripped);
  * scores come from the newest reccmp.json (notes/ of the shared checkout or build/, the way tools/worklist.py picks it);
  * EVIDENCE = functions at exactly 100% (matching == 1.0, not "effective"), minus any function that carries a
    `// match-only` device (in its body or in the comment block right above it);
    OPEN = functions below 100% that are not effective matches (100%*);
  * each style CHOICE (table CHOICES below) gives a function one vote, A or B, or none when the choice does not apply.
    Votes are per FUNCTION, never per site, so one large function cannot make a norm by itself;
  * norm of a choice in a unit = the majority form when the unit has >= --min-n voting evidence functions and the
    majority share is >= --min-share. No unit norm -> the class norm, then the side norm (game < 0x49a600 <= engine),
    each with the same thresholds. The level that supplied the norm is printed;
  * DEVIATION = an open function whose vote is the other form than its norm. Ranked by level (unit first), norm share,
    then the choice's code weight (CHOICES: 2 = known to change VC6 output, 1 = likely, 0 = context only: either the
    form never changes code (rule book N) or the original's instructions dictate it (`cmp x, 1`, fdiv, a jump table's
    default, a count-down loop), so it is measured but never listed as a deviation).
Outputs: markdown tables (--out, default stdout). The deviation rows go to a tsv only on request: --tsv FILE, or
--shared-tsv for notes/style_deviations.tsv in the shared checkout, which `tools/worklist.py --why` reads for its
`style` lines. Rows whose conforming form was already scored are listed in tools/stylecensus_tested.tsv (addr, choice,
before, after, result): they sink to the end of the list and carry the result. Add a line there when you test a row.
Limits: a text census. It cannot see types (bit fields, struct copies of unknown types) and it does not know which of
our matched functions were steered by the choice: a form that never changes code only records OUR habit (rule book
section N). See notes/style_census.md for the validation of the list.
"""
import argparse
import collections
import glob
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
WT = os.path.dirname(HERE)
GAME_END = 0x49a600

# id, title, form A, form B, weight, how to conform to A, how to conform to B
CHOICES = [
    ("exit", "non-void with a branch: ONE return statement (A) vs several (B)", "one return", "several returns", 2,
     "one exit: result variable / last statement is the shared return (S14, G37)", "a `return` per arm (reverse G37)"),
    ("vexit", "void with a branch: no early `return;` (A) vs early `return;` (B)", "no early return", "early return", 1,
     "nest the work in the if, no early `return;`", "guard with an early `return;`"),
    ("guard", "first statement is a guard `if (..) return` (A) vs body wrapped in one if (B)", "guard-return", "wrapped if", 1,
     "`if (!cond) return ..;` first, then the work unnested", "wrap the work in `if (cond) { .. }`"),
    ("ctrscope", "for counter declared in the for-init (A) vs before the loop (B)", "for (int i", "declared before", 2,
     "`for (int i = 0; ..)` (G39)", "declare the counter at the top, `for (i = 0; ..)`"),
    ("ctrscope1", "same, functions with exactly ONE for loop", "for (int i", "declared before", 2,
     "`for (int i = 0; ..)` (G39)", "declare the counter at the top, `for (i = 0; ..)`"),
    ("loopkind", "loops: only `for` (A) vs has while / do-while (B)", "for only", "while/do", 1,
     "write the loop as an indexed `for` (LS1)", "write it as while / do-while"),
    ("dowhile", "non-for loops: while (A) vs do-while (B)", "while", "do-while", 2,
     "`while (cond) { }`", "`do { } while (cond);`"),
    ("countdir", "for step: counts up (A) vs counts down (B)", "i++", "i--", 0,
     "count up `for (i = 0; i < n; i++)`", "count down `for (i = n; i != 0; i--)`"),
    ("bound", "for bound: member/global spelled in the condition (A) vs a local/param copy (B)", "member bound", "local bound", 2,
     "compare against the member in the condition (LS14)", "copy the bound into a local before the loop"),
    ("ctrtype", "for counter type: int (A) vs unsigned (B)", "int", "unsigned", 2,
     "`int` counter", "`unsigned` counter"),
    ("preinc", "increment statements: post `i++` (A) vs pre `++i` (B)", "i++", "++i", 0,
     "post-increment", "pre-increment"),
    ("reload", "member VALUE read 2+ times: spelled at each use (A) vs cached in a local (B)", "re-read member", "cached local", 2,
     "spell the member at each use, drop the local (S13, K15)", "name a local for the member value (rule L)"),
    ("alias", "member array / element ADDRESS: spelled `m_a[i].x` 3+ times (A) vs a pointer local (B)", "spelled element", "pointer local", 2,
     "spell `m_a[i]` at each use, drop the alias local (X35)", "name an element / base pointer local (A4 a)"),
    ("chain", "call through `g->m_a->F()` / `m_a->m_b->F()`: chained (A) vs first link in a local (B)", "chained", "link local", 1,
     "write the chain in the call", "pointer local for the object, then call (A4 e)"),
    ("ternary", "two-way value select: if/else assigning one lvalue (A) vs ternary (B)", "if/else assign", "ternary", 2,
     "`if (c) x = a; else x = b;` (S15)", "`x = c ? a : b;` (A8 iii)"),
    ("compound", "float/vector update: `x += y` (A) vs `x = x + y` (B)", "compound", "spelled out", 1,
     "compound assignment", "spelled-out `x = x + y`"),
    ("cmp1", "boolean tests: plain / `!= 0` only (A) vs has `== 1` (B)", "truthy", "== 1", 0,
     "test truthiness (`if (f())`)", "test `== 1`"),
    ("negtest", "zero tests: `!x` (A) vs `x == 0` (B)", "!x", "x == 0", 0,
     "`!x`", "`x == 0`"),
    ("decltop", "locals: all declared before the first statement (A) vs declared at first use (B)", "top", "at first use", 1,
     "declare locals at the top of the function", "declare each local where it is first assigned (A9)"),
    ("declinit", "locals: declared with an initialiser (A) vs bare `T x;` then assigned (B)", "initialised", "bare", 1,
     "initialise in the declaration", "bare declaration, assign later"),
    ("memberwise", "3 components moved: one struct copy / operator (A) vs member-wise x, y, z (B)", "struct copy", "member-wise", 2,
     "copy / update the vector as one struct (A5)", "member-wise stores in the original's order"),
    ("fconst", "float constants: literals only (A) vs named g_/c_/k_ constants (B)", "literal", "named const", 2,
     "float literal (X2, D2)", "the unit's named constant (D18-D21)"),
    ("fdiv", "scale by constant: `* 0.5f` (A) vs `/ 2.0f` (B)", "multiply", "divide", 0,
     "multiply by the reciprocal literal", "divide by the literal"),
    ("swdefault", "switch: no default (A) vs default (B)", "no default", "default", 0,
     "no `default:` (LS7)", "add the `default:` arm"),
    ("goto", "has a branch: no goto (A) vs goto (B)", "no goto", "goto", 0,
     "structured flow, duplicate the tail", "goto form"),
    ("thisptr", "explicit `this->` (B) vs bare member (A)", "bare", "this->", 0,
     "bare member names", "`this->`"),
]
CID = [c[0] for c in CHOICES]
CH = {c[0]: c for c in CHOICES}

LABEL = re.compile(r"^(?!case\b|default\b|public\b|private\b|protected\b)[A-Za-z_]\w*\s*:(?!:)\s*")
KW = {"return", "delete", "goto", "else", "case", "new", "sizeof", "typedef", "throw", "break", "continue", "if", "for",
      "while", "do", "switch", "default", "static", "struct", "class", "enum", "__asm", "extern", "using", "operator"}
MEMBER = r"(?:\bthis->)?(?:\b[A-Za-z_]\w*(?:->|\.))*\bm_\w+"
DECL = re.compile(r"^(?:const\s+)?((?:unsigned\s+|signed\s+)?[A-Za-z_][\w:]*)((?:\s*\*+\s*|\s*&\s*|\s+))([A-Za-z_]\w*)\s*(=(?!=)|$|\[|\()")


def shared_root():
    r = os.environ.get("LR2_SHARED")
    if r:
        return r
    try:
        c = subprocess.check_output(["git", "rev-parse", "--git-common-dir"], cwd=HERE, text=True).strip()
        return os.path.dirname(os.path.abspath(os.path.join(HERE, c)))
    except (OSError, subprocess.CalledProcessError):
        return WT


def load_scores(paths):
    paths = [p for p in paths if os.path.exists(p)]
    if not paths:
        sys.exit("stylecensus: no reccmp.json (run tools/cmp.sh)")
    p = max(paths, key=os.path.getmtime)
    out = {}
    for e in json.load(open(p, encoding="utf-8"))["data"]:
        out[int(e["address"], 16)] = (e.get("matching", 0.0), bool(e.get("effective")), e.get("name", ""))
    return out, p


def strip(text):
    """comments and string/char literal contents removed, length and newlines kept"""
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            out.append(c + " " * (j - i - 1) + c)
            i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


def functions(path):
    """yield (addr, header, body, match_only) for every annotated function of a file"""
    raw = open(path, encoding="utf-8", errors="replace").read()
    clean = strip(raw)
    for m in re.finditer(r"^// FUNCTION: LEGORACERS2 (0x[0-9a-fA-F]+)[^\n]*\n", raw, re.M):
        b = clean.find("{", m.end())
        semi = clean.find(";", m.end())
        if b < 0 or (0 <= semi < b and "(" not in clean[m.end():semi]):
            continue
        depth, j = 0, b
        while j < len(clean):
            if clean[j] == "{":
                depth += 1
            elif clean[j] == "}":
                depth -= 1
                if depth == 0:
                    break
            j += 1
        # the comment block right above the marker belongs to the function
        k = m.start()
        while True:
            p = raw.rfind("\n", 0, k - 1)
            line = raw[p + 1:k]
            if line.lstrip().startswith("//"):
                k = p + 1
            else:
                break
        mo = "match-only" in raw[k:j + 1]
        yield int(m.group(1), 16), clean[m.end():b].strip(), clean[b + 1:j], mo


def statements(body):
    """[(depth, text)] of statements; `for (..)`, `if (..)` heads are their own entries ending at the closing paren"""
    out, cur, depth, par = [], [], 0, 0
    i, n = 0, len(body)
    while i < n:
        c = body[i]
        if c == "(":
            par += 1
        elif c == ")":
            par -= 1
        if par == 0 and c in ";{}":
            s = LABEL.sub("", " ".join("".join(cur).split()))
            if s:
                out.append((depth, s))
            cur = []
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
        else:
            cur.append(c)
        i += 1
    s = " ".join("".join(cur).split())
    if s:
        out.append((depth, s))
    return out


def split_heads(stmts):
    """split `if (c) x = 1` / `else x = 2` / `for (..) stmt` into head + statement"""
    out = []
    for d, s in stmts:
        while True:
            m = re.match(r"^(else\s+)?(if|for|while|switch)\s*\(", s)
            if m:
                par, j = 0, m.end() - 1
                while j < len(s):
                    if s[j] == "(":
                        par += 1
                    elif s[j] == ")":
                        par -= 1
                        if par == 0:
                            break
                    j += 1
                out.append((d, s[:j + 1]))
                s = s[j + 1:].strip()
                if not s:
                    break
                d += 1
                continue
            m = re.match(r"^(else|do)\b\s*", s)
            if m and len(s) > m.end():
                out.append((d, m.group(1)))
                s = s[m.end():]
                d += 1
                continue
            m = re.match(r"^(case\s+[^:]+|default)\s*:\s*", s)
            if m and len(s) > m.end() and not s.startswith("default") or (m and s.startswith("default") and len(s) > m.end()):
                out.append((d, s[:m.end()].strip()))
                s = s[m.end():]
                continue
            out.append((d, s))
            break
    return out


def decl(s):
    """(type, name, has_init, rhs) when the statement declares a local"""
    m = DECL.match(s)
    if not m:
        return None
    t = m.group(1).split()[-1]
    if t in KW or m.group(1) in KW or m.group(3) in KW:
        return None
    if m.group(4) == "(" and not re.match(r"^[sc][A-Z]", t):
        return None
    if m.group(2).strip() == "" and m.group(4) == "(":
        return None
    rhs = s[m.end():].strip() if m.group(4) == "=" else None
    return (m.group(1) + m.group(2).strip(), m.group(3), m.group(4) == "=", rhs)


def vote(a, b):
    if a and not b:
        return "A"
    if b and not a:
        return "B"
    if a > b:
        return "A"
    if b > a:
        return "B"
    return None


def analyse(header, body):
    """-> {choice: (vote, detail)}"""
    v = {}
    st = split_heads(statements(body))
    texts = [s for _, s in st]
    flat = " ; ".join(texts)
    is_void = bool(re.match(r"^(?:virtual\s+|static\s+|inline\s+)*void\s+[^*]", header)) or not re.match(r"^[\w\s\*&:<>]+?\s[\w:~]+\s*\(", header)
    has_branch = any(re.match(r"^(else\s+)?(if|switch)\b", s) for s in texts)
    rets = [s for s in texts if re.match(r"^return\b", s)]
    # exits
    if has_branch and not is_void and rets:
        v["exit"] = ("A" if len(rets) == 1 else "B", "%d returns" % len(rets))
    if has_branch and is_void:
        early = [i for i, s in enumerate(texts) if s == "return" and i != len(texts) - 1]
        v["vexit"] = ("B" if early else "A", "%d early returns" % len(early))
    # guard vs wrapped: top-level shape
    top = [(i, s) for i, (d, s) in enumerate(st) if d == 0]
    first_if = next(((i, s) for i, s in top if not decl(s)), None)
    if first_if and first_if[1].startswith("if"):
        i = first_if[0]
        nxt = texts[i + 1] if i + 1 < len(texts) else ""
        last_top_if = max((j for j, s in top if s.startswith("if")), default=-1)
        after = [s for j, s in top if j > i]
        if re.match(r"^return\b", nxt) and len(after) > 1:
            v["guard"] = ("A", "guard: " + first_if[1][:50])
        elif last_top_if == i and all(re.match(r"^return\b", s) for s in after) and len(texts) - i > 4 and "else" not in [s for j, s in top]:
            v["guard"] = ("B", "wrapped: " + first_if[1][:50])
    # loops
    fors = [s for s in texts if s.startswith("for")]
    a = b = up = down = mb = lb = it = ut = 0
    det = []
    locals_ = {}
    for s in texts:
        dc = decl(s)
        if dc:
            locals_[dc[1]] = dc
    params = set(re.findall(r"\b(p_\w+)", header))
    # identifiers read outside every for loop: a counter read after its loop is a value, and when the loop sits in an
    # inner block it cannot move into the for-init at all
    outside, fd = set(), None
    for d, s in st:
        if fd is not None and d <= fd and not s.startswith("for"):
            fd = None
        if s.startswith("for"):
            fd = d if fd is None else min(fd, d)
            continue
        if fd is None and not decl(s):
            outside.update(re.findall(r"\b[A-Za-z_]\w*\b", s))
    for f in fors:
        inner = f[f.find("(") + 1:-1]
        parts = [p.strip() for p in inner.split(";")]
        if len(parts) != 3:
            continue
        init, cond, step = parts
        dm = re.match(r"^(unsigned\s+int|unsigned|int|short|unsigned\s+short|long|unsigned\s+long|size_t|DWORD)\s+(\w+)\s*=", init)
        ctr = None
        if dm:
            a += 1
            ctr = dm.group(2)
            ctype = dm.group(1)
        else:
            m2 = re.match(r"^(\w+)\s*=", init)
            scoped = True
            if m2:
                ctr = m2.group(1)
            else:
                m3 = re.match(r"^(\w+)\s*(<|>|!=|<=|>=)", cond)
                ctr = m3.group(1) if m3 else None
                scoped = False      # `for (; n > 0; n--)`: the variable has a value before the loop, not a scope choice
            if ctr and ctr in locals_:
                ctype = locals_[ctr][0]
                if scoped and ctr not in outside:
                    b += 1
                    det.append(ctr)
            else:
                ctr = None
        if ctr:
            if "unsigned" in ctype or ctype in ("size_t", "DWORD"):
                ut += 1
            elif ctype.strip() in ("int", "short", "long"):
                it += 1
            if re.search(r"\b%s\s*\+\+|\+\+\s*%s\b|\b%s\s*\+=" % (ctr, ctr, ctr), step):
                up += 1
            elif re.search(r"\b%s\s*--|--\s*%s\b|\b%s\s*-=" % (ctr, ctr, ctr), step):
                down += 1
            mc = re.match(r"^%s\s*(<|<=|!=)\s*(.+)$" % re.escape(ctr), cond)
            if mc:
                rhs = mc.group(2).strip()
                if re.match(r"^(\(\w[\w\s]*\)\s*)?(%s|g_\w+(\.\w+|->\w+)*)$" % MEMBER, rhs):
                    mb += 1
                elif re.match(r"^\w+$", rhs) and (rhs in locals_ or rhs in params) and not rhs.isdigit():
                    lb += 1
    if a or b:
        v["ctrscope"] = (vote(a, b), "before: " + ",".join(det) if det else "for-init")
        if len(fors) == 1:
            v["ctrscope1"] = v["ctrscope"]
    if up or down:
        v["countdir"] = (vote(up, down), "%d up %d down" % (up, down))
    if mb or lb:
        v["bound"] = (vote(mb, lb), "%d member %d local bounds" % (mb, lb))
    if it or ut:
        v["ctrtype"] = (vote(it, ut), "%d int %d unsigned" % (it, ut))
    nwhile = sum(1 for i, s in enumerate(texts) if s.startswith("while") and not (i and st[i - 1][0] > st[i][0] and _closes_do(st, i)))
    ndo = sum(1 for s in texts if s == "do")
    nwhile = max(0, sum(1 for s in texts if s.startswith("while")) - ndo)
    if fors or nwhile or ndo:
        v["loopkind"] = ("B" if (nwhile or ndo) else "A", "%d for %d while %d do" % (len(fors), nwhile, ndo))
    if nwhile or ndo:
        v["dowhile"] = (vote(nwhile, ndo), "%d while %d do" % (nwhile, ndo))
    # increments as statements or for-steps
    post = len(re.findall(r"(?:^|[;,(]\s*)\w+(?:\.\w+|->\w+)*\s*(?:\+\+|--)\s*(?=[;,)]|$)", flat))
    pre = len(re.findall(r"(?:^|[;,(]\s*)(?:\+\+|--)\s*\w+", flat))
    if post or pre:
        v["preinc"] = (vote(post, pre), "%d post %d pre" % (post, pre))
    # member value: cached local vs re-read
    cached, aliases, links, objptrs = [], [], [], []
    for name, (t, _, has, rhs) in locals_.items():
        if not rhs:
            continue
        uses = len(re.findall(r"(?<![\w.>])%s\b" % re.escape(name), flat)) - 1
        indexed = re.search(r"(?<![\w.>])%s\s*\[" % re.escape(name), flat)
        if re.match(r"^(\([\w\s\*]+\)\s*)?%s$" % MEMBER, rhs) and "&" not in rhs:
            calls = re.search(r"(?<![\w.>])%s\s*->\s*\w+\s*\(" % re.escape(name), flat)
            if indexed:
                aliases.append(name)
            elif calls and "*" in t and uses <= 2 and "->" in rhs.replace("this->", ""):
                links.append(name)
            elif calls and "*" in t:
                objptrs.append(name)    # object pointer used for calls: not a cached value (validation: 3 of 3 call-through flips lost 10-15 points)
            elif uses >= 2 and "&" not in t and not _written(name, flat) and not _written(re.sub(r"^\([\w\s\*]+\)\s*", "", rhs), flat, True):
                cached.append(name)
        elif re.match(r"^(\([\w\s\*]+\)\s*)?&\s*\(?%s\s*\[" % MEMBER, rhs) or (re.match(r"^%s\s*\+\s*\w+$" % MEMBER, rhs) and "*" in t):
            if uses >= 2:
                aliases.append(name)
    reread = collections.Counter()
    for m in re.finditer(MEMBER, flat):
        e = m.group(0)
        tail = flat[m.end():m.end() + 3].lstrip()
        if tail[:1] in ("[", "(", ".") or tail[:2] in ("->", "++", "--", "+=", "-=", "*=", "/=", "|=", "&=", "^=") or (tail[:1] == "=" and tail[:2] != "=="):
            continue
        if flat[max(0, m.start() - 1):m.start()] == "&":
            continue
        reread[e] += 1
    rr = [e for e, k in reread.items() if k >= 2 and not _written(e, flat, True)]   # same filter as the cached side
    if cached or rr:
        v["reload"] = ("B" if cached else "A", ("cached: " + ",".join(sorted(cached))) if cached else ("re-read: " + ",".join(sorted(rr)[:3])))
    spelled = collections.Counter(re.sub(r"\s", "", m.group(1)) for m in re.finditer(r"(%s\s*\[[^\]]+\])\s*(?:\.|->)" % MEMBER, flat))
    sp = [e for e, k in spelled.items() if k >= 3]
    if aliases or sp:
        v["alias"] = ("B" if aliases else "A", ("alias: " + ",".join(sorted(aliases))) if aliases else ("spelled: " + ",".join(sorted(sp)[:2])))
    chains = re.findall(r"(?:\bg_\w+(?:\.|->)m_\w+|\bm_\w+->m_\w+)->\w+\s*\(", flat)
    if links or chains:
        v["chain"] = ("B" if links else "A", ("link local: " + ",".join(sorted(links))) if links else "%d chained calls" % len(chains))
    # ternary vs if/else assign
    tern = len(re.findall(r"\?[^;:]+:", flat))
    ifelse = 0
    for i in range(len(texts) - 3):
        if texts[i].startswith("if") and texts[i + 2] == "else":
            l1 = re.match(r"^([\w.\->\[\]\*]+)\s*=(?!=)", texts[i + 1])
            l2 = re.match(r"^([\w.\->\[\]\*]+)\s*=(?!=)", texts[i + 3])
            if l1 and l2 and l1.group(1) == l2.group(1) and st[i + 1][0] == st[i + 3][0]:
                nxt_d = st[i + 4][0] if i + 4 < len(st) else 0
                prev_ok = i + 2 < len(st) and st[i + 2][0] == st[i][0]
                if prev_ok and nxt_d <= st[i][0] + (0 if i + 4 >= len(st) else 0) or prev_ok:
                    ifelse += 1
    if tern or ifelse:
        v["ternary"] = (vote(ifelse, tern), "%d if/else %d ternary" % (ifelse, tern))
    # compound vs spelled-out
    comp = len(re.findall(r"[\w\]\)]\s*(?:\+=|-=|\*=|/=)", flat))
    spo = len(re.findall(r"(?:^|;\s)\s*([\w.\->\[\]]+)\s*=\s*\1\s*[-+*/]\s", flat))
    if comp or spo:
        v["compound"] = (vote(comp, spo), "%d compound %d spelled" % (comp, spo))
    conds = [s for s in texts if re.match(r"^(else\s+)?(if|while)\b", s)]
    if conds:
        c1 = sum(1 for s in conds if re.search(r"==\s*1\b(?!\.)|\b1\s*==", s))
        v["cmp1"] = ("B" if c1 else "A", "%d of %d tests use == 1" % (c1, len(conds)))
        neg = sum(len(re.findall(r"!\s*[\w(]", s)) - len(re.findall(r"!\s*=", s)) for s in conds)
        neg = sum(len(re.findall(r"!(?!=)", s)) for s in conds)
        eq0 = sum(len(re.findall(r"==\s*(?:0|NULL)\b(?![.x])", s)) for s in conds)
        if neg or eq0:
            v["negtest"] = (vote(neg, eq0), "%d !x %d ==0" % (neg, eq0))
    # declarations
    dl = [(i, decl(s)) for i, (d, s) in enumerate(st)]
    dl = [(i, d) for i, d in dl if d]
    if dl and len(texts) > len(dl):
        first_stmt = next(i for i, s in enumerate(texts) if not decl(s))
        late = [d[1] for i, d in dl if i > first_stmt]
        if len(dl) >= 2:
            v["decltop"] = ("B" if late else "A", ("late: " + ",".join(late[:4])) if late else "all at top")
        bare = [d[1] for i, d in dl if not d[2] and not re.match(r"^[sc][A-Z]", d[0])]
        ini = [d[1] for i, d in dl if d[2]]
        if bare or ini:
            v["declinit"] = (vote(len(ini), len(bare)), ("bare: " + ",".join(bare[:4])) if bare else "all initialised")
    # member-wise triples vs struct ops
    mw = 0
    for i in range(len(texts) - 2):
        ms = [re.match(r"^(.+?)(?:\.|->)(m_\w+)\s*([-+*]?=)\s*(.+?)(?:\.|->)(m_\w+)$", texts[i + k]) for k in range(3)]
        if all(ms) and len({m.group(1) for m in ms}) == 1 and len({m.group(4) for m in ms}) == 1 and all(m.group(2) == m.group(5) for m in ms) \
                and len({m.group(2) for m in ms}) == 3 and st[i][0] == st[i + 1][0] == st[i + 2][0]:
            mw += 1
    sc = len(re.findall(r"(?:^|;\s)\s*\*\w+\s*[-+]?=\s*\*?[\w.\->\[\]&]+(?=\s*;|$)", flat)) + \
        len(re.findall(r"(?:^|;\s)\s*s(?:Vec3|Vec2|Quat|Matrix\w*|Colou?r\w*)\w*\s+\w+\s*=\s*\*?[\w.\->\[\]]+(?=\s*;|$)", flat)) + \
        len(re.findall(r"(?:^|;\s)\s*[\w.\->\[\]]*m_(?:pos|vel|dir|position|velocity|normal|up|fwd|right)\w*\s*[-+*]?=\s*\*?[\w.\->\[\]]+(?=\s*;|$)", flat))
    if mw or sc:
        v["memberwise"] = (vote(sc, mw), "%d struct ops %d member-wise triples" % (sc, mw))
    # float constants
    lit = len(re.findall(r"(?<![\w.])\d+\.\d*(?:e-?\d+)?f\b", flat))
    named = re.findall(r"\b(?:g_|c_|k_)(?:pi|twoPi|half|quarter|unk0x[0-9a-f]+|[a-z]\w*)\b(?=\s*[\*/;,)+-]|\s*$)", flat)
    named_f = [x for x in named if re.search(r"(?:[\*/+-]\s*|[<>=]\s*)%s\b|\b%s\s*[\*/]" % (re.escape(x), re.escape(x)), flat)]
    if lit or named_f:
        if re.search(r"float|\d\.\d*f|sVec", header + flat):
            v["fconst"] = ("B" if named_f else "A", ("named: " + ",".join(sorted(set(named_f))[:3])) if named_f else "%d literals" % lit)
    mul = len(re.findall(r"\*\s*\d+\.\d*f\b", flat))
    div = len(re.findall(r"/\s*\d+\.\d*f\b", flat))
    if mul or div:
        v["fdiv"] = (vote(mul, div), "%d mul %d div by literal" % (mul, div))
    nsw = sum(1 for s in texts if s.startswith("switch"))
    if nsw:
        nd = sum(1 for s in texts if re.match(r"^default\s*:?", s))
        v["swdefault"] = ("B" if nd else "A", "%d switch %d default" % (nsw, nd))
    if has_branch:
        ng = sum(1 for s in texts if s.startswith("goto "))
        v["goto"] = ("B" if ng else "A", "%d gotos" % ng)
    if re.search(r"\bm_\w+", flat):
        nt = len(re.findall(r"\bthis->m_", flat))
        v["thisptr"] = ("B" if nt else "A", "%d this->" % nt)
    return {k: x for k, x in v.items() if x[0]}


def _closes_do(st, i):
    return False


def _written(expr, flat, member=False):
    """is the local (after its declaration) or the member path assigned / stepped anywhere in the function?"""
    e = re.escape(expr)
    hits = len(re.findall(r"(?<![\w.>])%s\s*(?:=(?!=)|\+\+|--|[-+*/|&^]=)|(?:\+\+|--)\s*%s\b" % (e, e), flat))
    return hits > (0 if member else 1)      # a local's own declaration is one hit


def collect(scores):
    rows = []
    for path in sorted(glob.glob(os.path.join(WT, "src", "*.cpp")) + glob.glob(os.path.join(WT, "src", "*.h"))):
        unit = os.path.basename(path)
        if unit.startswith("stubs"):
            continue
        for addr, header, body, mo in functions(path):
            if addr not in scores:
                continue
            sc, eff, name = scores[addr]
            cls = name.split("::")[0] if "::" in name else "-"
            state = "evidence" if (sc >= 1.0 and not eff and not mo) else ("open" if (sc < 1.0 and not eff) else "skip")
            nlines = body.count("\n")
            rows.append(dict(addr=addr, unit=unit, cls=cls, name=name, score=sc, state=state, lines=nlines,
                             side="game" if addr < GAME_END else "engine", votes=analyse(header, body), mo=mo, eff=eff))
    return rows


def load_tested():
    """{(addr, choice): 'before -> after result'} from tools/stylecensus_tested.tsv: rows whose conforming form was scored"""
    out = {}
    path = os.path.join(HERE, "stylecensus_tested.tsv")
    if os.path.exists(path):
        for line in open(path, encoding="utf-8"):
            q = line.rstrip("\n").split("\t")
            if len(q) >= 5 and q[0].startswith("0x"):
                out[(q[0], q[1])] = "%s -> %s %s" % (q[2], q[3], q[4])
    return out


def tally(rows, key):
    """{(group, choice): [A, B]} over evidence rows"""
    t = collections.defaultdict(lambda: [0, 0])
    for r in rows:
        for c, (vt, _) in r["votes"].items():
            t[(r[key], c)]["AB".index(vt)] += 1
    return t


def norm_of(t, group, c, min_n, min_share):
    a, b = t.get((group, c), (0, 0))
    n = a + b
    if n < min_n:
        return None
    if a / n >= min_share:
        return ("A", a, n)
    if b / n >= min_share:
        return ("B", b, n)
    return None


def pct(a, b):
    return "%3.0f%% A (%d/%d)" % (100.0 * a / (a + b), a, a + b) if a + b else "-"


def build(args):
    root = shared_root()
    scores, rc = load_scores([os.path.join(root, "notes", "reccmp.json"), os.path.join(root, "build", "reccmp.json"),
                              os.path.join(WT, "build", "reccmp.json")])
    rows = collect(scores)
    ev = [r for r in rows if r["state"] == "evidence"]
    op = [r for r in rows if r["state"] == "open"]
    tu, tc, ts = tally(ev, "unit"), tally(ev, "cls"), tally(ev, "side")
    ou, osd = tally(op, "unit"), tally(op, "side")
    devs = []
    for r in op:
        for c, (vt, detail) in r["votes"].items():
            for level, t, g in (("unit", tu, r["unit"]), ("class", tc, r["cls"]), ("side", ts, r["side"])):
                if level == "class" and g == "-":
                    continue
                nm = norm_of(t, g, c, args.min_n, args.min_share)
                if nm:
                    break
            else:
                continue
            if nm[0] != vt and CH[c][4] > 0:
                devs.append(dict(r=r, c=c, level=level, norm=nm, vote=vt, detail=detail,
                                 fix=CH[c][5] if nm[0] == "A" else CH[c][6]))
    lv = {"unit": 0, "class": 1, "side": 2}
    tested = load_tested()
    for d in devs:
        d["tested"] = tested.get(("0x%x" % d["r"]["addr"], d["c"]), "")
    devs.sort(key=lambda d: (bool(d["tested"]), lv[d["level"]], -CH[d["c"]][4], -d["norm"][1] / d["norm"][2], -d["norm"][2], d["r"]["lines"]))
    return rows, ev, op, tu, tc, ts, ou, osd, devs, rc


def size_band(n):
    return "S<15" if n < 15 else ("M<50" if n < 50 else "L")


def report(args):
    rows, ev, op, tu, tc, ts, ou, osd, devs, rc = build(args)
    L = []
    w = L.append
    w("Generated by tools/stylecensus.py from %s. Evidence = %d functions at exact 100%% without match-only devices "
      "(%d more at 100%% carry one and are excluded); open = %d below 100%% (100%%* dropped). Votes are per function." % (
          os.path.relpath(rc, shared_root()).replace("\\", "/"), len(ev), sum(1 for r in rows if r["mo"] and r["score"] >= 1.0 and not r["eff"]), len(op)))
    w("")
    w("### Global table (A share; n = functions that vote)")
    w("| choice | A / B | wt | game matched | engine matched | game open | engine open | matched S / M / L (lines) |")
    w("|---|---|---|---|---|---|---|---|")
    bands = collections.defaultdict(lambda: [0, 0])
    for r in ev:
        for c, (vt, _) in r["votes"].items():
            bands[(size_band(r["lines"]), c)]["AB".index(vt)] += 1
    for c in CID:
        cells = [pct(*ts.get((s, c), (0, 0))) for s in ("game", "engine")] + [pct(*osd.get((s, c), (0, 0))) for s in ("game", "engine")]
        bs = " / ".join(("%.0f" % (100.0 * bands[(k, c)][0] / sum(bands[(k, c)])) if sum(bands[(k, c)]) else "-") for k in ("S<15", "M<50", "L"))
        w("| %s | %s / %s | %d | %s | %s |" % (c, CH[c][2], CH[c][3], CH[c][4], " | ".join(cells), bs))
    w("")
    w("### Units with a strong norm (>= %d voting matched functions, >= %.0f%% one way)" % (args.min_n, args.min_share * 100))
    w("Cell = norm form, share (n); `*` = the unit's open functions go the other way at least once. Choices whose norm is "
      "the same form on both sides at the side level are left out unless the unit is the minority form (listed last).")
    strong = collections.defaultdict(dict)
    for (u, c), (a, b) in tu.items():
        nm = norm_of(tu, u, c, args.min_n, args.min_share)
        if nm:
            strong[u][c] = nm
    # per-unit variation: choices where some units have norm A and others norm B, or where the side is mixed
    per_unit = []
    for c in CID:
        na = sum(1 for u in strong if strong[u].get(c, ("",))[0] == "A")
        nb = sum(1 for u in strong if strong[u].get(c, ("",))[0] == "B")
        nunits = sum(1 for (u, cc), (a, b) in tu.items() if cc == c and a + b >= args.min_n)
        per_unit.append((c, na, nb, nunits))
    w("")
    w("| choice | units with n >= %d | norm A | norm B | no norm (mixed) | verdict |" % args.min_n)
    w("|---|---|---|---|---|---|")
    for c, na, nb, nu in per_unit:
        mixed = nu - na - nb
        if nu == 0:
            verdict = "too rare"
        elif na and nb:
            verdict = "PER-UNIT (both norms exist)"
        elif mixed > (na + nb):
            verdict = "mixed inside units"
        else:
            verdict = "global %s" % ("A" if na else "B")
        w("| %s | %d | %d | %d | %d | %s |" % (c, nu, na, nb, mixed, verdict))
    w("")
    split = [c for c, na, nb, nu in per_unit if na and nb]
    w("Per-unit table for the choices with both norms (%s); every unit with a strong norm in one of them:" % ", ".join(split))
    w("")
    w("| unit | " + " | ".join(split) + " |")
    w("|---|" + "---|" * len(split))
    for u in sorted(strong):
        if not any(c in strong[u] for c in split):
            continue
        cells = []
        for c in split:
            if c in strong[u]:
                f, k, n = strong[u][c]
                oa, ob = ou.get((u, c), (0, 0))
                star = "*" if (ob if f == "A" else oa) else ""
                cells.append("%s %d/%d%s" % (f, k, n, star))
            else:
                a, b = tu.get((u, c), (0, 0))
                cells.append("(%d:%d)" % (a, b) if a + b else "")
        w("| %s | %s |" % (u, " | ".join(cells)))
    w("")
    w("### reload")
    w("Source-side view of reload-vs-keep (for cx15): a function votes `cached local` when it has a local initialised "
      "from a pure member path (`T x = m_a;`, `T x = p->m_a;`, no `&`, not indexed later) that is used 2+ times; it votes "
      "`re-read member` when some member path is read 2+ times as a value and no such local exists. Address aliases are the "
      "separate `alias` choice.")
    w("")
    w("| scope | matched: re-read / cached | open: re-read / cached |")
    w("|---|---|---|")
    for s in ("game", "engine"):
        w("| %s side | %s | %s |" % (s, pct(*ts.get((s, "reload"), (0, 0))), pct(*osd.get((s, "reload"), (0, 0)))))
    for k in ("S<15", "M<50", "L"):
        oa = [0, 0]
        for r in op:
            if "reload" in r["votes"] and size_band(r["lines"]) == k:
                oa["AB".index(r["votes"]["reload"][0])] += 1
        w("| body %s lines | %s | %s |" % (k, pct(*bands[(k, "reload")]), pct(*oa)))
    w("")
    w("| unit (n >= %d matched voters) | matched re-read : cached | open re-read : cached | open functions with a cached member local |" % args.min_n)
    w("|---|---|---|---|")
    for (u, c), (a, b) in sorted(tu.items(), key=lambda kv: -(kv[1][0] + kv[1][1])):
        if c != "reload" or a + b < args.min_n:
            continue
        oa, ob = ou.get((u, c), (0, 0))
        names = ["0x%x (%s)" % (r["addr"], r["votes"]["reload"][1][8:]) for r in op if r["unit"] == u and r["votes"].get("reload", ("",))[0] == "B"]
        w("| %s | %d : %d (%.0f%%) | %d : %d | %s |" % (u, a, b, 100.0 * a / (a + b), oa, ob, "; ".join(names[:6])))
    w("")
    w("### DEVIATION LIST (%d rows; %d at unit level, %d class, %d side)" % (
        len(devs), sum(1 for d in devs if d["level"] == "unit"), sum(1 for d in devs if d["level"] == "class"),
        sum(1 for d in devs if d["level"] == "side")))
    w("Ranked: untested rows first; unit-level norms first, then the choice's code weight, norm share, norm size, smaller "
      "functions first. Rows already scored with the conforming form (tools/stylecensus_tested.tsv) sink to the end with their result.")
    w("")
    w("| # | addr | unit | score | choice | function has | norm (level, share) | conforming form | tested |")
    w("|---|---|---|---|---|---|---|---|---|")
    top = args.top or len(devs)
    for i, d in enumerate(devs[:top]):
        r = d["r"]
        w("| %d | 0x%x | %s | %.1f | %s | %s (%s) | %s %s %d/%d | %s | %s |" % (
            i + 1, r["addr"], r["unit"], r["score"] * 100, d["c"], CH[d["c"]][2 if d["vote"] == "A" else 3], d["detail"],
            d["level"], CH[d["c"]][2 if d["norm"][0] == "A" else 3], d["norm"][1], d["norm"][2], d["fix"], d["tested"]))
    out = "\n".join(L) + "\n"
    if args.out:
        open(args.out, "w", encoding="utf-8").write(out)
    else:
        sys.stdout.write(out)
    tsv = args.tsv or (os.path.join(shared_root(), "notes", "style_deviations.tsv") if args.shared_tsv else None)
    if tsv:
        with open(tsv, "w", encoding="utf-8") as f:
            f.write("addr\tunit\tscore\tchoice\thas\tlevel\tnorm\tshare\tfix\ttested\n")
            for d in devs:
                r = d["r"]
                f.write("0x%x\t%s\t%.1f\t%s\t%s\t%s\t%s\t%d/%d\t%s\t%s\n" % (
                    r["addr"], r["unit"], r["score"] * 100, d["c"], d["detail"], d["level"],
                    CH[d["c"]][2 if d["norm"][0] == "A" else 3], d["norm"][1], d["norm"][2], d["fix"], d["tested"]))
    sys.stderr.write("stylecensus: %d evidence, %d open, %d deviations; tsv %s\n" % (len(ev), len(op), len(devs), tsv or "-"))


def one(args):
    rows, ev, op, tu, tc, ts, ou, osd, devs, rc = build(args)
    if args.fn:
        ad = int(args.fn, 16)
        r = next((x for x in rows if x["addr"] == ad), None)
        if not r:
            sys.exit("no annotated function at %s" % args.fn)
        print("0x%x %s %s %.2f%% %s (%d lines)" % (ad, r["name"], r["unit"], r["score"] * 100, r["state"], r["lines"]))
        for c in CID:
            if c in r["votes"]:
                vt, det = r["votes"][c]
                a, b = tu.get((r["unit"], c), (0, 0))
                sa, sb = ts.get((r["side"], c), (0, 0))
                print("  %-10s %s  %-16s %-34s unit A:B %d:%d  side %d:%d" % (c, vt, CH[c][2 if vt == "A" else 3], det[:34], a, b, sa, sb))
    else:
        u = args.unit
        print("%s: matched A:B | open A:B" % u)
        for c in CID:
            a, b = tu.get((u, c), (0, 0))
            oa, ob = ou.get((u, c), (0, 0))
            if a + b + oa + ob:
                print("  %-10s %3d:%-3d | %2d:%-2d  (A = %s, B = %s)" % (c, a, b, oa, ob, CH[c][2], CH[c][3]))


def cluster(args):
    """k-means (k = 2..6, 30 seeds each) on per-unit A-share vectors; prints stability and how groups line up with sides"""
    import random
    rows, ev, op, tu, tc, ts, ou, osd, devs, rc = build(args)
    feats = [c for c in CID if CH[c][4] > 0 and c != "ctrscope1"]
    glob_share = {}
    for c in feats:
        a = sum(ts.get((s, c), (0, 0))[0] for s in ("game", "engine"))
        b = sum(ts.get((s, c), (0, 0))[1] for s in ("game", "engine"))
        glob_share[c] = a / (a + b) if a + b else 0.5
    units, side = {}, {}
    for r in ev:
        side[r["unit"]] = r["side"]
    for u in sorted(side):
        vec, known = [], 0
        for c in feats:
            a, b = tu.get((u, c), (0, 0))
            if a + b >= args.cluster_n:
                vec.append(a / (a + b))
                known += 1
            else:
                vec.append(glob_share[c])       # too few votes: the global share (neutral)
        if known >= args.cluster_feats:
            units[u] = vec
    names = sorted(units)
    X = [units[u] for u in names]
    print("%d units with >= %d choices that have >= %d voting matched functions; features: %s" % (
        len(names), args.cluster_feats, args.cluster_n, " ".join(feats)))

    def kmeans(k, seed):
        rnd = random.Random(seed)
        cen = [list(x) for x in rnd.sample(X, k)]
        lab = [0] * len(X)
        for it in range(60):
            new = [min(range(k), key=lambda j: sum((x[d] - cen[j][d]) ** 2 for d in range(len(x)))) for x in X]
            if new == lab and it:
                break
            lab = new
            for j in range(k):
                m = [X[i] for i in range(len(X)) if lab[i] == j]
                if m:
                    cen[j] = [sum(col) / len(m) for col in zip(*m)]
        sse = sum(sum((X[i][d] - cen[lab[i]][d]) ** 2 for d in range(len(X[i]))) for i in range(len(X)))
        return lab, sse, cen

    def rand_index(a, b):
        n, agree = 0, 0
        for i in range(len(a)):
            for j in range(i + 1, len(a)):
                n += 1
                agree += (a[i] == a[j]) == (b[i] == b[j])
        return agree / n if n else 1.0

    def adj_rand(a, b):
        # adjusted for chance by the mean Rand index against shuffles of b
        rnd = random.Random(1)
        base = 0.0
        for _ in range(20):
            sb = b[:]
            rnd.shuffle(sb)
            base += rand_index(a, sb)
        base /= 20
        r = rand_index(a, b)
        return (r - base) / (1 - base) if base < 1 else 1.0

    means = [sum(col) / len(X) for col in zip(*X)]
    tot = sum(sum((x[d] - means[d]) ** 2 for d in range(len(x))) for x in X)
    best = {}
    for k in range(2, 7):
        runs = [kmeans(k, s) for s in range(30)]
        runs.sort(key=lambda r: r[1])
        top = runs[0]
        stab = sum(adj_rand(top[0], r[0]) for r in runs[1:11]) / 10
        sides = [0 if side[u] == "game" else 1 for u in names]
        side_ari = adj_rand(top[0], sides)
        sizes = sorted(collections.Counter(top[0]).values(), reverse=True)
        print("k=%d  variance explained %.0f%%  stability (ARI of the best run vs the next 10 seeds) %.2f  ARI vs game/engine side %.2f  sizes %s" % (
            k, 100 * (1 - top[1] / tot), stab, side_ari, sizes))
        best[k] = top
    k = args.cluster_k
    lab, _, cen = best[k]
    for j in range(k):
        mem = [names[i] for i in range(len(names)) if lab[i] == j]
        if not mem:
            continue
        far = sorted(range(len(feats)), key=lambda d: -abs(cen[j][d] - glob_share[feats[d]]))[:4]
        print("group %d (%d units, %d game / %d engine): %s" % (
            j, len(mem), sum(1 for u in mem if side[u] == "game"), sum(1 for u in mem if side[u] == "engine"),
            "; ".join("%s %.0f%% A (all %.0f%%)" % (feats[d], 100 * cen[j][d], 100 * glob_share[feats[d]]) for d in far)))
        print("   " + " ".join(m.rsplit(".", 1)[0] for m in mem))


def selftest():
    h = "int cFoo::Bar(int p_n)"
    b = """
	int i;
	int total = 0;
	float s = m_scale;
	for (i = 0; i < m_count; i++) {
		total += m_items[i].m_a + m_items[i].m_b + m_items[i].m_c;
	}
	if (total == 0) {
		return 0;
	}
	x = s * 0.5f + s;
	return total;
"""
    v = analyse(h, strip(b))
    assert v["exit"][0] == "B", v
    assert v["ctrscope"][0] == "B" and v["ctrscope1"][0] == "B", v
    assert v["bound"][0] == "A", v
    assert v["reload"][0] == "B", v
    assert v["alias"][0] == "A", v
    assert v["countdir"][0] == "A" and v["ctrtype"][0] == "A", v
    assert v["fdiv"][0] == "A" and v["negtest"][0] == "B", v
    v = analyse("void cFoo::Baz()", strip("""
	if (!m_on) {
		return;
	}
	sItem* item = &m_items[m_cur];
	item->m_a = m_x > 0 ? 1 : 2;
	item->m_b = m_x;
	for (int k = 3; k != 0; k--) {
		++item;
	}
"""))
    assert v["vexit"][0] == "B" and v["guard"][0] == "A", v
    assert v["alias"][0] == "B" and v["ternary"][0] == "B", v
    assert v["ctrscope"][0] == "A" and v["countdir"][0] == "B", v
    assert v["reload"][0] == "A", v
    print("selftest ok")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out")
    ap.add_argument("--tsv")
    ap.add_argument("--no-tsv", action="store_true", help="(default now; kept for old command lines)")
    ap.add_argument("--shared-tsv", action="store_true", help="write notes/style_deviations.tsv in the SHARED checkout (what worklist --why reads)")
    ap.add_argument("--min-n", type=int, default=8)
    ap.add_argument("--min-share", type=float, default=0.85)
    ap.add_argument("--top", type=int, default=0)
    ap.add_argument("--fn")
    ap.add_argument("--unit")
    ap.add_argument("--selftest", action="store_true")
    ap.add_argument("--cluster", action="store_true", help="k-means of the units on their style vectors (k = 2..6)")
    ap.add_argument("--cluster-n", type=int, default=5, help="votes a unit needs in a choice for it to count as known")
    ap.add_argument("--cluster-feats", type=int, default=6, help="known choices a unit needs to be clustered")
    ap.add_argument("--cluster-k", type=int, default=3, help="k whose groups are printed")
    args = ap.parse_args()
    if args.selftest:
        return selftest()
    if args.cluster:
        return cluster(args)
    if args.fn or args.unit:
        return one(args)
    report(args)


if __name__ == "__main__":
    main()
