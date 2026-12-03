#!/usr/bin/env python
"""ps2rename.py - class-aware, overload-aware renamer: placeholder methods (FUN_xxxxxxxx, VTable0xNN) -> PS2 names (worker rn1)

usage: python tools/ps2rename.py [--tsv build/ps1/ps2_names.tsv] [--medium] SELECTOR [--dry-run | --apply]
                                 [--allow-overloads] [--fix-log BUILD.log]
  SELECTOR (at least one):  --class cFoo   rows whose our class is cFoo (and, for virtual slots, the whole family rooted
                                           anywhere above/below cFoo that these rows touch)
                            --root cObject every virtual slot family whose root (topmost declaring class) is cObject
                            --unit foo.cpp rows of that unit
                            --all          every row (use with --medium and care)
  Bands: HIGH only; --medium adds MEDIUM; LOW never. Rows flagged A! or X! are listed and skipped (never renamed).
  Output ends with a line `SUMMARY applied=N skipped=M` and one `SKIP <kind> ...` line per skipped token.

What it renames (names only, code unchanged; the gate is a full cmp against the baseline):
  FUN_xxxxxxxx   address-unique token: every use in src/*.h|cpp and tools/stub_addresses.txt (outside string and
                 character literals, annotation lines untouched).
  VTable0xNN     a virtual slot is a FAMILY: the topmost class declaring it plus every descendant that declares it too.
                 The whole family is renamed together or not at all. Scope: declarations/inline bodies inside family
                 class bodies; out-of-line definitions `cX::VTable0xNN`; unqualified/this-> uses inside member function
                 bodies of family classes; `Y::VTable0xNN` for Y in the family. Calls through a pointer or reference
                 (`p->VTable0xNN(`) are resolved from compile errors: build, then run again with --fix-log LOG
                 (C2039 names the class the lookup failed in; C2065 uses the enclosing member function).
Skips (logged, never hand-edited around): SPLIT (rows of one family give different names), COLLISION (the new name is
  already declared in a family class or as a FUN_/VTable0x of the same class), OVERLOAD (two tokens of one class map to
  one name; --allow-overloads accepts), CLASSMISMATCH (the row's PS2 class differs from the class mapping), NAME
  (operator, ctor, dtor, macro/keyword or not an identifier), FLAG (A!/X!), NOTFOUND (token no longer in src; this is
  how re-runs stay idempotent).
Never commit the TSV (derived from PS2 files).
"""
import argparse
import collections
import csv
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PH = re.compile(r'^(FUN_[0-9a-fA-F]{8}|VTable0x[0-9a-fA-F]+)$')
IDENT = re.compile(r'^[A-Za-z_]\w*$')
DENY = set('''PlaySound GetObject LoadImage DrawText CreateWindow CreateFile GetMessage SendMessage PostMessage
LoadString LoadCursor LoadIcon LoadMenu CreateDialog DialogBox MessageBox SetPort GetClassName GetFileSize
DeleteFile CopyFile MoveFile FindFirstFile GetCurrentTime GetTickCount Rectangle Polygon Ellipse Arc Chord Pie
TextOut SetPixel GetPixel Yield GetProp SetProp RemoveProp RegisterClass UnregisterClass CreateEvent OpenEvent
CreateMutex OpenMutex CreateSemaphore GetModuleHandle GetUserName GetComputerName LoadLibrary CreateProcess
GetCommandLine GetEnvironmentVariable SetCursor ShowCursor GetCursor SetFocus GetFocus CreateFont CreateBitmap
CreatePen CreateBrush DrawIcon DrawEdge FillRect FrameRect InvertRect near far min max small interface
new delete this class struct int float char void if else for while do switch case default return''' .split())
SCAN = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*.*?\*/', re.S)
ANNOT = re.compile(r'^\s*//\s*(FUNCTION|STUB|SYNTHETIC|LIBRARY|GLOBAL|VTABLE|TEMPLATE):\s*LEGORACERS2')


def mask(text, keep_comments=False):
    """blank string/char literals and comments (same length, newlines kept)"""
    def f(m):
        s = m.group(0)
        if keep_comments and (s.startswith('//') or s.startswith('/*')):
            return s
        return re.sub(r'[^\n]', ' ', s)
    return SCAN.sub(f, text)


