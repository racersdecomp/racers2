#!/usr/bin/env python
"""ilmap.py - REVERSE SEARCH: given a function and its target IL (a stage-1 ilsolve solve), generate SOURCE spellings
aimed at each winning IL edit and score every variant by canonical-IL distance to the target, running only the front
end (il1, 2026-11-28). A mapping becomes a measured search instead of a guess.

  python tools/ilmap.py 0xADDR --target SETDIR [--src FILE] [--beam 4] [--jobs 4] [--gens] [--no-confirm] [--out DIR]
  python tools/ilmap.py 0xADDR --target SETDIR --hint "statement at line 87 (`m_age = 0.0f;`) moved down past 2 ..."
  python tools/ilmap.py 0xADDR --spec-only --hint "<ilsolve human text>"   no target set (partial gain): write the
          hint variants as one fscore spec, then `tools/fscore.py 0xADDR --variant SPEC --others` scores them
  python tools/ilmap.py --selftest            re-find known mappings from their pre-fix source (git), ~30 s

SETDIR = a saved c2replay set whose IL for 0xADDR is the goal: ilsolve's `--out DIR/targets/0xADDR` (edit.json there
lists the IL edits with ilsolve's human text). --hint (repeatable) replaces edit.json: paste the `human` column of an
ilsolve solved.tsv row (split on ' + ' automatically). Without edit.json or --hint, the hints come from
ildiff.explain(ours, target) (fewer kinds) and --gens is switched on.

How it works
  * every candidate is compiled ONCE with cl.exe, front end only (c2replay.capture(fe_only=True): c2shim copies c1's
    IL and returns without running c2), about 1 s; distance = ildiff.distance(target, candidate) (0 = canonical IL equal).
  * edit-directed generators, one per ilsolve edit kind, read the edit's human text (statement text in backticks is
    used to relocate the line, so the target may come from an older tree):
      movestmt swapstmt movexblk movecall  move the statement up/down by n-1, n, n+1 statements (blank/comment skipped)
      stmtperm                             write the listed statements in the listed order
      name                                 `T ilm = <subexpr>;` before the statement, subexpr = each member-access chain
                                           of the statement whose base matches the IL value (T from the header decl)
      callname                             the call's result named in a local before the statement (T = return type)
      paramcopy                            `T p = p_x;` at entry, the body reads the local
      dupread / reuse                      a local's use replaced by its initialiser text / the initialiser by the local
      copy                                 `T c = v;` after the line, later reads of v read c
      merge                                the second local's declaration turned into an assignment of the first
      cmpswap condswap opsplit declinit    compare operands flipped / compound condition operands swapped /
                                           `v = X op Y` -> `v = X; v op= Y;` / two initialised declarations swapped
    Edits are applied in turn (beam over the stage-1 edit list); --gens adds every ilgens.py generator (ilinv's set:
    regscreen edits, permuter passes, scope / nb sweeps) as a last round.
  * the best variant at distance 0 is confirmed by tools/fscore.py --others (full back end, real score) and written as
    a fscore spec (spec.py: VARIANTS = {'ilmap': [(old function text, new function text)]}) to --out
    (default build/work-ilinv/map/0xADDR/), with result.json (trajectory, per-candidate distances).
Kinds without a generator (armswap, unname, unchain, tailonce, guard, ptrwalk, ...) are reported as residual.
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)
sys.path.insert(0, TOOLDIR)
import ilmeasure as M  # noqa: E402
import ildiff as D  # noqa: E402

HERE = M.HERE
CRLF, LF = chr(13) + chr(10), chr(10)
FE_SECONDS = []

# ---------------------------------------------------------------- capture / scoring (front end only)


def fe_capture(unit, text, tag):
    M._init()
    C = M._INIT[0]
    d = os.path.join(M.WORK, 'map_' + tag)
    os.makedirs(M.WORK, exist_ok=True)
    srcf = d + '.src.cpp'
    open(srcf, 'w', newline='').write(text)
    t0 = time.time()
    try:
        C.capture(unit, src=srcf, out=d, quiet=True, fe_only=True)
        return d
    except SystemExit:
        import shutil
        shutil.rmtree(d, ignore_errors=True)
        return None
    finally:
        FE_SECONDS.append(time.time() - t0)
        try:
            os.remove(srcf)
        except OSError:
            pass


def fe_distance(unit, text, tag, mangled, T):
    d = fe_capture(unit, text, tag)
    if d is None:
        return None
    try:
        return D.distance(T, D.FnIL(d, mangled))
    except Exception:  # pylint: disable=broad-except
        return None
    finally:
        M.release(d)


# ---------------------------------------------------------------- source helpers

MARK = re.compile(r'^\s*//\s*(FUNCTION|STUB|LIBRARY|VTABLE|GLOBAL|TEMPLATE|SYNTHETIC):')


def fn_span(lines, addr):
    """(start, end) line indexes of the function body text following its // FUNCTION marker (end exclusive)."""
    pat = re.compile(r'//\s*(FUNCTION|STUB):\s*LEGORACERS2\s+0x0*%x\b' % addr, re.I)
    s = next((i for i, l in enumerate(lines) if pat.search(l)), None)
    if s is None:
        raise SystemExit('ilmap: no // FUNCTION marker for 0x%x' % addr)
    e = next((i for i in range(s + 1, len(lines)) if MARK.match(lines[i])), len(lines))
    while e > s + 1 and (not lines[e - 1].strip() or lines[e - 1].strip().startswith('//')):
        e -= 1
    return s + 1, e


