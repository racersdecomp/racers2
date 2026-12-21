#!/usr/bin/env python
"""tools/sitehunt.py 0xADDR [--probe] [--ks 1,2,4,8] [--positions N] [--at LINE ...] [--jobs N]
WHERE do the missing real inline call sites of an inline-budget row come from? (ibud6, 2026-12-08)

Rules this applies (notes/matching_rules.md, research/TRACKS.md): INLINE-BUDGET (one running budget per function,
spent in source order), IBUD-SITE-WINDOW (empty inline-call sites move the cut when int pads do not),
BUDGET-DROP-REAL-SITE (probe the needed site count, then find the REAL construct; rep2 0x4e74c0, 0x4c84c0).

Three parts, one ranked candidate list at the end:
 (a) PROBE (--probe; compiles, never edits src/): an empty file-local `static inline void FUN_sitehuntProbe() {}` is
     called k times at candidate statement boundaries of the function (fscore variants, the build's own command line,
     scored on the full function). Prints a position x k grid of scores: which k restores the cut and where in
     source order the sites must fall (the window). Positions default to an even sample of statement ends plus the
     last statement; --at LINE (source line numbers) picks them by hand. A k that only works AFTER line L and not
     before it puts the cut between the two. Inserting can only ADD sites: if every k at every position is lower,
     the original has FEWER sites (or a different cause) - say so, do not keep probing.
 (b) PS2 EVIDENCE (needs the PS2 databases, tools/ps2/dossier.py): the PS2 function's callees in order; every inline
     the PS2 build used (multidef helper, PC copy not called here, file-static) is placed between the nearest PS2
     callees that our source also calls, i.e. between two of OUR source lines, and flagged PRESENT when our function
     already names it, LACKING when not. Then the PS2 file's other instantiated inlines (tuinlines INLINES +
     ps2inlines KEPT) of classes this function touches (position unknown).
 (c) PLAIN CODE: header inline members (in-class one-liners and short `inline` bodies in src/*.h) of classes this
     unit names whose member reads ALL appear in our function written out by hand (`x.m_a`, `p->m_a`) while the
     helper itself is not called here: an accessor the author may have used (cTGABitmap::Level -> 0x4c84c0 pattern).
Ranking: (b) LACKING inside the probe window > (c) inside the window > (b) LACKING elsewhere > (c) elsewhere >
TU-level names. A candidate is a LEAD, not proof: apply the real construct, measure, finish the swing.
"""
import argparse
import collections
import json
import os
import re
import subprocess
import sys
import tempfile
import lr2paths

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC = os.path.join(ROOT, 'src')
ANN = re.compile(r'^// FUNCTION: LEGORACERS2 (0x[0-9a-fA-F]+)\s*$', re.M)
PROBE_NAME = 'FUN_sitehuntProbe'
VERBOSE = False


# ---------------------------------------------------------------- source
def read_text(path):
    return open(path, 'rb').read().decode('latin-1').replace('\r\n', '\n')


def find_function(addr):
    for n in sorted(lr2paths.src_names()):
        if not n.endswith(('.cpp', '.c')):
            continue
        t = read_text(lr2paths.srcfile(n))
        for m in ANN.finditer(t):
            if int(m.group(1), 16) == addr:
                lines = t.split('\n')
                ann = t[:m.start()].count('\n')
                i = ann + 1
                while i < len(lines) and lines[i].rstrip() != '{':
                    i += 1
                depth, j = 0, i
                while j < len(lines):
                    depth += code_of(lines[j]).count('{') - code_of(lines[j]).count('}')
                    if depth == 0 and j > i:
                        break
                    j += 1
                return n, t, ann, i, j  # unit, text, annotation line, '{' line, '}' line (0-based)
    return None


def code_of(line):
    """the line without strings / chars / // comments (brace counting, token search)"""
    line = re.sub(r'"(\\.|[^"\\])*"', '""', line)
    line = re.sub(r"'(\\.|[^'\\])*'", "''", line)
    return line.split('//')[0]


SKIP_AFTER = re.compile(r'^\s*(return\b|break\s*;|continue\s*;|goto\b|case\b|default\s*:)')


