"""Inline helpers and macros of the headers a unit includes, as expression templates.

  collect(project, cpp_path) -> HelperDb
      .helpers  {name: [Helper]}   single-expression / few-statement functions defined in the headers
                                   (free `inline R f(a, b) { return ..; }`, class methods defined in the
                                   class body or `inline R C::m(..) {..}`) and function-like macros
      .macros   {name: Macro}      all #define lines (object-like and function-like) of the headers
  expand_macros(toks, db, line_of) -> token list with every macro invocation expanded (used when a body
                                   does not parse because of macros)

The passes (passes2.py) use the Helper templates in both directions: expand a call to its body, and
fold an expression that structurally equals a helper body back into the call.
"""
import os
import re

from . import source as S

INC_LINE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.M)
DEF_LINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(\w+)(\([^)]*\))?[ \t]*(.*)$")
SKIP_BODY = {"if", "else", "for", "while", "do", "switch", "goto", "__asm", "asm", "_asm", "try", "new", "delete",
             "throw", "static", "return_"}


class Helper:
    def __init__(self, name, params, ptypes, body, kind, cls, ret, is_macro=False):
        self.name, self.params, self.ptypes, self.body = name, params, ptypes, body
        self.kind, self.cls, self.ret, self.is_macro = kind, cls, ret, is_macro
        self.expr = None  # parsed body expression (kind == "expr"), set lazily
        self.stmts = None  # [Expr] for kind == "stmts"

    def __repr__(self):
        return "Helper(%s/%d %s %s)" % (self.name, len(self.params), self.kind, self.cls)


class Macro:
    def __init__(self, name, params, body):
        self.name, self.params, self.body = name, params, body  # params None = object-like


class HelperDb:
    def __init__(self):
        self.helpers = {}
        self.macros = {}
        self.virtuals = set()
        self.local_macros = {}


def read_lines(path):
    try:
        return open(path, encoding="latin-1").read()
    except OSError:
        return ""


def include_closure(cpp_path, dirs):
    seen, order, stack = set(), [], [cpp_path]
    while stack:
        p = stack.pop()
        key = os.path.normcase(os.path.abspath(p))
        if key in seen:
            continue
        seen.add(key)
        text = read_lines(p)
        order.append((p, text))
        for m in INC_LINE.finditer(text):
            for d in [os.path.dirname(p)] + dirs:
                q = os.path.join(d, m.group(1))
                if os.path.isfile(q):
                    stack.append(q)
                    break
    return order


def parse_defines(text):
    """{name: Macro} from #define lines (backslash continuations joined)."""
    out = {}
    lines = text.replace("\\\r\n", " ").replace("\\\n", " ").split("\n")
    for ln in lines:
        m = DEF_LINE.match(ln.rstrip("\r"))
        if not m:
            continue
        name, params, body = m.group(1), m.group(2), m.group(3)
        body = re.sub(r"//.*$", "", body)
        body = re.sub(r"/\*.*?\*/", " ", body)
        ps = None
        if params is not None:
            ps = [x.strip() for x in params[1:-1].split(",") if x.strip()]
        toks, _ = S.tokenize(body.strip())
        for t in toks:
            t.ws = " "
        out[name] = Macro(name, ps, toks)
    return out


def split_params(toks, lo, hi):
    """[(type tokens, name)] of a parameter list in toks[lo:hi]; None if unusual (defaults, ...)."""
    out = []
    k = lo
    seg = []
    depth = 0
    segs = []
    for i in range(lo, hi):
        t = toks[i]
        if t.text in ("(", "[", "<"):
            depth += 1
        elif t.text in (")", "]", ">"):
            depth -= 1
        if t.text == "," and depth == 0:
            segs.append(seg)
            seg = []
        else:
            seg.append(t)
    if seg or segs:
        segs.append(seg)
    for seg in segs:
        if not seg:
            return None
        if len(seg) == 1 and seg[0].text == "void":
            continue
        if any(t.text in ("=", "...") for t in seg) or seg[-1].kind != "id" or len(seg) < 2:
            return None
        out.append((seg[:-1], seg[-1].text))
    return out