def code(l):
    t = l.strip()
    return bool(t) and not t.startswith('//')


def norm(t):
    return re.sub(r'\s+', ' ', t.strip())


def locate(lines, span, text, near=None):
    """index of the line whose text starts with `text` (ilsolve truncates long statements), nearest to `near`."""
    want = norm(text).rstrip('.').rstrip()
    if not want:
        return near if near is not None and span[0] <= near < span[1] else None
    hits = [i for i in range(*span) if norm(lines[i]).startswith(want[:70])]
    if not hits:
        hits = [i for i in range(*span) if want[:40] in norm(lines[i])]
    if not hits:
        return None
    return min(hits, key=lambda i: abs(i - near)) if near is not None else hits[0]


def stmt_end(lines, i, span):
    """a statement can span lines: extend while the line does not end in ; { } or :"""
    j = i
    while j < span[1] - 1 and not lines[j].rstrip().endswith((';', '{', '}', ':')):
        j += 1
    return j + 1


def stmts_from(lines, span, i, direction, cross=False):
    """code statement starts after (down) / before (up) line i inside the span; unless cross, only inside the
    statement's own block (a move out of an `if (p) {` block changes behaviour: il1 found one, 0x470ad0)"""
    out = []
    if direction == 'down':
        k = stmt_end(lines, i, span)
        while k < span[1]:
            if not cross and lines[k].strip().startswith('}'):
                break
            if code(lines[k]):
                out.append(k)
                k = stmt_end(lines, k, span)
            else:
                k += 1
    else:
        k = i - 1
        while k > span[0]:
            if not cross and lines[k].split('//')[0].rstrip().endswith('{'):
                break
            if code(lines[k]):
                # find the statement start (previous line ends a statement)
                s = k
                while s - 1 > span[0] and code(lines[s - 1]) and not lines[s - 1].rstrip().endswith((';', '{', '}', ':')):
                    s -= 1
                out.append(s)
                k = s - 1
            else:
                k -= 1
    return out


def indent_of(l):
    return l[:len(l) - len(l.lstrip())]


def eol(lines):
    return '\r\n' if any(l.endswith('\r\n') for l in lines[:50]) else '\n'


TYPE_CACHE = {}


def tnorm(t):
    """'unsigned  short *' -> 'unsigned short*'"""
    return re.sub(r'\s+([*&])', r'\1', re.sub(r'\s+', ' ', t.strip()))


CLASS_CACHE = {}


def class_body(cls):
    """declaration lines of class/struct `cls` in src/*.h (first definition found), [] if none"""
    if cls not in CLASS_CACHE:
        body = []
        rx = re.compile(r'^\s*(?:class|struct)\s+%s\b[^;]*$' % re.escape(cls))
        for f in sorted(glob.glob(os.path.join(ROOT, 'src', '*.h'))):
            ls = open(f, errors='replace').read().splitlines()
            for i, l in enumerate(ls):
                if rx.match(l):
                    for l2 in ls[i + 1:]:
                        if l2.startswith('};'):
                            break
                        body.append(l2)
                    break
            if body:
                break
        CLASS_CACHE[cls] = body
    return CLASS_CACHE[cls]


def header_type(member, cls=None):
    """declared type of a member / global / function (return type) by name: inside class `cls` first, else the most
    common declaration in src/*.h; None if unsure"""
    if (member, cls) in TYPE_CACHE:
        return TYPE_CACHE[(member, cls)]
    rx = re.compile(r'^\s*(?:static\s+|extern\s+|virtual\s+|inline\s+)*((?:(?:unsigned|signed|const)\s+)*[A-Za-z_][\w:]*(?:\s*\*+)?)\s+\**\s*%s\s*[;\[\(=,]'
                    % re.escape(member))

    def scan(src_lines):
        found = []
        for l in src_lines:
            m = rx.match(l)
            if m and m.group(1) not in ('return', 'else', 'delete', 'new', 'goto'):
                star = '*' if re.search(r'\*\s*%s\b' % re.escape(member), l) and '*' not in m.group(1) else ''
                found.append(tnorm(m.group(1)) + star)
        return found
    found = scan(class_body(cls)) if cls else []
    if not found:
        for f in glob.glob(os.path.join(ROOT, 'src', '*.h')):
            found += scan(open(f, errors='replace'))
    t = max(set(found), key=found.count) if found else None
    TYPE_CACHE[(member, cls)] = t
    return t


def fn_class(lines, span):
    m = re.search(r'\b(\w+)::~?\w+\s*\(',''.join(lines[span[0]:span[0] + 3]))
    return m.group(1) if m else None


def bare(t):
    return re.sub(r'\bconst\b|[*&\s]', '', t or '')