def boundaries(lines, lo, hi):
    """0-based line numbers after which a statement may be inserted (statement ends inside the body)"""
    out = []
    paren = 0
    for k in range(lo + 1, hi):
        c = code_of(lines[k])
        paren += c.count('(') - c.count(')')
        s = c.strip()
        if paren != 0 or not s:
            continue
        if SKIP_AFTER.match(c):
            continue
        if s.endswith(';') or s == '}':
            # a `}` followed by `else` / `while` continues the statement
            nxt = next((code_of(lines[q]).strip() for q in range(k + 1, hi) if code_of(lines[q]).strip()), '')
            if s == '}' and re.match(r'^(else|while)\b', nxt):
                continue
            if s.startswith('}') and nxt.startswith('else'):
                continue
            out.append(k)
    return out


def indent_of(lines, k):
    s = lines[k]
    return s[:len(s) - len(s.lstrip())]


# ---------------------------------------------------------------- (a) probe
def run_probe(addr, unit, text, ann, lo, hi, positions, ks, jobs, scratch):
    lines = text.split('\n')
    head = '\n'.join(lines[ann:])  # unique: starts with this function's annotation
    site_def = 'static inline void %s() {}\n\n' % PROBE_NAME
    variants = {}
    for k in positions:
        upto = '\n'.join(lines[ann:k + 1]) + '\n'
        ind = indent_of(lines, k)
        if code_of(lines[k]).strip() == '}' and k == hi - 1:
            ind = ind + '\t'
        for n in ks:
            variants['L%d_k%d' % (k + 1, n)] = [(upto, site_def + upto + ''.join('%s%s();\n' % (ind, PROBE_NAME)
                                                                                 for _ in range(n)))]
    spec = os.path.join(scratch, 'sitehunt_%x.py' % addr)
    with open(spec, 'w') as f:
        f.write('# generated by tools/sitehunt.py\nVARIANTS = %r\n' % variants)
    cmd = [sys.executable, os.path.join(HERE, 'fscore.py'), '%#x' % addr, '--unit', unit, '--variant', spec,
           '--jobs', str(jobs)]
    r = subprocess.run(cmd, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True)
    scores, base = {}, None
    for ln in r.stdout.splitlines():
        m = re.match(r'^(\S+)\s+0x[0-9a-f]+\s+([\d.]+)%', ln)
        if m:
            if m.group(1) == 'base':
                base = float(m.group(2))
            else:
                scores[m.group(1)] = float(m.group(2))
        elif 'COMPILE FAILED' in ln or 'REFUSING' in ln:
            print('   fscore: ' + ln.strip())
    if base is None:
        m = re.search(r'build ([\d.]+)%', r.stdout)
        base = float(m.group(1)) if m else None
    if not scores:
        print(r.stdout[-2000:])
    return base, scores


def print_grid(lines, positions, ks, base, scores):
    print('   base %s; columns = k empty inline sites inserted after the line' % ('%.2f' % base if base is not None else '?'))
    print('   %-6s %s  %s' % ('line', ' '.join('%7s' % ('k=%d' % n) for n in ks), 'statement'))
    best = None
    for k in positions:
        row = []
        for n in ks:
            v = scores.get('L%d_k%d' % (k + 1, n))
            row.append('%7s' % ('-' if v is None else ('%.2f' % v)))
            if v is not None and (best is None or v > best[0]):
                best = (v, k, n)
        print('   %-6d %s  %s' % (k + 1, ' '.join(row), lines[k].strip()[:60]))
    win = []
    if best and base is not None and best[0] > base + 0.01:
        top = best[0]
        win = sorted(set(k for k in positions for n in ks if scores.get('L%d_k%d' % (k + 1, n), -1) >= top - 0.01))
        kmin = min(n for k in positions for n in ks if scores.get('L%d_k%d' % (k + 1, n), -1) >= top - 0.01)
        print('   BEST %.2f: k >= %d at lines %s (the window: sites must fall in this source span)' % (
            top, kmin, ', '.join(str(k + 1) for k in win)))
    elif best is not None:
        print('   NO GAIN: adding 1..%d sites anywhere sampled never beats base -> fewer sites, a different cut, '
              'or not a budget row' % max(ks))
    return win


PAD_CALL = re.compile(r'[ \t]*FUN_inline_Pad\w*\([^()]*\)\s*;')


