#!/usr/bin/env python
"""rename_scope.py - name-lookup check for tools/rename_apply.py (worker names2, notes/naming_pass.md).

A rename must never change which entity an identifier binds to. The compiler only catches the cases where the
new binding does not type-check (controlconfig.cpp:481: a renamed derived `Begin` hid the renamed base `Begin`
and the call failed on the argument count); a compatible signature would bind silently. This module models
C++ unqualified lookup over our class hierarchy from the source text alone:

  USE     every unqualified identifier (not after `.`, `->` or `::`) inside a member-function body (out-of-line
          `X::f(...) {}` in any file, or an inline body inside a class) resolves to the nearest class in the
          hierarchy of the enclosing class that declares it, else to "global". After the renames the same use
          (renamed) must resolve to the same class. A difference = the token that now sits nearer (the hider) is
          dropped; when the nearer name is not a rename, the used token is dropped.
  LOCAL   inside any function body (free or member): the new name is already an unqualified identifier there
          (a local, a parameter, another global, a member) while the old token is used unqualified -> dropped.
  HIDE    a class and one of its ancestors end up with one name that comes from two different source tokens:
          if the ancestor's declaration is virtual -> the renamed derived method would OVERRIDE it (vtable change);
          otherwise it hides it, which changes member-access calls `obj->name()` on derived objects when the
          ancestor's token is used through `.`/`->` anywhere. Both -> the renamed one (derived first) is dropped.
          A hide whose ancestor token is never used through member access is harmless and only counted.
Comments and string/character literals are blanked before parsing. Templates, namespaces, using-declarations
and friend lookups are not modelled (the tree has almost none); the build + tools/rename_callcmp.py are the
backstop.
"""
import collections
import re

STRIP = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
IDENT = re.compile(r'[A-Za-z_]\w*')
KEYWORDS = set('''auto bool break case catch char class const const_cast continue default delete do double
dynamic_cast else enum explicit extern false float for friend goto if inline int long mutable new operator private
protected public register reinterpret_cast return short signed sizeof static static_cast struct switch template this
throw true try typedef typeid typename union unsigned using virtual void volatile wchar_t while __int64 __int32
__int16 __int8 __cdecl __stdcall __fastcall __declspec __asm _asm naked dllexport dllimport NULL'''.split())
CLASS_HEAD = re.compile(r'\b(class|struct|union)\s+(?:__declspec\s*\([^)]*\)\s*)?([A-Za-z_]\w*)\s*(?::([^{;]*))?$', re.S)
ENUM_HEAD = re.compile(r'\benum\b[^;{}]*$', re.S)
FUNC_HEAD = re.compile(r'(?:([A-Za-z_]\w*)\s*::\s*)?(~?[A-Za-z_]\w*|operator\s*\S+)\s*\([^;{}]*\)[^;{}]*$', re.S)


def blank(text):
    """comments and literals -> spaces (same length, newlines kept)"""
    return STRIP.sub(lambda m: re.sub(r'[^\n]', ' ', m.group(0)), text)


def match_brace(t, i):
    """t[i] == '{' -> index after the matching '}'"""
    d = 0
    n = len(t)
    while i < n:
        c = t[i]
        if c == '{':
            d += 1
        elif c == '}':
            d -= 1
            if d == 0:
                return i + 1
        i += 1
    return n


def uses_in(t, lo, hi):
    """unqualified identifier uses in t[lo:hi] -> list of identifiers, and member-access uses (after . or ->)"""
    unq, acc = [], []
    for m in IDENT.finditer(t, lo, hi):
        s = m.group(0)
        if s in KEYWORDS or s[0].isdigit():
            continue
        j = m.start() - 1
        while j >= lo and t[j] in ' \t\r\n':
            j -= 1
        p2 = t[j - 1:j + 1] if j >= 1 else ''
        if p2 == '->' or (j >= 0 and t[j] == '.'):
            acc.append(s)
        elif p2 == '::':
            k = j - 2
            while k >= lo and t[k] in ' \t':
                k -= 1
            if k >= lo and (t[k].isalnum() or t[k] == '_' or t[k] == '>'):
                continue          # X::name: qualified lookup, not modelled
            unq.append(s)         # ::name = global (treated as unqualified; a global keeps resolving to global)
        else:
            unq.append(s)
    return unq, acc