def local_decl(lines, span, name):
    """(index, type, init text or None) of the declaration of local `name` in the function"""
    rx = re.compile(r'^\s*((?:(?:unsigned|signed|const)\s+)*[A-Za-z_][\w:]*(?:\s*\*+|\s*&)?)\s*\b%s\b\s*(=\s*(.*?))?\s*;' % re.escape(name))
    for i in range(*span):
        m = rx.match(lines[i].split('//')[0])
        if m and m.group(1).split()[0] not in ('return', 'delete', 'else'):
            return i, tnorm(m.group(1)), m.group(3)
    # parameter
    head = ''.join(lines[span[0]:span[0] + 4])
    m = re.search(r'[\(,]\s*((?:(?:unsigned|signed|const)\s+)*[A-Za-z_][\w:]*(?:\s*\*+|\s*&)?)\s*\b%s\b' % re.escape(name), head)
    if m:
        return None, tnorm(m.group(1)), None
    return None, None, None


CHAIN = re.compile(r'(?<![\w.>])(?:\*\s*)?[A-Za-z_]\w*(?:\s*(?:\.|->)\s*[A-Za-z_]\w*|\[[^\[\]]+\])+')


def chains(text):
    """member-access chains in a statement, longest first, with their prefixes (a->b->c, a->b)"""
    out = []
    for m in CHAIN.finditer(text):
        s = m.group(0)
        parts = re.split(r'(\.|->|\[)', s)
        acc = parts[0]
        pre = []
        for k in range(1, len(parts), 2):
            acc = acc + parts[k] + parts[k + 1]
            pre.append(acc)
        for p in reversed(pre):
            if p not in out and not p.endswith(('(', '[')) and p.count('[') == p.count(']'):
                out.append(p)
    # bare members (implicit this)
    for m in re.finditer(r'(?<![\w.>])(m_\w+)\b(?!\s*\()', text):
        if m.group(1) not in out:
            out.append(m.group(1))
    # bare globals / cGameManager member macros (src/gmglobals.h: g_unk0x554484 = gm member at 0x8c)
    for m in re.finditer(r'(?<![\w.>])(g_\w+)\b(?!\s*\()', text):
        if m.group(1) not in out:
            out.append(m.group(1))
    return out


GM = {}


def gm_macros():
    """macro name -> (type, offset) from src/gmglobals.h (LR2_GM_MEMBER(T, off))"""
    if not GM:
        p = os.path.join(ROOT, 'src', 'gmglobals.h')
        if os.path.exists(p):
            for m in re.finditer(r'#define\s+(\w+)\s+LR2_GM_MEMBER\(\s*([^,]+?)\s*,\s*(0x[0-9a-fA-F]+|\d+)\s*\)', open(p).read()):
                GM[m.group(1)] = (m.group(2), int(m.group(3), 0))
        GM.setdefault('', None)
    return GM


def il_matches(ilv, c):
    """does the source chain c plausibly spell the IL value ilv (`centre->m_4`, `this->m_a18`, `g_unk0x5543f8.m_8c`)?"""
    base = re.match(r'\W*(\w+)', ilv)
    base = base.group(1) if base else ''
    cb = re.match(r'\W*(\w+)', c).group(1)
    if cb == base or (base == 'this' and c.startswith('m_')):
        return True
    g = gm_macros().get(cb)
    m = re.search(r'\.m_([0-9a-f]+)$', ilv)
    return bool(g and m and base == 'g_unk0x5543f8' and g[1] == int(m.group(1), 16) and c == cb)


def calls(text):
    """call expressions `a->b->F(...)` (balanced) in the statement"""
    out = []
    for m in re.finditer(r'((?:[A-Za-z_]\w*\s*(?:\.|->|::)\s*)*([A-Za-z_]\w*))\s*\(', text):
        i = m.end()
        depth = 1
        while i < len(text) and depth:
            depth += {'(': 1, ')': -1}.get(text[i], 0)
            i += 1
        if depth == 0 and m.group(2) not in ('if', 'while', 'for', 'switch', 'return', 'sizeof'):
            out.append((m.group(2), text[m.start():i]))
    return out


def fresh(lines, span, base):
    body = ''.join(l.split('//')[0] for l in lines[span[0]:span[1]])
    n = base
    k = 2
    while re.search(r'\b%s\b' % n, body):
        n = '%s%d' % (base, k)
        k += 1
    return n


def type_guesses(expr, lines, span):
    """walk the chain: base local / parameter / implicit this -> class -> member type -> class ..."""
    parts = [p.strip() for p in re.split(r'\.|->', expr.lstrip('*( '))]
    parts = [p.split('[')[0] for p in parts]
    t = None
    if expr in gm_macros():
        t = tnorm(gm_macros()[expr][0])
    elif len(parts) == 1 and parts[0].startswith('m_'):
        t = header_type(parts[0], fn_class(lines, span))
    else:
        cls = fn_class(lines, span) if parts[0] in ('this',) else None
        if cls is None:
            _, bt, _ = local_decl(lines, span, parts[0])
            cls = bare(bt) if bt else None
            if len(parts) == 1:
                t = bt
        for p in parts[1:]:
            t = header_type(p, cls)
            cls = bare(t)
    out = [t] if t else []
    for g in ('float', 'int', 'unsigned int'):
        if g not in out:
            out.append(g)
    return out[:3]


# ---------------------------------------------------------------- generators: (desc, new lines) per hint