def run_pads(addr, unit, text, ann, lo, hi, jobs, scratch):
    """--pads: how many of the function's INLINE-PAD calls are still needed (real sites landed since they were
    added make some of them surplus). Variants drop the last j / the first j pad calls."""
    lines = text.split('\n')
    ftxt = '\n'.join(lines[ann:hi + 1])
    pads = list(PAD_CALL.finditer(ftxt))
    if not pads:
        print('   no FUN_inline_Pad* calls in this function')
        return None
    n = len(pads)
    variants = {}
    for j in range(1, n + 1):
        for side, sel in (('last', pads[n - j:]), ('first', pads[:j])):
            if side == 'first' and j == n:
                continue
            t = ftxt
            for m in reversed(sel):
                t = t[:m.start()] + '\x00' + t[m.end():]
            keep = []
            for l in t.split('\n'):
                if '\x00' in l:
                    l = l.replace('\x00', '')
                    rest = l.split('//')[0].strip()
                    if not rest:
                        continue
                keep.append(l)
            variants['drop_%s%d' % (side, j)] = [(ftxt, '\n'.join(keep))]
    spec = os.path.join(scratch, 'sitehunt_pads_%x.py' % addr)
    with open(spec, 'w') as f:
        f.write('# generated by tools/sitehunt.py --pads\nVARIANTS = %r\n' % variants)
    cmd = [sys.executable, os.path.join(HERE, 'fscore.py'), '%#x' % addr, '--unit', unit, '--variant', spec,
           '--jobs', str(jobs)]
    r = subprocess.run(cmd, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True)
    scores, base = {}, None
    for ln in r.stdout.splitlines():
        m = re.match(r'^(\S+)\s+0x[0-9a-f]+\s+([\d.]+)%', ln)
        if m:
            if m.group(1) == 'base':
                base = float(m.group(2))
            else:
                scores[m.group(1)] = float(m.group(2))
    if not scores:
        print(r.stdout[-2000:])
        return None
    print('   %d pad calls; base %s' % (n, base))
    for side in ('last', 'first'):
        row = ['%s%d=%.2f' % (side[0], j, scores[k]) for j in range(1, n + 1)
               for k in ['drop_%s%d' % (side, j)] if k in scores]
        print('   drop %-5s %s' % (side, ' '.join(row)))
    ok = [j for j in range(1, n + 1) if scores.get('drop_last%d' % j, -1) >= (base or 0) - 0.005]
    best = max(ok) if ok else 0
    print('   SURPLUS: the last %d of %d pads can go at no cost%s' % (best, n, ' (all of them)' if best == n else ''))
    return best