class Model:
    def __init__(self, texts):
        self.bases = collections.defaultdict(list)     # class -> [base, ...]
        self.decl = collections.defaultdict(set)       # class -> names declared at class scope (methods, data)
        self.virt = collections.defaultdict(set)       # class -> names declared virtual in it
        self.bodies = []                               # (class or None, unqualified uses, set of them)
        self.access = collections.Counter()            # identifier -> member-access uses in the tree
        # member-rename mode (sav36): offsets into the raw text, so a renamer can edit exactly
        self.spans = collections.defaultdict(list)     # class -> [(path, body_lo, body_hi)] (inside the braces)
        self.body_spans = []                           # (path, class or None, lo, hi) one per function definition
        for p, raw in texts.items():
            if not p.endswith(('.h', '.cpp', '.inl')):
                continue
            t = blank(raw)
            self._scan(t, 0, len(t), None, p)

    def _scan(self, t, lo, hi, cls, path):
        """walk t[lo:hi] at one scope level: classes, function bodies, nested blocks"""
        i, last = lo, lo
        while i < hi:
            c = t[i]
            if c in ';}':
                last = i + 1
                i += 1
                continue
            if c != '{':
                i += 1
                continue
            head = t[last:i]
            end = match_brace(t, i)
            cm = CLASS_HEAD.search(head)
            tail = re.sub(r'__declspec\s*\([^)]*\)', ' ', head[cm.end(1):]) if cm else ''
            if cm and not FUNC_HEAD.search(tail) or (cm and cm.group(3) is not None and '(' not in tail):
                name = cm.group(2)
                if cm.group(3):
                    for b in re.findall(r'(?:public|protected|private|virtual|\s)*([A-Za-z_]\w*)\s*(?:,|$)', cm.group(3).strip()):
                        if b not in KEYWORDS:
                            self.bases[name].append(b)
                self._class_body(t, i + 1, end - 1, name, path)
            elif ENUM_HEAD.search(head):
                pass
            else:
                hc = re.sub(r'(?m)^[ \t]*#[^\n]*', lambda _m: ' ' * len(_m.group(0)), head)
                fm = None
                for _x in FUNC_HEAD.finditer(hc):
                    fm = _x
                if fm:
                    owner = fm.group(1) or cls
                    unq, acc = uses_in(t, last + fm.start(), end)     # parameter list + body
                    self.bodies.append((owner, unq, set(unq)))
                    self.access.update(acc)
                    self.body_spans.append((path, owner, last + fm.start(), end))
                else:
                    # extern "C" {, an initialiser list `= { ... }`, or a block we do not understand: recurse flat
                    if re.search(r'=\s*$', head):
                        pass
                    else:
                        self._scan(t, i + 1, end - 1, cls, path)
            i = end
            last = end

    def _class_body(self, t, lo, hi, name, path, register=True):
        i, last = lo, lo
        depth1 = []
        if register:
            self.spans[name].append((path, lo, hi))
        while i < hi:
            c = t[i]
            if c == '{':
                head = t[last:i]
                end = match_brace(t, i)
                cm = CLASS_HEAD.search(head)
                if cm:
                    self._class_body(t, i + 1, end - 1, cm.group(2), path)      # nested class: its own scope
                    depth1.append(head[:cm.start()])
                elif re.search(r'\b(?:union|struct|class)\s*$', re.sub(r'__declspec\s*\([^)]*\)', ' ', head)):
                    # anonymous aggregate: its members are members of this class (no scope of their own)
                    self._class_body(t, i + 1, end - 1, name, path, register=False)
                    depth1.append(head)
                elif ENUM_HEAD.search(head):
                    # enumerators are class-scope names
                    self.decl[name].update(IDENT.findall(re.sub(r'=[^,}]*', '', t[i + 1:end - 1])))
                    depth1.append(head)
                else:
                    depth1.append(head)
                    hc = re.sub(r'(?m)^[ \t]*#[^\n]*', lambda _m: ' ' * len(_m.group(0)), head)
                    fm = None
                    for _x in FUNC_HEAD.finditer(hc):
                        fm = _x
                    if fm:
                        self._member_decl(name, head)
                        unq, acc = uses_in(t, last + fm.start(), end)
                        self.bodies.append((name, unq, set(unq)))
                        self.access.update(acc)
                        self.body_spans.append((path, name, last + fm.start(), end))
                i = end
                last = end
                continue
            if c == ';':
                self._member_decl(name, t[last:i])
                depth1.append(t[last:i + 1])
                last = i + 1
            i += 1
        # class-scope declarations are uses too (member types, default arguments)
        unq, acc = uses_in(''.join(depth1), 0, len(''.join(depth1)))
        self.bodies.append((name, unq, set(unq)))

    def _member_decl(self, cls, s):
        s = re.sub(r'\b(?:public|protected|private)\s*:', ' ', s).strip()
        if not s or s.startswith(('typedef', 'friend', 'using')):
            if s.startswith('typedef'):
                ids = IDENT.findall(s)
                if ids:
                    self.decl[cls].add(ids[-1])
            return
        fm = re.search(r'(~?[A-Za-z_]\w*)\s*\(', s)
        if fm and not re.match(r'[^(]*\(\s*\*', s[fm.start():]):       # method (not a function-pointer member)
            n = fm.group(1)
            if n not in KEYWORDS:
                self.decl[cls].add(n)
                if re.search(r'\bvirtual\b', s[:fm.start()]):
                    self.virt[cls].add(n)
            return
        # data members, possibly several: int a, b[3], c : 2;
        s2 = re.sub(r'\[[^\]]*\]|:\s*\d+|=[^,;]*', ' ', s)
        for part in s2.split(','):
            ids = [x for x in IDENT.findall(part) if x not in KEYWORDS]
            if ids:
                self.decl[cls].add(ids[-1])

    def chain(self, cls):
        """cls and its ancestors, nearest first (BFS)"""
        out, seen, q = [], set(), [cls]
        while q:
            c = q.pop(0)
            if c in seen:
                continue
            seen.add(c)
            out.append(c)
            q.extend(self.bases.get(c, ()))
        return out