def g_move(lines, span, h):
    m = re.search(r'statement at line (\d+) \(`(.*?)`\) moved (up|down) past (\d+) statement', h)
    if not m:
        return []
    i = locate(lines, span, m.group(2), int(m.group(1)) - 1)
    if i is None:
        return []
    dirn, n = m.group(3), int(m.group(4))
    j = stmt_end(lines, i, span)
    block = lines[i:j]
    rest = lines[:i] + lines[j:]
    out = []
    # in-block moves first; moves across a block boundary (`}` / `{` lines; ilsolve's movexblk) come last, tagged,
    # and must be checked by hand: they change which path runs the statement
    for cross in (False, True):
        for k in sorted({n, max(1, n - 1), n + 1}, key=lambda x: abs(x - n)):
            st = stmts_from(lines, span, i, dirn, cross)
            if len(st) < k or (cross and st[:k] == stmts_from(lines, span, i, dirn)[:k]):
                continue
            if dirn == 'down':
                after = stmt_end(lines, st[k - 1], span) - len(block)
                new = rest[:after] + block + rest[after:]
            else:
                at = st[k - 1]
                new = rest[:at] + block + rest[at:]
            out.append(('move %s past %d%s: %s' % (dirn, k, ' [CROSSES BLOCK]' if cross else '', norm(block[0])[:50]), new))
    return out


def g_stmtperm(lines, span, h, delta):
    m = re.search(r'statements at lines ([\d, ]+) written in the order ([\d, ]+)', h)
    if not m:
        return []
    a = [int(x) - 1 + delta for x in m.group(1).split(',')]
    b = [int(x) - 1 + delta for x in m.group(2).split(',')]
    new = list(lines)
    texts = {x: lines[x] for x in a}
    for slot, src in zip(a, b):
        new[slot] = texts[src]
    return [('stmtperm %s' % m.group(2), new)]


def insert_named(lines, span, i, expr, name, types, scope_all=True):
    out = []
    ind = indent_of(lines[i])
    nl = eol(lines)
    stmt = lines[i]
    pat = re.compile(r'(?<![\w.>])' + re.escape(expr) + r'(?![\w\[(])')
    # only READS of expr are replaced: an occurrence that is the target of an assignment / op-assign / ++ --
    # stays (il3: `x.m_z = a + x.m_z` named as `ilm = a + ilm` stored into the copy and changed the meaning)
    store = re.compile(r'\s*(?:(?:[-+*/%&|^]|<<|>>)?=(?!=)|\+\+|--)')
    reads = [mm for mm in pat.finditer(stmt)
             if not store.match(stmt, mm.end()) and not stmt[:mm.start()].rstrip().endswith(('++', '--'))]
    if not reads:
        return out

    def sub_reads(ms):
        s = stmt
        for mm in reversed(ms):
            s = s[:mm.start()] + name + s[mm.end():]
        return s
    variants = [('first', sub_reads(reads[:1]))]
    if len(reads) > 1 and scope_all:
        variants.append(('all', sub_reads(reads)))
    # placements: right before the statement, then before each enclosing block's opening line (one / two levels out)
    places = [i]
    depth = 0
    for k in range(i - 1, span[0], -1):
        depth += lines[k].count('}') - lines[k].count('{')
        if depth < 0:
            places.append(k)
            depth = 0
            if len(places) == 3:
                break
    for t in types:
        for how, s2 in variants:
            for q, at in enumerate(places):
                decl = '%s%s %s = %s;%s' % (indent_of(lines[at]), t, name, expr, nl)
                new = lines[:i] + [s2] + lines[i + 1:]
                new = new[:at] + [decl] + new[at:]
                out.append(('name %s %s=%s (%s%s)' % (t, name, expr, how, ', %d block(s) out' % q if q else ''), new))
    return out


def g_name(lines, span, h):
    m = re.search(r'value (.+?) named in a new local before the statement at line (\d+) \(`(.*?)`\)', h)
    m2 = None if m else re.search(r'target names the value `(.+?)` in a local.*?\(our line (\d+)\)', h)
    if not (m or m2):
        return []
    if m:
        ilv, i = m.group(1), locate(lines, span, m.group(3), int(m.group(2)) - 1)
    else:
        ilv, i = m2.group(1), int(m2.group(2)) - 1
    if i is None:
        return []
    stmt = lines[i].split('//')[0]
    cs = chains(stmt)
    cs.sort(key=lambda c: (0 if il_matches(ilv, c) else 1, -len(c)))
    name = fresh(lines, span, 'ilm')
    out = []
    for c in cs[:6]:
        out += insert_named(lines, span, i, c, name, type_guesses(c, lines, span))
    return out


def g_callname(lines, span, h):
    m = re.search(r'line (\d+) \(`(.*?)`\): the result of (\S+?)\(\.\.\.\) named in a local', h)
    if not m:
        return []
    i = locate(lines, span, m.group(2), int(m.group(1)) - 1)
    if i is None:
        return []
    callee = m.group(3)
    cs = calls(lines[i].split('//')[0])
    cs.sort(key=lambda c: (0 if c[0] in callee else 1, -len(c[1])))
    name = fresh(lines, span, 'ilm')
    out = []
    for fn, txt in cs[:4]:
        ts = [header_type(fn)] if header_type(fn) else []
        ts += [t for t in ('int', 'float') if t not in ts]
        out += insert_named(lines, span, i, txt, name, ts[:2])
    return out