# ---------------------------------------------------------------- (b) PS2
def ps2_part(addr, lines, lo, hi, unit_text, rc_names):
    sys.path.insert(0, os.path.join(HERE, 'ps2'))
    try:
        import dossier as D
    except Exception as ex:
        print('   (no PS2 tools: %s)' % ex)
        return [], []
    db = D.Db(D.find_db(None), os.path.join(ROOT, 'build'))
    pr = db.pc2ps.get(addr)
    if not pr:
        print('   no PS2 pair')
        return [], []
    f = db.P[pr['ps2']]
    print('   PS2 %s  [%s] pair %s' % (f['name'], f['file'], pr['band']))
    body = expanded_body(lines, lo, hi, unit_text)
    built = constructed_types('\n'.join(body))
    nested = reachable_types(built)

    def our_line(token, after=-1):
        if not token:
            return None
        rx = re.compile(r'(?<![\w~])%s\s*[(;]|new\s+%s\b|\b%s\s+\w+\s*[;(=]' % ((re.escape(token),) * 3))
        for i, c in enumerate(body):
            if lo + i > after and rx.search(c):
                return lo + i
        return None

    pccal = collections.Counter(db.C.get(addr, {}).get('callees', []))
    seq = []
    for t in f.get('callees', []):
        g = db.P.get(t)
        if not g:
            continue
        qs = db.ps2pc.get(t, [])
        hit = next((q for q in qs if pccal.get(q['pc'], 0) > 0), None)
        kind = g.get('bind') or '-'
        if hit:
            pccal[hit['pc']] -= 1
            seq.append(('CALL', g['name'], hit['pc']))
        elif qs or kind in ('multidef', 'local'):
            seq.append(('INL', g['name'], qs[0]['pc'] if qs else None))
        else:
            seq.append(('LIB', g['name'], None))
    cursor = lo
    anchors = []
    for kind, name, pc in seq:
        if kind == 'CALL':
            tok = (rc_names.get(pc) or '').split('(')[0].split('::')[-1] or ps2_method(name)
            ln = our_line(tok, cursor - 1) or our_line(ps2_method(name), cursor - 1)
            if ln is not None:
                cursor = ln
            anchors.append((kind, name, pc, ln))
            if VERBOSE:
                print('     anchor %-50s tok %-24s -> %s' % (name[:50], tok, ln + 1 if ln is not None else '-'))
        else:
            anchors.append((kind, name, pc, None))
    out = []
    prev = lo
    for i, (kind, name, pc, ln) in enumerate(anchors):
        if kind == 'CALL' and ln is not None:
            prev = ln
            continue
        if kind != 'INL':
            continue
        nxt = next((a[3] for a in anchors[i + 1:] if a[0] == 'CALL' and a[3] is not None), hi)
        meth = ps2_method(name)
        ours = (rc_names.get(pc) or '').split('(')[0].split('::')[-1] if pc else ''
        cls = ps2_class(name)
        present = any(t and re.search(r'(?<![\w~])%s\b' % re.escape(t), '\n'.join(body))
                      for t in {meth, ours, cls if is_ctor(name) else ''})
        implicit = is_ctor(name) and '(const ' in name and cls in name.split('(', 1)[1]
        if present:
            st = 'PRESENT'
        elif implicit:
            st = 'IMPLICIT-COPY'
        elif (is_ctor(name) or is_dtor(name)) and cls in built:
            st = 'PRESENT'      # a dtor of a class built here (temporary / local) runs implicitly
        elif (is_ctor(name) or is_dtor(name)) and cls in nested:
            st = 'NESTED(%s)' % nested[cls]
        elif cls and cls not in class_bodies():
            st = 'UNNAMED'      # the PS2 class has another name in our headers: check by hand (maybe nested)
        else:
            st = 'LACKING'
        out.append(dict(name=name, pc=pc, lo=prev, hi=nxt, status=st))
        print('   %-8s %-58s between our lines %d..%d%s' % (st, name[:58], prev + 1, nxt + 1,
                                                          '  (PC copy %#x %s)' % (pc, rc_names.get(pc, '')) if pc else ''))
    if not out:
        print('   PS2 callees show no inline helper (MW may have expanded everything without a copy)')
    # TU-level inline names of classes this unit names
    tu = []
    try:
        import tuinlines, ps2inlines
        _, _, cats = tuinlines.load()
        kept = ps2inlines.load_kept() if hasattr(ps2inlines, 'load_kept') else {}
        names = set(cats.get(f['file'], []))
        if isinstance(kept, dict):
            for x in kept.get(f['file'], []):
                names.add(x if isinstance(x, str) else str(x))
        fbody = '\n'.join(body)
        for x in sorted(names):
            if tuinlines.NOISE.match(x):
                continue
            cls = x.split('(')[0].rsplit('::', 1)[0] if '::' in x.split('(')[0] else ''
            if cls and re.search(r'\b%s\b' % re.escape(cls.split('::')[-1]), unit_text):
                used = re.search(r'\b%s\b' % re.escape(ps2_method(x)), fbody) is not None
                tu.append((x, used))
        if tu:
            print('   PS2 file "%s" instantiated %d inlines of classes this unit names (position unknown):' % (f['file'], len(tu)))
            for x, used in tu[:40]:
                print('     %s %s' % ('named here ' if used else 'not here   ', x[:90]))
    except Exception as ex:
        print('   (TU inline lists unavailable: %s)' % ex)
    return out, [x for x, used in tu if not used]


def ps2_method(name):
    head = name.split('(')[0]
    return head.split('::')[-1].lstrip('~@0123456789')


def ps2_class(name):
    head = name.split('(')[0]
    return head.rsplit('::', 1)[0].split('::')[-1] if '::' in head else ''