def scan_functions(toks, types, db):
    """Find small function definitions at file / class scope of a header."""
    stack = []  # ("class", name) | ("other", None)
    start = 0
    i = 0
    n = len(toks)
    while i < n:
        t = toks[i]
        x = t.text
        if t.kind != "p":
            i += 1
            continue
        if x in (";", "}"):
            if x == "}" and stack:
                stack.pop()
            start = i + 1
            i += 1
            continue
        if x == "{":
            head = toks[start:i]
            texts = [h.text for h in head]
            cls = None
            if head and head[-1].text in (")", "const") and "(" in texts and ":" not in [h.text for h in head if h.text != "::"]:
                # function definition: head = [quals] ret name ( params ) [const]
                try:
                    end = S.match_brace(toks, i)
                except S.ParseError:
                    return
                add_function(head, toks, i, end, stack, db)
                i = end + 1
                start = i
                continue
            kw = [h for h in head if h.text in ("class", "struct", "union")]
            if kw and "(" not in texts and "enum" not in texts:
                k = kw[0]
                idx = head.index(k)
                nm = head[idx + 1].text if idx + 1 < len(head) and head[idx + 1].kind == "id" else None
                stack.append(("class", nm))
            else:
                stack.append(("other", None))
            start = i + 1
            i += 1
            continue
        i += 1


def add_function(head, toks, lb, rb, stack, db):
    texts = [h.text for h in head]
    if any(w in texts for w in ("virtual", "template", "operator", "static", "friend", "typedef", "extern")):
        return
    if any(w in texts for w in ("__declspec", "__asm", "__cdecl_", "__stdcall_")) and False:
        return
    po = texts.index("(")
    if po == 0:
        return
    name_i = po - 1
    if head[name_i].kind != "id":
        return
    name = head[name_i].text
    if name_i >= 1 and texts[name_i - 1] == "~":
        return
    cls = stack[-1][1] if stack and stack[-1][0] == "class" else None
    in_class = bool(stack and stack[-1][0] == "class")
    if name_i >= 2 and texts[name_i - 1] == "::":
        cls = texts[name_i - 2]
    in_scope = in_class or (cls is not None)
    if not in_scope and "inline" not in texts:
        return
    if not in_class and "inline" not in texts:
        return
    ret = head[:name_i - (2 if (name_i >= 2 and texts[name_i - 1] == "::") else 0)]
    ret = [r for r in ret if r.text not in ("inline", "__forceinline", "const_")]
    if not ret or name == cls:
        return  # constructor
    # parameters
    pc = S.match_brace(head, po) if False else None
    depth = 0
    pe = None
    for q in range(po, len(head)):
        if head[q].text == "(":
            depth += 1
        elif head[q].text == ")":
            depth -= 1
            if depth == 0:
                pe = q
                break
    if pe is None:
        return
    ps = split_params(head, po + 1, pe)
    if ps is None:
        return
    body = toks[lb + 1:rb]
    if not body or len(body) > 60 or any(b.text in SKIP_BODY for b in body):
        return
    bt = [b.text for b in body]
    rtxt = [r.text for r in ret]
    if bt[0] == "return":
        if bt.count("return") != 1 or bt[-1] != ";" or bt.count(";") != 1:
            return
        kind = "expr"
        b = body[1:-1]
    else:
        if "return" in bt or bt.count(";") > 3 or bt[-1] != ";":
            return
        kind = "stmts"
        b = body
        if rtxt != ["void"]:
            return
    if not b:
        return
    if any(b.text == name for b in body):
        return  # forwards to a same-named function elsewhere
    h = Helper(name, [p[1] for p in ps], [[x.text for x in p[0]] for p in ps],
               [S.clone(x, " ") for x in b], kind, cls, rtxt)
    db.helpers.setdefault(name, []).append(h)


def collect(project, cpp_path, types=()):
    """HelperDb for the headers `cpp_path` includes (project dirs only: src and the -I paths)."""
    db = HelperDb()
    dirs = [project.src]
    try:
        project._load() if project._flags is None else None
        for m in re.finditer(r"-I(\S+)", project._flags.get("CXX_INCLUDES", "")):
            if os.path.isdir(m.group(1)):
                dirs.append(m.group(1))
    except Exception:  # pylint: disable=broad-except
        pass
    local = {}
    srcn = os.path.normcase(project.src)
    for p, text in include_closure(cpp_path, dirs):
        in_src = os.path.normcase(os.path.abspath(p)).startswith(srcn)
        for m in re.finditer(r"virtual[^;{}()]*?(\w+)\s*\(", text):
            db.virtuals.add(m.group(1))
        for nm, mac in parse_defines(text).items():
            db.macros.setdefault(nm, mac)
            if in_src:
                local.setdefault(nm, mac)
        if in_src and p.endswith((".h", ".hpp")):
            toks, _ = S.tokenize(text)
            try:
                scan_functions(toks, types, db)
            except (S.ParseError, IndexError):
                pass
    db.local_macros = local
    for nm in list(db.helpers):
        if nm in db.virtuals:
            del db.helpers[nm]
    for nm, mac in local.items():
        if mac.params is None or not mac.body or len(mac.body) > 40:
            continue
        bt = [b.text for b in mac.body]
        if any(w in bt for w in SKIP_BODY | {"__asm", "##", "#", "__LINE__", "__FILE__", "{", "}", ";"}):
            continue
        db.helpers.setdefault(nm, []).append(Helper(nm, mac.params, [[] for _ in mac.params], mac.body, "expr", None,
                                                    [], is_macro=True))
    return db