def check(model, token_map, renamable=None):
    """-> (conflicts: [(candidate tokens, reason)], notes) for token_map {old: new}. Dropping any one candidate of a
    conflict resolves it. Pure; resolve() drops greedily and calls it again."""
    renamable = set(token_map) if renamable is None else renamable
    mp = token_map.get
    post_decl = {}

    def pdecl(c):
        d = post_decl.get(c)
        if d is None:
            d = post_decl[c] = {mp(x, x): x for x in model.decl.get(c, ())}
        return d

    chains = {}

    def resolve_pre(x, cls):
        for c in chains[cls]:
            if x in model.decl.get(c, ()):
                return c
        return None

    def resolve_post(n, cls):
        for c in chains[cls]:
            if n in pdecl(c):
                return c, pdecl(c)[n]
        return None, None

    news = collections.defaultdict(set)
    for o, n in token_map.items():
        news[n].add(o)
    conflicts, notes, seen = [], [], set()

    def add(cands, why):
        cands = tuple(sorted(c for c in cands if c in renamable and c in token_map))
        if cands and (cands, why) not in seen:
            seen.add((cands, why))
            conflicts.append((cands, why))
    for cls, unq, uset in model.bodies:
        # LOCAL: the new name already used unqualified in this body while the old token is used there too
        for x in uset:
            n = token_map.get(x)
            if n and n in uset and n not in token_map:
                add([x], 'LOCAL %s -> %s: %s already an identifier in a %s body' % (x, n, n, cls or 'free function'))
        if cls is None:
            continue
        if cls not in chains:
            chains[cls] = model.chain(cls)
        for x in uset:
            n = mp(x, x)
            if x not in token_map and x not in news:
                continue
            pre = resolve_pre(x, cls)
            post, src = resolve_post(n, cls)
            if pre == post:
                continue
            add([x, src], 'USE %s -> %s in a %s body: bound to %s before, %s after (via %s)' % (
                x, n, cls, pre or 'global', post or 'global', src))
    # HIDE / accidental override across the hierarchy
    hides = 0
    for d in list(model.decl):
        ch = model.chain(d)
        for n, y in pdecl(d).items():
            if y not in token_map and n not in news:
                continue
            for a in ch[1:]:
                z = pdecl(a).get(n)
                if z is None or z == y:
                    continue
                if y not in token_map and z not in token_map:
                    continue
                virt = any(z in model.virt.get(c, ()) for c in model.chain(a))
                if virt or model.access.get(z):
                    add([y, z], 'HIDE %s::%s (from %s) %s %s::%s (from %s)' % (
                        d, n, y, 'would override' if virt else 'hides (member-access uses of %s: %d)' % (z, model.access[z]),
                        a, n, z))
                else:
                    hides += 1
                break
    notes.append('harmless hides (ancestor token never used through member access): %d' % hides)
    return conflicts, notes


def resolve(model, token_map, max_rounds=500):
    """drop tokens greedily (the one in most conflicts first) until no conflict is left.
    -> (dropped [(token, new, reason)], notes); token_map is modified"""
    dropped, notes = [], []
    for _ in range(max_rounds):
        conflicts, notes = check(model, token_map)
        if not conflicts:
            break
        cnt = collections.Counter()
        why = {}
        for cands, w in conflicts:
            for c in cands:
                cnt[c] += 1
                why.setdefault(c, w)
        tok = max(sorted(cnt), key=lambda c: cnt[c])
        dropped.append((tok, token_map.pop(tok), '%s; %d conflict(s)' % (why[tok], cnt[tok])))
    return dropped, notes