def is_ctor(name):
    head = name.split('(')[0]
    return '::' in head and head.split('::')[-1] == head.split('::')[-2]


def is_dtor(name):
    head = name.split('(')[0]
    return '::' in head and head.split('::')[-1] == '~' + head.split('::')[-2]


# ---------------------------------------------------------------- types / helpers of our source
LOCAL_DEF = re.compile(r'^(?:static\s+)?inline\s+[\w:<>*& ]+?\b(\w+)\s*\([^;]*$', re.M)


def unit_helpers(unit_text):
    """file-local inline helpers of the unit: name -> body text"""
    lines = unit_text.split('\n')
    out = {}
    for i, l in enumerate(lines):
        m = LOCAL_DEF.match(l)
        if not m:
            continue
        j, d, started, buf = i, 0, False, []
        while j < len(lines) and j < i + 40:
            c = code_of(lines[j])
            buf.append(c)
            d += c.count('{') - c.count('}')
            started = started or '{' in c
            if started and d <= 0:
                break
            j += 1
        out[m.group(1)] = '\n'.join(buf)
    return out


def expanded_body(lines, lo, hi, unit_text):
    """per body line: the line plus the bodies of the file-local inline helpers it calls (two levels)"""
    hl = unit_helpers(unit_text)
    out = []
    for k in range(lo, hi + 1):
        c = code_of(lines[k])
        extra, seen = [], set()
        todo = re.findall(r'\b(\w+)\s*\(', c)
        for _ in range(2):
            nxt = []
            for n in todo:
                if n in hl and n not in seen:
                    seen.add(n)
                    extra.append(hl[n].replace('\n', ' '))
                    nxt += re.findall(r'\b(\w+)\s*\(', hl[n])
            todo = nxt
        out.append(c + (' /*inl*/ ' + ' '.join(extra) if extra else ''))
    return out


def constructed_types(text):
    """class names constructed in this text: `new T`, `T var;`, `T var(...)`, `T(args)` temporaries"""
    out = set(re.findall(r'\bnew\s+(\w+)', text))
    out |= set(re.findall(r'(?:^|[;{(]\s*|\n\s*)([A-Z_a-z]\w*)\s+\w+\s*(?:;|\(|\[|=)', text))
    out |= set(re.findall(r'(?<![\w.>:])([cs][A-Z]\w*)\s*\(', text))
    return out


_CLASS_CACHE = None


def class_bodies():
    global _CLASS_CACHE
    if _CLASS_CACHE is None:
        _CLASS_CACHE = {}
        for n in sorted(lr2paths.src_names()):
            if not n.endswith('.h'):
                continue
            t = '\n'.join(code_of(l) for l in read_text(lr2paths.srcfile(n)).split('\n'))
            for m in re.finditer(r'\b(?:class|struct)\s+(\w+)\s*(:[^{;]*)?\{', t):
                i, d = m.end(), 1
                while i < len(t) and d:
                    d += {'{': 1, '}': -1}.get(t[i], 0)
                    i += 1
                body = t[m.end():i - 1]
                flat = re.sub(r'\{[^{}]*\}', ';', body)  # drop inline bodies (one level)
                mems = re.findall(r'^\s*(?:const\s+)?(\w+)\s+\w+(?:\[[^\]]*\])*\s*;', flat, re.M)
                bases = re.findall(r'(?:public|private|protected)?\s*(\w+)', (m.group(2) or ':')[1:])
                _CLASS_CACHE.setdefault(m.group(1), (set(mems), set(b for b in bases if b not in
                                                                    ('public', 'private', 'protected', 'virtual'))))
    return _CLASS_CACHE


def reachable_types(roots, depth=4):
    """member / base types reachable from the constructed classes: type -> the root it is nested in"""
    cb = class_bodies()
    out = {}
    for r in roots:
        frontier = [r]
        for _ in range(depth):
            nxt = []
            for c in frontier:
                mems, bases = cb.get(c, (set(), set()))
                for x in mems | bases:
                    if x not in out and x != r:
                        out[x] = r
                        nxt.append(x)
            frontier = nxt
    return out