# ------------------------------------------------------------------------------------ macro expansion

def split_call_args(toks, i):
    """toks[i] == '(' -> ([[tok]], index after ')')"""
    j = S.match_brace(toks, i)
    args, cur, depth = [], [], 0
    for k in range(i + 1, j):
        t = toks[k]
        if t.kind == "p" and t.text in "([{":
            depth += 1
        elif t.kind == "p" and t.text in ")]}":
            depth -= 1
        if t.kind == "p" and t.text == "," and depth == 0:
            args.append(cur)
            cur = []
        else:
            cur.append(t)
    if cur or args:
        args.append(cur)
    return args, j + 1


def expand_one(mac, args):
    out = []
    body = mac.body
    idx = {p: k for k, p in enumerate(mac.params or [])}
    i = 0
    while i < len(body):
        t = body[i]
        if t.text == "#" and i + 1 < len(body) and body[i + 1].text in idx:
            a = args[idx[body[i + 1].text]] if idx[body[i + 1].text] < len(args) else []
            out.append(S.Tok("str", '"' + " ".join(x.text for x in a).replace('"', '\\"') + '"', " "))
            i += 2
            continue
        if t.kind == "id" and t.text in idx:
            a = args[idx[t.text]] if idx[t.text] < len(args) else []
            pasted_l = out and out[-1].text == "##"
            if pasted_l:
                out.pop()
                if a and out:
                    out[-1] = S.Tok("id", out[-1].text + a[0].text, out[-1].ws)
                    out.extend(S.clone(x, " ") for x in a[1:])
                    i += 1
                    continue
            nxt_paste = i + 1 < len(body) and body[i + 1].text == "##"
            out.extend(S.clone(x, " ") for x in a)
            i += 1
            continue
        if t.text == "##":
            out.append(t)
            i += 1
            continue
        if out and out[-1].text == "##":
            out.pop()
            if out:
                out[-1] = S.Tok("id", out[-1].text + t.text, out[-1].ws)
                i += 1
                continue
        out.append(S.clone(t, " "))
        i += 1
    return out


def expand_macros(toks, db, line_of=None, depth=0):
    """Expand every macro invocation in toks (list of Tok). `line_of(i)` -> source line of toks[i]
    (for __LINE__). Returns (new tokens, number of expansions)."""
    out, i, count = [], 0, 0
    while i < len(toks):
        t = toks[i]
        mac = db.macros.get(t.text) if t.kind == "id" else None
        if t.kind == "id" and t.text == "__LINE__" and line_of:
            out.append(S.Tok("num", str(line_of(i)), t.ws))
            i += 1
            continue
        if mac is None or depth > 6 or (out and out[-1].text in (".", "->", "::")):
            out.append(t)
            i += 1
            continue
        if mac.params is None:
            body = [S.clone(b, " ") for b in mac.body]
            sub, c = expand_macros(body, db, (lambda _k, ln=(line_of(i) if line_of else 0): ln), depth + 1)
            sub[:1] = [S.clone(x, t.ws) for x in sub[:1]]
            out.extend(sub)
            count += 1 + c
            i += 1
            continue
        if i + 1 < len(toks) and toks[i + 1].text == "(":
            try:
                args, nxt = split_call_args(toks, i + 1)
            except S.ParseError:
                out.append(t)
                i += 1
                continue
            body = expand_one(mac, args)
            ln = line_of(i) if line_of else 0
            sub, c = expand_macros(body, db, lambda _k, ln=ln: ln, depth + 1)
            sub[:1] = [S.clone(x, t.ws) for x in sub[:1]]
            out.extend(sub)
            count += 1 + c
            i = nxt
            continue
        out.append(t)
        i += 1
    return out, count