class Tree:
    def __init__(self):
        self.files = {}
        for p in sorted(glob.glob(os.path.join(ROOT, 'src', '*.h')) + glob.glob(os.path.join(ROOT, 'src', '*.cpp'))
                        + [os.path.join(ROOT, 'tools', 'stub_addresses.txt')]):
            self.files[p] = open(p, encoding='latin-1', newline='').read()
        self.classes = {}      # name -> list of (path, body_start, body_end)
        self.bases = collections.defaultdict(set)
        self.reindex()

    def reindex(self):
        self.masked = {p: mask(t) for p, t in self.files.items() if p.endswith(('.h', '.cpp'))}
        self.classes = collections.defaultdict(list)
        self.bases = collections.defaultdict(set)
        self.alias = {}
        for m in self.masked.values():
            for mo in re.finditer(r'\btypedef\s+(?:class\s+|struct\s+)?([cs][A-Z]\w*)\s+([cs][A-Z]\w*)\s*;', m):
                self.alias[mo.group(2)] = mo.group(1)
        pat = re.compile(r'\b(?:class|struct)\s+(?:__declspec\s*\([^)]*\)\s*)?(\w+)\s*(?::\s*([^{;]*?))?\s*\{')
        for p, m in self.masked.items():
            for mo in pat.finditer(m):
                name = mo.group(1)
                start = mo.end()
                end = match_brace(m, start - 1)
                self.classes[name].append((p, start, end))
                for b in (mo.group(2) or '').split(','):
                    b = re.sub(r'\b(public|private|protected|virtual)\b', '', b).strip()
                    if b and IDENT.match(b):
                        self.bases[name].add(self.alias.get(b, b))

    def ancestors(self, c, seen=None):
        seen = seen if seen is not None else set()
        for b in self.bases.get(c, ()):
            if b not in seen:
                seen.add(b)
                self.ancestors(b, seen)
        return seen

    def declares(self, c, tok):
        for p, s, e in self.classes.get(c, ()):
            if re.search(r'\b' + re.escape(tok) + r'\b', self.masked[p][s:e]):
                return True
        return False

    def class_has_member(self, c, name):
        for p, s, e in self.classes.get(c, ()):
            if re.search(r'\b' + re.escape(name) + r'\s*\(', self.masked[p][s:e]):
                return True
        return False


def match_brace(m, i):
    d = 0
    n = len(m)
    while i < n:
        ch = m[i]
        if ch == '{':
            d += 1
        elif ch == '}':
            d -= 1
            if d == 0:
                return i
        i += 1
    return n


def load_rows(tsv, medium):
    rows = list(csv.DictReader(open(tsv, encoding='utf-8'), delimiter='\t'))
    bands = {'HIGH'} | ({'MEDIUM'} if medium else set())
    return [r for r in rows if r['band'] in bands]


def load_classmap(tsv):
    p = os.path.join(os.path.dirname(tsv), 'ps2_names_classes.tsv')
    m = {}
    if os.path.exists(p):
        for r in csv.DictReader(open(p, encoding='utf-8'), delimiter='\t'):
            m[r['our_class']] = r['ps2_class']
    return m


def ps2_parts(r):
    n = r['ps2_name']
    base = n.split('(')[0] if 'operator' not in n else n
    cls, _, meth = base.rpartition('::')
    return cls, meth


def split_our(name):
    cls, _, tok = name.rpartition('::')
    return cls, tok


def replace_tokens(text, spans_ok, mapping, mtext):
    """replace identifiers (keys of mapping) inside the allowed spans of text; mtext = masked text"""
    out = []
    last = 0
    for s, e in spans_ok:
        for mo in re.finditer(r'\b\w+\b', mtext[s:e]):
            w = mo.group(0)
            if w in mapping:
                a = s + mo.start()
                out.append((a, a + len(w), mapping[w]))
    out.sort()
    res = []
    pos = 0
    for a, b, new in out:
        if a < pos:
            continue
        res.append(text[pos:a])
        res.append(new)
        pos = b
    res.append(text[pos:])
    return ''.join(res), len(out)