# ---------------------------------------------------------------- (c) plain code
DEF_RX = re.compile(r'^\s*(?:inline\s+|static\s+inline\s+)?(?:const\s+)?[\w:<>]+[\s*&]+(?:(\w+)::)?(~?\w+)\s*\(([^;{)]*)\)'
                    r'\s*(?:const)?\s*(\{.*)?$')


def header_inlines():
    out = []
    for n in sorted(lr2paths.src_names()):
        if not n.endswith('.h'):
            continue
        lines = read_text(lr2paths.srcfile(n)).split('\n')
        scope = []  # (class, depth)
        depth = 0
        i = 0
        while i < len(lines):
            c = code_of(lines[i])
            m = re.match(r'^\s*(?:class|struct)\s+(\w+)[^;]*$', c)
            if m and '{' in c or (m and i + 1 < len(lines) and code_of(lines[i + 1]).strip().startswith('{')):
                scope.append((m.group(1), depth))
            d = DEF_RX.match(c)
            if d and d.group(4) is not None or (d and i + 1 < len(lines) and code_of(lines[i + 1]).strip() == '{'):
                cls = d.group(1) or (scope[-1][0] if scope else '')
                # collect the body (<= 8 lines)
                j, dd, bodyl = i, 0, []
                started = False
                while j < len(lines) and j < i + 10:
                    cj = code_of(lines[j])
                    bodyl.append(cj)
                    dd += cj.count('{') - cj.count('}')
                    started = started or '{' in cj
                    if started and dd <= 0:
                        break
                    j += 1
                if started and dd <= 0 and cls:
                    btxt = ' '.join(bodyl)
                    btxt = btxt[btxt.index('{'):]
                    mem = set(re.findall(r'\b(m_\w+)\b', btxt))
                    out.append(dict(cls=cls, name=d.group(2), file=n, line=i + 1, members=mem, body=btxt.strip()[:80]))
                    for cj in bodyl:
                        depth += cj.count('{') - cj.count('}')
                    i = j + 1
                    while scope and depth <= scope[-1][1]:
                        scope.pop()
                    continue
            depth += c.count('{') - c.count('}')
            while scope and depth <= scope[-1][1] and '}' in c:
                scope.pop()
            i += 1
    return out


def plain_part(lines, lo, hi, unit_text, cls_self):
    body = [code_of(lines[k]) for k in range(lo, hi + 1)]
    fbody = '\n'.join(body)
    called = set(re.findall(r'\b(\w+)\s*\(', fbody))
    out = []
    for h in header_inlines():
        if not h['members'] or h['name'] in called or h['name'] == h['cls'] or h['name'].startswith('~'):
            continue
        if len(h['body']) > 70 or not re.search(r'\b%s\b' % re.escape(h['cls']), unit_text):
            continue
        own = h['cls'] == cls_self
        getter = 'return' in h['body']
        setter = not getter and re.search(r'\bm_\w+(\[[^\]]*\])?\s*[-+*/|&]?=[^=]', h['body']) is not None
        tail = r'(?!\s*(\[[^\]]*\])?\s*[-+*/|&]?=[^=])' if getter else (r'(?=\s*(\[[^\]]*\])?\s*=[^=])' if setter else '')
        rx = {m: re.compile((r'(?:\.|->)%s\b' % m if not own else r'\b%s\b' % m) + tail) for m in h['members']}
        if not all(rx[m].search(fbody) for m in h['members']):
            continue
        hits = [lo + i for i, c in enumerate(body) if any(r.search(c) for r in rx.values())]
        out.append(dict(h, hits=hits))
    out.sort(key=lambda h: (-len(h['hits']), h['cls'], h['name']))
    for h in out[:25]:
        print('   %s::%s (%s:%d) reads %s; our lines %s  {%s}' % (
            h['cls'], h['name'], h['file'], h['line'], ','.join(sorted(h['members'])),
            ','.join(str(k + 1) for k in h['hits'][:8]), h['body'][1:50]))
    if not out:
        print('   none')
    return out