def g_paramcopy(lines, span, h):
    m = re.search(r'parameter (\w+) read into a local at function entry', h)
    if not m:
        return []
    p = m.group(1)
    _, t, _ = local_decl(lines, span, p)
    if not t:
        return []
    ob = next((k for k in range(span[0], span[1]) if '{' in lines[k]), None)
    if ob is None:
        return []
    out = []
    for base in ([p[2:]] if p.startswith('p_') else []) + ['ilm']:
        name = fresh(lines, span, base)
        body = [re.sub(r'\b%s\b' % p, name, l) for l in lines[ob + 1:span[1]]]
        decl = '%s%s %s = %s;%s' % (indent_of(lines[ob + 1]) or '\t', t, name, p, eol(lines))
        out.append(('paramcopy %s %s' % (t, name), lines[:ob + 1] + [decl] + body + lines[span[1]:]))
    return out


def g_dupread(lines, span, h):
    m = re.search(r'at line (\d+) \(`(.*?)`\) read (.+?) again instead of through local (\w+)', h)
    if not m:
        return []
    i = locate(lines, span, m.group(2), int(m.group(1)) - 1)
    v = m.group(4)
    di, _, init = local_decl(lines, span, v)
    if i is None or not init:
        return []
    out = []
    pat = re.compile(r'\b%s\b' % re.escape(v))
    n = len(pat.findall(lines[i]))
    for k in range(n):
        it = iter(range(n))
        s2 = pat.sub(lambda mm: next(it) == k and '(' + init + ')' or mm.group(0), lines[i])
        s3 = s2.replace('(' + init + ')', init) if re.fullmatch(r'[\w.\->\[\]]+', init) else s2
        out.append(('dupread %s#%d' % (v, k), lines[:i] + [s3] + lines[i + 1:]))
    if n > 1:
        out.append(('dupread %s all' % v, lines[:i] + [pat.sub('(' + init + ')', lines[i])] + lines[i + 1:]))
    return out


def g_reuse(lines, span, h):
    m = re.search(r'at line (\d+) \(`(.*?)`\) (.+?) read through the existing local (\w+) instead of again', h)
    if not m:
        return []
    i = locate(lines, span, m.group(2), int(m.group(1)) - 1)
    v = m.group(4)
    _, _, init = local_decl(lines, span, v)
    if i is None or not init:
        return []
    out = []
    for cand in {init, '(' + init + ')'}:
        if cand in lines[i]:
            out.append(('reuse %s' % v, lines[:i] + [lines[i].replace(cand, v, 1)] + lines[i + 1:]))
    return out


def g_copy(lines, span, h):
    m = re.search(r'after line (\d+) \(`(.*?)`\): `T c = (\w+);` and the later reads of \w+ read the copy', h)
    if not m:
        return []
    i = locate(lines, span, m.group(2), int(m.group(1)) - 1)
    v = m.group(3)
    _, t, _ = local_decl(lines, span, v)
    if i is None or not t:
        return []
    name = fresh(lines, span, 'ilm')
    j = stmt_end(lines, i, span)
    rd = re.compile(r'\b%s\b(?!\s*(?:[-+*/|&^]?=[^=]|\+\+|--))' % re.escape(v))
    later = [rd.sub(name, l) for l in lines[j:span[1]]]
    decl = '%s%s %s = %s;%s' % (indent_of(lines[i]), t, name, v, eol(lines))
    return [('copy %s=%s' % (name, v), lines[:j] + [decl] + later + lines[span[1]:])]


def g_merge(lines, span, h):
    out = []
    for m in re.finditer(r'local (\w+) \(key \d+, line \d+\) and local (\w+) \(key \d+, line \d+\) merged', h):
        a, b = m.group(1), m.group(2)
        ai, ta, _ = local_decl(lines, span, a)
        bi, tb, _ = local_decl(lines, span, b)
        if ai is None or bi is None:
            continue
        first, second = (a, b) if ai < bi else (b, a)
        si = max(ai, bi)
        new = list(lines)
        new[si] = re.sub(r'^(\s*)(?:const\s+)?[A-Za-z_][\w:]*(?:\s*\*+|\s*&)?\s*\b%s\b' % second, r'\g<1>' + first, new[si])
        if new[si].strip().startswith(first + ';'):
            new[si] = ''
        new = new[:si] + [re.sub(r'\b%s\b' % second, first, l) for l in new[si:span[1]]] + new[span[1]:]
        out.append(('merge %s<-%s' % (first, second), new))
    return out


FLIP = {'<': '>', '>': '<', '<=': '>=', '>=': '<='}
OPND = r'([\w.\->\[\]]+(?:\s*\([^()]*\))?)'


def g_cmpswap(lines, span, h):
    m = re.search(r'line (\d+) \(`(.*?)`\): compare operands exchanged', h)
    if not m:
        return []
    i = locate(lines, span, m.group(2), int(m.group(1)) - 1)
    if i is None:
        return []
    out = []
    for mm in re.finditer(OPND + r'\s*(<=|>=|<|>)\s*' + OPND, lines[i]):
        s = lines[i][:mm.start()] + '%s %s %s' % (mm.group(3), FLIP[mm.group(2)], mm.group(1)) + lines[i][mm.end():]
        out.append(('cmpswap %s' % mm.group(0)[:40], lines[:i] + [s] + lines[i + 1:]))
    return out