def function_bodies(masked):
    """top-level out-of-line member definitions: yield (class, method, body_start, body_end) (indexes into masked)"""
    i = 0
    n = len(masked)
    depth = 0
    res = []
    pat = re.compile(r'\b(\w+)::(~?\w+|operator\s*[^\s(]+)\s*\(')
    while i < n:
        ch = masked[i]
        if ch == '{':
            depth += 1
        elif ch == '}':
            depth -= 1
        elif depth == 0 and ch.isalpha() or ch == '_':
            pass
        if depth == 0:
            mo = pat.match(masked, i) if (ch.isalpha() or ch == '_') and (i == 0 or not (masked[i - 1].isalnum() or masked[i - 1] in '_:')) else None
            if mo:
                # find '{' that opens the body before the next ';' at depth 0
                j = mo.end()
                par = 1
                while j < n and par:
                    if masked[j] == '(':
                        par += 1
                    elif masked[j] == ')':
                        par -= 1
                    j += 1
                k = j
                while k < n and masked[k] not in '{;':
                    k += 1
                if k < n and masked[k] == '{':
                    e = match_brace(masked, k)
                    res.append((mo.group(1), mo.group(2), k, e))
                    i = e + 1
                    continue
                i = k
                continue
        i += 1
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tsv', default=os.path.join(ROOT, 'build', 'ps1', 'ps2_names.tsv'))
    ap.add_argument('--medium', action='store_true')
    ap.add_argument('--class', dest='cls', action='append', default=[])
    ap.add_argument('--root', action='append', default=[])
    ap.add_argument('--unit', action='append', default=[])
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--apply', action='store_true')
    ap.add_argument('--allow-overloads', action='store_true')
    ap.add_argument('--fix-log')
    a = ap.parse_args()
    t = Tree()
    if a.fix_log:
        return fix_calls(t, a)
    if not (a.cls or a.root or a.unit or a.all):
        ap.error('need a selector')
    rows = load_rows(a.tsv, a.medium)
    cmap = load_classmap(a.tsv)
    skips = []
    applied = 0

    def skip(kind, what, why=''):
        skips.append('SKIP %s %s %s' % (kind, what, why))

    # ---- candidate rows
    skip_all = skip
    cand = []
    for r in rows:
        cls, tok = split_our(r['our_name'])
        cls = t.alias.get(cls, cls)
        if not PH.match(tok) or (not tok.startswith(('FUN_', 'VTable0x'))):
            continue
        pcls, meth = ps2_parts(r)
        if tok.startswith('VTable0x') and cls and not t.declares(cls, tok):
            continue   # already renamed (idempotent re-run) or no longer declared
        picked = a.all or (cls in a.cls) or (r['our_unit'] in a.unit) or (
            tok.startswith('VTable0x') and family_root(t, cls, tok) in a.root)
        sk = skip_all if picked else (lambda *x: None)
        if 'A!' in r['evidence'] or 'X!' in r['evidence']:
            sk('FLAG', r['our_name'], r['evidence'])
            continue
        if not IDENT.match(meth) or meth in DENY or meth == pcls or meth.startswith('~') or '@' in meth:
            sk('NAME', r['our_name'], r['ps2_name'])
            continue
        if cls and cls in cmap and cmap[cls] != pcls and not a.medium:
            sk('CLASSMISMATCH', r['our_name'], '%s vs %s' % (cmap[cls], pcls))
            continue
        cand.append((cls, tok, meth, r))
    # ---- selection
    sel_tokens = set()
    sel_fam_slots = set()
    for cls, tok, meth, r in cand:
        pick = a.all or (cls in a.cls) or (r['our_unit'] in a.unit)
        if tok.startswith('VTable0x'):
            root = family_root(t, cls, tok)
            if root in a.root:
                pick = True
            if pick:
                sel_fam_slots.add((root, tok))
        elif pick:
            sel_tokens.add(tok)
    # ---- FUN tokens
    byfun = collections.defaultdict(set)
    for cls, tok, meth, r in cand:
        if tok in sel_tokens and tok.startswith('FUN_'):
            byfun[tok].add(meth)
    plan = {}
    perclass = collections.defaultdict(lambda: collections.defaultdict(list))
    for tok, names in sorted(byfun.items()):
        if len(names) > 1:
            skip('SPLIT', tok, ','.join(sorted(names)))
            continue
        new = next(iter(names))
        owners = [c for c in t.classes if t.declares(c, tok)]
        if not any(re.search(r'\b' + tok + r'\b', m) for m in t.masked.values()):
            skip('NOTFOUND', tok)
            continue
        if any(body_has_static(t, c, tok) for c in owners) or body_has_static(t, None, tok):
            skip('STATICS', tok, 'function-local static in the body (D10: .bss order)')
            continue
        if owners:
            c = owners[0]
            near = {c} | t.ancestors(c) | {x for x in t.classes if c in t.ancestors(x)}
            if any(t.class_has_member(x, new) for x in near):
                if not a.allow_overloads:
                    skip('COLLISION', tok, '%s::%s already declared' % (c, new))
                    continue
            perclass[c][new].append(tok)
        else:
            if any(re.search(r'\b' + new + r'\b', m) for m in t.masked.values()):
                skip('COLLISION', tok, 'free function: %s exists elsewhere' % new)
                continue
        plan[tok] = new
    for c, d in perclass.items():
        for new, toks in d.items():
            if len(toks) > 1 and not a.allow_overloads:
                for tk in toks:
                    plan.pop(tk, None)
                skip('OVERLOAD', ' '.join(toks), '-> %s::%s' % (c, new))
    # tokens with the same new name whose classes are related (same, base, derived) would overload/hide each other
    if not a.allow_overloads:
        own = {}
        for tok in plan:
            own[tok] = [c for c in t.classes if t.declares(c, tok)]
        toks = sorted(plan)
        for i, x in enumerate(toks):
            for y in toks[i + 1:]:
                if x in plan and y in plan and plan[x] == plan[y]:
                    rel = any(c1 == c2 or c1 in t.ancestors(c2) or c2 in t.ancestors(c1)
                              for c1 in own[x] for c2 in own[y])
                    if rel:
                        skip('OVERLOAD', '%s %s' % (x, y), '-> %s (related classes)' % plan[x])
                        plan.pop(x)
                        plan.pop(y)
    # ---- vtable families
    fam_plans = []
    for root, tok in sorted(sel_fam_slots):
        fam = family_members(t, root, tok)
        unk = sorted({b for c in fam | t.ancestors(root) for b in t.bases.get(c, ()) if b not in t.classes})
        if unk:
            skip('UNKNOWNBASE', '%s@%s' % (tok, root), 'base class not parsed: ' + ','.join(unk))
            continue
        mi = [c for c in fam if multi_root(t, c, tok)]
        if mi:
            skip('MULTIBASE', '%s@%s' % (tok, root), 'two bases declare the slot: ' + ','.join(sorted(mi)))
            continue
        names = collections.Counter()
        for cls, tk, meth, r in cand:
            if tk == tok and cls in fam:
                names[meth] += 1
        if not names:
            continue
        if len(names) > 1:
            skip('SPLIT', '%s@%s' % (tok, root), ','.join('%s:%d' % kv for kv in names.items()))
            continue
        new = next(iter(names))
        near = set(fam)
        for c in fam:
            near |= t.ancestors(c)
        near |= {c for c in t.classes if t.ancestors(c) & fam}
        bad = [c for c in sorted(near) if t.class_has_member(c, new)]
        st = [c for c in sorted(fam) if body_has_static(t, c, tok)]
        if st:
            skip('STATICS', '%s@%s' % (tok, root), 'function-local static in %s (D10: .bss order)' % ','.join(st))
            continue
        if bad:
            skip('COLLISION', '%s@%s' % (tok, root), '%s already in %s' % (new, ','.join(bad)))
            continue
        fam_plans.append((root, tok, new, fam))
    # ---- report / apply
    new_files = dict(t.files)
    nedits = 0
    if plan:
        mapping = dict(plan)
        for p, text in t.files.items():
            if p.endswith('.txt'):
                nt = re.sub(r'\b(FUN_[0-9a-fA-F]{8})\b', lambda m: mapping.get(m.group(1), m.group(1)), text)
            else:
                nt = rename_nonannot(text, mapping)
            if nt != text:
                new_files[p] = nt
                nedits += 1
        applied += len(plan)
        for tok, new in sorted(plan.items()):
            print('RENAME %s -> %s' % (tok, new))
    for root, tok, new, fam in fam_plans:
        edits = rename_family(t, new_files, fam, tok, new)
        print('FAMILY %s@%s -> %s  (%d classes, %d edits)' % (tok, root, new, len(fam), edits))
        applied += 1
        t_masked_refresh(t, new_files)
    if a.apply and not a.dry_run:
        with open(os.path.join(ROOT, 'build', 'ps2rename_ledger.tsv'), 'a') as lf:
            for root, tok, new, fam in fam_plans:
                lf.write('%s\t%s\t%s\n' % (tok, new, ','.join(sorted(fam))))
        for p, text in new_files.items():
            if text != t.files[p]:
                open(p, 'w', encoding='latin-1', newline='').write(text)
    for s in skips:
        print(s)
    print('SUMMARY applied=%d skipped=%d%s' % (applied, len(skips), '' if a.apply else ' (dry run)'))
    return 0