# ---------------------------------------------------------------- main
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr')
    ap.add_argument('--probe', action='store_true', help='run the empty-site probe grid (compiles)')
    ap.add_argument('--ks', default='1,2,4,8')
    ap.add_argument('--positions', type=int, default=8)
    ap.add_argument('--at', type=int, nargs='*', help='probe after these source lines (1-based)')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--no-ps2', action='store_true')
    ap.add_argument('--verbose', action='store_true')
    ap.add_argument('--pads', action='store_true', help='measure how many INLINE-PAD calls are still needed')
    a = ap.parse_args()
    global VERBOSE
    VERBOSE = a.verbose
    addr = int(a.addr, 16)
    fn = find_function(addr)
    if not fn:
        sys.exit('sitehunt: %#x has no // FUNCTION: annotation in src/' % addr)
    unit, text, ann, lo, hi = fn
    lines = text.split('\n')
    sig = lines[ann + 1].strip()
    m = re.search(r'(\w+)::~?\w+\s*\(', sig)
    cls_self = m.group(1) if m else ''
    rc_names = {}
    rcp = os.path.join(ROOT, 'build', 'reccmp.json')
    score = None
    if os.path.exists(rcp):
        for e in json.load(open(rcp))['data']:
            ad = int(e['address'], 16)
            rc_names[ad] = e.get('name') or ''
            if ad == addr:
                score = e.get('matching')
    print('== %#x %s  [%s lines %d..%d]  build %s' % (addr, sig, unit, lo + 1, hi + 1,
                                                       '%.2f%%' % (100 * score) if score is not None else '?'))
    win = []
    if a.pads:
        print('-- pad surplus (drop INLINE-PAD calls)')
        scratch = os.path.join(ROOT, 'build', 'scratch-sitehunt')
        os.makedirs(scratch, exist_ok=True)
        run_pads(addr, unit, text, ann, lo, hi, a.jobs, scratch)
        if not a.probe:
            return
    if a.probe:
        print('-- (a) empty-site probe')
        b = boundaries(lines, lo, hi)
        if a.at:
            pos = [k - 1 for k in a.at]
        else:
            n = max(1, a.positions)
            pos = sorted(set([b[int(i * (len(b) - 1) / max(1, n - 1))] for i in range(n)] + [b[-1]])) if b else []
        ks = [int(x) for x in a.ks.split(',')]
        scratch = os.path.join(ROOT, 'build', 'scratch-sitehunt')
        os.makedirs(scratch, exist_ok=True)
        base, scores = run_probe(addr, unit, text, ann, lo, hi, pos, ks, a.jobs, scratch)
        win = print_grid(lines, pos, ks, base, scores)
    ps2, tu = [], []
    if not a.no_ps2:
        print('-- (b) PS2 inline evidence in order')
        ps2, tu = ps2_part(addr, lines, lo, hi, text, rc_names)
    print('-- (c) our plain code where a header inline exists')
    plain = plain_part(lines, lo, hi, text, cls_self)
    # ---- ranking
    span = (min(win), max(win)) if win else None

    def in_win(l0, l1):
        return span is not None and l1 >= span[0] - 0 and l0 <= span[1]
    cands = []
    for p in ps2:
        if p['status'] != 'LACKING':
            continue
        cands.append((0 if in_win(p['lo'], p['hi']) else 2, 'PS2 inline %s between lines %d..%d' % (
            p['name'][:60], p['lo'] + 1, p['hi'] + 1)))
    for h in plain:
        w = any(in_win(k, k) for k in h['hits']) if span else False
        cands.append((1 if w else 3, 'accessor %s::%s (%s) for the hand-written reads at lines %s' % (
            h['cls'], h['name'], h['file'], ','.join(str(k + 1) for k in h['hits'][:6]))))
    for x in tu[:10]:
        cands.append((4, 'PS2 TU inline %s (position unknown)' % x[:70]))
    cands.sort(key=lambda c: c[0])
    print('-- RANKED candidates%s' % (' (probe window lines %d..%d)' % (span[0] + 1, span[1] + 1) if span else ''))
    tiers = {0: 'A', 1: 'B', 2: 'C', 3: 'D', 4: 'E'}
    for i, (t, s) in enumerate(cands[:30]):
        print('   %2d [%s] %s' % (i + 1, tiers[t], s))
    if not cands:
        print('   none: no PS2 inline lacking and no hand-written accessor reads; the sites come from elsewhere '
              '(nested inline bodies, ctor/dtor of locals, array iterators - check the types of locals)')


if __name__ == '__main__':
    main()