def top_split(expr, ops):
    """positions of top-level binary operators (depth 0) in expr"""
    d = 0
    pos = []
    for k, ch in enumerate(expr):
        if ch in '([':
            d += 1
        elif ch in ')]':
            d -= 1
        elif d == 0 and ch in ops and k > 0 and expr[k - 1] not in '-+*/=<>!&|e' and expr[k + 1:k + 2] not in ('=', '>'):
            pos.append(k)
    return pos


def g_condswap(lines, span, h):
    m = re.search(r'line (\d+) \(`(.*?)`\): the two operands of the compound condition exchanged', h)
    if not m:
        return []
    i = locate(lines, span, m.group(2), int(m.group(1)) - 1)
    if i is None:
        return []
    l = lines[i]
    mm = re.search(r'\b(if|while)\s*\((.*)\)\s*\{?\s*$', l.rstrip())
    if not mm:
        return []
    cond = mm.group(2)
    out = []
    for op in ('||', '&&'):
        parts = cond.split(' %s ' % op)
        if len(parts) == 2:
            s = l.replace(cond, '%s %s %s' % (parts[1], op, parts[0]), 1)
            out.append(('condswap', lines[:i] + [s] + lines[i + 1:]))
    return out


def g_opsplit(lines, span, h):
    m = re.search(r'line (\d+) \(`(.*?)`\): `(\w+) = X op Y` written', h)
    if not m:
        return []
    i = locate(lines, span, m.group(2), int(m.group(1)) - 1)
    v = m.group(3)
    if i is None:
        return []
    mm = re.match(r'^(\s*)((?:[A-Za-z_][\w:]*\s*\**\s+)?)%s\s*=\s*(.*);\s*$' % v, lines[i].rstrip('\r\n'))
    if not mm:
        return []
    ind, decl, rhs = mm.group(1), mm.group(2), mm.group(3)
    out = []
    for k in top_split(rhs, '+-*/')[::-1][:2]:
        x, y, op = rhs[:k].strip(), rhs[k + 1:].strip(), rhs[k]
        nl = eol(lines)
        out.append(('opsplit %s' % op, lines[:i] + ['%s%s%s = %s;%s' % (ind, decl, v, x, nl),
                                                     '%s%s %s= %s;%s' % (ind, v, op, y, nl)] + lines[i + 1:]))
    return out


def g_declinit(lines, span, h):
    m = re.search(r'initialised declarations of (\w+) \(line \d+\) and (\w+) \(line \d+\) written in the other order', h)
    if not m:
        return []
    ai, _, _ = local_decl(lines, span, m.group(1))
    bi, _, _ = local_decl(lines, span, m.group(2))
    if ai is None or bi is None:
        return []
    new = list(lines)
    new[ai], new[bi] = lines[bi], lines[ai]
    return [('declinit swap', new)]


GENS = [('move', g_move), ('name', g_name), ('callname', g_callname), ('paramcopy', g_paramcopy), ('dupread', g_dupread),
        ('reuse', g_reuse), ('copy', g_copy), ('merge', g_merge), ('cmpswap', g_cmpswap), ('condswap', g_condswap),
        ('opsplit', g_opsplit), ('declinit', g_declinit)]


def gen_for(lines, span, h, delta):
    out = []
    for _, g in GENS:
        out += g(lines, span, h)
    out += g_stmtperm(lines, span, h, delta)
    try:  # fe1: generators for the kinds above has none (unname armswap elsewrap elseunwrap chain unchain for2while ..)
        import fepredict
        out += fepredict.gen_fe(lines, span, h)
    except ImportError:
        pass
    return out


# ---------------------------------------------------------------- search

def split_hints(h):
    kinds = r'(?=(?:statement at|call statement at|value |line \d|parameter |at line |after line |local \w+ \(key|' \
            r'statements at|initialised|if/else|guard|loop at|for loop|while loop|switch at|locals \w+ and))'
    return [p.strip() for p in re.split(r' \+ ' + kinds, h) if p.strip()]


def unit_of(addr, src=None):
    import ilinv
    return ilinv.unit_of(addr, src)