def t_masked_refresh(t, new_files):
    for p, text in new_files.items():
        if p in t.masked:
            t.masked[p] = mask(text)


def rename_nonannot(text, mapping):
    """replace identifiers everywhere except in string/char literals and annotation lines (comments included)"""
    keep = mask(text, keep_comments=True)  # literals blanked, comments kept
    lines = text.split('\n')
    klines = keep.split('\n')
    out = []
    for ln, kl in zip(lines, klines):
        if ANNOT.match(ln) or not re.search(r'\b(' + '|'.join(map(re.escape, mapping)) + r')\b', kl):
            out.append(ln)
            continue
        res = []
        pos = 0
        for mo in re.finditer(r'\b\w+\b', kl):
            w = mo.group(0)
            if w in mapping:
                res.append(ln[pos:mo.start()])
                res.append(mapping[w])
                pos = mo.end()
        res.append(ln[pos:])
        out.append(''.join(res))
    return '\n'.join(out)


def family_root(t, cls, tok):
    """topmost ancestor (or cls itself) that declares tok"""
    decl = [anc for anc in t.ancestors(cls) if t.declares(anc, tok)]
    tops = [x for x in decl if not any(t.declares(y, tok) for y in t.ancestors(x))]
    return sorted(tops)[0] if tops else cls


