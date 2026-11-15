"""Name-based type knowledge harvested from the sources (no real semantic analysis):

  type_names   class / struct / union / enum / typedef names (for cast and declaration detection)
  name_kinds   identifier -> set of kinds of every declaration seen with that name:
               'int' (integral or enum), 'ptr' (pointer to anything but float), 'fp' (float/double,
               or pointer/array of them), 'obj' (class type: operators may be overloaded)
  ret_kinds    function name -> kinds of its declared return types

kind_of(name) is a conservative over-approximation: a name declared as float anywhere is 'fp'.
"""
import os
import re

from . import source as S

DECL_RE = re.compile(r"""(?:^|[;{}(,]|\bconst\b|\bstatic\b|\bunsigned\b|\bsigned\b)\s*
    (?P<type>(?:unsigned\s+|signed\s+|const\s+|volatile\s+)*[A-Za-z_]\w*(?:::\w+)*(?:\s+(?:int|long|char|short|double))?)
    (?P<ptr>(?:[ \t]*[*&])*)\s*\b(?P<name>[A-Za-z_]\w*)[ \t]*(?P<after>[;,=\[)(])""", re.X | re.M)
TYPE_RE = re.compile(r"\b(?:class|struct|union|enum)\s+([A-Za-z_]\w*)")
TYPEDEF_RE = re.compile(r"\btypedef\b[^;{]*?([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*;")
TYPEDEF_FN_RE = re.compile(r"\btypedef\b[^;]*?\(\s*(?:__\w+\s+)?\*\s*([A-Za-z_]\w*)\s*\)")
ENUM_BODY_RE = re.compile(r"\benum\b[^{;]*\{([^}]*)\}")


def _strip(text):
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r'"(?:\\.|[^"\\\n])*"', '""', text)
    return text


class TypeInfo:
    def __init__(self, dirs):
        self.dirs = list(dirs)
        self.type_names = set()
        self.name_kinds = {}
        self.name_types = {}
        self.enum_consts = set()
        texts = []
        for d in dirs:
            if not os.path.isdir(d):
                continue
            for fn in sorted(os.listdir(d)):
                if fn.endswith((".h", ".cpp", ".c")):
                    try:
                        texts.append(_strip(open(os.path.join(d, fn), encoding="latin-1").read()))
                    except OSError:
                        pass
        for t in texts:
            self.type_names.update(TYPE_RE.findall(t))
            self.type_names.update(TYPEDEF_RE.findall(t))
            self.type_names.update(TYPEDEF_FN_RE.findall(t))
            for body in ENUM_BODY_RE.findall(t):
                for part in body.split(","):
                    nm = part.split("=")[0].strip()
                    if re.match(r"^[A-Za-z_]\w*$", nm):
                        self.enum_consts.add(nm)
        self.type_names |= {"sVec3", "sVector3"} & self.type_names
        typedef_kind = {}
        for t in texts:
            for m in re.finditer(r"\btypedef\s+([^;{}()]*?)\s+([A-Za-z_]\w*)\s*;", t):
                typedef_kind[m.group(2)] = self.kind_of_type(m.group(1), "", typedef_kind)
        self.typedef_kind = typedef_kind
        for t in texts:
            for m in DECL_RE.finditer(t):
                ty, ptr, nm = m.group("type"), m.group("ptr"), m.group("name")
                base = ty.split()[-1]
                if base in S.KEYWORDS or nm in S.KEYWORDS or base in ("return", "else", "case", "goto", "new", "delete"):
                    continue
                if base not in S.BUILTIN_TYPES and base not in self.type_names:
                    continue
                k = self.kind_of_type(ty, ptr, typedef_kind)
                if m.group("after") == "(":
                    k = "fn:" + k
                else:
                    self.name_types.setdefault(nm, set()).add((" ".join(ty.split()) + " " + ptr.replace(" ", "")).strip())
                self.name_kinds.setdefault(nm, set()).add(k)

    def class_members(self, cls):
        """{member name: declared type text} of the data members of class/struct `cls` (header scan; methods
        and nested bodies skipped; inherited members are not included)."""
        if not hasattr(self, "_texts"):
            self._texts = None
        if self._texts is None:
            self._texts = []
            for d in self.dirs:
                for fn in sorted(os.listdir(d)):
                    if fn.endswith(".h"):
                        try:
                            self._texts.append(_strip(open(os.path.join(d, fn), encoding="latin-1").read()))
                        except OSError:
                            pass
        pat = re.compile(r"\b(?:class|struct)\s+%s\b[^;{]*\{" % re.escape(cls))
        out = {}
        for t in self._texts:
            m = pat.search(t)
            if not m:
                continue
            i, depth, chunk = m.end(), 1, []
            while i < len(t) and depth > 0:
                c = t[i]
                if c == "{":
                    depth += 1
                    if depth == 2:
                        chunk = []          # a method body or nested type: drop the pending text
                elif c == "}":
                    depth -= 1
                    if depth == 1:
                        chunk = []
                elif depth == 1:
                    if c == ";":
                        decl = " ".join("".join(chunk).split())
                        chunk = []
                        decl = re.sub(r"^(?:(?:public|private|protected)\s*:\s*)+", "", decl)
                        if decl and "(" not in decl and not decl.startswith(("typedef", "friend", "using", "enum", "struct", "class", "static")):
                            mm = re.match(r"^(.*?)(\s*[*&]*\s*)([A-Za-z_]\w*)\s*((?:\[[^\]]*\])*)$", decl)
                            if mm:
                                ty = (mm.group(1) + (" *" if "*" in mm.group(2) else "") + (" &" if "&" in mm.group(2) else "") + mm.group(4)).strip()
                                out[mm.group(3)] = ty
                    else:
                        chunk.append(c)
                i += 1
            if out:
                break
        return out

    def kind_of_type(self, ty, ptr, typedef_kind=None):
        words = ty.replace("const", " ").replace("volatile", " ").split()
        base = words[-1] if words else ""
        fp = base in S.FP_TYPES
        if typedef_kind and base in typedef_kind:
            tk = typedef_kind[base]
            if tk == "fp":
                fp = True
            elif not ptr.strip():
                return tk
        if fp:
            return "fp"
        if "*" in ptr:
            return "ptr"
        if base in S.INT_TYPES or base in ("unsigned", "signed") or "int" in words:
            return "int"
        if base == "void":
            return "void"
        if typedef_kind and base in typedef_kind:
            return typedef_kind[base]
        return "obj"

    def type_text(self, name):
        """The declared type of a member/global name when every declaration agrees, else None."""
        ts = self.name_types.get(name)
        if ts and len(ts) == 1 and not any(k.startswith("fn:") for k in self.name_kinds.get(name, ())):
            t = next(iter(ts))
            if "&" not in t and not t.startswith("static"):
                return t
        return None

    def kind_of(self, name):
        """'int' only when every declaration of the name is integral/pointer/enum; 'fp' when any is
        float; 'obj' when any is a class (overloaded operators) or the name is unknown."""
        if name in self.enum_consts:
            return "int"
        ks = self.name_kinds.get(name)
        if not ks:
            return "unknown"
        ks = {k[3:] if k.startswith("fn:") else k for k in ks}
        if "fp" in ks:
            return "fp"
        if "obj" in ks:
            return "obj"
        if ks <= {"int", "ptr"}:
            return "int" if "ptr" not in ks else ("ptr" if ks == {"ptr"} else "int")
        return "unknown"