def search(addr, target, src=None, hints=None, beam=4, jobs=4, gens=False, confirm=True, out=None, log=print, budget=200):
    import ilinv
    t0 = time.time()
    unit = unit_of(addr, src)
    start_path = src or os.path.join(ROOT, 'src', unit)
    start = open(start_path, newline='', errors='replace').read()
    mangled = ilinv.mangled_for(addr, unit, target)
    T = M.ref_fn(target, mangled)
    out = out or os.path.join(HERE, 'map', '0x%x' % addr)
    os.makedirs(out, exist_ok=True)
    tag = 'm%x_%d' % (addr, os.getpid())
    d0 = fe_distance(unit, start, tag + '_s', mangled, T)
    if d0 is None:
        return {'addr': '0x%x' % addr, 'status': 'START-COMPILE-FAILED'}
    if hints is None:
        ej = os.path.join(target, 'edit.json')
        if os.path.exists(ej):
            hints = [e.get('human', '') for e in json.load(open(ej)).get('edits', [])]
        else:
            sd = fe_capture(unit, start, tag + '_x')
            hints = [e['human'] for e in D.explain(D.FnIL(sd, mangled), T)] if sd else []
            if sd:
                M.release(sd)
            gens = True
    else:
        hints = [p for h in hints for p in split_hints(h)]
    log('0x%x %s start distance %.2f, %d hint(s)' % (addr, unit, d0, len(hints)))
    lines0 = start.splitlines(True)
    span0 = fn_span(lines0, addr)
    # delta between the solve's line numbers and ours, from the first hint with a statement text
    delta = 0
    for h in hints:
        m = re.search(r'line (\d+) \(`(.*?)`\)', h)
        if m:
            i = locate(lines0, span0, m.group(2), int(m.group(1)) - 1)
            if i is not None:
                delta = i - (int(m.group(1)) - 1)
                break
    frontier = [(d0, start, [])]
    best = frontier[0]
    traj = [{'step': 0, 'distance': d0}]
    tried = []
    used = 0
    seen = {hash(start)}
    rounds = [('hint', h) for h in hints] + ([('gens', None)] if gens else [])
    for rk, (kind, h) in enumerate(rounds):
        if best[0] == 0 or used >= budget:
            break
        cands = []
        for fd, ftext, fed in frontier:
            ls = ftext.splitlines(True)
            sp = fn_span(ls, addr)
            if kind == 'hint':
                vs = [(desc, ''.join(new)) for desc, new in gen_for(ls, sp, h, delta)]
            else:
                import ilgens as G
                p = os.path.join(HERE, 'w', 'map_cur_%x_%d' % (addr, os.getpid()), unit)
                os.makedirs(os.path.dirname(p), exist_ok=True)
                open(p, 'w', newline='').write(ftext)
                vs = []
                for v in G.all_vars(p, addr, None, file_text=ftext, errors=[]):
                    nt = G.apply(ftext, v.hunks)
                    if nt:
                        vs.append(('gens %s: %s' % (v.kind, v.desc[:60]), nt))
            for desc, nt in vs:
                if hash(nt) not in seen:
                    seen.add(hash(nt))
                    cands.append((fed + [desc], nt))
        cands = cands[:max(0, budget - used)]

        def one(c):
            k = cands.index(c)
            return fe_distance(unit, c[1], '%s_%d_%d' % (tag, rk, k), mangled, T), c
        res = []
        with ThreadPoolExecutor(jobs) as ex:
            for dist, c in ex.map(one, cands):
                used += 1
                tried.append({'round': rk, 'edits': c[0], 'distance': dist})
                if dist is not None:
                    res.append((dist, c[1], c[0]))
        res.sort(key=lambda r: (r[0], sum('CROSSES' in e for e in r[2]), len(r[2])))
        log('   round %d (%s): %d candidates, best %s' % (
            rk, (h or 'ilgens')[:70], len(cands), ' '.join('%.2f' % r[0] for r in res[:5]) or '-'))
        # keep the unchanged frontier too: a hint may need no source change (or not be mappable)
        pool = sorted(res + frontier, key=lambda r: (r[0], sum('CROSSES' in e for e in r[2]), len(r[2])))
        frontier = []
        hs = set()
        for r in pool:
            if hash(r[1]) not in hs:
                hs.add(hash(r[1]))
                frontier.append(r)
            if len(frontier) >= beam:
                break
        if frontier[0][0] < best[0]:
            best = frontier[0]
        traj.append({'step': rk + 1, 'hint': h, 'distance': frontier[0][0], 'edits': frontier[0][2]})
    res = {'addr': '0x%x' % addr, 'unit': unit, 'start_distance': d0, 'distance': best[0], 'edits': best[2],
           'compiles': used, 'seconds': round(time.time() - t0, 1),
           'fe_seconds_median': round(sorted(FE_SECONDS)[len(FE_SECONDS) // 2], 2) if FE_SECONDS else None,
           'trajectory': traj, 'tried': tried}
    if best[2]:
        a, b = fn_text(start, addr).replace(CRLF, LF), fn_text(best[1], addr).replace(CRLF, LF)
        spec = os.path.join(out, 'spec.py')
        open(spec, 'w', newline='\n').write('VARIANTS = {\n    "ilmap": [(%r,\n               %r)],\n}\n' % (a, b))
        res['spec'] = spec
        if confirm:
            r = subprocess.run([sys.executable, os.path.join(TOOLDIR, 'fscore.py'), '0x%x' % addr, '--unit', unit,
                                '--variant', spec, '--names', 'ilmap', '--others'] + (['--src', src] if src else []),
                               cwd=ROOT, capture_output=True, text=True, errors='replace')
            res['fscore'] = [l for l in r.stdout.splitlines() if l.startswith(('base', 'ilmap'))]
    json.dump(res, open(os.path.join(out, 'result.json'), 'w'), indent=1)
    st = 'CLOSED' if best[0] == 0 else 'NOT-CLOSED'
    log('0x%x %s: %s distance %.2f -> %.2f in %d front-end compiles (%.0f s); edits: %s' % (
        addr, unit, st, d0, best[0], used, res['seconds'], '; '.join(best[2]) or '-'))
    for l in res.get('fscore', []):
        log('   ' + l)
    return res


def fn_text(text, addr):
    ls = text.splitlines(True)
    s, e = fn_span(ls, addr)
    return ''.join(ls[s:e])


def spec_only(addr, hints, src=None, out=None, cap=60, per=8, log=print):
    """no target set (a partial ilsolve gain: solved.tsv keeps only the human text): write every hint-directed variant
    (hints chained, at most `per` candidates per hint, `cap` in all) as one fscore spec, scored on the real bytes:
    tools/fscore.py 0xADDR --variant spec.py --others"""
    unit = unit_of(addr, src)
    start = open(src or os.path.join(ROOT, 'src', unit), newline='', errors='replace').read()
    hints = [p for h in hints for p in split_hints(h)]
    level = [([], start)]
    allv = []
    for h in hints:
        nxt = []
        for ed, text in level:
            ls = text.splitlines(True)
            sp = fn_span(ls, addr)
            for desc, new in gen_for(ls, sp, h, 0)[:per]:
                nxt.append((ed + [desc], ''.join(new)))
        allv += nxt
        level = nxt[:per] or level
    seen = set()
    a = fn_text(start, addr).replace(CRLF, LF)
    lines = ['# ilmap --spec-only 0x%x (%s): %s' % (addr, unit, ' + '.join(h[:80] for h in hints)), 'VARIANTS = {']
    n = 0
    for ed, text in allv:
        b = fn_text(text, addr).replace(CRLF, LF)
        if b in seen or b == a:
            continue
        seen.add(b)
        lines.append('    # %s' % ' ; '.join(ed).replace(LF, ' '))
        lines.append('    "m%d": [(%r,\n            %r)],' % (n, a, b))
        n += 1
        if n >= cap:
            break
    lines.append('}')
    out = out or os.path.join(HERE, 'map', '0x%x' % addr)
    os.makedirs(out, exist_ok=True)
    p = os.path.join(out, 'spec.py')
    open(p, 'w', newline='\n').write(LF.join(lines) + LF)
    log('0x%x %s: %d variant(s) -> %s' % (addr, unit, n, p))
    return p, n


# ---------------------------------------------------------------- selftest
# (unit, addr, commit whose change to the unit is reverted to get the start source, stage-1 hint in ilsolve's words)
#  091a02a1 = il1's commit mapping deep12's solves (each to 100 by cmp.sh); one case per generator family.
SELF = [
    ('occlusion', 0x4d40a0, '091a02a1',
     'value centre->m_4 named in a new local before the statement at line 767 '
     '(`max.m_y = centre.m_y + cell->m_half.m_y;`): `T tmp = centre->m_4;` then tmp used'),
    ('skidmark', 0x47a200, '091a02a1',
     'statement at line 162 (`m_index = 0;`) moved down past 3 statement(s) to after line 165 + '
     'statement at line 161 (`m_active = 0;`) moved down past 2 statement(s) to after line 164'),
    ('hullquery', 0x50ad60, '091a02a1', 'parameter p_half read into a local at function entry, the body uses the local'),
    ('carbuilder', 0x4031e0, '091a02a1',
     'at line 1192 (`Vector mn = *(Vector*) (base + 0x28c);`) read ((this->m_1a0 + ((b->m_c * 316) * 1)) + '
     '((b->m_10 * 40) * 1)) again instead of through local base'),
]


def selftest(a):
    """start = the unit with the fixing commit's hunks reverted (ilgens.write_prefix), target = a front-end capture of
    the current src/ unit; the search must reach distance 0 from the stage-1 hint alone."""
    import ilgens as G
    rows = []
    for u, ad, commit, hint in SELF:
        cur = os.path.join(HERE, 'map', 'self_target_%s' % u)
        srcp = os.path.join(ROOT, 'src', u + '.cpp')
        if not os.path.exists(os.path.join(cur, 'meta.json')) or os.path.getmtime(cur) < os.path.getmtime(srcp):
            M._init()
            M._INIT[0].capture(u + '.cpp', out=cur, quiet=True, fe_only=True)
        pre, ok, bad = G.write_prefix(commit, u + '.cpp', os.path.join(HERE, 'pre', 'map%x' % ad), near='LEGORACERS2 0x%x' % ad)
        r = search(ad, cur, src=pre, hints=[hint], jobs=a.jobs, confirm=False,
                   out=os.path.join(HERE, 'map', 'self_0x%x' % ad))
        good = bool(ok) and not bad and r.get('distance') == 0 and (r.get('start_distance') or 0) > 0
        print('SELFTEST 0x%x %s: start %.2f -> %s (%s)' % (ad, u, r.get('start_distance') or -1, r.get('distance'),
                                                         'ok' if good else 'FAILED'))
        rows.append(good)
    print('SELFTEST', 'PASS' if rows and all(rows) else 'FAIL')
    return 0 if rows and all(rows) else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--target')
    ap.add_argument('--src')
    ap.add_argument('--hint', action='append')
    ap.add_argument('--beam', type=int, default=4)
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--budget', type=int, default=200)
    ap.add_argument('--gens', action='store_true')
    ap.add_argument('--no-confirm', action='store_true')
    ap.add_argument('--out')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('--spec-only', action='store_true', help='no target: write the hint variants as an fscore spec')
    a = ap.parse_args()
    if a.selftest:
        return selftest(a)
    if a.spec_only and a.addr and a.hint:
        spec_only(int(a.addr, 16), a.hint, src=a.src, out=a.out)
        return 0
    if not a.addr or not a.target:
        ap.error('0xADDR and --target SETDIR needed')
    r = search(int(a.addr, 16), os.path.abspath(a.target), src=a.src, hints=a.hint, beam=a.beam, jobs=a.jobs,
               gens=a.gens, confirm=not a.no_confirm, out=a.out, budget=a.budget)
    return 0 if r.get('distance') == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