def body_has_static(t, cls, tok):
    """True when the definition of method tok (of class cls, or any class when cls is None) contains a function-local static"""
    rx = re.compile(r'static(?!_cast)')
    for p, m in t.masked.items():
        if tok not in m:
            continue
        for c, meth, s0, e0 in function_bodies(m):
            if meth == tok and (cls is None or t.alias.get(c, c) == cls) and rx.search(m[s0:e0]):
                return True
        if cls is not None:
            for cp, s0, e0 in t.classes.get(cls, ()):
                if cp != p:
                    continue
                for mo in re.finditer(r'' + tok + r'\s*\([^;{}]*\)[^;{}]*\{', m[s0:e0]):
                    b = s0 + mo.end() - 1
                    if rx.search(m[b:match_brace(m, b)]):
                        return True
        else:
            for mo in re.finditer(r'' + tok + r'\s*\([^;{}]*\)[^;{}]*\{', m):
                b = mo.end() - 1
                if rx.search(m[b:match_brace(m, b)]):
                    return True
    return False


def multi_root(t, cls, tok):
    """True when cls declares tok and two unrelated ancestors declare it too (two bases = two different slots)"""
    decl = [anc for anc in t.ancestors(cls) if t.declares(anc, tok)]
    tops = [x for x in decl if not any(t.declares(y, tok) for y in t.ancestors(x))]
    return len(tops) > 1


def family_members(t, root, tok):
    fam = {root}
    for c in list(t.classes):
        if c != root and root in t.ancestors(c) and t.declares(c, tok):
            fam.add(c)
    return fam


def unrelated_bases(t, fam):
    """classes of fam with more than one base chain (multiple inheritance): their slot index may belong to either base"""
    return sorted(c for c in fam if len(t.bases.get(c, ())) > 1)


def rename_family(t, files, fam, tok, new):
    """edit `files` (path -> text) for one family; returns the number of edits"""
    n = 0
    for p, text in list(files.items()):
        if not p.endswith(('.h', '.cpp')):
            mg = re.compile(r'\?%s@(%s)@@' % (tok, '|'.join(map(re.escape, fam))))
            if mg.search(text):
                files[p] = text = mg.sub(lambda m: '?%s@%s@@' % (new, m.group(1)), text)
                n += 1
            if re.search(r'\b(%s)::%s\b' % ('|'.join(map(re.escape, fam)), tok), text):
                nt = re.sub(r'\b(%s)::%s\b' % ('|'.join(map(re.escape, fam)), tok),
                            lambda m: m.group(1) + '::' + new, text)
                files[p] = nt
                n += 1
            continue
        m = mask(text)
        spans = []
        desc = set(fam) | {c for c in t.classes if t.ancestors(c) & fam}
        for c in desc:
            for cp, s, e in t.classes.get(c, ()):
                if cp == p:
                    spans.append((s, e))
        for c, meth, s, e in function_bodies(m):
            if t.alias.get(c, c) in desc:
                spans.append((s, e))
                # the declarator `cX::VTable0xNN(` handled below
        names = set(fam) | {k for k, v in t.alias.items() if v in fam}
        edits = []
        for s, e in spans:
            for mo in re.finditer(r'\b' + tok + r'\b', m[s:e]):
                a0 = s + mo.start()
                before = m[max(0, a0 - 2):a0]
                if before.endswith('->') or before.endswith('.'):
                    pre = m[max(0, a0 - 6):a0]
                    if not pre.endswith('this->'):
                        continue
                if before.endswith('::'):
                    q = re.search(r'(\w+)::$', m[max(0, a0 - 80):a0])
                    if q and t.alias.get(q.group(1), q.group(1)) not in fam:
                        continue
                edits.append((a0, a0 + len(tok)))
        for mo in re.finditer(r'\b(%s)::%s\b' % ('|'.join(map(re.escape, fam)), tok), m):
            edits.append((mo.end() - len(tok), mo.end()))
        edits = sorted(set(edits))
        if edits:
            res = []
            pos = 0
            for a0, b0 in edits:
                if a0 < pos:
                    continue
                res.append(text[pos:a0])
                res.append(new)
                pos = b0
                n += 1
            res.append(text[pos:])
            files[p] = ''.join(res)
    return n


ERR = re.compile(r"^(?P<file>[^\(\n]+)\((?P<line>\d+)\) : error C(?P<code>2039|2065): '(?P<id>VTable0x[0-9a-fA-F]+|FUN_[0-9a-fA-F]{8}|[A-Za-z_]\w*)'(?: : (?:is not a member of|undeclared identifier)(?: '(?P<cls>\w+)')?)?")


def enclosing_class(t, path, line):
    key = None
    for k in t.masked:
        if os.path.normcase(k) == os.path.normcase(os.path.abspath(path)):
            key = k
    if not key:
        return None
    m = t.masked[key]
    off = sum(len(x) + 1 for x in m.split(chr(10))[:line - 1])
    for c, meth, s, e in function_bodies(m):
        if s <= off <= e:
            return t.alias.get(c, c)
    for c, lst in t.classes.items():
        for cp, s, e in lst:
            if cp == key and s <= off <= e:
                return c
    return None


def fix_calls(t, a):
    """resolve `p->OldName(` call sites from the compile log: C2039 'Old' is not a member of 'cFoo' -> the family name"""
    # the old->new map is rebuilt from the ledger the last --apply printed in the log's neighbour file
    led = os.path.join(ROOT, 'build', 'ps2rename_ledger.tsv')
    if not os.path.exists(led):
        print('no ledger', led)
        return 1
    fams = []  # (tok, new, fam)
    for ln in open(led):
        tok, new, fam = ln.rstrip('\n').split('\t')
        fams.append((tok, new, set(fam.split(','))))
    done = 0
    edits = collections.defaultdict(list)
    for ln in open(a.fix_log, encoding='latin-1', errors='replace'):
        mo = ERR.match(ln)
        if not mo or not mo.group('id').startswith('VTable0x'):
            continue
        tok = mo.group('id')
        cls = mo.group('cls')
        path = mo.group('file').strip()
        if not os.path.isabs(path):
            path = os.path.join(ROOT, path)
        cands = set()
        if cls is None and mo.group('id').startswith('VTable'):
            cls = enclosing_class(t, path, int(mo.group('line')))
        for tk, new, fam in fams:
            if tk == tok and (cls is None or cls in fam or fam & t.ancestors(cls)):
                cands.add(new)
        if len(cands) == 1:
            edits[path].append((int(mo.group('line')), tok, next(iter(cands))))
        else:
            print('UNRESOLVED', ln.strip(), sorted(cands))
    for p, lst in edits.items():
        key = None
        for k in t.files:
            if os.path.normcase(k) == os.path.normcase(os.path.abspath(p)):
                key = k
        if not key:
            print('NOFILE', p)
            continue
        lines = t.files[key].split('\n')
        for ln, tok, new in sorted(set(lst)):
            lines[ln - 1] = re.sub(r'\b' + tok + r'\b', new, lines[ln - 1])
            done += 1
        if a.apply:
            open(key, 'w', encoding='latin-1', newline='').write('\n'.join(lines))
    print('FIXED %d call sites' % done)
    return 0


if __name__ == '__main__':
    sys.exit(main())
